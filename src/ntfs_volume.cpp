#include "ntfs_volume.h"
#include <algorithm>
#include <set>
namespace qfm {
static uint64_t le(Bytes b,size_t p,unsigned n){uint64_t v=0;for(unsigned i=0;i<n;++i)v|=uint64_t(b[p+i])<<(8*i);return v;}
// Проверяем физические диапазоны одного потока, не считая sparse-кластеры.
static bool validMapping(const Attribute& a, bool sparse){
 std::vector<std::pair<uint64_t,uint64_t>> ranges;
 for(auto r:a.mapping){if(r.lcn<0){if(!sparse)return false;continue;}auto start=uint64_t(r.lcn);if(!r.clusters||r.clusters>UINT64_MAX-start)return false;ranges.emplace_back(start,start+r.clusters);}
 std::sort(ranges.begin(),ranges.end());for(size_t i=1;i<ranges.size();++i)if(ranges[i].first<ranges[i-1].second)return false;return true;
}
static bool appendExtent(Attribute& a,const Attribute& x,bool sparse){
 if(!x.nonresident||x.flags!=a.flags||x.firstVcn!=a.lastVcn+1)return false;
 if(!validMapping(x,sparse))return false;
 // Проверяем новые диапазоны до изменения исходного потока.
 for(auto r:x.mapping)if(r.lcn>=0)for(auto old:a.mapping)if(old.lcn>=0){
  auto l=uint64_t(r.lcn), o=uint64_t(old.lcn);
  if(l<o+old.clusters&&o<l+r.clusters)return false;
 }
 a.mapping.insert(a.mapping.end(),x.mapping.begin(),x.mapping.end());a.lastVcn=x.lastVcn;return true;
}
// Resolve list extents incrementally from complete entries in the readable prefix.
static bool listRefs(const Reader& reader,unsigned cluster,uint64_t n,const Record& r,const std::function<bool(uint64_t,Record&)>& get,std::vector<AttributeRef>& refs){
 std::vector<Attribute> parts;for(const auto& a:r.attributes)if(a.type==32&&a.name.empty())parts.push_back(a);
 if(parts.empty()){refs.clear();return true;}
 std::sort(parts.begin(),parts.end(),[](auto& a,auto& b){return a.firstVcn<b.firstVcn;});
 Attribute a=parts.front();if(a.firstVcn||a.size>16*1024*1024||a.flags)return false;
 if(!a.nonresident)return parts.size()==1&&attributeList(a.value,refs);
 if(a.initialized!=a.size||!validMapping(a,false))return false;
 for(unsigned pass=0;pass<1024;++pass){
  if(a.lastVcn>=UINT64_MAX/cluster)return false;
  auto available=std::min(a.size,(a.lastVcn+1)*cluster);std::vector<uint8_t> b(available);
  if(!readRuns(reader,a.mapping,cluster,0,b))return false;
  if(available==a.size)return attributeList(b,refs);
  size_t p=0;while(b.size()-p>=26){auto len=le(b,p+4,2);if(len<26||len%8)return false;if(len>b.size()-p)break;p+=len;}
  std::vector<AttributeRef> prefix;if(!attributeList(Bytes(b).first(p),prefix))return false;
  auto next=a.lastVcn+1;bool progress=false;
  for(const auto& ref:prefix)if(ref.type==32&&ref.name.empty()&&ref.vcn==next){
   auto id=ref.reference&0xffffffffffffULL;Record ext;
   if(!get(id,ext)||!matchesReference(ref.reference,id,ext)||(id!=n&&ext.base!=(n|(uint64_t(r.sequence)<<48))))continue;
   for(const auto& x:ext.attributes)if(x.type==32&&x.name.empty()&&x.id==ref.id&&x.nonresident&&!x.flags&&x.firstVcn==next){if(!appendExtent(a,x,false))return false;progress=true;break;}
   if(progress)break;
  }
  if(!progress)return false;
 }
 return false;
}
bool Volume::open(Reader r){ready_=false;reader_=std::move(r);std::vector<uint8_t>b(512);if(!reader_||!reader_(0,b)||!boot(b,boot_))return false;b.resize(boot_.record);Record rec;if(!reader_(boot_.mft*boot_.cluster,b)||!record(b,boot_.sector,boot_.sectors/(boot_.cluster/boot_.sector),rec))return false;for(auto& a:rec.attributes)if(a.type==128&&a.name.empty()&&a.nonresident&&!a.firstVcn&&!(a.flags&0xc001)){mft_=a;if(!validMapping(mft_,false))return false;ready_=true;
 // Grow both streams from the readable prefix, without requiring either to be complete first.
 Attribute list{}; bool hasList=false;
 for(const auto& x:rec.attributes)if(x.type==32&&x.name.empty()&&!x.firstVcn){if(hasList){ready_=false;return false;}list=x;hasList=true;}
 auto complete=[&](const Attribute& x){return !x.nonresident||x.lastVcn+1>=x.size/boot_.cluster+(x.size%boot_.cluster!=0);};
 auto grow=[&](Attribute& target,const std::vector<AttributeRef>& refs){
  for(const auto& ref:refs)if(ref.type==target.type&&ref.name==target.name&&ref.vcn==target.lastVcn+1){
   auto id=ref.reference&0xffffffffffffULL;Record ext;
   if(!get(id,ext)||!matchesReference(ref.reference,id,ext)||(id?ext.base!=(uint64_t(rec.sequence)<<48):ext.base!=0))continue;
   for(const auto& x:ext.attributes)if(x.type==target.type&&x.name==target.name&&x.id==ref.id&&x.nonresident&&x.flags==target.flags&&x.firstVcn==ref.vcn){
    if(std::any_of(x.mapping.begin(),x.mapping.end(),[](auto r){return r.lcn<0;}))return false;
    return appendExtent(target,x,false);
   }
  }return false;
 };
 for(unsigned pass=0;pass<1024;++pass){
  if(hasList&&list.nonresident&&!validMapping(list,false))break;
  if(complete(mft_)&&(!hasList||complete(list)))return true;
  if(!hasList||list.flags||list.size>16*1024*1024||list.initialized!=list.size)break;
  std::vector<uint8_t> data=list.value;
  if(list.nonresident){auto available=std::min(list.size,(list.lastVcn+1)*boot_.cluster);data.resize(available);if(!readRuns(reader_,list.mapping,boot_.cluster,0,data))break;}
  size_t p=0;while(data.size()-p>=26){auto len=le(data,p+4,2);if(len<26||len%8){p=0;break;}if(len>data.size()-p)break;p+=len;}
  if(complete(list)&&p!=data.size())break;
  std::vector<AttributeRef> refs;if(!attributeList(Bytes(data).first(p),refs))break;
  bool progress=false;if(!complete(mft_))progress=grow(mft_,refs);if(!complete(list))progress=grow(list,refs)||progress;
  if(!progress)break;
 }
 ready_=false;return false;}return false;}
bool Volume::load(uint64_t n,Record& r)const{if(!ready_||n>=mft_.initialized/boot_.record)return false;std::vector<uint8_t>b(boot_.record);return readRuns(reader_,mft_.mapping,boot_.cluster,n*boot_.record,b)&&record(b,boot_.sector,boot_.sectors/(boot_.cluster/boot_.sector),r);}
bool Volume::get(uint64_t n,Record& r)const{return load(n,r)&&(r.flags&1);}
bool Volume::attribute(uint64_t n,uint32_t type,const std::u16string& name,Attribute& out)const{Record r;if(!get(n,r)||r.base)return false;std::vector<Attribute> parts;for(auto& a:r.attributes)if(a.type==type&&a.name==name)parts.push_back(a);std::vector<AttributeRef> refs;if(!listRefs(reader_,boot_.cluster,n,r,[this](uint64_t id,Record& ext){return get(id,ext);},refs))return false;for(auto& ref:refs)if(ref.type==type&&ref.name==name){auto id=ref.reference&0xffffffffffffULL;Record ext;if(!get(id,ext)||!matchesReference(ref.reference,id,ext)||(id!=n&&ext.base!=(n|(uint64_t(r.sequence)<<48))))return false;auto it=std::find_if(ext.attributes.begin(),ext.attributes.end(),[&](auto& x){return x.type==type&&x.name==name&&x.id==ref.id&&x.firstVcn==ref.vcn;});if(it==ext.attributes.end())return false;if(id!=n)parts.push_back(*it);}

 if(parts.empty()) { return false; }
 std::sort(parts.begin(),parts.end(),[](auto& a,auto& b){return a.firstVcn<b.firstVcn;});auto a=parts.front();if(a.firstVcn)return false;if(!a.nonresident){if(parts.size()!=1)return false;}else for(size_t i=1;i<parts.size();++i){auto& p=parts[i];if(!p.nonresident||p.flags!=a.flags||p.firstVcn!=a.lastVcn+1)return false;if(!appendExtent(a,p,true))return false;}if(a.nonresident&&!validMapping(a,true))return false;out=std::move(a);return true;}
bool Volume::extract(uint64_t n,const std::u16string& name,const std::function<bool(Bytes)>& sink)const{Attribute a;return attribute(n,128,name,a)&&streamAttribute(reader_,a,boot_.cluster,sink);}
bool Volume::disjointData(const std::vector<std::pair<uint64_t,std::u16string>>& streams)const{
 if(!ready_)return false;
 std::set<std::pair<uint64_t,std::u16string>> seen;
 std::vector<std::pair<uint64_t,uint64_t>> ranges;
 for(const auto& key:streams){if(!seen.insert(key).second)continue;Attribute a;
 if(!attribute(key.first,128,key.second,a))return false;
 for(auto r:a.mapping)if(r.lcn>=0){auto l=uint64_t(r.lcn);if(!r.clusters||r.clusters>UINT64_MAX-l)return false;ranges.emplace_back(l,l+r.clusters);}}
 std::sort(ranges.begin(),ranges.end());for(size_t i=1;i<ranges.size();++i)if(ranges[i].first<ranges[i-1].second)return false;return true;
}
bool Volume::directory(uint64_t n,std::vector<IndexEntry>& out)const{
 Attribute root,alloc,bitmap; if(!attribute(n,0x90,u"$I30",root)||root.nonresident||root.value.size()<32||le(root.value,0,4)!=0x30||le(root.value,8,4)!=boot_.index)return false;
 std::vector<IndexLink> links;if(!indexLinks(Bytes(root.value).subspan(16),links))return false;
 bool internal=root.value[28]&1;std::vector<uint8_t> bits;
 if(internal){if(!attribute(n,0xa0,u"$I30",alloc)||!attribute(n,0xb0,u"$I30",bitmap)||!alloc.nonresident||alloc.flags||alloc.size%boot_.index||alloc.size/boot_.index>1000000||bitmap.size>1048576)return false;
 if(!streamAttribute(reader_,bitmap,boot_.cluster,[&](Bytes b){bits.insert(bits.end(),b.begin(),b.end());return true;}))return false;}
 std::set<uint64_t> visited;std::vector<IndexEntry> entries;const uint64_t unit=boot_.index<boot_.cluster?boot_.sector:boot_.cluster;
 auto walk=[&](auto&& self,const std::vector<IndexLink>& node,bool branch,unsigned depth)->bool{
 if(depth>64) { return false; }
 for(auto& l:node){if(bool(l.child)!=branch)return false;if(l.child){auto v=*l.child;if(v>UINT64_MAX/unit)return false;auto offset=v*unit;if(offset%boot_.index||offset>=alloc.size||boot_.index>alloc.initialized||offset>alloc.initialized-boot_.index)return false;auto i=offset/boot_.index;if(i/8>=bits.size()||!(bits[i/8]&(1u<<(i%8)))||!visited.insert(v).second)return false;
 std::vector<uint8_t> block(boot_.index);std::vector<IndexLink> children;if(!readRuns(reader_,alloc.mapping,boot_.cluster,offset,block)||!blockLinks(block,boot_.sector,children)||le(block,16,8)!=v||!self(self,children,bool(block[36]&1),depth+1))return false;}
 if(l.entry){Record r;auto id=l.entry->reference&0xffffffffffffULL;if(entries.size()>=1000000||!get(id,r)||!matchesReference(l.entry->reference,id,r))return false;entries.push_back(*l.entry);}}
 return true;};if(!walk(walk,links,internal,0))return false;out=std::move(entries);return true;
}
}

#include "ntfs_record.h"
#include <algorithm>
namespace qfm {
static uint64_t le(Bytes b,size_t p,unsigned n){uint64_t v=0;for(unsigned i=0;i<n;++i)v|=uint64_t(b[p+i])<<(8*i);return v;}
static bool name(Bytes b,size_t off,size_t n,std::u16string& s){if(off>b.size()||n>(b.size()-off)/2)return false;for(size_t i=0;i<n;++i)s.push_back(char16_t(le(b,off+2*i,2)));return true;}
bool record(Bytes raw,unsigned sector,uint64_t limit,Record& out){
 if(sector<512||sector>4096||(sector&(sector-1))||raw.size()<48||raw.size()>1048576||raw.size()%sector||!std::equal(raw.begin(),raw.begin()+4,"FILE"))return false;
 auto u=le(raw,4,2),count=le(raw,6,2),start=le(raw,20,2),used=le(raw,24,4);if(u<42||count!=raw.size()/sector+1||u+2*count>start||start<48||start%8||used>raw.size()||start>used)return false;
 std::vector<uint8_t> data(raw.begin(),raw.end());for(size_t i=1;i<count;++i){size_t p=i*sector-2;if(le(raw,p,2)!=le(raw,u,2))return false;data[p]=raw[u+2*i];data[p+1]=raw[u+2*i+1];}
 Bytes b(data);Record r{uint16_t(le(b,16,2)),uint16_t(le(b,22,2)),le(b,32,8),{}};
 for(size_t p=start;used-p>=4;){auto type=le(b,p,4);if(type==0xffffffff){out=std::move(r);return true;}if(used-p<16)return false;auto len=le(b,p+4,4);if(len<24||len%8||len>used-p)return false;auto a=b.subspan(p,len);if(a[8]>1)return false;Attribute x{};x.type=type;x.id=le(a,14,2);x.flags=le(a,12,2);x.nonresident=a[8];auto no=le(a,10,2);if(a[9]&&(no<(x.nonresident?64:24)||!name(a,no,a[9],x.name)))return false;
 if(!x.nonresident){auto n=le(a,16,4),o=le(a,20,2);if(o<24||o>len||n>len-o||(a[9]&&no+2*a[9]>o))return false;x.size=x.initialized=n;x.value.assign(a.begin()+o,a.begin()+o+n);}
 else {if(len<64)return false;x.firstVcn=le(a,16,8);x.lastVcn=le(a,24,8);auto o=le(a,32,2);x.size=le(a,48,8);x.initialized=le(a,56,8);if(o<64||o>=len||x.lastVcn<x.firstVcn||x.lastVcn==UINT64_MAX||x.initialized>x.size||(a[9]&&no+2*a[9]>o)||!runs(a.subspan(o),limit,x.mapping))return false;uint64_t total=0;for(auto run:x.mapping){if(run.clusters>UINT64_MAX-total)return false;total+=run.clusters;}if(total!=x.lastVcn-x.firstVcn+1)return false;}
 r.attributes.push_back(std::move(x));p+=len;}return false;
}
bool attributeList(Bytes b,std::vector<AttributeRef>& out){std::vector<AttributeRef> r;for(size_t p=0;p<b.size();){if(b.size()-p<26)return false;auto a=b.subspan(p);auto len=le(a,4,2);if(len<26||len%8||len>a.size())return false;AttributeRef x{uint32_t(le(a,0,4)),le(a,8,8),le(a,16,8),uint16_t(le(a,24,2)),{}};if(a[6]&&(a[7]<26||!name(a.first(len),a[7],a[6],x.name)))return false;r.push_back(std::move(x));p+=len;}out=std::move(r);return true;}
bool matchesReference(uint64_t ref,uint64_t number,const Record& r){return (ref&0xffffffffffffULL)==number&&(ref>>48)==r.sequence&&(r.flags&1);}
bool streamAttribute(const Reader& read,const Attribute& a,unsigned cluster,const std::function<bool(Bytes)>& sink){if(a.flags&0x4001)return false;if(!a.nonresident)return sink(a.value);if(a.firstVcn||a.initialized>a.size)return false;std::vector<uint8_t> buf(65536);for(uint64_t p=0;p<a.size;){size_t n=std::min<uint64_t>(buf.size(),a.size-p),valid=p<a.initialized?std::min<uint64_t>(n,a.initialized-p):0;if(valid&&!readRuns(read,a.mapping,cluster,p,std::span(buf).first(valid)))return false;std::fill(buf.begin()+valid,buf.begin()+n,0);if(!sink(Bytes(buf).first(n)))return false;p+=n;}return true;}
}

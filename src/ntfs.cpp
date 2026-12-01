#include "ntfs.h"
#include <QtEndian>
#include <limits>
#include <bit>
bool NtfsBoot::read(QIODevice &d, NtfsBoot &out, QString &error) {
    auto fail = [&](const QString &s){ error=s; return false; };
    if (!d.seek(0)) return fail(QStringLiteral("Ошибка позиционирования"));
    const auto b=d.read(512);
    if(b.size()!=512 || b.mid(3,8)!="NTFS    " || quint8(b[510])!=0x55 || quint8(b[511])!=0xaa)
        return fail(QStringLiteral("Некорректный загрузочный сектор NTFS"));
    auto u16=[&](int p){return qFromLittleEndian<quint16>(b.constData()+p);};
    auto u64=[&](int p){return qFromLittleEndian<quint64>(b.constData()+p);};
    NtfsBoot n; n.sector=u16(11); const unsigned spc=quint8(b[13]);
    if(n.sector<512 || n.sector>4096 || (n.sector&(n.sector-1)) || !spc || spc>128 || (spc&(spc-1))) return fail(QStringLiteral("Неподдерживаемая геометрия"));
    n.cluster=n.sector*spc; n.sectors=u64(40); n.mft=u64(48); n.mirror=u64(56);
    if(!n.sectors || n.sectors>quint64(std::numeric_limits<qint64>::max())/n.sector || n.mft>=n.sectors/spc || n.mirror>=n.sectors/spc) return fail(QStringLiteral("Некорректные границы тома"));
    if(d.size()>0 && quint64(d.size())<n.sectors*n.sector) return fail(QStringLiteral("Образ усечён"));
    const int r=qint8(b[64]);
    if(r<0 && r>=-20) n.record=1u<<(-r); else if(r>0 && quint64(r)*n.cluster<=1048576) n.record=r*n.cluster;
    if(n.record<n.sector || n.record>1048576 || (n.record&(n.record-1))) return fail(QStringLiteral("Некорректный размер записи MFT"));
    out=n; error.clear(); return true;
}
static bool ntfsReadRecord(QIODevice &,const NtfsBoot &,quint64,NtfsRecord &,QString &);
bool NtfsRecord::read(QIODevice &d,const NtfsBoot &b,quint64 index,NtfsRecord &out,QString &error){
 return ntfsReadRecord(d,b,index,out,error);
}
static bool fixRecord(QByteArray a,const NtfsBoot &b,NtfsRecord &out,QString &error){
 auto fail=[&]{error=QStringLiteral("Invalid MFT record");return false;};
 if(b.sector<512||b.record<b.sector||b.record%b.sector||a.size()!=b.record||a.left(4)!="FILE")return fail();
 auto u16=[&](int p){return qFromLittleEndian<quint16>(a.constData()+p);};
 unsigned off=u16(4), count=u16(6);if(count!=b.record/b.sector+1||off<48||off+2*count>b.record||off+2*count>u16(20))return fail();
 for(unsigned i=1;i<count;++i){unsigned end=i*b.sector-2;if(u16(end)!=u16(off))return fail();a.replace(end,2,a.mid(off+2*i,2));}
 if(u16(20)<48||u16(20)>a.size()||qFromLittleEndian<quint32>(a.constData()+24)>quint64(a.size())||qFromLittleEndian<quint32>(a.constData()+24)<u16(20))return fail();
 out.bytes=a;error.clear();return true;
}
bool NtfsRecord::residentData(QByteArray &data,QString &error) const{
 auto fail=[&]{error=QStringLiteral("Нет поддерживаемого resident DATA");return false;};
 if(bytes.size()<48||bytes.left(4)!="FILE")return fail();
 auto u16=[&](int p){return qFromLittleEndian<quint16>(bytes.constData()+p);};auto u32=[&](int p){return qFromLittleEndian<quint32>(bytes.constData()+p);};
 if(!(u16(22)&1)||(u16(22)&2))return fail();
 quint32 p=u16(20),end=u32(24);if(p<24||end>quint32(bytes.size()))return fail();
 while(p<=end&&end-p>=8){auto type=u32(p),len=u32(p+4);if(type==0xffffffff)break;if(len<24||len>end-p)return fail();if(type==0x80&&bytes[p+8]==0&&bytes[p+9]==0){auto n=u32(p+16);auto off=u16(p+20);if(off<24||off>len||n>len-off)return fail();data=bytes.mid(p+off,n);error.clear();return true;}p+=len;}return fail();
}

bool ntfsRuns(const QByteArray &a, quint64 limit, QList<NtfsRun> &out){
 QList<NtfsRun> result; qsizetype p=0; qint64 lcn=0;
 while(p<a.size()){
  unsigned h=quint8(a[p++]); if(!h){out=result;return !result.isEmpty();}
  unsigned n=h&15, m=h>>4; if(!n||n>8||m>8||a.size()-p<n+m)return false;
  quint64 count=0, delta=0; for(unsigned i=0;i<n;++i)count|=quint64(quint8(a[p++]))<<(8*i);
  if(!count)return false;
  for(unsigned i=0;i<m;++i)delta|=quint64(quint8(a[p++]))<<(8*i);
  if(m){if(m<8&&(delta&(quint64(1)<<(8*m-1))))delta|=(~quint64(0))<<(8*m);
   qint64 d=std::bit_cast<qint64>(delta); if((d>0&&lcn>std::numeric_limits<qint64>::max()-d)||(d<0&&lcn<std::numeric_limits<qint64>::min()-d))return false;
   lcn+=d; if(lcn<0||quint64(lcn)>=limit||count>limit-quint64(lcn))return false;
  }
  result.append({count,m?lcn:-1});
 }return false;
}
bool ntfsReadRuns(QIODevice &d,const QList<NtfsRun>& runs,quint32 c,quint64 offset,qsizetype length,QByteArray &out){
 if(!c||length<0||length>16*1024*1024)return false;
 QByteArray result;
 for(const auto &r:runs){if(r.clusters>std::numeric_limits<quint64>::max()/c||r.lcn< -1)return false;quint64 span=r.clusters*c;
  if(offset>=span){offset-=span;continue;} auto n=qMin<quint64>(span-offset,quint64(length-result.size()));
  if(r.lcn==-1)result.append(QByteArray(qsizetype(n),0));else{
   if(quint64(r.lcn)>quint64(std::numeric_limits<qint64>::max())/c)return false;
 quint64 base=quint64(r.lcn)*c;
   if(offset>quint64(std::numeric_limits<qint64>::max())-base||!d.seek(qint64(base+offset)))return false;
   auto bytes=d.read(qint64(n));if(quint64(bytes.size())!=n)return false;result.append(bytes);
  }offset=0;if(result.size()==length){out=result;return true;}
 }if(!length){out.clear();return true;}return false;
}
namespace {
quint16 u16(const QByteArray &a,qsizetype p){return qFromLittleEndian<quint16>(a.constData()+p);}
quint32 u32(const QByteArray &a,qsizetype p){return qFromLittleEndian<quint32>(a.constData()+p);}
quint64 u64(const QByteArray &a,qsizetype p){return qFromLittleEndian<quint64>(a.constData()+p);}
struct Stream { QList<NtfsRun> runs; quint64 size=0, initialized=0; QByteArray resident; bool nonresident=false; };
bool attributes(const NtfsRecord &r,QList<QByteArray> &out){
 const auto &a=r.bytes;if(a.size()<48)return false;auto p=quint32(u16(a,20)),end=u32(a,24);if(p<48||end>quint64(a.size()))return false;
 while(p<=end&&end-p>=4){if(u32(a,p)==0xffffffff)return true;if(end-p<24)return false;auto n=u32(a,p+4);if(n<24||n>end-p)return false;out.append(a.mid(p,n));p+=n;}return false;
}
bool value(const QByteArray &a,QByteArray &v){if(a.size()<24||a[8]!=0)return false;auto p=u16(a,20);auto n=u32(a,16);if(p<24||p>a.size()||n>quint64(a.size()-p))return false;v=a.mid(p,n);return true;}
bool stream(const NtfsRecord &r,const NtfsBoot &b,Stream &s){QList<QByteArray> attrs;if(!attributes(r,attrs))return false;bool found=false;
 for(const auto &a:attrs){if(u32(a,0)==0x20)return false;if(u32(a,0)!=0x80||a[9]!=0)continue;if(found)return false;found=true;if(u16(a,12)&0x4001)return false;
 if(a[8]==0){if(!value(a,s.resident))return false;s.size=s.initialized=s.resident.size();}
 else if(a[8]==1){if(a.size()<64||u64(a,16)!=0||!b.cluster||!b.sector)return false;auto p=u16(a,32);if(p<64||p>=a.size())return false;s.nonresident=true;s.size=u64(a,48);s.initialized=u64(a,56);if(s.initialized>s.size||!ntfsRuns(a.mid(p),b.sectors/(b.cluster/b.sector),s.runs))return false;quint64 count=0;for(auto run:s.runs){if(run.clusters>std::numeric_limits<quint64>::max()-count)return false;count+=run.clusters;}if(count==0||u64(a,24)!=count-1||count>std::numeric_limits<quint64>::max()/b.cluster||s.size>count*b.cluster)return false;}else return false;
 }return found;}
bool readStream(QIODevice &d,const NtfsBoot &b,const Stream &s,quint64 pos,qsizetype n,QByteArray &out){if(n<0||pos>s.size||quint64(n)>s.size-pos)return false;if(!s.nonresident){out=s.resident.mid(qsizetype(pos),n);return true;}auto actual=qsizetype(qMin<quint64>(n,pos<s.initialized?s.initialized-pos:0));out.clear();if(actual&&!ntfsReadRuns(d,s.runs,b.cluster,pos,actual,out))return false;out.append(QByteArray(n-actual,0));return true;}
bool mftStream(QIODevice &d,const NtfsBoot &b,Stream &s,QString &e){if(!b.cluster||!b.record||b.mft>quint64(std::numeric_limits<qint64>::max())/b.cluster||!d.seek(qint64(b.mft*b.cluster)))return false;NtfsRecord r;if(!fixRecord(d.read(b.record),b,r,e)||!stream(r,b,s)||!s.nonresident)return false;for(auto run:s.runs)if(run.lcn<0)return false;return true;}
bool recordAt(QIODevice &d,const NtfsBoot &b,const Stream &s,quint64 index,NtfsRecord &r,QString &e){QByteArray a;return b.record&&index<s.initialized/b.record&&readStream(d,b,s,index*b.record,b.record,a)&&fixRecord(a,b,r,e);}
// Список атрибутов: проверяем границы, ссылки и принадлежность расширений.
bool resolveData(QIODevice &d,const NtfsBoot &b,const Stream &mft,quint64 index,const NtfsRecord &base,Stream &out){
 QList<QByteArray> attrs;if(!attributes(base,attrs)||u64(base.bytes,32))return false;
 QByteArray list;bool hasList=false;
 for(const auto &a:attrs)if(u32(a,0)==0x20){if(hasList)return false;
  if(a[8]==0){if(!value(a,list))return false;}
  else if(a[8]==1){
   if(a.size()<64||u64(a,16)!=0||!b.sector||b.cluster<b.sector||u16(a,12)&0xc001)return false;
   auto off=u16(a,32);auto size=u64(a,48);if(off<64||off>=a.size()||size>16*1024*1024||u64(a,56)!=size)return false;
   QList<NtfsRun> runs;if(!ntfsRuns(a.mid(off),b.sectors/(b.cluster/b.sector),runs))return false;
   quint64 count=0;for(auto run:runs){if(run.lcn<0||run.clusters>std::numeric_limits<quint64>::max()-count)return false;count+=run.clusters;}
   if(!count||u64(a,24)!=count-1||!ntfsReadRuns(d,runs,b.cluster,0,qsizetype(size),list))return false;
  }else return false;
  hasList=true;}
 if(!hasList)return stream(base,b,out);
 QList<QByteArray> data;quint64 expected=0;bool first=true;
 for(qsizetype p=0;p<list.size();){
  if(list.size()-p<26)return false;
 auto len=u16(list,p+4);auto names=quint8(list[p+6]);auto no=quint8(list[p+7]);
  if(len<26||len%8||len>list.size()-p||(names&&(no<26||no+2*names>len)))return false;
  auto type=u32(list,p);auto vcn=u64(list,p+8);auto ref=u64(list,p+16);auto id=u16(list,p+24);p+=len;
  if(type!=0x80||names)continue;
  auto ri=ref&0xffffffffffffULL;NtfsRecord r;QString error;
  if(!recordAt(d,b,mft,ri,r,error)||!(u16(r.bytes,22)&1)||u16(r.bytes,16)!=quint16(ref>>48))return false;
  if(ri!=index&&u64(r.bytes,32)!=(index|(quint64(u16(base.bytes,16))<<48)))return false;
  QList<QByteArray> aa;if(!attributes(r,aa))return false;QByteArray match;
  for(const auto &a:aa)if(u32(a,0)==type&&a[9]==0&&u16(a,14)==id){if(!match.isEmpty())return false;match=a;}
  if(match.isEmpty()||u16(match,12)&0x4001)return false;
  if(match[8]==0){if(!first||vcn||!value(match,out.resident))return false;out.size=out.initialized=out.resident.size();first=false;continue;}
  if(match[8]!=1||match.size()<64||vcn!=expected||u64(match,16)!=vcn||(!first&&!out.nonresident))return false;
  auto off=u16(match,32);if(off<64||off>=match.size()||!b.cluster||!b.sector)return false;
  QList<NtfsRun> runs;if(!ntfsRuns(match.mid(off),b.sectors/(b.cluster/b.sector),runs))return false;
  for(auto run:runs){if(run.clusters>std::numeric_limits<quint64>::max()-expected)return false;expected+=run.clusters;}
  if(!expected||u64(match,24)!=expected-1)return false;
  if(first){out.nonresident=true;out.size=u64(match,48);out.initialized=u64(match,56);first=false;}
  out.runs.append(runs);
 }
 return !first&&out.initialized<=out.size&&(!out.nonresident||(expected<=std::numeric_limits<quint64>::max()/b.cluster&&out.size<=expected*b.cluster));
}

}
static bool ntfsReadRecord(QIODevice &d,const NtfsBoot &b,quint64 index,NtfsRecord &r,QString &e){Stream s;e=QStringLiteral("Unsupported MFT stream or record");if(!mftStream(d,b,s,e)||!recordAt(d,b,s,index,r,e))return false;e.clear();return true;}
bool ntfsList(QIODevice &d,const NtfsBoot &b,QList<NtfsEntry> &entries,QString &e){Stream s;e=QStringLiteral("Unsupported MFT stream");if(!mftStream(d,b,s,e))return false;entries.clear();auto count=s.initialized/b.record;if(count>1000000){e=QStringLiteral("MFT scan limit exceeded");return false;}for(quint64 i=0;i<count;++i){NtfsRecord r;if(!recordAt(d,b,s,i,r,e)||!(u16(r.bytes,22)&1)||u64(r.bytes,32))continue;QList<QByteArray> attrs;if(!attributes(r,attrs))continue;for(const auto &a:attrs){QByteArray v;if(u32(a,0)!=0x30||!value(a,v)||v.size()<66)continue;auto n=quint8(v[64]);if(v.size()<66+2*n||quint8(v[65])==2)continue;QString name;for(int j=0;j<n;++j)name.append(QChar(u16(v,66+2*j)));entries.append({i,u64(v,0)&0xffffffffffffULL,name,bool(u16(r.bytes,22)&2)});}}e.clear();return true;}
bool ntfsExtract(QIODevice &d,const NtfsBoot &b,quint64 index,QIODevice &target,QString &e){NtfsRecord r;Stream s,mft;if(!mftStream(d,b,mft,e)||!recordAt(d,b,mft,index,r,e)||!(u16(r.bytes,22)&1)||(u16(r.bytes,22)&2)||!resolveData(d,b,mft,index,r,s)){e=QStringLiteral("Unsupported file stream");return false;}for(quint64 pos=0;pos<s.size;){QByteArray a;auto n=qsizetype(qMin<quint64>(1024*1024,s.size-pos));if(!readStream(d,b,s,pos,n,a)||target.write(a)!=n){e=QStringLiteral("Extraction failed");return false;}pos+=n;}e.clear();return true;}

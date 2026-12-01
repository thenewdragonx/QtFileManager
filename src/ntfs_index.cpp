#include "ntfs_index.h"
namespace qfm {
using B=std::span<const std::uint8_t>;
static std::uint64_t le(B b, size_t p,unsigned n){std::uint64_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint64_t(b[p+i])<<(8*i);return v;}
bool indexLinks(B b,std::vector<IndexLink>& out){
 if(b.size()<16)return false;
 size_t p=le(b,0,4),end=le(b,4,4),allocated=le(b,8,4);
 if(p<16||p>end||end>allocated||allocated>b.size())return false;
 std::vector<IndexLink> result;
 while(end-p>=16){auto len=le(b,p+8,2),key=le(b,p+10,2),flags=le(b,p+12,2);
 if(len<16||len%8||len>end-p||flags>3)return false;
 unsigned tail=(flags&1)?8:0;if(len<16+tail||key>len-16-tail)return false;
 std::optional<uint64_t> child; if(flags&1)child=le(b,p+len-8,8);
 if(flags&2){if(key||p+len!=end)return false;
 result.push_back({{},child});out=std::move(result);return true;}
 if(key<66) { return false; }
 auto k=b.subspan(p+16,key);unsigned n=k[64];if(66+2*n>key)return false;
 IndexEntry e{le(b,p,8),{},bool(le(k,56,4)&0x10000000)};
 for(unsigned i=0;i<n;++i)e.name.push_back(char16_t(le(k,66+2*i,2)));
 result.push_back({std::move(e),child});p+=len;
 }return false;
}
bool blockLinks(B b,unsigned sector,std::vector<IndexLink>& out){
 if(sector<512||sector>4096||(sector&(sector-1))||b.size()<40||b.size()>1048576||b.size()%sector||b[0]!='I'||b[1]!='N'||b[2]!='D'||b[3]!='X')return false;
 auto off=le(b,4,2),count=le(b,6,2);if(off<40||count!=b.size()/sector+1||off+2*count>b.size()||off+2*count>24+le(b,24,4))return false;
 std::vector<std::uint8_t> copy(b.begin(),b.end());for(size_t i=1;i<count;++i){auto p=i*sector-2;if(le(b,p,2)!=le(b,off,2))return false;copy[p]=b[off+2*i];copy[p+1]=b[off+2*i+1];}return indexLinks(B(copy).subspan(24),out);
}
bool indexNode(B b,std::vector<IndexEntry>& out){std::vector<IndexLink> links;if(!indexLinks(b,links))return false;std::vector<IndexEntry> r;for(auto& l:links)if(l.entry)r.push_back(std::move(*l.entry));out=std::move(r);return true;}
bool indexBlock(B b,unsigned sector,std::vector<IndexEntry>& out){std::vector<IndexLink> links;if(!blockLinks(b,sector,links))return false;std::vector<IndexEntry> r;for(auto& l:links)if(l.entry)r.push_back(std::move(*l.entry));out=std::move(r);return true;}
}

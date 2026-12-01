#include "ntfs_core.h"
#include <cstdlib>
#include <array>
#include <algorithm>
using namespace qfm;
void check(bool x){if(!x)std::abort();}
int main(){std::vector<Run> r;std::array<uint8_t,9> b{0x11,2,5,0x01,1,0x11,1,0xfe,0};check(runs(b,100,r));check(r.size()==3&&r[2].lcn==3);for(size_t i=0;i<b.size();++i)check(!runs(Bytes(b).first(i),100,r));std::array<uint8_t,16> out{};check(readRuns([](uint64_t p,std::span<uint8_t> s){std::fill(s.begin(),s.end(),uint8_t(p));return true;},r,4,0,out));check(out[0]==20&&out[8]==0&&out[12]==12);std::array<uint8_t,512> bootbytes{};Boot t{};check(!boot(bootbytes,t));std::copy_n("NTFS    ",8,bootbytes.begin()+3);bootbytes[12]=2;bootbytes[13]=8;bootbytes[40]=128;bootbytes[48]=1;bootbytes[56]=2;bootbytes[64]=246;bootbytes[68]=1;bootbytes[510]=85;bootbytes[511]=170;check(boot(bootbytes,t)&&t.record==1024&&t.index==4096);}

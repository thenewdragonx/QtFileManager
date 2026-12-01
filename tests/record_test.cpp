#include "ntfs_record.h"
#include <cstdlib>
#include <algorithm>
using namespace qfm;
void check(bool b){if(!b)std::abort();}
int main(){std::vector<uint8_t> b(1024);auto put=[&](size_t p,uint64_t v,unsigned n){for(unsigned i=0;i<n;++i)b[p+i]=v>>(8*i);};std::copy_n("FILE",4,b.begin());put(4,48,2);put(6,3,2);put(16,7,2);put(20,56,2);put(22,1,2);put(24,92,4);put(48,123,2);put(510,123,2);put(1022,123,2);put(56,128,4);put(60,32,4);put(72,3,4);put(76,24,2);b[80]=1;b[81]=2;b[82]=3;put(88,0xffffffff,4);Record r;check(record(b,512,100,r));check(matchesReference(7ULL<<48|42,42,r));check(!matchesReference(8ULL<<48|42,42,r));check(r.attributes.size()==1);check(streamAttribute({},r.attributes[0],4096,[](Bytes x){return x.size()==3&&x[2]==3;}));b[510]=0;check(!record(b,512,100,r));std::vector<AttributeRef> refs;std::vector<uint8_t> list(32);list[0]=128;list[4]=32;check(attributeList(list,refs)&&refs.size()==1);list[4]=0;check(!attributeList(list,refs));Attribute a{};a.nonresident=true;a.size=8;a.initialized=4;a.mapping={{1,2}};check(streamAttribute([](uint64_t p,std::span<uint8_t> x){std::fill(x.begin(),x.end(),9);return p==8;},a,4,[](Bytes x){return x.size()==8&&x[3]==9&&x[4]==0;}));}

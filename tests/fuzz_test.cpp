#define QFM_FIXTURE_ONLY
#include "image_test.cpp"
#include <random>
#include <chrono>
#include <iostream>
int main(){
 auto original=image(); std::mt19937 rng(0x349); unsigned opened=0;
 auto start=std::chrono::steady_clock::now();
 for(unsigned i=0;i<4000;++i){auto b=original;
  // Изменяем загрузочный сектор, MFT или произвольный байт; периодически усекаем образ.
  for(unsigned j=0;j<1+i%8;++j){size_t p=rng()%(i%3==0?512:i%3==1?10240:b.size());b[p]^=uint8_t(1u<<(rng()%8));}
  if(i%7==0)b.resize(rng()%b.size());
  Volume v;if(!v.open([&](uint64_t p,std::span<uint8_t>d){if(p>b.size()||d.size()>b.size()-p)return false;std::copy_n(b.begin()+p,d.size(),d.begin());return true;}))continue;
  ++opened;Record r;v.get(1,r);std::vector<IndexEntry> e;v.directory(2,e);
  for(auto name:{u"",u"ads",u"x"}){size_t total=0;v.extract(1,name,[&](Bytes x){total+=x.size();return total<=65536;});}
 }
 auto b=image();Volume v;auto reader=[&](uint64_t p,std::span<uint8_t>d){if(p>b.size()||d.size()>b.size()-p)return false;std::copy_n(b.begin()+p,d.size(),d.begin());return true;};
 check(v.open(reader));check(v.disjointData({{0,u""},{1,u"x"},{1,u"ads"}}));
 b[3072+56+74]=4;check(!v.disjointData({{0,u""},{1,u"x"}}));
 std::cout<<"4000 mutations, opened="<<opened<<", elapsed_ms="<<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count()<<'\n';
}

#include "ntfs_volume.h"
#include <fstream>
#include <iostream>
#include <algorithm>
int main(int argc,char** argv){
 if(argc!=2&&argc!=3)return 2;
 std::ifstream f(argv[1],std::ios::binary);qfm::Volume v;
 if(!v.open([&](uint64_t p,std::span<uint8_t> b){if(p>INT64_MAX)return false;f.clear();f.seekg(static_cast<std::streamoff>(p));return bool(f.read(reinterpret_cast<char*>(b.data()),b.size()));}))return 3;
 std::vector<qfm::IndexEntry> entries;if(!v.directory(5,entries)||entries.empty())return 4;
 std::cout<<entries.size()<<" root entries\n";
 if(argc==3){auto it=std::find_if(entries.begin(),entries.end(),[](const auto& e){return e.name==u"qfm-test.bin";});if(it==entries.end())return 5;
 std::ifstream expected(argv[2],std::ios::binary);if(!expected)return 6;
 if(!v.extract(it->reference&0xffffffffffffULL,u"",[&](std::span<const uint8_t> b){for(auto x:b)if(expected.get()!=x)return false;return true;}))return 7;
 if(expected.get()!=EOF||expected.bad())return 8;}
 return 0;
}

#include "ntfs_volume.h"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){if(argc!=2)return 2;std::ifstream f(argv[1],std::ios::binary);qfm::Volume v;if(!v.open([&](uint64_t p,std::span<uint8_t> b){if(p>INT64_MAX)return false;f.clear();f.seekg(static_cast<std::streamoff>(p));return bool(f.read(reinterpret_cast<char*>(b.data()),b.size()));}))return 3;std::vector<qfm::IndexEntry> entries;if(!v.directory(5,entries))return 4;std::cout<<entries.size()<<" root entries\n";return entries.empty()?5:0;}

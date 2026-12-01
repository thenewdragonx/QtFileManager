#include "ntfs_volume.h"
#include <thread>
#include <atomic>
#include <array>
int main(){std::atomic<bool> ok=true;std::array<std::jthread,8> workers;for(auto& t:workers)t=std::jthread([&]{for(int i=0;i<1000;++i){qfm::Volume v;qfm::Record r;if(v.open([](uint64_t,std::span<uint8_t> b){for(auto& x:b)x=0;return true;})||v.get(0,r))ok=false;}});for(auto& t:workers)t.join();return ok?0:1;}

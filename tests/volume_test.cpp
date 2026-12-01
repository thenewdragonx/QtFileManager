#include "ntfs_volume.h"
#include <thread>
#include <atomic>
#include "join_threads.h"
int main(){std::atomic<bool> ok=true;JoinThreads workers;for(int n=0;n<8;++n)workers.threads.emplace_back([&]{for(int i=0;i<1000;++i){qfm::Volume v;qfm::Record r;if(v.open([](uint64_t,std::span<uint8_t> b){for(auto& x:b)x=0;return true;})||v.get(0,r))ok=false;}});for(auto& t:workers.threads)t.join();return ok?0:1;}

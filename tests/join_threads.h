#pragma once
#include <thread>
#include <vector>
// Потоки завершаются до уничтожения захваченных данных, даже при исключении.
struct JoinThreads {
 std::vector<std::thread> threads;
 ~JoinThreads(){for(auto& t:threads) if(t.joinable()) t.join();}
};

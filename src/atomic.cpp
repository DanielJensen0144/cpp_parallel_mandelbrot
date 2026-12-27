#include <iostream>
#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>


constexpr int N = 40'000'000, T = 4;

void run(const std::string& name, const std::function<void(int, int)>& work, const std::function<int()>& result) {
    auto start = std::chrono::steady_clock::now();
    std::vector<std::thread> threads;
    for (int t = 0; t < T; ++t)
        threads.emplace_back(work, t*N/T, (t+1)*N/T);
    for (auto& t : threads) t.join();
    std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - start;
    std::cout << name << ": " << result() << " in " << ms.count() << " ms\n";
}

int main() {
    std::cout << std::fixed << std::setprecision(3);

    // 1) atomic: every thread updates one shared counter
    std::atomic<int> shared = 0;
    run("atomic", [&](int begin, int end) {
        for (int i = begin; i < end; ++i)
            if (i % 3 == 0) ++shared;
    }, [&]() { return shared.load(); });

    // 2) local: count privately, then merge once per thread
    int total = 0;
    std::mutex m;
    run("local ", [&](int begin, int end) {
        int mine = 0;
        for (int i = begin; i < end; ++i)
            if (i % 3 == 0) ++mine;
        std::lock_guard lock(m);
        total += mine;
    }, [&]() { return total; });
}

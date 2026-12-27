#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
#include "pool.hpp"

int main() {
    std::atomic<int> count = 0;
    {
        ThreadPool pool(4);
        for (int i = 0; i < 1000; ++i)
            pool.submit([&]() { ++count; });
    } // the destructor waits for all 1000 jobs
    std::cout << "count: " << count << "(expected 1000)\n";

    auto start = std::chrono::steady_clock::now();
    { // curly brackets define the scope, and cleans up after
        ThreadPool pool(4);
        for (int i = 0; i < 8; ++i)
            pool.submit([]() { std::this_thread::sleep_for(std::chrono::milliseconds(100)); });
    }
    std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - start;
    std::cout << "8 sleeps on 4 threads: " << ms.count() << " ms (expected ~200ms)\n";

    { ThreadPool idle(4); }     // no jobs at all: must not hang
    std::cout << "idle pool shut down\n";
}

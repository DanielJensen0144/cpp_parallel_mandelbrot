#include <chrono>
#include <atomic>
#include <thread>
#include <iostream>
#include <vector>

constexpr int T = 3;

int main() {
    // milliseconds each job takes: the slow ones are bunched together
    std::vector<int> jobs = {10, 10, 10, 10, 200, 200, 200, 200, 10, 10, 10, 10};
    int n = jobs.size();

    std::atomic<int> next = 0;
    std::vector<int> done(T);

    auto worker = [&](int id) {
        while (true) {
            int job = next++; // take a ticket
            if (job >= n) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(jobs[job]));
            ++done[id];
        }
    };

    auto start = std::chrono::steady_clock::now();
    std::vector<std::thread> threads;
    for (int id = 0; id < T; ++id) threads.emplace_back(worker, id);
    for (auto& t: threads) t.join();
    std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - start;

    std::cout << "took " << ms.count() << " ms, jobs per thread:";
    for (int d : done) std::cout << " " << d;
    std::cout << "\n";
}

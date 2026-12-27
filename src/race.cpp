#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

#define NUM_THREADS 4

int main() {
    constexpr int N = 4'000'000;
    int multiples = 0; // shared by every thread
    std::mutex m; // the key to exclusive multiples access as a thread

    auto work = [&](int begin, int end) {
        for (int i = begin; i < end; ++i)
            if (i % 3 == 0) {
                // mutex lock
                std::lock_guard lock(m); // waits for its turn, then locks
                ++multiples;
            }
    };

    std::vector<std::thread> threads;
    threads.reserve(NUM_THREADS);
    int chunk_size = N / NUM_THREADS;
    for (int t = 0; t < NUM_THREADS; ++t) {
        threads.emplace_back(work, t * chunk_size, (t+1) * chunk_size);
    }
    for (auto& t : threads) t.join();

    std::cout << "got " << multiples << ", expected " << (N+2) / 3 << "\n";
}

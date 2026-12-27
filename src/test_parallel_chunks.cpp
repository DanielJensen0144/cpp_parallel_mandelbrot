#include <iostream>
#include <thread>
#include <vector>
#include <functional>
#include <algorithm>

// Parallelizes work into chunks that each thread can compute
void parallel_chunks(int n, int num_threads, const std::function<void(int, int)>& f) {

    // in special case
    if (n == 0) return;
    if (n < num_threads) num_threads = n;

    // partition range
    int divisor = n / num_threads;
    int remainder = n % num_threads;
    std::vector<int> chunk_sizes(num_threads, 0);

    for (int t = 0; t < num_threads; ++t) {
        if (remainder > 0) {
            ++chunk_sizes[t];
            --remainder;
        }
        chunk_sizes[t] += divisor;
    }

    std::vector<int> chunk_partition(num_threads+1, 0);
    for (int t = 0; t < num_threads; ++t)
        chunk_partition[t+1] = chunk_partition[t] + chunk_sizes[t];

    // assign threads with f(n_begin, n_end)
    std::vector<std::thread> threads;
    for (int t = 0; t < num_threads; ++t)
        threads.emplace_back(std::ref(f), chunk_partition[t], chunk_partition[t+1]);

    for (auto& t : threads)
        t.join();
}

int main() {
    for (int n : {0, 3, 10, 1003}) {
        // n elements each set to 0
        std::vector<int> hits(n, 0);

        // [&] makes references to all used external lvalues
        parallel_chunks(n, 4, [&](int begin, int end) {
            for (int i = begin; i < end; ++i) ++hits[i];
        });

        bool ok = std::all_of(hits.begin(), hits.end(), [](int h) { return h == 1; });
        std::cout << "n=" << n << (ok ? " ok\n" : " FAIL\n");
    }
}

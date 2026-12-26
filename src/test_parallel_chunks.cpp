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

    // make range
    std::vector<int> range;
    range.reserve(n);
    for (int i = 0; i < n; ++i) range.emplace_back(i);

    // partition range
    int chunk_size = (int)std::ceil((double)n / (double)num_threads);

    std::vector<int> chunk_partition;
    chunk_partition.reserve(num_threads+1);
    for (int i = 0; i < n; i += chunk_size)
        chunk_partition.emplace_back(i);
    chunk_partition.emplace_back(n);

    // assign threads with f(n_begin, n_end)
    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; ++i)
        threads.emplace_back(std::ref(f), chunk_partition[i], chunk_partition[i+1]);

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

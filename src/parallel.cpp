#include <thread>
#include <vector>
#include <functional>
#include <atomic>
#include "parallel.hpp"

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

void parallel_dynamic(int n, int num_threads, int grain, const std::function<void(int, int)>& f) {

    // in special case
    if (n == 0) return;
    if (n < num_threads) num_threads = n;

    // partition jobs into grains
    std::vector<int> jobs;
    for (int j = 0; j < n; j += grain) jobs.push_back(j);
    jobs.push_back(n);
    int n_jobs = jobs.size()-1;

    // atomic next to avoid data races
    std::atomic<int> next = 0;

    // persistent worker works until work is finished
    auto worker = [&]() {
        while (true) {
            int job_id = next++;
            if (job_id >= n_jobs) return;
            f(jobs[job_id], jobs[job_id+1]);
        }
    };

    std::vector<std::thread> threads;
    for (int t = 0; t < num_threads; ++t)
        threads.emplace_back(worker);

    for (auto& t : threads) t.join();
}

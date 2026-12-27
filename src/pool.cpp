#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include "pool.hpp"

ThreadPool::ThreadPool(int num_threads) {
    for (int w = 0; w < num_threads; ++w)
        workers.emplace_back([this] { worker_loop_(); });
}
ThreadPool::~ThreadPool() {
    {
        std::lock_guard lock(m);
        stopping = true;
    }
    cv.notify_all();
    for (auto& w : workers) w.join();
}
void ThreadPool::submit(std::function<void()> job) {
    {
        std::lock_guard lock(m);
        jobs.push(job);
    }
    cv.notify_one();
}

void ThreadPool::worker_loop_() {
    while (true) {
        std::unique_lock lock(m);
        cv.wait(lock, [this] { return !jobs.empty() || stopping; });
        if (jobs.empty()) return;
        std::function<void()> job = std::move(jobs.front());
        jobs.pop();
        lock.unlock();
        job();
    }
}

#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <future>
#include <memory>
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

// submit returns before the worker runs the job,
// so to copy/reference something that the worker
// can use, you must use a shared pointer.
std::future<void> ThreadPool::submit(std::function<void()> job) {
    auto task = std::make_shared<std::packaged_task<void()>>(std::move(job));
    std::future<void> task_future = task->get_future();
    {
        std::lock_guard lock(m);
        jobs.push([task] { (*task)(); });
    }
    cv.notify_one();
   return task_future;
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

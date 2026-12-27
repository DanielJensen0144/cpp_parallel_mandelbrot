#pragma once
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

class ThreadPool {
public:
    explicit ThreadPool(int num_threads);
    ~ThreadPool();
    void submit(std::function<void()> job);

private:
    void worker_loop_();

    std::queue<std::function<void()>> jobs;
    bool stopping = false;
    std::mutex m;
    std::condition_variable cv;
    std::vector<std::thread> workers;
};

#include <iostream>
#include <chrono>
#include <string>
#include <thread>
#include <mutex>
#include <queue>
#include <condition_variable>

int main() {
    std::queue<std::string> mail;
    bool closed = false;
    std::mutex m;
    std::condition_variable cv;

    std::thread reader([&]() {
        while (true) {
            std::unique_lock lock(m);
            cv.wait(lock, [&]() { return !mail.empty() || closed; });
            if (mail.empty()) return;
            std::string letter = std::move(mail.front());
            mail.pop();
            lock.unlock();
            std::cout << "read: " << letter << "\n";
        }
    });

    for (std::string s : {"hello", "from", "main"}) {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        {
            std::lock_guard lock(m);
            mail.push(s);
        }
        cv.notify_one();
    }

    {
        std::lock_guard lock(m);
        closed = true;
    }
    cv.notify_one();
    reader.join();
    std::cout << "done!\n";
}

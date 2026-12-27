#include <chrono>
#include <future>
#include <iostream>
#include <stdexcept>
#include <thread>

int main() {
    std::packaged_task<int()> task([] {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        return 67;
    });
    std::future<int> answer = task.get_future();
    std::thread thread_1(std::move(task)); // this invokes task
    std::cout << "Answer: " << answer.get() << "\n"; // this waits for return
    thread_1.join();

    // why do we do the long function definition? is that because we never really return a value?
    std::packaged_task<int()> bad([]() -> int { throw std::runtime_error("oops"); });
    std::future<int> result = bad.get_future();
    std::thread thread_2(std::move(bad));
    try {
        result.get();
    } catch (const std::exception& e) {
        std::cout << "Caught: " << e.what() << "\n";
    }
    thread_2.join();
}

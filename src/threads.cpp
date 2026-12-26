#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <functional>

void work(int id, int& out) {
    // Pretend to be busy
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // write to reference
    out = id * id;
}

int main() {
    int hw = std::thread::hardware_concurrency();
    if (hw == 0) hw = 4;
    std::cout << "Hardware threads: " << hw << '\n';

    std::vector<int> results(hw); // reserves 4 sizeof(int)s of memory
    std::vector<std::thread> threads;

    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < hw; ++i)
        // std::ref() inits an auto reference
        // we need to do this because when you initialize a thread,
        // the values are simply copied, ignoring the signature
        // of work, taking a reference int.
        threads.emplace_back(work, i, std::ref(results[i]));

    for (auto& t : threads) t.join();
    std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - start;

    for (int r : results) std::cout << r << ' ';
    std::cout << "\ntook " << ms.count() << " ms\n";
}

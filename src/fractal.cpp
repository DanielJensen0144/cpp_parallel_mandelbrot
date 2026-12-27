#include <iostream>
#include <fstream>
#include <chrono>
#include <functional>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include "parallel.hpp"

// constant expressions (evaluated at compile-time)
constexpr int W = 1200, H = 800, MAX_ITER = 1000, NUM_THREADS = 4, GRAIN_SIZE = 8;

// How many steps until this pixel's point "escapes"? MAX_ITER means never.
int escape_time(int px, int py) {
    double cr = -2.0 + 3.0 * px / W, ci = -1.0 + 2.0 * py / H;
    double zr = 0.0, zi = 0.0;

    int i = 0;
    while (i < MAX_ITER && zr * zr + zi * zi < 4.0) { // < max_iter and not blown up (|z| >= 4.0)
        double next_r = zr * zr - zi * zi + cr;
        zi = 2 * zr * zi + ci;
        zr = next_r;
        ++i;
    }
    return i;
}

// histogram

std::vector<int> serial_hist(const std::vector<int>& serial) {
    std::vector<int> hist(MAX_ITER + 1);
    for (int it : serial) ++hist[it];
    return hist;
}

std::vector<int> mutex_hist(const std::vector<int>& serial, int num_threads) {
    std::vector<int> hist(MAX_ITER+1);
    std::mutex m;

    std::function<void(int, int)> work = [&](int begin, int end) {
        for (int i = begin; i < end; ++i) {
            std::lock_guard lock(m);
            ++hist[serial[i]];
        }
    };

    parallel_chunks(W*H, num_threads, work);
    return hist;
}

std::vector<int> atomic_hist(const std::vector<int>& serial, int num_threads) {
    std::vector<std::atomic<int>> hist(MAX_ITER+1);

    std::function<void(int, int)> work = [&](int begin, int end) {
        for (int i = begin; i < end; ++i)
            ++hist[serial[i]];
    };

    parallel_chunks(W*H, num_threads, work);
    return std::vector<int>(hist.begin(), hist.end());
}

std::vector<int> merge_hist(const std::vector<int>& serial, int num_threads) {
    std::vector<std::atomic<int>> hist(MAX_ITER+1);

    std::function<void(int, int)> work = [&](int begin, int end) {
        std::vector<int> local(MAX_ITER+1);
        for (int i = begin; i < end; ++i)
            ++local[serial[i]];

        for (int i = 0; i < MAX_ITER+1; ++i)
            hist[i] += local[i];
    };

    parallel_chunks(W*H, num_threads, work);
    return std::vector<int>(hist.begin(), hist.end());
}

std::vector<int> grain_hist(const std::vector<int>& serial, int num_threads) {
    std::vector<std::atomic<int>> hist(MAX_ITER+1);

    std::function<void(int, int)> work = [&](int begin, int end) {
        std::vector<int> local(MAX_ITER+1);
        for (int i = begin; i < end; ++i)
            ++local[serial[i]];

        for (int i = 0; i < MAX_ITER+1; ++i)
            hist[i] += local[i];
    };

    parallel_dynamic(W*H, num_threads, GRAIN_SIZE, work);
    return std::vector<int>(hist.begin(), hist.end());
}

// histogram shades the picture so it becomes a little nicer-looking
void save_histogram_pgm(const std::string& path,
                        const std::vector<int>& iters,
                        const std::vector<int>& hist)
{
    std::vector<double> shade(MAX_ITER + 1, 0.0);
    double escaped = W * H - hist[MAX_ITER], seen = 0;

    for (int i = 0; i < MAX_ITER; ++i) {
        seen += hist[i];
        shade[i] = 255.0 * seen / escaped;
    }

    std::ofstream out(path, std::ios::binary);
    out << "P5\n" << W << " " << H << "\n255\n";
    for (int t : iters) out.put(static_cast<char>(shade[t]));
}

void render_rows(std::vector<int>& iters, int y_begin, int y_end) {
    for (int y = y_begin; y < y_end; ++y) {
        for (int x = 0; x < W; ++x)
            iters[y * W + x] = escape_time(x, y);
    }
}

void save_pgm(const std::string& path, const std::vector<int>& iters) {
    std::ofstream out(path, std::ios::binary);
    out << "P5\n" << W << " " << H << "\n255\n";
    for (int it : iters) {
        // appends pixel value with support [0, 255]
        out.put(it == MAX_ITER ? 0 : static_cast<char>(std::min(255, 20 * it)));
    }
}

double time_ms(const std::function<void()>& f) {
    auto start = std::chrono::steady_clock::now();
    f();
    return std::chrono::duration<double, std::milli>
        (std::chrono::steady_clock::now() - start).count();
}

int main() {
    std::cout << std::fixed << std::setprecision(3);

    std::vector<int> serial(W * H);
    auto render = [&](int begin, int end) { render_rows(serial, begin, end); };

    double chunks_ms = time_ms([&]() { parallel_chunks(H, 8, render); });
    double dynamic_ms = time_ms([&]() { parallel_dynamic(H, 8, GRAIN_SIZE, render); });


    std::cout << "Rendering  (chunks): " << chunks_ms << " ms\n";
    std::cout << "Rendering (dynamic): " << dynamic_ms << " ms\n";
    save_pgm("fractal.pgm", serial);

    // histogram
    std::vector<int> phist = merge_hist(serial, NUM_THREADS);

    // double serial_ms = time_ms([&]() { shist = serial_hist(serial); });
    // double mutex_ms = time_ms([&]() { mhist = mutex_hist(serial, NUM_THREADS); });
    // double atomic_ms = time_ms([&]() { ahist = atomic_hist(serial, NUM_THREADS); });
    // double merge_ms = time_ms([&]() { phist = merge_hist(serial, NUM_THREADS); });
    // double grain_ms = time_ms([&]() { ghist = grain_hist(serial, NUM_THREADS); });

    // // serial (safe)
    // std::cout << "Serial: (time=" << serial_ms << "ms) ";
    // for (int i = 1; i < 1001; i += 50) std::cout << shist[i] << ' ';

    // // parallel (no lock, unsafe)
    // std::cout << "\nMutex : (time=" << mutex_ms << "ms) ";
    // for (int i = 1; i < 1001; i += 50) std::cout << mhist[i] << ' ';

    // // parallel (no lock, unsafe)
    // std::cout << "\nAtomic: (time=" << atomic_ms << "ms) ";
    // for (int i = 1; i < 1001; i += 50) std::cout << ahist[i] << ' ';

    // // parallel (no lock, unsafe)
    // std::cout << "\nMerge : (time=" << merge_ms << "ms) ";
    // for (int i = 1; i < 1001; i += 50) std::cout << phist[i] << ' ';

    // // parallel (no lock, unsafe) (grained)
    // std::cout << "\nAtomic: (time=" << grain_ms << "ms) ";
    // for (int i = 1; i < 1001; i += 50) std::cout << ghist[i] << ' ';
    // std::cout << "\n\n";

    // std::cout << "Merge for different thread counts:\n";
    // for (int num_threads=1; num_threads <= 64; num_threads*=2) {
    //     merge_ms = time_ms([&]() { phist = merge_hist(serial, num_threads); });
    //     std::cout << "Merge (n=" << num_threads << "): (time=" << merge_ms << "ms) ";
    //     for (int i = 1; i < 1001; i += 50) std::cout << phist[i] << ' ';
    //     std::cout << '\n';
    // }

    save_histogram_pgm("histogram.pgm", serial, phist);
}

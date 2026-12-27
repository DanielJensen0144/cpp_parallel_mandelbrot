#include <iostream>
#include <fstream>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include <algorithm>
#include <iomanip>

// constant expressions (evaluated at compile-time)
constexpr int W = 1200, H = 800, MAX_ITER = 1000, NUM_THREADS = 4;

// Parallelizes work into chunks that each thread can compute
void parallel_chunks(int n, int num_threads, const std::function<void(int, int, int)>& f) {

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
        threads.emplace_back(std::ref(f), chunk_partition[t], chunk_partition[t+1], t);

    for (auto& t : threads)
        t.join();
}

std::vector<int> sum_cols(const std::vector<std::vector<int>>& matrix) {
    int height = matrix.size(), length = matrix[0].size();
    std::vector<int> sums(length);

    for (int h = 0; h < height; ++h) {
        for (int l = 0; l < length; ++l) {
            sums[l] += matrix[h][l]; // good locality?
        }
    }

    return sums;
}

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

// stop sharing hist
std::vector<int> parallel_hist(const std::vector<int>& serial, int num_threads) {
    std::vector<std::vector<int>> hists(num_threads, std::vector<int>(MAX_ITER+1, 0));

    std::function<void(int, int, int)> work = [&](int begin, int end, int t) {
        for (int i = begin; i < end; ++i)
            ++hists[t][serial[i]];
    };

    parallel_chunks(W*H, num_threads, work);
    std::vector<int> hist = sum_cols(hists);

    return hist;
}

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
    double base = time_ms([&]() { render_rows(serial, 0, H); });
    std::cout << "Rendering: " << base << " ms\n";
    save_pgm("fractal.pgm", serial);

    // histogram
    std::vector<int> shist, phist;
    double serial_ms = time_ms([&]() { shist = serial_hist(serial); });
    double parallel_ms = time_ms([&]() { phist = parallel_hist(serial, NUM_THREADS); });

    // serial (safe)
    std::cout << "Serial:   (time=" << serial_ms << "ms) ";
    for (int i = 1; i < 1001; i += 50) std::cout << shist[i] << ' ';

    // parallel (no lock, unsafe)
    std::cout << "\nParallel: (time=" << parallel_ms << "ms) ";
    for (int i = 1; i < 1001; i += 50) std::cout << phist[i] << ' ';
    std::cout << "\n\n";

    for (int num_threads=1; num_threads <= 64; num_threads*=2) {
        parallel_ms = time_ms([&]() { phist = parallel_hist(serial, num_threads); });
        std::cout << "Parallel (n=" << num_threads << "): (time=" << parallel_ms << "ms) ";
        for (int i = 1; i < 1001; i += 50) std::cout << phist[i] << ' ';
        std::cout << '\n';
    }

    // save_histogram_pgm();
}

#include <iostream>
#include <fstream>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include <algorithm>

// constant expressions (evaluated at compile-time)
constexpr int W = 1200, H = 800, MAX_ITER = 1000;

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
    std::vector<int> serial(W * H);
    double base = time_ms([&]() { render_rows(serial, 0, H); });
    std::cout << "serial: " << base << " ms\n";
    save_pgm("fractal.pgm", serial);
}

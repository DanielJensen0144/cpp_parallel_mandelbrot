#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <vector>
#include "pool.hpp"

constexpr int W = 2560, H = 1664, MAX_ITER = 5000, FRAMES = 1200, NUM_WORKERS = 8;

struct View { double cx, cy, width; };      // center of image and how wide it is

int escape_time(int px, int py, const View& v) {
    double cr = v.cx + v.width * (px - W / 2.0) / W;
    double ci = v.cy + v.width * (py - H / 2.0) / H;
    double zr = 0, zi = 0;
    int i = 0;
    while (i < MAX_ITER && zr*zr + zi*zi <= 4.0) {
        double next = zr*zr - zi*zi + cr;
        zi = 2*zr*zi + ci;
        zr = next;
        ++i;
    }
    return i;
}

void render_rows(std::vector<int>& iters, const View& v, int y_begin, int y_end) {
    for (int y = y_begin; y < y_end; ++y)
        for (int x = 0; x < W; ++x)
            iters[y * W + x] = escape_time(x, y, v);
}

void save_frame(int frame, const std::vector<int>& iters) {
    char path[32];
    std::snprintf(path, sizeof path, "./frames/frame_%03d.pgm", frame);
    std::ofstream out(path, std::ios::binary);
    out << "P5\n" << W << " " << H << "\n255\n";
    for (int it : iters)
        out.put(it == MAX_ITER ? 0 : static_cast<char>(127.5 + 127.5 * std::sin(0.15 * it)));
}

int main(int argc, char** argv) {
    int frames;
    if (argc == 2) 
        frames = std::stoi(argv[1]);
    else
        frames = FRAMES;

    std::vector<int> iters(W*H);

    auto start = std::chrono::steady_clock::now();
    {
        ThreadPool pool(NUM_WORKERS);

        for (int f = 0; f < frames; ++f) {
            View v{-0.743643887037158704752, 0.131825904205311970493, 3.0 * std::pow(0.975, f)};
            for (int h = 0; h < H / 8; ++h) // assume H divisible by 8
                pool.submit([&, v, h] { render_rows(iters, v, h*8, (h+1)*8); });
            pool.submit([&, f] {save_frame(f, iters); });
        }
    }
    std::chrono::duration<double> s = std::chrono::steady_clock::now() - start;
    std::cout << FRAMES << " frames in " << s.count() << " s\n";
}

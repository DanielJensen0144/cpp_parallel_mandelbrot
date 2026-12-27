#include <iostream>
#include <vector>
#include <functional>
#include <algorithm>
#include "parallel.hpp"

int main() {
    for (int n : {0, 3, 10, 1003}) {
        // n elements each set to 0
        std::vector<int> hits(n, 0);

        // [&] makes references to all used external lvalues
        parallel_chunks(n, 4, [&](int begin, int end) {
            for (int i = begin; i < end; ++i) ++hits[i];
        });

        bool ok = std::all_of(hits.begin(), hits.end(), [](int h) { return h == 1; });
        std::cout << "n=" << n << (ok ? " ok\n" : " FAIL\n");
    }
}

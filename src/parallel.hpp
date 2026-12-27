#pragma once
#include <functional>

void parallel_chunks(int n, int num_threads, const std::function<void(int, int)>& f);

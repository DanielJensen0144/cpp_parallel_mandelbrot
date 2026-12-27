#pragma once
#include <functional>

void parallel_chunks(int n, int num_threads, const std::function<void(int, int)>& f);
void parallel_dynamic(int n, int num_threads, int grain, const std::function<void(int, int)>& f);

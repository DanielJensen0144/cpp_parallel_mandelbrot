# Parallelized Mandelbrot Renderer in C++
Fractal rendering project to teach myself about concurrency and threading in C++.

## Credit Goes to Claude
This is a learn-by-building project that Claude has come up with for me, so I will keep this repo private.

The idea is to make a parallelized fractal renderer – a project which will encounter many juicy problems in multi-threading such as the fact that some regions are harder to render than others.

## Usage
```
>>> ./fractal
>>> serial 440.90 ms

>>> open fractal.pgm // opens the outputted mandelbrot rendering
```


## Seven Stages

The project has been broken up into 7 core stages that each teach a lesson.

### 1. Launch & Join
In this section, I implemented `threads.cpp` and `test_parallel_chunks.cpp`, which taught the basic usage and syntax of a `std::thread` object.

This section also serves as an intro to parallel computing, as you implement the `parallel_chunks(int n, int num_threads, std::function<void(int, int)>& f)` function, in which you partition the range [0,n) into `num_threads` chunks of mostly equal size, and then break up the work into chunks before launching the sections in threads and joining in the end.

##### Key Lines

```cpp
    std::vector<std::thread> threads;
    threads.reserve(num_threads);
    for (int i = 0; i < num_threads; ++i)
        threads.emplace_back(std::ref(f), chunk_partition[i], chunk_partition[i+1]);
```

### 2. Render The Fractal
In this section, I learned how to implement the Mandelbrot Fractal. First by learning a little about the mathematical update rule `z <- z^2 + c`, and then implementing it in `fractal.cpp`, timing how long it takes to produce the output file `fractal.pgm`.

##### Key Lines

```cpp
int get_iter(int px, int py) {
    double cr = -2.0 + 3.0*px/W, ci = -1.0 + 2.0*py/H;
    double zr = 0.0, zi = 0.0;

    int i = 0;
    while (i < MAX_ITER && zr*zr + zi*zi < 4.0) {
        double next = zr*zr - zi*zi + cr;
        zi = 2*zr*zi + ci;
        zr = next;
        ++i;
    }
    return i;
}
```

This section also served the secondary purpose of introducing me to a *constant expression*, in which I finally learned the true value of `const`s and `constexpr`s, i.e., that they are expressions used for *compile-time programming*.

### 3. Color The Histogram
This section starts out by teaching about the *data race* between threads in `race.cpp`. Then solves it by introducing the `std::mutex` and `std::lock_guard` data types, which act as a key and locks respectively.

### Key Lines

```cpp
    int multiples = 0;
    std::mutex m;

    ...

    if (i % 3 == 0) {
        std::lock_guard(m); // Locks multiples in place
        ++multiples;
    }
```

For the main exercise of this section, I implemented a histogram using serial counting and parallel counting in three ways:

- sharing, without locks
- sharing, with locks
- non-sharing

I also learned that I had made a mistake in my implementation of `parallel_chunks()` when calculating the chunk partition.

### Key Lines

```cpp
std::vector<int> sum_cols(const std::vector<std::vector<int>>& matrix) {
    int height = matrix.size(), length = matrix[0].size();
    std::vector<int> sums(length);

    for (int h = 0; h < height; ++h)
        for (int l = 0; l < length; ++l) sums[l] += matrix[h][l];

    return sums;
}

...

std::vector<std::vector<int>> hists(num_threads, std::vector<int>(MAX_ITER+1));

std::function<void(int, int, int)> work = [&](int begin, int end, int t) {
    for (int i = begin; i < end; ++i) {
        ++hists[t][i];
    }
}

std::vector<int> hist = sum_cols(hists);
```


### 4. Optimizing the counter


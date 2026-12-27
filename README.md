# Parallelized Mandelbrot Renderer in C++
Fractal rendering project to teach myself about concurrency and threading in C++.

## Credit Goes to Claude
This is a learn-by-building project that Claude has come up with for me, so I will keep this repo private.

The idea is to make a parallelized fractal renderer – a project which will encounter many juicy problems in multi-threading such as the fact that some regions are harder to render than others.

## Usage
```
// compile files
>>> make
>>> ...
    ...
    ...


// render static image
>>> ./fractal
>>> serial 440.90 ms

>>> open fractal.pgm


// render video zooming in
>>> ./zoom
>>> 500 frames in 26.5949 s

>>> ./make_video.sh [then pres 'y' for yes if prompted]
>>> ...
    ...
    ...

>>> open zoom.mp4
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

![Mandelbrot fractal](src/fractal.png)

### 3. Color The Histogram
This section starts out by teaching about the *data race* between threads in `race.cpp`. Then solves it by introducing the `std::mutex` and `std::lock_guard` data types, which act as a key and locks respectively.

##### Key Lines

```cpp
int multiples = 0;
std::mutex m;

...

if (i % 3 == 0) {
    std::lock_guard(m); // Locks multiples in place
    ++multiples;
}
```

For the main exercise of this section, I implemented a histogram using serial counting and parallel counting with and without locks.

I also learned that I had made a mistake in my implementation of `parallel_chunks()` when calculating the chunk partition.


### 4. Optimizing The Counter
In this section, I learned about different ways of parallelizing the histogram count. The way I did this was by exploring four (technically five) different ways of computing the histogram:

- serial
- mutex-sharing
- atomic-sharing
- non-sharing(mutex/atomic)

This section also produces `fractal.cpp`, but this time I modulized `parallel_chunks()` into a `parallel.hpp` header file and an implementation `parallel.cpp`.

##### Key Lines

```cpp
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
```

This was by far the fastest version, as I had expected.


### 5. Balancing The Load
This section explores *dynamic thread scheduling*, which is a technique to balance the load of each thread.

An example is having three and 18 jobs of expected runtimes 6x 10ms, 6x 200ms, 6x 10ms.

Chunking this joblist across three threads would mean that two threads finish in \~60ms, while the last takes \~1200ms, the threading operation would take \~1200ms in total... very slow considering a that 1320ms / 3 threads = 440ms / thread.

By graining the jobs into the 18 jobs we see instead, every thread takes the jobs dynamically, and in this case it is likely that every thread finishes 4 fast jobs and 2 slow jobs, 440ms / thread.

##### Key Lines

```cpp
    // void f(int begin, int end);
    std::atomic<int> next = 0;
    auto worker = [&]() {
        while (true) {
            int job_id = next++;
            if (job_id >= n_jobs) return;
            f(jobs[job_id], jobs[job_id+1]);
        }
    };

    std::vector<std::thread> threads;
    for (int t = 0; t < num_threads; ++t)
        threads.emplace_back(worker);

    for (auto& t : threads) t.join();
```

Lastly, this lesson teaches when to use grains and when not to. For some tasks, each unit of work is roughly as easy. For some tasks each unit of work is too small to return any improvements by dynamically scheduling the work between the threads. This was the case of the histogram.

However, for the rendering, graining did show improvement, as the black columns took considerable more work than other columns.


### 6. Building The Thread Pool
This section is as it sounds. We build the thread pool – a pool of ready workers who take on jobs in a queue until all jobs are done, then return to an idle state and close.

This section also gave me some practice implementing classes.

##### Key Lines

```cpp
void ThreadPool::worker_loop_() {
    while (true) {
        std::unique_lock lock(m);
        cv.wait(lock, [this] { return !jobs.empty() || stopping; });
        if (jobs.empty()) return;
        std::function<void()> job = std::move(jobs.front());
        jobs.pop();
        lock.unlock();
        job();
    }
}
```

I also learned a bit more about locks, as well as learning about condition variables and scope.

This section produces files `mailbox.cpp`, `pool.cpp`, `pool.hpp`, `test_pool.cpp`.


### 7. Rendering The Zoom Animation
In this final section, we are introduced the `std::future<>` object and `std::packaged_task<>` object, which are methods to asynchronously invoke tasks as well as get their returns.

##### Key Lines

```cpp
    {
        ThreadPool pool(10);

        for (int f = 0; f < frames; ++f) {
            for (int h = 0; h < H/8; ++h) // assume H divisible by 8
                pool.submit([&iters, v, f] { render_rows(iters, v, h*8, (h+1)*8); });
            pool.submit([&iters, f] { save_frame(f, iters); });
        }
    }
```

In the end, you implement the `ThreadPool` object to parallelize the rendering and writing of frames to ultimately produce the fractal zooming animation `zoom.mp4` in the end.

This lesson produces files `future.cpp`, `zoom.cpp`, `zoom.mp4`, `./make_video.sh`.

[![Mandelbrot zoom animation](src/zoom.gif)](src/zoom.mp4)

*Sped-up preview (2x) of the first 12 seconds; click for the full video.*


## The end.
Feel free to implement this project too, or to share your own `/learn-by-building` projects.

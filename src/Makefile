CC = g++
CFLAGS = -std=c++20 -Wall -Wextra -pthread -O2

all: threads test_parallel_chunks fractal race atomic tickets

threads: threads.cpp
	$(CC) $(CFLAGS) -o threads threads.cpp

test_parallel_chunks: test_parallel_chunks.cpp parallel.cpp parallel.hpp
	$(CC) $(CFLAGS) -o test_parallel_chunks test_parallel_chunks.cpp parallel.cpp

fractal: fractal.cpp parallel.cpp parallel.hpp
	$(CC) $(CFLAGS) -o fractal fractal.cpp parallel.cpp -fsanitize=thread

race: race.cpp
	$(CC) $(CFLAGS) -o race race.cpp -fsanitize=thread

atomic: atomic.cpp
	$(CC) $(CFLAGS) -o atomic atomic.cpp

tickets: tickets.cpp
	$(CC) $(CFLAGS) -o tickets tickets.cpp

clean:
	rm -rf *.dSYM test threads test_parallel_chunks fractal race atomic tickets

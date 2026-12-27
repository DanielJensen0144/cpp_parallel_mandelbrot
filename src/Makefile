CC = g++
CFLAGS = -std=c++20 -Wall -Wextra -pthread -O2

all: threads test_parallel_chunks fractal race

threads: threads.cpp
	$(CC) $(CFLAGS) -o threads threads.cpp

test_parallel_chunks: test_parallel_chunks.cpp
	$(CC) $(CFLAGS) -o test_parallel_chunks test_parallel_chunks.cpp

fractal: fractal.cpp
	$(CC) $(CFLAGS) -o fractal fractal.cpp

race: race.cpp
	$(CC) $(CFLAGS) -o race race.cpp -fsanitize=thread



clean:
	rm -rf *.dSYM test threads test_parallel_chunks fractal race

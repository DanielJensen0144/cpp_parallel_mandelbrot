CC = g++
CFLAGS = -std=c++20 -Wall -Wextra -pthread -O2

all: threads test_parallel_chunks fractal race atomic tickets mailbox test_pool futures zoom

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

mailbox: mailbox.cpp
	$(CC) $(CFLAGS) -o mailbox mailbox.cpp

test_pool: test_pool.cpp pool.cpp pool.hpp
	$(CC) $(CFLAGS) -o test_pool test_pool.cpp pool.cpp

futures: futures.cpp
	$(CC) $(CFLAGS) -o futures futures.cpp

zoom: zoom.cpp pool.cpp pool.hpp
	$(CC) $(CFLAGS) -o zoom zoom.cpp pool.cpp

clean:
	rm -rf *.dSYM test threads test_parallel_chunks fractal race atomic tickets mailbox test_pool futures zoom

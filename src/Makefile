CC = g++
CFLAGS = -std=c++20 -Wall -Wextra -pthread -O2

all: threads test_parallel_chunks

threads: threads.cpp
	$(CC) $(CFLAGS) -o threads threads.cpp

test_parallel_chunks: test_parallel_chunks.cpp
	$(CC) $(CFLAGS) -o test_parallel_chunks test_parallel_chunks.cpp


clean:
	rm -rf threads test_parallel_chunks *.dSYM

# Makefile for UNIX systems

C++FLAGS = -g -L./
#C++FLAGS = -g +w -L./
CC = g++

all: libmemo.a memoize examples

# Note: Of course these aren't needed to use the tool, but they are a
#       useful place to start

examples: sample-fast sample-slow fib-normal fib-memo features matrix matrix-memo

libmemo.a: Memo-Fn.o
	ar -r libmemo.a Memo-Fn.o

Memo-Fn.o: Memo-Fn.C Memo-Fn.h
	$(CC) -c Memo-Fn.C $(C++FLAGS)

memoize: memoize.o 
	$(CC) -o memoize memoize.o

memoize.o: memoize.C
	$(CC) -c memoize.C $(C++FLAGS)

# First (easy) example
sample-slow: sample.C
	$(CC) -o sample-slow sample.C $(C++FLAGS)

sample-fast: sample.C Memo-Fn.o
	memoize sample.C
	$(CC) -o sample-fast sample.C.memoized.C $(C++FLAGS) Memo-Fn.o

# Timing test (still of fib)
fib-normal: fib.C time-fib.C
	$(CC) -o fib-normal time-fib.C fib.C -DNOMEMO

fib-memo: fib.C time-fib.C memoize libmemo.a
	touch fib.C.memoized.C
	touch time-fib.C
	memoize fib.C
	$(CC) -o fib-memo fib.C.memoized.C time-fib.C $(C++FLAGS) -lmemo

# Demonstrating features
features: features.C Memo-Fn.o
	memoize features.C
	$(CC) -o features features.C.memoized.C $(C++FLAGS) -lmemo

# Matrix Chain multiply (example using arrays)
matrix: matrix.C
	$(CC) -o matrix matrix.C

matrix-memo: matrix.C memoize libmemo.a
	touch matrix.C.memoized.C
	memoize matrix.C
	$(CC) -o matrix-memo matrix.C.memoized.C $(C++FLAGS) -lmemo


# blank line
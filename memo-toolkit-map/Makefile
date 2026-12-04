# Makefile for UNIX systems

CXXFLAGS = -g -L\.

all: libmemo.a memoize examples

# Note: Of course these aren't needed to use the tool, but they are a
#       useful place to start

examples: sample-fast sample-slow fib-normal fib-memo features matrix matrix-memo

libmemo.a: Memo-Fn.o
	ar -r libmemo.a Memo-Fn.o

Memo-Fn.o: Memo-Fn.C Memo-Fn.h
	$(CXX) -c $(CXXFLAGS) Memo-Fn.C

memoize: memoize.o 
	$(CXX) -o memoize memoize.o

memoize.o: memoize.C
	$(CXX) -c memoize.C $(CXXFLAGS)

# First (easy) example
sample-slow: sample.C
	$(CXX) -o sample-slow sample.C $(CXXFLAGS)

sample-fast: sample.C Memo-Fn.o
	./memoize sample.C
	$(CXX) -o sample-fast sample.C.memoized.C $(CXXFLAGS) Memo-Fn.o

# Timing test (still of fib)
fib-normal: fib.C time-fib.C
	$(CXX) -o fib-normal time-fib.C fib.C -DNOMEMO

fib-memo: fib.C time-fib.C memoize libmemo.a
	touch fib.C.memoized.C
	touch time-fib.C
	./memoize fib.C
	$(CXX) -o fib-memo fib.C.memoized.C time-fib.C $(CXXFLAGS) -lmemo

# Demonstrating features
features: features.C Memo-Fn.o
	./memoize features.C
	$(CXX) -o features features.C.memoized.C $(CXXFLAGS) -lmemo

# Matrix Chain multiply (example using arrays)
matrix: matrix.C
	$(CXX) -o matrix matrix.C

matrix-memo: matrix.C memoize libmemo.a
	touch matrix.C.memoized.C
	./memoize matrix.C
	$(CXX) -o matrix-memo matrix.C.memoized.C $(CXXFLAGS) -lmemo


tidy:
	rm -f *.o

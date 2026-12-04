// -----------------------------------------------------------------
// Here is a very simple example to use the memoization toolkit.
//
// If you compile and run this file, it will run slowly
//  (e.g. CC -o sample-slow sample.C)
//
// If instead you memoized this file (producing sample.C.memoized.C
//     % memoize sample.C
//     % CC -o sample-fast sample.C.memoized.C Memo-Fn.o
//
// You will find a big performance difference.  You must first build
// the Memo-Fn supporting library (Memo-Fn.o)
// -----------------------------------------------------------------

#include <iostream>

using namespace std;

// MEMOIZE

unsigned long Fib (int n)
{
	if (n <= 2) return 1;
	else return (Fib(n-1) + Fib(n-2));
}

int main ( int argc, char **argv)
{
	for(int i=0; i<40; i++)
	{
		cout << "Fib of " << i << " is " << Fib(i) << endl;
	}
	return 0;
}

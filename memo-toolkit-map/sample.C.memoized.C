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

#include "Memo-Fn.h"
#include <string>
using namespace std;
unsigned long  Fib_Original (int n);

unsigned long  Fib (int n) {
  static size_t argsizes[] = {sizeof( n), };
  static string func = "Fib";
  static Memo_Fn mf( func, 1, argsizes, sizeof(unsigned long ));
  static char *args = new char [mf._argsize];
  if (!mf.On_p())
    return Fib_Original( n);
  Copy_Args(args, 1, sizeof( n), (char *) (&  n));
  Memo_Node *np = mf.Gethash(args);
  if (np) {
    return (* ((unsigned long  *) np->value));
  } else {
    char *newargs = new char [mf._argsize];
    memcpy(newargs, args, mf._argsize);
    unsigned long  New_Output = Fib_Original( n);
    return (* (unsigned long  *) ((mf.Puthash(newargs, (char *) (& New_Output)))->value));
  }
}

unsigned long  Fib_Original (int n) {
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

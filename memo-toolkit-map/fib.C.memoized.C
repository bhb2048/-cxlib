// Fibonacci numbers

#include "Memo-Fn.h"
#include <string>
using namespace std;
unsigned long  Fib_Original (unsigned long n);

unsigned long  Fib (unsigned long n) {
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

unsigned long  Fib_Original (unsigned long n) {
	if (n <= 2) return 1;
	else return (Fib(n-1) + Fib(n-2));
}


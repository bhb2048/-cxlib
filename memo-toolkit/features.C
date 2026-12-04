// ---------------------------------------------------------------------------
// Caching is good, but some functions are so expensive to compute that we
// would like to store the results to disk (and be able to reload them).
// Also it would be nice to be able to turn memoization on and off again
// and to be able to clear the cache sometimes.  Here's a example of these
// features.
//
// Note: Since a string is being used to lookup the Memo_Fn object, you
// should be careful typing in the function name.
// ---------------------------------------------------------------------------

// We are going to use some specific functions in the memoization library
// so the following include is needed.

#include <iostream.h>
#include "Memo-Fn.h"

unsigned long Fib (int n);       // Prototype for Fib

int main () {
  // First compute some novel results (Big Fibs)
  cerr << "\nComputing some fibonacci numbers\n";
  for (int i=50; i<60; i++)
    Fib(i);

  // To write the cache to disk in the file "Fib.data"
  // (Note: you can set a MEMO_DIR environment variable to
  //  control where these files get written to and read from)
  cerr << "\nWriting the cache to disk...\n";
  Memo_Fn::Store_Table("Fib");

  // To print information about the cache
  cerr << "\nPrinting information about the cache\n";
  Memo_Fn::Print_Summary("Fib");

  // To clear the cache!
  cerr << "\nDestroying the cache\n";
  Memo_Fn::Clear_Table("Fib");

  // To print information about the cache (after it is destroyed!)
  cerr << "\nPrinting information about the cache (after destroying it)\n";
  Memo_Fn::Print_Summary("Fib");
  
  // To read the cache back in disk
  cerr << "\nRestoring the cache from disk\n";
  Memo_Fn::Restore_Table("Fib");

  // To print information about the cache
  cerr << "\nPrinting information about the cache (after reloading)\n";
  Memo_Fn::Print_Summary("Fib");

  // Suppose you want to temporarily disable memoization and
  // call the original function.
  Memo_Fn::Off("Fib");
  cerr << "\nComputing Fib(35) the slow way\n";
  cerr << "\tFib of 35 is " << Fib(35) << endl;

  Memo_Fn::On("Fib");       // resumes using the memoized function
  cerr << "\nComputing Fib(35) the fast way\n";
  cerr << "\tFib of 35 is " << Fib(35) << endl;

  return 0;
}


// -----------------------------------------------------------------
// Same fib example
  
// MEMOIZE

unsigned long Fib (int n) {
   if (n <= 2) return 1;
   else return (Fib(n-1) + Fib(n-2));
}

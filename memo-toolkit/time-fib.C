// -----------------------------------------------------------------
// Compare the performance of memoization using a small function
// fib (which computes Fibonacci numbers using the naive recursive
// algorithm).
//
// To run the test I did:
//   CC -c fib-main.C -DNOMEMO -O
//   CC -c fib.C -O
//   CC -o fib-normal fib-main.o fib.o
//
// Running fib-normal produced the following lines on my Sun SPARC-5:
//      [30] Avg time was 0.200000 seconds.  Fib of I is 832040
//      [31] Avg time was 0.200000 seconds.  Fib of I is 1346269
//      [32] Avg time was 0.400000 seconds.  Fib of I is 2178309
//      [33] Avg time was 0.800000 seconds.  Fib of I is 3524578
//      [34] Avg time was 1.600000 seconds.  Fib of I is 5702887
//      [35] Avg time was 2.400000 seconds.  Fib of I is 9227465
//
// This established a baseline for the fib function.  I now memoized
// the function fib, recompiled, and re-ran the test.  I.e:
//   memoize fib
//   CC -c fib.C.memoized.C -O
//   CC -c fib-main.C -O
//     (Recompiling fib-main.C is needed only for this test case to get rid
//      of -DNOMEMO.  In other words, you don't normally need to recompile
//      the calling code of a memoized function, but here I'm trying to
//      demonstrate the timing differences and had to do some special stuff)
//   CC -o fib-memo fib-main.o fib.C.memoized.o Memo-Fn.o
//
// The results were:
//      [30] Avg time was 0.000800 seconds.  Fib of I is 832040
//      [31] Avg time was 0.000800 seconds.  Fib of I is 1346269
//      [32] Avg time was 0.000800 seconds.  Fib of I is 2178309
//      [33] Avg time was 0.001000 seconds.  Fib of I is 3524578
//      [34] Avg time was 0.001000 seconds.  Fib of I is 5702887
//      [35] Avg time was 0.001000 seconds.  Fib of I is 9227465
//
// So for this simple case the results are thousands of times faster.
//
// Paul McNamee
// -----------------------------------------------------------------
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#ifndef MEMO_FN_H
#include "Memo-Fn.h"
#endif

unsigned long Fib (int n);

int main () {
  clock_t start, finish, duration, tare(0);
  int i, j, rep(5000);
  unsigned long x;
#ifdef NOMEMO
  rep = 5;
#endif
  Fib(1);
#ifndef NOMEMO
  start = clock();
  for(j=0; j<rep; j++)
     Memo_Fn::Clear_Table("Fib");
  finish = clock();
  tare = finish - start;
#endif
  
  for(i=0; i<36; i++) {
    duration = 0.0;
    for (j=0; j<rep; j++) {
      start = clock();
      x = Fib(i);
#ifndef NOMEMO
      Memo_Fn::Clear_Table("Fib");
#endif
      finish = clock();
      duration += (finish - start);
    }
    printf("[%d] Avg time was %f seconds.", i, ((duration - tare)/ CLOCKS_PER_SEC)/ (double) rep);
    printf("  Fib of I is %d\n", x);
  }
   return 0;
}

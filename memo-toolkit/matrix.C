// ---------------------------------------------------------------------------
// This is an example of solving dynamic programming using automated memoization
// and seeing if the facility will support arrays.
//
// This problem is the Matrix-Chain-Multiply problem.  In the Matrix-Chain-Multiply
// problem the goals is to determine the minimal number of multiplications required
// to compute the product of several matrices (usually an optimal ordering is also
// desired as output).  This is a classic dynamic programming problem where the
// ordering of the matrices dramatically effects the calculation time.
//
// For a deeper discussion of dynamical programming, memoization, and the matrix
// chain multiply problem, see: Cormen, Leiserson, and Rivest, "Introduction to
// Algorithms", MIT Press, 1990, chapter 16.
//
//
// (c) Paul McNamee 5/96
// ---------------------------------------------------------------------------
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

// MEMOIZE

unsigned int Matrix_Chain_Cost (unsigned int p[15], unsigned int i, unsigned int j) {
  static unsigned int m[15][15] = {{0}};
  if (i == j) return 0;
  unsigned int q;
  m[i][j] = 1000000000;
  for(unsigned int k=i; k<j; k++) {
    q = Matrix_Chain_Cost(p, i, k) + Matrix_Chain_Cost(p, k+1, j) + (p[i-1] * p[k] * p[j]);
    if (q < m[i][j])
       m[i][j] = q;
  }
  return m[i][j];  
}

// Corresponds to multiplying a (30 x 35) matrix by a (35 x 15) matrix by
//   a (15 x 5) matrix ...... finally by an (8 x 7) matrix  
unsigned int testarray[15] = {30, 35, 15, 5, 10, 20, 25, 4, 29, 72, 4, 17, 9, 8, 7};

int main() {
  clock_t start, finish;
  unsigned long x;

  start = clock();
  x = Matrix_Chain_Cost(testarray, 1, 14);
  finish = clock();
  printf("Optimal Matrix Chain solution is %d\n", x);
  printf("Test of Matrix Chain took %f seconds.\n", ((double) (finish - start)) / CLOCKS_PER_SEC);

  // If we put this conditional code in, then if the memoized version was
  // compiled some summary information will be printed out.
#ifdef MEMO_FN_H
  Memo_Fn::Print_Summary("Matrix_Chain_Cost");
#endif
  return 0;
}

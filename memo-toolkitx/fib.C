// Fibonacci numbers

// MEMOIZE

unsigned long Fib (unsigned long n)
{
	if (n <= 2) return 1;
	else return (Fib(n-1) + Fib(n-2));
}

#include "gcd.h"

unsigned long	gcd(unsigned long a, unsigned long b)
{
	unsigned long	tmp;

	while (b != 0)
	{
		tmp = a % b;
		a = b;
		b = tmp;
	}
	return (a);
}

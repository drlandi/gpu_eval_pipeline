/* bug: works on int, so big values are cut */
#include "gcd.h"

unsigned long	gcd(unsigned long a, unsigned long b)
{
	int	x;
	int	y;
	int	tmp;

	x = (int)a;
	y = (int)b;
	while (y != 0)
	{
		tmp = x % y;
		x = y;
		y = tmp;
	}
	return ((unsigned long)x);
}

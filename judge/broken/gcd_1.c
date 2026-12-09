/* bug: loops forever when an argument is 0 */
#include "gcd.h"

unsigned long	gcd(unsigned long a, unsigned long b)
{
	while (a != b)
	{
		if (a > b)
			a -= b;
		else
			b -= a;
	}
	return (a);
}

/* bug: gcd(0, 0) is 1 */
#include "gcd.h"

unsigned long	gcd(unsigned long a, unsigned long b)
{
	unsigned long	tmp;

	if (a == 0 && b == 0)
		return (1);
	while (b != 0)
	{
		tmp = a % b;
		a = b;
		b = tmp;
	}
	return (a);
}

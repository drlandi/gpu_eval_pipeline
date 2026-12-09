/* bug: k is not reduced modulo n, so a large k reads outside the array */

#include "array_rotate.h"

static void	reverse_part(int *a, size_t lo, size_t hi)
{
	int	tmp;

	while (lo + 1 < hi)
	{
		tmp = a[lo];
		a[lo] = a[hi - 1];
		a[hi - 1] = tmp;
		lo++;
		hi--;
	}
}

void	array_rotate(int *a, size_t n, long k)
{
	if (a == NULL || n < 2)
		return ;
	reverse_part(a, 0, (size_t)k);
	reverse_part(a, (size_t)k, n);
	reverse_part(a, 0, n);
}

/* bug: rotates to the right instead of the left */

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
	long	r;

	if (a == NULL || n < 2)
		return ;
	r = k % (long)n;
	if (r < 0)
		r += (long)n;
	r = (long)n - r;
	reverse_part(a, 0, (size_t)r);
	reverse_part(a, (size_t)r, n);
	reverse_part(a, 0, n);
}

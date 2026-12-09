#include "clamp.h"

int	clamp(int v, int lo, int hi)
{
	int	tmp;

	if (lo > hi)
	{
		tmp = lo;
		lo = hi;
		hi = tmp;
	}
	if (v < lo)
		return (lo);
	if (v > hi)
		return (hi);
	return (v);
}

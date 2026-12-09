/* bug: v - lo overflows for extreme values */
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
	if (v - lo < 0)
		return (lo);
	if (v - hi > 0)
		return (hi);
	return (v);
}

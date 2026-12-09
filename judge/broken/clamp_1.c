/* bug: bounds are not swapped when lo > hi */
#include "clamp.h"

int	clamp(int v, int lo, int hi)
{
	if (v < lo)
		return (lo);
	if (v > hi)
		return (hi);
	return (v);
}

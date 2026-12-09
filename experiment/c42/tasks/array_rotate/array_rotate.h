#ifndef ARRAY_ROTATE_H
# define ARRAY_ROTATE_H

# include <stddef.h>

/*
** array_rotate rotates the n ints of the array a to the left, in place,
** by k positions: the element that was at index k comes first, and the
** first k elements go to the end.
**   {1, 2, 3, 4, 5} rotated by 2 gives {3, 4, 5, 1, 2}.
**
** - k may be larger than n: rotating by k is the same as rotating by
**   k modulo n.
** - k may be negative: it rotates to the right, so -1 gives
**   {5, 1, 2, 3, 4} for the array above. A negative k means the same as
**   k plus a multiple of n, so -7 is the same as 3 when n is 5.
** - k may be any long, including LONG_MIN and LONG_MAX.
** - a is NULL, or n is 0 or 1: nothing happens.
*/

void	array_rotate(int *a, size_t n, long k);

#endif

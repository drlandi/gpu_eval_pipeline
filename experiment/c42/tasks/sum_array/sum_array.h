#ifndef SUM_ARRAY_H
# define SUM_ARRAY_H

# include <stddef.h>

/*
** sum_array returns the sum of the n ints of the array a, as a long long.
** The sum must be exact even when it does not fit in an int.
**
** - a is NULL: returns 0 (whatever n is).
** - n is 0: returns 0.
*/

long long	sum_array(const int *a, size_t n);

#endif

#ifndef ARRAY_UNIQUE_SORTED_H
# define ARRAY_UNIQUE_SORTED_H

# include <stddef.h>

/*
** array_unique_sorted removes the repeated values of the array a, in place.
** The n ints of a are sorted in ascending order. After the call, the first
** values of a are the distinct values, still in ascending order, each one
** kept once, and the function returns how many there are.
**   {1, 1, 2, 2, 2, 3} becomes {1, 2, 3, ...} and the function returns 3.
** The values after the returned length can be anything.
**
** - a is NULL, or n is 0: returns 0.
*/

size_t	array_unique_sorted(int *a, size_t n);

#endif

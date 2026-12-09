#ifndef ARRAY_REVERSE_H
# define ARRAY_REVERSE_H

# include <stddef.h>

/*
** array_reverse reverses the order of the n ints of the array a, in place:
** {1, 2, 3} becomes {3, 2, 1}.
**
** - a is NULL, or n is 0 or 1: nothing happens.
*/

void	array_reverse(int *a, size_t n);

#endif

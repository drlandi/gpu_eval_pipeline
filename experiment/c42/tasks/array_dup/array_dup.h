#ifndef ARRAY_DUP_H
# define ARRAY_DUP_H

# include <stddef.h>

/*
** array_dup returns a newly malloc'd copy of the n ints of the array a.
** The caller frees it. The copy is never the same block as a.
**
** - a is NULL, or n is 0: returns NULL.
** - n * sizeof(int) does not fit in a size_t: returns NULL, without
**   calling malloc.
** - allocation failure: returns NULL.
** The input array is never modified.
*/

int	*array_dup(const int *a, size_t n);

#endif

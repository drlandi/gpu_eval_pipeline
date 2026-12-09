#ifndef MIN_MAX_H
# define MIN_MAX_H

# include <stddef.h>

/*
** min_max finds the smallest and the largest of the n ints of the array a
** and stores them in *min and *max.
**
** It returns 0 on success. It returns -1 and does not write to *min or
** *max if a is NULL, n is 0, min is NULL or max is NULL.
*/

int	min_max(const int *a, size_t n, int *min, int *max);

#endif

#ifndef UINT_TO_BINARY_H
# define UINT_TO_BINARY_H

# include <stddef.h>

/*
** uint_to_binary returns a newly malloc'd string with the binary digits
** of n, the most significant digit first and without leading zeros.
**   5 gives "101", 8 gives "1000", 0 gives "0".
** The caller frees it.
**
** - allocation failure: returns NULL.
*/

char	*uint_to_binary(unsigned long n);

#endif

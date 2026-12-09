#ifndef STR_REPEAT_H
# define STR_REPEAT_H

# include <stddef.h>

/*
** str_repeat returns a newly malloc'd string made of the string s written
** n times in a row. The caller frees it.
**
** - n is 0, or s is empty: returns an empty string (not NULL).
** - s is NULL: returns NULL.
** - The length of the result (plus the final '\0') does not fit in a
**   size_t: returns NULL, without calling malloc.
** - allocation failure: returns NULL.
** The input string is never modified, and the result is never s itself.
*/

char	*str_repeat(const char *s, size_t n);

#endif

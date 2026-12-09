#ifndef STR_REVERSE_COPY_H
# define STR_REVERSE_COPY_H

/*
** str_reverse_copy returns a newly malloc'd string with the characters of
** s in the opposite order ("abc" gives "cba"). The caller frees it.
**
** - s is empty: returns an empty string (not NULL).
** - s is NULL: returns NULL.
** - allocation failure: returns NULL.
** The input string is never modified, and the result is never s itself.
*/

char	*str_reverse_copy(const char *s);

#endif

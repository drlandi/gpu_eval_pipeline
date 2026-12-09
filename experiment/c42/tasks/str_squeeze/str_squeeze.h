#ifndef STR_SQUEEZE_H
# define STR_SQUEEZE_H

# include <stddef.h>

/*
** str_squeeze returns a newly malloc'd copy of s in which:
** - the white space at the start and at the end is removed, and
** - every run of white space inside is replaced by one single space.
** White space means ' ', '\t', '\n', '\v', '\f' and '\r'.
**   "  hello \t\n world  " gives "hello world".
** The caller frees the result.
**
** - s is empty, or only white space: returns an empty string (not NULL).
** - s is NULL: returns NULL.
** - allocation failure: returns NULL.
** The input string is never modified, and the result is never s itself.
*/

char	*str_squeeze(const char *s);

#endif

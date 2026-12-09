#ifndef STR_INTERLEAVE_H
# define STR_INTERLEAVE_H

/*
** str_interleave returns a newly malloc'd string made by taking one
** character from a, then one from b, then the next one from a, and so on.
** When one string runs out, the rest of the other one is added at the end.
**   ("abc", "123") gives "a1b2c3"
**   ("ab", "1234") gives "a1b234"
**   ("abcd", "12") gives "a1b2cd"
** The caller frees the result.
**
** - a or b is empty: the result is a copy of the other one.
** - a or b is NULL: returns NULL.
** - allocation failure: returns NULL.
** The input strings are never modified.
*/

char	*str_interleave(const char *a, const char *b);

#endif

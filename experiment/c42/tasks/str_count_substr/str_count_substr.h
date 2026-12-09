#ifndef STR_COUNT_SUBSTR_H
# define STR_COUNT_SUBSTR_H

# include <stddef.h>

/*
** str_count_substr returns how many times the string needle appears in the
** string hay. Appearances may overlap: "aa" appears 3 times in "aaaa".
**
** - needle is empty: returns 0.
** - hay or needle is NULL: returns 0.
** - needle is longer than hay: returns 0.
*/

size_t	str_count_substr(const char *hay, const char *needle);

#endif

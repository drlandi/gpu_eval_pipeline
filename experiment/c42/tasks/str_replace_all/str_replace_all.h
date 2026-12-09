#ifndef STR_REPLACE_ALL_H
# define STR_REPLACE_ALL_H

# include <stddef.h>

/*
** str_replace_all returns a newly malloc'd string: a copy of s in which
** every occurrence of the string from is replaced by the string to.
** The caller frees the result.
**
** - The occurrences are found from left to right and never overlap: after
**   a match, the search goes on right after it.
**     ("aaa", "aa", "b") gives "ba"      (one match, then "a" is left)
**     ("aaaa", "aa", "b") gives "bb"
**     ("hello world", "o", "0") gives "hell0 w0rld"
** - The replacement text is never searched again.
**     ("a", "a", "aa") gives "aa"        (it does not loop)
**     ("abab", "ab", "abab") gives "abababab"
** - to may be empty (the matches are deleted), and may be longer or shorter
**   than from.
**     ("banana", "an", "") gives "ba"
** - from does not occur in s: the result is a copy of s (still a new
**   string).
** - from is longer than s: the result is a copy of s.
** - s is empty: returns an empty string (a new one, not NULL).
** - s, from or to is NULL: returns NULL.
** - from is the empty string: returns NULL.
** - allocation failure: returns NULL (and nothing stays allocated).
** The input strings are never modified, and the result is never s itself.
*/

char	*str_replace_all(const char *s, const char *from, const char *to);

#endif

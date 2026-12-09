#ifndef COUNT_WORDS_H
# define COUNT_WORDS_H

# include <stddef.h>

/*
** count_words returns how many words the string s has. A word is a
** maximal run of characters that are not equal to sep, so several
** separators in a row, or at the start or the end, do not make empty words.
** Only sep separates: other white space (tabs, newlines) is part of a word.
** sep is never '\0'.
**
** - s is NULL: returns 0.
** - The empty string has 0 words.
*/

size_t	count_words(const char *s, char sep);

#endif

#ifndef STR_WRAP_H
# define STR_WRAP_H

# include <stddef.h>

/*
** str_wrap word-wraps the text s and returns the result as a newly malloc'd
** string. The caller frees it.
**
** - A word is a maximal run of characters other than ' '. The space
**   character ' ' is the only separator: every other character, including
**   '\t' and '\n', is part of a word.
** - The words are placed greedily on lines: a line gets as many words as
**   fit, separated by exactly ONE space. A line (without its '\n') has at
**   most width characters.
** - A word longer than width is never split: it goes alone on its own line
**   (that line is longer than width).
** - The lines are joined with '\n'. There is no '\n' at the end of the
**   result, and no space at the start or at the end of any line.
** - Several spaces between words, and spaces at the start and at the end
**   of s, are ignored: they never appear in the result.
**
**   ("the quick brown fox", 10) gives "the quick\nbrown fox"
**   ("  a   b  ", 3) gives "a b"
**   ("abcdefgh ij", 5) gives "abcdefgh\nij"
**   ("aaa bb c", 6) gives "aaa bb\nc"
**
** - s is empty, or only spaces: returns an empty string (not NULL).
** - s is NULL: returns NULL.
** - width is 0: returns NULL.
** - allocation failure: returns NULL.
** The input string is never modified, and the result is never s itself.
*/

char	*str_wrap(const char *s, size_t width);

#endif

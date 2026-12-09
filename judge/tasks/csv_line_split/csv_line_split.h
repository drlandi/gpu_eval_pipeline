#ifndef CSV_LINE_SPLIT_H
# define CSV_LINE_SPLIT_H

/*
** csv_line_split splits one line of CSV text into fields. It returns a
** NULL-terminated array of newly malloc'd strings: the array is malloc'd,
** and every field is its own separate malloc'd string.
** csv_free frees every field and then the array. csv_free(NULL) does
** nothing. The caller frees the result with csv_free.
**
** Fields are separated by ','. A field is either:
** - plain: any characters except ',' and '"' (it may be empty), or
** - quoted: it starts with '"' and ends with a closing '"' that is
**   immediately followed by ',' or by the end of the line.
**   Inside a quoted field a comma is an ordinary character, and two quotes
**   in a row ("") stand for one literal '"'.
**   The quotes that surround a quoted field are not part of the result.
** There is no trimming: spaces are ordinary characters and are kept.
** '\n' and '\r' are ordinary characters too (the line is just a string).
**
**   "a,b,c"            gives  "a"  "b"  "c"
**   ""                 gives  ""            (one empty field)
**   ","                gives  ""  ""
**   "a,"               gives  "a"  ""
**   ",a"               gives  ""  "a"
**   "a, b"             gives  "a"  " b"
**   "\"a,b\",c"        gives  "a,b"  "c"
**   "\"he said \"\"hi\"\"\""  gives  "he said \"hi\""
**   "\"\""             gives  ""            (one empty field)
**   "\"\",x"           gives  ""  "x"
**
** csv_line_split returns NULL, and leaks nothing, when:
** - line is NULL;
** - a quoted field is not closed:  "\"abc";
** - a '"' appears in the middle of a plain field:  "a\"b";
** - characters follow a closing quote before the next ',' or the end of
**   the line:  "\"a\"b"  and  "\"a\" ,b";
** - an allocation fails (everything already allocated is freed).
** The input string is never modified.
*/

char	**csv_line_split(const char *line);
void	csv_free(char **fields);

#endif

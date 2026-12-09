#ifndef HEX_ENCODE_H
# define HEX_ENCODE_H

# include <stddef.h>

/*
** hex_encode returns a newly malloc'd string with the bytes of the array
** written in hexadecimal: two lowercase characters per byte, the first
** one for the high four bits. The caller frees it.
**   {0x0a, 0xff, 0x00} gives "0aff00".
**
** - n is 0: returns an empty string (not NULL).
** - bytes is NULL: returns NULL.
** - The length of the result (plus the final '\0') does not fit in a
**   size_t: returns NULL, without calling malloc.
** - allocation failure: returns NULL.
*/

char	*hex_encode(const unsigned char *bytes, size_t n);

#endif

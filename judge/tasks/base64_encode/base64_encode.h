#ifndef BASE64_ENCODE_H
# define BASE64_ENCODE_H

# include <stddef.h>

/*
** base64_encode returns a newly malloc'd string with the n bytes of data
** written in standard Base64 (RFC 4648 section 4). The caller frees it.
**
** The alphabet is, in order, the 64 characters
**   "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
** (value 0 is 'A', value 62 is '+', value 63 is '/').
**
** The bytes are taken in groups of 3 (24 bits) and each group becomes 4
** characters, each one for 6 bits, from the high bits to the low bits.
** The last group may have fewer than 3 bytes: the missing bits are taken
** as zero, and the result is padded with '=' up to 4 characters:
** 2 bytes left give 3 characters and one '=', 1 byte left gives 2
** characters and two '='. A byte is always used as a value 0..255, never
** as a negative number.
**
**   ""        gives ""
**   "f"       gives "Zg=="
**   "fo"      gives "Zm8="
**   "foo"     gives "Zm9v"
**   "foob"    gives "Zm9vYg=="
**   "fooba"   gives "Zm9vYmE="
**   "foobar"  gives "Zm9vYmFy"
**   {0xff, 0xff, 0xff} gives "////"
**
** The result has exactly 4 * ((n + 2) / 3) characters plus the final '\0'.
**
** - n is 0: returns an empty string (a new string, not NULL). data may be
**   NULL in this case, and is not read.
** - data is NULL and n is greater than 0: returns NULL.
** - the size of the result (plus the final '\0') does not fit in a
**   size_t: returns NULL, without calling malloc and without reading data.
** - allocation failure: returns NULL.
*/

char	*base64_encode(const unsigned char *data, size_t n);

#endif

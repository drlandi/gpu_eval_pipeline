#ifndef BASE64_DECODE_H
# define BASE64_DECODE_H

# include <stddef.h>

/*
** base64_decode is a strict decoder for standard Base64 (RFC 4648
** section 4). It returns a newly malloc'd buffer with the decoded bytes
** and stores how many there are in *out_len. The caller frees the buffer.
** The buffer is NOT a string: it has no final '\0' guaranteed, and it may
** contain 0x00 bytes, so use *out_len and never stop at a 0x00. A byte is
** always a value 0..255, never a negative number.
**
** The alphabet is, in order, the 64 characters
**   "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
** (value 0 is 'A', value 62 is '+', value 63 is '/'). Each group of 4
** characters gives 24 bits, 6 bits per character, from the high bits to
** the low bits, and these are 3 bytes. Padding with '=' is used for the
** last group only.
**
**   "Zg=="     gives "f"        (1 byte)
**   "Zm8="     gives "fo"       (2 bytes)
**   "Zm9v"     gives "foo"      (3 bytes)
**   "Zm9vYg==" gives "foob"     (4 bytes)
**   "////"     gives {0xff, 0xff, 0xff}
**   ""         gives 0 bytes
**
** The input must be valid. If it is not, base64_decode returns NULL and
** *out_len is left unchanged. The input is not valid when:
** - its length is not a multiple of 4;
** - it has a character that is not in the alphabet and is not a padding
**   '=' (no spaces, no newlines, no other characters; the URL-safe
**   characters '-' and '_' are not accepted);
** - a '=' is anywhere but the end: only ONE '=' as the last character
**   ("Zm8="), or TWO '=' as the last two characters ("Zg=="), are allowed.
**   So "Z=9v", "Zg==Zg==", "=", "====" and "Z===" are errors, and so
**   is a '=' that is not followed only by '=' up to the end;
** - the unused bits of the last group are not zero. With one '=', the 2
**   low bits of the last character before it must be 0 ("Zm8=" is valid,
**   "Zm9=" is an error). With two '=', the 4 low bits of the last
**   character before them must be 0 ("Zg==" is valid, "Zh==" is an
**   error).
**
** Special cases:
** - the empty string "" is valid: it returns a non-NULL buffer (for
**   example malloc(1)) and stores 0 in *out_len.
** - s is NULL, or out_len is NULL: returns NULL.
** - allocation failure: returns NULL, and *out_len is left unchanged.
**
** The string s is read only up to its '\0'. Never read past it.
*/

unsigned char	*base64_decode(const char *s, size_t *out_len);

#endif

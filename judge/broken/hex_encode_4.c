/* bug: reads the bytes as signed char, so a byte above 0x7f gives a negative index */

#include <stdint.h>
#include <stdlib.h>
#include "hex_encode.h"

char	*hex_encode(const unsigned char *bytes, size_t n)
{
	char		*out;
	size_t	i;
	char		c;

	if (bytes == NULL || n > (SIZE_MAX - 1) / 2)
		return (NULL);
	out = malloc(n * 2 + 1);
	if (out == NULL)
		return (NULL);
	i = 0;
	while (i < n)
	{
		c = (char)bytes[i];
		out[i * 2] = "0123456789abcdef"[c >> 4];
		out[i * 2 + 1] = "0123456789abcdef"[c & 15];
		i++;
	}
	out[n * 2] = '\0';
	return (out);
}

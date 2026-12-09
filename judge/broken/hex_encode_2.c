/* bug: a byte below 0x10 gives one character, not two */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "hex_encode.h"

char	*hex_encode(const unsigned char *bytes, size_t n)
{
	char		*out;
	size_t	i;
	size_t	pos;

	if (bytes == NULL || n > (SIZE_MAX - 1) / 2)
		return (NULL);
	out = malloc(n * 2 + 1);
	if (out == NULL)
		return (NULL);
	pos = 0;
	i = 0;
	while (i < n)
	{
		pos += (size_t)sprintf(out + pos, "%x", bytes[i]);
		i++;
	}
	out[pos] = '\0';
	return (out);
}

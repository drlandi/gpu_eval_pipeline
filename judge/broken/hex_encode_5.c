/* bug: the malloc result is not checked */

#include <stdint.h>
#include <stdlib.h>
#include "hex_encode.h"

char	*hex_encode(const unsigned char *bytes, size_t n)
{
	char		*out;
	size_t	i;

	if (bytes == NULL || n > (SIZE_MAX - 1) / 2)
		return (NULL);
	out = malloc(n * 2 + 1);
	i = 0;
	while (i < n)
	{
		out[i * 2] = "0123456789abcdef"[bytes[i] >> 4];
		out[i * 2 + 1] = "0123456789abcdef"[bytes[i] & 15];
		i++;
	}
	out[n * 2] = '\0';
	return (out);
}

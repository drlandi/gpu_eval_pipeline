/* bug: output buffer is one byte too small (final NUL written past the end) */

#include "base64_encode.h"
#include <stdint.h>
#include <stdlib.h>

static void	put_group(char *out, const unsigned char *d, size_t left)
{
	const char		*t;
	unsigned int	v;

	t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	v = d[0] << 16;
	if (left > 1)
		v |= d[1] << 8;
	if (left > 2)
		v |= d[2];
	out[0] = t[v >> 18];
	out[1] = t[(v >> 12) & 63];
	out[2] = '=';
	out[3] = '=';
	if (left > 1)
		out[2] = t[(v >> 6) & 63];
	if (left > 2)
		out[3] = t[v & 63];
}

char	*base64_encode(const unsigned char *data, size_t n)
{
	char	*out;
	size_t	i;
	size_t	j;

	if (n > 0 && data == NULL)
		return (NULL);
	if (n > (SIZE_MAX - 1) / 4 * 3)
		return (NULL);
	out = malloc((n / 3 + (n % 3 > 0)) * 4);
	if (out == NULL)
		return (NULL);
	i = 0;
	j = 0;
	while (i < n)
	{
		put_group(out + j, data + i, n - i);
		i += 3;
		j += 4;
	}
	out[j] = '\0';
	return (out);
}

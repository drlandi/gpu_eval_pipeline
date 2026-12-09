/* bug: 65536 is accepted (off by one) */

#include "parse_port.h"

int	parse_port(const char *s, int *port)
{
	unsigned long	value;
	size_t				i;

	if (s == NULL || port == NULL || s[0] == '\0')
		return (-1);
	value = 0;
	i = 0;
	while (s[i] != '\0')
	{
		if (s[i] < '0' || s[i] > '9')
			return (-1);
		value = value * 10 + (unsigned long)(s[i] - '0');
		if (value > 65536)
			return (-1);
		i++;
	}
	if (value == 0)
		return (-1);
	*port = (int)value;
	return (0);
}

/* bug: the value is built in an int with no overflow check */

#include "parse_port.h"

int	parse_port(const char *s, int *port)
{
	int		value;
	size_t	i;

	if (s == NULL || port == NULL || s[0] == '\0')
		return (-1);
	value = 0;
	i = 0;
	while (s[i] != '\0')
	{
		if (s[i] < '0' || s[i] > '9')
			return (-1);
		value = value * 10 + (s[i] - '0');
		i++;
	}
	if (value <= 0 || value > 65535)
		return (-1);
	*port = value;
	return (0);
}

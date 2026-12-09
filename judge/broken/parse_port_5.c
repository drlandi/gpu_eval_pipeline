/* bug: uses atoi, which accepts spaces and signs */

#include <stdlib.h>
#include "parse_port.h"

int	parse_port(const char *s, int *port)
{
	int	value;

	if (s == NULL || port == NULL || s[0] == '\0')
		return (-1);
	value = atoi(s);
	if (value < 1 || value > 65535)
		return (-1);
	*port = value;
	return (0);
}

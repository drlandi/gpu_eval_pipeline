/* bug: NULL is not handled */
#include <stddef.h>
#include <string.h>
#include "is_palindrome.h"

int	is_palindrome(const char *s)
{
	size_t	i;
	size_t	len;

	len = strlen(s);
	i = 0;
	while (i < len / 2)
	{
		if (s[i] != s[len - 1 - i])
			return (0);
		i++;
	}
	return (1);
}

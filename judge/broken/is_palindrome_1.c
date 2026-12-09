/* bug: compares with s[len - i], one position off */
#include <stddef.h>
#include <string.h>
#include "is_palindrome.h"

int	is_palindrome(const char *s)
{
	size_t	i;
	size_t	len;

	if (s == NULL)
		return (0);
	len = strlen(s);
	i = 0;
	while (i < len / 2)
	{
		if (s[i] != s[len - i])
			return (0);
		i++;
	}
	return (1);
}

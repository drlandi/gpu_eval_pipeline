/* bug: only checks the first and the last character */
#include <stddef.h>
#include <string.h>
#include "is_palindrome.h"

int	is_palindrome(const char *s)
{
	size_t	len;

	if (s == NULL)
		return (0);
	len = strlen(s);
	if (len == 0)
		return (1);
	return (s[0] == s[len - 1]);
}

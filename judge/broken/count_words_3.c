/* bug: tabs and newlines also separate */
#include <ctype.h>
#include <stddef.h>
#include "count_words.h"

size_t	count_words(const char *s, char sep)
{
	size_t	i;
	size_t	count;

	if (s == NULL)
		return (0);
	count = 0;
	i = 0;
	while (s[i] != '\0')
	{
		if (s[i] != sep && !isspace((unsigned char)s[i])
			&& (i == 0 || s[i - 1] == sep || isspace((unsigned char)s[i - 1])))
			count++;
		i++;
	}
	return (count);
}

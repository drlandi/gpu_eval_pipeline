/* bug: NULL is not handled */
#include <stddef.h>
#include "count_words.h"

size_t	count_words(const char *s, char sep)
{
	size_t	i;
	size_t	count;

	count = 0;
	i = 0;
	while (s[i] != '\0')
	{
		if (s[i] != sep && (i == 0 || s[i - 1] == sep))
			count++;
		i++;
	}
	return (count);
}

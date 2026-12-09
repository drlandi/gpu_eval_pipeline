/* bug: counts separators plus one */
#include <stddef.h>
#include "count_words.h"

size_t	count_words(const char *s, char sep)
{
	size_t	i;
	size_t	count;

	if (s == NULL)
		return (0);
	count = 1;
	i = 0;
	while (s[i] != '\0')
	{
		if (s[i] == sep)
			count++;
		i++;
	}
	return (count);
}

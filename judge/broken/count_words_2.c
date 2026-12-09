/* bug: the first word is not counted */
#include <stddef.h>
#include "count_words.h"

size_t	count_words(const char *s, char sep)
{
	size_t	i;
	size_t	count;

	if (s == NULL)
		return (0);
	count = 0;
	i = 1;
	while (s[i - 1] != '\0')
	{
		if (s[i] != sep && s[i] != '\0' && s[i - 1] == sep)
			count++;
		i++;
	}
	return (count);
}

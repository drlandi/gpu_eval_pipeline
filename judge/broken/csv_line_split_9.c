/* bug: the fields point into one shared buffer instead of separate allocations */
#include "csv_line_split.h"
#include <stdlib.h>
#include <string.h>

static int	scan_quoted(const char *s, char *dst, size_t *len)
{
	int	i;

	i = 1;
	*len = 0;
	while (1)
	{
		if (s[i] == '\0')
			return (-1);
		if (s[i] == '"' && s[i + 1] != '"')
			break ;
		if (s[i] == '"')
			i++;
		if (dst != NULL)
			dst[*len] = s[i];
		(*len)++;
		i++;
	}
	i++;
	if (s[i] != ',' && s[i] != '\0')
		return (-1);
	return (i);
}

static int	scan(const char *s, char *dst, size_t *len)
{
	int	i;

	if (s[0] == '"')
		return (scan_quoted(s, dst, len));
	i = 0;
	*len = 0;
	while (s[i] != '\0' && s[i] != ',')
	{
		if (s[i] == '"')
			return (-1);
		if (dst != NULL)
			dst[*len] = s[i];
		(*len)++;
		i++;
	}
	return (i);
}

static char	*field_dup(const char *s, int *used, char *dst)
{
	size_t	len;

	*used = scan(s, NULL, &len);
	if (*used < 0)
		return (NULL);
	scan(s, dst, &len);
	dst[len] = '\0';
	return (dst);
}

void	csv_free(char **fields)
{
	if (fields == NULL)
		return ;
	free(fields[0]);
	free(fields);
}

static size_t	count(const char *s)
{
	size_t	n;

	n = 1;
	while (*s != '\0')
	{
		if (*s == ',')
			n++;
		s++;
	}
	return (n);
}

char	**csv_line_split(const char *line)
{
	char	**out;
	char	*buf;
	size_t	n;
	int		used;

	if (line == NULL)
		return (NULL);
	out = malloc(sizeof(char *) * (count(line) + 1));
	buf = malloc(strlen(line) + count(line) + 1);
	if (out == NULL || buf == NULL)
		return (NULL);
	n = 0;
	while (1)
	{
		out[n] = field_dup(line, &used, buf);
		if (out[n] == NULL)
			return (NULL);
		buf += strlen(buf) + 1;
		line += used;
		out[++n] = NULL;
		if (*line == '\0')
			return (out);
		line++;
	}
}

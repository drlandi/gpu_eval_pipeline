/* bug: an empty line gives an empty array instead of one empty field */
#include "csv_line_split.h"
#include <stdlib.h>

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

static char	*field_dup(const char *s, int *used)
{
	size_t	len;
	char	*out;

	*used = scan(s, NULL, &len);
	if (*used < 0)
		return (NULL);
	out = malloc(len + 1);
	if (out == NULL)
		return (NULL);
	scan(s, out, &len);
	out[len] = '\0';
	return (out);
}

void	csv_free(char **fields)
{
	size_t	i;

	if (fields == NULL)
		return ;
	i = 0;
	while (fields[i] != NULL)
	{
		free(fields[i]);
		i++;
	}
	free(fields);
}

char	**csv_line_split(const char *line)
{
	char	**out;
	char	**tmp;
	size_t	n;
	int		used;

	if (line == NULL)
		return (NULL);
	n = 0;
	if (*line == '\0')
	{
		out = malloc(sizeof(char *));
		if (out != NULL)
			out[0] = NULL;
		return (out);
	}
	out = NULL;
	while (1)
	{
		tmp = realloc(out, sizeof(char *) * (n + 2));
		if (tmp == NULL)
			return (csv_free(out), NULL);
		out = tmp;
		out[n] = field_dup(line, &used);
		if (out[n] == NULL)
			return (csv_free(out), NULL);
		line += used;
		out[++n] = NULL;
		if (*line == '\0')
			return (out);
		line++;
	}
}

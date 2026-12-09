/* bug: a bare number without unit is accepted as seconds */

#include "parse_duration.h"
#include <limits.h>

static int	read_digits(const char **s, unsigned long *n)
{
	unsigned long	d;

	if (**s < '0' || **s > '9')
		return (-1);
	*n = 0;
	while (**s >= '0' && **s <= '9')
	{
		d = (unsigned long)(**s - '0');
		if (*n > (ULONG_MAX - d) / 10)
			return (-1);
		*n = *n * 10 + d;
		(*s)++;
	}
	return (0);
}

static int	find_unit(char c, int stage)
{
	const char	*units;

	units = "hms";
	while (stage < 3)
	{
		if (units[stage] == c)
			return (stage);
		stage++;
	}
	return (-1);
}

static int	add_unit(unsigned long n, int idx, unsigned long *total)
{
	unsigned long	mult;

	mult = 1;
	if (idx == 0)
		mult = 3600;
	if (idx == 1)
		mult = 60;
	if (n > ULONG_MAX / mult)
		return (-1);
	n *= mult;
	if (*total > ULONG_MAX - n)
		return (-1);
	*total += n;
	return (0);
}

int	parse_duration(const char *s, unsigned long *seconds)
{
	unsigned long	total;
	unsigned long	n;
	int				stage;
	int				idx;

	if (s == NULL || seconds == NULL || *s == '\0')
		return (-1);
	total = 0;
	stage = 0;
	while (*s != '\0')
	{
		if (read_digits(&s, &n) != 0)
			return (-1);
		if (*s == '\0')
			idx = 2;
		else
			idx = find_unit(*s, stage);
		if (idx < 0 || add_unit(n, idx, &total) != 0)
			return (-1);
		stage = idx + 1;
		if (*s != '\0')
			s++;
	}
	*seconds = total;
	return (0);
}

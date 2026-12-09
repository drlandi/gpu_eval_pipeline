#include <limits.h>
#include "judge.h"
#include "count_digits.h"

typedef struct s_case
{
	long	n;
	int	want;
}	t_case;

int	main(void)
{
	static const t_case	cases[] = {
		{0, 1}, {7, 1}, {10, 2}, {99, 2}, {100, 3}, {-1, 1}, {-10, 2},
		{-999, 3}, {1234567890L, 10}, {LONG_MAX, 19}, {LONG_MIN, 19},
		{LONG_MIN + 1, 19}, {-1000000L, 7}, {9999999999L, 10}};
	char	name[96];
	size_t	i;
	int	got;

	judge_start(sizeof(cases) / sizeof(cases[0]));
	i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		got = count_digits(cases[i].n);
		case_begin();
		if (got != cases[i].want)
			case_fail("wrong value");
		snprintf(name, sizeof(name), "count_digits(%ld) == %d", cases[i].n,
			cases[i].want);
		case_end(name);
		i++;
	}
	return (judge_end());
}

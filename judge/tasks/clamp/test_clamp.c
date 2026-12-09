#include <limits.h>
#include "judge.h"
#include "clamp.h"

typedef struct s_case
{
	int	v;
	int	lo;
	int	hi;
	int	want;
}	t_case;

int	main(void)
{
	static const t_case	cases[] = {
		{5, 0, 10, 5}, {-3, 0, 10, 0}, {15, 0, 10, 10}, {0, 0, 10, 0},
		{10, 0, 10, 10}, {7, 7, 7, 7}, {5, 10, 0, 5}, {-5, 10, 0, 0},
		{50, 10, 0, 10}, {INT_MIN, INT_MIN, INT_MAX, INT_MIN},
		{INT_MAX, INT_MIN, INT_MAX, INT_MAX}, {INT_MIN, -3, 3, -3},
		{INT_MAX, -3, 3, 3}, {0, INT_MAX, INT_MIN, 0}};
	char	name[96];
	size_t	i;
	int	got;

	judge_start(sizeof(cases) / sizeof(cases[0]));
	i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		got = clamp(cases[i].v, cases[i].lo, cases[i].hi);
		case_begin();
		if (got != cases[i].want)
			case_fail("wrong value");
		snprintf(name, sizeof(name), "clamp(%d, %d, %d) == %d", cases[i].v,
			cases[i].lo, cases[i].hi, cases[i].want);
		case_end(name);
		i++;
	}
	return (judge_end());
}

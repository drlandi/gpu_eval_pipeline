#include <limits.h>
#include "judge.h"
#include "abs_diff.h"

typedef struct s_case
{
	int				a;
	int				b;
	unsigned int	want;
}	t_case;

int	main(void)
{
	static const t_case	cases[] = {
		{5, 3, 2u}, {3, 5, 2u}, {0, 0, 0u}, {-5, 5, 10u}, {5, -5, 10u},
		{-3, -8, 5u}, {INT_MAX, INT_MIN, UINT_MAX},
		{INT_MIN, INT_MAX, UINT_MAX}, {INT_MIN, 0, 2147483648u},
		{0, INT_MIN, 2147483648u}, {INT_MAX, 0, 2147483647u},
		{INT_MIN, INT_MIN, 0u}, {1, INT_MIN, 2147483649u}};
	char			name[96];
	size_t		i;
	unsigned int	got;

	judge_start(sizeof(cases) / sizeof(cases[0]));
	i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		got = abs_diff(cases[i].a, cases[i].b);
		case_begin();
		if (got != cases[i].want)
			case_fail("wrong value");
		snprintf(name, sizeof(name), "abs_diff(%d, %d) == %u", cases[i].a,
			cases[i].b, cases[i].want);
		case_end(name);
		i++;
	}
	return (judge_end());
}

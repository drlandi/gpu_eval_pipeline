#include <limits.h>
#include "judge.h"
#include "gcd.h"

typedef struct s_case
{
	unsigned long	a;
	unsigned long	b;
	unsigned long	want;
}	t_case;

int	main(void)
{
	static const t_case	cases[] = {
		{12, 18, 6}, {18, 12, 6}, {7, 13, 1}, {0, 5, 5}, {5, 0, 5},
		{0, 0, 0}, {9, 9, 9}, {100, 10, 10}, {17, 0, 17},
		{ULONG_MAX, ULONG_MAX - 1, 1}, {1UL << 40, 1UL << 20, 1UL << 20},
		{48, 180, 12}, {270, 192, 6}, {1, 0, 1}, {ULONG_MAX, 0, ULONG_MAX}};
	char	name[96];
	size_t	i;
	unsigned long	got;

	judge_start(sizeof(cases) / sizeof(cases[0]));
	i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		got = gcd(cases[i].a, cases[i].b);
		case_begin();
		if (got != cases[i].want)
			case_fail("wrong value");
		snprintf(name, sizeof(name), "gcd(%lu, %lu) == %lu", cases[i].a,
			cases[i].b, cases[i].want);
		case_end(name);
		i++;
	}
	return (judge_end());
}

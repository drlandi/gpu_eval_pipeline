#include <limits.h>
#include "judge.h"
#include "is_power_of_two.h"

typedef struct s_case
{
	unsigned long	n;
	int					want;
}	t_case;

int	main(void)
{
	static const t_case	cases[] = {
		{0, 0}, {1, 1}, {2, 1}, {3, 0}, {4, 1}, {6, 0}, {1024, 1}, {1000, 0},
		{1UL << 40, 1}, {(1UL << 40) - 1, 0}, {(1UL << 40) + 1, 0},
		{1UL << 63, 1}, {(1UL << 63) + 1, 0}, {ULONG_MAX, 0}, {1UL << 31, 1},
		{1UL << 32, 1}};
	char	name[96];
	size_t	i;
	int	got;

	judge_start(sizeof(cases) / sizeof(cases[0]));
	i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		got = is_power_of_two(cases[i].n);
		case_begin();
		if (got != cases[i].want)
			case_fail("wrong value");
		snprintf(name, sizeof(name), "is_power_of_two(%lu) == %d", cases[i].n,
			cases[i].want);
		case_end(name);
		i++;
	}
	return (judge_end());
}

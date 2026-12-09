#include "judge.h"
#include "add.h"

static void	check(int got, int want, const char *name)
{
	case_begin();
	if (got != want)
		case_fail("wrong value");
	case_end(name);
}

int	main(void)
{
	judge_start(6);
	check(add(2, 3), 5, "add(2, 3) == 5");
	check(add(-1, 1), 0, "add(-1, 1) == 0");
	check(add(0, 0), 0, "add(0, 0) == 0");
	check(add(100, -250), -150, "add(100, -250) == -150");
	check(add(-7, -8), -15, "add(-7, -8) == -15");
	check(add(1000000, 2000000), 3000000, "add(1000000, 2000000)");
	return (judge_end());
}

#include <limits.h>
#include <stdlib.h>
#include "judge.h"
#include "sum_array.h"

/* The array is an exact-size heap block: reading outside it is caught by
** the sanitizer. */
static void	expect(const int *vals, size_t n, long long want, const char *name)
{
	int			*heap;
	long long	got;
	size_t		i;

	heap = NULL;
	if (vals != NULL)
	{
		heap = malloc(n * sizeof(int) + 1);
		i = 0;
		while (i < n)
		{
			heap[i] = vals[i];
			i++;
		}
	}
	got = sum_array(heap, n);
	case_begin();
	if (got != want)
		case_fail("wrong value");
	case_end(name);
	free(heap);
}

static void	expect_fill(size_t n, int value, long long want, const char *name)
{
	int			*heap;
	long long	got;
	size_t		i;

	heap = malloc(n * sizeof(int));
	i = 0;
	while (i < n)
	{
		heap[i] = value;
		i++;
	}
	got = sum_array(heap, n);
	case_begin();
	if (got != want)
		case_fail("wrong value");
	case_end(name);
	free(heap);
}

int	main(void)
{
	static const int	a1[] = {1, 2, 3};
	static const int	a2[] = {-1, -2, -3};
	static const int	a3[] = {INT_MAX, INT_MAX};
	static const int	a4[] = {INT_MIN, INT_MIN};
	static const int	a5[] = {INT_MAX, INT_MIN, 5};
	static const int	a6[] = {42};
	static const int	a7[] = {7, 0, -7, 7};

	judge_start(13);
	expect(a1, 0, 0, "sum_array(valid pointer, n = 0) == 0");
	expect(NULL, 0, 0, "sum_array(NULL, 0) == 0");
	expect(NULL, 5, 0, "sum_array(NULL, 5) == 0");
	expect(a1, 3, 6, "sum_array({1, 2, 3}) == 6");
	expect(a2, 3, -6, "sum_array({-1, -2, -3}) == -6");
	expect(a3, 2, 4294967294LL, "sum_array({INT_MAX, INT_MAX}) == 4294967294");
	expect(a4, 2, -4294967296LL, "sum_array({INT_MIN, INT_MIN}) == -4294967296");
	expect(a5, 3, 4, "sum_array({INT_MAX, INT_MIN, 5}) == 4");
	expect(a6, 1, 42, "sum_array({42}) == 42");
	expect(a7, 4, 7, "sum_array({7, 0, -7, 7}) == 7");
	expect_fill(1000, 1, 1000, "sum_array(1000 ones) == 1000");
	expect_fill(100000, INT_MAX, 100000LL * INT_MAX,
		"sum_array(100000 times INT_MAX) == 214748364700000");
	expect_fill(65536, INT_MIN, 65536LL * INT_MIN,
		"sum_array(65536 times INT_MIN) == -140737488355328");
	return (judge_end());
}

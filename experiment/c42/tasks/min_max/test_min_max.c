#include <limits.h>
#include <stdlib.h>
#include "judge.h"
#include "min_max.h"

#define UNSET_MIN 111
#define UNSET_MAX 222

/* The array is an exact-size heap block: reading outside it is caught by
** the sanitizer. */
static void	expect_ok(const int *vals, size_t n, int wmin, int wmax,
		const char *name)
{
	int	*heap;
	int	lo;
	int	hi;
	int	rc;
	size_t	i;

	heap = malloc(n * sizeof(int));
	i = 0;
	while (i < n)
	{
		heap[i] = vals[i];
		i++;
	}
	lo = UNSET_MIN;
	hi = UNSET_MAX;
	rc = min_max(heap, n, &lo, &hi);
	case_begin();
	if (rc != 0)
		case_fail("expected 0");
	else if (lo != wmin || hi != wmax)
		case_fail("wrong min or max");
	case_end(name);
	free(heap);
}

static void	expect_error(const int *vals, size_t n, int use_min, int use_max,
		const char *name)
{
	int	lo;
	int	hi;
	int	rc;

	lo = UNSET_MIN;
	hi = UNSET_MAX;
	rc = min_max(vals, n, use_min ? &lo : NULL, use_max ? &hi : NULL);
	case_begin();
	if (rc != -1)
		case_fail("expected -1");
	if (lo != UNSET_MIN || hi != UNSET_MAX)
		case_fail("the outputs were written on an error");
	case_end(name);
}

static void	test_big(void)
{
	int	*heap;
	int	lo;
	int	hi;
	size_t	i;

	heap = malloc(1000 * sizeof(int));
	i = 0;
	while (i < 1000)
	{
		heap[i] = (int)i;
		i++;
	}
	heap[999] = -5;
	heap[0] = 5000;
	lo = UNSET_MIN;
	hi = UNSET_MAX;
	case_begin();
	if (min_max(heap, 1000, &lo, &hi) != 0 || lo != -5 || hi != 5000)
		case_fail("wrong result on 1000 values");
	case_end("min_max(1000 values, min last, max first) == (-5, 5000)");
	free(heap);
}

int	main(void)
{
	static const int	a1[] = {5};
	static const int	a2[] = {3, 1, 2};
	static const int	a3[] = {-5, -1, -9};
	static const int	a4[] = {INT_MIN, INT_MAX};
	static const int	a5[] = {4, 4, 4};
	static const int	a6[] = {9, 7, 5, 3, 1};
	static const int	a7[] = {1, 3, 5, 7, 9};
	static const int	a8[] = {0, 0};

	judge_start(14);
	expect_ok(a1, 1, 5, 5, "min_max({5}) == (5, 5)");
	expect_ok(a2, 3, 1, 3, "min_max({3, 1, 2}) == (1, 3)");
	expect_ok(a3, 3, -9, -1, "min_max({-5, -1, -9}) == (-9, -1)");
	expect_ok(a4, 2, INT_MIN, INT_MAX, "min_max({INT_MIN, INT_MAX})");
	expect_ok(a5, 3, 4, 4, "min_max({4, 4, 4}) == (4, 4)");
	expect_ok(a6, 5, 1, 9, "min_max(descending) == (1, 9)");
	expect_ok(a7, 5, 1, 9, "min_max(ascending) == (1, 9)");
	expect_ok(a8, 2, 0, 0, "min_max({0, 0}) == (0, 0)");
	expect_error(NULL, 3, 1, 1, "min_max(NULL array) == -1, outputs untouched");
	expect_error(a2, 0, 1, 1, "min_max(n = 0) == -1, outputs untouched");
	expect_error(a2, 3, 0, 1, "min_max(min is NULL) == -1, max untouched");
	expect_error(a2, 3, 1, 0, "min_max(max is NULL) == -1, min untouched");
	expect_error(a2, 3, 0, 0, "min_max(both outputs NULL) == -1");
	test_big();
	return (judge_end());
}

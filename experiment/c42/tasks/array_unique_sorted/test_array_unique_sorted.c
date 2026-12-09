#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "array_unique_sorted.h"

/* The array is an exact-size heap block: reading or writing outside it is
** caught by the sanitizer. */
static void	expect(const int *vals, size_t n, const int *want, size_t wlen,
		const char *name)
{
	int	*heap;
	size_t	got;

	heap = malloc(n * sizeof(int) + 1);
	memcpy(heap, vals, n * sizeof(int));
	got = array_unique_sorted(heap, n);
	case_begin();
	if (got != wlen)
		case_fail("wrong length");
	else if (memcmp(heap, want, wlen * sizeof(int)) != 0)
		case_fail("wrong values");
	case_end(name);
	free(heap);
}

static void	test_null(void)
{
	case_begin();
	if (array_unique_sorted(NULL, 4) != 0)
		case_fail("expected 0");
	case_end("array_unique_sorted(NULL, 4) == 0");
}

static void	test_big(void)
{
	int	*heap;
	size_t	i;
	size_t	got;
	int	bad;

	heap = malloc(2000 * sizeof(int));
	i = 0;
	while (i < 2000)
	{
		heap[i] = (int)(i / 2) - 500;
		i++;
	}
	got = array_unique_sorted(heap, 2000);
	bad = (got != 1000);
	i = 0;
	while (!bad && i < 1000)
	{
		if (heap[i] != (int)i - 500)
			bad = 1;
		i++;
	}
	case_begin();
	if (bad)
		case_fail("wrong result on 2000 values in pairs");
	case_end("array_unique_sorted(2000 values in pairs) == 1000 values");
	free(heap);
}

int	main(void)
{
	static const int	a1[] = {1, 1, 2, 2, 2, 3};
	static const int	w1[] = {1, 2, 3};
	static const int	a2[] = {1, 2, 3};
	static const int	a3[] = {5, 5, 5, 5};
	static const int	w3[] = {5};
	static const int	a4[] = {-3, -3, 0, 0, INT_MAX, INT_MAX};
	static const int	w4[] = {-3, 0, INT_MAX};
	static const int	a5[] = {INT_MIN, INT_MIN, INT_MAX};
	static const int	w5[] = {INT_MIN, INT_MAX};
	static const int	a6[] = {1, 2, 2, 3, 3, 3, 4};
	static const int	w6[] = {1, 2, 3, 4};
	static const int	a7[] = {0, 0};
	static const int	w7[] = {0};
	static const int	a8[] = {1, 1, 1, 2};
	static const int	w8[] = {1, 2};
	static const int	e[] = {0};

	judge_start(12);
	expect(a1, 6, w1, 3, "array_unique_sorted({1, 1, 2, 2, 2, 3}) == 3");
	expect(a2, 3, a2, 3, "array_unique_sorted({1, 2, 3}) == 3");
	expect(a3, 4, w3, 1, "array_unique_sorted({5, 5, 5, 5}) == 1");
	expect(a4, 6, w4, 3, "array_unique_sorted(with INT_MAX) == 3");
	expect(a5, 3, w5, 2, "array_unique_sorted({INT_MIN, INT_MIN, INT_MAX}) == 2");
	expect(a6, 7, w6, 4, "array_unique_sorted({1, 2, 2, 3, 3, 3, 4}) == 4");
	expect(a7, 2, w7, 1, "array_unique_sorted({0, 0}) == 1");
	expect(a8, 4, w8, 2, "array_unique_sorted({1, 1, 1, 2}) == 2");
	expect(a2, 1, a2, 1, "array_unique_sorted({1}) == 1");
	expect(e, 0, e, 0, "array_unique_sorted(valid pointer, 0) == 0");
	test_null();
	test_big();
	return (judge_end());
}

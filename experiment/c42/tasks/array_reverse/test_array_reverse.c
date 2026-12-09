#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "array_reverse.h"

/* The array is an exact-size heap block: reading or writing outside it is
** caught by the sanitizer. */
static void	expect(const int *vals, const int *want, size_t n, const char *name)
{
	int	*heap;

	heap = malloc(n * sizeof(int) + 1);
	memcpy(heap, vals, n * sizeof(int));
	array_reverse(heap, n);
	case_begin();
	if (memcmp(heap, want, n * sizeof(int)) != 0)
		case_fail("wrong order");
	case_end(name);
	free(heap);
}

static void	test_null(void)
{
	case_begin();
	array_reverse(NULL, 5);
	case_end("array_reverse(NULL, 5) does nothing");
}

static void	test_big(void)
{
	int	*heap;
	size_t	i;
	int	bad;

	heap = malloc(1001 * sizeof(int));
	i = 0;
	while (i < 1001)
	{
		heap[i] = (int)i;
		i++;
	}
	array_reverse(heap, 1001);
	bad = 0;
	i = 0;
	while (i < 1001)
	{
		if (heap[i] != (int)(1000 - i))
			bad = 1;
		i++;
	}
	case_begin();
	if (bad)
		case_fail("wrong order on 1001 values");
	case_end("array_reverse(0..1000)");
	free(heap);
}

int	main(void)
{
	static const int	e[] = {0};
	static const int	a1[] = {7};
	static const int	a2[] = {1, 2};
	static const int	b2[] = {2, 1};
	static const int	a3[] = {1, 2, 3};
	static const int	b3[] = {3, 2, 1};
	static const int	a6[] = {1, 2, 3, 4, 5, 6};
	static const int	b6[] = {6, 5, 4, 3, 2, 1};
	static const int	a5[] = {INT_MIN, -1, 0, 1, INT_MAX};
	static const int	b5[] = {INT_MAX, 1, 0, -1, INT_MIN};
	static const int	a4[] = {5, 5, 9, 9};
	static const int	b4[] = {9, 9, 5, 5};

	judge_start(9);
	expect(e, e, 0, "array_reverse(valid pointer, 0) does nothing");
	expect(a1, a1, 1, "array_reverse({7}) == {7}");
	expect(a2, b2, 2, "array_reverse({1, 2}) == {2, 1}");
	expect(a3, b3, 3, "array_reverse({1, 2, 3}) == {3, 2, 1}");
	expect(a6, b6, 6, "array_reverse({1..6}) == {6..1}");
	expect(a5, b5, 5, "array_reverse({INT_MIN, ..., INT_MAX})");
	expect(a4, b4, 4, "array_reverse({5, 5, 9, 9}) == {9, 9, 5, 5}");
	test_null();
	test_big();
	return (judge_end());
}

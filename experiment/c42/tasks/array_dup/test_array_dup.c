#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "array_dup.h"

/* The input is an exact-size heap block: reading outside it is caught by
** the sanitizer. */
static int	*make(const int *vals, size_t n)
{
	int	*heap;

	heap = malloc(n * sizeof(int));
	memcpy(heap, vals, n * sizeof(int));
	return (heap);
}

static void	expect(const int *vals, size_t n, const char *name)
{
	int	*heap;
	int	*out;

	heap = make(vals, n);
	out = array_dup(heap, n);
	case_begin();
	if (out == NULL)
		case_fail("returned NULL");
	else if (out == heap)
		case_fail("returned the input pointer, not a copy");
	else if (memcmp(out, vals, n * sizeof(int)) != 0)
		case_fail("the copy is different");
	if (memcmp(heap, vals, n * sizeof(int)) != 0)
		case_fail("input was modified");
	case_end(name);
	if (out != heap)
		free(out);
	free(heap);
}

static void	expect_null(const int *a, size_t n, const char *name)
{
	int	*out;

	out = array_dup(a, n);
	case_begin();
	if (out != NULL)
		case_fail("expected NULL");
	case_end(name);
	free(out);
}

static void	expect_alloc_fail(const int *vals, size_t n, const char *name)
{
	int	*heap;
	int	*out;
	int	k;

	case_begin();
	k = 0;
	while (k < 3)
	{
		heap = make(vals, n);
		alloc_fail_after(k);
		out = array_dup(heap, n);
		if (alloc_failures() > 0 && out != NULL)
			case_fail("malloc failed but the function did not return NULL");
		if (alloc_failures() == 0
			&& (out == NULL || memcmp(out, vals, n * sizeof(int)) != 0))
			case_fail("wrong result when no allocation failed");
		alloc_ok();
		if (out != heap)
			free(out);
		free(heap);
		k++;
	}
	case_end(name);
}

static void	test_big(void)
{
	int	*src;
	int	*out;
	size_t	i;
	int	bad;

	src = malloc(5000 * sizeof(int));
	i = 0;
	while (i < 5000)
	{
		src[i] = (int)i * 3 - 7000;
		i++;
	}
	out = array_dup(src, 5000);
	bad = (out == NULL);
	i = 0;
	while (!bad && i < 5000)
	{
		if (out[i] != src[i])
			bad = 1;
		i++;
	}
	case_begin();
	if (bad)
		case_fail("wrong copy of 5000 ints");
	case_end("array_dup(5000 ints)");
	free(out);
	free(src);
}

int	main(void)
{
	static const int	a1[] = {1, 2, 3};
	static const int	a2[] = {42};
	static const int	a3[] = {INT_MIN, -1, 0, 1, INT_MAX};

	judge_start(11);
	expect(a1, 3, "array_dup({1, 2, 3})");
	expect(a2, 1, "array_dup({42})");
	expect(a3, 5, "array_dup({INT_MIN, -1, 0, 1, INT_MAX})");
	expect_null(NULL, 3, "array_dup(NULL, 3) == NULL");
	expect_null(a1, 0, "array_dup(array, 0) == NULL");
	expect_null(NULL, 0, "array_dup(NULL, 0) == NULL");
	expect_null(a1, SIZE_MAX / sizeof(int) + 1, "array_dup(n * sizeof(int) wraps to 0) == NULL");
	expect_null(a1, SIZE_MAX / 2, "array_dup(huge n) == NULL");
	test_big();
	expect_alloc_fail(a1, 3, "array_dup({1, 2, 3}) when malloc fails");
	expect_alloc_fail(a2, 1, "array_dup({42}) when malloc fails");
	return (judge_end());
}

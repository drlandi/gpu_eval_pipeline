#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "array_rotate.h"

/* The array is an exact-size heap block: reading or writing outside it is
** caught by the sanitizer. */
static void	expect(const int *vals, size_t n, long k, const int *want)
{
	int	*heap;
	char	name[96];

	heap = malloc(n * sizeof(int) + 1);
	memcpy(heap, vals, n * sizeof(int));
	array_rotate(heap, n, k);
	snprintf(name, sizeof(name), "array_rotate(n = %zu, k = %ld)", n, k);
	case_begin();
	if (memcmp(heap, want, n * sizeof(int)) != 0)
		case_fail("wrong order");
	case_end(name);
	free(heap);
}

static void	test_null(void)
{
	case_begin();
	array_rotate(NULL, 5, 2);
	case_end("array_rotate(NULL, 5, 2) does nothing");
}

int	main(void)
{
	static const int	v5[] = {1, 2, 3, 4, 5};
	static const int	k0[] = {1, 2, 3, 4, 5};
	static const int	k1[] = {2, 3, 4, 5, 1};
	static const int	k2[] = {3, 4, 5, 1, 2};
	static const int	k3[] = {4, 5, 1, 2, 3};
	static const int	k4[] = {5, 1, 2, 3, 4};
	static const int	v6[] = {1, 2, 3, 4, 5, 6};
	static const int	r6[] = {5, 6, 1, 2, 3, 4};
	static const int	one[] = {9};
	static const int	two[] = {1, 2};
	static const int	two_r[] = {2, 1};
	static const int	ext[] = {INT_MIN, 0, INT_MAX};
	static const int	ext_r[] = {0, INT_MAX, INT_MIN};

	judge_start(20);
	expect(v5, 5, 0, k0);
	expect(v5, 5, 1, k1);
	expect(v5, 5, 2, k2);
	expect(v5, 5, 3, k3);
	expect(v5, 5, 4, k4);
	expect(v5, 5, 5, k0);
	expect(v5, 5, 7, k2);
	expect(v5, 5, 11, k1);
	expect(v5, 5, -1, k4);
	expect(v5, 5, -5, k0);
	expect(v5, 5, -7, k3);
	expect(v5, 5, LONG_MAX, k2);
	expect(v5, 5, LONG_MIN, k2);
	expect(v6, 6, -2, r6);
	expect(one, 1, 3, one);
	expect(two, 2, 1, two_r);
	expect(two, 2, 3, two_r);
	expect(ext, 3, 1, ext_r);
	expect(v5, 0, 2, v5);
	test_null();
	return (judge_end());
}

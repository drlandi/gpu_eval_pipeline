#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "str_repeat.h"

static void	expect(const char *in, size_t n, const char *want)
{
	char	*heap;
	char	*out;
	char	name[160];
	char	a[64];
	char	c[64];

	judge_show(a, sizeof(a), in);
	judge_show(c, sizeof(c), want);
	snprintf(name, sizeof(name), "str_repeat(%s, %zu) == %s", a, n, c);
	heap = NULL;
	if (in != NULL)
		heap = strdup(in);
	out = str_repeat(heap, n);
	case_begin();
	if (want == NULL && out != NULL)
		case_fail("expected NULL");
	else if (want != NULL && out == NULL)
		case_fail("returned NULL");
	else if (want != NULL && out == heap)
		case_fail("returned the input pointer, not a new string");
	else if (want != NULL && strcmp(out, want) != 0)
		case_fail("wrong result");
	if (heap != NULL && strcmp(heap, in) != 0)
		case_fail("input was modified");
	case_end(name);
	if (out != heap)
		free(out);
	free(heap);
}

static void	expect_alloc_fail(const char *in, size_t n, const char *want)
{
	char	*heap;
	char	*out;
	char	name[160];
	int	k;

	snprintf(name, sizeof(name), "str_repeat(\"%s\", %zu) when malloc fails", in, n);
	case_begin();
	k = 0;
	while (k < 3)
	{
		heap = strdup(in);
		alloc_fail_after(k);
		out = str_repeat(heap, n);
		if (alloc_failures() > 0 && out != NULL)
			case_fail("malloc failed but the function did not return NULL");
		if (alloc_failures() == 0 && (out == NULL || strcmp(out, want) != 0))
			case_fail("wrong result when no allocation failed");
		alloc_ok();
		if (out != heap)
			free(out);
		free(heap);
		k++;
	}
	case_end(name);
}

static void	test_long(void)
{
	char	*want;
	char	*out;
	size_t	i;

	want = malloc(2001);
	i = 0;
	while (i < 1000)
	{
		want[2 * i] = 'a';
		want[2 * i + 1] = 'b';
		i++;
	}
	want[2000] = '\0';
	out = str_repeat("ab", 1000);
	case_begin();
	if (out == NULL || strcmp(out, want) != 0)
		case_fail("wrong result");
	case_end("str_repeat(\"ab\", 1000) == 1000 times \"ab\"");
	free(out);
	free(want);
}

int	main(void)
{
	judge_start(16);
	expect("ab", 3, "ababab");
	expect("a", 1, "a");
	expect("abc", 0, "");
	expect("", 5, "");
	expect("", 0, "");
	expect(NULL, 3, NULL);
	expect("x y", 2, "x yx y");
	expect("ab", SIZE_MAX / 2 + 1, NULL);
	expect("a", SIZE_MAX, NULL);
	expect("abc", SIZE_MAX / 3 + 1, NULL);
	test_long();
	expect_alloc_fail("ab", 3, "ababab");
	expect_alloc_fail("x", 1, "x");
	expect_alloc_fail("abc", 0, "");
	expect_alloc_fail("", 4, "");
	expect("0123456789", 2, "01234567890123456789");
	return (judge_end());
}

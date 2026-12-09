#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "str_reverse_copy.h"

static void	expect(const char *in, const char *want)
{
	char	*heap;
	char	*out;
	char	name[160];
	char	a[64];
	char	c[64];

	judge_show(a, sizeof(a), in);
	judge_show(c, sizeof(c), want);
	snprintf(name, sizeof(name), "str_reverse_copy(%s) == %s", a, c);
	heap = NULL;
	if (in != NULL)
		heap = strdup(in);
	out = str_reverse_copy(heap);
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

static void	expect_alloc_fail(const char *in, const char *want)
{
	char	*heap;
	char	*out;
	char	name[160];
	int	k;

	snprintf(name, sizeof(name), "str_reverse_copy(\"%s\") when malloc fails", in);
	case_begin();
	k = 0;
	while (k < 3)
	{
		heap = strdup(in);
		alloc_fail_after(k);
		out = str_reverse_copy(heap);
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
	char	*in;
	char	*out;
	size_t	i;

	in = malloc(10001);
	i = 0;
	while (i < 10000)
	{
		in[i] = (char)('a' + i % 26);
		i++;
	}
	in[10000] = '\0';
	out = str_reverse_copy(in);
	case_begin();
	if (out == NULL || out[0] != in[9999] || out[9999] != in[0]
		|| out[5000] != in[4999] || out[10000] != '\0')
		case_fail("wrong result on a 10000 character string");
	case_end("str_reverse_copy(10000 characters)");
	free(out);
	free(in);
}

int	main(void)
{
	judge_start(15);
	expect("abc", "cba");
	expect("a", "a");
	expect("", "");
	expect("ab", "ba");
	expect("racecar", "racecar");
	expect("hello world", "dlrow olleh");
	expect("  x", "x  ");
	expect("a\nb", "b\na");
	expect(NULL, NULL);
	expect("0123456789", "9876543210");
	test_long();
	expect_alloc_fail("abc", "cba");
	expect_alloc_fail("x", "x");
	expect_alloc_fail("", "");
	expect("Abc", "cbA");
	return (judge_end());
}

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "str_squeeze.h"

static void	expect(const char *in, const char *want)
{
	char	*heap;
	char	*out;
	char	name[320];
	char	a[96];
	char	c[96];

	judge_show(a, sizeof(a), in);
	judge_show(c, sizeof(c), want);
	snprintf(name, sizeof(name), "str_squeeze(%s) == %s", a, c);
	heap = NULL;
	if (in != NULL)
		heap = strdup(in);
	out = str_squeeze(heap);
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
	char	name[320];
	char	a[96];
	int	k;

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "str_squeeze(%s) when malloc fails", a);
	case_begin();
	k = 0;
	while (k < 3)
	{
		heap = strdup(in);
		alloc_fail_after(k);
		out = str_squeeze(heap);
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

	in = malloc(200003);
	i = 0;
	while (i < 200002)
	{
		in[i] = ' ';
		i++;
	}
	in[100000] = 'a';
	in[200002] = '\0';
	out = str_squeeze(in);
	case_begin();
	if (out == NULL || strcmp(out, "a") != 0)
		case_fail("wrong result on a 200000 character string");
	case_end("str_squeeze(200000 spaces with one 'a' in the middle) == \"a\"");
	free(out);
	free(in);
}

int	main(void)
{
	judge_start(19);
	expect("  hello   world  ", "hello world");
	expect("a", "a");
	expect("", "");
	expect("   ", "");
	expect("a\t\nb", "a b");
	expect("\t x \n", "x");
	expect("no change", "no change");
	expect("a  b   c    d", "a b c d");
	expect("\v\f\r", "");
	expect("x\r\ny", "x y");
	expect("trailing   ", "trailing");
	expect("   leading", "leading");
	expect("one space", "one space");
	expect(NULL, NULL);
	test_long();
	expect_alloc_fail("  a  b  ", "a b");
	expect_alloc_fail("abc", "abc");
	expect_alloc_fail("   ", "");
	expect("a b  c", "a b c");
	return (judge_end());
}

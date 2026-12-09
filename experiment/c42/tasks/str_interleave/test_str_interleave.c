#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "str_interleave.h"

static void	expect(const char *a, const char *b, const char *want)
{
	char	*ha;
	char	*hb;
	char	*out;
	char	name[320];
	char	x[96];
	char	y[96];
	char	z[96];

	judge_show(x, sizeof(x), a);
	judge_show(y, sizeof(y), b);
	judge_show(z, sizeof(z), want);
	snprintf(name, sizeof(name), "str_interleave(%s, %s) == %s", x, y, z);
	ha = NULL;
	hb = NULL;
	if (a != NULL)
		ha = strdup(a);
	if (b != NULL)
		hb = strdup(b);
	out = str_interleave(ha, hb);
	case_begin();
	if (want == NULL && out != NULL)
		case_fail("expected NULL");
	else if (want != NULL && out == NULL)
		case_fail("returned NULL");
	else if (want != NULL && (out == ha || out == hb))
		case_fail("returned an input pointer, not a new string");
	else if (want != NULL && strcmp(out, want) != 0)
		case_fail("wrong result");
	if ((ha != NULL && strcmp(ha, a) != 0) || (hb != NULL && strcmp(hb, b) != 0))
		case_fail("input was modified");
	case_end(name);
	if (out != ha && out != hb)
		free(out);
	free(ha);
	free(hb);
}

static void	expect_alloc_fail(const char *a, const char *b, const char *want)
{
	char	*ha;
	char	*hb;
	char	*out;
	char	name[200];
	int	k;

	snprintf(name, sizeof(name), "str_interleave(\"%s\", \"%s\") when malloc fails", a, b);
	case_begin();
	k = 0;
	while (k < 3)
	{
		ha = strdup(a);
		hb = strdup(b);
		alloc_fail_after(k);
		out = str_interleave(ha, hb);
		if (alloc_failures() > 0 && out != NULL)
			case_fail("malloc failed but the function did not return NULL");
		if (alloc_failures() == 0 && (out == NULL || strcmp(out, want) != 0))
			case_fail("wrong result when no allocation failed");
		alloc_ok();
		if (out != ha && out != hb)
			free(out);
		free(ha);
		free(hb);
		k++;
	}
	case_end(name);
}

int	main(void)
{
	judge_start(16);
	expect("abc", "123", "a1b2c3");
	expect("ab", "1234", "a1b234");
	expect("abcd", "12", "a1b2cd");
	expect("", "xyz", "xyz");
	expect("abc", "", "abc");
	expect("", "", "");
	expect("a", "b", "ab");
	expect("a", "bcdef", "abcdef");
	expect("abcdef", "x", "axbcdef");
	expect("hello", "world", "hweolrllod");
	expect(NULL, "abc", NULL);
	expect("abc", NULL, NULL);
	expect(NULL, NULL, NULL);
	expect_alloc_fail("abc", "123", "a1b2c3");
	expect_alloc_fail("", "", "");
	expect_alloc_fail("ab", "c", "acb");
	return (judge_end());
}

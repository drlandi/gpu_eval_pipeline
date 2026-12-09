#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "str_replace_all.h"

static char	*dup_or_null(const char *s)
{
	if (s == NULL)
		return (NULL);
	return (strdup(s));
}

static void	expect(const char *s, const char *from, const char *to,
		const char *want)
{
	char	*h[3];
	char	*out;
	char	name[320];
	char	a[64];
	char	b[64];
	char	c[64];
	char	d[64];

	judge_show(a, sizeof(a), s);
	judge_show(b, sizeof(b), from);
	judge_show(c, sizeof(c), to);
	judge_show(d, sizeof(d), want);
	snprintf(name, sizeof(name), "str_replace_all(%s, %s, %s) == %s",
		a, b, c, d);
	h[0] = dup_or_null(s);
	h[1] = dup_or_null(from);
	h[2] = dup_or_null(to);
	out = str_replace_all(h[0], h[1], h[2]);
	case_begin();
	if (want == NULL && out != NULL)
		case_fail("expected NULL");
	else if (want != NULL && out == NULL)
		case_fail("returned NULL");
	else if (want != NULL && (out == h[0] || out == h[1] || out == h[2]))
		case_fail("returned an input pointer, not a new string");
	else if (want != NULL && strcmp(out, want) != 0)
		case_fail("wrong result");
	if ((s != NULL && strcmp(h[0], s) != 0)
		|| (from != NULL && strcmp(h[1], from) != 0)
		|| (to != NULL && strcmp(h[2], to) != 0))
		case_fail("an input was modified");
	case_end(name);
	if (out != h[0] && out != h[1] && out != h[2])
		free(out);
	free(h[0]);
	free(h[1]);
	free(h[2]);
}

static void	expect_alloc_fail(const char *s, const char *from, const char *to,
		const char *want)
{
	char	*h[3];
	char	*out;
	char	name[320];
	char	a[64];
	int		k;

	judge_show(a, sizeof(a), s);
	snprintf(name, sizeof(name), "str_replace_all(%s, ...) when malloc fails", a);
	case_begin();
	k = 0;
	while (k < 4)
	{
		h[0] = strdup(s);
		h[1] = strdup(from);
		h[2] = strdup(to);
		alloc_fail_after(k);
		out = str_replace_all(h[0], h[1], h[2]);
		if (alloc_failures() > 0 && out != NULL)
			case_fail("malloc failed but the function did not return NULL");
		if (alloc_failures() == 0 && (out == NULL || strcmp(out, want) != 0))
			case_fail("wrong result when no allocation failed");
		alloc_ok();
		free(out);
		free(h[0]);
		free(h[1]);
		free(h[2]);
		k++;
	}
	case_end(name);
}

static void	test_long_dense(void)
{
	char	*in;
	char	*want;
	char	*out;
	size_t	i;

	in = malloc(10001);
	want = malloc(15001);
	i = 0;
	while (i < 5000)
	{
		memcpy(in + 2 * i, "ab", 2);
		memcpy(want + 3 * i, "xyz", 3);
		i++;
	}
	in[10000] = '\0';
	want[15000] = '\0';
	out = str_replace_all(in, "ab", "xyz");
	case_begin();
	if (out == NULL || strlen(out) != 15000 || strcmp(out, want) != 0)
		case_fail("wrong result on a 10000 character string");
	case_end("str_replace_all(\"ab\" x 5000, \"ab\", \"xyz\") == \"xyz\" x 5000");
	free(out);
	free(want);
	free(in);
}

static void	test_long_sparse(void)
{
	char	*in;
	char	*want;
	char	*out;
	size_t	i;

	in = malloc(100001);
	want = malloc(99901);
	memset(in, 'x', 100000);
	in[100000] = '\0';
	i = 0;
	while (i < 100)
	{
		memcpy(in + i * 1000 + 500, "ab", 2);
		memset(want + i * 999, 'x', 500);
		want[i * 999 + 500] = '-';
		memset(want + i * 999 + 501, 'x', 498);
		i++;
	}
	want[99900] = '\0';
	out = str_replace_all(in, "ab", "-");
	case_begin();
	if (out == NULL || strlen(out) != 99900 || strcmp(out, want) != 0)
		case_fail("wrong result on a 100000 character string");
	case_end("str_replace_all(100000 chars with 100 \"ab\", \"ab\", \"-\")");
	free(out);
	free(want);
	free(in);
}

static void	test_long_a(void)
{
	char	*in;
	char	*out;
	size_t	i;

	in = malloc(10002);
	memset(in, 'a', 10001);
	in[10001] = '\0';
	out = str_replace_all(in, "aa", "b");
	case_begin();
	if (out == NULL || strlen(out) != 5001)
		case_fail("wrong length on a 10001 character string");
	i = 0;
	while (out != NULL && i < 5000 && out[i] == 'b')
		i++;
	if (out != NULL && (i != 5000 || out[5000] != 'a'))
		case_fail("wrong content on a 10001 character string");
	case_end("str_replace_all(\"a\" x 10001, \"aa\", \"b\") == \"b\" x 5000 + \"a\"");
	free(out);
	free(in);
}

int	main(void)
{
	judge_start(35);
	expect("hello", "xyz", "Q", "hello");
	expect("catdog", "cat", "X", "Xdog");
	expect("abcdef", "cd", "X", "abXef");
	expect("hello", "llo", "y", "hey");
	expect("abab", "ab", "X", "XX");
	expect("xxxx", "x", "y", "yyyy");
	expect("aaa", "aa", "b", "ba");
	expect("aaaa", "aa", "b", "bb");
	expect("abab", "aba", "X", "Xb");
	expect("banana", "an", "", "ba");
	expect("a-b", "-", "<->", "a<->b");
	expect("hello world", "world", "w", "hello w");
	expect("a", "a", "aa", "aa");
	expect("ab", "ab", "abab", "abab");
	expect("banana", "a", "aa", "baanaanaa");
	expect("aaa", "a", "bb", "bbbbbb");
	expect("ab", "abc", "X", "ab");
	expect("abc", "abc", "XY", "XY");
	expect("abc", "abc", "", "");
	expect("xaxbx", "x", "", "ab");
	expect("", "a", "b", "");
	expect("abc", "", "X", NULL);
	expect("", "", "X", NULL);
	expect(NULL, "a", "b", NULL);
	expect("abc", NULL, "b", NULL);
	expect("abc", "a", NULL, NULL);
	expect("the cat sat", "at", "og", "the cog sog");
	test_long_dense();
	test_long_sparse();
	test_long_a();
	expect_alloc_fail("a-b-c", "-", "++", "a++b++c");
	expect_alloc_fail("abc", "x", "y", "abc");
	expect_alloc_fail("", "a", "b", "");
	expect_alloc_fail("aaaa", "aa", "", "");
	expect("xyz", "xyz", "xyz", "xyz");
	return (judge_end());
}

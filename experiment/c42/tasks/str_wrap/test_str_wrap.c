#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "str_wrap.h"

static unsigned long	g_seed = 12345;

static unsigned long	rnd(unsigned long n)
{
	g_seed = g_seed * 1103515245UL + 12345UL;
	return ((g_seed >> 16) % n);
}

static char	*model(const char *in, size_t width)
{
	char	*out;
	size_t	i;
	size_t	j;
	size_t	o;
	size_t	col;

	out = malloc(strlen(in) + 2);
	i = 0;
	o = 0;
	col = 0;
	while (in[i] != '\0')
	{
		while (in[i] == ' ')
			i++;
		j = i;
		while (in[j] != '\0' && in[j] != ' ')
			j++;
		if (j == i)
			break ;
		if (o > 0 && col + 1 + (j - i) <= width)
		{
			out[o++] = ' ';
			col++;
		}
		else if (o > 0)
		{
			out[o++] = '\n';
			col = 0;
		}
		memcpy(out + o, in + i, j - i);
		o += j - i;
		col += j - i;
		i = j;
	}
	out[o] = '\0';
	return (out);
}

static void	expect(const char *in, size_t width, const char *want)
{
	char	*heap;
	char	*out;
	char	name[320];
	char	a[96];
	char	c[96];

	judge_show(a, sizeof(a), in);
	judge_show(c, sizeof(c), want);
	snprintf(name, sizeof(name), "str_wrap(%s, %zu) == %s", a, width, c);
	heap = NULL;
	if (in != NULL)
		heap = strdup(in);
	out = str_wrap(heap, width);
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

static void	expect_alloc_fail(const char *in, size_t width, const char *want)
{
	char	*heap;
	char	*out;
	char	name[320];
	char	a[96];
	int		k;

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "str_wrap(%s, %zu) when malloc fails", a, width);
	case_begin();
	k = 0;
	while (k < 4)
	{
		heap = strdup(in);
		alloc_fail_after(k);
		out = str_wrap(heap, width);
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

static void	test_model(void)
{
	char	buf[48];
	char	*in;
	char	*want;
	char	*out;
	size_t	w;
	size_t	i;

	case_begin();
	w = 0;
	while (w < 400)
	{
		i = rnd(40);
		buf[i] = '\0';
		while (i > 0)
		{
			i--;
			buf[i] = "ab \t c"[rnd(6)];
		}
		in = strdup(buf);
		i = 1 + rnd(12);
		want = model(in, i);
		out = str_wrap(in, i);
		if (out == NULL || strcmp(out, want) != 0)
			case_fail(in);
		free(out);
		free(want);
		free(in);
		w++;
	}
	case_end("str_wrap(400 random short strings) agrees with a simple model");
}

static void	test_long(void)
{
	char	*in;
	char	*want;
	char	*out;
	size_t	i;
	size_t	o;
	size_t	k;

	in = malloc(100000 * 12);
	i = 0;
	o = 0;
	while (i < 100000)
	{
		k = 1 + rnd(8);
		while (k-- > 0)
			in[o++] = 'a' + (char)rnd(26);
		k = 1 + rnd(3);
		while (k-- > 0)
			in[o++] = ' ';
		i++;
	}
	in[o] = '\0';
	want = model(in, 37);
	out = str_wrap(in, 37);
	case_begin();
	if (out == NULL || strcmp(out, want) != 0)
		case_fail("wrong result on 100000 words");
	case_end("str_wrap(100000 words, 37) agrees with a simple model");
	free(out);
	free(want);
	free(in);
}

int	main(void)
{
	judge_start(36);
	expect("the quick brown fox", 10, "the quick\nbrown fox");
	expect("  a   b  ", 3, "a b");
	expect("abcdefgh ij", 5, "abcdefgh\nij");
	expect("aaa bb c", 6, "aaa bb\nc");
	expect("ab cd ef", 5, "ab cd\nef");
	expect("ab cd ef", 4, "ab\ncd\nef");
	expect("ab cd ef", 6, "ab cd\nef");
	expect("ab cd ef", 8, "ab cd ef");
	expect("ab cd ef", 7, "ab cd\nef");
	expect("abc de", 3, "abc\nde");
	expect("abcdefgh ij kl", 5, "abcdefgh\nij kl");
	expect("ab cdefghij kl mn", 5, "ab\ncdefghij\nkl mn");
	expect("ab cd efghijkl", 5, "ab cd\nefghijkl");
	expect("a b c", 1, "a\nb\nc");
	expect("a b  c   d", SIZE_MAX, "a b c d");
	expect("a     b          c", 100, "a b c");
	expect("   hello world", 20, "hello world");
	expect("hello world    ", 20, "hello world");
	expect("     ", 5, "");
	expect("", 5, "");
	expect("hello", 10, "hello");
	expect("  hello  ", 2, "hello");
	expect("a\tb c", 5, "a\tb c");
	expect("a\tb c", 3, "a\tb\nc");
	expect("x\ny z", 4, "x\ny\nz");
	expect("abc", 0, NULL);
	expect(NULL, 5, NULL);
	expect(NULL, 0, NULL);
	test_model();
	test_long();
	expect_alloc_fail("the quick brown fox", 10, "the quick\nbrown fox");
	expect_alloc_fail("   ", 5, "");
	expect_alloc_fail("abc  def", 2, "abc\ndef");
	expect("one two  three   four", 9, "one two\nthree\nfour");
	expect("a bb ccc dddd", 6, "a bb\nccc\ndddd");
	expect(" a  b c", 3, "a b\nc");
	return (judge_end());
}

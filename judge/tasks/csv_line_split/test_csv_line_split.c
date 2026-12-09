#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "csv_line_split.h"

typedef const char *const	*t_want;

#define W(...) ((t_want)(const char *const[]){__VA_ARGS__, NULL})

static size_t	want_count(t_want w)
{
	size_t	n;

	n = 0;
	while (w[n] != NULL)
		n++;
	return (n);
}

/* Walks the array, never further than one slot past the expected count. */
static size_t	walk(char **out, size_t wn)
{
	size_t	n;

	n = 0;
	while (n <= wn && out[n] != NULL)
		n++;
	return (n);
}

static void	verify(char **out, t_want w)
{
	size_t	wn;
	size_t	n;
	size_t	i;

	wn = want_count(w);
	if (out == NULL)
	{
		case_fail("returned NULL");
		return ;
	}
	n = walk(out, wn);
	if (n != wn)
		case_fail("wrong number of fields (or array not NULL-terminated)");
	i = 0;
	while (i < n && i < wn)
	{
		if (strcmp(out[i], w[i]) != 0)
			case_fail("a field has the wrong content");
		i++;
	}
}

static void	free_by_hand(char **out, size_t wn)
{
	size_t	n;
	size_t	i;

	if (out == NULL)
		return ;
	n = walk(out, wn);
	i = 0;
	while (i < n)
	{
		free(out[i]);
		i++;
	}
	free(out);
}

/* First call: fields freed one by one. Second call: csv_free. */
static void	run_case(const char *line, t_want w, const char *name)
{
	char	*heap;
	char	**out;

	case_begin();
	heap = strdup(line);
	out = csv_line_split(heap);
	verify(out, w);
	if (strcmp(heap, line) != 0)
		case_fail("input was modified");
	free_by_hand(out, want_count(w));
	free(heap);
	heap = strdup(line);
	out = csv_line_split(heap);
	verify(out, w);
	csv_free(out);
	free(heap);
	case_end(name);
}

static void	expect(const char *line, t_want w)
{
	char	name[320];
	char	a[96];

	judge_show(a, sizeof(a), line);
	snprintf(name, sizeof(name), "csv_line_split(%s)", a);
	run_case(line, w, name);
}

static void	expect_null(const char *line)
{
	char	*heap;
	char	**out;
	char	name[320];
	char	a[96];

	judge_show(a, sizeof(a), line);
	snprintf(name, sizeof(name), "csv_line_split(%s) == NULL", a);
	heap = NULL;
	if (line != NULL)
		heap = strdup(line);
	out = csv_line_split(heap);
	case_begin();
	if (out != NULL)
		case_fail("expected NULL for invalid input");
	if (heap != NULL && strcmp(heap, line) != 0)
		case_fail("input was modified");
	case_end(name);
	free_by_hand(out, 64);
	free(heap);
}

static void	expect_alloc_fail(const char *line, t_want w)
{
	char	*heap;
	char	**out;
	char	name[320];
	char	a[96];
	int		k;

	judge_show(a, sizeof(a), line);
	snprintf(name, sizeof(name), "csv_line_split(%s) when malloc fails", a);
	case_begin();
	k = 0;
	while (k <= 6)
	{
		heap = strdup(line);
		alloc_fail_after(k);
		out = csv_line_split(heap);
		if (alloc_failures() > 0 && out != NULL)
			case_fail("allocation failed but the result is not NULL");
		alloc_ok();
		if (out == NULL && alloc_failures() == 0)
			case_fail("returned NULL although no allocation failed");
		else if (alloc_failures() == 0)
			verify(out, w);
		free_by_hand(out, want_count(w));
		free(heap);
		k++;
	}
	case_end(name);
}

static void	test_many(void)
{
	char	*line;
	char	**out;
	char	buf[32];
	size_t	i;
	size_t	pos;

	line = malloc(1000 * 8 + 1);
	pos = 0;
	i = 0;
	while (i < 1000)
	{
		pos += (size_t)sprintf(line + pos, "%sf%zu", i == 0 ? "" : ",", i);
		i++;
	}
	out = csv_line_split(line);
	case_begin();
	if (out == NULL || walk(out, 1000) != 1000)
		case_fail("expected 1000 fields");
	i = 0;
	while (out != NULL && i < 1000 && walk(out, 1000) == 1000)
	{
		snprintf(buf, sizeof(buf), "f%zu", i);
		if (strcmp(out[i], buf) != 0)
			case_fail("a field of the 1000 is wrong");
		i++;
	}
	case_end("csv_line_split with 1000 fields");
	csv_free(out);
	free(line);
}

static void	test_long(int quoted)
{
	char	*line;
	char	**out;
	size_t	i;
	size_t	len;

	len = 100000;
	line = malloc(len + 3);
	i = 0;
	while (i < len)
	{
		line[i + quoted] = 'a' + (char)(i % 26);
		if (quoted && i % 1000 == 7)
			line[i + quoted] = ',';
		i++;
	}
	if (quoted)
		line[0] = '"';
	if (quoted)
		line[len + 1] = '"';
	line[len + 2 * quoted] = '\0';
	out = csv_line_split(line);
	case_begin();
	if (out == NULL || walk(out, 1) != 1 || strlen(out[0]) != len)
		case_fail("expected one field of 100000 characters");
	i = 0;
	while (out != NULL && out[0] != NULL && i < len && strlen(out[0]) == len)
	{
		if (out[0][i] != line[i + quoted])
			case_fail("wrong character in the long field");
		i += 997;
	}
	case_end(quoted ? "csv_line_split(quoted field of 100000 chars)"
		: "csv_line_split(plain field of 100000 chars)");
	csv_free(out);
	free(line);
}

static void	test_free_null(void)
{
	csv_free(NULL);
	case_begin();
	case_end("csv_free(NULL) does nothing");
}

int	main(void)
{
	judge_start(61);
	expect("a,b,c", W("a", "b", "c"));
	expect("", W(""));
	expect(",", W("", ""));
	expect("a,", W("a", ""));
	expect(",a", W("", "a"));
	expect("\"a,b\",c", W("a,b", "c"));
	expect("\"he said \"\"hi\"\"\"", W("he said \"hi\""));
	expect("\"\"", W(""));
	expect("\"\",x", W("", "x"));
	expect("abc", W("abc"));
	expect("ab,cd", W("ab", "cd"));
	test_many();
	test_long(0);
	test_long(1);
	expect("a, b", W("a", " b"));
	expect(" a , b ", W(" a ", " b "));
	expect("a b,c d", W("a b", "c d"));
	expect("a\tb,c", W("a\tb", "c"));
	expect("a\nb,c\r", W("a\nb", "c\r"));
	expect("\"a\nb\",c", W("a\nb", "c"));
	expect("\" a \",\"b \"", W(" a ", "b "));
	expect("\",\"", W(","));
	expect("\"a,b,c\"", W("a,b,c"));
	expect("\"a,\",\",b\"", W("a,", ",b"));
	expect("\"\"\"a\"", W("\"a"));
	expect("\"a\"\"b\"", W("a\"b"));
	expect("\"a\"\"\"", W("a\""));
	expect("\"\"\"\"", W("\""));
	expect("\"\"\"\"\"\"", W("\"\""));
	expect(",,,", W("", "", "", ""));
	expect("a,,b", W("a", "", "b"));
	expect(",,a", W("", "", "a"));
	expect("a,,", W("a", "", ""));
	expect("a,\"b\",c", W("a", "b", "c"));
	expect("\"a\",\"b\"", W("a", "b"));
	expect("x,\"\"", W("x", ""));
	expect("\"\",\"\"", W("", ""));
	expect_null("\"abc");
	expect_null("a\"b");
	expect_null("\"a\"b");
	expect_null("\"a\" ,b");
	expect_null("\"");
	expect_null("\"\"\"");
	expect_null("a,\"b");
	expect_null("a,b\"c");
	expect_null("\"a\"\"");
	expect_null("\"a\",\"b");
	expect_null("a,b,c\"d");
	expect_null("a,b,\"c");
	expect_null("\"a\",\"b\" ");
	expect_null("\"a\"\"b");
	expect_null("\"a\"x,b");
	expect_null(NULL);
	test_free_null();
	expect_alloc_fail("a,b,c", W("a", "b", "c"));
	expect_alloc_fail("\"x,y\",z", W("x,y", "z"));
	expect_alloc_fail("", W(""));
	expect_alloc_fail("abc", W("abc"));
	expect_alloc_fail("a,,\"\"\"\"", W("a", "", "\""));
	expect("one", W("one"));
	expect("\"q\",,", W("q", "", ""));
	return (judge_end());
}

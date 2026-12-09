#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "str_count_substr.h"

/* Both strings are exact-size heap copies: reading outside them is caught
** by the sanitizer. */
static void	expect(const char *hay, const char *needle, size_t want)
{
	char	*h;
	char	*n;
	char	name[320];
	char	x[96];
	char	y[96];
	size_t	got;

	judge_show(x, sizeof(x), hay);
	judge_show(y, sizeof(y), needle);
	snprintf(name, sizeof(name), "str_count_substr(%s, %s) == %zu", x, y, want);
	h = NULL;
	n = NULL;
	if (hay != NULL)
		h = strdup(hay);
	if (needle != NULL)
		n = strdup(needle);
	got = str_count_substr(h, n);
	case_begin();
	if (got != want)
		case_fail("wrong count");
	if ((h != NULL && strcmp(h, hay) != 0) || (n != NULL && strcmp(n, needle) != 0))
		case_fail("input was modified");
	case_end(name);
	free(h);
	free(n);
}

static void	test_long(void)
{
	char	*h;
	size_t	i;
	size_t	got;

	h = malloc(10001);
	i = 0;
	while (i < 10000)
	{
		h[i] = 'a';
		i++;
	}
	h[10000] = '\0';
	got = str_count_substr(h, "aaa");
	case_begin();
	if (got != 9998)
		case_fail("wrong count");
	case_end("str_count_substr(10000 times 'a', \"aaa\") == 9998");
	free(h);
}

int	main(void)
{
	judge_start(19);
	expect("abababa", "aba", 3);
	expect("aaaa", "aa", 3);
	expect("hello", "l", 2);
	expect("hello", "xyz", 0);
	expect("", "a", 0);
	expect("a", "", 0);
	expect("abc", "abcd", 0);
	expect("abc", "abc", 1);
	expect("aaa", "aaa", 1);
	expect(NULL, "a", 0);
	expect("a", NULL, 0);
	expect(NULL, NULL, 0);
	expect("", "", 0);
	expect("abcabcabc", "abc", 3);
	expect("abcabcabc", "ca", 2);
	expect("xyz", "z", 1);
	expect("xyz", "yz", 1);
	expect("xyz", "xz", 0);
	test_long();
	return (judge_end());
}

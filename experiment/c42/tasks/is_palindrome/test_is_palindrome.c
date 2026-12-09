#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "is_palindrome.h"

/* The text is copied into an exact-size heap buffer, so that reading before
** its start or after its end is caught by the sanitizer. */
static void	expect(const char *in, int want)
{
	char	*heap;
	char	name[160];
	char	a[96];
	int	got;

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "is_palindrome(%s) == %d", a, want);
	heap = NULL;
	if (in != NULL)
		heap = strdup(in);
	got = is_palindrome(heap);
	case_begin();
	if (got != want)
		case_fail("wrong value");
	if (heap != NULL && strcmp(heap, in) != 0)
		case_fail("input was modified");
	case_end(name);
	free(heap);
}

static void	expect_long(char middle, int want)
{
	char	*s;
	int	got;

	s = malloc(10001);
	memset(s, 'a', 10000);
	s[10000] = '\0';
	s[3000] = middle;
	got = is_palindrome(s);
	case_begin();
	if (got != want)
		case_fail("wrong value on a 10000 character string");
	case_end(want ? "is_palindrome(10000 times 'a') == 1"
		: "is_palindrome(10000 chars, one different) == 0");
	free(s);
}

int	main(void)
{
	judge_start(18);
	expect("", 1);
	expect("a", 1);
	expect("aa", 1);
	expect("ab", 0);
	expect("aba", 1);
	expect("abba", 1);
	expect("abca", 0);
	expect("Aa", 0);
	expect("ab ba", 1);
	expect("a b", 0);
	expect("racecar", 1);
	expect("racecars", 0);
	expect("abcdefedcba", 1);
	expect("abcdefgedcba", 0);
	expect(NULL, 0);
	expect("12321", 1);
	expect_long('a', 1);
	expect_long('b', 0);
	return (judge_end());
}

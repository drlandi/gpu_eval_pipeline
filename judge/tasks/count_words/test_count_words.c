#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "count_words.h"

/* The text is copied into an exact-size heap buffer, so that reading before
** its start or after its end is caught by the sanitizer. */
static void	expect(const char *in, char sep, size_t want)
{
	char	*heap;
	char	name[160];
	char	a[96];
	size_t	got;

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "count_words(%s, '%c') == %zu", a, sep, want);
	heap = NULL;
	if (in != NULL)
		heap = strdup(in);
	got = count_words(heap, sep);
	case_begin();
	if (got != want)
		case_fail("wrong value");
	if (heap != NULL && strcmp(heap, in) != 0)
		case_fail("input was modified");
	case_end(name);
	free(heap);
}

int	main(void)
{
	judge_start(17);
	expect("", ' ', 0);
	expect("hello", ' ', 1);
	expect("a b c", ' ', 3);
	expect("  a  b  ", ' ', 2);
	expect("   ", ' ', 0);
	expect(",,a,,b,", ',', 2);
	expect("a b", ',', 1);
	expect("a,b", ',', 2);
	expect(NULL, ' ', 0);
	expect("a", 'a', 0);
	expect("abab", 'a', 2);
	expect("one two three four five", ' ', 5);
	expect("a\tb", ' ', 1);
	expect("x", ' ', 1);
	expect(" x", ' ', 1);
	expect("x ", ' ', 1);
	expect("a\nb c", ' ', 2);
	return (judge_end());
}

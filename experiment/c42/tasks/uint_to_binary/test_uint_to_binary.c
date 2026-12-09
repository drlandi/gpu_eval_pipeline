#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "uint_to_binary.h"

static void	expect(unsigned long n, const char *want)
{
	char	*out;
	char	name[160];

	snprintf(name, sizeof(name), "uint_to_binary(%lu) == \"%s\"", n, want);
	out = uint_to_binary(n);
	case_begin();
	if (out == NULL)
		case_fail("returned NULL");
	else if (strcmp(out, want) != 0)
		case_fail("wrong result");
	case_end(name);
	free(out);
}

static void	expect_alloc_fail(unsigned long n, const char *want)
{
	char	*out;
	char	name[160];
	int	k;

	snprintf(name, sizeof(name), "uint_to_binary(%lu) when malloc fails", n);
	case_begin();
	k = 0;
	while (k < 3)
	{
		alloc_fail_after(k);
		out = uint_to_binary(n);
		if (alloc_failures() > 0 && out != NULL)
			case_fail("malloc failed but the function did not return NULL");
		if (alloc_failures() == 0 && (out == NULL || strcmp(out, want) != 0))
			case_fail("wrong result when no allocation failed");
		alloc_ok();
		free(out);
		k++;
	}
	case_end(name);
}

static void	test_top_bit(void)
{
	char	*out;
	size_t	i;
	int	bad;

	out = uint_to_binary(1UL << 63);
	bad = (out == NULL || strlen(out) != 64 || out[0] != '1');
	i = 1;
	while (!bad && i < 64)
	{
		if (out[i] != '0')
			bad = 1;
		i++;
	}
	case_begin();
	if (bad)
		case_fail("wrong result");
	case_end("uint_to_binary(1 << 63) == \"1\" and 63 zeros");
	free(out);
}

int	main(void)
{
	judge_start(16);
	expect(0, "0");
	expect(1, "1");
	expect(2, "10");
	expect(3, "11");
	expect(5, "101");
	expect(8, "1000");
	expect(255, "11111111");
	expect(256, "100000000");
	expect(1000, "1111101000");
	expect(2147483648UL, "10000000000000000000000000000000");
	expect(ULONG_MAX, "1111111111111111111111111111111111111111111111111111111111111111");
	test_top_bit();
	expect_alloc_fail(5, "101");
	expect_alloc_fail(0, "0");
	expect_alloc_fail(ULONG_MAX, "1111111111111111111111111111111111111111111111111111111111111111");
	expect(4294967295UL, "11111111111111111111111111111111");
	return (judge_end());
}

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "format_duration.h"

/* Independent formatter on the judge side. */
static void	want_of(unsigned long n, char *buf, size_t size)
{
	unsigned long	h;
	unsigned long	m;
	unsigned long	s;

	h = n / 3600;
	m = n % 3600 / 60;
	s = n % 60;
	if (n >= 3600)
		snprintf(buf, size, "%luh%02lum%02lus", h, m, s);
	else if (n >= 60)
		snprintf(buf, size, "%lum%02lus", m, s);
	else
		snprintf(buf, size, "%lus", s);
}

/* Returns 1 if format_duration(n) is exactly the expected text. */
static int	check(unsigned long n)
{
	char	*out;
	char	want[64];
	int		ok;

	want_of(n, want, sizeof(want));
	out = format_duration(n);
	ok = (out != NULL && strlen(out) == strlen(want)
			&& strcmp(out, want) == 0);
	free(out);
	return (ok);
}

static void	expect(unsigned long n, const char *want)
{
	char	*out;
	char	name[160];

	snprintf(name, sizeof(name), "format_duration(%lu) == \"%s\"", n, want);
	out = format_duration(n);
	case_begin();
	if (out == NULL)
		case_fail("returned NULL");
	else if (strcmp(out, want) != 0)
		case_fail("wrong result");
	case_end(name);
	free(out);
}

static void	expect_indep(unsigned long n)
{
	char	name[160];
	char	want[64];
	char	*out;

	want_of(n, want, sizeof(want));
	snprintf(name, sizeof(name), "format_duration(%lu) == \"%s\"", n, want);
	out = format_duration(n);
	case_begin();
	if (out == NULL)
		case_fail("returned NULL");
	else if (strlen(out) != strlen(want))
		case_fail("wrong length");
	else if (strcmp(out, want) != 0)
		case_fail("wrong result");
	case_end(name);
	free(out);
}

static void	expect_alloc_fail(unsigned long n)
{
	char	*out;
	char	name[160];
	char	want[64];
	int		k;

	want_of(n, want, sizeof(want));
	snprintf(name, sizeof(name), "format_duration(%lu) when malloc fails", n);
	case_begin();
	k = 0;
	while (k < 4)
	{
		alloc_fail_after(k);
		out = format_duration(n);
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

static void	test_boundaries(void)
{
	unsigned long	v[6];
	int				i;

	v[0] = 59;
	v[1] = 60;
	v[2] = 61;
	v[3] = 3599;
	v[4] = 3600;
	v[5] = 3601;
	case_begin();
	i = 0;
	while (i < 6)
	{
		if (!check(v[i]))
			case_fail("wrong result near 59/60/61 or 3599/3600/3601");
		i++;
	}
	case_end("boundaries 59, 60, 61, 3599, 3600, 3601");
}

/* hours H, then 59 minutes 59 seconds, and H with 00m00s */
static void	test_hours(unsigned long h)
{
	char			name[96];
	unsigned long	base;

	snprintf(name, sizeof(name), "%lu hours with 00m00s and 59m59s", h);
	base = h * 3600;
	case_begin();
	if (!check(base) || !check(base + 3599) || !check(base + 1)
		|| !check(base + 60))
		case_fail("wrong result");
	case_end(name);
}

static void	test_random(void)
{
	unsigned long	x;
	unsigned long	v;
	int				i;
	int				bad;

	x = 88172645463325252UL;
	bad = 0;
	i = 0;
	while (i < 100000)
	{
		x = x * 6364136223846793005UL + 1442695040888963407UL;
		v = x >> ((x >> 58) % 60);
		if (!check(v))
			bad++;
		i++;
	}
	case_begin();
	if (bad > 0)
		case_fail("some pseudo-random values give a wrong result");
	case_end("100000 pseudo-random values");
}

int	main(void)
{
	judge_start(27);
	expect(0, "0s");
	expect(5, "5s");
	expect(59, "59s");
	expect(60, "1m00s");
	expect(65, "1m05s");
	expect(600, "10m00s");
	expect(3599, "59m59s");
	expect(3600, "1h00m00s");
	expect(3725, "1h02m05s");
	expect(86400, "24h00m00s");
	expect(360000, "100h00m00s");
	test_boundaries();
	test_hours(1);
	test_hours(9);
	test_hours(10);
	test_hours(99);
	test_hours(100);
	test_hours(1000);
	test_hours(ULONG_MAX / 3600 - 1);
	expect_indep(ULONG_MAX);
	expect_indep(ULONG_MAX - 1);
	test_random();
	expect_alloc_fail(0);
	expect_alloc_fail(5);
	expect_alloc_fail(65);
	expect_alloc_fail(3725);
	expect_alloc_fail(ULONG_MAX);
	return (judge_end());
}

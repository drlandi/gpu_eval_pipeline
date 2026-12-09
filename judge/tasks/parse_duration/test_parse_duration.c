#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "parse_duration.h"

#define UNSET 0x5A5A5A5A5A5A5A5AUL

/* Runs parse_duration on an exact-size heap copy of in (so that a read
** past the end is caught by the sanitizer). want_ok 0 means an error is
** expected and *seconds must stay UNSET. Returns 1 if all is right. */
static int	run(const char *in, int want_ok, unsigned long want)
{
	char			*heap;
	unsigned long	out;
	int				rc;
	int				ok;

	heap = NULL;
	if (in != NULL)
		heap = strdup(in);
	out = UNSET;
	rc = parse_duration(heap, &out);
	ok = 1;
	if (want_ok && (rc != 0 || out != want))
		ok = 0;
	if (!want_ok && (rc != -1 || out != UNSET))
		ok = 0;
	free(heap);
	return (ok);
}

static void	expect(const char *in, unsigned long want)
{
	char	name[160];
	char	a[96];

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "parse_duration(%s) == %lu", a, want);
	case_begin();
	if (!run(in, 1, want))
		case_fail("wrong result");
	case_end(name);
}

static void	expect_err(const char *in)
{
	char	name[160];
	char	a[96];

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "parse_duration(%s) == -1", a);
	case_begin();
	if (!run(in, 0, 0))
		case_fail("expected -1 and *seconds unchanged");
	case_end(name);
}

static void	test_null_seconds(void)
{
	char	*heap;

	heap = strdup("5s");
	case_begin();
	if (parse_duration(heap, NULL) != -1)
		case_fail("expected -1");
	case_end("parse_duration(\"5s\", NULL) == -1");
	free(heap);
}

static void	test_long_zeros(void)
{
	char			*s;
	unsigned long	out;
	int				rc;

	s = malloc(44);
	memset(s, '0', 40);
	memcpy(s + 40, "7m", 3);
	out = UNSET;
	rc = parse_duration(s, &out);
	case_begin();
	if (rc != 0 || out != 420)
		case_fail("40 zeros then 7m must give 420");
	case_end("parse_duration(40 zeros then \"7m\") == 420");
	free(s);
}

/* Independent formatter on the judge side: random h, m, s (0..200) and a
** random non-empty subset of the three components. */
static void	test_random(void)
{
	unsigned long	x;
	unsigned long	c[3];
	unsigned long	want;
	char			buf[64];
	int				i;
	int				bad;
	unsigned long	mask;

	x = 123456789UL;
	bad = 0;
	i = 0;
	while (i < 20000)
	{
		x = x * 6364136223846793005UL + 1442695040888963407UL;
		c[0] = (x >> 20) % 201;
		c[1] = (x >> 32) % 201;
		c[2] = (x >> 44) % 201;
		mask = (x >> 8) % 7 + 1;
		buf[0] = '\0';
		want = 0;
		if ((mask & 1) != 0)
		{
			snprintf(buf + strlen(buf), 32, "%luh", c[0]);
			want += c[0] * 3600;
		}
		if ((mask & 2) != 0)
		{
			snprintf(buf + strlen(buf), 32, "%lum", c[1]);
			want += c[1] * 60;
		}
		if ((mask & 4) != 0)
		{
			snprintf(buf + strlen(buf), 32, "%lus", c[2]);
			want += c[2];
		}
		if (!run(buf, 1, want))
			bad++;
		i++;
	}
	case_begin();
	if (bad > 0)
		case_fail("some pseudo-random durations give a wrong result");
	case_end("20000 pseudo-random durations");
}

int	main(void)
{
	judge_start(60);
	expect("0s", 0);
	expect("5m00s", 300);
	expect("1h02m05s", 3725);
	expect("90s", 90);
	expect("2h", 7200);
	expect("1h30s", 3630);
	expect_err("");
	expect("1h", 3600);
	expect("7m", 420);
	expect("5s", 5);
	expect("1h2m", 3720);
	expect("3m4s", 184);
	expect("10h20m30s", 37230);
	expect("05s", 5);
	expect("0001h0002m0003s", 3723);
	test_long_zeros();
	expect("75m", 4500);
	expect("1h90m", 9000);
	expect("999h59m59s", 3599999);
	expect("18446744073709551615s", 18446744073709551615UL);
	expect("5124095576030431h15s", 18446744073709551615UL);
	expect("307445734561825860m15s", 18446744073709551615UL);
	expect("5124095576030431h", 18446744073709551600UL);
	expect("307445734561825860m", 18446744073709551600UL);
	expect_err("18446744073709551616s");
	expect_err("5124095576030432h");
	expect_err("307445734561825861m");
	expect_err("5124095576030431h16s");
	expect_err("5124095576030431h1m");
	expect_err("307445734561825860m16s");
	expect_err("1h18446744073709551615s");
	expect_err("18446744073709551615h");
	expect_err("99999999999999999999999999999s");
	expect_err("100000000000000000000000000000000m");
	expect_err("5s1m");
	expect_err("1m2m");
	expect_err("1s1s");
	expect_err("1h1h");
	expect_err("1m1h");
	expect_err("1h2s3m");
	expect_err("15");
	expect_err("h");
	expect_err("s");
	expect_err("1h05");
	expect_err("m5s");
	expect_err("1hm");
	expect_err("1H");
	expect_err("5S");
	expect_err("1h 2m");
	expect_err(" 5s");
	expect_err("5s ");
	expect_err("+5s");
	expect_err("-5s");
	expect_err("5sx");
	expect_err("1.5s");
	expect_err("1h2m3s4");
	expect_err("x5s");
	expect_err(NULL);
	test_null_seconds();
	test_random();
	return (judge_end());
}

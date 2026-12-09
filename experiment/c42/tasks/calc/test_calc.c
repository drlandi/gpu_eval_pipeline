#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "calc.h"

#define UNSET 777777L

/* The expression is an exact-size heap copy: reading past its NUL is caught
** by the sanitizer. */
static void	expect(const char *in, long want)
{
	char	*heap;
	char	name[320];
	char	a[96];
	long	res;
	int		rc;

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "calc(%s) == %ld", a, want);
	heap = strdup(in);
	res = UNSET;
	rc = calc(heap, &res);
	case_begin();
	if (rc != 0)
		case_fail("returned -1 for a valid expression");
	else if (res != want)
		case_fail("wrong value");
	if (strcmp(heap, in) != 0)
		case_fail("input was modified");
	case_end(name);
	free(heap);
}

static void	expect_err(const char *in)
{
	char	*heap;
	char	name[320];
	char	a[96];
	long	res;
	int		rc;

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "calc(%s) is an error", a);
	heap = strdup(in);
	res = UNSET;
	rc = calc(heap, &res);
	case_begin();
	if (rc != -1)
		case_fail("expected -1");
	if (res != UNSET)
		case_fail("*result was written on an error");
	case_end(name);
	free(heap);
}

static void	test_null(void)
{
	long	res;

	res = UNSET;
	case_begin();
	if (calc(NULL, &res) != -1 || res != UNSET)
		case_fail("calc(NULL, &r) must be -1 and leave r alone");
	case_end("calc(NULL, &result) is an error");
	case_begin();
	if (calc("1+2", NULL) != -1)
		case_fail("expected -1");
	case_end("calc(\"1+2\", NULL) is an error");
}

static void	test_nesting(void)
{
	char	*s;
	long	res;
	int		i;

	s = malloc(2002 + 1);
	i = 0;
	while (i < 1000)
	{
		s[i] = '(';
		s[1001 + i] = ')';
		i++;
	}
	s[1000] = '7';
	s[2001] = '\0';
	res = UNSET;
	case_begin();
	if (calc(s, &res) != 0 || res != 7)
		case_fail("1000 levels of parentheses must work");
	case_end("calc(1000 nested parentheses around 7) == 7");
	free(s);
}

static void	test_chain(char op, long want)
{
	char	*s;
	long	res;
	int		i;

	s = malloc(2 * 10000 + 1);
	i = 0;
	while (i < 10000)
	{
		s[2 * i] = '1';
		s[2 * i + 1] = op;
		i++;
	}
	s[2 * 10000 - 1] = '\0';
	res = UNSET;
	case_begin();
	if (calc(s, &res) != 0 || res != want)
		case_fail("wrong result for a 10000-term chain");
	case_end(op == '+' ? "calc(10000 terms 1+1+...+1) == 10000"
		: "calc(10000 terms 1-1-...-1) == -9998");
	free(s);
}

static unsigned	g_seed = 12345;

static int	rnd(int n)
{
	g_seed = g_seed * 1103515245u + 12345u;
	return ((int)((g_seed >> 16) % (unsigned)n));
}

static void	put(char *b, size_t *len, const char *t)
{
	while (rnd(4) == 0)
		b[(*len)++] = ' ';
	while (*t != '\0')
		b[(*len)++] = *t++;
	while (rnd(4) == 0)
		b[(*len)++] = ' ';
	b[*len] = '\0';
}

static void	gen_expr(char *b, size_t *len, int d, long *v, int *ok);

static void	gen_factor(char *b, size_t *len, int d, long *v, int *ok)
{
	int		k;
	char	num[8];

	k = rnd(6);
	if (d <= 0 || *len > 2500 || k < 3)
	{
		*v = rnd(13);
		snprintf(num, sizeof(num), "%ld", *v);
		put(b, len, num);
	}
	else if (k < 5)
	{
		put(b, len, "(");
		gen_expr(b, len, d - 1, v, ok);
		put(b, len, ")");
	}
	else
	{
		put(b, len, "-");
		gen_factor(b, len, d - 1, v, ok);
		*v = -*v;
	}
}

static void	gen_term(char *b, size_t *len, int d, long *v, int *ok)
{
	long	r;
	int		more;
	int		div;

	gen_factor(b, len, d, v, ok);
	more = rnd(3);
	while (more-- > 0)
	{
		div = rnd(2);
		put(b, len, div ? "/" : "*");
		gen_factor(b, len, d, &r, ok);
		if (div && r == 0)
			*ok = 0;
		else if (div)
			*v = *v / r;
		else if (__builtin_mul_overflow(*v, r, v))
			*ok = 0;
	}
}

static void	gen_expr(char *b, size_t *len, int d, long *v, int *ok)
{
	long	r;
	int		more;
	int		sub;

	gen_term(b, len, d, v, ok);
	more = rnd(3);
	while (more-- > 0)
	{
		sub = rnd(2);
		put(b, len, sub ? "-" : "+");
		gen_term(b, len, d, &r, ok);
		if (sub && __builtin_sub_overflow(*v, r, v))
			*ok = 0;
		else if (!sub && __builtin_add_overflow(*v, r, v))
			*ok = 0;
	}
}

static void	test_random(void)
{
	char	buf[8192];
	char	*heap;
	size_t	len;
	long	want;
	long	res;
	int		ok;
	int		tested;
	int		bad;
	int		i;

	tested = 0;
	bad = 0;
	i = 0;
	while (i < 3000)
	{
		len = 0;
		ok = 1;
		buf[0] = '\0';
		gen_expr(buf, &len, 6, &want, &ok);
		i++;
		if (!ok)
			continue ;
		heap = strdup(buf);
		res = UNSET;
		if (calc(heap, &res) != 0 || res != want)
			bad++;
		tested++;
		free(heap);
	}
	case_begin();
	if (bad > 0)
		case_fail("a random expression gave the wrong value");
	if (tested < 500)
		case_fail("JUDGE: too few random expressions");
	case_end("calc on random expressions (nesting up to 6, random spaces)");
}

int	main(void)
{
	judge_start(123);
	expect("1+2*3", 7);
	expect("(1+2)*3", 9);
	expect(" 10 / 3 ", 3);
	expect("2*(3+4)*5", 70);
	expect("1-2-3", -4);
	expect("100/10/5", 2);
	expect("0", 0);
	expect("42", 42);
	expect("007", 7);
	expect("1+2", 3);
	expect("2*3+4", 10);
	expect("2+3*4", 14);
	expect("2*3*4", 24);
	expect("8/2/2", 2);
	expect("8-3-2", 3);
	expect("2-3*4", -10);
	expect("10-2*3-1", 3);
	expect("1+2+3+4", 10);
	expect("2*3-4*5", -14);
	expect("100/3*3", 99);
	expect("7/2", 3);
	expect("-7/2", -3);
	expect("7/-2", -3);
	expect("-7/-2", 3);
	expect("1/2", 0);
	expect("0/5", 0);
	expect("-1/2", 0);
	expect("7-8/3", 5);
	expect("-5", -5);
	expect("--5", 5);
	expect("---5", -5);
	expect("2*-3", -6);
	expect("-(2+3)", -5);
	expect("-2*3", -6);
	expect("2--3", 5);
	expect("2- -3", 5);
	expect("-(-(4))", 4);
	expect("-0", 0);
	expect("3*-(1+1)", -6);
	expect("(5)", 5);
	expect("((5))", 5);
	expect("(1+2)*(3+4)", 21);
	expect("((1+2)*3)-4", 5);
	expect("2*(3+(4-1)*2)", 18);
	expect("10/(2+3)", 2);
	expect("(2+3)*(2+3)", 25);
	expect("(((1)))+(((2)))", 3);
	expect("  1+2", 3);
	expect("1+2  ", 3);
	expect(" 1 + 2 * 3 ", 7);
	expect("1 +2", 3);
	expect("( 1 + 2 ) * 3", 9);
	expect("(1+2 )*3", 9);
	expect("( 1)", 1);
	expect("(1 )", 1);
	expect("- 5", -5);
	expect("2 * - 3", -6);
	expect("2 *( 3 )", 6);
	expect("   42   ", 42);
	expect("9223372036854775807", LONG_MAX);
	expect("-9223372036854775807", -LONG_MAX);
	expect("-9223372036854775807-1", LONG_MIN);
	expect("9223372036854775806+1", LONG_MAX);
	expect("-9223372036854775807+0-1", LONG_MIN);
	expect("4611686018427387903*2", 9223372036854775806L);
	expect("-4611686018427387904*2", LONG_MIN);
	expect("(-9223372036854775807-1)/1", LONG_MIN);
	expect("(-9223372036854775807-1)/2", LONG_MIN / 2);
	expect("(-9223372036854775807-1)/-2", -(LONG_MIN / 2));
	expect("(-9223372036854775807-1)+9223372036854775807", -1);
	expect("0000000000000000000000000000000012", 12);
	expect_err("");
	expect_err("   ");
	expect_err("1+");
	expect_err("*2");
	expect_err("1 2");
	expect_err("()");
	expect_err("(1");
	expect_err("1)");
	expect_err("1+2)");
	expect_err("1+*2");
	expect_err("1+a");
	expect_err("a");
	expect_err("12a");
	expect_err("1 2+3");
	expect_err("+5");
	expect_err("1++2");
	expect_err("1+-");
	expect_err("-");
	expect_err("(");
	expect_err(")");
	expect_err("( )");
	expect_err("(1+)");
	expect_err("1(2)");
	expect_err("(1)(2)");
	expect_err("(1)2");
	expect_err("2(3)");
	expect_err("1.5+1");
	expect_err("0x10");
	expect_err("1\t+2");
	expect_err("1+2\n");
	expect_err("1/0");
	expect_err("5/(3-3)");
	expect_err("0/0");
	expect_err("1+2/(1-1)");
	expect_err("9223372036854775807+1");
	expect_err("-9223372036854775807-2");
	expect_err("(-9223372036854775807-1)-1");
	expect_err("9223372036854775807*2");
	expect_err("(-9223372036854775807-1)/-1");
	expect_err("-(-9223372036854775807-1)");
	expect_err("(-9223372036854775807-1)*-1");
	expect_err("9223372036854775808");
	expect_err("-9223372036854775808");
	expect_err("123456789012345678901234567890");
	expect_err("1+9223372036854775808");
	expect_err("4611686018427387904*2");
	test_null();
	test_nesting();
	test_chain('+', 10000);
	test_chain('-', -9998);
	test_random();
	return (judge_end());
}

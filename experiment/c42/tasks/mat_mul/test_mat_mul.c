#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "mat_mul.h"

typedef struct s_args
{
	const int	*ad;
	size_t		ar;
	size_t		ac;
	const int	*bd;
	size_t		br;
	size_t		bc;
}	t_args;

/* Exact-size heap copy: reading outside it is caught by the sanitizer. */
static int	*copy_in(const int *src, size_t n)
{
	int	*p;

	if (src == NULL)
		return (NULL);
	p = malloc(n > 0 ? n * sizeof(int) : 1);
	if (n > 0)
		memcpy(p, src, n * sizeof(int));
	return (p);
}

static void	naive(const t_args *g, long long *res)
{
	size_t	r;
	size_t	c;
	size_t	k;

	r = 0;
	while (r < g->ar)
	{
		c = 0;
		while (c < g->bc)
		{
			res[r * g->bc + c] = 0;
			k = 0;
			while (k < g->ac)
			{
				res[r * g->bc + c] += (long long)g->ad[r * g->ac + k]
					* (long long)g->bd[k * g->bc + c];
				k++;
			}
			c++;
		}
		r++;
	}
}

/* Runs mat_mul on g. want == NULL: NULL expected, else want has the
** ar * bc expected values. Budget < 0: normal run; otherwise an allocation
** failure is injected after that many successful allocations. */
static void	run(const t_args *g, const long long *want, int budget,
	const char *name)
{
	int			*ad;
	int			*bd;
	t_mat		a;
	t_mat		b;
	long long	*out;
	int			inj;

	ad = copy_in(g->ad, g->ar * g->ac);
	bd = copy_in(g->bd, g->br * g->bc);
	a = (t_mat){ad, g->ar, g->ac};
	b = (t_mat){bd, g->br, g->bc};
	if (budget >= 0)
		alloc_fail_after(budget);
	out = mat_mul(&a, &b);
	inj = alloc_failures();
	alloc_ok();
	case_begin();
	if (want == NULL && out != NULL)
		case_fail("expected NULL");
	if (want != NULL && inj > 0 && out != NULL)
		case_fail("allocation failed but the result is not NULL");
	if (want != NULL && inj == 0 && out == NULL)
		case_fail("returned NULL");
	if (want != NULL && out != NULL
		&& memcmp(out, want, g->ar * g->bc * sizeof(long long)) != 0)
		case_fail("wrong product");
	if (ad != NULL && memcmp(ad, g->ad, g->ar * g->ac * sizeof(int)) != 0)
		case_fail("matrix a was modified");
	if (bd != NULL && memcmp(bd, g->bd, g->br * g->bc * sizeof(int)) != 0)
		case_fail("matrix b was modified");
	case_end(name);
	free(out);
	free(ad);
	free(bd);
}

static void	known(const int *ad, size_t ar, size_t ac, const int *bd,
	size_t bc, const long long *want, const char *name)
{
	t_args	g;

	g = (t_args){ad, ar, ac, bd, ac, bc};
	run(&g, want, -1, name);
}

static void	expect_null(size_t ar, size_t ac, size_t br, size_t bc,
	const char *name)
{
	static const int	d[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
	t_args				g;

	g = (t_args){d, ar, ac, d, br, bc};
	run(&g, NULL, -1, name);
}

/* Huge dimensions with a tiny data array: must return NULL without
** reading data. The data pointers are exact 4-byte heap blocks. */
static void	expect_huge(size_t ar, size_t bc, const char *name)
{
	int		*one;
	t_mat	a;
	t_mat	b;
	void	*out;

	one = malloc(sizeof(int));
	*one = 7;
	a = (t_mat){one, ar, 1};
	b = (t_mat){one, 1, bc};
	out = mat_mul(&a, &b);
	case_begin();
	if (out != NULL)
		case_fail("expected NULL");
	case_end(name);
	free(out);
	free(one);
}

static void	test_known(void)
{
	static const int		x[] = {1, 2, 3, 4, 5, 6};
	static const int		y[] = {7, 8, 9, 10, 11, 12};
	static const int		s[] = {3, 4};
	static const int		sq[] = {1, 2, 3, 4};
	static const int		sq2[] = {5, 6, 7, 8};
	static const long long	w1[] = {12};
	static const long long	w2[] = {19, 22, 43, 50};
	static const long long	w3[] = {58, 64, 139, 154};
	static const long long	w4[] = {27, 30, 33, 61, 68, 75, 95, 106, 117};

	known(s, 1, 1, s + 1, 1, w1, "[3] x [4] = [12]");
	known(sq, 2, 2, sq2, 2, w2, "2x2 times 2x2");
	known(x, 2, 3, y, 2, w3, "2x3 times 3x2 gives 2x2");
	known(x, 3, 2, y, 3, w4, "3x2 times 2x3 gives 3x3");
}

static void	test_shapes(void)
{
	static const int		u[] = {1, 2, 3};
	static const int		v[] = {4, 5, 6};
	static const long long	dot[] = {32};
	static const long long	outer[] = {4, 5, 6, 8, 10, 12, 12, 15, 18};
	static const int		id[] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
	static const int		m[] = {-1, 2, 3, 4, 5, -6, 7, 8, 9};
	static const long long	mw[] = {-1, 2, 3, 4, 5, -6, 7, 8, 9};

	known(u, 1, 3, v, 1, dot, "row vector times column vector");
	known(u, 3, 1, v, 3, outer, "column vector times row vector");
	known(id, 3, 3, m, 3, mw, "identity times M");
	known(m, 3, 3, id, 3, mw, "M times identity");
}

static void	test_values(void)
{
	static const int		z[] = {0, 0, 0, 0, 0, 0};
	static const int		k[] = {1, 2, 3, 4, 5, 6};
	static const long long	zw[] = {0, 0, 0, 0};
	static const int		n1[] = {-1, 2, 3, -4};
	static const int		n2[] = {-5, 6, 7, -8};
	static const long long	nw[] = {19, -22, -43, 50};
	static const int		mn[] = {INT_MIN};
	static const int		mx[] = {INT_MAX};
	static const long long	w1[] = {(long long)INT_MIN * INT_MIN};
	static const long long	w2[] = {(long long)INT_MAX * INT_MAX};
	static const long long	w3[] = {(long long)INT_MIN * INT_MAX};

	known(z, 2, 3, k, 2, zw, "zero matrix times matrix");
	known(n1, 2, 2, n2, 2, nw, "negative values");
	known(mn, 1, 1, mn, 1, w1, "INT_MIN * INT_MIN");
	known(mx, 1, 1, mx, 1, w2, "INT_MAX * INT_MAX");
	known(mn, 1, 1, mx, 1, w3, "INT_MIN * INT_MAX");
}

static void	test_big_sums(void)
{
	int			*big;
	long long	w[4];
	t_args		g;
	size_t		i;

	big = malloc(2000 * sizeof(int));
	i = 0;
	while (i < 2000)
		big[i++] = 1000000;
	g = (t_args){big, 1, 1000, big, 1000, 1};
	w[0] = 1000LL * 1000000 * 1000000;
	run(&g, w, -1, "1000 terms of 10^6 * 10^6 exceed 32 bits");
	g = (t_args){big, 2, 1000, big, 1000, 2};
	w[1] = w[0];
	w[2] = w[0];
	w[3] = w[0];
	run(&g, w, -1, "2x1000 times 1000x2 of 10^6");
	free(big);
}

static void	lcg_fill(int *p, size_t n, unsigned long long *st, int range)
{
	size_t	i;

	i = 0;
	while (i < n)
	{
		*st = *st * 6364136223846793005ULL + 1442695040888963407ULL;
		p[i] = (int)((*st >> 33) % (2 * (unsigned long long)range + 1))
			- range;
		i++;
	}
}

static void	random_case(int range, const char *name)
{
	unsigned long long	st;
	int					ad[7 * 13];
	int					bd[13 * 5];
	long long			want[7 * 5];
	t_args				g;

	st = 12345;
	lcg_fill(ad, 7 * 13, &st, range);
	lcg_fill(bd, 13 * 5, &st, range);
	g = (t_args){ad, 7, 13, bd, 13, 5};
	naive(&g, want);
	run(&g, want, -1, name);
}

static void	test_random(void)
{
	random_case(1000, "7x13 times 13x5, small random values");
	random_case(1 << 28, "7x13 times 13x5, large random values");
}

static void	test_null_and_dims(void)
{
	static const int	d[4] = {1, 2, 3, 4};
	t_mat				m;

	m = (t_mat){d, 2, 2};
	case_begin();
	if (mat_mul(NULL, &m) != NULL)
		case_fail("expected NULL");
	case_end("NULL a returns NULL");
	case_begin();
	if (mat_mul(&m, NULL) != NULL)
		case_fail("expected NULL");
	case_end("NULL b returns NULL");
	case_begin();
	if (mat_mul(NULL, NULL) != NULL)
		case_fail("expected NULL");
	case_end("NULL a and NULL b return NULL");
	expect_null(2, 3, 2, 3, "2x3 times 2x3 (mismatch) returns NULL");
	expect_null(1, 2, 1, 2, "1x2 times 1x2 (mismatch) returns NULL");
	expect_null(2, 1, 2, 1, "2x1 times 2x1 (mismatch) returns NULL");
	expect_null(0, 2, 2, 2, "0 rows in a returns NULL");
	expect_null(2, 2, 2, 0, "0 columns in b returns NULL");
	expect_null(0, 0, 0, 0, "0x0 times 0x0 returns NULL");
	expect_null(0, 0, 0, 3, "0x0 times 0x3 returns NULL");
}

static void	test_inner_zero(void)
{
	static const long long	z12[12] = {0};
	t_args					g;

	g = (t_args){NULL, 3, 0, NULL, 0, 4};
	run(&g, z12, -1, "3x0 times 0x4 gives a 3x4 matrix of zeros");
	g = (t_args){NULL, 1, 0, NULL, 0, 1};
	run(&g, z12, -1, "1x0 times 0x1 gives [0]");
	g = (t_args){NULL, 2, 0, NULL, 0, 1};
	run(&g, z12, -1, "2x0 times 0x1 gives two zeros");
}

static void	test_overflow(void)
{
	expect_huge(SIZE_MAX / 2 + 1, 2, "rows * cols wraps to 0");
	expect_huge(SIZE_MAX / 4, 8, "rows * cols overflows size_t");
	expect_huge(SIZE_MAX / 8 + 1, 1, "size * 8 wraps to 0");
	expect_huge(SIZE_MAX / 4, 2, "rows * cols * 8 overflows size_t");
	expect_huge(1, SIZE_MAX / 8 + 1, "1 x huge: size * 8 wraps to 0");
	expect_huge(SIZE_MAX, SIZE_MAX, "rows and cols both SIZE_MAX");
}

static void	test_alloc_fails(void)
{
	static const int		x[] = {1, 2, 3, 4, 5, 6};
	static const int		y[] = {7, 8, 9, 10, 11, 12};
	static const long long	w[] = {58, 64, 139, 154};
	t_args					g;

	g = (t_args){x, 2, 3, y, 3, 2};
	run(&g, w, 0, "no memory: returns NULL");
	run(&g, w, 1, "one allocation allowed: NULL or correct");
	run(&g, w, 2, "two allocations allowed: NULL or correct");
}

int	main(void)
{
	judge_start(39);
	test_known();
	test_shapes();
	test_values();
	test_big_sums();
	test_random();
	test_null_and_dims();
	test_inner_zero();
	test_overflow();
	test_alloc_fails();
	return (judge_end());
}

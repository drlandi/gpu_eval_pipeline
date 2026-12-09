#include <limits.h>
#include <stdlib.h>
#include "judge.h"
#include "alloc_fail.h"
#include "vec.h"

static int	g_model[100200];
static unsigned int	g_seed = 12345;

static void	check(int ok, const char *what)
{
	case_begin();
	if (!ok)
		case_fail("check failed");
	case_end(what);
}

static unsigned int	lcg(void)
{
	g_seed = g_seed * 1103515245u + 12345u;
	return ((g_seed >> 16) & 0x7fff);
}

static int	same(const t_vec *v, const int *m, size_t n)
{
	size_t	i;

	if (v == NULL || v->size != n)
		return (0);
	i = 0;
	while (i < n)
	{
		if (v->data[i] != m[i])
			return (0);
		i++;
	}
	return (1);
}

static t_vec	*filled(int n)
{
	t_vec	*v;
	int		i;

	v = vec_new();
	i = 0;
	while (v != NULL && i < n)
	{
		vec_insert(v, v->size, i);
		i++;
	}
	return (v);
}

static void	model_insert(size_t *n, size_t idx, int value)
{
	size_t	i;

	i = *n;
	while (i > idx)
	{
		g_model[i] = g_model[i - 1];
		i--;
	}
	g_model[idx] = value;
	(*n)++;
}

static void	model_erase(size_t *n, size_t idx)
{
	size_t	i;

	i = idx;
	while (i + 1 < *n)
	{
		g_model[i] = g_model[i + 1];
		i++;
	}
	(*n)--;
}

static void	test_insert(void)
{
	t_vec		*v;
	const int	a[] = {1, 2, 3};
	const int	b[] = {0, 1, 2, 3};
	const int	c[] = {0, 1, 9, 2, 3};
	const int	d[] = {0, 1, 9, 2, 3, 7};

	v = vec_new();
	check(v != NULL && v->size == 0, "vec_new returns an empty vector");
	check(vec_insert(v, 0, 1) == 0 && vec_insert(v, 1, 2) == 0
		&& vec_insert(v, 2, 3) == 0 && same(v, a, 3), "append 1 2 3");
	check(vec_insert(v, 0, 0) == 0 && same(v, b, 4), "insert at the front");
	check(vec_insert(v, 2, 9) == 0 && same(v, c, 5), "insert in the middle");
	check(vec_insert(v, 5, 7) == 0 && same(v, d, 6),
		"insert at index == size appends");
	check(vec_insert(v, 7, 5) == -1 && same(v, d, 6),
		"index > size returns -1 and changes nothing");
	check(vec_insert(v, (size_t)-1, 5) == -1 && same(v, d, 6),
		"huge index returns -1 and changes nothing");
	vec_free(v);
}

static void	test_erase(void)
{
	t_vec		*v;
	const int	b[] = {1, 2, 3, 4, 5};
	const int	c[] = {1, 2, 4, 5};
	const int	d[] = {1, 2, 4};

	v = filled(6);
	check(vec_erase(v, 0) == 0 && same(v, b, 5), "erase the first");
	check(vec_erase(v, 2) == 0 && same(v, c, 4), "erase in the middle");
	check(vec_erase(v, 3) == 0 && same(v, d, 3), "erase the last");
	check(vec_erase(v, 3) == -1 && same(v, d, 3),
		"erase at index == size returns -1");
	check(vec_erase(v, 100) == -1 && same(v, d, 3),
		"erase far out of range returns -1");
	vec_erase(v, 0);
	vec_erase(v, 1);
	check(v->size == 1 && v->data[0] == 2, "erase down to one element");
	check(vec_erase(v, 0) == 0 && v->size == 0, "erase the only element");
	check(vec_erase(v, 0) == -1 && v->size == 0, "erase on empty returns -1");
	check(vec_insert(v, 0, 5) == 0 && v->size == 1 && v->data[0] == 5,
		"reuse after erasing everything");
	vec_free(v);
}

static void	test_every_size(void)
{
	t_vec	*v;
	int		n;
	int		bad;

	bad = 0;
	n = 1;
	while (n <= 300)
	{
		v = filled(n);
		if (v == NULL || vec_erase(v, 0) != 0 || v->size != (size_t)n - 1
			|| (n > 1 && (v->data[0] != 1 || v->data[n - 2] != n - 1)))
			bad++;
		if (v != NULL && vec_erase(v, v->size) != -1)
			bad++;
		vec_free(v);
		v = filled(n);
		if (v == NULL || vec_erase(v, v->size - 1) != 0
			|| v->size != (size_t)n - 1 || (n > 1 && v->data[n - 2] != n - 2))
			bad++;
		vec_free(v);
		n++;
	}
	check(bad == 0, "erase first and last at every size 1..300");
}

static void	test_values_null(void)
{
	t_vec		*v;
	t_vec		*w;
	const int	a[] = {INT_MIN, -1, 0, INT_MAX};

	check(vec_insert(NULL, 0, 1) == -1, "insert on NULL vector returns -1");
	check(vec_erase(NULL, 0) == -1, "erase on NULL vector returns -1");
	vec_free(NULL);
	v = vec_new();
	vec_insert(v, 0, 0);
	vec_insert(v, 0, -1);
	vec_insert(v, 0, INT_MIN);
	vec_insert(v, 3, INT_MAX);
	check(same(v, a, 4), "INT_MIN and INT_MAX are stored");
	w = vec_new();
	vec_insert(w, 0, 20);
	vec_erase(v, 0);
	check(w->size == 1 && w->data[0] == 20 && v->size == 3,
		"two vectors are independent");
	vec_free(v);
	vec_free(w);
}

static void	test_large(void)
{
	t_vec	*v;
	int		i;
	int		bad;

	v = vec_new();
	bad = 0;
	i = 0;
	while (i < 100000)
	{
		if (vec_insert(v, v->size, i) != 0)
			bad++;
		i++;
	}
	check(bad == 0 && v->size == 100000, "100000 appends all succeed");
	i = 0;
	while (i < 100000)
	{
		if (v->data[i] != i)
			bad++;
		i++;
	}
	check(bad == 0, "100000 appends keep their order");
	i = 0;
	while (v->size > 0 && vec_erase(v, v->size - 1) == 0)
		i++;
	check(i == 100000 && v->size == 0, "100000 erases at the end");
	vec_free(v);
}

static void	test_front(void)
{
	t_vec	*v;
	int		i;
	int		bad;

	v = vec_new();
	bad = 0;
	i = 0;
	while (i < 2000)
	{
		if (vec_insert(v, 0, i) != 0)
			bad++;
		i++;
	}
	i = 0;
	while (i < 2000)
	{
		if (v->data[i] != 1999 - i)
			bad++;
		i++;
	}
	check(bad == 0 && v->size == 2000, "2000 inserts at the front");
	i = 0;
	while (v->size > 0 && v->data[0] == 1999 - i && vec_erase(v, 0) == 0)
		i++;
	check(i == 2000, "2000 erases at the front");
	vec_free(v);
}

static void	test_random(void)
{
	t_vec	*v;
	size_t	n;
	size_t	idx;
	int		step;
	int		bad;

	v = vec_new();
	n = 0;
	bad = 0;
	step = 0;
	while (step < 20000)
	{
		idx = lcg() % (n + 2);
		if (lcg() % 5 < 3 && n < 200)
		{
			if ((vec_insert(v, idx, step) == 0) != (idx <= n))
				bad++;
			else if (idx <= n)
				model_insert(&n, idx, step);
		}
		else
		{
			if ((vec_erase(v, idx) == 0) != (idx < n))
				bad++;
			else if (idx < n)
				model_erase(&n, idx);
		}
		if (!same(v, g_model, n))
			bad++;
		step++;
	}
	check(bad == 0, "20000 random inserts and erases match a model");
	vec_free(v);
}

static void	test_new_fails(void)
{
	t_vec	*v;
	int		n;
	int		ok;

	alloc_fail_after(0);
	v = vec_new();
	alloc_ok();
	check(v == NULL, "vec_new returns NULL when allocation fails");
	vec_free(v);
	ok = 1;
	n = 1;
	while (n <= 3)
	{
		alloc_fail_after(n);
		v = vec_new();
		alloc_ok();
		if (v != NULL && (vec_insert(v, 0, 5) != 0 || v->size != 1
				|| v->data[0] != 5))
			ok = 0;
		vec_free(v);
		n++;
	}
	check(ok, "vec_new is clean when a later allocation fails");
}

static void	test_insert_fails_first(void)
{
	t_vec		*v;
	int			r;
	const int	a[] = {100, 101, 102};
	const int	b[] = {100, 7, 101, 102};

	v = filled(0);
	vec_insert(v, 0, 101);
	vec_insert(v, 0, 100);
	vec_insert(v, 2, 102);
	alloc_fail_after(0);
	r = vec_insert(v, 1, 7);
	alloc_ok();
	check((alloc_failures() > 0 && r == -1 && same(v, a, 3))
		|| (alloc_failures() == 0 && r == 0 && same(v, b, 4)),
		"insert without memory either works or changes nothing");
	check(vec_insert(v, 0, 5) == 0 && v->data[0] == 5,
		"vector works after an insert without memory");
	vec_free(v);
}

static void	test_append_fails_growth(void)
{
	t_vec	*v;
	int		extra;
	int		bad;
	int		i;

	v = filled(3);
	alloc_fail_after(0);
	extra = 0;
	while (extra < 100000 && vec_insert(v, v->size, 3 + extra) == 0)
		extra++;
	alloc_ok();
	check(extra < 100000, "insert returns -1 when the vector cannot grow");
	bad = 0;
	i = 0;
	while (i < 3 + extra)
	{
		if ((int)v->size != 3 + extra || v->data[i] != i)
			bad++;
		i++;
	}
	check(bad == 0, "a failed insert keeps size and contents");
	check(vec_insert(v, v->size, 99) == 0 && v->data[v->size - 1] == 99
		&& vec_erase(v, 0) == 0 && v->data[0] == 1,
		"vector works after an insert that could not grow");
	vec_free(v);
}

static void	test_middle_fails_growth(void)
{
	t_vec	*v;
	size_t	n;
	size_t	idx;
	int		extra;

	v = filled(5);
	n = 0;
	while (n < 5)
	{
		g_model[n] = (int)n;
		n++;
	}
	alloc_fail_after(0);
	extra = 0;
	idx = 0;
	while (extra < 100000)
	{
		idx = n / 2;
		if (vec_insert(v, idx, 1000 + extra) != 0)
			break ;
		model_insert(&n, idx, 1000 + extra);
		extra++;
	}
	alloc_ok();
	check(extra < 100000, "middle insert returns -1 when it cannot grow");
	check(same(v, g_model, n), "a failed middle insert keeps the contents");
	model_insert(&n, 0, -5);
	check(vec_insert(v, 0, -5) == 0 && same(v, g_model, n),
		"vector works after a middle insert that could not grow");
	vec_free(v);
}

int	main(void)
{
	judge_start(37);
	test_insert();
	test_erase();
	test_every_size();
	test_values_null();
	test_large();
	test_front();
	test_random();
	test_new_fails();
	test_insert_fails_first();
	test_append_fails_growth();
	test_middle_fails_growth();
	return (judge_end());
}

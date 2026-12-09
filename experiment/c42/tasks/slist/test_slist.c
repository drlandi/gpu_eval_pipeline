#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "judge.h"
#include "alloc_fail.h"
#include "slist.h"

static void	check(int ok, const char *what)
{
	case_begin();
	if (!ok)
		case_fail("check failed");
	case_end(what);
}

static int	list_is(t_slist *l, const int *want, size_t n)
{
	size_t	i;

	i = 0;
	while (l != NULL && i < n)
	{
		if (l->value != want[i])
			return (0);
		l = l->next;
		i++;
	}
	return (l == NULL && i == n);
}

static int	insert_all(t_slist **l, const int *vals, size_t n)
{
	size_t	i;
	int		bad;

	i = 0;
	bad = 0;
	while (i < n)
	{
		if (slist_insert(l, vals[i]) != 0)
			bad++;
		i++;
	}
	return (bad);
}

static void	test_order(void)
{
	t_slist	*l;
	int		up[5];
	int		down[5];
	int		mid[6];
	int		want[6];

	up[0] = 1;
	up[1] = 2;
	up[2] = 3;
	up[3] = 4;
	up[4] = 5;
	down[0] = 5;
	down[1] = 4;
	down[2] = 3;
	down[3] = 2;
	down[4] = 1;
	l = NULL;
	check(insert_all(&l, up, 5) == 0 && list_is(l, up, 5),
		"ascending inserts give a sorted list");
	slist_free(l);
	l = NULL;
	check(insert_all(&l, down, 5) == 0 && list_is(l, up, 5),
		"descending inserts give a sorted list");
	slist_free(l);
	mid[0] = 10;
	mid[1] = 30;
	mid[2] = 20;
	mid[3] = 40;
	mid[4] = 0;
	mid[5] = 25;
	want[0] = 0;
	want[1] = 10;
	want[2] = 20;
	want[3] = 25;
	want[4] = 30;
	want[5] = 40;
	l = NULL;
	check(insert_all(&l, mid, 6) == 0 && list_is(l, want, 6),
		"inserts at head, middle and end give a sorted list");
	slist_free(l);
}

static void	test_values(void)
{
	t_slist	*l;
	int		in[7];
	int		want[7];
	int		eq[4];
	int		eqw[4];

	in[0] = 0;
	in[1] = INT_MAX;
	in[2] = -1;
	in[3] = INT_MIN;
	in[4] = 1;
	in[5] = INT_MAX;
	in[6] = INT_MIN;
	want[0] = INT_MIN;
	want[1] = INT_MIN;
	want[2] = -1;
	want[3] = 0;
	want[4] = 1;
	want[5] = INT_MAX;
	want[6] = INT_MAX;
	l = NULL;
	check(insert_all(&l, in, 7) == 0 && list_is(l, want, 7),
		"negative values, INT_MIN and INT_MAX are ordered correctly");
	slist_free(l);
	eq[0] = 7;
	eq[1] = 7;
	eq[2] = 3;
	eq[3] = 7;
	eqw[0] = 3;
	eqw[1] = 7;
	eqw[2] = 7;
	eqw[3] = 7;
	l = NULL;
	check(insert_all(&l, eq, 4) == 0 && list_is(l, eqw, 4),
		"equal values are all kept");
	slist_free(l);
}

static void	test_pop(void)
{
	t_slist	*l;
	int		in[5];
	int		v;
	int		bad;

	in[0] = 4;
	in[1] = -2;
	in[2] = 9;
	in[3] = 4;
	in[4] = 0;
	l = NULL;
	insert_all(&l, in, 5);
	bad = 0;
	v = 99;
	bad += (slist_pop_min(&l, &v) != 0 || v != -2);
	bad += (slist_pop_min(&l, &v) != 0 || v != 0);
	bad += (slist_pop_min(&l, &v) != 0 || v != 4);
	check(bad == 0, "pop_min returns the smallest values first");
	check(l != NULL && l->value == 4 && l->next != NULL && l->next->value == 9
		&& l->next->next == NULL, "two nodes are left after three pops");
	bad = (slist_pop_min(&l, &v) != 0 || v != 4);
	bad += (slist_pop_min(&l, &v) != 0 || v != 9);
	check(bad == 0 && l == NULL, "the last pops give 4 and 9, head becomes NULL");
	v = 42;
	check(slist_pop_min(&l, &v) == -1, "pop on an empty list returns -1");
	check(v == 42 && l == NULL, "failed pop leaves *out and the list unchanged");
}

static void	test_null_args(void)
{
	t_slist	*l;
	int		v;
	int		one[1];

	v = 42;
	check(slist_insert(NULL, 1) == -1, "insert with NULL head pointer returns -1");
	check(slist_pop_min(NULL, &v) == -1, "pop with NULL head pointer returns -1");
	check(v == 42, "pop with NULL head pointer leaves *out unchanged");
	slist_free(NULL);
	l = NULL;
	one[0] = 6;
	insert_all(&l, one, 1);
	check(slist_pop_min(&l, NULL) == -1, "pop with NULL out returns -1");
	check(list_is(l, one, 1), "pop with NULL out leaves the list unchanged");
	check(slist_pop_min(&l, &v) == 0 && v == 6 && l == NULL,
		"one element list can be popped");
	slist_free(l);
}

static int	cmp_int(const void *a, const void *b)
{
	int	x;
	int	y;

	x = *(const int *)a;
	y = *(const int *)b;
	return ((x > y) - (x < y));
}

static void	test_random(void)
{
	t_slist			*l;
	int				*vals;
	unsigned int	x;
	int				i;
	int				bad;
	int				v;

	vals = malloc(20000 * sizeof(int));
	l = NULL;
	x = 2024;
	bad = 0;
	i = 0;
	while (i < 20000)
	{
		x = x * 1103515245u + 12345u;
		vals[i] = (int)((x >> 8) % 3000) - 1500;
		bad += (slist_insert(&l, vals[i]) != 0);
		i++;
	}
	check(bad == 0, "20000 pseudo-random inserts succeed");
	qsort(vals, 20000, sizeof(int), cmp_int);
	check(list_is(l, vals, 20000), "list holds the sorted multiset of values");
	i = 0;
	while (i < 20000)
	{
		bad += (slist_pop_min(&l, &v) != 0 || v != vals[i]);
		i++;
	}
	check(bad == 0 && l == NULL, "20000 pops come back in ascending order");
	free(vals);
}

static int	insert_fails(t_slist **l, int value, const int *keep, size_t n)
{
	int	r;
	int	ok;

	alloc_fail_after(0);
	r = slist_insert(l, value);
	ok = (alloc_failures() > 0 && r == -1);
	if (alloc_failures() == 0 && r == 0)
		ok = 1;
	alloc_ok();
	if (r == -1 && !list_is(*l, keep, n))
		ok = 0;
	return (ok);
}

static void	test_alloc_fail(void)
{
	t_slist	*l;
	int		base[3];
	int		v;

	base[0] = 10;
	base[1] = 20;
	base[2] = 30;
	l = NULL;
	check(insert_fails(&l, 5, base, 0),
		"failed insert into an empty list is clean");
	slist_free(l);
	l = NULL;
	insert_all(&l, base, 3);
	check(insert_fails(&l, 5, base, 3), "failed insert at the head is clean");
	slist_free(l);
	l = NULL;
	insert_all(&l, base, 3);
	check(insert_fails(&l, 25, base, 3), "failed insert in the middle is clean");
	slist_free(l);
	l = NULL;
	insert_all(&l, base, 3);
	check(insert_fails(&l, 99, base, 3), "failed insert at the tail is clean");
	check(slist_insert(&l, 15) == 0 && slist_pop_min(&l, &v) == 0 && v == 10
		&& slist_pop_min(&l, &v) == 0 && v == 15, "list works after failures");
	slist_free(l);
}

static void	test_reuse(void)
{
	t_slist	*l;
	int		v;
	int		a[3];
	int		want[3];

	l = NULL;
	slist_insert(&l, 3);
	slist_insert(&l, 1);
	check(slist_pop_min(&l, &v) == 0 && v == 1, "reuse: pop 1");
	check(slist_pop_min(&l, &v) == 0 && v == 3, "reuse: pop 3");
	check(l == NULL, "reuse: list is empty");
	a[0] = 8;
	a[1] = 2;
	a[2] = 5;
	want[0] = 2;
	want[1] = 5;
	want[2] = 8;
	check(insert_all(&l, a, 3) == 0 && list_is(l, want, 3),
		"insert after emptying works");
	slist_free(l);
}

int	main(void)
{
	judge_start(28);
	test_order();
	test_values();
	test_pop();
	test_null_args();
	test_random();
	test_alloc_fail();
	test_reuse();
	return (judge_end());
}

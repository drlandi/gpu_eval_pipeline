#include <limits.h>
#include <stdlib.h>
#include "judge.h"
#include "alloc_fail.h"
#include "heap.h"

static int			g_in[100000];
static int			g_model[1000];
static unsigned int	g_seed = 4242;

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

static int	cmp_int(const void *a, const void *b)
{
	int	x;
	int	y;

	x = *(const int *)a;
	y = *(const int *)b;
	if (x < y)
		return (-1);
	return (x > y);
}

/* Pushes in[0..n-1], pops everything, compares with a sorted copy. */
static int	roundtrip(size_t cap, const int *in, size_t n)
{
	t_heap	*h;
	int		*sorted;
	size_t	i;
	int		v;
	int		bad;

	h = heap_new(cap);
	sorted = malloc((n + 1) * sizeof(int));
	bad = (h == NULL || sorted == NULL);
	i = 0;
	while (!bad && i < n)
	{
		sorted[i] = in[i];
		bad += heap_push(h, in[i]) != 0;
		i++;
	}
	if (!bad)
		qsort(sorted, n, sizeof(int), cmp_int);
	bad += (!bad && h->size != n);
	i = 0;
	while (!bad && i < n)
	{
		bad += heap_pop(h, &v) != 0 || v != sorted[i];
		i++;
	}
	bad += (!bad && (h->size != 0 || heap_pop(h, &v) != -1));
	heap_free(h);
	free(sorted);
	return (bad == 0);
}

static void	test_basic(void)
{
	t_heap	*h;
	int		v;

	h = heap_new(10);
	check(h != NULL && h->size == 0, "heap_new returns an empty heap");
	v = 42;
	check(heap_pop(h, &v) == -1 && v == 42, "pop on empty returns -1");
	check(heap_push(h, 3) == 0 && heap_push(h, 1) == 0
		&& heap_push(h, 2) == 0 && h->size == 3, "push 3 1 2 returns 0");
	check(heap_pop(h, &v) == 0 && v == 1 && h->size == 2, "first pop gives 1");
	check(heap_pop(h, &v) == 0 && v == 2, "second pop gives 2");
	check(heap_pop(h, &v) == 0 && v == 3 && h->size == 0, "third pop gives 3");
	v = 42;
	check(heap_pop(h, &v) == -1 && v == 42, "pop on emptied heap returns -1");
	heap_free(h);
}

static void	test_orders(void)
{
	int	i;

	i = -1;
	while (++i < 60)
		g_in[i] = i - 30;
	check(roundtrip(60, g_in, 60), "ascending input comes out sorted");
	i = -1;
	while (++i < 60)
		g_in[i] = 30 - i;
	check(roundtrip(60, g_in, 60), "descending input comes out sorted");
	i = -1;
	while (++i < 40)
		g_in[i] = 7;
	check(roundtrip(40, g_in, 40), "equal values all come back");
	i = -1;
	while (++i < 300)
		g_in[i] = (int)(lcg() % 5) - 2;
	check(roundtrip(300, g_in, 300), "many ties mixed with other values");
	g_in[0] = INT_MAX;
	g_in[1] = 0;
	g_in[2] = INT_MIN;
	g_in[3] = -1;
	g_in[4] = INT_MAX;
	g_in[5] = INT_MIN;
	check(roundtrip(6, g_in, 6), "INT_MIN and INT_MAX sort correctly");
}

static void	test_capacity(void)
{
	t_heap	*h;
	int		v;
	int		i;
	int		bad;

	check(heap_new(0) == NULL, "heap_new(0) returns NULL");
	h = heap_new(1);
	check(h != NULL && heap_push(h, 5) == 0 && heap_push(h, 1) == -1
		&& h->size == 1, "capacity 1: second push returns -1");
	check(heap_pop(h, &v) == 0 && v == 5 && heap_push(h, 8) == 0
		&& heap_pop(h, &v) == 0 && v == 8, "capacity 1: reusable after pop");
	heap_free(h);
	h = heap_new(5);
	bad = 0;
	i = 0;
	while (i < 5)
	{
		bad += heap_push(h, 50 - 10 * i) != 0;
		i++;
	}
	check(bad == 0 && h->size == 5, "fill a heap to its capacity");
	check(heap_push(h, 1) == -1 && h->size == 5, "push on full returns -1");
	i = 0;
	while (i < 5)
	{
		bad += heap_pop(h, &v) != 0 || v != 10 + 10 * i;
		i++;
	}
	check(bad == 0, "a rejected push on full does not change the contents");
	check(heap_push(h, 3) == 0 && heap_pop(h, &v) == 0 && v == 3,
		"heap works again after being full");
	heap_free(h);
}

static void	test_random_large(void)
{
	int	i;

	i = -1;
	while (++i < 5000)
		g_in[i] = (int)lcg() - 16000;
	check(roundtrip(5000, g_in, 5000), "5000 random values come out sorted");
	i = -1;
	while (++i < 100000)
		g_in[i] = (int)(lcg() * 32768u + lcg()) - 500000000;
	check(roundtrip(100000, g_in, 100000), "100000 random values sorted");
	i = -1;
	while (++i < 100000)
		g_in[i] = 100000 - i;
	check(roundtrip(100000, g_in, 100000), "100000 descending values sorted");
}

static int	model_pop(size_t *n, int *min)
{
	size_t	i;
	size_t	best;

	i = 1;
	best = 0;
	while (i < *n)
	{
		if (g_model[i] < g_model[best])
			best = i;
		i++;
	}
	*min = g_model[best];
	g_model[best] = g_model[*n - 1];
	(*n)--;
	return (0);
}

static void	test_interleaved(void)
{
	t_heap	*h;
	size_t	n;
	int		v;
	int		w;
	int		bad;
	int		step;

	h = heap_new(100);
	n = 0;
	bad = 0;
	step = -1;
	while (++step < 20000)
	{
		v = (int)(lcg() % 1000) - 500;
		if (lcg() % 3 < 2)
		{
			if ((heap_push(h, v) == 0) != (n < 100))
				bad++;
			else if (n < 100)
				g_model[n++] = v;
		}
		else
		{
			w = -12345;
			if ((heap_pop(h, &v) == 0) != (n > 0))
				bad++;
			else if (n > 0)
			{
				model_pop(&n, &w);
				bad += v != w;
			}
		}
		bad += h->size != n;
	}
	check(bad == 0, "20000 interleaved pushes and pops match a model");
	heap_free(h);
}

static void	test_reuse_null_two(void)
{
	t_heap	*a;
	t_heap	*b;
	int		v;

	a = heap_new(4);
	heap_push(a, 4);
	heap_push(a, 2);
	heap_pop(a, &v);
	heap_pop(a, &v);
	check(a->size == 0 && heap_push(a, 9) == 0 && heap_push(a, 6) == 0
		&& heap_pop(a, &v) == 0 && v == 6, "reuse after emptying");
	b = heap_new(4);
	heap_push(b, 1);
	check(heap_pop(a, &v) == 0 && v == 9 && heap_pop(b, &v) == 0 && v == 1,
		"two heaps are independent");
	heap_push(a, 5);
	check(heap_push(NULL, 1) == -1, "push on NULL heap returns -1");
	check(heap_pop(NULL, &v) == -1, "pop on NULL heap returns -1");
	check(heap_pop(a, NULL) == -1 && a->size == 1, "pop with NULL out fails");
	check(heap_pop(a, &v) == 0 && v == 5, "NULL-out pop did not remove");
	heap_free(NULL);
	heap_free(a);
	heap_free(b);
}

static void	test_new_fails(void)
{
	t_heap	*h;
	int		v;
	int		n;
	int		ok;

	alloc_fail_after(0);
	h = heap_new(8);
	alloc_ok();
	check(h == NULL, "heap_new returns NULL when allocation fails");
	heap_free(h);
	ok = 1;
	n = 1;
	while (n <= 3)
	{
		alloc_fail_after(n);
		h = heap_new(8);
		alloc_ok();
		if (h != NULL && (heap_push(h, 5) != 0 || heap_push(h, 3) != 0
				|| heap_pop(h, &v) != 0 || v != 3))
			ok = 0;
		heap_free(h);
		n++;
	}
	check(ok, "heap_new is clean when a later allocation fails");
}

int	main(void)
{
	judge_start(31);
	test_basic();
	test_orders();
	test_capacity();
	test_random_large();
	test_interleaved();
	test_reuse_null_two();
	test_new_fails();
	return (judge_end());
}

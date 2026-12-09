#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "judge.h"
#include "alloc_fail.h"
#include "queue.h"

static void	check(int ok, const char *what)
{
	case_begin();
	if (!ok)
		case_fail("check failed");
	case_end(what);
}

static int	push_range(t_queue *q, int from, int count)
{
	int	i;
	int	bad;

	i = 0;
	bad = 0;
	while (i < count)
	{
		if (queue_push(q, from + i) != 0)
			bad++;
		i++;
	}
	return (bad);
}

static int	pop_range(t_queue *q, int from, int count)
{
	int	i;
	int	v;
	int	bad;

	i = 0;
	bad = 0;
	while (i < count)
	{
		v = 0;
		if (queue_pop(q, &v) != 0 || v != from + i)
			bad++;
		i++;
	}
	return (bad);
}

static void	test_basic(void)
{
	t_queue	*q;
	int		v;

	q = queue_new();
	check(q != NULL, "queue_new returns non-NULL");
	check(q != NULL && q->size == 0, "new queue has size 0");
	check(queue_pop(q, &v) == -1, "pop on empty returns -1");
	check(queue_push(q, 1) == 0, "push 1 returns 0");
	check(queue_push(q, 2) == 0, "push 2 returns 0");
	check(queue_push(q, 3) == 0, "push 3 returns 0");
	check(q->size == 3, "size is 3 after three pushes");
	v = 0;
	check(queue_pop(q, &v) == 0 && v == 1, "first pop gives 1");
	check(queue_pop(q, &v) == 0 && v == 2, "second pop gives 2");
	check(queue_pop(q, &v) == 0 && v == 3, "third pop gives 3");
	v = 42;
	check(queue_pop(q, &v) == -1, "pop on emptied queue returns -1");
	check(v == 42, "failed pop leaves *out unchanged");
	check(q->size == 0, "size is 0 after emptying");
	queue_free(q);
}

static void	test_values(void)
{
	t_queue	*q;
	int		v;

	q = queue_new();
	queue_push(q, INT_MIN);
	queue_push(q, -1);
	queue_push(q, 0);
	queue_push(q, INT_MAX);
	check(queue_pop(q, &v) == 0 && v == INT_MIN, "INT_MIN comes out first");
	check(queue_pop(q, &v) == 0 && v == -1, "-1 comes out second");
	check(queue_pop(q, &v) == 0 && v == 0, "0 comes out third");
	check(queue_pop(q, &v) == 0 && v == INT_MAX, "INT_MAX comes out last");
	queue_free(q);
}

static void	test_wrap(void)
{
	t_queue	*q;
	int		k;
	int		bad;

	bad = 0;
	k = 0;
	while (k <= 40)
	{
		q = queue_new();
		bad += push_range(q, 1000, k);
		bad += pop_range(q, 1000, k);
		bad += push_range(q, 0, 100);
		if (q->size != 100)
			bad++;
		bad += pop_range(q, 0, 100);
		if (q->size != 0)
			bad++;
		queue_free(q);
		k++;
	}
	check(bad == 0, "order kept across growth at 41 different head offsets");
}

static void	test_wrap_keep_popping(void)
{
	t_queue	*q;
	int		bad;
	int		i;
	int		next_in;
	int		next_out;

	q = queue_new();
	bad = 0;
	next_in = 0;
	next_out = 0;
	i = 0;
	while (i < 300)
	{
		bad += push_range(q, next_in, 5);
		next_in += 5;
		bad += pop_range(q, next_out, 3);
		next_out += 3;
		i++;
	}
	bad += pop_range(q, next_out, next_in - next_out);
	check(bad == 0, "push 5 pop 3 repeated 300 times keeps order");
	check(q->size == 0, "queue is empty after draining");
	queue_free(q);
}

static void	test_growth(void)
{
	t_queue	*q;
	int		v;

	q = queue_new();
	check(push_range(q, 0, 100000) == 0, "100000 pushes all succeed");
	check(q->size == 100000, "size is 100000");
	check(pop_range(q, 0, 100000) == 0, "100000 pops come back in order");
	check(queue_pop(q, &v) == -1, "empty again after 100000 pops");
	queue_free(q);
}

static void	test_model(void)
{
	t_queue			*q;
	int				*model;
	unsigned int	x;
	int				ops[5];

	q = queue_new();
	model = malloc(100001 * sizeof(int));
	x = 12345;
	ops[0] = 0;
	ops[1] = 0;
	ops[2] = 0;
	ops[3] = 0;
	ops[4] = 0;
	while (ops[0] < 100000)
	{
		x = x * 1103515245u + 12345u;
		if (((x >> 16) % 100) < (unsigned int)(40 + 20 * ((ops[0] / 10000) % 2)))
		{
			model[ops[2]] = (int)(x >> 3);
			if (queue_push(q, model[ops[2]]) != 0)
				ops[4]++;
			ops[2]++;
		}
		else if (ops[1] < ops[2])
		{
			if (queue_pop(q, &ops[3]) != 0 || ops[3] != model[ops[1]])
				ops[4]++;
			ops[1]++;
		}
		else if (queue_pop(q, &ops[3]) != -1)
			ops[4]++;
		if ((int)q->size != ops[2] - ops[1])
			ops[4]++;
		ops[0]++;
	}
	check(ops[4] == 0, "100000 mixed push/pop operations match a model");
	free(model);
	queue_free(q);
}

static void	test_reuse(void)
{
	t_queue	*q;
	int		v;

	q = queue_new();
	queue_push(q, 1);
	queue_push(q, 2);
	check(queue_pop(q, &v) == 0 && v == 1, "interleave: pop 1");
	queue_push(q, 3);
	check(queue_pop(q, &v) == 0 && v == 2, "interleave: pop 2");
	check(queue_pop(q, &v) == 0 && v == 3, "interleave: pop 3");
	check(queue_pop(q, &v) == -1, "interleave: now empty");
	check(queue_push(q, 7) == 0, "push after emptied works");
	check(queue_pop(q, &v) == 0 && v == 7, "pop after refill works");
	check(push_range(q, 0, 1000) == 0 && pop_range(q, 0, 1000) == 0,
		"fill, empty and fill again works");
	queue_free(q);
}

static void	test_null_and_two(void)
{
	t_queue	*a;
	t_queue	*b;
	int		v;

	check(queue_push(NULL, 1) == -1, "push on NULL queue returns -1");
	check(queue_pop(NULL, &v) == -1, "pop on NULL queue returns -1");
	queue_free(NULL);
	a = queue_new();
	b = queue_new();
	queue_push(a, 10);
	queue_push(b, 20);
	check(queue_pop(a, NULL) == -1, "pop with NULL out returns -1");
	check(queue_pop(a, &v) == 0 && v == 10, "NULL-out pop did not remove");
	check(queue_pop(b, &v) == 0 && v == 20, "two queues are independent");
	queue_free(a);
	queue_free(b);
}

static void	test_new_fails(void)
{
	t_queue	*q;
	int		v;
	int		n;
	int		ok;

	alloc_fail_after(0);
	q = queue_new();
	alloc_ok();
	check(q == NULL, "queue_new returns NULL when allocation fails");
	queue_free(q);
	ok = 1;
	n = 1;
	while (n <= 3)
	{
		alloc_fail_after(n);
		q = queue_new();
		if (alloc_failures() > 0 && q != NULL)
			ok = 0;
		alloc_ok();
		if (alloc_failures() == 0 && q == NULL)
			ok = 0;
		if (q != NULL && (queue_push(q, 5) != 0 || queue_pop(q, &v) != 0
				|| v != 5))
			ok = 0;
		queue_free(q);
		n++;
	}
	check(ok, "queue_new is clean when a later allocation fails");
}

static void	test_push_fails_first(void)
{
	t_queue	*q;
	int		v;
	int		r;
	int		ok;

	q = queue_new();
	alloc_fail_after(0);
	r = queue_push(q, 1);
	ok = (alloc_failures() == 0 && r == 0);
	if (alloc_failures() > 0 && r == -1)
		ok = 1;
	alloc_ok();
	check(ok, "push returns -1 only when an allocation failed");
	v = 0;
	ok = 0;
	if (r == 0 && q->size == 1 && queue_pop(q, &v) == 0 && v == 1)
		ok = 1;
	if (r == -1 && q->size == 0 && queue_pop(q, &v) == -1)
		ok = 1;
	check(ok, "push without memory either works or leaves the queue empty");
	check(queue_push(q, 5) == 0 && queue_pop(q, &v) == 0 && v == 5,
		"queue works after a push without memory");
	queue_free(q);
}

static int	fill_until_failure(t_queue *q, int start, int *extra)
{
	*extra = 0;
	alloc_fail_after(0);
	while (*extra < 100000 && queue_push(q, start + *extra) == 0)
		(*extra)++;
	alloc_ok();
	return (alloc_failures());
}

static void	test_push_fails_growth(void)
{
	t_queue	*q;
	int		v;
	int		extra;
	int		fails;

	q = queue_new();
	push_range(q, 100, 3);
	fails = fill_until_failure(q, 103, &extra);
	check(extra < 100000 && fails > 0, "push returns -1 when the queue cannot grow");
	check(q->size == (size_t)(3 + extra), "a failed push does not change size");
	check(pop_range(q, 100, 3 + extra) == 0, "a failed push keeps the old contents");
	check(queue_pop(q, &v) == -1, "a failed push adds nothing to the queue");
	check(queue_push(q, 99) == 0 && queue_pop(q, &v) == 0 && v == 99,
		"queue works after a push that could not grow");
	queue_free(q);
}

static void	test_push_fails_wrapped(void)
{
	t_queue	*q;
	int		k;
	int		extra;
	int		bad;
	int		v;

	bad = 0;
	k = 0;
	while (k <= 20)
	{
		q = queue_new();
		push_range(q, 500, k);
		pop_range(q, 500, k);
		push_range(q, 0, 3);
		fill_until_failure(q, 3, &extra);
		if (q->size != (size_t)(3 + extra) || pop_range(q, 0, 2) != 0)
			bad++;
		bad += push_range(q, 7000, 50);
		bad += pop_range(q, 2, 1 + extra) + pop_range(q, 7000, 50);
		if (queue_pop(q, &v) != -1)
			bad++;
		queue_free(q);
		k++;
	}
	check(bad == 0, "failed growth with a wrapped queue keeps order, then it works");
}

int	main(void)
{
	judge_start(48);
	test_basic();
	test_values();
	test_wrap();
	test_wrap_keep_popping();
	test_growth();
	test_model();
	test_reuse();
	test_null_and_two();
	test_new_fails();
	test_push_fails_first();
	test_push_fails_growth();
	test_push_fails_wrapped();
	return (judge_end());
}

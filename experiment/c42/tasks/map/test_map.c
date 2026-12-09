#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "map.h"

static void	check(int ok, const char *what)
{
	case_begin();
	if (!ok)
		case_fail("check failed");
	case_end(what);
}

static int	has(const t_map *m, const char *key, int want)
{
	int	v;

	v = ~want;
	return (map_get(m, key, &v) == 0 && v == want);
}

static t_map	*build(size_t nb, int n)
{
	t_map	*m;
	char	key[32];
	int		i;

	m = map_new(nb);
	i = 0;
	while (m != NULL && i < n)
	{
		snprintf(key, sizeof(key), "k%d", i);
		map_set(m, key, i * 3 - 7);
		i++;
	}
	return (m);
}

static int	all_ok(const t_map *m, int n, int add)
{
	char	key[32];
	int		i;
	int		bad;

	bad = 0;
	i = 0;
	while (i < n)
	{
		snprintf(key, sizeof(key), "k%d", i);
		if (!has(m, key, i * 3 - 7 + add))
			bad++;
		i++;
	}
	return (bad == 0);
}

static void	test_basic(void)
{
	t_map	*m;
	int		v;

	m = map_new(16);
	check(m != NULL, "map_new(16) returns non-NULL");
	check(m != NULL && m->count == 0, "a new map has count 0");
	v = 42;
	check(map_get(m, "a", &v) == -1, "get on empty map returns -1");
	check(v == 42, "a failed get leaves *out unchanged");
	check(map_set(m, "a", 1) == 0, "set a=1 returns 0");
	check(m->count == 1, "count is 1 after one set");
	check(has(m, "a", 1), "get a returns 1");
	check(map_get(m, "b", &v) == -1 && v == 42, "missing key b is not found");
	check(map_set(m, "a", 2) == 0, "set a=2 (update) returns 0");
	check(m->count == 1, "update keeps count at 1");
	check(has(m, "a", 2), "get a returns the new value 2");
	map_free(m);
}

static void	test_keys(void)
{
	t_map	*m;
	int		v;

	m = map_new(4);
	check(map_set(m, "", 5) == 0 && has(m, "", 5), "empty string key works");
	map_set(m, "abc", 1);
	map_set(m, "ABC", 2);
	map_set(m, "abd", 3);
	map_set(m, "ab", 4);
	map_set(m, "abcd", 6);
	check(m->count == 6, "6 distinct keys give count 6");
	check(has(m, "", 5) && has(m, "abc", 1), "keys '' and abc keep values");
	check(has(m, "ABC", 2), "keys are case-sensitive");
	check(has(m, "abd", 3), "keys differing by one character differ");
	check(has(m, "ab", 4) && has(m, "abcd", 6), "prefix keys are distinct");
	v = 9;
	check(map_get(m, "a", &v) == -1 && map_get(m, "abcde", &v) == -1
		&& map_get(m, "Abc", &v) == -1 && v == 9, "near-miss keys not found");
	map_free(m);
}

static void	test_copy(void)
{
	t_map	*m;
	char	buf[16];
	char	*heap;
	int		v;

	m = map_new(8);
	strcpy(buf, "hello");
	map_set(m, buf, 7);
	strcpy(buf, "world");
	check(has(m, "hello", 7), "the key is copied (caller string modified)");
	v = 0;
	check(map_get(m, "world", &v) == -1, "modified caller string is no key");
	check(map_set(m, buf, 8) == 0 && m->count == 2, "set world adds a key");
	heap = strdup("heapkey");
	map_set(m, heap, 11);
	free(heap);
	check(has(m, "heapkey", 11), "the key is copied (caller freed it)");
	map_free(m);
}

static void	test_collisions(void)
{
	t_map	*m;

	m = build(1, 200);
	check(m->count == 200, "1 bucket, 200 keys: count is 200");
	check(all_ok(m, 200, 0), "1 bucket, 200 keys: all are found");
	check(!has(m, "k200", 0) && !has(m, "k", 0), "1 bucket: missing key");
	map_free(m);
	m = build(7, 5000);
	check(m->count == 5000, "7 buckets, 5000 keys: count is 5000");
	check(all_ok(m, 5000, 0), "7 buckets, 5000 keys: all are found");
	check(!has(m, "k5000", 0), "7 buckets: missing key not found");
	map_free(m);
}

static void	test_update_all(void)
{
	t_map	*m;
	char	key[32];
	int		i;
	int		bad;

	m = build(7, 1000);
	bad = 0;
	i = 0;
	while (i < 1000)
	{
		snprintf(key, sizeof(key), "k%d", i);
		if (map_set(m, key, i * 3 - 7 + 100) != 0)
			bad++;
		i++;
	}
	check(bad == 0, "updating 1000 keys all return 0");
	check(m->count == 1000, "updating every key keeps count at 1000");
	check(all_ok(m, 1000, 100), "every key has its updated value");
	map_free(m);
}

static void	test_values_null(void)
{
	t_map	*m;
	int		v;

	m = map_new(3);
	map_set(m, "min", INT_MIN);
	map_set(m, "max", INT_MAX);
	map_set(m, "zero", 0);
	check(has(m, "min", INT_MIN) && has(m, "max", INT_MAX), "INT_MIN/MAX");
	check(has(m, "zero", 0), "value 0 is stored");
	check(map_get(m, "max", NULL) == 0, "get with NULL out: present -> 0");
	check(map_get(m, "nope", NULL) == -1, "get with NULL out: missing -> -1");
	v = 5;
	check(map_set(NULL, "a", 1) == -1, "set on NULL map returns -1");
	check(map_set(m, NULL, 1) == -1 && m->count == 3, "set NULL key -> -1");
	check(map_get(NULL, "a", &v) == -1 && v == 5, "get on NULL map -> -1");
	check(map_get(m, NULL, &v) == -1 && v == 5, "get NULL key -> -1");
	map_free(NULL);
	check(1, "map_free(NULL) does not crash");
	map_free(m);
}

static void	test_two_and_zero(void)
{
	t_map	*a;
	t_map	*b;

	a = map_new(5);
	b = map_new(5);
	map_set(a, "x", 1);
	map_set(b, "x", 2);
	map_set(b, "y", 3);
	check(has(a, "x", 1) && has(b, "x", 2), "two maps are independent");
	check(a->count == 1 && b->count == 2 && !has(a, "y", 3), "separate counts");
	map_free(a);
	map_free(b);
	check(map_new(0) == NULL, "map_new(0) returns NULL");
}

static void	test_new_fails(void)
{
	t_map	*m;
	int		n;
	int		ok;

	alloc_fail_after(0);
	m = map_new(8);
	alloc_ok();
	check(m == NULL, "map_new returns NULL when allocation fails");
	map_free(m);
	ok = 1;
	n = 1;
	while (n <= 3)
	{
		alloc_fail_after(n);
		m = map_new(8);
		if (m == NULL && alloc_failures() == 0)
			ok = 0;
		if (m != NULL && alloc_failures() > 0)
			ok = 0;
		alloc_ok();
		if (m != NULL && (map_set(m, "a", 1) != 0 || !has(m, "a", 1)))
			ok = 0;
		map_free(m);
		n++;
	}
	check(ok, "map_new is clean when a later allocation fails");
}

static void	set_fail(size_t nb, int n_keys, int budget, const char *name)
{
	t_map	*m;
	int		r;
	int		inj;
	int		ok;

	m = build(nb, n_keys);
	alloc_fail_after(budget);
	r = map_set(m, "new key", 99);
	inj = alloc_failures();
	alloc_ok();
	ok = 1;
	if (inj > 0 && (r != -1 || m->count != (size_t)n_keys
			|| has(m, "new key", 99)))
		ok = 0;
	if (inj == 0 && (r != 0 || m->count != (size_t)n_keys + 1
			|| !has(m, "new key", 99)))
		ok = 0;
	if (!all_ok(m, n_keys, 0))
		ok = 0;
	if (map_set(m, "later", 5) != 0 || !has(m, "later", 5))
		ok = 0;
	check(ok, name);
	map_free(m);
}

static void	test_set_fails(void)
{
	t_map	*m;
	int		r;
	int		ok;

	set_fail(8, 3, 0, "set new key without memory leaves the map intact");
	set_fail(8, 3, 1, "set new key, 1 allocation allowed, map is intact");
	set_fail(8, 3, 2, "set new key, 2 allocations allowed, map is intact");
	set_fail(1, 30, 0, "set new key into a long chain without memory");
	set_fail(1, 30, 1, "set new key into a long chain, 1 allocation allowed");
	m = build(4, 20);
	alloc_fail_after(0);
	r = map_set(m, "k5", 1234);
	alloc_ok();
	ok = (r == 0 && m->count == 20 && has(m, "k5", 1234));
	check(ok, "updating an existing key needs no allocation");
	map_free(m);
}

int	main(void)
{
	judge_start(51);
	test_basic();
	test_keys();
	test_copy();
	test_collisions();
	test_update_all();
	test_values_null();
	test_two_and_zero();
	test_new_fails();
	test_set_fails();
	return (judge_end());
}

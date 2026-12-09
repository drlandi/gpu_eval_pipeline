#ifndef ALLOC_FAIL_H
# define ALLOC_FAIL_H

# include <stddef.h>

/*
** Lets a judge make the code under test run out of memory on purpose.
**
** How it works: the judge is linked with
**     -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc
** (the task's judge_flags.txt has these flags; harness.py adds them).
** The linker then sends every call to malloc / calloc / realloc made by
** the code under test to the __wrap_ functions below. They either call
** the real function (__real_...) or return NULL, as a full memory would.
**
** Use it like this in a judge:
**     alloc_fail_after(0);    from now on, every allocation fails
**     alloc_fail_after(2);    the next 2 succeed, then every one fails
**     alloc_failures();       how many allocations failed since the last
**                             alloc_fail_after(): 0 means none was injected
**     alloc_ok();             back to normal (the default)
** Always call alloc_ok() before the judge itself needs memory or prints
** a result.
**
** Only judges that include this header need the flags: a judge without
** it is compiled the normal way.
*/

void	*__real_malloc(size_t size);
void	*__real_calloc(size_t count, size_t size);
void	*__real_realloc(void *ptr, size_t size);

static int	g_alloc_budget = -1;
static int	g_alloc_failures;

static inline void	alloc_fail_after(int successes)
{
	g_alloc_budget = successes;
	g_alloc_failures = 0;
}

/*
** How many allocations were made to fail since the last alloc_fail_after().
** If it is 0, the code under test never allocated through malloc / calloc /
** realloc (it may have used strdup, which the linker cannot intercept), so
** nothing was injected and the call must have worked normally.
*/
static inline int	alloc_failures(void)
{
	return (g_alloc_failures);
}

static inline void	alloc_ok(void)
{
	g_alloc_budget = -1;
}

/* 1 if this allocation must fail. A failed allocation does not use budget. */
static inline int	alloc_must_fail(void)
{
	if (g_alloc_budget < 0)
		return (0);
	if (g_alloc_budget == 0)
	{
		g_alloc_failures++;
		return (1);
	}
	g_alloc_budget--;
	return (0);
}

void	*__wrap_malloc(size_t size)
{
	if (alloc_must_fail())
		return (NULL);
	return (__real_malloc(size));
}

void	*__wrap_calloc(size_t count, size_t size)
{
	if (alloc_must_fail())
		return (NULL);
	return (__real_calloc(count, size));
}

/* A failed realloc returns NULL and leaves the old block untouched. */
void	*__wrap_realloc(void *ptr, size_t size)
{
	if (alloc_must_fail())
		return (NULL);
	return (__real_realloc(ptr, size));
}

#endif

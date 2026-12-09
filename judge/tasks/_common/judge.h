#ifndef JUDGE_H
# define JUDGE_H

# include <stddef.h>
# include <stdio.h>

/*
** Tiny test framework shared by every judge in tasks/.
**
** Output protocol (harness.py reads it):
**   TOTAL n        first line: how many cases this judge has
**   PASS <name>    one line for each case that passed
**   FAIL <name>    one line for each case that failed
**                  (an optional "  detail: ..." line comes just before it)
**   SCORE p/t      last line. Only printed if the judge ran to the end.
**
** Exit code: 0 only when every case passed.
** Output is unbuffered, so if the code under test crashes we still know
** how many cases passed before the crash.
*/

static int	g_total;
static int	g_cases;
static int	g_pass;
static int	g_case_ok;

static inline void	judge_start(int total)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	g_total = total;
	printf("TOTAL %d\n", total);
}

static inline void	case_begin(void)
{
	g_case_ok = 1;
}

static inline void	case_fail(const char *detail)
{
	printf("  detail: %s\n", detail);
	g_case_ok = 0;
}

static inline void	case_end(const char *name)
{
	g_cases++;
	if (g_case_ok)
	{
		g_pass++;
		printf("PASS %s\n", name);
	}
	else
		printf("FAIL %s\n", name);
}

static inline int	judge_end(void)
{
	if (g_cases != g_total)
	{
		printf("JUDGE BUG: declared %d cases but ran %d\n", g_total, g_cases);
		return (2);
	}
	printf("SCORE %d/%d\n", g_pass, g_total);
	if (g_pass == g_total)
		return (0);
	return (1);
}

/*
** Writes a printable version of s into dst: quotes, and \t \n \r \v \f
** shown as text, so a case name never breaks the output lines.
*/
static inline void	judge_show(char *dst, size_t n, const char *s)
{
	size_t	i;
	size_t	j;
	char	c;

	if (s == NULL)
	{
		snprintf(dst, n, "NULL");
		return ;
	}
	j = 0;
	dst[j++] = '"';
	i = 0;
	while (s[i] != '\0' && j + 4 < n)
	{
		c = 0;
		if (s[i] == '\t')
			c = 't';
		else if (s[i] == '\n')
			c = 'n';
		else if (s[i] == '\r')
			c = 'r';
		else if (s[i] == '\v')
			c = 'v';
		else if (s[i] == '\f')
			c = 'f';
		if (c != 0)
		{
			dst[j++] = '\\';
			dst[j++] = c;
		}
		else
			dst[j++] = s[i];
		i++;
	}
	dst[j++] = '"';
	dst[j] = '\0';
}

#endif

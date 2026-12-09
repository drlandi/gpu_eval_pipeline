#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "parse_port.h"

#define UNSET 7777

/* The string is an exact-size heap copy: reading outside it is caught by
** the sanitizer. */
static void	expect(const char *in, int want)
{
	char	*heap;
	char	name[160];
	char	a[96];
	int	port;
	int	rc;

	judge_show(a, sizeof(a), in);
	snprintf(name, sizeof(name), "parse_port(%s) == %d", a, want);
	heap = NULL;
	if (in != NULL)
		heap = strdup(in);
	port = UNSET;
	rc = parse_port(heap, &port);
	case_begin();
	if (want > 0 && (rc != 0 || port != want))
		case_fail("wrong result");
	if (want < 0 && rc != -1)
		case_fail("expected -1");
	if (want < 0 && port != UNSET)
		case_fail("*port was written on an error");
	case_end(name);
	free(heap);
}

static void	test_port_null(void)
{
	case_begin();
	if (parse_port("80", NULL) != -1)
		case_fail("expected -1");
	case_end("parse_port(\"80\", NULL) == -1");
}

static void	test_long_zeros(void)
{
	char	*s;
	int	port;
	int	rc;

	s = malloc(43);
	memset(s, '0', 40);
	memcpy(s + 40, "80", 3);
	port = UNSET;
	rc = parse_port(s, &port);
	case_begin();
	if (rc != 0 || port != 80)
		case_fail("a long string of zeros then 80 must give 80");
	case_end("parse_port(40 zeros then \"80\") == 80");
	free(s);
}

int	main(void)
{
	judge_start(24);
	expect("80", 80);
	expect("1", 1);
	expect("65535", 65535);
	expect("65536", -1);
	expect("0", -1);
	expect("", -1);
	expect(" 80", -1);
	expect("80 ", -1);
	expect("+80", -1);
	expect("-80", -1);
	expect("8a", -1);
	expect("a8", -1);
	expect("0080", 80);
	expect("00", -1);
	expect("99999999999999999999999999999999999999", -1);
	expect("4294967297", -1);
	expect("4294967296", -1);
	expect("18446744073709551617", -1);
	expect("443", 443);
	expect("8080", 8080);
	expect("12 34", -1);
	expect(NULL, -1);
	test_port_null();
	test_long_zeros();
	return (judge_end());
}

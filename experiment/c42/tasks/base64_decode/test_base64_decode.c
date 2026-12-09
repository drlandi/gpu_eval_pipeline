#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "base64_decode.h"

#define SENT 777777

static char	*ref_enc(const unsigned char *d, size_t n)
{
	static const char	t[] =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	char				*o;
	size_t				i;
	size_t				j;
	unsigned long		acc;
	int					bits;

	o = malloc(4 * ((n + 2) / 3) + 1);
	j = 0;
	acc = 0;
	bits = 0;
	for (i = 0; i < n; i++)
	{
		acc = ((acc << 8) | d[i]) & 0xffffff;
		bits += 8;
		while (bits >= 6)
		{
			o[j++] = t[(acc >> (bits - 6)) & 63];
			bits -= 6;
		}
	}
	if (bits > 0)
		o[j++] = t[(acc << (6 - bits)) & 63];
	while (j % 4 != 0)
		o[j++] = '=';
	o[j] = '\0';
	return (o);
}

static char	*heap_copy(const char *s)
{
	char	*h;

	h = malloc(strlen(s) + 1);
	strcpy(h, s);
	return (h);
}

static void	expect_ok(const char *s, const unsigned char *want, size_t wn,
		const char *name)
{
	char			*h;
	unsigned char	*out;
	size_t			len;

	h = heap_copy(s);
	len = SENT;
	out = base64_decode(h, &len);
	case_begin();
	if (out == NULL)
		case_fail("returned NULL");
	else if (len != wn)
		case_fail("wrong *out_len");
	else if (wn > 0 && memcmp(out, want, wn) != 0)
		case_fail("wrong bytes");
	case_end(name);
	free(out);
	free(h);
}

static void	expect_str(const char *s, const char *want)
{
	char	name[320];
	char	a[150];
	char	b[150];

	judge_show(a, sizeof(a), s);
	judge_show(b, sizeof(b), want);
	snprintf(name, sizeof(name), "base64_decode(%s) == %s", a, b);
	expect_ok(s, (const unsigned char *)want, strlen(want), name);
}

static void	expect_bad(const char *s)
{
	char			name[320];
	char			a[150];
	char			*h;
	unsigned char	*out;
	size_t			len;

	h = heap_copy(s);
	len = SENT;
	out = base64_decode(h, &len);
	case_begin();
	if (out != NULL)
		case_fail("expected NULL for an invalid input");
	if (len != SENT)
		case_fail("*out_len was changed by an error");
	judge_show(a, sizeof(a), s);
	snprintf(name, sizeof(name), "base64_decode(%s) == NULL", a);
	case_end(name);
	free(out);
	free(h);
}

static void	test_roundtrip(size_t n, int mode, const char *name)
{
	unsigned char	*data;
	char			*enc;
	char			*h;
	unsigned char	*out;
	size_t			len;
	size_t			i;
	unsigned long	x;

	data = malloc(n > 0 ? n : 1);
	x = 987654321;
	for (i = 0; i < n; i++)
	{
		x = (x * 1103515245UL + 12345UL) & 0x7fffffffUL;
		data[i] = (unsigned char)(mode == 1 ? i : (x >> 16));
		if (mode == 2 && i % 3 == 1)
			data[i] = 0;
	}
	enc = ref_enc(data, n);
	h = heap_copy(enc);
	len = SENT;
	out = base64_decode(h, &len);
	case_begin();
	if (out == NULL)
		case_fail("returned NULL");
	else if (len != n)
		case_fail("wrong *out_len");
	else if (n > 0 && memcmp(out, data, n) != 0)
		case_fail("wrong bytes");
	case_end(name);
	free(out);
	free(h);
	free(enc);
	free(data);
}

static void	test_each_byte(void)
{
	unsigned char	b;
	char			*enc;
	char			*h;
	unsigned char	*out;
	size_t			len;
	int				i;

	case_begin();
	for (i = 0; i < 256; i++)
	{
		b = (unsigned char)i;
		enc = ref_enc(&b, 1);
		h = heap_copy(enc);
		len = SENT;
		out = base64_decode(h, &len);
		if (out == NULL || len != 1 || out[0] != b)
			case_fail("wrong result for a single byte");
		free(out);
		free(h);
		free(enc);
	}
	case_end("base64_decode(each of the 256 byte values alone, encoded)");
}

static void	test_lengths(void)
{
	char			name[64];
	int				n;

	for (n = 0; n <= 12; n++)
	{
		snprintf(name, sizeof(name), "base64_decode(round trip of %d bytes)", n);
		test_roundtrip((size_t)n, 3, name);
	}
}

static void	test_null_args(void)
{
	size_t			len;
	unsigned char	*out;
	char			*h;

	len = SENT;
	out = base64_decode(NULL, &len);
	case_begin();
	if (out != NULL || len != SENT)
		case_fail("s is NULL: expected NULL and *out_len unchanged");
	case_end("base64_decode(NULL, &len) == NULL");
	free(out);
	h = heap_copy("Zm9v");
	out = base64_decode(h, NULL);
	case_begin();
	if (out != NULL)
		case_fail("out_len is NULL: expected NULL");
	case_end("base64_decode(\"Zm9v\", NULL) == NULL");
	free(out);
	free(h);
}

static void	expect_alloc_fail(const char *s, const char *want, const char *name)
{
	char			*h;
	unsigned char	*out;
	size_t			len;
	int				k;

	case_begin();
	for (k = 0; k < 4; k++)
	{
		h = heap_copy(s);
		len = SENT;
		alloc_fail_after(k);
		out = base64_decode(h, &len);
		if (alloc_failures() > 0 && (out != NULL || len != SENT))
			case_fail("malloc failed: expected NULL and *out_len unchanged");
		if (alloc_failures() == 0 && (out == NULL || len != strlen(want)
				|| memcmp(out, want, len) != 0))
			case_fail("wrong result when no allocation failed");
		alloc_ok();
		free(out);
		free(h);
	}
	case_end(name);
}

int	main(void)
{
	static const unsigned char	ff[3] = {255, 255, 255};
	static const unsigned char	hi[3] = {0x80, 0x81, 0xfe};
	static const unsigned char	zz[3] = {0, 0, 0};
	static const unsigned char	mix[6] = {'a', 0, 'b', 0, 0, 'c'};

	judge_start(67);
	expect_str("", "");
	expect_str("Zg==", "f");
	expect_str("Zm8=", "fo");
	expect_str("Zm9v", "foo");
	expect_str("Zm9vYg==", "foob");
	expect_str("Zm9vYmE=", "fooba");
	expect_str("Zm9vYmFy", "foobar");
	expect_str("Zm9vZg==", "foof");
	test_each_byte();
	test_roundtrip(256, 1, "base64_decode(all 256 byte values in one buffer, encoded)");
	test_lengths();
	test_roundtrip(100000, 0, "base64_decode(100000 pseudo-random bytes, encoded)");
	expect_ok("////", ff, 3, "base64_decode(\"////\") == {ff, ff, ff}");
	expect_ok("//8=", ff, 2, "base64_decode(\"//8=\") == {ff, ff}");
	expect_ok("/w==", ff, 1, "base64_decode(\"/w==\") == {ff}");
	expect_ok("gIH+", hi, 3, "base64_decode(\"gIH+\") == {80, 81, fe}");
	expect_ok("AAAA", zz, 3, "base64_decode(\"AAAA\") == {0, 0, 0}");
	expect_ok("AA==", zz, 1, "base64_decode(\"AA==\") == {0}");
	expect_ok("YQBiAABj", mix, 6, "base64_decode(\"YQBiAABj\") == {'a', 0, 'b', 0, 0, 'c'}");
	test_null_args();
	expect_bad("A");
	expect_bad("Zg");
	expect_bad("Zg=");
	expect_bad("Zm9vY");
	expect_bad("Zm9vYg");
	expect_bad("Zm9vYmE");
	expect_bad("Zm9!");
	expect_bad("Zm!v");
	expect_bad("Z!9v");
	expect_bad("!m9v");
	expect_bad("Zm9-");
	expect_bad("Zm_v");
	expect_bad("Zm9 ");
	expect_bad("Zm9v\n");
	expect_bad("Zm\n9");
	expect_bad("Zm9\xff");
	expect_bad("\x80m9v");
	expect_bad("Zg==Zg==");
	expect_bad("Z=9v");
	expect_bad("Zm=v");
	expect_bad("=g==");
	expect_bad("=");
	expect_bad("====");
	expect_bad("Zm9v====");
	expect_bad("Z===");
	expect_bad("Zg=A");
	expect_bad("Zh==");
	expect_bad("Zm9=");
	expect_bad("Zm9vYh==");
	expect_bad("Zm9vYmF=");
	expect_bad("/x==");
	expect_alloc_fail("Zm9vYg==", "foob", "base64_decode(\"Zm9vYg==\") when malloc fails");
	expect_alloc_fail("Zm8=", "fo", "base64_decode(\"Zm8=\") when malloc fails");
	expect_alloc_fail("", "", "base64_decode(\"\") when malloc fails");
	return (judge_end());
}

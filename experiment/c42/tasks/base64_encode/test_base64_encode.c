#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "base64_encode.h"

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

static void	expect(const unsigned char *vals, size_t n, const char *want,
		const char *name)
{
	unsigned char	*heap;
	char			*out;

	heap = NULL;
	if (vals != NULL)
	{
		heap = malloc(n > 0 ? n : 1);
		memcpy(heap, vals, n);
	}
	out = base64_encode(heap, n);
	case_begin();
	if (want == NULL && out != NULL)
		case_fail("expected NULL");
	else if (want != NULL && out == NULL)
		case_fail("returned NULL");
	else if (want != NULL && strcmp(out, want) != 0)
		case_fail("wrong result");
	case_end(name);
	free(out);
	free(heap);
}

static void	expect_str(const char *in, const char *want)
{
	char	name[320];
	char	a[150];
	char	b[150];

	judge_show(a, sizeof(a), in);
	judge_show(b, sizeof(b), want);
	snprintf(name, sizeof(name), "base64_encode(%s) == %s", a, b);
	expect((const unsigned char *)in, strlen(in), want, name);
}

static void	expect_bytes(const unsigned char *v, size_t n, const char *want)
{
	char	name[320];
	char	b[150];

	judge_show(b, sizeof(b), want);
	snprintf(name, sizeof(name), "base64_encode(%zu bytes, first 0x%02x) == %s",
		n, n > 0 ? v[0] : 0, b);
	expect(v, n, want, name);
}

static void	expect_alloc_fail(const unsigned char *vals, size_t n,
		const char *want, const char *name)
{
	unsigned char	*heap;
	char			*out;
	int				k;

	case_begin();
	for (k = 0; k < 4; k++)
	{
		heap = malloc(n > 0 ? n : 1);
		memcpy(heap, vals, n);
		alloc_fail_after(k);
		out = base64_encode(heap, n);
		if (alloc_failures() > 0 && out != NULL)
			case_fail("malloc failed but the function did not return NULL");
		if (alloc_failures() == 0 && (out == NULL || strcmp(out, want) != 0))
			case_fail("wrong result when no allocation failed");
		alloc_ok();
		free(out);
		free(heap);
	}
	case_end(name);
}

static void	expect_overflow(size_t n, const char *name)
{
	static const unsigned char	b[] = {1, 2, 3};
	char						*out;

	out = base64_encode(b, n);
	case_begin();
	if (out != NULL)
		case_fail("expected NULL");
	case_end(name);
	free(out);
}

static void	test_each_byte(void)
{
	unsigned char	b;
	unsigned char	*heap;
	char			*out;
	char			*want;
	int				i;

	case_begin();
	for (i = 0; i < 256; i++)
	{
		b = (unsigned char)i;
		heap = malloc(1);
		heap[0] = b;
		out = base64_encode(heap, 1);
		want = ref_enc(&b, 1);
		if (out == NULL || strcmp(out, want) != 0)
			case_fail("wrong result for a single byte");
		free(out);
		free(want);
		free(heap);
	}
	case_end("base64_encode(each of the 256 byte values alone)");
}

static void	test_buffer(size_t n, const char *name)
{
	unsigned char	*heap;
	char			*out;
	char			*want;
	size_t			i;
	unsigned long	x;

	heap = malloc(n);
	x = 12345;
	for (i = 0; i < n; i++)
	{
		x = (x * 1103515245UL + 12345UL) & 0x7fffffffUL;
		heap[i] = (unsigned char)(n == 256 ? i : (x >> 16));
	}
	out = base64_encode(heap, n);
	want = ref_enc(heap, n);
	case_begin();
	if (out == NULL)
		case_fail("returned NULL");
	else if (strlen(out) != 4 * ((n + 2) / 3))
		case_fail("wrong length");
	else if (strcmp(out, want) != 0)
		case_fail("wrong result");
	case_end(name);
	free(out);
	free(want);
	free(heap);
}

static void	test_lengths(void)
{
	unsigned char	v[13];
	char			name[64];
	char			*want;
	int				n;

	for (n = 0; n <= 12; n++)
	{
		v[n] = (unsigned char)(n * 37 + 0x80);
		want = ref_enc(v, (size_t)n);
		snprintf(name, sizeof(name), "base64_encode(pattern of %d bytes)", n);
		expect(v, (size_t)n, want, name);
		free(want);
	}
}

int	main(void)
{
	static const unsigned char	z6[6] = {0, 0, 0, 0, 0, 0};
	static const unsigned char	f6[6] = {255, 255, 255, 255, 255, 255};
	static const unsigned char	hi[3] = {0x80, 0x81, 0xfe};
	static const unsigned char	p62[3] = {0xfb, 0xef, 0xbe};
	static const unsigned char	p63[3] = {0x03, 0xf0, 0x3f};
	static const unsigned char	a[3] = {0xf8};
	static const unsigned char	b[3] = {0xfc};

	judge_start(44);
	expect_str("", "");
	expect_str("f", "Zg==");
	expect_str("fo", "Zm8=");
	expect_str("foo", "Zm9v");
	expect_str("foob", "Zm9vYg==");
	expect_str("fooba", "Zm9vYmE=");
	expect_str("foobar", "Zm9vYmFy");
	test_each_byte();
	test_buffer(256, "base64_encode(all 256 byte values in one buffer)");
	expect_bytes(z6, 1, "AA==");
	expect_bytes(z6, 2, "AAA=");
	expect_bytes(z6, 3, "AAAA");
	expect_bytes(z6, 6, "AAAAAAAA");
	expect_bytes(f6, 1, "/w==");
	expect_bytes(f6, 2, "//8=");
	expect_bytes(f6, 3, "////");
	expect_bytes(f6, 6, "////////");
	expect_bytes(hi, 3, "gIH+");
	expect_bytes(p62, 3, "++++");
	expect_bytes(p63, 3, "A/A/");
	expect_bytes(a, 1, "+A==");
	expect_bytes(b, 1, "/A==");
	test_lengths();
	test_buffer(100000, "base64_encode(100000 pseudo-random bytes)");
	expect(NULL, 0, "", "base64_encode(NULL, 0) == \"\"");
	expect(NULL, 5, NULL, "base64_encode(NULL, 5) == NULL");
	expect_overflow(SIZE_MAX, "base64_encode(data, SIZE_MAX) == NULL");
	expect_overflow(SIZE_MAX - 2, "base64_encode(data, SIZE_MAX - 2) == NULL");
	expect_overflow(3 * ((SIZE_MAX - 1) / 4) + 1,
		"base64_encode(data, first n whose result overflows) == NULL");
	expect_alloc_fail((const unsigned char *)"foobar", 6, "Zm9vYmFy",
		"base64_encode(\"foobar\") when malloc fails");
	expect_alloc_fail((const unsigned char *)"f", 1, "Zg==",
		"base64_encode(\"f\") when malloc fails");
	expect_alloc_fail((const unsigned char *)"", 0, "",
		"base64_encode(n = 0) when malloc fails");
	return (judge_end());
}

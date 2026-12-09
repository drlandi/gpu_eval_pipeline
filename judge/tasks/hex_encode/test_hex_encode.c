#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"
#include "alloc_fail.h"
#include "hex_encode.h"

static void	expect(const unsigned char *vals, size_t n, const char *want,
		const char *name)
{
	unsigned char	*heap;
	char					*out;

	heap = NULL;
	if (vals != NULL)
	{
		heap = malloc(n + 1);
		memcpy(heap, vals, n);
	}
	out = hex_encode(heap, n);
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

static void	expect_alloc_fail(const unsigned char *vals, size_t n,
		const char *want, const char *name)
{
	unsigned char	*heap;
	char					*out;
	int					k;

	case_begin();
	k = 0;
	while (k < 3)
	{
		heap = malloc(n + 1);
		memcpy(heap, vals, n);
		alloc_fail_after(k);
		out = hex_encode(heap, n);
		if (alloc_failures() > 0 && out != NULL)
			case_fail("malloc failed but the function did not return NULL");
		if (alloc_failures() == 0 && (out == NULL || strcmp(out, want) != 0))
			case_fail("wrong result when no allocation failed");
		alloc_ok();
		free(out);
		free(heap);
		k++;
	}
	case_end(name);
}

static void	expect_overflow(void)
{
	static const unsigned char	b[] = {1};
	char					*out;

	out = hex_encode(b, SIZE_MAX / 2 + 1);
	case_begin();
	if (out != NULL)
		case_fail("expected NULL");
	case_end("hex_encode(2 * n overflows) == NULL");
	free(out);
}

static void	test_all_bytes(void)
{
	unsigned char	all[256];
	char					*out;
	size_t				i;
	int					bad;

	i = 0;
	while (i < 256)
	{
		all[i] = (unsigned char)i;
		i++;
	}
	out = hex_encode(all, 256);
	bad = (out == NULL || strlen(out) != 512);
	i = 0;
	while (!bad && i < 256)
	{
		if (out[i * 2] != "0123456789abcdef"[i >> 4]
			|| out[i * 2 + 1] != "0123456789abcdef"[i & 15])
			bad = 1;
		i++;
	}
	case_begin();
	if (bad)
		case_fail("wrong result for the 256 byte values");
	case_end("hex_encode(all 256 byte values)");
	free(out);
}

int	main(void)
{
	static const unsigned char	b1[] = {0x00};
	static const unsigned char	b2[] = {0xff};
	static const unsigned char	b3[] = {0xde, 0xad, 0xbe, 0xef};
	static const unsigned char	b4[] = {0x0a, 0xa0};
	static const unsigned char	b5[] = {0x01, 0x10, 0x7f, 0x80};
	static const unsigned char	b6[] = {0x41};

	judge_start(14);
	expect(b1, 1, "00", "hex_encode({0x00}) == \"00\"");
	expect(b2, 1, "ff", "hex_encode({0xff}) == \"ff\"");
	expect(b3, 4, "deadbeef", "hex_encode({de, ad, be, ef}) == \"deadbeef\"");
	expect(b4, 2, "0aa0", "hex_encode({0a, a0}) == \"0aa0\"");
	expect(b5, 4, "01107f80", "hex_encode({01, 10, 7f, 80}) == \"01107f80\"");
	expect(b6, 1, "41", "hex_encode({0x41}) == \"41\"");
	expect(b6, 0, "", "hex_encode(valid pointer, 0) == \"\"");
	expect(NULL, 3, NULL, "hex_encode(NULL, 3) == NULL");
	expect(NULL, 0, NULL, "hex_encode(NULL, 0) == NULL");
	expect_overflow();
	test_all_bytes();
	expect_alloc_fail(b3, 4, "deadbeef", "hex_encode({de, ad, be, ef}) when malloc fails");
	expect_alloc_fail(b1, 1, "00", "hex_encode({00}) when malloc fails");
	expect_alloc_fail(b6, 0, "", "hex_encode(n = 0) when malloc fails");
	return (judge_end());
}

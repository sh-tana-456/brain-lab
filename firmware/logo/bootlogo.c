// SPDX-License-Identifier: GPL-2.0+
#include <common.h>
#include <fs.h>
#include <malloc.h>
#include <asm/cache.h>
#include <linux/sizes.h>
#include "tjpgd.h"
#include "bootlogo.h"

struct logo_stream {
	const u8 *data;
	size_t left;
	u16 *pixels;
	unsigned int x, y;
};

static size_t read_bytes(JDEC *jd, uint8_t *dst, size_t count)
{
	struct logo_stream *s = jd->device;

	if (count > s->left)
		count = s->left;
	if (dst)
		memcpy(dst, s->data, count);
	s->data += count;
	s->left -= count;
	return count;
}

static int draw_block(JDEC *jd, void *bitmap, JRECT *r)
{
	struct logo_stream *s = jd->device;
	u16 *src = bitmap;
	unsigned int y, width;

	if (r->right < r->left || r->bottom < r->top ||
	    s->x + r->right >= 854 || s->y + r->bottom >= 480)
		return 0;
	width = r->right - r->left + 1;
	for (y = r->top; y <= r->bottom; y++) {
		memcpy(s->pixels + (s->y + y) * 854 + s->x + r->left,
		       src, width * sizeof(*src));
		src += width;
	}
	return 1;
}

static bool decode_logo(u16 *pixels, const u8 *data, size_t size)
{
	struct logo_stream s = { .data = data, .left = size, .pixels = pixels };
	JDEC jd;
	unsigned int shift;
	bool ok = false;
	void *work;

	if (size < 4 || size > SZ_1M || data[0] != 0xff || data[1] != 0xd8)
		return false;
	work = calloc(1, 8192);
	if (!work)
		return false;
	if (jd_prepare(&jd, read_bytes, work, 8192, &s) != JDR_OK ||
	    jd.width > 4096 || jd.height > 3840)
		goto out;
	for (shift = 0; shift <= 3; shift++)
		if (jd.width <= (854U << shift) && jd.height <= (480U << shift))
			break;
	if (shift > 3 || !(jd.width >> shift) || !(jd.height >> shift))
		goto out;
	s.x = (854 - (jd.width >> shift)) / 2;
	s.y = (480 - (jd.height >> shift)) / 2;
	memset(pixels, 0, 854 * 480 * sizeof(*pixels));
	ok = jd_decomp(&jd, draw_block, shift) == JDR_OK;
out:
	free(work);
	return ok;
}

static bool try_file(u16 *pixels, const char *name)
{
	loff_t size, got;
	u8 *data;
	bool ok = false;

	if (fs_set_blk_dev("mmc", "1:1", FS_TYPE_FAT) ||
	    fs_size(name, &size) || size < 4 || size > SZ_1M)
		return false;
	data = memalign(ARCH_DMA_MINALIGN, ALIGN(size, ARCH_DMA_MINALIGN));
	if (!data)
		return false;
	if (!fs_set_blk_dev("mmc", "1:1", FS_TYPE_FAT) &&
	    !fs_read(name, (ulong)data, 0, size, &got) && got == size)
		ok = decode_logo(pixels, data, size);
	free(data);
	return ok;
}

bool brain_load_logo(u16 *pixels)
{
	return try_file(pixels, "logo.jpg") || try_file(pixels, "logo.jpeg");
}

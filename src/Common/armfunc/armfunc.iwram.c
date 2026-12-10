#include "prelude.h"
#include "armfunc.h"
#include "hardware.h"

IWRAM_FUNC
void DrawGlyph(u16 const *cvtLut, void *chr, u32 const *glyph, int offset)
{
	static u32 const ref[] = {
		0x00000001, 0x00000004, 0x00000010, 0x00000040,
		0x00000100, 0x00000400, 0x00001000, 0x00004000,
	};

	int i;
	u32 *dst = chr;

	for (i = 0; i < 16; i++) {
		u64 product = (u64)(*glyph++) * ref[offset];
		u32 lo = product;
		u32 hi = product >> 32;

		dst[0x00] |= (u32)cvtLut[lo & 0xFF] | ((u32)cvtLut[(lo >> 8) & 0xFF] << 16);
		dst[0x10] |= (u32)cvtLut[(lo >> 16) & 0xFF] | ((u32)cvtLut[(lo >> 24) & 0xFF] << 16);
		dst[0x20] |= (u32)cvtLut[hi & 0xFF] | ((u32)cvtLut[(hi >> 8) & 0xFF] << 16);

		dst++;
	}
}

extern u32 const gMsgHuffmanTable[];
extern u32 const *const gMsgHuffmanTableRoot;

IWRAM_FUNC
void DecodeString(char const *src, char *dst)
{
	u32 const *node_base = gMsgHuffmanTable;
	u32 const *root = gMsgHuffmanTableRoot;
	int bits_left = 0;
	unsigned byte = 0;

	for (;;) {
		u32 const *node = root;

		for (;;) {
			u32 value;
			unsigned index;

			if (--bits_left < 0) {
				byte = (u8)*src++;
				bits_left = 7;
			}

			index = (byte & 1) ? (*node >> 16) : (*node & 0xFFFF);
			byte >>= 1;
			node = node_base + index;
			value = *node;

			if ((i32)value >= 0)
				continue;

			if (value & 0xFF00) {
				*dst++ = value;
				*dst++ = value >> 8;
				break;
			}

			*dst = value;
			if ((value & 0xFF) == 0)
				return;

			dst++;
			break;
		}
	}
}
/*
 * Screen entry helpers.  They used to live as hand-written ARM in
 * armfunc-asm.iwram.S; the semantics below match those routines:
 *
 * - width and height are the last column / row index (the loop runs to and
 *   including them), except TmCopyRect, which takes the plain counts and does
 *   nothing for a zero or negative size.
 * - a tilemap row is 32 entries, so every row step is 0x20 entries.
 * - TmApplyTsa walks the block bottom-up: row 0 of the TSA lands on the last
 *   row of the destination rectangle.
 */

IWRAM_FUNC
void TmFillRect(u16 *tm, int width, int height, u16 tileref)
{
	int ix, iy;

	/*
	 * The hand-written ARM version was a do-while per axis, so a negative
	 * width or height still painted one entry.  These loops skip instead;
	 * every caller passes a last column / row index that is >= 0.
	 */
	for (iy = 0; iy <= height; iy++) {
		for (ix = 0; ix <= width; ix++)
			tm[ix] = tileref;

		tm += 0x20;
	}
}

IWRAM_FUNC
void TmCopyRect(u16 const *src, u16 *dst, int width, int height)
{
	int ix, iy;

	if (width <= 0 || height <= 0)
		return;

	for (iy = 0; iy < height; iy++) {
		for (ix = 0; ix < width; ix++)
			dst[ix] = src[ix];

		src += 0x20;
		dst += 0x20;
	}
}

IWRAM_FUNC
void TmApplyTsa(u16 *tm, u8 const *tsa, u16 tileref)
{
	u16 const *tiles = (u16 const *)tsa;
	int width = (tiles[0] & 0xFF) + 1;
	int height = (tiles[0] >> 8 & 0xFF) + 1;
	int ix, iy;

	tm += (height - 1) * 0x20;

	for (iy = height - 1; iy >= 0; iy--) {
		u16 const *row = tiles + 1 + (height - 1 - iy) * width;

		for (ix = 0; ix < width; ix++)
			tm[ix] = row[ix] + tileref;

		tm -= 0x20;
	}
}

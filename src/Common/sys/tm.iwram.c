#include "prelude.h"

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

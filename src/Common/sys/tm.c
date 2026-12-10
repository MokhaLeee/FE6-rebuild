#include "prelude.h"
#include "hardware.h"
#include "datamove.h"

void TmFill(u16 *dest, int tileref)
{
	tileref = tileref + (tileref << 16);
	CpuFastFill(tileref, dest, sizeof gBg0Tm);
}

void SetBlankChr(int chr)
{
	RegisterDataFill(0, (void *)(VRAM + 0x20 *chr), 0x20);
}

/*
 * Apply a TSA whose entries are one byte each: the first two bytes are the
 * last column and row, the rest is one tile index per cell, and the caller
 * drives the row pitch through linebits.  Only the low byte of every screen
 * entry is written, so the tiles have to fit in 0xFF.
 */
void TmApplyTsaBytes(void *tm, void const *in_data, u8 base, u8 linebits)
{
	u8 const *it = (u8 const *) in_data + 2;
	u8 *out;

	u8 x_size = (*(u32 const *) in_data);
	u8 y_size = (*(u32 const *) in_data) >> 8;

	i8 ix, iy;

	for (iy = y_size; iy >= 0; iy--) {
		out = (u8 *) tm + (iy << linebits);

		for (ix = x_size; ix >= 0; ix--)
			*out++ = *it++ + base;
	}
}

/*
 * Apply a TSA stored as deltas: after the width/height word every entry is
 * the difference to the previous tile, so the screen map is rebuilt with a
 * running sum.
 */
void TmApplyTsaDelta(u16 *tm, void const *in_data, int unused)
{
	short const *data = in_data;
	int x_size = (data[0]) & 0xFF;
	int y_size = (data[0] >> 8) & 0xFF;

	int ix, iy;

	int acc = 0;

	data = data + 1;

	for (iy = 0; iy < y_size; ++iy) {
		u16 *out = tm + (iy << 5);

		for (ix = 0; ix < x_size; ++ix) {
			acc += *data++;
			*out++ = acc;
		}
	}
}

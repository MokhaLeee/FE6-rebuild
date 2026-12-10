#include "prelude.h"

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

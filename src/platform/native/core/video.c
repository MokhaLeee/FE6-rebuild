#include <string.h>
#include <stdlib.h>
#include "hal/memory.h"
#include "hal/registers.h"

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "Native display register aliases require little-endian storage"
#endif

_Alignas(4) u8 gHwVram[VRAM_SIZE];
_Alignas(4) u8 gHwPalette[PLTT_SIZE];
_Alignas(4) u8 gHwOam[OAM_SIZE];
struct HwDisplayRegs gHwDisplay;

_Static_assert(offsetof(struct HwDisplayRegs, bg0hofs) == 0x10, "BG offset pair");
_Static_assert(offsetof(struct HwDisplayRegs, winin) == 0x48, "Window pair");
_Static_assert(offsetof(struct HwDisplayRegs, bldcb) == 0x53, "Blend byte alias");
_Static_assert(offsetof(struct HwDisplayRegs, bldy) == 0x54, "Brightness byte");

void hw_init_video(void)
{
	memset(gHwVram, 0, sizeof(gHwVram));
	memset(gHwPalette, 0, sizeof(gHwPalette));
	memset(gHwOam, 0, sizeof(gHwOam));
	memset(&gHwDisplay, 0, sizeof(gHwDisplay));
}

void hw_store_display(void *reg, const void *src, size_t width)
{
	if (!hw_region_contains(reg, width, &gHwDisplay, sizeof(gHwDisplay)))
		abort();

	/* Paired writes may span two adjacent fields of the same register bank. */
	memcpy((u8 *)&gHwDisplay + ((uptr)reg - (uptr)&gHwDisplay), src, width);
}

void hw_write_dispstat(u16 value)
{
	/* Preserve live blanking and comparison flags. Bits 6 and 7 are unused. */
	gHwDisplay.dispstat = (gHwDisplay.dispstat & 7) | (value & 0xff38);
}

#pragma once

#include "configs/configs/platform.h"
#include "types.h"
#include <stddef.h>

#define PLTT_SIZE 0x400
#define VRAM_SIZE 0x18000
#define OAM_SIZE  0x400

#if CONFIG_PLATFORM_GBA
#define SOUND_INFO_PTR (*(struct SoundInfo **)0x3007FF0)
#define INTR_CHECK     (*(u16 *)0x3007FF8)
#define INTR_VECTOR    (*(void **)0x3007FFC)

#define EWRAM_START 0x02000000
#define IWRAM_START 0x03000000

#define PLTT 0x05000000
#define VRAM 0x06000000
#define OAM  0x07000000
#else
/* Native video storage is supplied by the backend. All offsets are bytes. */
extern _Alignas(4) u8 gHwPalette[PLTT_SIZE];
extern _Alignas(4) u8 gHwVram[VRAM_SIZE];
extern _Alignas(4) u8 gHwOam[OAM_SIZE];

#define PLTT gHwPalette
#define VRAM gHwVram
#define OAM  gHwOam
#endif

#define BG_PLTT      PLTT
#define BG_PLTT_SIZE 0x200

#define OBJ_PLTT      (PLTT + 0x200)
#define OBJ_PLTT_SIZE 0x200

#define PLTT_SIZEOF(n) ((n) * sizeof(u16))
#define PLTT_SIZE_4BPP PLTT_SIZEOF(16)
#define PLTT_SIZE_8BPP PLTT_SIZEOF(256)

#define BG_VRAM           VRAM
#define BG_VRAM_SIZE      0x10000
#define BG_CHAR_ADDR(n)   (void *)(BG_VRAM + (0x4000 * (n)))
#define BG_SCREEN_ADDR(n) (void *)(BG_VRAM + (0x800 * (n)))
#define BG_TILE_ADDR(n)    (void *)(BG_VRAM + (0x80 * (n)))

// text-mode BG
#define OBJ_VRAM0_OFFSET 0x10000
#define OBJ_VRAM0        (void *)(VRAM + OBJ_VRAM0_OFFSET)
#define OBJ_VRAM0_SIZE   0x8000
#define OBJ_VRAM0_CHR    (OBJ_VRAM0_OFFSET / TILE_SIZE_4BPP)
#define VRAM_OFFSET_MASK 0x1FFFF

// bitmap-mode BG
#define OBJ_VRAM1      (void *)(VRAM + 0x14000)
#define OBJ_VRAM1_SIZE 0x4000

#define TILE_SIZE_4BPP 32
#define TILE_SIZE_8BPP 64

#define TOTAL_OBJ_TILE_COUNT 1024

/* Validate the whole byte span without adding a possibly overflowing length. */
static inline bool hw_region_contains(const void *ptr, size_t length,
				     const void *base, size_t capacity)
{
	uptr offset = (uptr)ptr - (uptr)base;

	return offset < capacity && length <= capacity - offset;
}

static inline bool hw_is_vram(const void *ptr)
{
	return hw_region_contains(ptr, 1, (const void *)VRAM, VRAM_SIZE);
}

static inline bool hw_is_video_range(const void *ptr, size_t length)
{
	return hw_region_contains(ptr, length, (const void *)VRAM, VRAM_SIZE) ||
		hw_region_contains(ptr, length, (const void *)PLTT, PLTT_SIZE) ||
		hw_region_contains(ptr, length, (const void *)OAM, OAM_SIZE);
}

/* Callers pass addresses in the corresponding region. Tile IDs use 32-byte units. */
static inline unsigned int hw_vram_tile_index(const void *ptr)
{
	return ((uptr)ptr - (uptr)VRAM) / TILE_SIZE_4BPP;
}

static inline unsigned int hw_obj_tile_index(const void *ptr)
{
	return ((uptr)ptr - (uptr)OBJ_VRAM0) / TILE_SIZE_4BPP;
}

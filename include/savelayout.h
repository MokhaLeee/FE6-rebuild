#pragma once

#include "prelude.h"
#include "save.h"

#include "save_core.h"
#include "save_stats.h"
#include "save_game.h"
#include "save_multiarena.h"
#include "save_xmap.h"

#include "gbasram.h"

#define SIZE_4K 4096

/**
 * Save layout.  There is one per backend and the two do not share names.
 *
 *   SRAM   byte addressable: no erase, no sectors.  The slots stay tightly
 *          packed at the historical offsets and the writer emits one
 *          contiguous run per slot.  Existing SRAM saves keep working.
 *
 *   FLASH  erases in 4K sectors and cannot rewrite a sector without erasing it
 *          first, so every slot starts on a 4K boundary and spans whole 4K
 *          sectors.  An erase then never takes a neighbour with it.
 *
 * SRAM keeps to the 32K window the part exposes; flash has 64K, so its layout
 * spreads out and leaves room to grow.
 *
 * SAVE NAME    SRAM OFFSET   SRAM LEN   FLASH OFFSET   FLASH LEN
 * meta         0x0000        0x0100     0x0000         0x1000
 * suspend      0x0100        0x2B00     0x1000         0x4000
 * save0        0x2C00        0x1B00     0x5000         0x2000
 * save1        0x4700        0x1B00     0x7000         0x2000
 * save2        0x6200        0x1B00     0x9000         0x2000
 * __PAD__      0x7D00        0x0300     0xB000         0x5000
 *
 * The flash layout uses the whole 64K part (0x0000..0xFFFF) and leaves room to
 * grow: the suspend slot has four sectors, each chapter save two, and 20K stays
 * unused at the end.
 */

enum ems_block_index {
	EMS_BLOCK_META,
	EMS_BLOCK_SUS,
	EMS_BLOCK_SAV0,
	EMS_BLOCK_SAV1,
	EMS_BLOCK_SAV2,

	EMS_BLOCK_AMT,
};

struct EmsBlockInfo {
	u16 offset;
	u16 size;
};

/* SRAM: tightly packed, no sector constraints. */
enum ems_format_offset_sram {
	EMS_OFFSET_GLOBALINFO_SRAM = 0x0000,
	EMS_OFFSET_SUS_SRAM = 0x0100,
	EMS_OFFSET_SAV0_SRAM = 0x2C00,
	EMS_OFFSET_SAV1_SRAM = 0x4700,
	EMS_OFFSET_SAV2_SRAM = 0x6200,
};

enum ems_format_size_sram {
	EMS_SIZE_GLOBALINFO_SRAM = 0x0100,
	EMS_SIZE_SUS_SRAM = 0x2B00,
	EMS_SIZE_SAV_SRAM = 0x1B00,
};

/* FLASH: every slot on a 4K boundary, every slot a whole number of 4K sectors. */
enum ems_format_offset_flash {
	EMS_OFFSET_GLOBALINFO_FLASH = 0x0000,
	EMS_OFFSET_SUS_FLASH = 0x1000,
	EMS_OFFSET_SAV0_FLASH = 0x5000,
	EMS_OFFSET_SAV1_FLASH = 0x7000,
	EMS_OFFSET_SAV2_FLASH = 0x9000,
};

enum ems_format_size_flash {
	EMS_SIZE_GLOBALINFO_FLASH = 0x1000,
	EMS_SIZE_SUS_FLASH = 0x4000,
	EMS_SIZE_SAV_FLASH = 0x2000,
};

/* The layout of the active backend. */
extern const struct EmsBlockInfo gEmsBlockInfoSram[EMS_BLOCK_AMT];
extern const struct EmsBlockInfo gEmsBlockInfoFlash[EMS_BLOCK_AMT];
extern struct EmsBlockInfo const *const gpEmsBlockInfo;

enum ems_chunk_index {
	EMS_CHUNK_PLAYST = 1,
};

struct EmsChunk {
	int size;
	int chunk_idx;
	void (*save)(u8 *buf, int size);
	void (*load)(u8 *buf, int size);
};

extern const struct EmsChunk gMsaChunk[];
extern const struct EmsChunk gMsuChunk[];

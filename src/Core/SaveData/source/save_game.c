#include "save_game.h"

#include "gbasram.h"
#include "gbaio.h"
#include "util.h"
#include "eventinfo.h"
#include "supply.h"
#include "bm.h"
#include "hardware.h"
#include "faction.h"
#include "battle.h"
#include "chapter.h"
#include "save_core.h"
#include "constants/chapters.h"
#include "savelayout.h"
#include "skill-learn.h"
#include "save-hw.h"
#include "debug.h"

#define LOCAL_TRACE 0

/* The loops read and pack one 4K block at a time into gBuf. */
_Static_assert(SIZE_4K <= sizeof(gBuf), "gBuf is smaller than one save block");

/*
 * 4K backend (flash): a chunk is always stored whole inside one block --
 * chunk->save() packs `size` bytes of records and knows nothing about
 * continuing in the next block, so the loop never splits one.  The layout
 * therefore has to keep every chunk inside a block, and the last block only
 * extends to the end of the slot: the tail of the suspend save otherwise runs
 * into the next slot.  The asserts catch that; tripping one means the chunk
 * layout is wrong, not that the data at run time is.
 */
static void ems_write_loop_4k(const struct EmsChunk *chunk_array, int save_id, int slot_size)
{
	int i;
	int sector = 0;
	int offset = 0;
	u8 *dst = GetSaveWriteAddr(save_id);

	for (i = 0; ; i++) {
		const struct EmsChunk *chunk = &chunk_array[i];

		if (chunk->size == 0)
			break;

		if ((offset + chunk->size) > SIZE_4K) {
			WriteSave(gBuf, dst + sector * SIZE_4K, offset);
			offset = 0;
			sector++;
		}

		Assert(chunk->size <= SIZE_4K);
		Assert((u32)(offset + chunk->size) <= sizeof(gBuf));
		Assert(sector * SIZE_4K + offset + chunk->size <= slot_size);

		LTRACEF("addr=0x%06X, sec=%d, off=0x%04X, size=0x%05X, save=0x%08X, load=0x%08X",
					SramAddrToOffset(dst), sector, offset, chunk->size,
					(uintptr_t)chunk->save, (uintptr_t)chunk->load);

		if (chunk->save)
			chunk->save(gBuf + offset, chunk->size);

		offset = offset + chunk->size;
	}

	if (offset != 0)
		WriteSave(gBuf, dst + sector * SIZE_4K, offset);
}

static void ems_read_loop_4k(const struct EmsChunk *chunk_array, int save_id, int slot_size)
{
	int i;
	int sector = 0;
	int offset = 0;
	const u8 *src = GetSaveReadAddr(save_id);

	LTRACEF("CHUNK: %s", chunk_array == gMsaChunk ? "SAV" : "SUS");

	ReadSave(src + sector * SIZE_4K, gBuf, SIZE_4K);

	for (i = 0; ; i++) {
		const struct EmsChunk *chunk = &chunk_array[i];

		if (chunk->size == 0)
			break;

		if ((offset + chunk->size) > SIZE_4K) {
			offset = 0;
			sector++;
			ReadSave(src + sector * SIZE_4K, gBuf, SIZE_4K);
		}

		Assert(chunk->size <= SIZE_4K);
		Assert(sector * SIZE_4K + offset + chunk->size <= slot_size);

		LTRACEF("addr=0x%06X, sec=%d, off=0x%04X, size=0x%05X, save=0x%08X, load=0x%08X",
					SramAddrToOffset(src), sector, offset, chunk->size,
					(uintptr_t)chunk->save, (uintptr_t)chunk->load);

		if (chunk->load)
			chunk->load(gBuf + offset, chunk->size);

		offset = offset + chunk->size;
	}
}

/*
 * Flat backend (SRAM): byte addressable, no sectors, one contiguous run per
 * slot.  Each chunk goes through gBuf on its own, so gBuf only has to hold the
 * largest single chunk.
 */
static void ems_write_loop_flat(const struct EmsChunk *chunk_array, int save_id, int slot_size)
{
	int i;
	int offset = 0;
	u8 *dst = GetSaveWriteAddr(save_id);

	for (i = 0; ; i++) {
		const struct EmsChunk *chunk = &chunk_array[i];

		if (chunk->size == 0)
			break;

		LTRACEF("addr=0x%06X, off=0x%04X, size=0x%05X, save=0x%08X, load=0x%08X",
					SramAddrToOffset(dst), offset, chunk->size,
					(uintptr_t)chunk->save, (uintptr_t)chunk->load);

		if (chunk->save) {
			Assert(offset + chunk->size <= slot_size);
			Assert((u32)chunk->size <= sizeof(gBuf));
			chunk->save(gBuf, chunk->size);
			WriteSave(gBuf, dst + offset, chunk->size);
			offset = offset + chunk->size;
		}
	}
}

static void ems_read_loop_flat(const struct EmsChunk *chunk_array, int save_id, int slot_size)
{
	int i;
	int offset = 0;
	const u8 *src = GetSaveReadAddr(save_id);

	LTRACEF("CHUNK: %s", chunk_array == gMsaChunk ? "SAV" : "SUS");

	for (i = 0; ; i++) {
		const struct EmsChunk *chunk = &chunk_array[i];

		if (chunk->size == 0)
			break;

		LTRACEF("addr=0x%06X, off=0x%04X, size=0x%05X, save=0x%08X, load=0x%08X",
					SramAddrToOffset(src), offset, chunk->size,
					(uintptr_t)chunk->save, (uintptr_t)chunk->load);

		if (chunk->load) {
			Assert(offset + chunk->size <= slot_size);
			Assert((u32)chunk->size <= sizeof(gBuf));
			ReadSave(src + offset, gBuf, chunk->size);
			chunk->load(gBuf, chunk->size);
			offset = offset + chunk->size;
		}
	}
}

/* The backend decides: 4K sectors (flash) or one flat run (SRAM). */
static void ems_write_loop(const struct EmsChunk *chunk_array, int save_id, int slot_size)
{
	if (gSaveHwOps->ops_4k)
		ems_write_loop_4k(chunk_array, save_id, slot_size);
	else
		ems_write_loop_flat(chunk_array, save_id, slot_size);
}

static void ems_read_loop(const struct EmsChunk *chunk_array, int save_id, int slot_size)
{
	if (gSaveHwOps->ops_4k)
		ems_read_loop_4k(chunk_array, save_id, slot_size);
	else
		ems_read_loop_flat(chunk_array, save_id, slot_size);
}

void ReadGameSavePlaySt(int save_id, struct PlaySt *play_st)
{
	ReadSave(GetSaveReadAddr(save_id), gBuf, SIZE_4K);
	memcpy(play_st, gBuf, sizeof(struct PlaySt));
}

static void WriteLastGameSaveId(int save_id)
{
	struct GlobalSaveInfo info;

	ReadGlobalSaveInfo(&info);
	info.last_game_save_id = save_id;
	WriteGlobalSaveInfoNoChecksum(&info);
}

int ReadLastGameSaveId(void)
{
	struct GlobalSaveInfo info;
	int result;

	if (!ReadGlobalSaveInfo(&info))
		return SAVE_GAME0;

	result = info.last_game_save_id;

	if (result > SAVE_GAME2)
		return SAVE_GAME0;

	if (result < 0)
		return SAVE_GAME0;

	return result;
}

void InvalidateGameSave(int save_id)
{
	struct SaveBlockInfo block_info;
	struct PlaySt play_st;

	if (IsValidSuspendSave(SAVE_SUSPEND)) {
		ReadSuspendSavePlaySt(SAVE_SUSPEND, &play_st);

		if (play_st.save_id == save_id)
			InvalidateSuspendSave(SAVE_SUSPEND);
	}

	block_info.kind = SAVE_KIND_INVALID;
	WriteSaveBlockInfo(&block_info, save_id);
}

void CopyGameSave(int src_save_id, int dst_save_id)
{
	struct SaveBlockInfo block_info;
	int cur, total_size = gpEmsBlockInfo[EMS_BLOCK_SAV0].size;

	u8 const *src = GetSaveReadAddr(src_save_id);
	u8 *dst = GetSaveWriteAddr(dst_save_id);

	for (cur = 0; cur < total_size; cur = cur + 0x1000) {
		int size = ((total_size - cur) >= 0x1000) ? 0x1000 : (total_size - cur);

		ReadSave(src + cur, gBuf, size);
		WriteSave(gBuf, dst + cur, size);
	}

	block_info.magic32 = SAVE_MAGIC32;
	block_info.kind = SAVE_KIND_GAME;
	WriteSaveBlockInfo(&block_info, dst_save_id);
}

void WriteNewGameSave(int save_id, int is_hard)
{
	InitPlayConfig(is_hard);
	InitUnits();
	ClearPidStats();
	ClearDynSkillStats();
	ClearChapterStats();
	ClearSupplyItems();
	ResetPermanentFlags();
	InvalidateSuspendSave(SAVE_SUSPEND);

	gPlaySt.playthrough_id = GetNewPlaythroughId();
	gPlaySt.save_id = save_id;

	WriteGameSave(save_id);
}

void WriteGameSave(int save_id)
{
	struct SaveBlockInfo block_info;

	InvalidateSuspendSave(SAVE_SUSPEND);

	gPlaySt.save_id = save_id;
	gPlaySt.time_saved = GetGameTime();

	/* calc loop */
	ems_write_loop(gMsaChunk, save_id, gpEmsBlockInfo[EMS_BLOCK_SAV0].size);

	block_info.magic32 = SAVE_MAGIC32;
	block_info.kind = SAVE_KIND_GAME;
	WriteSaveBlockInfo(&block_info, save_id);
	WriteLastGameSaveId(save_id);
}

void ReadGameSave(int save_id)
{
	InvalidateSuspendSave(SAVE_SUSPEND);
	InitUnits();

	/* calc loop */
	ems_read_loop(gMsaChunk, save_id, gpEmsBlockInfo[EMS_BLOCK_SAV0].size);

	SetGameTime(gPlaySt.time_saved);
	gPlaySt.save_id = save_id;
	WriteLastGameSaveId(save_id);
}

void InvalidateSuspendSave(int save_id)
{
	struct SaveBlockInfo block_info;

	block_info.kind = SAVE_KIND_INVALID;
	WriteSaveBlockInfo(&block_info, save_id);
}

void WriteSuspendSave(int save_id)
{
	struct SaveBlockInfo block_info;

	if (gPlaySt.flags & PLAY_FLAG_TUTORIAL)
		return;

	if (!IsSaveWorking())
		return;

	gPlaySt.time_saved = GetGameTime();

	/* calc loop */
	ems_write_loop(gMsuChunk, save_id, gpEmsBlockInfo[EMS_BLOCK_SUS].size);

	block_info.magic32 = SAVE_MAGIC32;
	block_info.kind = SAVE_KIND_SUSPEND;
	WriteSaveBlockInfo(&block_info, save_id);

	gBmSt.just_resumed = FALSE;
}

void ReadSuspendSave(int save_id)
{
	InitUnits();

	/* calc loop */
	ems_read_loop(gMsuChunk, save_id, gpEmsBlockInfo[EMS_BLOCK_SUS].size);

	SetGameTime(gPlaySt.time_saved);
}

bool IsValidSuspendSave(int save_id)
{
	if (!IsSaveWorking())
		return FALSE;

	if (save_id != SAVE_SUSPEND)
		return FALSE;

	if (ReadSaveBlockInfo(NULL, SAVE_SUSPEND))
		return TRUE;

	return FALSE;
}

void ReadSuspendSavePlaySt(int save_id, struct PlaySt *buf)
{
	ReadGameSavePlaySt(save_id, buf);
}

bool VerifySaveBlockChecksum(struct SaveBlockInfo *block_info)
{
	int size = block_info->size;
	void *sram_dst = SramOffsetToAddr(block_info->offset);
	u32 checksum32 = SramChecksum32(sram_dst, size);

	if (block_info->checksum32 != checksum32)
		return FALSE;
	else
		return TRUE;
}

void PopulateSaveBlockChecksum(struct SaveBlockInfo *block_info)
{
	int size = block_info->size;
	u8 *dst = SramOffsetToAddr(block_info->offset);

	block_info->checksum32 = SramChecksum32(dst, size);
}

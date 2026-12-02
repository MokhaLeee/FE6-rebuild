#include "prelude.h"
#include "hardware.h"
#include "banim.h"

void PutBanimBgIMG(int index)
{
	const struct BanimBgConf *conf = &gpBattleBGDataTable[index];

	LZ77UnCompVram(conf->img_lz, BG_CHAR_ADDR(2));
}

void PutBanimBgTSA(int index)
{
	const struct BanimBgConf *conf = &gpBattleBGDataTable[index];

	LZ77UnCompWram(conf->tsa_lz, gEkrTsaBuffer);
	EfxTmCpyBG(gEkrTsaBuffer, gBg3Tm, 0x1E, 0x14, BGPAL_EFX_BG, 0x0);
}

void PutBanimBgPAL(int index)
{
	const struct BanimBgConf *conf = &gpBattleBGDataTable[index];

	LZ77UnCompWram(conf->pal_lz, PAL_BG(BGPAL_EFX_BG));
}

void PutBanimBG(int index)
{
	PutBanimBgIMG(index);
	CpuFastFill16(0, (u8 *)BG_VRAM + BG_VRAM_SIZE - 0x20, 0x20);
	PutBanimBgTSA(index);
	PutBanimBgPAL(index);

	PAL_BG_COLOR(BGPAL_EFX_CLEAR, 0) = RGB(0, 0, 0);
	EnableBgSync(BG3_SYNC_BIT);
	EnablePalSync();
}

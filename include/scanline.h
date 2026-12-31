#pragma once

#include "prelude.h"
#include "hardware.h"

extern u16 EWRAM_DATA gManimScanlineBufA[DISPLAY_HEIGHT * 2];
extern u16 EWRAM_DATA gManimScanlineBufB[DISPLAY_HEIGHT * 2];
extern u16 * EWRAM_DATA gManimScanlineBufs[2];
extern u16 * EWRAM_DATA gManimActiveScanlineBuf;

void InitScanlineEffect(void);
void StartScanlineWindowEffect(void);
void UpdateMapAnimScanline(int x, int y, int arg_08);
void ResetScanLineHBlank(void);
void OnHBlank_WinHScanlines(void);
void HBlank_ScanlineWin0AndBg2Hofs(void);
void OnHBlank_ManimFrameGradient(void);
void HBlank_ScanlinePalette19And1D(void);
void HBlank_ScanlineBldAlpha(void);
void HBlank_ScanlineBg0AndBg1Offsets(void);
void StartManimFrameGradientScanlineEffect(u16 arg_0, u16 arg_1, u16 color_2, u16 color_3);
void StartScanlinePalette19And1DGradient(u16 yStart, u16 yEnd, u16 arg_2, u16 arg_3);
void PrepareScanlineBufWinFromLut(int x, int y, int a, int b, u8 const *unk);
// PrepareSineWaveScanlineBuf
// PrepareSineWaveScanlineBufExt
void SwapScanlineBufs(void);
void InitScanlineBuf(u16 *buf);
void SetScanlineBufWinL(u16 *buf, int x, int y);
void SetScanlineBufWinR(u16 *buf, int x, int y);
void MapAnimScanlineCore(u16 *buf, int x, int y, int arg_0C);
void PrepareGradientScanlineBuf(u16 *buf, u16 arg_02, u16 arg_04, u16 arg_06, u16 arg_30);

struct ManimShiftingSineWaveScanlineBufProc
{
	/* 00 */ PROC_HEADER;
	/* 29 */ STRUCT_PAD(0x29, 0x64);
	/* 64 */ i16 phase;
};

void ManimShiftingSineWaveScanlineBuf_Init(struct ManimShiftingSineWaveScanlineBufProc *proc);
void ManimShiftingSineWaveScanlineBuf_Loop(struct ManimShiftingSineWaveScanlineBufProc *proc);
void Scanline_SetupMonologue(void);
u16 *GetScanlineBuf(int buf_id, int scanline);

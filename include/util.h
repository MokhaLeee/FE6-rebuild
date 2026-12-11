#pragma once

#include "prelude.h"

#include "proc.h"
#include "text.h"

enum {
	INTERPOLATE_LINEAR,
	INTERPOLATE_SQUARE,
	INTERPOLATE_CUBIC,
	INTERPOLATE_POW4,
	INTERPOLATE_RSQUARE,
	INTERPOLATE_RCUBIC,
};

struct PalFadeSt {
	/* 00 */ u16 from_colors[0x10];
	/* 20 */ u16 const *to_colors;
	/* 24 */ u16 *pal;
	/* 28 */ u16 clock;
	/* 2A */ u16 clock_end;
	/* 2C */ u16 clock_stop;
};

/* util.c */
int Interpolate(int method, int lo, int hi, int x, int end);
void Decompress(void const *src, void *dst);
int GetDataSize(void const *data);
struct Text *PutStringCentered(u16 *tm, int color, int width, char const *str);
struct Text *PutString(u16 *tm, int color, char const *str);
void CallDelayed(void (*func)(void), int delay);
void CallDelayedArg(void (*func)(int), int arg, int delay);
void StartPartialGameLock(ProcPtr proc);
int Screen2Pan(int x);

/* parallel.c -- a callback that runs once a frame, see the file comment;
 * `delay` is the number of frames skipped before the first call */
ProcPtr StartInfinityLoop(ProcFunc func, int delay, ProcPtr parent);
ProcPtr StartParallelWorker(ProcFunc func, int delay, ProcPtr parent);
ProcPtr GetParallelWorker(ProcFunc func);
void EndAllParallelWorkers(void);

/* chr.c */
void Register2dChrMove(u8 const *img, u8 *vram, int width, int height);
void Copy2dChr(void const *src, u8 *dst, int width, int height);
void ApplyBitmap(u8 const *src, void *dst, int width, int height);
void PutAppliedBitmap(u16 *tm, int tileref, int width, int height);
void PutDigits(u16 *tm, u8 const *src, int tileref, int len);
void VramCopy(void const *src, void *dst, int size);
void CopyChrRect(u8 const *src, u8 *dst, int width, int height);

/* scanline.c */
void InitScanlineExtents(i16 *array);
void AddLineToScanlineExtents(i16 *array, int x_a, int y_a, int x_b, int y_b);
struct Vec2i *BuildCircleLut(int arg_0);

/* fade.c */
extern u16 CONST_DATA Pal_AllBlack[];
extern u16 CONST_DATA Pal_AllWhite[];
extern u16 CONST_DATA Pal_AllRed[];
extern u16 CONST_DATA Pal_AllGreen[];
extern u16 CONST_DATA Pal_AllBlue[];
extern u16 CONST_DATA Pal_AllYellow[];
void DarkenPals(int reduction);
void StartPalFadeToBlack(int palid, int duration, ProcPtr parent);
struct PalFadeSt *StartPalFade(u16 const *colors, int pal, int duration, ProcPtr parent);
void SetPalFadeStop(struct PalFadeSt *st, int val);
void SetBlackPal(int palid);
void SetWhitePal(int palid);
void SetAllBlackPals(void);
void StartLockingFadeToBlack(int q4_speed, ProcPtr parent);
void StartLockingFadeFromBlack(int q4_speed, ProcPtr parent);
void StartLockingFadeToWhite(int q4_speed, ProcPtr parent);
void StartLockingFadeFromWhite(int q4_speed, ProcPtr parent);
void StartMidFadeToBlack(void);
void StartSlowFadeToBlack(void);
void StartFastFadeToBlack(void);
void StartMidFadeFromBlack(void);
void StartSlowFadeFromBlack(void);
void StartFastFadeFromBlack(void);
void StartMidLockingFadeToBlack(ProcPtr parent);
void StartSlowLockingFadeToBlack(ProcPtr parent);
void StartMidLockingFadeFromBlack(ProcPtr parent);
void StartFastLockingFadeFromBlack(ProcPtr parent);
void StartSlowLockingFadeToWhite(ProcPtr parent);
void StartSlowLockingFadeFromWhite(ProcPtr parent);
void FadeInBlackWithCallBack_Speed08(ProcPtr parent);
void FadeInBlackWithCallBack_Speed10(ProcPtr parent);
void FadeInBlackWithCallBack_Speed20(ProcPtr parent);
void FadeInBlackWithCallBack_Speed40(ProcPtr parent);
void FadeInBlackSpeed08(ProcPtr parent);
void FadeInBlackSpeed20(ProcPtr parent);
void WhileFadeExists(ProcPtr proc);
void Fade_CommonCallBack(void);
void StartTemporaryLock(ProcPtr proc, int arg_1);
void EndPalCycle(void);
void StartPalCycle(u16 const *colors, int pal_offset, int pal_size, int interval, ProcPtr parent);
void StartPalCycleReverse(u16 const *colors, int pal_offset, int pal_size, int interval, ProcPtr parent);
void BrightenPalette(int palid);

/* se.c */
void PlaySeSpacial(int song, int x);
void PlaySeDelayed(int song, int delay);
void _StartBgm(short song);
void _FadeBgmOut(short speed);

/* tm-util.c */
void PutTmRectTiles(u16 *tm, int x, int y, u16 tileref, int width, int height);
void BlitTmRect(u16 *tm, int x, int y, u16 tileref, int width, int height, u16 const *src, bool hflip);
void BlitTmRectFrame(u16 *tm, int x, int y, u16 tileref, int width, int height, u16 const *src, int arg_7);
void BlitTmRectFrameBottomUp(u16 *tm, int x, int y, u16 tileref, int width, int height, u8 const *src, int arg_7);
void SetTm(u16 *out, int size, int value);
void PutTmLinear(u16 const *src, u16 *dst, int size, u16 tileref);
void Clear4bppFirstTm(void);

/* utf8/decoding.c */
int NumberToString(int number, char *buf);

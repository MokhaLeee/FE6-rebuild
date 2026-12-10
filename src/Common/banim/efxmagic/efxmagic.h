#pragma once

#include "prelude.h"
#include "banim_sprite.h"

/*
 * Proc structs that the magic effects under src/Common/banim/efxmagic/
 * share; they used to be declared in include/banim.h.
 */

struct ProcEfxALPHA
{
	PROC_HEADER;

	/* 29 */ u8 unk29;

	STRUCT_PAD(0x2A, 0x2C);

	/* 2C */ i16 timer;
	/* 2E */ i16 delay;
	/* 30 */ i16 duration_total;

	STRUCT_PAD(0x32, 0x44);

	/* 44 */ int lo, hi, type;

	STRUCT_PAD(0x50, 0x5C);

	/* 5C */ struct Anim *anim;
};

struct ProcEfxMagicOBJ
{
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x2C);

	/* 2C */ i16 timer;
	/* 2E */ i16 terminator;
	/* 30 */ i16 unk_30;

	STRUCT_PAD(0x32, 0x5C);

	/* 5C */ struct Anim *anim;
	/* 60 */ struct Anim *anim2;

	/* 64 */ ProcPtr seproc;
};

/*
 * The few symbols one effect file takes from another: the screen effects
 * every spell can ask for, and the fire hit background Fenrir's second
 * phase reuses.
 */
extern const i16 FrameConf_EfxFireHITBG[];
extern CONST_DATA u16 *ImgArray_EfxFireHITBG[];
void NewEfxMagicQUAKE(struct Anim *anim, int duration);
void NewEfxResireRST(struct Anim *anim, ProcPtr efxproc, int c);
void NewEfxRestWINH(struct Anim *anim, int duration, i16 bg_offset, void (*hblank)(void));
void NewEfxSongBG(struct Anim *anim);
void NewEfxSongBGCOL(struct Anim *anim);
extern CONST_DATA u16 *TsaArray_EfxFireHITBG[];

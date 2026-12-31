#include "face.h"

#include "random.h"
#include "hardware.h"
#include "datamove.h"
#include "oam.h"
#include "proc.h"
#include "sprite.h"
#include "util.h"
#include "bm.h"
#include "gamedata.h"

#include "constants/videoalloc_global.h"
#include "constants/faces.h"

struct FaceVramEnt CONST_DATA DefaultFaceConfig[FACE_SLOT_COUNT] = {
	[0] = { OBCHR_FACE_DEFAULT0 * CHR_SIZE, OBPAL_FACE_DEFAULT0 },
	[1] = { OBCHR_FACE_DEFAULT1 * CHR_SIZE, OBPAL_FACE_DEFAULT1 },
	[2] = { OBCHR_FACE_DEFAULT2 * CHR_SIZE, OBPAL_FACE_DEFAULT2 },
	[3] = { OBCHR_FACE_DEFAULT3 * CHR_SIZE, OBPAL_FACE_DEFAULT3 },
};

u16 CONST_DATA Sprite_Face64x80[] = {
	4,
	OAM0_SHAPE_64x32,              OAM1_SIZE_64x32 + OAM1_X(-32), OAM2_CHR(0x00),
	OAM0_SHAPE_64x32 + OAM0_Y(32), OAM1_SIZE_64x32 + OAM1_X(-32), OAM2_CHR(0x08),
	OAM0_SHAPE_32x16 + OAM0_Y(64), OAM1_SIZE_32x16 + OAM1_X(-32), OAM2_CHR(0x10),
	OAM0_SHAPE_32x16 + OAM0_Y(64), OAM1_SIZE_32x16,               OAM2_CHR(0x50),
};

u16 CONST_DATA Sprite_Face64x80_Flipped[] = {
	4,
	OAM0_SHAPE_64x32,              OAM1_SIZE_64x32 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x00),
	OAM0_SHAPE_64x32 + OAM0_Y(32), OAM1_SIZE_64x32 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x08),
	OAM0_SHAPE_32x16 + OAM0_Y(64), OAM1_SIZE_32x16 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x50),
	OAM0_SHAPE_32x16 + OAM0_Y(64), OAM1_SIZE_32x16 + OAM1_HFLIP,               OAM2_CHR(0x10),
};

u16 CONST_DATA Sprite_Face96x80[] = {
	6,
	OAM0_SHAPE_64x32,              OAM1_SIZE_64x32 + OAM1_X(-32), OAM2_CHR(0x00),
	OAM0_SHAPE_64x32 + OAM0_Y(32), OAM1_SIZE_64x32 + OAM1_X(-32), OAM2_CHR(0x08),
	OAM0_SHAPE_32x16 + OAM0_Y(64), OAM1_SIZE_32x16 + OAM1_X(-32), OAM2_CHR(0x10),
	OAM0_SHAPE_32x16 + OAM0_Y(64), OAM1_SIZE_32x16,               OAM2_CHR(0x50),
	OAM0_SHAPE_16x32 + OAM0_Y(48), OAM1_SIZE_16x32 + OAM1_X(-48), OAM2_CHR(0x14),
	OAM0_SHAPE_16x32 + OAM0_Y(48), OAM1_SIZE_16x32 + OAM1_X(+32), OAM2_CHR(0x16),
};

u16 CONST_DATA Sprite_Face96x80_Flipped[] = {
	6,
	OAM0_SHAPE_64x32,              OAM1_SIZE_64x32 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x00),
	OAM0_SHAPE_64x32 + OAM0_Y(32), OAM1_SIZE_64x32 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x08),
	OAM0_SHAPE_32x16 + OAM0_Y(64), OAM1_SIZE_32x16 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x50),
	OAM0_SHAPE_32x16 + OAM0_Y(64), OAM1_SIZE_32x16 + OAM1_HFLIP,               OAM2_CHR(0x10),
	OAM0_SHAPE_16x32 + OAM0_Y(48), OAM1_SIZE_16x32 + OAM1_HFLIP + OAM1_X(-48), OAM2_CHR(0x16),
	OAM0_SHAPE_16x32 + OAM0_Y(48), OAM1_SIZE_16x32 + OAM1_HFLIP + OAM1_X(+32), OAM2_CHR(0x14),
};

u16 CONST_DATA Sprite_Face64x72[] = {
	6,
	OAM0_SHAPE_64x32,              OAM1_SIZE_64x32 + OAM1_X(-32), OAM2_CHR(0x00),
	OAM0_SHAPE_64x32 + OAM0_Y(32), OAM1_SIZE_64x32 + OAM1_X(-32), OAM2_CHR(0x08),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_X(-32), OAM2_CHR(0x10),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_X(-16), OAM2_CHR(0x12),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8,                OAM2_CHR(0x50),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_X(+16), OAM2_CHR(0x52),
};

u16 CONST_DATA Sprite_Face64x72_Flipped[] = {
	6,
	OAM0_SHAPE_64x32,              OAM1_SIZE_64x32 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x00),
	OAM0_SHAPE_64x32 + OAM0_Y(32), OAM1_SIZE_64x32 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x08),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x52),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_HFLIP + OAM1_X(-16), OAM2_CHR(0x50),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_HFLIP,               OAM2_CHR(0x12),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_HFLIP + OAM1_X(+16), OAM2_CHR(0x10),
};

u16 CONST_DATA Sprite_Face96x72[] = {
	8,
	OAM0_SHAPE_64x32,              OAM1_SIZE_64x32 + OAM1_X(-32), OAM2_CHR(0x00),
	OAM0_SHAPE_64x32 + OAM0_Y(32), OAM1_SIZE_64x32 + OAM1_X(-32), OAM2_CHR(0x08),
	OAM0_SHAPE_32x8  + OAM0_Y(64), OAM1_SIZE_32x8  + OAM1_X(-32), OAM2_CHR(0x10),
	OAM0_SHAPE_32x8  + OAM0_Y(64), OAM1_SIZE_32x8,                OAM2_CHR(0x50),
	OAM0_SHAPE_16x16 + OAM0_Y(48), OAM1_SIZE_16x16 + OAM1_X(-48), OAM2_CHR(0x14),
	OAM0_SHAPE_16x16 + OAM0_Y(48), OAM1_SIZE_16x16 + OAM1_X(+32), OAM2_CHR(0x16),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_X(-48), OAM2_CHR(0x54),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_X(+32), OAM2_CHR(0x56),
};

u16 CONST_DATA Sprite_Face96x72_Flipped[] = {
	8,
	OAM0_SHAPE_64x32,              OAM1_SIZE_64x32 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x00),
	OAM0_SHAPE_64x32 + OAM0_Y(32), OAM1_SIZE_64x32 + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x08),
	OAM0_SHAPE_32x8  + OAM0_Y(64), OAM1_SIZE_32x8  + OAM1_HFLIP + OAM1_X(-32), OAM2_CHR(0x50),
	OAM0_SHAPE_32x8  + OAM0_Y(64), OAM1_SIZE_32x8  + OAM1_HFLIP,               OAM2_CHR(0x10),
	OAM0_SHAPE_16x16 + OAM0_Y(48), OAM1_SIZE_16x16 + OAM1_HFLIP + OAM1_X(-48), OAM2_CHR(0x16),
	OAM0_SHAPE_16x16 + OAM0_Y(48), OAM1_SIZE_16x16 + OAM1_HFLIP + OAM1_X(+32), OAM2_CHR(0x14),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_HFLIP + OAM1_X(-48), OAM2_CHR(0x56),
	OAM0_SHAPE_16x8  + OAM0_Y(64), OAM1_SIZE_16x8  + OAM1_HFLIP + OAM1_X(+32), OAM2_CHR(0x54),
};

u16 CONST_DATA Sprite_FaceTalkFrameB[] = {
	1, OAM0_SHAPE_32x16, OAM1_SIZE_32x16 + OAM1_X(-16), 0,
};

u16 CONST_DATA Sprite_FaceTalkFrameB_Flipped[] = {
	1, OAM0_SHAPE_32x16, OAM1_SIZE_32x16 + OAM1_HFLIP + OAM1_X(-16), 0,
};

u16 CONST_DATA Sprite_FaceTalkFrameA[] = {
	4,
	OAM0_SHAPE_16x8,             OAM1_SIZE_16x8 + OAM1_X(-16), OAM2_CHR(0x00),
	OAM0_SHAPE_16x8,             OAM1_SIZE_16x8,               OAM2_CHR(0x02),
	OAM0_SHAPE_16x8 + OAM0_Y(8), OAM1_SIZE_16x8 + OAM1_X(-16), OAM2_CHR(0x04),
	OAM0_SHAPE_16x8 + OAM0_Y(8), OAM1_SIZE_16x8,               OAM2_CHR(0x06),
};

u16 CONST_DATA Sprite_FaceTalkFrameA_Flipped[] = {
	4,
	OAM0_SHAPE_16x8,             OAM1_SIZE_16x8 + OAM1_HFLIP,               OAM2_CHR(0x00),
	OAM0_SHAPE_16x8,             OAM1_SIZE_16x8 + OAM1_HFLIP + OAM1_X(-16), OAM2_CHR(0x02),
	OAM0_SHAPE_16x8 + OAM0_Y(8), OAM1_SIZE_16x8 + OAM1_HFLIP,               OAM2_CHR(0x04),
	OAM0_SHAPE_16x8 + OAM0_Y(8), OAM1_SIZE_16x8 + OAM1_HFLIP + OAM1_X(-16), OAM2_CHR(0x06),
};

struct FaceTalkSpriteEnt CONST_DATA FaceTalkFrameSpriteTable[16] = {
	{ 0x80, Sprite_FaceTalkFrameA },
	{ 0x58, Sprite_FaceTalkFrameB },
	{ 0x18, Sprite_FaceTalkFrameB },
	{ 0x58, Sprite_FaceTalkFrameB },

	{ 0x80, Sprite_FaceTalkFrameA_Flipped },
	{ 0x58, Sprite_FaceTalkFrameB_Flipped },
	{ 0x18, Sprite_FaceTalkFrameB_Flipped },
	{ 0x58, Sprite_FaceTalkFrameB_Flipped },

	{ 0x80, Sprite_FaceTalkFrameA },
	{ 0x5C, Sprite_FaceTalkFrameB },
	{ 0x1C, Sprite_FaceTalkFrameB },
	{ 0x5C, Sprite_FaceTalkFrameB },

	{ 0x80, Sprite_FaceTalkFrameA_Flipped },
	{ 0x5C, Sprite_FaceTalkFrameB_Flipped },
	{ 0x1C, Sprite_FaceTalkFrameB_Flipped },
	{ 0x5C, Sprite_FaceTalkFrameB_Flipped },
};

struct ProcScr CONST_DATA ProcScr_Face[] = {
	PROC_19, // PROC_NAME("E_FACE")

	PROC_WHILE_EXISTS(ProcScr_CamMove),
	PROC_YIELD,
	PROC_CALL(Face_OnInit),
	PROC_CALL(Face_OnIdle),
	PROC_REPEAT(Face_OnIdle),

	PROC_END,
};

u8 CONST_DATA FaceTm_Unk_085C3C18[] = {
	12, 10,
	0xFF, 0xFF, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0xFF, 0xFF,
	0xFF, 0xFF, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0xFF, 0xFF,
	0xFF, 0xFF, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0xFF, 0xFF,
	0xFF, 0xFF, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0xFF, 0xFF,
	0xFF, 0xFF, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0xFF, 0xFF,
	0xFF, 0xFF, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0xFF, 0xFF,
	0x14, 0x15, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x16, 0x17,
	0x34, 0x35, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x36, 0x37,
	0x54, 0x55, 0x10, 0x11, 0x12, 0x13, 0x50, 0x51, 0x52, 0x53, 0x56, 0x57,
	0x74, 0x75, 0x30, 0x31, 0x32, 0x33, 0x70, 0x71, 0x72, 0x73, 0x76, 0x77,
};

u8 CONST_DATA FaceTm_Unk_085C3C92[] = {
	4, 4,
	0x00, 0x01, 0x02, 0x03,
	0x04, 0x05, 0x06, 0x07,
	0x08, 0x09, 0x0A, 0x0B,
	0x0C, 0x0D, 0x0E, 0x0F,
};

struct ProcScr CONST_DATA ProcScr_FaceChibiSpr[] = {
	PROC_REPEAT(FaceChibiSpr_OnIdle),
	PROC_END,
};

u16 CONST_DATA Sprite_FaceChibi[] = {
	2,
	OAM0_SHAPE_32x16,               OAM1_SIZE_32x16, OAM2_CHR(0),
	OAM0_SHAPE_32x16 + OAM0_Y(+16), OAM1_SIZE_32x16, OAM2_CHR(4),
};

u16 CONST_DATA Sprite_FaceChibi_Flipped[] = {
	2,
	OAM0_SHAPE_32x16,               OAM1_SIZE_32x16 + OAM1_HFLIP, OAM2_CHR(0),
	OAM0_SHAPE_32x16 + OAM0_Y(+16), OAM1_SIZE_32x16 + OAM1_HFLIP, OAM2_CHR(4),
};

struct ProcScr CONST_DATA ProcScr_FaceEndIn8Frames[] = {
	PROC_SLEEP(8),

	PROC_CALL(EndFacePtr),
	PROC_END,
};

struct FaceVramEnt EWRAM_DATA gFaceConfig[FACE_SLOT_COUNT] = { 0 };

struct FaceInfo const *GetFaceInfo(int fid)
{
	return gpFaceInfo + fid - 1;
}

int GetFace_Unk(int fid)
{
	return GetFaceInfo(fid)->unk_0E;
}

void InitFaces(void)
{
	int i;

	for (i = 0; i < FACE_SLOT_COUNT; ++i)
		EndFaceById(i);

	SetFaceConfig(NULL);
}

void SetFaceConfig(struct FaceVramEnt const *config)
{
	int i;

	if (config == NULL)
		config = DefaultFaceConfig;

	for (i = 0; i < FACE_SLOT_COUNT; ++i) {
		gFaceConfig[i].chr_off = config[i].chr_off;
		gFaceConfig[i].palid = config[i].palid;
	}
}

int GetFreeFaceSlot(void)
{
	int i;

	for (i = 0; i < FACE_SLOT_COUNT; ++i) {
		if (gFaces[i] == NULL)
			return i;
	}

	return -1;
}

static void put_face_part(struct FaceProc *face, int x, int y, int chr, bool wink)
{
	bool flipped = face->disp & FACE_DISP_FLIPPED;
	int dx = (x - 4) * 8;
	int oam1 = face->x_disp + (flipped ? -dx : dx) - 16;
	int oam0 = OAM0_Y(face->y_disp + y * 8);

	if (wink && !flipped)
		oam1 += 16;
	oam1 = OAM1_X(oam1);
	if (flipped)
		oam1 |= OAM1_HFLIP;
	if (face->disp & FACE_DISP_BLEND)
		oam0 |= OAM0_BLEND;

	PutSpriteExt(face->sprite_layer, oam1, oam0,
		     wink ? Sprite_16x16 : Sprite_32x16,
		     face->oam2 + chr + (wink ? 2 : 0));
}

static void FaceMouth_Init(struct FaceMouthProc *proc)
{
	proc->face_proc = proc->proc_parent;
	proc->timer = 0;
	proc->frame = 0;
}

static void FaceMouth_Loop(struct FaceMouthProc *proc)
{
	struct FaceProc *face = proc->face_proc;
	const struct FaceInfo *info = face->info;
	bool talk = face->disp & (FACE_DISP_TALK_1 | FACE_DISP_TALK_2);
	bool smile = face->disp & FACE_DISP_SMILE;
	bool flipped = face->disp & FACE_DISP_FLIPPED;
	int x = (info->x_mouth - 4) * 8;
	int y = OAM0_Y(face->y_disp + info->y_mouth * 8);
	int frame;
	const struct FaceTalkSpriteEnt *ent;

	if (face->proc_repeat_func != (ProcFunc)Face_OnIdle)
		return;

	if (info->img_mouth) {
		/* FE7 stores two sets of three contiguous 32x16 frames. */
		static const u8 offsets[] = { 0, 8, 16, 8 };

		if (!talk || --proc->timer < 0) {
			int chr = smile ? 0 : 24;

			if (talk) {
				proc->timer = 1 + ((RandNextB() >> 16) & 7);
				proc->frame = (proc->frame + 1) & 3;
				chr += offsets[proc->frame];
			} else {
				chr += 16;
			}

			Register2dChrMove((const u8 *)info->img_mouth + chr * CHR_SIZE,
					  OBJ_VRAM0 + ((face->oam2 + 0x1c) & 0x3ff) * CHR_SIZE, 4, 2);
		}
		put_face_part(face, info->x_mouth, info->y_mouth, 0x1c, false);
		return;
	}

	/* Original FE6 portraits keep the mouth frames in the main image. */
	if (--proc->timer < 0) {
		proc->timer = 1 + ((RandNextB() >> 16) & 7);
		proc->frame = (proc->frame + 1) & 3;
	}
	frame = talk ? proc->frame : 0;
	ent = &FaceTalkFrameSpriteTable[(smile ? 0 : 8) + (flipped ? 4 : 0) + frame];
	if (face->disp & FACE_DISP_BLEND)
		y |= OAM0_BLEND;
	PutSpriteExt(face->sprite_layer, OAM1_X(face->x_disp + (flipped ? -x : x)),
		     y, ent->sprite, face->oam2 + ent->chr);
}

const struct ProcScr ProcScr_FaceMouth[] = {
	PROC_CALL(FaceMouth_Init),
	PROC_REPEAT(FaceMouth_Loop),
	PROC_END,
};

void PutFaceEyeSprite(struct FaceEyeProc *proc, int frame)
{
	struct FaceProc *face = proc->face_proc;
	bool wink = frame & 0x80;

	if (face->proc_repeat_func != (ProcFunc)Face_OnIdle)
		return;

	frame &= ~0x80;
	if (frame != FACE_EYE_FRAME_0 && frame != FACE_EYE_FRAME_1)
		return;

	put_face_part(face, face->info->x_eyes, face->info->y_eyes,
		      frame == FACE_EYE_FRAME_0 ? 0x58 : 0x18, wink);
}

int GetFaceBlinkInterval(struct FaceEyeProc *proc)
{
	u32 var;

	/* Legacy FE6 portraits use the two eye tile ranges for mouths. */
	if (!proc->blink)
		return INT32_MAX;

	var = RandNextB() >> 16;

	switch (proc->blink) {
	case FACE_BLINK_NORMAL:
		return (var >> 7) + 30;
	case FACE_BLINK_FAST:
		return (var >> 9) + 30;
	case FACE_BLINK_SLOW:
		return (var >> 7) + 300;
	case FACE_BLINK_REPEAT:
		return 1;
	default:
		return INT32_MAX;
	}
}

static void FaceEye_Init(struct FaceEyeProc *proc)
{
	proc->face_proc = proc->proc_parent;
	proc->blink = proc->face_proc->info->blink_type;
	proc->dealy = GetFaceBlinkInterval(proc);
	proc->state = FACE_EYE_INIT;

	if (proc->blink == FACE_BLINK_CLOSED) {
		proc->blink = FACE_BLINK_OFF;
		proc->dealy = INT32_MAX;
		proc->state = FACE_EYE_FRAME0_DISP;
		proc->timer = 6;

		Proc_Goto(proc, FACE_EYE_END);
	}
}

static void FaceEye_Delay(struct FaceEyeProc *proc)
{
	int state;

	if (!proc->face_proc->info->img_mouth)
		return;

	proc->dealy--;

	state = proc->state;

	if (state != 0) {
		Proc_Goto(proc, (i16)state);
		return;
	}

	if (proc->dealy < 0) {
		proc->dealy = GetFaceBlinkInterval(proc);
		proc->timer = 0;

		Proc_Goto(proc, FACE_EYE_PRE_SWITCH);
	}
}

static void FaceEye_PreSwitch(struct FaceEyeProc *proc)
{
	int frame_idx = 2;

	switch (proc->timer) {
	case 3:
	case 4:
	case 5:
		frame_idx = 0;
		break;

	case 0:
	case 1:
	case 2:
	case 6:
	case 7:
	case 8:
		frame_idx = 1;
		break;

	case 10:
		Proc_Goto(proc, FACE_EYE_INIT);
		break;
	}

	PutFaceEyeSprite(proc, frame_idx);
	proc->timer++;
}

static void FaceEye_InitDisplayFrame0(struct FaceEyeProc *proc)
{
	proc->timer = 0;
}

static void FaceEye_DisplayFrame0(struct FaceEyeProc *proc)
{
	if (proc->timer < 6) {
		FaceEye_PreSwitch(proc);
		return;
	}

	PutFaceEyeSprite(proc, 0);

	if (proc->state == FACE_EYE_INIT)
		Proc_Goto(proc, FACE_EYE_PRE_SWITCH);
}

static void FaceEye_InitDisplayFrame1(struct FaceEyeProc *proc)
{
	proc->timer = 0;
}

static void FaceEye_DisplayFrame1(struct FaceEyeProc *proc)
{
	if (proc->timer < 3) {
		FaceEye_PreSwitch(proc);
		return;
	}

	PutFaceEyeSprite(proc, 1);

	if (proc->state == FACE_EYE_INIT)
		Proc_Goto(proc, FACE_EYE_PRE_SWITCH);
}

static void FaceEye_InitDisplayFrameFlip(struct FaceEyeProc *proc)
{
	proc->timer = 0;
}

static void FaceEye_DisplayFrameFlip(struct FaceEyeProc *proc)
{
	int frame = 2;

	switch (proc->timer) {
	case 3:
	case 4:
	case 5:
		frame = 0;
		break;

	case 0:
	case 1:
	case 2:
	case 6:
	case 7:
	case 8:
		frame = 1;
		break;

	case 10:
		Proc_Goto(proc, FACE_EYE_INIT);
		proc->state = FACE_EYE_INIT;
	}

	PutFaceEyeSprite(proc, 0x80 + frame);
	proc->timer++;
}

/* Both label 0 entries are intentional. Proc_Goto restarts FaceEye_Init. */
const struct ProcScr ProcScr_FaceEye[] = {
	PROC_LABEL(FACE_EYE_INIT),
	PROC_CALL(FaceEye_Init),
	PROC_LABEL(FACE_EYE_INIT),
	PROC_REPEAT(FaceEye_Delay),
	PROC_LABEL(FACE_EYE_PRE_SWITCH),
	PROC_REPEAT(FaceEye_PreSwitch),

	PROC_LABEL(FACE_EYE_FRAME0_DISP),
	PROC_CALL(FaceEye_InitDisplayFrame0),
	PROC_REPEAT(FaceEye_DisplayFrame0),
	PROC_REPEAT(FaceEye_Delay),

	PROC_LABEL(FACE_EYE_FRAME1_DISP),
	PROC_CALL(FaceEye_InitDisplayFrame1),
	PROC_REPEAT(FaceEye_DisplayFrame1),
	PROC_REPEAT(FaceEye_Delay),

	PROC_LABEL(FACE_EYE_FRAME_FLIP_DISP),
	PROC_CALL(FaceEye_InitDisplayFrameFlip),
	PROC_REPEAT(FaceEye_DisplayFrameFlip),

	PROC_LABEL(FACE_EYE_END),
	PROC_REPEAT(FaceEye_DisplayFrame0),
	PROC_END,
};

void SetFaceBlinkControl(struct FaceProc *proc, int blink)
{
	struct FaceEyeProc *eye = proc ? proc->eye_proc : NULL;

	if (!eye || !proc->info->img_mouth || (unsigned int)blink > FACE_BLINK_CLOSED)
		return;

	eye->blink = blink ? blink : proc->info->blink_type;
	eye->dealy = GetFaceBlinkInterval(eye);
}

void SetFaceBlinkControlById(int slot, int blink)
{
	if ((unsigned int)slot < FACE_SLOT_COUNT)
		SetFaceBlinkControl(gFaces[slot], blink);
}

void SetFaceEyeState(struct FaceProc *proc, int state)
{
	struct FaceEyeProc *eye = proc ? proc->eye_proc : NULL;

	if (!eye || !proc->info->img_mouth || (unsigned int)state > FACE_EYE_FRAME_FLIP_DISP)
		return;

	eye->state = state;
}

void SetFaceEyeStateById(int slot, int state)
{
	if ((unsigned int)slot < FACE_SLOT_COUNT)
		SetFaceEyeState(gFaces[slot], state);
}

void Face_OnInit(struct FaceProc *proc)
{
	Decompress(proc->info->img, OBJ_VRAM0 + gFaceConfig[proc->slot].chr_off);
}

void Face_OnIdle(struct FaceProc *proc)
{
	int oam0;

	oam0 = (GetFaceDisp(proc) & FACE_DISP_BLEND) != 0 ? OAM0_BLEND : 0;
	oam0 += OAM0_Y(proc->y_disp);

	PutSpriteExt(proc->sprite_layer, OAM1_X(proc->x_disp), oam0, proc->sprite, proc->oam2);
}

struct FaceProc *StartFaceAuto(int fid, int x, int y, int disp)
{
	int slot = GetFreeFaceSlot();

	if (slot < 0)
		return NULL;

	return StartFace(slot, fid, x, y, disp);
}

struct FaceProc *StartFace(int slot, int fid, int x, int y, int disp)
{
	const struct FaceInfo *info;
	struct FaceProc *proc;

	if ((unsigned int)slot >= FACE_SLOT_COUNT || gFaces[slot])
		return NULL;

	proc = SpawnProc(ProcScr_Face, PROC_TREE_5);
	if (!proc)
		return NULL;

	gFaces[slot] = proc;
	info = GetFaceInfo(fid);
	if (disp & FACE_DISP_BIT_13) {
		CpuFastFill(0, PAL_OBJ(gFaceConfig[slot].palid), 0x20);
		EnablePalSync();
	} else {
		ApplyPalette(info->pal, 0x10 + gFaceConfig[slot].palid);
	}

	proc->info = info;
	proc->slot = slot;
	proc->fid = fid;
	proc->sprite_layer = 5;
	proc->x_disp = x;
	proc->y_disp = y;

	if (disp & FACE_DISP_BIT_12) {
		proc->mouth_proc = NULL;
		proc->eye_proc = NULL;
	} else {
		proc->mouth_proc = SpawnProc(ProcScr_FaceMouth, proc);
		proc->eye_proc = SpawnProc(ProcScr_FaceEye, proc);
	}

	proc->disp = ~disp;
	SetFaceDisp(proc, disp);
	return proc;
}

void EndFace(struct FaceProc *proc)
{
	if (!proc)
		return;

	gFaces[proc->slot] = NULL;
	Proc_End(proc);
}

void EndFaceById(int slot)
{
	EndFace(gFaces[slot]);
}

u32 SetFaceDisp(struct FaceProc *proc, u32 disp)
{
	if (!proc)
		return 0;

	proc->disp = disp;
	FaceRefreshSprite(proc);
	return proc->disp;
}

u32 SetFaceDispById(int slot, u32 disp)
{
	return SetFaceDisp(gFaces[slot], disp);
}

u32 GetFaceDisp(struct FaceProc *proc)
{
	return proc->disp;
}

u32 GetFaceDispById(int slot)
{
	return GetFaceDisp(gFaces[slot]);
}

void FaceRefreshSprite(struct FaceProc *proc)
{
	int oam2_layer;

	switch (proc->disp & FACE_DISP_KIND_MASK) {
	case FACE_DISP_KIND(FACE_64x80):
		proc->sprite = Sprite_Face64x80;
		break;

	case FACE_DISP_KIND(FACE_64x80_FLIPPED):
		proc->sprite = Sprite_Face64x80_Flipped;
		break;

	case FACE_DISP_KIND(FACE_96x80):
		proc->sprite = Sprite_Face96x80;
		break;

	case FACE_DISP_KIND(FACE_96x80_FLIPPED):
		proc->sprite = Sprite_Face96x80_Flipped;
		break;

	case FACE_DISP_KIND(FACE_64x72):
		proc->sprite = Sprite_Face64x72;
		break;

	case FACE_DISP_KIND(FACE_64x72_FLIPPED):
		proc->sprite = Sprite_Face64x72_Flipped;
		break;

	case FACE_96x72:
		proc->sprite = Sprite_Face96x72;
		break;

	case FACE_96x72_FLIPPED:
		proc->sprite = Sprite_Face96x72_Flipped;
		break;
	}

	switch (proc->disp & FACE_DISP_HLAYER_MASK) {
	case FACE_DISP_HLAYER(FACE_HLAYER_0):
		oam2_layer = OAM2_LAYER(0);
		break;

	case FACE_DISP_HLAYER(FACE_HLAYER_1):
		oam2_layer = OAM2_LAYER(1);
		break;

	case FACE_DISP_HLAYER(FACE_HLAYER_3):
		oam2_layer = OAM2_LAYER(3);
		break;

	default:
		oam2_layer = OAM2_LAYER(2);
		break;
	}

	proc->oam2 = gFaceConfig[proc->slot].chr_off / CHR_SIZE +
		OAM2_PAL(gFaceConfig[proc->slot].palid) + oam2_layer;
}

void UnpackFaceGraphics(int fid, int chr, int pal)
{
	struct FaceInfo const *info = GetFaceInfo(fid);

	Decompress(info->img, ((void *)VRAM) + chr * CHR_SIZE);
	ApplyPalette(info->pal, pal);
}

void PutFaceTm(u16 *tm, u8 const *data, int tileref, bool is_flipped)
{
	int width = *data++;
	int height = *data++;

	u8 const *it = data;

	int ix, iy;

	if (!is_flipped) {
		for (iy = 0; iy < height; ++iy) {
			for (ix = 0; ix < width; ++ix) {
				if (*it == 0xFF) {
					it++;
					continue;
				}

				tm[TM_OFFSET(ix, iy)] = *it++ + tileref;
			}
		}
	} else {
		for (iy = 0; iy < height; ++iy) {
			for (ix = width - 1; ix >= 0; --ix) {
				if (*it == 0xFF) {
					it++;
					continue;
				}

				tm[TM_OFFSET(ix, iy)] = *it++ + tileref + TILE_HFLIP;
			}
		}
	}
}

void PutFullFaceTm(u16 *tm, int unused_1, int unused_2, int tileref, bool is_flipped)
{
	PutFaceTm(tm, FaceTm_Unk_085C3C18, tileref, is_flipped);
}

void func_fe6_08008874(u16 *tm, int tileref)
{
	TmApplyTsa(tm, Tsa_Unk_08101974, tileref);
}

void UnpackFaceChibiGraphics(int fid, int chr, int pal)
{
	if (fid >= FID_FACTION_CHIBI) {
		RegisterVramMove(GetFactionFaceImg(fid), VRAM + chr * CHR_SIZE, 0x10 * CHR_SIZE);
		ApplyFactionFacePal(fid, pal);
	} else {
		struct FaceInfo const *info = GetFaceInfo(fid);

		RegisterVramMove(info->img_chibi, VRAM + chr * CHR_SIZE, 0x10 * CHR_SIZE);
		ApplyPalette(info->pal, pal);
	}
}

void PutFaceChibi(int fid, u16 *tm, int chr, int pal, bool is_flipped)
{
	UnpackFaceChibiGraphics(fid, chr, pal);

	chr &= 0x3FF;
	PutFaceTm(tm, FaceTm_Unk_085C3C92, TILEREF(chr, pal), is_flipped);
}

void UnpackFaceChibiSprGraphics(int fid, int chr, int pal)
{
	chr += 0x800; // chr relative to obj chr base

	if (fid >= FID_FACTION_CHIBI) {
		RegisterVramMove(GetFactionFaceImg(fid) + CHR_SIZE * 0, (chr + 0x00) * CHR_SIZE, 4 * CHR_SIZE);
		RegisterVramMove(GetFactionFaceImg(fid) + CHR_SIZE * 4, (chr + 0x20) * CHR_SIZE, 4 * CHR_SIZE);
		RegisterVramMove(GetFactionFaceImg(fid) + CHR_SIZE * 8, (chr + 0x04) * CHR_SIZE, 4 * CHR_SIZE);
		RegisterVramMove(GetFactionFaceImg(fid) + CHR_SIZE * 12, (chr + 0x24) * CHR_SIZE, 4 * CHR_SIZE);

		ApplyFactionFacePal(fid, 0x10 + pal);
	} else {
		struct FaceInfo const *info = GetFaceInfo(fid);

		RegisterVramMove(info->img_chibi + CHR_SIZE * 0, (chr + 0x00) * CHR_SIZE, 4 * CHR_SIZE);
		RegisterVramMove(info->img_chibi + CHR_SIZE * 4, (chr + 0x20) * CHR_SIZE, 4 * CHR_SIZE);
		RegisterVramMove(info->img_chibi + CHR_SIZE * 8, (chr + 0x04) * CHR_SIZE, 4 * CHR_SIZE);
		RegisterVramMove(info->img_chibi + CHR_SIZE * 12, (chr + 0x24) * CHR_SIZE, 4 * CHR_SIZE);

		ApplyPalette(info->pal, 0x10 + pal);
	}
}

void FaceChibiSpr_OnIdle(struct FaceProc *proc)
{
	PutSprite(5,
		proc->x_disp - gDispIo.bg_off[0].x,
		proc->y_disp - gDispIo.bg_off[0].y,
		proc->sprite, proc->oam2);
}

void StartFaceChibiStr(int x, int y, int fid, int chr, int pal, bool is_flipped, ProcPtr parent)
{
	struct FaceProc *proc;

	UnpackFaceChibiSprGraphics(fid, chr, pal);

	proc = SpawnProc(ProcScr_FaceChibiSpr, parent);

	proc->x_disp = x;
	proc->y_disp = y;

	proc->oam2 = chr + OAM2_PAL(pal);

	proc->sprite = is_flipped
			       ? Sprite_FaceChibi_Flipped
			       : Sprite_FaceChibi;
}

void EndFaceChibiSpr(void)
{
	Proc_EndEach(ProcScr_FaceChibiSpr);
}

static void put_face_80x72_tm(u16 *tm, int fid, int tileref)
{
	const struct FaceInfo *info = GetFaceInfo(fid);
	int i;

	if (!info->x_mouth || !info->y_mouth) {
		PutAppliedBitmap(tm, tileref, 10, 9);
		return;
	}

	/* FE6 keeps the resting mouth in the base portrait. */
	TmApplyTsa(tm, fid == FID_FAE ? Tsa_Unk_08101A2C : Tsa_Unk_08101974, tileref);
	for (i = 0; i < 6; i++) {
		tm[TM_OFFSET(0, i)] = 0;
		tm[TM_OFFSET(9, i)] = 0;
	}
}

void PutFace80x72_Core(u16 *tm, int fid, int chr, int pal)
{
	if (!fid)
		return;

	UnpackFaceGraphics(fid, chr, pal);
	put_face_80x72_tm(tm, fid, TILEREF(chr & 0x3ff, pal));
}

void BgFaceEyeBlink_Init(struct FaceEyeProc *proc)
{
	proc->face_proc = NULL;
	proc->dealy = 120;
	proc->state = FACE_EYE_INIT;
}

void BgFaceEyeBlink_Delay(struct FaceEyeProc *proc)
{
	if (--proc->dealy >= 0)
		return;

	proc->dealy = GetFaceBlinkInterval(proc);
	proc->timer = 0;
	Proc_Break(proc);
}

void BgFaceEyeBlink_PutFace(struct FaceEyeProc *proc)
{
	const struct FaceInfo *info = GetFaceInfo(proc->faceId);
	int tile = TILEREF(proc->tileId & 0x3ff, proc->palId);
	u16 *eyes = proc->tm + TM_OFFSET(info->x_eyes - 1, info->y_eyes);
	int i;

	switch (proc->timer++) {
	case 0:
	case 6:
		tile += 0x18;
		break;
	case 3:
		tile += 0x58;
		break;
	case 9:
		put_face_80x72_tm(proc->tm, proc->faceId, tile);
		EnableBgSyncById(GetBgFromPtr(proc->tm));
		Proc_Break(proc);
		return;
	default:
		return;
	}

	for (i = 0; i < 4; i++) {
		eyes[i] = tile + i;
		eyes[0x20 + i] = tile + 0x20 + i;
	}
	EnableBgSyncById(GetBgFromPtr(proc->tm));
}

const struct ProcScr ProcScr_BgFaceEyeBlink[] = {
	PROC_CALL(BgFaceEyeBlink_Init),
	PROC_LABEL(0),
	PROC_REPEAT(BgFaceEyeBlink_Delay),
	PROC_REPEAT(BgFaceEyeBlink_PutFace),
	PROC_GOTO(0),
	PROC_END,
};

void EndBgFaceEyeBlink(void)
{
	Proc_EndEach(ProcScr_BgFaceEyeBlink);
}

/* A screen that stages its portrait off-screen can attach the blink Proc
 * to the live tilemap once the transition finishes.
 */
void StartBgFaceEyeBlink(ProcPtr parent, u16 *tm, int fid, int chr, int pal)
{
	const struct FaceInfo *info;
	struct FaceEyeProc *proc;

	EndBgFaceEyeBlink();
	if (!parent || !fid || GetBgFromPtr(tm) == BG_INVALID)
		return;

	info = GetFaceInfo(fid);
	if (!info->img_mouth || !info->blink_type || info->blink_type >= FACE_BLINK_OFF)
		return;

	proc = SpawnProc(ProcScr_BgFaceEyeBlink, parent);
	proc->tm = tm;
	proc->faceId = fid;
	proc->tileId = chr;
	proc->palId = pal;
	proc->blink = info->blink_type;
}

void PutFace80x72(ProcPtr parent, u16 *tm, int fid, int chr, int pal)
{
	PutFace80x72_Core(tm, fid, chr, pal);
	StartBgFaceEyeBlink(parent, tm, fid, chr, pal);
}

void EndFacePtr(struct Proc *proc)
{
	EndFace(proc->ptr);
}

void EndFaceIn8Frames(struct FaceProc *proc)
{
	struct Proc *gproc;

	gproc = SpawnProc(ProcScr_FaceEndIn8Frames, PROC_TREE_3);
	gproc->ptr = proc;
}

void StartFaceFadeIn(struct FaceProc *proc)
{
	struct FaceInfo const *info = GetFaceInfo(proc->fid);

	SetBlackPal(0x10 + gFaceConfig[proc->slot].palid);
	StartPalFade(info->pal, 0x10 + gFaceConfig[proc->slot].palid, 12, proc);
}

void StartFaceFadeOut(struct FaceProc *proc)
{
	StartPalFadeToBlack(0x10 + gFaceConfig[proc->slot].palid, 12, proc);
	EndFaceIn8Frames(proc);
}

u8 const *GetFactionFaceImg(int fid)
{
	SHOULD_BE_STATIC u8 const *SHOULD_BE_CONST img_table[] = {
		Img_FactionMiniCard + 0xC00,
		Img_FactionMiniCard,
		Img_FactionMiniCard + 0x200,
		Img_FactionMiniCard + 0x400,
		Img_FactionMiniCard + 0x600,
		Img_FactionMiniCard + 0x800,
		Img_FactionMiniCard + 0xA00,
	};

	fid = fid - FID_FACTION_CHIBI;

	return img_table[fid];
}

void ApplyFactionFacePal(int fid, int pal)
{
	SHOULD_BE_STATIC u16 const *SHOULD_BE_CONST pal_table[] = {
		Pal_FactionMiniCard,
		Pal_FactionMiniCard + 0x10,
		Pal_FactionMiniCard + 0x10,
		Pal_FactionMiniCard + 0x10,
		Pal_FactionMiniCard + 0x10,
		Pal_FactionMiniCard + 0x10,
		Pal_FactionMiniCard + 0x10,
	};

	fid = fid - FID_FACTION_CHIBI;

	ApplyPalette(pal_table[fid], pal);
}

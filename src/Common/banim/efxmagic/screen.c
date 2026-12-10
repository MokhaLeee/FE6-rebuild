/*
 * Magic effects that belong to no single spell: the background scroll
 * freeze (RestRST, and DummyRST as its no-op counterpart), the window
 * effects (RestWIN, RestWINH, CircleWIN), the alpha blend (ALPHA) and
 * the screen quake (MagicQUAKE).
 *
 * Spells reach them through the spawners include/banim.h exports.
 */

#include "prelude.h"
#include "hardware.h"
#include "util.h"
#include "banim.h"
#include "banim_ekrdragon.h"
#include "efxmagic.h"

struct ProcEfxRstWIN
{
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x2C);

	/* 2C */ i16 timer;
	/* 2E */ i16 step;

	STRUCT_PAD(0x30, 0x32);

	/* 32 */ u16 diff_per_step;

	STRUCT_PAD(0x34, 0x44);

	/* 44 */ u32 duration;
	/* 48 */ u32 timer2;

	STRUCT_PAD(0x4C, 0x54);

	/* 54 */ i16 *frame_conf;
	/* 58 */ i16 **bufs;

	/* 5C */ struct Anim *anim;
};

struct ProcEfxCircleWIN
{
	PROC_HEADER;
	STRUCT_PAD(0x29, 0x2c);

	/* 2C */ i16 timer;
	/* 2E */ i16 radius_index;
	/* 30 */ i16 unk_30;
	/* 32 */ i16 offset;

	STRUCT_PAD(0x34, 0x3a);

	/* 3A */ u16 centre;

	STRUCT_PAD(0x3c, 0x44);

	/* 44 */ int duration;

	STRUCT_PAD(0x48, 0x54);

	/* 54 */ u16 *radii;
	/* 58 */ int unk_58;
	/* 5C */ struct Anim *anim;
};

struct ProcEfxMagicQuake
{
	PROC_HEADER;
	STRUCT_PAD(0x29, 0x2c);

	/* 2C */ i16 timer, duration;

	STRUCT_PAD(0x30, 0x5c);

	/* 5C */ struct Anim *anim;
	/* 60 */ ProcPtr qproc;
};

static void EfxRestRST_End(struct ProcEfx *proc);
static void EfxRestRST_Loop(struct ProcEfx *proc);
static void EfxDummyRST_End(struct ProcEfx *proc);
static void EfxDummyRST_Loop(struct ProcEfx *proc);
static void EfxRestWIN_Loop(struct ProcEfxRstWIN *proc);
static void EfxRestWINH_Dummy(struct ProcEfx *proc);
static void EfxRestWINH_Loop(struct ProcEfx *proc);
static void EfxALPHA_Loop(struct ProcEfxALPHA *proc);
static void EfxCircleWIN_Loop(struct ProcEfxCircleWIN *proc);
static void EfxMagicQUAKE_Loop(struct ProcEfxMagicQuake *proc);

static struct ProcScr CONST_DATA ProcScr_EfxRestRST[] = {
	PROC_NAME_DEBUG("efxRestRST"),
	PROC_ONEND(EfxRestRST_End),
	PROC_REPEAT(EfxRestRST_Loop),
	PROC_END,
};

ProcPtr NewEfxRestRST(struct Anim *anim, int duration, int step, int frame, int speed)
{
	struct ProcEfx *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxRestRST, PROC_TREE_3);

	proc->anim = anim;
	proc->timer = 0;
	proc->step = 0;
	proc->unk44 = duration;
	proc->unk48 = step;
	proc->frame = frame;
	proc->speed = speed;

	return proc;
}

static void EfxRestRST_End(struct ProcEfx *proc)
{
	gEfxBgSemaphore--;
}

static void EfxRestRST_Loop(struct ProcEfx *proc)
{
	u8 val1;
	u32 i;
	u16 *buf;

	if (gEkrBg1ScrollFlip == 0)
		buf = gpBg1ScrollOffsetList2;
	else
		buf = gpBg1ScrollOffsetList1;

	val1 = proc->step;
	proc->step += proc->speed;

	for (i = 0; i < 0x78; buf++, i++) {
		val1 += proc->unk48;
		*buf = (((PosArray_EfxApocalypseBGCtrl[val1] * proc->frame) << 8) >> 0x10) + gDispIo.bg_off[BG_1].x;
	}

	if (++proc->timer == proc->unk44)
		Proc_End(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxDummyRST[] = {
	PROC_NAME_DEBUG("efxDummyRST"),
	PROC_ONEND(EfxDummyRST_End),
	PROC_REPEAT(EfxDummyRST_Loop),
	PROC_END,
};

void NewDummyRST(struct Anim *anim, int duration)
{
	struct ProcEfx *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxDummyRST, PROC_TREE_3);

	proc->anim = anim;
	proc->timer = 0;
	proc->step = 0;
	proc->unk44 = duration;
}

static void EfxDummyRST_End(struct ProcEfx *proc)
{
	gEfxBgSemaphore--;
}

static void EfxDummyRST_Loop(struct ProcEfx *proc)
{
	u32 i;
	u16 *buf;

	if (gEkrBg1ScrollFlip == 0)
		buf = gpBg1ScrollOffsetList2;
	else
		buf = gpBg1ScrollOffsetList1;

	for (i = 0; i < 0x78; i++)
		buf[i] = gDispIo.bg_off[1].x;

	if (++proc->timer == proc->unk44)
		Proc_End(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxRestWIN[] = {
	PROC_NAME_DEBUG("efxRestWIN"),
	PROC_REPEAT(EfxRestWIN_Loop),
	PROC_END
};

void NewEfxRestWIN(struct Anim *anim, int duration, void *frame_conf, void *bufs)
{
	struct ProcEfxRstWIN *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxRestWIN, PROC_TREE_3);

	proc->anim = anim;
	proc->timer = 0;
	proc->step = 0;
	proc->duration = duration;
	proc->frame_conf = frame_conf;
	proc->bufs = bufs;

	if (GetAnimPosition(GetAnimAnotherSide(anim)) == POS_L)
		proc->diff_per_step = -0x48;
	else
		proc->diff_per_step = -8;

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(anim) == POS_L)
			proc->diff_per_step += 0x18;
		else
			proc->diff_per_step -= 0x18;
	}
}

static void EfxRestWIN_Loop(struct ProcEfxRstWIN *proc)
{
	u32 i;
	u16 val2;
	u16 *buf;
	i16 *buf2, *base;

	if (gEkrBg2ScrollFlip == 0)
		buf = gpBg2ScrollOffsetTable2;
	else
		buf = gpBg2ScrollOffsetTable1;

	base = proc->frame_conf;
	val2 = base[proc->step];
	buf2 = proc->bufs[val2];

	if (val2 != 0xFFFF) {
		proc->step++;
		for (i = 0; i < 0x78; buf2 = buf2 + 2, buf++, i++) {
			if (buf2[0] == 0x7FFF)
				buf[0] = 0;
			else {
				i16 tmp3 = buf2[0] + proc->diff_per_step;
				i16 tmp4 = buf2[1] + proc->diff_per_step;

				buf[0] = (tmp3 * 0x100) | tmp4;
			}
		}
	} else {
		for (i = 0; i < 0x78; i++)
			*buf++ = 0;
	}

	proc->timer++;
	if (proc->timer == (int)proc->duration) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxRestWINH[] = {
	PROC_NAME_DEBUG("efxRestWINH"),
	PROC_REPEAT(EfxRestWINH_Dummy),
	PROC_REPEAT(EfxRestWINH_Loop),
	PROC_END,
};

void NewEfxRestWINH(struct Anim *anim, int duration, i16 bg_offset, void (*hblank)(void))
{
	u32 i;
	u16 *buf;
	struct ProcEfx *proc;

	gEfxBgSemaphore++;

	buf = gpBg2ScrollOffsetTable1;
	for (i = 0; i < 0xA0; buf++, i++)
		*buf = bg_offset;

	buf = gpBg2ScrollOffsetTable2;
	for (i = 0; i < 0xA0; buf++, i++)
		*buf = bg_offset;

	buf = gpBg1ScrollOffsetList1;
	for (i = 0; i < 0xA0; buf++, i++)
		*buf = bg_offset;

	buf = gpBg1ScrollOffsetList2;
	for (i = 0; i < 0xA0; buf++, i++)
		*buf = bg_offset;

	gEkrBg2ScrollFlip = 0;
	gEkrBg1ScrollFlip = 0;

	gpBg2ScrollOffsetStart = gpBg2ScrollOffsetTable1;
	gpBg1ScrollOffsetStart = gpBg1ScrollOffsetList1;
	gpBg2ScrollOffset = gpBg2ScrollOffsetTable1;
	gpBg1ScrollOffset = gpBg1ScrollOffsetList1;

	SetOnHBlankA(hblank);
	gEfxMagicChk_N = true;
	proc = SpawnProc(ProcScr_EfxRestWINH, PROC_TREE_VSYNC);
	proc->anim = anim;
	proc->timer = 0;
	proc->unk44 = duration;
}

void NewEfxRestWINH_(struct Anim *anim, int duration, void (*hblank)(void))
{
	NewEfxRestWINH(anim, duration, 0, hblank);
}

static void EfxRestWINH_Dummy(struct ProcEfx *proc)
{
	Proc_Break(proc);
}

static void EfxRestWINH_Loop(struct ProcEfx *proc)
{
	if (gBmSt.main_loop_ended != false) {
		if (gEkrBg2ScrollFlip == 1) {
			gEkrBg2ScrollFlip = 0;
			gpBg2ScrollOffsetStart = gpBg2ScrollOffsetTable1;
		} else {
			gEkrBg2ScrollFlip = 1;
			gpBg2ScrollOffsetStart = gpBg2ScrollOffsetTable2;
		}

		if (gEkrBg1ScrollFlip == 1) {
			gEkrBg1ScrollFlip = 0;
			gpBg1ScrollOffsetStart = gpBg1ScrollOffsetList1;
		} else {
			gEkrBg1ScrollFlip = 1;
			gpBg1ScrollOffsetStart = gpBg1ScrollOffsetList2;
		}

		gpBg2ScrollOffset = gpBg2ScrollOffsetStart;
		gpBg1ScrollOffset = gpBg1ScrollOffsetStart;
	}

	if (++proc->timer == proc->unk44) {
		gEfxBgSemaphore--;
		SetOnHBlankA(NULL);
		gEfxMagicChk_N = false;
		Proc_Break(proc);
	}
}

void EfxRestWINH_DefaultHblank(void)
{
	if (!(REG_DISPSTAT & DISPSTAT_VBLANK)) {
		REG_WIN0H = *gpBg2ScrollOffset++; // ?
		REG_BG1HOFS = *gpBg1ScrollOffset++;
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxALPHA[] = {
	PROC_NAME_DEBUG("efxALPHA"),
	PROC_REPEAT(EfxALPHA_Loop),
	PROC_END,
};

void NewEfxALPHA(struct Anim *anim, int delay, int duration2, int lo, int hi, int type)
{
	struct ProcEfxALPHA *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxALPHA, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->delay = delay;
	proc->duration_total = delay + duration2;
	proc->lo = lo;
	proc->hi = hi;
	proc->type = type;
}

static void EfxALPHA_Loop(struct ProcEfxALPHA *proc)
{
	int bldA, bldB;

	proc->timer++;
	if (proc->timer < proc->delay)
		return;

	bldA = Interpolate(
		INTERPOLATE_LINEAR,
		proc->lo,
		proc->hi,
		proc->timer - proc->delay,
		proc->duration_total - proc->delay);

	switch (proc->type) {
	case 0:
		SetBlendAlpha(bldA, 16);
		break;

	case 1:
		SetBlendBrighten(bldA);
		break;

	case 2:
		bldB = Interpolate(
			INTERPOLATE_LINEAR,
			8, 16,
			proc->timer - proc->delay,
			proc->duration_total - proc->delay);

		SetBlendAlpha(bldA, bldB);
		break;
	}

	if (proc->timer >= proc->duration_total) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxCircleWIN[] = {
	PROC_NAME_DEBUG("efxCircleWIN"),
	PROC_REPEAT(EfxCircleWIN_Loop),
	PROC_END,
};

void NewEfxCircleWIN(struct Anim *anim, int duration, u16 *radii, u16 offset, u16 centre)
{
	struct ProcEfxCircleWIN *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxCircleWIN, PROC_TREE_3);

	proc->anim = anim;

	proc->timer = 0;
	proc->radius_index = 0;

	proc->duration = duration;
	proc->radii = radii;

	GetAnimAnotherSide(anim);

	proc->offset = offset;
	proc->centre = centre;

	return;
}

static void EfxCircleWIN_Loop(struct ProcEfxCircleWIN *proc)
{
	u16 *radii;
	struct Vec2i *vec;
	i16 a, b;
	i16 x, y;
	u16 var;
	int i;

	u16 *buf = (gEkrBg2ScrollFlip == 0)
			   ? gpBg2ScrollOffsetTable2
			   : gpBg2ScrollOffsetTable1;

	radii = proc->radii;
	var = radii[proc->radius_index];

	vec = BuildCircleLut(var);

	if (radii[proc->radius_index + 1] != 0xFFFF)
		proc->radius_index++;

	a = proc->centre - var;
	if (a < 0)
		a = 0;

	b = var + proc->centre;
	if (b > DISPLAY_HEIGHT)
		b = DISPLAY_HEIGHT;

	for (i = 0; i < DISPLAY_HEIGHT; buf++, i++) {
		if ((a > i) || (b < i)) {
			*buf = 0;
			continue;
		}

		x = vec->x + proc->offset;
		if (x < 0)
			x = 0;

		y = vec->y + proc->offset;
		if (y > DISPLAY_WIDTH)
			y = DISPLAY_WIDTH;

		*buf = y | (x << 8);
		vec++;
	}

	proc->timer++;

	if (proc->timer == proc->duration) {
		gEfxBgSemaphore--;
		SetBlendNone();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxMagicQUAKE[] = {
	PROC_NAME_DEBUG("efxMagicQUAKE"),
	PROC_REPEAT(EfxMagicQUAKE_Loop),
	PROC_END,
};

void NewEfxMagicQUAKE(struct Anim *anim, int duration)
{
	struct ProcEfxMagicQuake *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxMagicQUAKE, PROC_TREE_3);
	proc->anim = anim;
	proc->qproc = NewEfxQuakePure(6, 0);
	proc->timer = 0;
	proc->duration = duration;
}

static void EfxMagicQUAKE_Loop(struct ProcEfxMagicQuake *proc)
{
	i16 x1, y1, x2, y2;

	SetBgOffset(BG_2, gEkrBg2QuakeVec.x, gEkrBg2QuakeVec.y);
	SetBgOffset(BG_0, gEkrBg2QuakeVec.x + gEkrBg0QuakeVec.x, gEkrBg2QuakeVec.y + gEkrBg0QuakeVec.y);

	EkrGauge_SetPositionBattle(-(gEkrBg2QuakeVec.x + gEkrBg0QuakeVec.x), -(gEkrBg2QuakeVec.y + gEkrBg0QuakeVec.y));
	EkrDispUP_SetPositionSync(-(gEkrBg2QuakeVec.x + gEkrBg0QuakeVec.x), -(gEkrBg2QuakeVec.y + gEkrBg0QuakeVec.y));

	if (GetEkrDragonStateType() != 0)
		SetBgOffset(BG_3, gEkrBg2QuakeVec.x, gEkrBg2QuakeVec.y + 0x10);

	if (GetEkrDragonStateType() != 0) {
		x1 = (gEkrXPosReal[0] - gEkrBg2QuakeVec.x) - gEkrBgPosition;
		y1 = (gEkrYPosReal[0] - gEkrBg2QuakeVec.y);
	} else {
		x1 = (gEkrXPosReal[0] + gEkrBg2QuakeVec.x) - gEkrBgPosition;
		y1 = (gEkrYPosReal[0] - gEkrBg2QuakeVec.y);
	}

	x2 = ((gEkrXPosReal[1] + gEkrBg2QuakeVec.x) - gEkrBgPosition);
	y2 = (gEkrYPosReal[1] - gEkrBg2QuakeVec.y);

	SetEkrFrontAnimPostion(POS_L, x1, y1);
	SetEkrFrontAnimPostion(POS_R, x2, y2);

	proc->timer++;
	if (proc->timer > proc->duration) {
		gEfxBgSemaphore--;

		SetBgOffset(BG_2, 0, 0);
		SetBgOffset(BG_0, gEkrBg0QuakeVec.x, gEkrBg0QuakeVec.y);

		EkrGauge_SetPositionBattle(-gEkrBg0QuakeVec.x, -gEkrBg0QuakeVec.y);
		EkrDispUP_SetPositionSync(-gEkrBg0QuakeVec.x, -gEkrBg0QuakeVec.y);

		if (GetEkrDragonStateType() != 0)
			SetBgOffset(BG_3, 0, 0x10);

		x1 = (gEkrXPosReal[0] - gEkrBgPosition);
		y1 = gEkrYPosReal[0];

		x2 = (gEkrXPosReal[1] - gEkrBgPosition);
		y2 = gEkrYPosReal[1];

		SetEkrFrontAnimPostion(0, x1, y1);
		SetEkrFrontAnimPostion(1, x2, y2);

		Proc_End(proc->qproc);
		Proc_Break(proc);
	}
}

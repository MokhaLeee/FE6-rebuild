#include "prelude.h"
#include "proc.h"
#include "oam.h"
#include "sprite.h"
#include "klib.h"
#include "prepscreen.h"

static u16 CONST_DATA Sprite_MenuScrollContainer8[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x1),
};

static u16 CONST_DATA Sprite_MenuScrollContainer16[] = {
	1,
	OAM0_SHAPE_8x16, OAM1_SIZE_8x16, OAM2_CHR(0x1),
};

static u16 CONST_DATA Sprite_MenuScrollContainer32[] = {
	1,
	OAM0_SHAPE_8x32, OAM1_SIZE_8x32, OAM2_CHR(0x1),
};

static u16 CONST_DATA Sprite_MenuScroll_TopDecal[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x15),
};

static u16 CONST_DATA Sprite_MenuScroll_BottomDecal[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x16),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentEmpty[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x14),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentA[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0xC),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentB[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0xD),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentC[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0xE),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentD[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0xF),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentE[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x10),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentF[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x11),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentG[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x12),
};

static u16 CONST_DATA Sprite_MenuScrollSegmentH[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x13),
};

static u16 CONST_DATA Sprite_MenuScrollSegment16[] = {
	1,
	OAM0_SHAPE_8x16, OAM1_SIZE_8x16, 0,
};

static u16 CONST_DATA Sprite_MenuScrollSegment32[] = {
	1,
	OAM0_SHAPE_8x32, OAM1_SIZE_8x32, 0,
};

static u16 *CONST_DATA MenuScrollBarSegmentSprites[] = {
	Sprite_MenuScrollSegmentEmpty,
	Sprite_MenuScrollSegmentA,
	Sprite_MenuScrollSegmentB,
	Sprite_MenuScrollSegmentC,
	Sprite_MenuScrollSegmentD,
	Sprite_MenuScrollSegmentE,
	Sprite_MenuScrollSegmentF,
	Sprite_MenuScrollSegmentG,
	Sprite_MenuScrollSegmentH,
	Sprite_MenuScrollSegment16,
	Sprite_MenuScrollSegment32
};

static u16 CONST_DATA Sprite_MenuScrollArrowA[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x17),
};

static u16 CONST_DATA Sprite_MenuScrollArrowB[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x18),
};

static u16 CONST_DATA Sprite_MenuScrollArrowC[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x19),
};

static u16 CONST_DATA Sprite_MenuScrollArrowD[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x1A),
};

static u16 CONST_DATA Sprite_MenuScrollArrowE[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x1B),
};

static u16 CONST_DATA Sprite_MenuScrollArrowF[] = {
	1,
	OAM0_SHAPE_8x8, OAM1_SIZE_8x8, OAM2_CHR(0x1C),
};

static u16 *CONST_DATA MenuScrollArrowSprites[] = {
	Sprite_MenuScrollArrowA,
	Sprite_MenuScrollArrowB,
	Sprite_MenuScrollArrowC,
	Sprite_MenuScrollArrowD,
	Sprite_MenuScrollArrowE,
	Sprite_MenuScrollArrowF
};


static void MenuScroll_Init(struct MenuScrollBarProc *proc);
static void MenuScroll_Loop(struct MenuScrollBarProc *proc);

static struct ProcScr CONST_DATA ProcScr_MenuScrollBar[] = {
	PROC_NAME_DEBUG("menu_scroll"),
	PROC_CALL(MenuScroll_Init),
	PROC_REPEAT(MenuScroll_Loop),
	PROC_END,
};

static void MenuScroll_Init(struct MenuScrollBarProc * proc)
{
	proc->x = 0;
	proc->y = 0;
	proc->num_segments = 0;

	proc->current_segment = 0;
	proc->num_total_rows = proc->current_segment;
	proc->num_visible_rows = 0;
	proc->prev_segment = proc->current_segment;
	proc->oam2_chr = OBCHR_PREPMENU_390;
	proc->oam2_pal = OAM2_PAL(OBPAL_PREPMENU_1);
	proc->top_arrow_frame = 0;
	proc->bottom_arrow_frame = 0;
}

static void MenuScroll_Loop(struct MenuScrollBarProc *proc)
{
	u8 i, j, k;

	if (proc->num_total_rows <= proc->num_visible_rows)
		return;

	for (i = 0; i < proc->num_segments / 4; i++)
		PutSpriteExt(4, proc->x, proc->y + i * 32,
			Sprite_MenuScrollContainer32, proc->oam2_chr + proc->oam2_pal);

	for (j = 0; j < (proc->num_segments - i * 4) >> 1; j++)
		PutSpriteExt(4, proc->x, proc->y + j * 16 + i * 32,
			Sprite_MenuScrollContainer16, proc->oam2_chr + proc->oam2_pal);

	for (k = 0; k < proc->num_segments - (i * 4 + j * 2); k++)
		PutSpriteExt(4, proc->x, proc->y + k * 8 + j * 16 + i * 32,
			Sprite_MenuScrollContainer8, proc->oam2_chr + proc->oam2_pal);

	if (i + j + k > 0) {
		u32 len = proc->num_segments << 19;
		u16 cur = proc->current_segment;
		u16 total = proc->num_total_rows;
		u8 visible = proc->num_visible_rows;

		if (total > visible) {
			u32 unit = k_udiv(len, total);
			u32 bar = k_udiv(len * visible, total);
			u32 n32;

			if (cur != 0)
				PutSpriteExt(4, (proc->x + 1) | OAM1_VFLIP, proc->y - 8,
					MenuScrollArrowSprites[proc->top_arrow_frame >> 3], proc->oam2_chr + proc->oam2_pal);

			for (n32 = 0; n32 < bar >> 21; n32++)
				PutSpriteExt(4, proc->x, proc->y + (unit * cur >> 20) + n32 * 32,
					MenuScrollBarSegmentSprites[MENUSCROLL_SEGMENT_FULL32], proc->oam2_chr + proc->oam2_pal);

			for (j = 0; j < ((bar >> 16) - n32 * 32) >> 4; j++)
				PutSpriteExt(4, proc->x, proc->y + (unit * cur >> 20) + n32 * 32 + j * 16,
					MenuScrollBarSegmentSprites[MENUSCROLL_SEGMENT_FULL16], proc->oam2_chr + proc->oam2_pal);

			for (k = 0; k < ((bar >> 16) - n32 * 32 - j * 16) >> 3; k++)
				PutSpriteExt(4, proc->x, proc->y + (unit * cur >> 20) + n32 * 32 + j * 16 + k * 8,
					MenuScrollBarSegmentSprites[MENUSCROLL_SEGMENT_FULL], proc->oam2_chr + proc->oam2_pal);

			if ((proc->current_segment >> 4) + proc->num_visible_rows == proc->num_total_rows) {
				PutSpriteExt(4, proc->x, proc->y + (unit * cur >> 20) + (n32 * 32 + j * 16 + k * 8),
					MenuScrollBarSegmentSprites[proc->num_segments * 8 - ((unit * cur >> 20) + (n32 * 32 + j * 16 + k * 8))],
					proc->oam2_chr + proc->oam2_pal);
			} else {
				PutSpriteExt(4, proc->x, proc->y + (unit * cur >> 20) + (n32 * 32 + j * 16 + k * 8),
					MenuScrollBarSegmentSprites[(bar >> 16) & 7], proc->oam2_chr + proc->oam2_pal);

				PutSpriteExt(4, proc->x + 1, proc->y + proc->num_segments * 8 + 1,
					MenuScrollArrowSprites[proc->bottom_arrow_frame >> 3], proc->oam2_chr + proc->oam2_pal);
			}
		}

		PutSpriteExt(4, proc->x, proc->y - 8, Sprite_MenuScroll_TopDecal, proc->oam2_chr + proc->oam2_pal);
		PutSpriteExt(4, proc->x, proc->y + proc->num_segments * 8, Sprite_MenuScroll_BottomDecal, proc->oam2_chr + proc->oam2_pal);
	}

	if (proc->prev_segment != proc->current_segment) {
		if (proc->prev_segment > proc->current_segment)
			proc->top_arrow_frame++;

		if (proc->prev_segment < proc->current_segment)
			proc->bottom_arrow_frame++;

		proc->prev_segment = proc->current_segment;
	}

	proc->top_arrow_frame++;
	proc->bottom_arrow_frame++;

	if ((proc->top_arrow_frame >> 3) >= MENUSCROLL_ARROW_FRAME_COUNT)
		proc->top_arrow_frame = 0;

	if ((proc->bottom_arrow_frame >> 3) >= MENUSCROLL_ARROW_FRAME_COUNT)
		proc->bottom_arrow_frame = 0;
}

ProcPtr StartMenuScrollBar(ProcPtr parent)
{
	return SpawnProc(ProcScr_MenuScrollBar, parent);
}

void SetPrepMenuScrollBarBaseInfo(struct MenuScrollBarProc *proc, int x, int y,
	int num_segments, int current_segment, int num_total_rows, int num_visible_rows)
{
	proc->x = x;
	proc->y = y;
	proc->num_segments = num_segments;

	proc->current_segment = current_segment;
	proc->num_total_rows = num_total_rows;
	proc->num_visible_rows = num_visible_rows;
}

void SetPrepMenuScrollBarOam2Info(struct MenuScrollBarProc *proc, int chr, u8 pal)
{
	if (chr < 0)
		chr += 0x1F;

	proc->oam2_chr = chr >> 5;
	proc->oam2_pal = pal << 12;
}


#include "prelude.h"
#include "proc.h"
#include "oam.h"
#include "msg.h"
#include "text.h"
#include "sprite.h"
#include "unit.h"
#include "item.h"
#include "arena.h"
#include "helpbox.h"
#include "supply.h"
#include "constants/msg.h"

#include "prepscreen.h"

u8 GetTotalSupplyItemCount(void)
{
	u8 i, ret = 0;
	const u16 *supply = GetSupplyItems();

	for (i = 0; i < SUPPLY_ITEM_COUNT; i++) {
		if (supply[i] != 0)
			ret++;
		else
			break;
	}
	return ret;
}

static void PrepHbKeyListener_Loop(ProcPtr proc);

static struct ProcScr CONST_DATA ProcScr_PrepErrorHelpboxLister[] = {
	PROC_SLEEP(1),
	PROC_REPEAT(PrepHbKeyListener_Loop),
	PROC_END,
};

static void PrepHbKeyListener_Loop(ProcPtr proc)
{
	if (gKeySt->pressed & (KEY_BUTTON_A | KEY_BUTTON_B | KEY_DPAD_ANY)) {
		CloseHelpBox();
		Proc_Break(proc);
	}
}

ProcPtr StartPrepErrorHelpbox(int x, int y, int msg, ProcPtr parent)
{
	StartHelpBox(x, y, msg);

	return SpawnProcLocking(ProcScr_PrepErrorHelpboxLister, parent);
}

EWRAM_OVERLAY(0) u16 gPrepUiPal[0x3E];

void SetupPrepUiPalette(void)
{
	int i = 0;
	struct PlaySt *play_st = &gPlaySt;

	for (; i < 0x10; i++)
		gPrepUiPal[i] = gUnk_Ui_Pal_08321F24[play_st->config_window_theme * 0x10 + i];
}

static struct ProcScr CONST_DATA ProcScr_PrepDescText[];

ProcPtr StartPrepDescText(ProcPtr parent)
{
	return SpawnProc(ProcScr_PrepDescText, parent);
}

/*
 * The top bar mode label (SKILL EDIT).  It is a sprite text on its own, so
 * writing a page description never overwrites it, and it lives in static
 * storage instead of the proc: proc chunks are 0x6C bytes and a second
 * font/text pair would not fit in ProcPrepDescText.
 */
static struct {
	u16 *vram;
	struct Font font;
	struct Text text;
	int oam2;
} sPrepTitleText;

static void PrepTitleText_Init(fu16 obpal)
{
	sPrepTitleText.vram = OBJ_VRAM0 + 0x6800;

	InitSpriteTextFont(&sPrepTitleText.font, (void *)sPrepTitleText.vram, obpal);
	ApplyPalette(Pal_Text + 0x10, obpal);
	InitSpriteText(&sPrepTitleText.text);
	SetTextFont(NULL);
	sPrepTitleText.oam2 = (((u32)sPrepTitleText.vram & 0xFFFF) >> 5) + OAM2_PAL(obpal);

	PrepTitleText_SetString(JTEXT("SKILL EDIT"));
}

void PrepDescText_Init(struct ProcPrepDescText *proc, int unused_1, fu16 obpal)
{
	proc->vram = OBJ_VRAM0 + 0x6000;

	obpal = (obpal & 0xF) + 0x10;

	InitSpriteTextFont(&proc->font, (void *)proc->vram, (obpal));
	ApplyPalette(Pal_Text + 0x10, (obpal));
	InitSpriteText(&proc->text);
	SetTextFont(NULL);
	proc->oam2 = (((u32)proc->vram & 0xFFFF) >> 5) + OAM2_PAL(obpal);

	/* the top bar label gets its own sprite text so a page description never
	 * overwrites it */
	PrepTitleText_Init(obpal);
}

/* one title description per slot of enum prep_menu_desc_slot; menu pages point
 * into this table with their desc_base */
static int CONST_DATA Msg_PrepMenuDesc[PREP_MENU_DESC_COUNT] = {
	MSG_6BB, // ２人のユニットを選んでアイテムを交換します
	MSG_6BD, // いらなくなったアイテムを捨てます
	MSG_6BE, // 輸送隊が管理しているアイテムとのやりとりができます
	MSG_6BF, // 全員の持っているアイテムを見ることができます
	MSG_6C0, // 武器屋でアイテムの売買ができます
	MSG_6BC, // アイテムを交換する相手を選んでください
};

void PrepDescText_SetString(struct ProcPrepDescText *proc, int slot)
{
	SetTextFont(&proc->font);
	SpriteText_DrawBackgroundExt(&proc->text, 0);
	SetTextFontGlyphs(TEXT_GLYPHS_TALK);
	Text_SetColor(&proc->text, TEXT_COLOR_SYSTEM_WHITE);
	Text_SetCursor(&proc->text, 0);
	Text_DrawString(&proc->text, DecodeMsg(Msg_PrepMenuDesc[slot]));
	SetTextFont(NULL);
}

/*
 * The one-line mode label in the top bar.  It has its own text buffer, so
 * switching pages never has to re-render it.
 */
void PrepTitleText_SetString(char const *str)
{
	SetTextFont(&sPrepTitleText.font);
	SpriteText_DrawBackgroundExt(&sPrepTitleText.text, 0);
	SetTextFontGlyphs(TEXT_GLYPHS_TALK);
	Text_SetColor(&sPrepTitleText.text, TEXT_COLOR_SYSTEM_WHITE);
	Text_SetCursor(&sPrepTitleText.text, 0);
	Text_DrawString(&sPrepTitleText.text, str);
	SetTextFont(NULL);
}

static u16 CONST_DATA Sprite_PrepDescText[] = {
	1,
	OAM0_SHAPE_32x16 + OAM0_AFFINE_ENABLE, OAM1_SIZE_32x16 + OAM1_AFFINE_ID(1), OAM2_LAYER(3),
};

void PrepDescText_Put(struct ProcPrepDescText *proc, int x, int y, u32 scale)
{
	int _y = y;
	u16 _scale;
	struct ProcPrepDescText *_proc;

	scale <<= 16;
	scale >>= 16;
	_scale = scale;
	_proc = proc;

	if (scale >= 0x10) {
		int i;
		int tmp;

		y += 8;
		tmp = scale;
		_y = y - (tmp /= 32);

		SetObjAffineAuto(1, 0, 0x100, _scale);

		for (i = 0; i < 8; i++)
			PutSpriteExt(0xC, OAM1_X(x + i * 0x20), OAM1_X(_y) /* bug? */, Sprite_PrepDescText, _proc->oam2 + i * 4);
	}
}

/*
 * The title mode label is a fixed-size version of the description text: no
 * scaling, drawn at the caller's x/y every frame.
 */
void PrepTitleText_Put(int x, int y)
{
	int i;

	SetObjAffineAuto(1, 0, 0x100, 0x100);

	for (i = 0; i < 8; i++)
		PutSpriteExt(0xC, OAM1_X(x + i * 0x20), OAM1_X(y), Sprite_PrepDescText, sPrepTitleText.oam2 + i * 4);
}

static struct ProcScr CONST_DATA ProcScr_PrepDescText[] = {
	PROC_SLEEP(0),
	PROC_BLOCK,
	PROC_END
};

void PrepPutText(struct Text *text, u16 *tm, int color, int x, const char *str)
{
	ClearText(text);
	Text_SetColor(text, color);
	Text_SetCursor(text, x);
	Text_DrawString(text, str);
	PutText(text, tm);
}

void PrepItemList_ClampCursor(u8 *a, u16 *b)
{
	if (gPrepItemList.page_rows == 0) {
		*a = 0;
		*b = 0;
		return;
	}

	if (gPrepItemList.page_rows < 8) {
		if (*a >= gPrepItemList.page_rows)
			*a = gPrepItemList.page_rows - 1;

		*b = 0;
	} else {
		int unk = (*b >> 4) + 7;

		if (unk < gPrepItemList.page_rows) {
			if (*a != 6)
				return;

			*a = 5;
			return;
		}

		if (unk <= gPrepItemList.page_rows)
			return;

		*b = (gPrepItemList.page_rows - 7) * 16;
	}
}

#include "prelude.h"

#include "hardware.h"
#include "text.h"
#include "msg.h"
#include "icon.h"
#include "unit.h"
#include "oam.h"
#include "sprite.h"
#include "util.h"
#include "prepscreen.h"
#include "skill-sys.h"

#include "constants/msg.h"
#include "constants/videoalloc_global.h"

/*
 * The skill page (PREP_MENU_PAGE_SKILL) left panel.
 *
 * The panel normally lists the picked unit's items.  While the main menu cursor
 * sits on the skill entry -- the top bar reads SKILL EDIT -- it lists the
 * unit's skills as an icon grid instead, the way the FE8 cskillsys prep skill
 * screen replaces the item list with skill icons.
 *
 * The icons are drawn on OAM, not the BG tilemap: BG tiles are 8x8 pixels and
 * the tilemap has no sub-tile position, so a 2px nudge would be impossible.
 * PrepSkill_DrawLeftPanel() copies the 16x16 sheets into OBJ VRAM and
 * PrepSkill_PutIconSprites() submits one 16x16 sprite per icon every frame.
 */

/* one 16x16 4bpp sprite; the tile comes from the oam2 argument */
static u16 CONST_DATA Sprite_SkillIcon[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, 0,
};

/* the panel shows one text on its own; the item list's text pool is not ours */
static EWRAM_OVERLAY(0) struct Text sPrepSkillText;

void PrepSkill_InitTexts(void)
{
	InitTextDb(&sPrepSkillText, 7);
}

bool PrepSkill_ShowsLeftPanel(struct PrepMenuProc *proc)
{
	/* the skill grid replaces the item list, so it only exists while the
	 * left panel (the folded-in unit list) is actually shown.  Without the
	 * flag the icons would also be submitted on the main menu, on top of
	 * the menu entries. */
	return proc->unit_list_shown != FALSE &&
	       GetPrepScreenMenuCurrentItemIndex(proc) == PREPMENUITEM_SKILL;
}

/*
 * Copy the picked unit's skill sheets into OBJ VRAM.  Icons are packed one per
 * 2x2 tile block, two tiles per row: under 2D OBJ mapping icon n lands on
 * 0x180+2n / 0x181+2n (upper row) and 0x1A0+2n / 0x1A1+2n (lower row), so the
 * block covers sixteen of them and a seventeenth wraps back onto the first.
 */
void PrepSkill_DrawLeftPanel(struct PrepMenuProc *proc)
{
	struct SkillList *list = GetSkillList(gPrepUnitList[proc->unit_index]);
	u8 *vram = OBJ_VRAM0 + OBCHR_PREPMENU_SKILL * CHR_SIZE;
	int count = list->amt;
	int x, y;

	ClearText(&sPrepSkillText);

	if (count == 0) {
		PutDrawText(&sPrepSkillText,
			gBg0Tm + TM_OFFSET(PREP_SKILL_ICON_X / 8 + 1, PREP_SKILL_ICON_Y / 8),
			TEXT_COLOR_SYSTEM_GRAY, 0, 0, DecodeMsg(MSG_PREP_MENU_NO_SKILL));
		return;
	}

	for (y = 0; y < PREP_SKILL_ICON_ROWS; y++) {
		for (x = 0; x < PREP_SKILL_ICON_COLS; x++) {
			int off = x + y * PREP_SKILL_ICON_COLS;

			if (off >= count)
				return;

			Copy2dChr(GetIconGfx(SKILL_ICON(list->sid[off])),
				  vram + 0x40 * off, 2, 2);
		}
	}
}

/* one 16x16 sprite per icon, redrawn every frame like the other prep sprites */
void PrepSkill_PutIconSprites(struct PrepMenuProc *proc)
{
	struct SkillList *list;
	int count;
	int x, y;

	if (!PrepSkill_ShowsLeftPanel(proc))
		return;

	/* the help box owns OBJ VRAM while it is open */
	if (proc->help_open != FALSE)
		return;

	list = GetSkillList(gPrepUnitList[proc->unit_index]);
	count = list->amt;

	for (y = 0; y < PREP_SKILL_ICON_ROWS; y++) {
		for (x = 0; x < PREP_SKILL_ICON_COLS; x++) {
			int off = x + y * PREP_SKILL_ICON_COLS;

			if (off >= count)
				return;

			PutSprite(0xD,
				PREP_SKILL_ICON_X + x * PREP_SKILL_ICON_STEP,
				PREP_SKILL_ICON_Y + y * PREP_SKILL_ICON_STEP,
				Sprite_SkillIcon,
				OAM2_CHR(OBCHR_PREPMENU_SKILL + off * 2) +
				OAM2_PAL(OBPAL_PREPMENU_SKILL) +
				OAM2_LAYER(1));
		}
	}
}

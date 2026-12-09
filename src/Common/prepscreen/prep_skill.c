#include "prelude.h"

#include "hardware.h"
#include "text.h"
#include "msg.h"
#include "icon.h"
#include "unit.h"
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
 * screen replaces the item list with skill icons.  The panel is already cleared
 * and framed by PrepUnit_DrawLeftPanel(); this file only fills it, so the item
 * page keeps its own drawing untouched.
 */

/* the panel shows one text on its own; the item list's text pool is not ours */
static EWRAM_OVERLAY(0) struct Text sPrepSkillText;

void PrepSkill_InitTexts(void)
{
	InitTextDb(&sPrepSkillText, 7);
}

bool PrepSkill_ShowsLeftPanel(struct PrepMenuProc *proc)
{
	return GetPrepScreenMenuCurrentItemIndex(proc) == PREPMENUITEM_SKILL;
}

/* 16x16 icons (2x2 tiles) laid out from the panel's first content cell */
void PrepSkill_DrawLeftPanel(struct PrepMenuProc *proc)
{
	struct Unit *unit = gPrepUnitList[proc->unit_index];
	struct SkillList *list = GetSkillList(unit);
	int x, y;

	if (list->amt == 0) {
		ClearText(&sPrepSkillText);
		PutDrawText(&sPrepSkillText,
			gBg0Tm + TM_OFFSET(PREP_SKILL_ICON_X + 1, PREP_SKILL_ICON_Y),
			TEXT_COLOR_SYSTEM_GRAY, 0, 0, DecodeMsg(MSG_PREP_MENU_NO_SKILL));
		return;
	}

	for (y = 0; y < PREP_SKILL_ICON_ROWS; y++) {
		for (x = 0; x < PREP_SKILL_ICON_COLS; x++) {
			int i = x + y * PREP_SKILL_ICON_COLS;

			if (i >= list->amt)
				return;

			PutIcon(gBg0Tm + TM_OFFSET(PREP_SKILL_ICON_X + x * 2,
						 PREP_SKILL_ICON_Y + y * 2),
				SKILL_ICON(list->sid[i]), TILEREF(0, BGPAL_ICONS));
		}
	}
}

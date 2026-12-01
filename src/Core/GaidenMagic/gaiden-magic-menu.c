#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "menu.h"
#include "text.h"
#include "icon.h"
#include "hardware.h"
#include "ui.h"
#include "bm.h"
#include "map.h"
#include "mapwork.h"
#include "playerphase.h"
#include "targetlist.h"
#include "mapselect.h"
#include "helpbox.h"
#include "battlepreview.h"
#include "action.h"
#include "bmfx.h"
#include "face.h"

#include "mapmenu.h"
#include "menuinfo.h"

#include "gaiden-magic.h"
#include "gaiden-magic-menu.h"

#include "constants/videoalloc_global.h"
#include "constants/icons.h"
#include "constants/msg.h"

static fu8 UnitGaidenBMagMenu_Entry_Available(struct MenuEntInfo const *info, int id);
static u32 UnitGaidenBMagMenu_Entry_Display(struct MenuProc *menu, struct MenuEntProc *ent);
static fu8 UnitGaidenBMagMenu_Entry_Select(struct MenuProc *menu, struct MenuEntProc *ent);
static fu8 UnitGaidenBMagMenu_Entry_SwitchIn(struct MenuProc *menu, struct MenuEntProc *ent);
static fu8 UnitGaidenBMagMenu_Entry_SwitchOut(struct MenuProc *menu, struct MenuEntProc *ent);

/*
 * The gaiden list already holds weapons only (is_bmag() in gaiden-magic.c),
 * and CONFIG_GAIDEN_MAGIC_MUST_BE_MAGIC decides whether that narrows to the
 * magic ones.  The menu must not filter again: doing so would hide a list
 * the config allows, and the player would see an empty command.
 */
static u32 gaiden_black_magic_reach(struct Unit *unit)
{
	struct GaidenMagicList *list = GetGaidenMagicList(unit);
	u32 mask = 0;
	int i, item;

	for (i = 0; i < list->bmag_cnt; i++) {
		item = list->bmags[i];

		if (!CanUnitUseGaidenMagicNow(unit, item))
			continue;

		mask |= GetUnitWeaponReach(unit, ITEMSLOT_GAIDEN_BMAG1 + i);
	}

	return mask;
}

static fu8 MenuHelpBoxActiveUnitGaidenBMag(struct MenuProc *menu, struct MenuEntProc *ent)
{
	int item = GetGaidenMagicItem(gActiveUnit, ITEMSLOT_GAIDEN_BMAG1 + ent->id);

	StartItemHelpBox(ent->x * 8, ent->y * 8, item);

	return 0;
}

/*
 * Seven identical rows: the entry id is the B.Mag list index, and the
 * availability callback hides the slots the unit has not unlocked.
 */
static struct MenuEntInfo CONST_DATA sGaidenBMagMenuEntries[] =
{
	{ .label = "", .available = UnitGaidenBMagMenu_Entry_Available, .display = UnitGaidenBMagMenu_Entry_Display, .on_select = UnitGaidenBMagMenu_Entry_Select, .on_switch_in = UnitGaidenBMagMenu_Entry_SwitchIn, .on_switch_out = UnitGaidenBMagMenu_Entry_SwitchOut },
	{ .label = "", .available = UnitGaidenBMagMenu_Entry_Available, .display = UnitGaidenBMagMenu_Entry_Display, .on_select = UnitGaidenBMagMenu_Entry_Select, .on_switch_in = UnitGaidenBMagMenu_Entry_SwitchIn, .on_switch_out = UnitGaidenBMagMenu_Entry_SwitchOut },
	{ .label = "", .available = UnitGaidenBMagMenu_Entry_Available, .display = UnitGaidenBMagMenu_Entry_Display, .on_select = UnitGaidenBMagMenu_Entry_Select, .on_switch_in = UnitGaidenBMagMenu_Entry_SwitchIn, .on_switch_out = UnitGaidenBMagMenu_Entry_SwitchOut },
	{ .label = "", .available = UnitGaidenBMagMenu_Entry_Available, .display = UnitGaidenBMagMenu_Entry_Display, .on_select = UnitGaidenBMagMenu_Entry_Select, .on_switch_in = UnitGaidenBMagMenu_Entry_SwitchIn, .on_switch_out = UnitGaidenBMagMenu_Entry_SwitchOut },
	{ .label = "", .available = UnitGaidenBMagMenu_Entry_Available, .display = UnitGaidenBMagMenu_Entry_Display, .on_select = UnitGaidenBMagMenu_Entry_Select, .on_switch_in = UnitGaidenBMagMenu_Entry_SwitchIn, .on_switch_out = UnitGaidenBMagMenu_Entry_SwitchOut },
	{ .label = "", .available = UnitGaidenBMagMenu_Entry_Available, .display = UnitGaidenBMagMenu_Entry_Display, .on_select = UnitGaidenBMagMenu_Entry_Select, .on_switch_in = UnitGaidenBMagMenu_Entry_SwitchIn, .on_switch_out = UnitGaidenBMagMenu_Entry_SwitchOut },
	{ .label = "", .available = UnitGaidenBMagMenu_Entry_Available, .display = UnitGaidenBMagMenu_Entry_Display, .on_select = UnitGaidenBMagMenu_Entry_Select, .on_switch_in = UnitGaidenBMagMenu_Entry_SwitchIn, .on_switch_out = UnitGaidenBMagMenu_Entry_SwitchOut },

	{ 0 }, // end
};

static struct MenuInfo CONST_DATA sGaidenBMagMenuInfo =
{
	.rect = { 1, 1, 14, 0 },
	.entries = sGaidenBMagMenuEntries,
	.on_b_press = MenuActionReturnToUnitActionMenu,
	.on_r_press = MenuActionHelpBox,
	.on_help_box = MenuHelpBoxActiveUnitGaidenBMag,
};

fu8 UnitActionMenu_GaidenBMag_Available(struct MenuEntInfo const *info, int id)
{
	struct GaidenMagicList *list = GetGaidenMagicList(gActiveUnit);
	int i, item;

	if (gActiveUnit->flags & UNIT_FLAG_HAD_ACTION)
		return MENU_ENTRY_HIDDEN;

	for (i = 0; i < list->bmag_cnt; i++) {
		item = list->bmags[i];

		if (!CanUnitUseGaidenMagicNow(gActiveUnit, item))
			continue;

		ListAttackTargetsForWeapon(gActiveUnit, item);

		if (CountTargets() != 0)
			return MENU_ENTRY_ENABLED;
	}

	return MENU_ENTRY_HIDDEN;
}

fu8 UnitActionMenu_GaidenBMag_Select(struct MenuProc *menu, struct MenuEntProc *ent)
{
	ProcPtr proc;

	ClearIcons();
	ApplyIconPalettes(BGPAL_ICONS);

	proc = StartMenu(&sGaidenBMagMenuInfo);

	StartFace(0, GetUnitFid(gActiveUnit), 176, 12, FACE_DISP_KIND(FACE_96x80));
	StartEquipInfoWindow(proc, gActiveUnit, 15, 11);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A | MENU_ACTION_CLEAR;
}

fu8 UnitActionMenu_GaidenBMag_SwitchIn(struct MenuProc *menu, struct MenuEntProc *ent)
{
	MapFill(gMapMovement, -1);
	MapFill(gMapRange, 0);

	BuildUnitStandingRangeForReach(gActiveUnit, gaiden_black_magic_reach(gActiveUnit));
	StartLimitView(LIMITVIEW_MMAP_BLUE | LIMITVIEW_RMAP_RED);

	return 0;
}

fu8 UnitActionMenu_GaidenBMag_SwitchOut(struct MenuProc *menu, struct MenuEntProc *ent)
{
	EndLimitView();

	return 0;
}

static fu8 UnitGaidenBMagMenu_Entry_Available(struct MenuEntInfo const *info, int id)
{
	struct GaidenMagicList *list = GetGaidenMagicList(gActiveUnit);
	int item;

	if (id >= list->bmag_cnt)
		return MENU_ENTRY_HIDDEN;

	item = list->bmags[id];

	if (!CanUnitUseGaidenMagicNow(gActiveUnit, item))
		return MENU_ENTRY_DISABLED;

	ListAttackTargetsForWeapon(gActiveUnit, item);

	if (CountTargets() == 0)
		return MENU_ENTRY_DISABLED;

	return MENU_ENTRY_ENABLED;
}

static u32 UnitGaidenBMagMenu_Entry_Display(struct MenuProc *menu, struct MenuEntProc *ent)
{
	int slot = ITEMSLOT_GAIDEN_BMAG1 + ent->id;
	int item = GetGaidenMagicItem(gActiveUnit, slot);
	int cost = GetGaidenWeaponMpCost(gActiveUnit, item);
	int color = (ent->availability == MENU_ENTRY_DISABLED)
		? TEXT_COLOR_SYSTEM_GRAY
		: TEXT_COLOR_SYSTEM_WHITE;

	Text_SetParams(&ent->text, 0, color);
	Text_DrawString(&ent->text, GetItemName(item));

	PutText(&ent->text, gBg0Tm + TM_OFFSET(ent->x, ent->y) + 2);
	PutIcon(gBg0Tm + TM_OFFSET(ent->x, ent->y), GetItemIcon(item), TILEREF(0, BGPAL_ICONS));

	/* Right column: the MP this book costs per hit (free books stay blank).
	 * The droplet hugs the number: the digits are right-aligned on the last
	 * content column, so the icon shifts left by the digit count. */
	if (cost != 0) {
		int digits = (cost < 10) ? 1 : (cost < 100) ? 2 : 3;

		PutIcon(gBg0Tm + TM_OFFSET(ent->x, ent->y) + 10 - digits,
			ICON_ITEM_MPCOST, TILEREF(0, BGPAL_ICONS));
		PutNumberOrBlank(gBg0Tm + TM_OFFSET(ent->x, ent->y) + 11,
			(ent->availability == MENU_ENTRY_DISABLED) ? TEXT_COLOR_SYSTEM_GRAY : TEXT_COLOR_SYSTEM_BLUE,
			cost);
	}

	return 0;
}

static fu8 UnitGaidenBMagMenu_Entry_Select(struct MenuProc *menu, struct MenuEntProc *ent)
{
	int slot = ITEMSLOT_GAIDEN_BMAG1 + ent->id;
	int item = GetGaidenMagicItem(gActiveUnit, slot);

	if (ent->availability == MENU_ENTRY_DISABLED) {
		MenuFrozenHelpBox(menu, MSG_C3D);
		return MENU_ACTION_SE_6B;
	}

	gAction.item_slot = slot;

	ClearUi();

	ListAttackTargetsForWeapon(gActiveUnit, item);
	StartMapSelect(&MapSelectInfo_Attack);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A | MENU_ACTION_ENDFACE;
}

static fu8 UnitGaidenBMagMenu_Entry_SwitchIn(struct MenuProc *menu, struct MenuEntProc *ent)
{
	int slot = ITEMSLOT_GAIDEN_BMAG1 + ent->id;

	UpdateEquipInfoWindow(slot);

	MapFill(gMapMovement, -1);
	MapFill(gMapRange, 0);

	BuildUnitStandingRangeForReach(gActiveUnit, GetUnitWeaponReach(gActiveUnit, slot));
	StartLimitView(LIMITVIEW_RMAP_RED);

	return 0;
}

static fu8 UnitGaidenBMagMenu_Entry_SwitchOut(struct MenuProc *menu, struct MenuEntProc *ent)
{
	if (!(menu->flags & MENU_FLAG_ENDING))
		EndLimitView();

	return 0;
}

static void gaiden_bmag_camera_watch(ProcPtr proc)
{
	CameraMoveWatchPosition(NULL, gActiveUnit->x, gActiveUnit->y);
}

static void reopen_gaiden_bmag_menu(ProcPtr proc)
{
	struct MenuProc *menu;

	ResetTextFont();
	TmFill(gBg2Tm, 0);
	EnableBgSync(BG2_SYNC_BIT);

	ClearIcons();
	ApplyIconPalettes(BGPAL_ICONS);

	menu = StartMenu(&sGaidenBMagMenuInfo);

	StartFace(0, GetUnitFid(gActiveUnit), 176, 12, FACE_DISP_KIND(FACE_96x80));
	StartEquipInfoWindow(menu, gActiveUnit, 15, 11);
}

static struct ProcScr CONST_DATA sProcScr_ReturnToGaidenBMagMenu[] =
{
	PROC_CALL(LockGame),

	PROC_CALL(gaiden_bmag_camera_watch),

	PROC_WHILE_EXISTS(ProcScr_BattlePreview),
	PROC_WHILE_EXISTS(ProcScr_CamMove),

	PROC_CALL(reopen_gaiden_bmag_menu),

	PROC_CALL(UnlockGame),

	PROC_END,
};

bool GaidenBMagMenu_ReopenOnCancel(void)
{
	if (gAction.item_slot < ITEMSLOT_GAIDEN_BMAG1 || gAction.item_slot > ITEMSLOT_GAIDEN_WMAG7)
		return false;

	/* The book list is gone; drop the pending slot until it is picked again. */
	gAction.item_slot = 0;

	SpawnProc(sProcScr_ReturnToGaidenBMagMenu, PROC_TREE_3);

	return true;
}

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
#include "menuinfo.h"
#include "mapmenu.h"
#include "helpbox.h"
#include "battlepreview.h"
#include "bmfx.h"
#include "face.h"
#include "action.h"

#include "combat-art.h"
#include "combat-art-menu.h"

#include "constants/combat-arts.h"
#include "constants/videoalloc_global.h"

/*
 * Combat art command and art list.
 *
 * The list is one row per usable art, not per weapon: picking a row equips the
 * weapon that grants the art (the first matching inventory slot, so the lead
 * slot wins) and then hands over to the ordinary attack target selection, which
 * already paints the art-adjusted range because the battle units carry the art.
 */

static fu8 CombatArtMenu_Entry_Available(const struct MenuEntInfo *info, int id);
static u32 CombatArtMenu_Entry_Display(struct MenuProc *menu,
				       struct MenuEntProc *ent);
static fu8 CombatArtMenu_Entry_Select(struct MenuProc *menu,
				      struct MenuEntProc *ent);
static fu8 CombatArtMenu_Entry_SwitchIn(struct MenuProc *menu,
					struct MenuEntProc *ent);
static fu8 CombatArtMenu_Entry_SwitchOut(struct MenuProc *menu,
					 struct MenuEntProc *ent);

/* Eight identical rows; the entry id indexes the cached art list. */
static const struct MenuEntInfo sCombatArtMenuEntries[] = {
	{ .label = "", .available = CombatArtMenu_Entry_Available, .display = CombatArtMenu_Entry_Display, .on_select = CombatArtMenu_Entry_Select, .on_switch_in = CombatArtMenu_Entry_SwitchIn, .on_switch_out = CombatArtMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtMenu_Entry_Available, .display = CombatArtMenu_Entry_Display, .on_select = CombatArtMenu_Entry_Select, .on_switch_in = CombatArtMenu_Entry_SwitchIn, .on_switch_out = CombatArtMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtMenu_Entry_Available, .display = CombatArtMenu_Entry_Display, .on_select = CombatArtMenu_Entry_Select, .on_switch_in = CombatArtMenu_Entry_SwitchIn, .on_switch_out = CombatArtMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtMenu_Entry_Available, .display = CombatArtMenu_Entry_Display, .on_select = CombatArtMenu_Entry_Select, .on_switch_in = CombatArtMenu_Entry_SwitchIn, .on_switch_out = CombatArtMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtMenu_Entry_Available, .display = CombatArtMenu_Entry_Display, .on_select = CombatArtMenu_Entry_Select, .on_switch_in = CombatArtMenu_Entry_SwitchIn, .on_switch_out = CombatArtMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtMenu_Entry_Available, .display = CombatArtMenu_Entry_Display, .on_select = CombatArtMenu_Entry_Select, .on_switch_in = CombatArtMenu_Entry_SwitchIn, .on_switch_out = CombatArtMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtMenu_Entry_Available, .display = CombatArtMenu_Entry_Display, .on_select = CombatArtMenu_Entry_Select, .on_switch_in = CombatArtMenu_Entry_SwitchIn, .on_switch_out = CombatArtMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtMenu_Entry_Available, .display = CombatArtMenu_Entry_Display, .on_select = CombatArtMenu_Entry_Select, .on_switch_in = CombatArtMenu_Entry_SwitchIn, .on_switch_out = CombatArtMenu_Entry_SwitchOut },

	{ 0 }, /* end */
};

static fu8 CombatArtMenu_HelpBox(struct MenuProc *menu, struct MenuEntProc *ent)
{
	struct CombatArtList *list = GetCombatArtList(gActiveUnit);

	if (ent->id >= list->amt)
		return 0;

	StartHelpBox(ent->x * 8, ent->y * 8,
		     GetCombatArtDescId(list->ent[ent->id].cid));

	return 0;
}

static const struct MenuInfo sCombatArtMenuInfo = {
	.rect = { 1, 1, 14, 0 },
	.entries = sCombatArtMenuEntries,
	.on_b_press = MenuActionReturnToUnitActionMenu,
	.on_r_press = MenuActionHelpBox,
	.on_help_box = CombatArtMenu_HelpBox,
};

fu8 UnitActionMenu_CombatArt_Available(const struct MenuEntInfo *info, int id)
{
	struct CombatArtList *list;
	int i;

	if (gActiveUnit->flags & UNIT_FLAG_HAD_ACTION)
		return MENU_ENTRY_HIDDEN;

	/*
	 * No ballista guard here.  UNIT_ATTR_BALLISTA means "may man a ballista"
	 * (archers and snipers have it), not "is currently in one", and an art
	 * always fights with an inventory weapon: the art flow equips the weapon
	 * and starts a normal attack, so it can never end up on the ballista path.
	 */

	list = GetCombatArtList(gActiveUnit);

	for (i = 0; i < list->amt; i++) {
		int slot = list->ent[i].slot;

		ListCombatArtTargets(gActiveUnit, gActiveUnit->items[slot],
				     list->ent[i].cid);

		if (CountTargets() != 0)
			return MENU_ENTRY_ENABLED;
	}

	return MENU_ENTRY_HIDDEN;
}

fu8 UnitActionMenu_CombatArt_Select(struct MenuProc *menu, struct MenuEntProc *ent)
{
	ProcPtr proc;

	ClearIcons();
	ApplyIconPalettes(BGPAL_ICONS);

	proc = StartMenu(&sCombatArtMenuInfo);

	StartFace(0, GetUnitFid(gActiveUnit), 176, 12, FACE_DISP_KIND(FACE_96x80));
	StartEquipInfoWindow(proc, gActiveUnit, 15, 11);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A | MENU_ACTION_CLEAR;
}

fu8 UnitActionMenu_CombatArt_SwitchIn(struct MenuProc *menu, struct MenuEntProc *ent)
{
	struct CombatArtList *list = GetCombatArtList(gActiveUnit);
	u32 reach = 0;
	int i;

	MapFill(gMapMovement, -1);
	MapFill(gMapRange, 0);

	for (i = 0; i < list->amt; i++) {
		int slot = list->ent[i].slot;

		reach |= GetCombatArtReach(gActiveUnit,
					   gActiveUnit->items[slot],
					   list->ent[i].cid);
	}

	BuildUnitStandingRangeForReach(gActiveUnit, reach);
	StartLimitView(LIMITVIEW_MMAP_BLUE | LIMITVIEW_RMAP_RED);

	return 0;
}

fu8 UnitActionMenu_CombatArt_SwitchOut(struct MenuProc *menu, struct MenuEntProc *ent)
{
	EndLimitView();

	return 0;
}

static fu8 CombatArtMenu_Entry_Available(const struct MenuEntInfo *info, int id)
{
	struct CombatArtList *list = GetCombatArtList(gActiveUnit);
	struct CombatArtListEnt *it;
	int item;

	if (id >= list->amt)
		return MENU_ENTRY_HIDDEN;

	it = &list->ent[id];
	item = gActiveUnit->items[it->slot];

	if (!(GetItemAttributes(item) & ITEM_ATTR_WEAPON))
		return MENU_ENTRY_HIDDEN;

	if (!CanUnitUseWeapon(gActiveUnit, item))
		return MENU_ENTRY_HIDDEN;

	if (GetItemUses(item) < GetCombatArtInfo(it->cid)->cost)
		return MENU_ENTRY_HIDDEN;

	ListCombatArtTargets(gActiveUnit, item, it->cid);

	if (CountTargets() == 0)
		return MENU_ENTRY_HIDDEN;

	return MENU_ENTRY_ENABLED;
}

static u32 CombatArtMenu_Entry_Display(struct MenuProc *menu,
				       struct MenuEntProc *ent)
{
	struct CombatArtList *list = GetCombatArtList(gActiveUnit);
	struct CombatArtListEnt *it;
	int color = TEXT_COLOR_SYSTEM_WHITE;

	if (ent->id >= list->amt)
		return 0;

	it = &list->ent[ent->id];

	if (ent->availability == MENU_ENTRY_DISABLED)
		color = TEXT_COLOR_SYSTEM_GRAY;

	Text_SetParams(&ent->text, 0, color);
	Text_DrawString(&ent->text, GetCombatArtNameStr(it->cid));
	PutText(&ent->text, gBg0Tm + TM_OFFSET(ent->x, ent->y) + 2);

	PutIcon(gBg0Tm + TM_OFFSET(ent->x, ent->y),
		COMBART_ICON(it->cid),
		TILEREF(0, GetCombatArtIconPalette(it->cid)));

	PutNumberOrBlank(gBg0Tm + TM_OFFSET(ent->x, ent->y) + 11,
			 color, GetCombatArtInfo(it->cid)->cost);

	return 0;
}

static fu8 CombatArtMenu_Entry_Select(struct MenuProc *menu,
				      struct MenuEntProc *ent)
{
	struct CombatArtList *list = GetCombatArtList(gActiveUnit);
	struct CombatArtListEnt *it;

	if (ent->id >= list->amt)
		return MENU_ACTION_SE_6B;

	it = &list->ent[ent->id];

	if (ent->availability == MENU_ENTRY_DISABLED)
		return MENU_ACTION_SE_6B;

	UnitEquipItemSlot(gActiveUnit, it->slot);

	gAction.item_slot = ITEMSLOT_INV0;
	gAction.combat_art = it->cid;

	ClearUi();

	/*
	 * Build the target list with the art's extra reach.  The plain
	 * ListAttackTargetsForWeapon() only knows the vanilla weapon range.
	 */
	ListCombatArtTargets(gActiveUnit, gActiveUnit->items[ITEMSLOT_INV0], it->cid);
	StartMapSelect(&MapSelectInfo_Attack);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A | MENU_ACTION_ENDFACE;
}

static fu8 CombatArtMenu_Entry_SwitchIn(struct MenuProc *menu,
					struct MenuEntProc *ent)
{
	struct CombatArtList *list = GetCombatArtList(gActiveUnit);
	struct CombatArtListEnt *it;
	int slot;

	if (ent->id >= list->amt)
		return 0;

	it = &list->ent[ent->id];
	slot = it->slot;

	/* The panel follows the art under the cursor, not just the weapon. */
	UpdateEquipInfoWindowForArt(slot, it->cid);

	MapFill(gMapMovement, -1);
	MapFill(gMapRange, 0);

	BuildUnitStandingRangeForReach(gActiveUnit,
				       GetCombatArtReach(gActiveUnit,
							 gActiveUnit->items[slot],
							 it->cid));
	StartLimitView(LIMITVIEW_RMAP_RED);

	return 0;
}

static fu8 CombatArtMenu_Entry_SwitchOut(struct MenuProc *menu,
					 struct MenuEntProc *ent)
{
	if (!(menu->flags & MENU_FLAG_ENDING))
		EndLimitView();

	return 0;
}

static void combat_art_menu_camera_watch(ProcPtr proc)
{
	CameraMoveWatchPosition(NULL, gActiveUnit->x, gActiveUnit->y);
}

static void reopen_combat_art_menu(ProcPtr proc)
{
	struct MenuProc *menu;

	ResetTextFont();
	TmFill(gBg2Tm, 0);
	EnableBgSync(BG2_SYNC_BIT);

	ClearIcons();
	ApplyIconPalettes(BGPAL_ICONS);

	menu = StartMenu(&sCombatArtMenuInfo);

	StartFace(0, GetUnitFid(gActiveUnit), 176, 12, FACE_DISP_KIND(FACE_96x80));
	StartEquipInfoWindow(menu, gActiveUnit, 15, 11);
}

static const struct ProcScr sProcScr_ReturnToCombatArtMenu[] = {
	PROC_CALL(LockGame),
	PROC_CALL(combat_art_menu_camera_watch),
	PROC_WHILE_EXISTS(ProcScr_BattlePreview),
	PROC_WHILE_EXISTS(ProcScr_CamMove),
	PROC_CALL(reopen_combat_art_menu),
	PROC_CALL(UnlockGame),
	PROC_END,
};

bool CombatArtMenu_ReopenOnCancel(void)
{
	if (!COMBART_VALID(gAction.combat_art))
		return false;

	/* Drop the pending art; the reopened list will pick it again. */
	gAction.combat_art = CID_NONE;
	gAction.item_slot = ITEMSLOT_INV0;

	SpawnProc(sProcScr_ReturnToCombatArtMenu, PROC_TREE_3);

	return true;
}

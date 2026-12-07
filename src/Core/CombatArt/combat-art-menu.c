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
#include "battle.h"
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
 * Combat art command and its weapon menu.
 *
 * The flow mirrors the attack menu: pick a weapon, then hand over to the
 * ordinary attack target selection.  The list criterion is the difference: a
 * weapon is listed when one of its arts can reach a target, even if the
 * weapon's own range cannot, so the art command stays available when the
 * plain attack menu has nothing to offer.  Target selection starts on the
 * first art that covers the target under the cursor, and SELECT cycles the
 * art ring from there (the ring includes the plain attack).
 */

static fu8 CombatArtWeaponMenu_Entry_Available(const struct MenuEntInfo *info, int id);
static u32 CombatArtWeaponMenu_Entry_Display(struct MenuProc *menu,
					     struct MenuEntProc *ent);
static fu8 CombatArtWeaponMenu_Entry_Select(struct MenuProc *menu,
					    struct MenuEntProc *ent);
static fu8 CombatArtWeaponMenu_Entry_SwitchIn(struct MenuProc *menu,
					      struct MenuEntProc *ent);
static fu8 CombatArtWeaponMenu_Entry_SwitchOut(struct MenuProc *menu,
					       struct MenuEntProc *ent);

/* Eight identical rows; the entry id indexes the inventory slot. */
static const struct MenuEntInfo sCombatArtWeaponMenuEntries[] = {
	{ .label = "", .available = CombatArtWeaponMenu_Entry_Available, .display = CombatArtWeaponMenu_Entry_Display, .on_select = CombatArtWeaponMenu_Entry_Select, .on_switch_in = CombatArtWeaponMenu_Entry_SwitchIn, .on_switch_out = CombatArtWeaponMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtWeaponMenu_Entry_Available, .display = CombatArtWeaponMenu_Entry_Display, .on_select = CombatArtWeaponMenu_Entry_Select, .on_switch_in = CombatArtWeaponMenu_Entry_SwitchIn, .on_switch_out = CombatArtWeaponMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtWeaponMenu_Entry_Available, .display = CombatArtWeaponMenu_Entry_Display, .on_select = CombatArtWeaponMenu_Entry_Select, .on_switch_in = CombatArtWeaponMenu_Entry_SwitchIn, .on_switch_out = CombatArtWeaponMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtWeaponMenu_Entry_Available, .display = CombatArtWeaponMenu_Entry_Display, .on_select = CombatArtWeaponMenu_Entry_Select, .on_switch_in = CombatArtWeaponMenu_Entry_SwitchIn, .on_switch_out = CombatArtWeaponMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtWeaponMenu_Entry_Available, .display = CombatArtWeaponMenu_Entry_Display, .on_select = CombatArtWeaponMenu_Entry_Select, .on_switch_in = CombatArtWeaponMenu_Entry_SwitchIn, .on_switch_out = CombatArtWeaponMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtWeaponMenu_Entry_Available, .display = CombatArtWeaponMenu_Entry_Display, .on_select = CombatArtWeaponMenu_Entry_Select, .on_switch_in = CombatArtWeaponMenu_Entry_SwitchIn, .on_switch_out = CombatArtWeaponMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtWeaponMenu_Entry_Available, .display = CombatArtWeaponMenu_Entry_Display, .on_select = CombatArtWeaponMenu_Entry_Select, .on_switch_in = CombatArtWeaponMenu_Entry_SwitchIn, .on_switch_out = CombatArtWeaponMenu_Entry_SwitchOut },
	{ .label = "", .available = CombatArtWeaponMenu_Entry_Available, .display = CombatArtWeaponMenu_Entry_Display, .on_select = CombatArtWeaponMenu_Entry_Select, .on_switch_in = CombatArtWeaponMenu_Entry_SwitchIn, .on_switch_out = CombatArtWeaponMenu_Entry_SwitchOut },

	{ 0 }, /* end */
};

static const struct MenuInfo sCombatArtWeaponMenuInfo = {
	.rect = { 1, 1, 14, 0 },
	.entries = sCombatArtWeaponMenuEntries,
	.on_b_press = MenuActionReturnToUnitActionMenu,
	.on_r_press = MenuActionHelpBox,
	.on_help_box = MenuHelpBoxActiveUnitInventory,
};

/*
 * True when some art target sits outside the plain weapon reach: then the
 * attack command cannot offer that target and the art command has to stay
 * listed even though a plain attack is possible.
 *
 * Works with a 32x32 bit map of the plain reach instead of comparing target
 * lists, because ListCombatArtTargets() rewrites gMapRange for every art.
 */
static bool CombatArt_HasFarTarget(struct Unit *unit)
{
	static EWRAM_DATA u8 plain[32][4];
	struct CombatArtList *list;
	int slot, d, i, t;
	int x, y;

	memset(plain, 0, sizeof(plain));

	MapFill(gMapRange, 0);

	for (slot = 0; slot < ITEMSLOT_INV_COUNT && unit->items[slot] != 0; slot++) {
		int item = unit->items[slot];
		u32 reach;

		if (!(GetItemAttributes(item) & ITEM_ATTR_WEAPON))
			continue;

		if (!CanUnitUseWeapon(unit, item))
			continue;

		if (!CanUnitPayWeaponHpCost(unit, item))
			continue;

		reach = (u32)GetUnitWeaponReach(unit, slot);

		for (d = 0; d < 32; d++) {
			if (reach & ((u32)1 << d))
				MapAddInRange(unit->x, unit->y, d, 1);
		}
	}

	for (y = 0; y < gMapSize.y; y++) {
		for (x = 0; x < gMapSize.x; x++) {
			if (gMapRange[y][x])
				plain[y][x >> 3] |= 1 << (x & 7);
		}
	}

	list = GetCombatArtList(unit);

	for (i = 0; i < list->amt; i++) {
		int slot_art = list->ent[i].slot;

		/* An art the unit cannot pay for is no way to reach a target. */
		if (!CanUnitPayCombatArt(unit, list->ent[i].cid))
			continue;

		ListCombatArtTargets(unit, unit->items[slot_art], list->ent[i].cid);

		for (t = 0; t < CountTargets(); t++) {
			struct SelectTarget *it = GetTarget(t);

			if (it->x < 0 || it->x >= 32 || it->y < 0 || it->y >= 32)
				continue;

			if (!(plain[it->y][it->x >> 3] & (1 << (it->x & 7))))
				return TRUE;
		}
	}

	return FALSE;
}

fu8 UnitActionMenu_CombatArt_Available(const struct MenuEntInfo *info, int id)
{
	struct CombatArtList *list;
	bool attack_ok;
	bool art_ok = FALSE;
	int i;

	if (gActiveUnit->flags & UNIT_FLAG_HAD_ACTION)
		return MENU_ENTRY_HIDDEN;

	/*
	 * The attack command normally owns the menu; the art command is kept when
	 * the plain attack cannot reach some art target, so "can attack something"
	 * does not hide a far target the arts alone can reach.
	 */
	attack_ok = (UnitActionMenu_Attack_Available(info, id) == MENU_ENTRY_ENABLED);

	/*
	 * No ballista guard here.  UNIT_ATTR_BALLISTA means "may man a ballista"
	 * (archers and snipers have it), not "is currently in one", and an art
	 * always fights with an inventory weapon: the art flow equips the weapon
	 * and starts a normal attack, so it can never end up on the ballista path.
	 */

	list = GetCombatArtList(gActiveUnit);

	for (i = 0; i < list->amt; i++) {
		int slot = list->ent[i].slot;

		/* No MP, no art command: the plain attack menu still works. */
		if (!CanUnitPayCombatArt(gActiveUnit, list->ent[i].cid))
			continue;

		ListCombatArtTargets(gActiveUnit, gActiveUnit->items[slot],
				     list->ent[i].cid);

		if (CountTargets() != 0) {
			art_ok = TRUE;
			break;
		}
	}

	if (!art_ok)
		return MENU_ENTRY_HIDDEN;

	if (!attack_ok)
		return MENU_ENTRY_ENABLED;

	return CombatArt_HasFarTarget(gActiveUnit) ? MENU_ENTRY_ENABLED
						   : MENU_ENTRY_HIDDEN;
}

fu8 UnitActionMenu_CombatArt_Select(struct MenuProc *menu, struct MenuEntProc *ent)
{
	ProcPtr proc;

	ClearIcons();
	ApplyIconPalettes(BGPAL_ICONS);

	proc = StartMenu(&sCombatArtWeaponMenuInfo);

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

static fu8 CombatArtWeaponMenu_Entry_Available(const struct MenuEntInfo *info, int id)
{
	struct Unit *unit = gActiveUnit;
	struct CombatArtList *list;
	int item;
	int i;

	if (id >= ITEMSLOT_INV_COUNT)
		return MENU_ENTRY_HIDDEN;

	item = unit->items[id];

	if (!(GetItemAttributes(item) & ITEM_ATTR_WEAPON))
		return MENU_ENTRY_HIDDEN;

	if (!CanUnitUseWeapon(unit, item))
		return MENU_ENTRY_HIDDEN;

	if (!CanUnitPayWeaponHpCost(unit, item))
		return MENU_ENTRY_HIDDEN;

	list = GetCombatArtListForItem(unit, item);

	/* The filter is the art reach, not the weapon reach: that is the point.
	 * An unaffordable art is no way into this weapon's target selection. */
	for (i = 0; i < list->amt; i++) {
		if (!CanUnitPayCombatArt(unit, list->ent[i].cid))
			continue;

		ListCombatArtTargets(unit, item, list->ent[i].cid);

		if (CountTargets() != 0)
			return MENU_ENTRY_ENABLED;
	}

	return MENU_ENTRY_HIDDEN;
}

static u32 CombatArtWeaponMenu_Entry_Display(struct MenuProc *menu,
					     struct MenuEntProc *ent)
{
	int item = gActiveUnit->items[ent->id];

	DrawItemMenuLine(&ent->text, item,
			 CanUnitUseWeapon(gActiveUnit, item),
			 gBg0Tm + TM_OFFSET(ent->x, ent->y));

	return 0;
}

static fu8 CombatArtWeaponMenu_Entry_Select(struct MenuProc *menu,
					    struct MenuEntProc *ent)
{
	struct CombatArtList *list;
	struct SelectTarget *first;
	int slot = ent->id;
	int item;
	int dist;
	int i;
	u8 cid = CID_NONE;

	if (slot >= ITEMSLOT_INV_COUNT)
		return MENU_ACTION_SE_6B;

	UnitEquipItemSlot(gActiveUnit, slot);
	gAction.item_slot = ITEMSLOT_INV0;

	item = gActiveUnit->items[ITEMSLOT_INV0];
	gAction.combat_art = CID_NONE;

	ClearUi();

	/*
	 * The art entry's target list is the weapon's own reach plus every art it
	 * grants, so it also starts on targets the plain attack flow cannot reach.
	 */
	ListWeaponAndArtTargets(gActiveUnit, item);

	/*
	 * Start on the first art that reaches the target under the cursor; the
	 * player can still cycle with SELECT from there.
	 */
	first = GetLinkedTargets();

	if (first != NULL) {
		dist = RECT_DISTANCE(gActiveUnit->x, gActiveUnit->y,
				     first->x, first->y);

		if (dist < 32) {
			list = GetCombatArtListForItem(gActiveUnit, item);

			for (i = 0; i < list->amt; i++) {
				/* Never park the selection on an art that cannot be paid. */
				if (!CanUnitPayCombatArt(gActiveUnit, list->ent[i].cid))
					continue;

				if (GetCombatArtReach(gActiveUnit, item,
						      list->ent[i].cid) &
				    ((u32)1 << dist)) {
					cid = list->ent[i].cid;
					break;
				}
			}
		}
	}

	gAction.combat_art = cid;

	StartMapSelect(&MapSelectInfo_Attack);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A | MENU_ACTION_ENDFACE;
}

static fu8 CombatArtWeaponMenu_Entry_SwitchIn(struct MenuProc *menu,
					      struct MenuEntProc *ent)
{
	struct CombatArtList *list;
	u32 reach;
	int slot = ent->id;
	int item = gActiveUnit->items[slot];
	int i;

	UpdateEquipInfoWindow(slot);

	MapFill(gMapMovement, -1);
	MapFill(gMapRange, 0);

	/* Hover reach: the weapon's own range plus every art it grants. */
	reach = (u32)GetUnitWeaponReach(gActiveUnit, slot);

	list = GetCombatArtListForItem(gActiveUnit, item);

	for (i = 0; i < list->amt; i++)
		reach |= GetCombatArtReach(gActiveUnit, item, list->ent[i].cid);

	BuildUnitStandingRangeForReach(gActiveUnit, reach);
	StartLimitView(LIMITVIEW_RMAP_RED);

	return 0;
}

static fu8 CombatArtWeaponMenu_Entry_SwitchOut(struct MenuProc *menu,
					       struct MenuEntProc *ent)
{
	if (!(menu->flags & MENU_FLAG_ENDING))
		EndLimitView();

	return 0;
}

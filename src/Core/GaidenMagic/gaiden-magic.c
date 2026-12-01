#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "battle.h"
#include "targetlist.h"
#include "mapselect.h"
#include "text.h"
#include "icon.h"
#include "hardware.h"
#include "faction.h"

#include "gaiden-magic.h"

#include "klib.h"
#include "skill-sys.h"
#include "skill-effects.h"

#include "constants/iids.h"
#include "constants/skills.h"
#include "constants/videoalloc_global.h"

/*
 * One list serves the whole game.  The signature below is what makes that
 * safe: whenever the unit changes, the next GetGaidenMagicList() rebuilds.
 */
static EWRAM_DATA struct GaidenMagicList sGaidenMagicList;

/*
 * B.Mag holds weapons.  CONFIG_GAIDEN_MAGIC_MUST_BE_MAGIC narrows that to
 * the actual magic weapons, which is what the fe8u cskillsys calls the
 * faithful setup.
 */
static bool is_bmag(int iid)
{
	u32 attr = GetItemAttributes(iid);

	if (!(attr & ITEM_ATTR_WEAPON))
		return false;

	if (CONFIG_GAIDEN_MAGIC_MUST_BE_MAGIC && !(attr & ITEM_ATTR_MAGIC))
		return false;

	return true;
}

/* W.Mag holds staves only. */
static bool is_wmag(int iid)
{
	return GetItemKind(iid) == ITEM_KIND_STAFF;
}

/*
 * Append only if the slot is free and the iid is not already listed.  The
 * table order decides the slot order, so a later duplicate never moves an
 * earlier entry.
 */
static void append_unique(u8 *arr, u8 *cnt, int iid)
{
	int i;

	if (*cnt >= GAIDEN_MAGIC_LIST_LEN)
		return;

	for (i = 0; i < *cnt; i++)
		if (arr[i] == iid)
			return;

	arr[(*cnt)++] = iid;
}

void ResetGaidenMagicList(struct GaidenMagicList *list)
{
	memset(list, 0, sizeof(*list));
}

void UpdateGaidenMagicList(struct Unit *unit, struct GaidenMagicList *list)
{
	const struct GaidenPinfoConfigEnt *ent;

	ResetGaidenMagicList(list);

	ent = gpGaidenPinfoConfigList[unit->pinfo->id].ent;

	if (!ent)
		return;

	for (; ent->iid != IID_NONE; ent++) {
		if (unit->level < ent->level)
			continue;

		if (is_bmag(ent->iid))
			append_unique(list->bmags, &list->bmag_cnt, ent->iid);
		else if (is_wmag(ent->iid))
			append_unique(list->wmags, &list->wmag_cnt, ent->iid);
	}
}

static bool judge_sign(struct Unit *unit, const struct GaidenMagicList *list)
{
	return list->sign.pinfo == unit->pinfo
		&& list->sign.jinfo == unit->jinfo
		&& list->sign.level == unit->level
		&& list->sign.uid == unit->id;
}

static void write_sign(struct Unit *unit, struct GaidenMagicList *list)
{
	list->sign.pinfo = unit->pinfo;
	list->sign.jinfo = unit->jinfo;
	list->sign.level = unit->level;
	list->sign.uid = unit->id;
}

struct GaidenMagicList *GetGaidenMagicList(struct Unit *unit)
{
	struct GaidenMagicList *list = &sGaidenMagicList;

	if (!judge_sign(unit, list)) {
		UpdateGaidenMagicList(unit, list);
		write_sign(unit, list);
	}

	return list;
}

int GetGaidenMagicItem(struct Unit *unit, int slot)
{
	struct GaidenMagicList *list;
	int idx;

	if (slot < ITEMSLOT_GAIDEN_BMAG1 || slot > ITEMSLOT_GAIDEN_WMAG7)
		return IID_NONE;

	list = GetGaidenMagicList(unit);

	if (slot <= ITEMSLOT_GAIDEN_BMAG7) {
		idx = slot - ITEMSLOT_GAIDEN_BMAG1;

		return idx < list->bmag_cnt ? list->bmags[idx] : IID_NONE;
	}

	idx = slot - ITEMSLOT_GAIDEN_WMAG1;

	return idx < list->wmag_cnt ? list->wmags[idx] : IID_NONE;
}

/*
 * MP cost modifiers.
 *
 * SID_MpCostDown is the caster's own discount; the SID_MpCostAura* ladder (and
 * any aura sharing its kind) is what allies grant.  The own discount adds to the
 * aura, the auras do not add to each other, and a book that costs something
 * never drops below MP_COST_MIN.
 *
 * This runs on the hot paths: the B.Mag list asks for a price for every visible
 * row on every redraw, and battle asks once per hit and once per round.  Three
 * rules keep it cheap:
 *
 * - the aura scan uses SkillFastTester(), which reads the person/job tables and
 *   Unit::skills[] directly.  SkillTester() would go through GetSkillList(),
 *   whose cache holds a handful of lists, so asking 24 different neighbours
 *   would rebuild a list on nearly every tile;
 * - the range test happens before the map lookup, and a caller with a book that
 *   already costs MP_COST_MIN never reaches this at all (see the caller);
 * - the scan keeps the best value per skill and only walks the tiles that some
 *   aura of this kind can reach, so it is at most 24 cheap iterations.
 */

#define MP_COST_MIN 1

/* The ladder's top step is -3, so the cap has to allow it; the floor keeps a
 * paid book from ever becoming free. */
#define MP_COST_REDUCTION_MAX 3

/*
 * Whether the unit owns the given MP-cost skill right now.
 *
 * In battle the caster is one of the two battle copies, and the opponent's
 * Nihil has already emptied its skill bitfile in SetupBattleSkillList(), so the
 * battle snapshot — not the map state — is the authority there.  Out of battle
 * (the B.Mag list, auto-equip) there is no snapshot and no opponent, so this is
 * a plain skill-list lookup.
 *
 * This is one lookup per price, so the list-based SkillTester() is fine here:
 * the aura scan below is what must stay away from it.
 */
static bool mp_cost_skill_active(struct Unit *unit, u16 sid)
{
	if (unit == &gBattleUnitA.unit)
		return BattleSkillTester(&gBattleUnitA, sid);

	if (unit == &gBattleUnitB.unit)
		return BattleSkillTester(&gBattleUnitB, sid);

	return SkillTester(unit, sid);
}

static int get_mp_cost_reduction(struct Unit *unit)
{
	int reduction = 0;

	if (mp_cost_skill_active(unit, SID_MpCostDown))
		reduction += SKILL_EFF0(SID_MpCostDown);

	/* Every aura that reaches this tile contributes; the scan itself keeps
	 * the same skill from stacking, see GetMpAuraBonus(). */
	reduction += GetMpAuraBonus(unit, MP_AURA_COST_DOWN);

	if (reduction > MP_COST_REDUCTION_MAX)
		reduction = MP_COST_REDUCTION_MAX;

	return reduction;
}

int GetGaidenWeaponMpCost(struct Unit *unit, int item)
{
	int cost = gpGaidenWeaponCostList[GetItemIid(item)];

	/* An unlisted item is free and stays free. */
	if (cost <= 0)
		return 0;

	/* Nothing can make a one-point book cheaper, so do not even scan. */
	if (cost <= MP_COST_MIN)
		return cost;

	cost -= get_mp_cost_reduction(unit);

	if (cost < MP_COST_MIN)
		cost = MP_COST_MIN;

	return cost;
}

bool TryPayGaidenWeaponMpCost(struct Unit *unit, int item)
{
	int cost = GetGaidenWeaponMpCost(unit, item);

	if (unit->mp < cost)
		return false;

	unit->mp -= cost;

	return true;
}

int GetGaidenMagicAutoEquipSlot(struct Unit *unit)
{
	struct GaidenMagicList *list = GetGaidenMagicList(unit);
	int i, item;

	for (i = 0; i < list->bmag_cnt; i++) {
		item = list->bmags[i];

		if (!(GetItemAttributes(item) & ITEM_ATTR_WEAPON))
			continue;

		if (!CanUnitUseGaidenMagicNow(unit, item))
			continue;

		return ITEMSLOT_GAIDEN_BMAG1 + i;
	}

	return -1;
}

bool CanUnitUseGaidenMagic(struct Unit *unit, int item)
{
#if CONFIG_GAIDEN_MAGIC_REQUIRES_WRANK
	if (GetItemAttributes(item) & ITEM_ATTR_WEAPON)
		return CanUnitUseWeapon(unit, item);

	if (GetItemKind(item) == ITEM_KIND_STAFF)
		return CanUnitUseStaff(unit, item);

	return false;
#else
	return true;
#endif
}

bool CanUnitUseGaidenMagicNow(struct Unit *unit, int item)
{
	u32 sealed_attr = ITEM_ATTR_MAGIC | ITEM_ATTR_STAFF;

	/*
	 * A silenced unit cannot cast at all, and one hit may not cost more
	 * MP than the unit has left (an exact payment is fine).
	 */
	if ((GetItemAttributes(item) & sealed_attr) && unit->status == UNIT_STATUS_SILENCED)
		return false;

	if (unit->mp < GetGaidenWeaponMpCost(unit, item))
		return false;

	return CanUnitUseGaidenMagic(unit, item);
}

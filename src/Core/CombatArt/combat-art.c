#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "battle.h"
#include "map.h"
#include "mapwork.h"
#include "action.h"
#include "targetlist.h"
#include "mapselect.h"
#include "msg.h"

#include "utf8.h"
#include "combat-art.h"

#include "gaiden-magic.h"

#include "constants/combat-arts.h"

/*
 * Combat art roster and info access.
 *
 * The roster is derived from the unit's inventory, weapon rank and the three
 * acquisition tables.  It is cached in a single slot whose signature covers
 * every input (unit identity, level, inventory and weapon exp), so a rank-up,
 * a weapon use or a trade invalidates it without any explicit reset call - the
 * fe8u kernel needed six such calls and still went stale on ranks.
 */

struct CombatArtListSign {
	const struct PInfo *pinfo;
	const struct JInfo *jinfo;
	i8 level, uid;
	u16 items[ITEMSLOT_INV_COUNT];
	u8 wexp[UNIT_WEAPON_EXP_COUNT];
};

struct CombatArtListCache {
	struct CombatArtListSign sign;
	struct CombatArtList list;
};

static EWRAM_DATA struct CombatArtListCache sCombatArtList;

/* WEXP thresholds for the rank levels, indexed by WPN_LEVEL_*. */
static const u8 sCombatArtRankExp[COMBART_RANK_AMT] = {
	[WPN_LEVEL_0] = WEXP_0,
	[WPN_LEVEL_E] = WEXP_E,
	[WPN_LEVEL_D] = WEXP_D,
	[WPN_LEVEL_C] = WEXP_C,
	[WPN_LEVEL_B] = WEXP_B,
	[WPN_LEVEL_A] = WEXP_A,
	[WPN_LEVEL_S] = WEXP_S,
};

const struct CombatArtInfo *GetCombatArtInfo(u8 cid)
{
	return &gpCombatArtInfo[cid];
}

u16 GetCombatArtNameId(u8 cid)
{
	return GetCombatArtInfo(cid)->name;
}

u16 GetCombatArtDescId(u8 cid)
{
	u16 desc = GetCombatArtInfo(cid)->desc;

	return desc ? desc : GetCombatArtInfo(cid)->name;
}

static char *combat_art_str(u16 msg)
{
	char *str = DecodeMsg(msg);

	if (gpSysConfig->auto_narrow_font)
		str = Utf8ToNarrowFonts(str);

	return str;
}

char *GetCombatArtNameStr(u8 cid)
{
	return combat_art_str(GetCombatArtNameId(cid));
}

char *GetCombatArtDescStr(u8 cid)
{
	return combat_art_str(GetCombatArtDescId(cid));
}

/*
 * The art's MP price, after the shared discount valve.  Everything that asks
 * "can this unit use this art" goes through here, so the number the name plate
 * shows is exactly the number the battle charges.
 */
int GetCombatArtMpCost(struct Unit *unit, u8 cid)
{
	int cost;

	if (!COMBART_VALID(cid))
		return 0;

	cost = GetCombatArtInfo(cid)->mp_cost;

	/* A free art stays free, and nothing can make a one-point art cheaper. */
	if (cost <= MP_COST_MIN)
		return cost;

	cost -= GetUnitMpCostReduction(unit);

	if (cost < MP_COST_MIN)
		cost = MP_COST_MIN;

	return cost;
}

bool CanUnitPayCombatArt(struct Unit *unit, u8 cid)
{
	if (unit == NULL)
		return false;

	return unit->mp >= GetCombatArtMpCost(unit, cid);
}

/* The only place MP may be spent for an art. */
bool TryPayCombatArtMpCost(struct Unit *unit, u8 cid)
{
	int cost;

	if (unit == NULL)
		return false;

	cost = GetCombatArtMpCost(unit, cid);

	if (unit->mp < cost)
		return false;

	unit->mp -= cost;

	return true;
}

int GetCombatArtRangeBonus(u8 cid, int item)
{
	const struct CombatArtInfo *info;

	if (!COMBART_VALID(cid))
		return 0;

	info = GetCombatArtInfo(cid);

	if (info->wtype != COMBART_WTYPE_ANY && info->wtype != GetItemKind(item))
		return 0;

	return info->range_bonus;
}

int GetUnitCombatArtRangeBonus(struct Unit *unit, int item)
{
	if (unit == &gBattleUnitA.unit)
		return GetCombatArtRangeBonus(gBattleUnitA.combat_art, item);

	if (unit == &gBattleUnitB.unit)
		return GetCombatArtRangeBonus(gBattleUnitB.combat_art, item);

	return 0;
}

/*
 * Reach mask (bit N = distance N) of one art with one weapon, and the union
 * over every art the unit can use.  Map-side displays use the union, because
 * a map unit has no art of its own: the player may pick any of them.
 */
u32 GetCombatArtReach(struct Unit *unit, int item, u8 cid)
{
	int min = GetItemMinRange(item, unit);
	int max = GetItemMaxRangeForArt(unit, item, cid);
	u32 mask = 0;
	int i;

	if (max > 31)
		max = 31;

	if (min > max)
		min = max;

	for (i = min; i <= max; i++)
		mask |= 1 << i;

	return mask;
}

u32 GetUnitCombatArtReach(struct Unit *unit)
{
	struct CombatArtList *list;
	u32 mask = 0;
	int i;

	/*
	 * UNIT_ATTR_BALLISTA must not be filtered here: it marks the classes that
	 * may man a ballista (archers, snipers), which are exactly the units that
	 * carry the range arts.  The art path never fires from a ballista.
	 */
	list = GetCombatArtList(unit);

	for (i = 0; i < list->amt; i++) {
		int slot = list->ent[i].slot;

		mask |= GetCombatArtReach(unit, unit->items[slot], list->ent[i].cid);
	}

	return mask;
}

/*
 * Walk the art ring around the pending art.  CID_NONE is itself a stop at the
 * end of the ring: "no art", i.e. the equipped weapon with its own reach, so
 * the player can drop the art without leaving target selection.  A candidate
 * that no longer reaches the cursor's tile is skipped so the cursor never
 * jumps.  Because CID_NONE is also the "nothing matched" answer, the no-art
 * stop is reported through *plain_out.
 */
u8 CombatArt_SwitchArtForTarget(struct Unit *unit, u8 cur_cid,
				int dir, int target_x, int target_y,
				int *slot_out, bool *plain_out)
{
	struct CombatArtList *list = GetCombatArtList(unit);
	int dist = RECT_DISTANCE(unit->x, unit->y, target_x, target_y);
	int amt = list->amt + 1; /* the ring: the arts plus the no-art stop */
	int cur;
	int step;
	int i, n;

	if (plain_out != NULL)
		*plain_out = FALSE;

	if (list->amt == 0 || dist > 31)
		return CID_NONE;

	cur = -1;

	for (i = 0; i < list->amt; i++) {
		if (list->ent[i].cid == cur_cid) {
			cur = i;
			break;
		}
	}

	/*
	 * A pending art that is no longer in the roster cannot be walked; the
	 * caller has to start over from the art list instead of guessing.
	 */
	if (COMBART_VALID(cur_cid) && cur < 0)
		return CID_NONE;

	/* No pending art: the walk starts at the plain-attack stop. */
	if (!COMBART_VALID(cur_cid))
		cur = list->amt;

	step = (dir > 0) ? 1 : -1;

	/* n == 0 is the current stop: the walk never stops where it started. */
	for (n = 1; n < amt; n++) {
		struct CombatArtListEnt *ent;
		int idx = cur + step * n;
		u8 cid;

		while (idx < 0)
			idx += amt;

		while (idx >= amt)
			idx -= amt;

		/* The last stop fights with the equipped weapon and no art. */
		if (idx == list->amt) {
			if (!(GetCombatArtReach(unit, unit->items[ITEMSLOT_INV0],
						CID_NONE) & ((u32)1 << dist)))
				continue;

			if (plain_out != NULL)
				*plain_out = TRUE;

			if (slot_out != NULL)
				*slot_out = ITEMSLOT_INV0;

			return CID_NONE;
		}

		ent = &list->ent[idx];
		cid = ent->cid;

		/*
		 * Skip anything that no longer reaches the cursor's tile, so the
		 * cursor never jumps; the press then falls through to the vanilla
		 * target move.  An art the unit cannot pay for is skipped the same
		 * way — MP cannot change while target selection is open, so this only
		 * filters stops the player could never commit to.
		 */
		if (!(GetCombatArtReach(unit, unit->items[ent->slot], cid) &
		      ((u32)1 << dist)))
			continue;

		if (!CanUnitPayCombatArt(unit, cid))
			continue;

		if (slot_out != NULL)
			*slot_out = ent->slot;

		return cid;
	}

	return CID_NONE;
}

static void combat_art_add(struct CombatArtList *list, u8 cid, int item, int slot)
{
	const struct CombatArtInfo *info;
	int i;

	if (!COMBART_VALID(cid))
		return;

	if (list->amt >= COMBART_LIST_MAX)
		return;

	/* The first slot that grants the art wins, and slot 0 is the equipped one. */
	for (i = 0; i < list->amt; i++)
		if (list->ent[i].cid == cid)
			return;

	info = GetCombatArtInfo(cid);

	if (info->wtype != COMBART_WTYPE_ANY && info->wtype != GetItemKind(item))
		return;

	if (GetItemUses(item) < info->cost)
		return;

	list->ent[list->amt].cid = cid;
	list->ent[list->amt].slot = slot;
	list->amt++;
}

static void combat_art_build(struct Unit *unit, struct CombatArtList *list)
{
	int slot, rank;
	u8 pid = UNIT_PID(unit);
	u8 jid = UNIT_JID(unit);

	list->amt = 0;

	for (slot = 0; slot < ITEMSLOT_INV_COUNT; slot++) {
		int item = unit->items[slot];
		int kind;

		if (item == 0)
			break;

		if (!(GetItemAttributes(item) & ITEM_ATTR_WEAPON))
			continue;

		kind = GetItemKind(item);

		/* wexp[] only has one entry per weapon kind the game levels up. */
		if (kind >= UNIT_WEAPON_EXP_COUNT)
			continue;

		if (!CanUnitUseWeapon(unit, item))
			continue;

		/* A weapon that cannot be paid for is no way to reach an art either. */
		if (!CanUnitPayWeaponHpCost(unit, item))
			continue;

		combat_art_add(list, gpCombatArtWeaponTable[ITEM_IID(item)], item, slot);

		for (rank = WPN_LEVEL_E; rank <= WPN_LEVEL_S; rank++) {
			if (unit->wexp[kind] < sCombatArtRankExp[rank])
				continue;

			combat_art_add(list,
				       gpCombatArtRankDefaultTable->cid[kind][rank],
				       item, slot);
			combat_art_add(list,
				       gpCombatArtRankPTable[pid].cid[kind][rank],
				       item, slot);
			combat_art_add(list,
				       gpCombatArtRankJTable[jid].cid[kind][rank],
				       item, slot);
		}
	}
}

static bool combat_art_sign_matches(struct Unit *unit)
{
	if (sCombatArtList.sign.pinfo != unit->pinfo)
		return false;

	if (sCombatArtList.sign.jinfo != unit->jinfo)
		return false;

	if (sCombatArtList.sign.level != unit->level)
		return false;

	if (sCombatArtList.sign.uid != unit->id)
		return false;

	if (memcmp(sCombatArtList.sign.items, unit->items,
		   sizeof(unit->items)) != 0)
		return false;

	if (memcmp(sCombatArtList.sign.wexp, unit->wexp,
		   sizeof(unit->wexp)) != 0)
		return false;

	return true;
}

static void combat_art_write_sign(struct Unit *unit)
{
	sCombatArtList.sign.pinfo = unit->pinfo;
	sCombatArtList.sign.jinfo = unit->jinfo;
	sCombatArtList.sign.level = unit->level;
	sCombatArtList.sign.uid = unit->id;

	memcpy(sCombatArtList.sign.items, unit->items, sizeof(unit->items));
	memcpy(sCombatArtList.sign.wexp, unit->wexp, sizeof(unit->wexp));
}

struct CombatArtList *GetCombatArtList(struct Unit *unit)
{
	if (unit == NULL || !UNIT_IS_VALID(unit) || unit->jinfo == NULL) {
		/*
		 * No pinfo/jinfo means no tables to read.  Drop the signature too, so
		 * a later valid unit can never match a list built for nobody.
		 */
		memset(&sCombatArtList, 0, sizeof(sCombatArtList));
		return &sCombatArtList.list;
	}

	if (combat_art_sign_matches(unit))
		return &sCombatArtList.list;

	combat_art_build(unit, &sCombatArtList.list);
	combat_art_write_sign(unit);

	return &sCombatArtList.list;
}

bool CanUnitPlayCombatArt(struct Unit *unit)
{
	return GetCombatArtList(unit)->amt != 0;
}

/*
 * Arts granted by one inventory weapon.  The roster cache above reports each
 * art once (the first weapon that grants it wins), but the art weapon menu
 * needs per-weapon answers: a weapon whose plain reach falls short may still
 * attack through an art only that weapon grants.
 */
struct CombatArtList *GetCombatArtListForItem(struct Unit *unit, int item)
{
	static EWRAM_DATA struct CombatArtList list;
	int rank;
	int kind;
	u8 pid, jid;

	list.amt = 0;

	if (unit == NULL || !UNIT_IS_VALID(unit) || unit->jinfo == NULL)
		return &list;

	if (!(GetItemAttributes(item) & ITEM_ATTR_WEAPON))
		return &list;

	kind = GetItemKind(item);

	/* wexp[] only has one entry per weapon kind the game levels up. */
	if (kind >= UNIT_WEAPON_EXP_COUNT)
		return &list;

	if (!CanUnitUseWeapon(unit, item))
		return &list;

	/* A weapon that cannot be paid for is no way to reach an art either. */
	if (!CanUnitPayWeaponHpCost(unit, item))
		return &list;

	pid = UNIT_PID(unit);
	jid = UNIT_JID(unit);

	combat_art_add(&list, gpCombatArtWeaponTable[ITEM_IID(item)], item,
		       ITEMSLOT_INV0);

	for (rank = WPN_LEVEL_E; rank <= WPN_LEVEL_S; rank++) {
		if (unit->wexp[kind] < sCombatArtRankExp[rank])
			continue;

		combat_art_add(&list, gpCombatArtRankDefaultTable->cid[kind][rank],
			       item, ITEMSLOT_INV0);
		combat_art_add(&list, gpCombatArtRankPTable[pid].cid[kind][rank],
			       item, ITEMSLOT_INV0);
		combat_art_add(&list, gpCombatArtRankJTable[jid].cid[kind][rank],
			       item, ITEMSLOT_INV0);
	}

	return &list;
}

void ListCombatArtTargets(struct Unit *unit, int item, u8 cid)
{
	int min = GetItemMinRange(item, unit);
	int max = GetItemMaxRangeForArt(unit, item, cid);
	int x = unit->x;
	int y = unit->y;

	if (max > 31)
		max = 31;

	if (min > max)
		min = max;

	gSubjectUnit = unit;

	BeginTargetList(x, y);
	MapFill(gMapRange, 0);
	MapIncInBoundedRange(x, y, min, max);
	ForEachUnitInRange(TryEnlistAttackUnitTarget);
	EnlistAttackObstacleTargets();
}

/*
 * Target list for a weapon that may only reach through an art: the weapon's
 * own range plus every art the weapon grants.  The art weapon menu uses it so
 * a short weapon that can still hit via an art starts target selection with
 * the far targets listed; the caller then picks the art for the first target.
 */
void ListWeaponAndArtTargets(struct Unit *unit, int item)
{
	struct CombatArtList *list = GetCombatArtListForItem(unit, item);
	int min = GetItemMinRange(item, unit);
	int max = GetItemMaxRange(item, unit);
	int x = unit->x;
	int y = unit->y;
	int i;

	for (i = 0; i < list->amt; i++) {
		int art_max = GetItemMaxRangeForArt(unit, item, list->ent[i].cid);

		if (art_max > max)
			max = art_max;
	}

	if (max > 31)
		max = 31;

	if (min > max)
		min = max;

	gSubjectUnit = unit;

	BeginTargetList(x, y);
	MapFill(gMapRange, 0);
	MapIncInBoundedRange(x, y, min, max);
	ForEachUnitInRange(TryEnlistAttackUnitTarget);
	EnlistAttackObstacleTargets();
}

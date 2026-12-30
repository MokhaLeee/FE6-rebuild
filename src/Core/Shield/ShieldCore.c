#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "battle.h"
#include "shield.h"

bool IsItemShield(int item)
{
	return gShieldTable[ITEM_IID(item)].enabled;
}

bool CanUnitEquipShield(const struct Unit *unit, int item)
{
	const struct ShieldInfo *info = &gShieldTable[ITEM_IID(item)];

	if (!info->enabled || !UNIT_IS_VALID(unit) || !GetItemUses(item))
		return false;

	return !info->pid || info->pid == UNIT_PID(unit);
}

int GetUnitShieldSlot(const struct Unit *unit)
{
	int i;

	if (!UNIT_IS_VALID(unit))
		return -1;

	for (i = 0; i < ITEMSLOT_INV_COUNT; i++)
		if (CanUnitEquipShield(unit, unit->items[i]))
			return i;

	return -1;
}

bool ShieldGrantsSkill(const struct ShieldInfo *shield, int sid)
{
	int i;

	if (!shield || !sid)
		return false;

	for (i = 0; i < (int)ARRAY_COUNT(shield->skills); i++)
		if (shield->skills[i] == sid)
			return true;

	return false;
}

void SetupBattleUnitShield(struct BattleUnit *bu, const struct Unit *unit)
{
	int slot = GetUnitShieldSlot(unit);

	bu->result.shield_broke = false;
	bu->shield_slot = slot < 0 ? 0 : slot;
	bu->shield_iid = slot < 0 ? 0 : ITEM_IID(unit->items[slot]);
}

int GetUnitShieldIid(const struct Unit *unit)
{
	int slot;

	if (unit == &gBattleUnitA.unit)
		return gBattleUnitA.shield_iid;
	if (unit == &gBattleUnitB.unit)
		return gBattleUnitB.shield_iid;

	slot = GetUnitShieldSlot(unit);
	return slot < 0 ? 0 : ITEM_IID(unit->items[slot]);
}

const struct ShieldInfo *GetUnitShield(const struct Unit *unit)
{
	int iid = GetUnitShieldIid(unit);

	return iid ? &gShieldTable[iid] : NULL;
}

void PreBattleCalcShieldBonus(struct BattleUnit *bu)
{
	const i8 *bonus = gShieldTable[bu->shield_iid].battle;

	bu->battle_attack += bonus[BATTLE_STATUS_ATK];
	bu->battle_defense += bonus[BATTLE_STATUS_DEF];
	bu->battle_speed += bonus[BATTLE_STATUS_AS];
	bu->battle_hit += bonus[BATTLE_STATUS_HIT];
	bu->battle_avoid += bonus[BATTLE_STATUS_AVO];
	bu->battle_crit += bonus[BATTLE_STATUS_CRIT];
	bu->battle_dodge += bonus[BATTLE_STATUS_DODGE];
	bu->battle_silencer += bonus[BATTLE_STATUS_SILENCER];
}

static void consume_shield(struct BattleUnit *bu, bool attacking)
{
	int slot = bu->shield_slot;
	const struct ShieldInfo *info = &gShieldTable[bu->shield_iid];
	u16 item;

	if (!bu->shield_iid || slot >= ITEMSLOT_INV_COUNT)
		return;
	if (!(attacking ? info->consume_on_attack : info->consume_on_defense))
		return;
	if (info->consume_on_hitted && (gBattleHitIt->attributes & BATTLE_HIT_ATTR_MISS))
		return;

	/* Only the battle copy changes. UpdateUnitFromBattle compacts it later. */
	item = bu->unit.items[slot];
	if (!item || ITEM_IID(item) != bu->shield_iid)
		return;

	bu->unit.items[slot] = GetItemAfterUse(item);
	if (!bu->unit.items[slot])
		bu->result.shield_broke = true;
}

void BattleHit_ConsumeShield(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	consume_shield(attacker, true);
	if (!(gBattleHitIt->attributes & BATTLE_HIT_ATTR_DEVIL))
		consume_shield(defender, false);
}

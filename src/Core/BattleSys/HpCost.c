#include "prelude.h"
#include "battle.h"
#include "item.h"
#include "gaiden-magic.h"

/*
 * Battle HP cost, after the fe8u cskillsys HpCost.c.
 *
 * A caster may pay HP for a hit.  The payment happens before the hit is
 * rolled, and the amount is recorded per hit in gBattleHitExpa[] so that the
 * banim can drop the HP bar by the cost ahead of the hit's own damage.
 *
 * The consumer is a weapon HP cost: weapons listed in gpWeaponHpCostList[]
 * charge their wielder HP on every hit (see BattleHit_CalcWeaponHpCost()).
 * CheckCanContinueAttack() and the attack menu refuse a hit the wielder cannot
 * pay for without dying.  The generic AddBattleHpCost() stays public, so a
 * future skill or spell can charge HP the same way.
 */

bool TryBattleHpCost(struct BattleUnit *bu, int hp_cost)
{
	/* Paying the whole pool would kill the caster, so the cost has to stay
	 * strictly below the current HP. */
	if (hp_cost >= bu->unit.hp)
		return false;

	return true;
}

bool CanUnitPayWeaponHpCost(struct Unit *unit, int item)
{
	int cost = gpWeaponHpCostList[GetItemIid(item)];

	/* Paying the whole pool would kill the wielder. */
	return cost < unit->hp;
}

/*
 * HP cost of the weapon this battle unit is currently holding, or 0.
 *
 * The slot decides which resource a hit spends: a gaiden book is paid in MP
 * (see BattleGenerateHit()), so it never has an HP cost even when the same
 * iid is listed in gpWeaponHpCostList[]; only an inventory weapon pays HP.
 */
int GetBattleUnitWeaponHpCost(struct BattleUnit *bu)
{
	if (!bu->weapon || IsGaidenMagicSlot(bu->weapon_inventory_slot))
		return 0;

	return gpWeaponHpCostList[GetItemIid(bu->weapon)];
}

bool AddBattleHpCost(struct BattleUnit *bu, int round, int hp_cost)
{
	if (hp_cost <= 0)
		return false;

	if (round < 0 || round >= BATTLE_HIT_MAX)
		return false;

	if (!TryBattleHpCost(bu, hp_cost))
		return false;

	bu->unit.hp -= hp_cost;
	gBattleHitExpa[round].hp_cost += hp_cost;

	return true;
}

/*
 * A weapon may make its wielder pay HP for each hit.  CheckCanContinueAttack()
 * gates the rounds on GetBattleUnitWeaponHpCost(), and the attack menu hides a
 * weapon that the unit cannot pay for, so a hit only goes through when the
 * wielder can pay it without dying.  The clamp below is the safety net for a
 * battle unit that was never gated (scripted battles and the like).
 */
void BattleHit_CalcWeaponHpCost(struct BattleUnit *attacker)
{
	int round = GetBattleHitRound(gBattleHitIt);
	int cost = GetBattleUnitWeaponHpCost(attacker);

	if (cost <= 0)
		return;

	if (cost >= attacker->unit.hp)
		cost = attacker->unit.hp - 1;

	if (cost > 0)
		AddBattleHpCost(attacker, round, cost);
}

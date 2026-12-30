#include "prelude.h"
#include "skill-sys.h"
#include "constants/skills.h"
#include "constants/iids.h"
#include "unit.h"
#include "item.h"
#include "battle.h"

/*
 * Effective battle stats, split out of battle.c after the fe8u cskillsys
 * BattleCalcReal.c.  This is the second half of the battle calc: it turns the
 * pre-battle numbers (battle_hit / battle_crit / ...) into the values the hit
 * loop actually rolls against.
 */

static int range_hit_penalty(struct BattleUnit *bu)
{
	if (bu != &gBattleUnitA || gBattleSt.range < 3 ||
	    (gBattleSt.flags & (BATTLE_FLAG_BALLISTA | BATTLE_FLAG_STATSONLY)) ||
	    (bu->weapon_attributes & ITEM_ATTR_STAFF))
		return 0;

	/* A carried ballista need not set the mounted ballista flag. */
	switch (ITEM_IID(bu->weapon_before)) {
	case IID_BALLISTA:
	case IID_LONGBALLISTA:
	case IID_KILLERBALLISTA:
		return 0;
	}

	if (BattleSkillTester(bu, SID_MagicEye))
		return 0;

	return 20 * (gBattleSt.range / 2);
}

static void ComputeBattleUnitEffectiveHitRate(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	attacker->battle_effective_hit = attacker->battle_hit - defender->battle_avoid;

	/* Initiator only, even when Vantage changes the order of the hits. */
	attacker->battle_effective_hit -= range_hit_penalty(attacker);

	if (attacker->battle_effective_hit > 100)
		attacker->battle_effective_hit = 100;

	if (attacker->battle_effective_hit < 0)
		attacker->battle_effective_hit = 0;
}

static void ComputeBattleUnitEffectiveCritRate(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	attacker->battle_effective_crit = attacker->battle_crit - defender->battle_dodge;

	if (attacker->battle_effective_crit < 0)
		attacker->battle_effective_crit = 0;

	/*
	 * CONFIG_DEBUG_CRIT_HIT forces the crit in BattleHit_CalcDamage(); mirror
	 * it here so the battle forecast and the stat screen agree with it.
	 */
#if CONFIG_DEBUG_CRIT_HIT
	attacker->battle_effective_crit = 100;
#endif
}

static void ComputeBattleUnitSpecialWeaponStats(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	if (attacker->weapon_attributes & ITEM_ATTR_LIGHTBRAND) {
		attacker->battle_attack = 10;
		defender->battle_defense = 0;

		attacker->battle_crit = 0;
		attacker->battle_effective_crit = 0;

		return;
	}

	if (GetItemWeaponEffect(attacker->weapon_before) == WEAPON_EFFECT_ECLIPSE) {
		attacker->battle_attack = defender->unit.hp - 1;

		if (attacker->battle_attack == 0)
			attacker->battle_attack = 1;

		defender->battle_defense = 0;

		attacker->battle_crit = 0;
		attacker->battle_effective_crit = 0;
	}
}

void ComputeBattleUnitEffectiveStats(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	ComputeBattleUnitEffectiveHitRate(attacker, defender);
	ComputeBattleUnitEffectiveCritRate(attacker, defender);
	ComputeBattleUnitSpecialWeaponStats(attacker, defender);
}

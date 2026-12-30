#include "prelude.h"
#include "shield.h"
#include "unit.h"
#include "battle.h"
#include "item.h"

#include "klib.h"
#include "str-mag.h"
#include "skill-sys.h"
#include "battle-damage.h"
#include "combat-art.h"
#include "constants/skills.h"

/*
 * `attacker` here is the unit whose defense is being computed, and
 * `defender` is the one whose attack lands on it.
 */
static void ComputeBattleUnitDefense(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	int status;

	if (IsMagicAttack(defender)) {
		/* res */
		status = attacker->terrain_resistance + attacker->unit.res;
	 } else {
		/* def */
		status = attacker->terrain_defense + attacker->unit.def;
	 }

	/*
	 * Sorcery Blade makes the target defend with whichever of DEF/RES is
	 * lower; Mystic Boost on the target ignores it.
	 */
	if (BattleSkillTester(defender, SID_SorceryBlade) &&
	    !BattleSkillTester(attacker, SID_MysticBoost)) {
		int def = attacker->terrain_defense + attacker->unit.def;
		int res = attacker->terrain_resistance + attacker->unit.res;

		status = (def < res) ? def : res;
	}

	attacker->battle_defense = status;
}

static void ComputeBattleUnitAttack(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	int status;
	bool effective = false;
	int effective_amplifier = 100;
	int effective_reduce = 0x100;

	status = GetItemMight(attacker->weapon);

	attacker->battle_attack = + attacker->advantage_bonus_damage;

	if (IsItemEffectiveAgainst(attacker->weapon, &defender->unit)) {
		effective = true;
		effective_amplifier = 300;
	} else if (IsCombatArtEffectiveAgainst(attacker, defender)) {
		/* The art's own effectiveness list is the fallback, like fe8u. */
		effective = true;
		effective_amplifier = 300;
	}

	if (effective) {
		status = k_udiv(status * effective_amplifier * 0x100, 100 * effective_reduce);
	}

	/* todo for WTA */
	status += attacker->advantage_bonus_damage;

	if (IsMagicAttack(attacker))
		status += attacker->unit.mag;
	else
		status += attacker->unit.pow;

	attacker->battle_attack = status;
}

static void ComputeBattleUnitSpeed(struct BattleUnit *attacker)
{
	int weight = GetItemWeight(attacker->weapon_before);

	weight -= attacker->unit.bonus_con;

	if (weight < 0)
		weight = 0;

	attacker->battle_speed = attacker->unit.spd - weight;

	if (attacker->battle_speed < 0)
		attacker->battle_speed = 0;
}

static void ComputeBattleUnitHitRate(struct BattleUnit *attacker)
{
	attacker->battle_hit = attacker->unit.skl*2 + GetItemHit(attacker->weapon) + attacker->unit.lck/2 + attacker->advantage_bonus_hit;
}

static void ComputeBattleUnitAvoidRate(struct BattleUnit *attacker)
{
	attacker->battle_avoid = attacker->battle_speed*2 + attacker->terrain_avoid + attacker->unit.lck;

	if (attacker->battle_avoid < 0)
		attacker->battle_avoid = 0;
}

static void ComputeBattleUnitCritRate(struct BattleUnit *attacker)
{
	attacker->battle_crit = GetItemCrit(attacker->weapon) + attacker->unit.skl/2;

	if (UNIT_ATTRIBUTES(&attacker->unit) & UNIT_ATTR_CRITBONUS)
		attacker->battle_crit += 30;
}

static void ComputeBattleUnitSilencerRate(struct BattleUnit *attacker)
{
	attacker->battle_silencer = 0;
}

static void ComputeBattleUnitDodgeRate(struct BattleUnit *attacker)
{
	attacker->battle_dodge = attacker->unit.lck;
}

static void PreBattleCalcEnd(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	if (attacker->battle_attack < 0)
		attacker->battle_attack = 0;

	if (attacker->battle_defense < 0)
		attacker->battle_defense = 0;

	if (attacker->battle_speed < 0)
		attacker->battle_speed = 0;

	if (attacker->battle_hit < 0)
		attacker->battle_hit = 0;

	if (attacker->battle_avoid < 0)
		attacker->battle_avoid = 0;

	if (attacker->battle_crit < 0)
		attacker->battle_crit = 0;

	if (attacker->battle_dodge < 0)
		attacker->battle_dodge = 0;

	if (attacker->battle_silencer < 0)
		attacker->battle_silencer = 0;
}

extern void PreBattleCalc_AttackerSkills(struct BattleUnit *attacker, struct BattleUnit *defender);
extern void PreBattleCalc_DefenderSkills(struct BattleUnit *attacker, struct BattleUnit *defender);
extern void PreBattleCalc_AuraEffect(struct BattleUnit *attacker, struct BattleUnit *defender);

void ComputeBattleUnitStats(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	/* init */
	ComputeBattleUnitDefense(attacker, defender);
	ComputeBattleUnitAttack(attacker, defender);
	ComputeBattleUnitSpeed(attacker);
	ComputeBattleUnitHitRate(attacker);
	ComputeBattleUnitAvoidRate(attacker);
	ComputeBattleUnitCritRate(attacker);
	ComputeBattleUnitDodgeRate(attacker);
	ComputeBattleUnitSilencerRate(attacker);

	/* Combat art stat corrections, before base damage and the skill loops. */
	PreBattleCalc_CombatArt(attacker, defender);
	PreBattleCalcShieldBonus(attacker);

	/*
	 * Base damage is initialized once for both directions, and must happen
	 * before the skill loops below start adding to GetBaseDmg().
	 */
	if (attacker == &gBattleUnitA)
		PreBattleCalcInit_BaseDamage(attacker, defender);

	/* calc loop */
	PreBattleCalc_AttackerSkills(attacker, defender);
	PreBattleCalc_DefenderSkills(attacker, defender);

	/*
	 * The aura scan runs after the per-skill loops, like the fe8u chain: it
	 * walks the neighbourhood once and leaves the counts for the aura skills
	 * that follow.
	 */
	PreBattleCalc_AuraEffect(attacker, defender);

	ComputeBattleUnitSupportBonuses(attacker, defender);

	/* end */
	PreBattleCalcEnd(attacker, defender);
}

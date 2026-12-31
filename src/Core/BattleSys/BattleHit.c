#include "prelude.h"
#include "shield.h"
#include "unit.h"
#include "item.h"
#include "map.h"
#include "random.h"
#include "battle.h"
#include "battle-damage.h"
#include "gaiden-magic.h"

#include "skill-sys.h"
#include "klib.h"
#include "combat-art.h"

#include "constants/combat-arts.h"
#include "constants/skills.h"

static bool BattleRandRoll2Rn(u16 threshold, bool simulationResult)
{
	if (gBattleSt.flags & BATTLE_FLAG_SIMULATE)
		return simulationResult;

	return RandRoll2Rn(threshold);
}

static bool BattleCheckTriangleAttack(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	SHOULD_BE_STATIC i8 SHOULD_BE_CONST adjacentLut[] = {
		-1,  0,
		 0, -1,
		+1,  0,
		 0, +1,
	};

	int i, count = 0;

	int triangleAttackAttr = UNIT_ATTRIBUTES(&attacker->unit) & UNIT_ATTR_TRIANGLE_ATTACK_ANY;

	int x = defender->unit.x;
	int y = defender->unit.y;

	int faction = UNIT_FACTION(&attacker->unit);

	gBattleSt.extra_unit_a = NULL;
	gBattleSt.extra_unit_b = NULL;

	for (i = 0; i < 4; ++i) {
		struct Unit *unit;

		int uid = gMapUnit[adjacentLut[i * 2 + 1] + y][adjacentLut[i * 2 + 0] + x];

		if (!uid)
			continue;

		unit = GetUnit(uid);

		if ((uid & 0xC0) != faction)
			continue;

		if (unit->status == UNIT_STATUS_SLEEP)
			continue;

		if (UNIT_ATTRIBUTES(unit) & triangleAttackAttr) {
			++count;

			if (!gBattleSt.extra_unit_a)
				gBattleSt.extra_unit_a = unit;
			else if (!gBattleSt.extra_unit_b)
				gBattleSt.extra_unit_b = unit;
		}
	}

	return count >= 2 ? TRUE : FALSE;
}

static void BattleUpdateBattleStats(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	gBattleSt.attack = attacker->battle_attack;
	gBattleSt.defense = defender->battle_defense;
	gBattleSt.hit = attacker->battle_effective_hit;
	gBattleSt.crit = attacker->battle_effective_crit;
}

static void BattleGenerateHitAttributes(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	gBattleSt.damage = 0;

	if (BattleRandRoll2Rn(gBattleSt.hit, TRUE) == FALSE) {
		gBattleHitIt->attributes |= BATTLE_HIT_ATTR_MISS;
		return;
	}

	gBattleSt.damage = BattleHit_CalcDamage(attacker, defender);

	if (gBattleSt.damage != 0)
		attacker->dealt_damage = TRUE;
}

static void BattleGenerateHitTriangleAttack(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	if (!(UNIT_ATTRIBUTES(&attacker->unit) & UNIT_ATTR_TRIANGLE_ATTACK_ANY))
		return;

	if (gBattleSt.range != 1)
		return;

	if (!(gBattleHitIt->info & BATTLE_HIT_INFO_BEGIN))
		return;

	if (attacker->unit.status == UNIT_STATUS_BERSERK)
		return;

	if (gBattleSt.flags & BATTLE_FLAG_ARENA)
		return;

	if (!BattleCheckTriangleAttack(attacker, defender))
		return;

	gBattleHitIt->attributes |= BATTLE_HIT_ATTR_TRIANGLE_ATTACK;

	gBattleSt.crit = 100;
	gBattleSt.hit  = 100;
}

/*
 * ManaBurn: every landed hit drains MP from the defender.  The drain goes into
 * the battle snapshot, so it already bites during the rest of the exchange (a
 * counter spell that cannot pay never lands); the usual battle-to-unit hook
 * writes the drained value back afterwards.  A miss drains nothing.
 */
static void BattleApplyManaBurn(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	int amount;

	if (!BattleSkillTester(attacker, SID_ManaBurn))
		return;

	amount = SKILL_EFF0(SID_ManaBurn);

	if (amount <= 0)
		return;

	if (defender->unit.mp < amount)
		amount = defender->unit.mp;

	if (amount > 0) {
		defender->unit.mp -= amount;
		gBattleHitIt->target_mp_cost += amount;
	}
}

/*
 * MpSiphon: a landed hit pays the attacker EFF0 percent of the damage it dealt,
 * capped at EFF1 points per hit.  The pool is the battle snapshot, so the gain
 * is already usable for the rest of the exchange and the battle-to-unit hook
 * carries it back; only damage actually dealt counts, so a Devil reversal pays
 * nothing.  The gain is clamped to the unit's MP cap like any other recovery.
 */
static void BattleApplyMpSiphon(struct BattleUnit *attacker, int damage)
{
	int amount, max;

	if (!BattleSkillTester(attacker, SID_MpSiphon))
		return;

	if (damage <= 0)
		return;

	amount = perc_of(damage, SKILL_EFF0(SID_MpSiphon));

	if (amount > SKILL_EFF1(SID_MpSiphon))
		amount = SKILL_EFF1(SID_MpSiphon);

	if (amount <= 0)
		return;

	max = GetUnitMaxMp(&attacker->unit);

	if (attacker->unit.mp + amount > max)
		amount = max - attacker->unit.mp;

	if (amount > 0) {
		attacker->unit.mp += amount;
		gBattleHitIt->mp_recover += amount;
	}
}

/*
 * HpDrain: a landed hit heals the attacker EFF0 percent of the damage it
 * dealt.  Unlike a HP steal weapon this is a skill, so the amount is capped
 * by the unit's own max HP and recorded on the hit; the HPSTEAL attribute
 * makes the banim play the resire bar (defender loses, attacker gains).
 */
static void BattleApplyHpDrain(struct BattleUnit *attacker, int damage)
{
	int amount, max;

	if (!BattleSkillTester(attacker, SID_HpDrain))
		return;

	if (damage <= 0)
		return;

	amount = perc_of(damage, SKILL_EFF0(SID_HpDrain));

	if (amount <= 0)
		return;

	max = GetUnitMaxHp(&attacker->unit);

	if (attacker->unit.hp + amount > max)
		amount = max - attacker->unit.hp;

	if (amount > 0) {
		attacker->unit.hp += amount;
		gBattleHitIt->hp_recover += amount;
		gBattleHitIt->attributes |= BATTLE_HIT_ATTR_HPSTEAL;
	}
}

static void BattleGenerateHitEffects(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	int devil_chance;

	attacker->wexp_gain++;

	devil_chance = GetDevilReversalChance(attacker->unit.level);

	if (!(gBattleHitIt->attributes & BATTLE_HIT_ATTR_MISS)) {
		switch (GetItemWeaponEffect(attacker->weapon)) {
		case WEAPON_EFFECT_POISON:
			defender->output_status = UNIT_STATUS_POISON;
			gBattleHitIt->attributes |= BATTLE_HIT_ATTR_POISON;

			break;

		case WEAPON_EFFECT_ECLIPSE:
			gBattleHitIt->attributes |= BATTLE_HIT_ATTR_ECLIPSE;
			break;
		}

		if (GetItemWeaponEffect(attacker->weapon) == WEAPON_EFFECT_DEVIL && (BattleRandRoll(devil_chance, FALSE))) {
			gBattleHitIt->attributes |= BATTLE_HIT_ATTR_DEVIL;

			attacker->unit.hp -= gBattleSt.damage;

			if (attacker->unit.hp < 0)
				attacker->unit.hp = 0;
		} else {
			if (gBattleSt.damage > defender->unit.hp)
				gBattleSt.damage = defender->unit.hp;

			defender->unit.hp -= gBattleSt.damage;

			if (defender->unit.hp < 0)
				defender->unit.hp = 0;

			BattleApplyMpSiphon(attacker, gBattleSt.damage);
			BattleApplyHpDrain(attacker, gBattleSt.damage);
		}

		if (GetItemWeaponEffect(attacker->weapon) == WEAPON_EFFECT_NOSFERATU) {
			int hp_before = attacker->unit.hp;

			attacker->unit.hp += gBattleSt.damage;

			if (attacker->unit.hp > attacker->unit.max_hp)
				attacker->unit.hp = attacker->unit.max_hp;

			gBattleHitIt->hp_recover += attacker->unit.hp - hp_before;
			gBattleHitIt->attributes |= BATTLE_HIT_ATTR_HPSTEAL;
		}

		BattleApplyManaBurn(attacker, defender);
	}

	gBattleHitIt->damage = gBattleSt.damage;
	BattleHit_ConsumeShield(attacker, defender);

	if (!(gBattleHitIt->attributes & BATTLE_HIT_ATTR_MISS) || attacker->weapon_attributes & (ITEM_ATTR_MAGIC | ITEM_ATTR_UNCOUNTERABLE)) {
		/* An art may spend several uses per hit; the vanilla path spends one. */
		int cost = GetCombatArtWeaponCost(attacker);

		while (cost-- > 0) {
			attacker->weapon = GetItemAfterUse(attacker->weapon);

			if (!attacker->weapon)
				break;
		}

		if (!attacker->weapon)
			attacker->weapon_broke = TRUE;
	}
}

static void BattleRecordHitResult(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	if (gBattleHitIt->attributes & BATTLE_HIT_ATTR_MISS)
		return;

	attacker->result.hit = TRUE;
	defender->result.foe_hit = TRUE;

	if (gBattleHitIt->attributes & BATTLE_HIT_ATTR_CRIT)
		attacker->result.crit = TRUE;
}

bool BattleGenerateHit(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	if (attacker == &gBattleUnitB)
		gBattleHitIt->info |= BATTLE_HIT_INFO_ACTORB;

	/*
	 * Gaiden magic is paid in MP, one hit at a time.  A unit that cannot
	 * pay never lands the hit and the exchange ends here, the same way the
	 * fe8u cskillsys HP cost does.
	 */
	if (IsGaidenMagicSlot(attacker->weapon_inventory_slot)) {
		int mp_cost = GetGaidenWeaponMpCost(&attacker->unit, attacker->weapon);

		if (!TryPayGaidenWeaponMpCost(&attacker->unit, attacker->weapon)) {
			gBattleHitIt->info |= BATTLE_HIT_INFO_FINISHES;
			gBattleHitIt++;
			return TRUE;
		}

		gBattleHitIt->mp_cost += mp_cost;
	}

	BattleUpdateBattleStats(attacker, defender);

	/*
	 * A weapon may charge its wielder HP for the hit.  Pay it before the
	 * hit is rolled (a miss still pays) and record it for the banim, which
	 * shows the bar drop first and then continues with the hit damage.
	 */
	BattleHit_CalcWeaponHpCost(attacker);

	BattleGenerateHitTriangleAttack(attacker, defender);
	BattleGenerateHitAttributes(attacker, defender);
	BattleGenerateHitEffects(attacker, defender);

	BattleRecordHitResult(attacker, defender);

	if (attacker->unit.hp == 0 || defender->unit.hp == 0) {
		attacker->wexp_gain++;

		gBattleHitIt->info |= BATTLE_HIT_INFO_FINISHES;

		if (gBattleUnitB.unit.hp == 0)
			gBattleHitIt->info |= BATTLE_HIT_INFO_KILLS_TARGET;

		if (defender->unit.hp == 0)
			attacker->result.foe_defeated = TRUE;

		if (attacker->unit.hp == 0)
			defender->result.foe_defeated = TRUE;

		gBattleHitIt++;
		return TRUE;
	}

	gBattleHitIt++;
	return FALSE;
}

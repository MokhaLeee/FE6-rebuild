#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "battle.h"
#include "gaiden-magic.h"
#include "str-mag.h"
#include "skill-sys.h"
#include "combat-art.h"

#include "constants/combat-arts.h"
#include "constants/skills.h"

#define BATTLE_FOLLOWUP_SPEED_THRESHOLD 4

/*
 * Battle order, after the fe8u cskillsys BattleOrder.c.
 *
 * Instead of the vanilla "actor round, target round, follow-up" nest, the
 * whole exchange is a four slot table: each slot is one round, ACT for the
 * actor and TAR for the target.  A mask (vantage / desperation / either
 * side doubling) selects the row.
 */
enum {
	NOP_ATTACK = 0,
	ACT_ATTACK = 1,
	TAR_ATTACK = 2,
};

enum {
	UNWIND_VANTAGE = 1 << 0,
	UNWIND_DESPERA = 1 << 1,
	UNWIND_DOUBLE_ACT = 1 << 2,
	UNWIND_DOUBLE_TAR = 1 << 3,
};

static u8 const BattleUnwindConfig[16][4] = {
	[0b0000] = { ACT_ATTACK, TAR_ATTACK, NOP_ATTACK, NOP_ATTACK },
	[0b0001] = { TAR_ATTACK, ACT_ATTACK, NOP_ATTACK, NOP_ATTACK },
	[0b0010] = { ACT_ATTACK, TAR_ATTACK, NOP_ATTACK, NOP_ATTACK },
	[0b0011] = { TAR_ATTACK, ACT_ATTACK, NOP_ATTACK, NOP_ATTACK },
	[0b0100] = { ACT_ATTACK, TAR_ATTACK, ACT_ATTACK, NOP_ATTACK },
	[0b0101] = { TAR_ATTACK, ACT_ATTACK, ACT_ATTACK, NOP_ATTACK },
	[0b0110] = { ACT_ATTACK, ACT_ATTACK, TAR_ATTACK, NOP_ATTACK },
	[0b0111] = { TAR_ATTACK, ACT_ATTACK, ACT_ATTACK, NOP_ATTACK },
	[0b1000] = { ACT_ATTACK, TAR_ATTACK, TAR_ATTACK, NOP_ATTACK },
	[0b1001] = { TAR_ATTACK, ACT_ATTACK, TAR_ATTACK, NOP_ATTACK },
	[0b1010] = { ACT_ATTACK, TAR_ATTACK, TAR_ATTACK, NOP_ATTACK },
	[0b1011] = { TAR_ATTACK, ACT_ATTACK, TAR_ATTACK, NOP_ATTACK },
	[0b1100] = { ACT_ATTACK, TAR_ATTACK, ACT_ATTACK, TAR_ATTACK },
	[0b1101] = { TAR_ATTACK, ACT_ATTACK, TAR_ATTACK, ACT_ATTACK },
	[0b1110] = { ACT_ATTACK, ACT_ATTACK, TAR_ATTACK, TAR_ATTACK },
	[0b1111] = { TAR_ATTACK, ACT_ATTACK, ACT_ATTACK, TAR_ATTACK },
};

static int BattleCheckBraveEffect(struct BattleUnit *attacker)
{
	if (!(attacker->weapon_attributes & ITEM_ATTR_BRAVE))
		return FALSE;

	gBattleHitIt->attributes |= BATTLE_HIT_ATTR_BRAVE;
	return TRUE;
}

static int GetBattleUnitHitCount(struct BattleUnit *attacker)
{
	int result = 1;

	result <<= BattleCheckBraveEffect(attacker);

	return result;
}

/*
 * Whether the unit may throw the next round.  Mirrors the fe8u cskillsys
 * CheckCanContinueAttack(): a gaiden book is paid in MP, an inventory weapon
 * with an HP cost may not be paid with the last HP, and a silenced unit
 * cannot keep casting magic.  Sleeping units already lost their weapon in
 * SetBattleUnitWeapon().
 */
static bool CheckCanContinueAttack(struct BattleUnit *bu)
{
	int hp_cost;

	if (!bu->weapon)
		return false;

	if (IsGaidenMagicSlot(bu->weapon_inventory_slot)) {
		if (bu->unit.mp < GetGaidenWeaponMpCost(&bu->unit, bu->weapon))
			return false;
	}

	/* An inventory weapon may charge HP on every hit (a gaiden book pays MP
	 * instead and is covered above).  Stop the round, and with it the
	 * follow-up, once the payment would take the last HP. */
	hp_cost = GetBattleUnitWeaponHpCost(bu);
	if (hp_cost > 0 && bu->unit.hp <= hp_cost)
		return false;

	if (bu->unit.status == UNIT_STATUS_SILENCED && IsMagicAttack(bu))
		return false;

	return true;
}

static bool BattleGenerateRoundHits(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	int i, count;
	u16 attrs;

	if (!CheckCanContinueAttack(attacker))
		return FALSE;

	attrs = gBattleHitIt->attributes;
	count = GetBattleUnitHitCount(attacker);

	for (i = 0; i < count; ++i) {
		gBattleHitIt->attributes |= attrs;

		if (BattleGenerateHit(attacker, defender))
			return TRUE;

		/* A gaiden caster may run out of MP mid-round. */
		if (!CheckCanContinueAttack(attacker))
			return FALSE;
	}

	return FALSE;
}

/*
 * Can actor take one more round against target?  fe8u cskillsys hangs its
 * double attack skills (Bold Fighter, Quick Riposte, ...) off this function;
 * the FE6 skill list has none of them yet, so only the speed rule is here.
 */
static bool CheckCanTwiceAttackOrder(struct BattleUnit *actor, struct BattleUnit *target)
{
	if (target->battle_speed > 250)
		return false;

	if (!actor->weapon)
		return false;

	if (GetItemWeaponEffect(actor->weapon_before) == WEAPON_EFFECT_ECLIPSE)
		return false;

	/*
	 * The art's own follow-up rule.  COMBART_DOUBLE_DISABLED is the zero value
	 * on purpose: an art that says nothing does not grant a follow-up.
	 */
	if (COMBART_VALID(actor->combat_art)) {
		switch (GetCombatArtInfo(actor->combat_art)->double_attack) {
		case COMBART_DOUBLE_DISABLED:
			return false;

		case COMBART_DOUBLE_FORCE_ENABLED:
			return true;

		case COMBART_DOUBLE_ENABLED:
		default:
			break;
		}
	}

	return (actor->battle_speed - target->battle_speed) >= BATTLE_FOLLOWUP_SPEED_THRESHOLD;
}

/*
 * Does the target get to strike first?  Vantage: the defender at or below
 * the HP threshold pre-empts the actor.  The threshold is a percentage of
 * max HP, so the comparison stays integer-only.
 */
static bool CheckVantageOrder(struct BattleUnit *bu)
{
	if (!BattleSkillTester(bu, SID_Vantage))
		return false;

	return bu->unit.hp * 100 <=
		bu->unit.max_hp * SKILL_EFF0(SID_Vantage);
}

bool BattleGetFollowUpOrder(struct BattleUnit **attacker, struct BattleUnit **defender)
{
	if (CheckCanTwiceAttackOrder(&gBattleUnitA, &gBattleUnitB)) {
		*attacker = &gBattleUnitA;
		*defender = &gBattleUnitB;
		return true;
	}

	if (CheckCanTwiceAttackOrder(&gBattleUnitB, &gBattleUnitA)) {
		*attacker = &gBattleUnitB;
		*defender = &gBattleUnitA;
		return true;
	}

	return false;
}

void BattleUnwind(void)
{
	int i, ret;
	u8 round_mask = 0;
	u8 attacked = 0;
	u8 const *config;

	ClearBattleHits();
	gBattleHitIt->info |= BATTLE_HIT_INFO_BEGIN;

	/*
	 * Vantage lets the low-HP target pre-empt the actor; the two double
	 * attack bits come from the speed rule.  Desperation stays unconnected.
	 */
	if (CheckVantageOrder(&gBattleUnitB))
		round_mask |= UNWIND_VANTAGE;

	if (CheckCanTwiceAttackOrder(&gBattleUnitA, &gBattleUnitB))
		round_mask |= UNWIND_DOUBLE_ACT;

	if (CheckCanTwiceAttackOrder(&gBattleUnitB, &gBattleUnitA))
		round_mask |= UNWIND_DOUBLE_TAR;

	config = BattleUnwindConfig[round_mask];

	for (i = 0; i < 4; i++) {
		if (config[i] == ACT_ATTACK) {
			if (!CheckCanContinueAttack(&gBattleUnitA))
				continue;
		} else if (config[i] == TAR_ATTACK) {
			if (!CheckCanContinueAttack(&gBattleUnitB))
				continue;
		} else {
			break;
		}

		/*
		 * ACT_ATTACK / TAR_ATTACK are 1 / 2, so config[i] doubles as the
		 * "this side has already fought" bit of `attacked`.
		 *
		 * A side's second round is its follow-up round; the target's
		 * first round is the retaliate round.  Set the flag before the
		 * round is generated so that it lands on that round's first
		 * hit, the way the vanilla rounds were marked.
		 */
		if (attacked & config[i])
			gBattleHitIt->attributes |= BATTLE_HIT_ATTR_FOLLOWUP;
		else if (config[i] == TAR_ATTACK)
			gBattleHitIt->attributes |= BATTLE_HIT_ATTR_RETALIATE;

		attacked |= config[i];

		if (config[i] == TAR_ATTACK)
			ret = BattleGenerateRoundHits(&gBattleUnitB, &gBattleUnitA);
		else
			ret = BattleGenerateRoundHits(&gBattleUnitA, &gBattleUnitB);

		if (ret)
			break;
	}

	gBattleHitIt->info |= BATTLE_HIT_INFO_END;
}

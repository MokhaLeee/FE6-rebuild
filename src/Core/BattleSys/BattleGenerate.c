#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "bm.h"
#include "arena.h"
#include "action.h"
#include "battle.h"
#include "save_stats.h"

#include "skill-sys.h"
#include "combat-art.h"

#include "constants/combat-arts.h"
#include "constants/terrains.h"

/*
 * Battle entry points, split out of battle.c after the fe8u cskillsys
 * BattleGenerate.c.  Simulation / real and the ballista variants all funnel
 * through BattleGenerate(), which is where the pre-battle calc, the effective
 * stat calc and the hit loop (BattleUnwind) meet.
 */

static void ComputeBattleObstacleStats(void)
{
	gBattleUnitA.battle_effective_hit = 100;
	gBattleUnitA.battle_effective_crit = 0;

	gBattleUnitB.battle_speed = 0xFF;
	gBattleUnitB.previous_hp = gBattleUnitB.unit.hp;
	gBattleUnitB.previous_mp = gBattleUnitB.unit.mp;

	gBattleUnitB.advantage_bonus_hit = 0;
	gBattleUnitB.advantage_bonus_damage = 0;
}

static void BattleGenerate(struct Unit *instigator, struct Unit *target)
{
	ComputeBattleUnitStats(&gBattleUnitA, &gBattleUnitB);
	ComputeBattleUnitStats(&gBattleUnitB, &gBattleUnitA);

	ComputeBattleUnitEffectiveStats(&gBattleUnitA, &gBattleUnitB);
	ComputeBattleUnitEffectiveStats(&gBattleUnitB, &gBattleUnitA);

	if (target == NULL)
		ComputeBattleObstacleStats();

	BattleUnwind();
}

/*
 * Combat art of the action's initiator, or CID_NONE.
 *
 * The art rides in gAction, so it survives a suspend and cannot leak into an
 * unrelated battle: both the initiator id and the art itself are checked, and
 * only the real battle consumes it.  The forecast runs as a simulation and
 * must keep reading it.
 */
static int battle_actor_art(struct Unit *instigator)
{
	if (!COMBART_VALID(gAction.combat_art))
		return CID_NONE;

	if (gAction.instigator != (u8)instigator->id)
		return CID_NONE;

	return gAction.combat_art;
}

static int battle_take_actor_art(struct Unit *instigator)
{
	int cid = battle_actor_art(instigator);

	if (cid != CID_NONE)
		gAction.combat_art = CID_NONE;

	return cid;
}

/*
 * A combat art is paid once per attack, before the first hit, on the battle
 * copy that battle_to_unit_hook() writes back.  MP cannot drop while target
 * selection is open, so the only way to get here without enough MP is a
 * scripted battle: drop the art rather than hand out a free technique, so the
 * exchange runs as a plain attack with plain numbers.
 *
 * Returns the price that was paid (0 when no art was pending or it was
 * dropped).
 */
static int battle_charge_combat_art(struct BattleUnit *bu)
{
	int cost;

	if (!COMBART_VALID(bu->combat_art))
		return 0;

	cost = GetCombatArtMpCost(&bu->unit, bu->combat_art);

	if (!TryPayCombatArtMpCost(&bu->unit, bu->combat_art)) {
		bu->combat_art = CID_NONE;
		return 0;
	}

	return cost;
}

/*
 * Hand the price to the banim MP gauge.  The bar starts from previous_mp,
 * which InitBattleUnit() copied before the payment, and this stage walks it
 * down, so the cost has to ride the side that pays: the first hit that side
 * threw, not simply hit 0 (a vantage puts the defender first).
 */
static void battle_attach_art_mp_cost(int cost)
{
	struct BattleHit *hit;

	if (cost <= 0)
		return;

	for (hit = gBattleHits; !(hit->info & BATTLE_HIT_INFO_END); hit++) {
		if (!(hit->info & BATTLE_HIT_INFO_ACTORB)) {
			hit->mp_cost = cost;
			return;
		}
	}
}

static void BattleGenerateSimulationInternal(struct Unit *instigator, struct Unit *target, int x, int y, int item_slot)
{
	InitBattleUnit(&gBattleUnitA, instigator);
	InitBattleUnit(&gBattleUnitB, target);

	/*
	 * Both battle units are ready; take the skill snapshot (Nihil included)
	 * before SetBattleUnitWeapon(), which may query skills.
	 */
	SetupBattleSkillList();

	/* Must be set before SetBattleUnitWeapon(): range and magic read it. */
	gBattleUnitA.combat_art = battle_actor_art(instigator);

	gBattleUnitA.unit.x = x;
	gBattleUnitA.unit.y = y;

	gBattleSt.range = RECT_DISTANCE(
		gBattleUnitA.unit.x, gBattleUnitA.unit.y,
		gBattleUnitB.unit.x, gBattleUnitB.unit.y);

	if (gBattleSt.flags & BATTLE_FLAG_BALLISTA)
		SetBattleUnitWeaponBallista(&gBattleUnitA);
	else
		SetBattleUnitWeapon(&gBattleUnitA, item_slot);

	SetBattleUnitWeapon(&gBattleUnitB, -1);

	BattleInitTargetCanCounter();
	BattleApplyWeaponTriangleEffect(&gBattleUnitA, &gBattleUnitB);

	SetBattleUnitTerrainBonusesAuto(&gBattleUnitA);
	SetBattleUnitTerrainBonusesAuto(&gBattleUnitB);

	BattleGenerate(instigator, target);
}

/*
 * The unit attack menu can park a gaiden book in gAction.item_slot.  Only
 * that range is trusted, so a slot left over from an earlier action can
 * never change which weapon an ordinary attack uses.
 */
static int battle_actor_slot(void)
{
	int slot = gAction.item_slot;

	/*
	 * Consume the selection: the slot describes this battle only.  A value
	 * left behind would be picked up by an unrelated battle, and the AI
	 * never writes item_slot itself.
	 */
	gAction.item_slot = 0;

	if (slot >= ITEMSLOT_GAIDEN_BMAG1 && slot <= ITEMSLOT_GAIDEN_WMAG7)
		return slot;

	return -1;
}

static void BattleGenerateRealInternal(struct Unit *instigator, struct Unit *target)
{
	int art_cost;

	InitBattleUnit(&gBattleUnitA, instigator);
	InitBattleUnit(&gBattleUnitB, target);

	/*
	 * Both battle units are ready; take the skill snapshot (Nihil included)
	 * before SetBattleUnitWeapon(), which may query skills.
	 */
	SetupBattleSkillList();

	/* Consumed: a left-behind art would be picked up by an unrelated battle. */
	gBattleUnitA.combat_art = battle_take_actor_art(instigator);

	/*
	 * The art's MP price, paid once.  Dropping an unaffordable art here also
	 * drops its stat corrections, so the exchange stays consistent.
	 */
	art_cost = battle_charge_combat_art(&gBattleUnitA);

	gBattleSt.range = RECT_DISTANCE(
		gBattleUnitA.unit.x, gBattleUnitA.unit.y,
		gBattleUnitB.unit.x, gBattleUnitB.unit.y);

	if (gBattleSt.flags & BATTLE_FLAG_BALLISTA)
		SetBattleUnitWeaponBallista(&gBattleUnitA);
	else
		SetBattleUnitWeapon(&gBattleUnitA, battle_actor_slot());

	SetBattleUnitWeapon(&gBattleUnitB, -1);

	BattleInitTargetCanCounter();
	BattleApplyWeaponTriangleEffect(&gBattleUnitA, &gBattleUnitB);

	SetBattleUnitTerrainBonusesAuto(&gBattleUnitA);
	SetBattleUnitTerrainBonusesAuto(&gBattleUnitB);

	BattleGenerate(instigator, target);

	battle_attach_art_mp_cost(art_cost);

	BattleUnitTargetCheckCanCounter(&gBattleUnitB);
	BattleUnitTargetSetEquippedWeapon(&gBattleUnitB);

	if (gBattleUnitB.unit.id != 0)
	{
		BattleApplyExpGains();
		PidStatsUpdateFromBattleOutcome();
		PidStatsAddBattle(instigator);
		PidStatsAddBattle(target);
	}
}

void BattleGenerateSimulation(struct Unit *instigator, struct Unit *target, int x, int y, int item_slot)
{
	if (x < 0 && y < 0) {
		x = instigator->x;
		y = instigator->y;
	}

	gBattleSt.flags = BATTLE_FLAG_SIMULATE;
	BattleGenerateSimulationInternal(instigator, target, x, y, item_slot);
}

void BattleGenerateReal(struct Unit *instigator, struct Unit *target)
{
	gBattleSt.flags = BATTLE_FLAG_REAL;
	BattleGenerateRealInternal(instigator, target);
}

void BattleGenerateBallistaSimulation(struct Unit *instigator, struct Unit *target, int x, int y)
{
	gBattleSt.flags = BATTLE_FLAG_SIMULATE | BATTLE_FLAG_BALLISTA;
	BattleGenerateSimulationInternal(instigator, target, x, y, 0);
}

void BattleGenerateBallistaReal(struct Unit *instigator, struct Unit *target)
{
	gBattleSt.flags = BATTLE_FLAG_REAL | BATTLE_FLAG_BALLISTA;
	BattleGenerateRealInternal(instigator, target);
}

void BattleGenerateArena(struct Unit *unit)
{
	struct Unit *target = gArenaSt.opponent;

	int just_resumed = gBmSt.just_resumed;

	gBattleSt.flags = BATTLE_FLAG_REAL | BATTLE_FLAG_ARENA;

	InitBattleUnit(&gBattleUnitA, unit);
	InitBattleUnit(&gBattleUnitB, target);

	if (gAction.extra != 0) {
		gBattleUnitB.unit.hp = gAction.extra;
		gBattleUnitB.previous_hp = gAction.extra;
	}

	gBattleSt.range = gArenaSt.range;

	gBattleUnitB.unit.x = gBattleUnitA.unit.x + gArenaSt.range;
	gBattleUnitB.unit.y = gBattleUnitA.unit.y;

	/* Both sides are ready; take the skill snapshot (Nihil included). */
	SetupBattleSkillList();

	SetBattleUnitWeapon(&gBattleUnitA, ITEMSLOT_ARENA_PLAYER);
	SetBattleUnitWeapon(&gBattleUnitB, ITEMSLOT_ARENA_OPPONENT);

	BattleApplyWeaponTriangleEffect(&gBattleUnitA, &gBattleUnitB);

	gAction.suspend_point = SUSPEND_POINT_DURING_ARENA;
	// WriteSuspendSave(SAVE_SUSPEND);

	SetBattleUnitTerrainBonusesAuto(&gBattleUnitA);
    SetBattleUnitTerrainBonuses(&gBattleUnitB, TERRAIN_ARENA_08);

	BattleGenerate(unit, target);

	if (gBattleUnitB.unit.hp == 0)
		BattleApplyExpGains();

	UpdateUnitDuringBattle(unit, &gBattleUnitA);

	if (!just_resumed || (gBattleUnitB.unit.hp == 0))
		PidStatsUpdateFromBattleOutcome();

	BattlePrintDebugUnitInfo(&gBattleUnitA, &gBattleUnitB);
}

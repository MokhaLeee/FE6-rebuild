#ifndef BATTLE_H
#define BATTLE_H

#include "prelude.h"

#include "unit.h"

// Flag values for BattleSt::flags
enum {
	BATTLE_FLAG_REAL = (1 << 0),
	BATTLE_FLAG_SIMULATE = (1 << 1),
	BATTLE_FLAG_STATSONLY = (1 << 2),
	BATTLE_FLAG_BALLISTA = (1 << 3),
	BATTLE_FLAG_PROMOTE = (1 << 4),
	BATTLE_FLAG_ARENA = (1 << 5),
	BATTLE_FLAG_REFRESH = (1 << 6),
	BATTLE_FLAG_MAPANIMS = (1 << 7),
};

// BattleHit::attributes
enum {
	BATTLE_HIT_ATTR_CRIT	  = (1 << 0),
	BATTLE_HIT_ATTR_MISS	  = (1 << 1),
	BATTLE_HIT_ATTR_FOLLOWUP  = (1 << 2),
	BATTLE_HIT_ATTR_RETALIATE = (1 << 3),
	BATTLE_HIT_ATTR_BRAVE	 = (1 << 4),
	BATTLE_HIT_ATTR_5		 = (1 << 5), // unused?
	BATTLE_HIT_ATTR_POISON	= (1 << 6),
	BATTLE_HIT_ATTR_DEVIL	 = (1 << 7),
	BATTLE_HIT_ATTR_HPSTEAL   = (1 << 8),
	BATTLE_HIT_ATTR_ECLIPSE   = (1 << 9),
	BATTLE_HIT_ATTR_TRIANGLE_ATTACK = (1 << 10),
	BATTLE_HIT_ATTR_GREATSHLD = (1 << 11),
};

// BattleHit::info
enum {
	#define BATTLE_HIT_INFO_ACTOR(n) ((n) << 3)

	BATTLE_HIT_INFO_BEGIN		= (1 << 0),
	BATTLE_HIT_INFO_FINISHES	 = (1 << 1),
	BATTLE_HIT_INFO_KILLS_TARGET = (1 << 2),
	BATTLE_HIT_INFO_ACTORB	   = (1 << 3),
	BATTLE_HIT_INFO_END		  = (1 << 7),
};

struct BattleSt {
	/* 00 */ u8 range;
	/* 01 */ u8 flags;
	/* 02 */ i16 damage;
	/* 04 */ i16 attack;
	/* 06 */ i16 defense;
	/* 08 */ i16 hit;
	/* 0A */ i16 crit;
	/* 0C */ struct Unit *extra_unit_a;
	/* 10 */ struct Unit *extra_unit_b;
};

/**
 * Per-battle scratch for skill effects.  Reset by InitBattleUnit(),
 * written once by the battle flow and read afterwards (e.g. from a
 * post-action hook).  Keep it to neutral battle facts: per-skill
 * bookkeeping belongs with that skill, not in here.
 */
struct BattleUnitResult {
	u16 foe_defeated : 1;	/* the opposing unit died in this battle */
	u16 hit : 1;		/* this unit landed at least one hit */
	u16 foe_hit : 1;	/* this unit took at least one hit */
	u16 crit : 1;		/* this unit landed at least one critical */
	u16 shield_broke : 1;
};

struct BattleUnit {
	/* 00 */ struct Unit unit;

	/* 48 */ u16 weapon;
	/* 4A */ u16 weapon_before;
	/* 4C */ u16 weapon_attributes;
	/* 4E */ u8 weapon_kind;
	/* 4F */ u8 weapon_inventory_slot;
	/* 50 */ bool8 has_inventory_weapon;

	/* 51 */ i8 advantage_bonus_hit;
	/* 52 */ i8 advantage_bonus_damage;

	/* 53 */ u8 terrain;
	/* 54 */ i8 terrain_defense;
	/* 55 */ i8 terrain_avoid;
	/* 56 */ i8 terrain_resistance;

	/* CHAX */
	/* 57 */ i8 battle_silencer;

	/* 58 */ i16 battle_attack;
	/* 5A */ i16 battle_defense;
	/* 5C */ i16 battle_speed;
	/* 5E */ i16 battle_hit;
	/* 60 */ i16 battle_avoid;
	/* 62 */ i16 battle_effective_hit;
	/* 64 */ i16 battle_crit;
	/* 66 */ i16 battle_dodge;
	/* 68 */ i16 battle_effective_crit;

	/* 6A */ i8 exp_gain;
	/* 6B */ i8 output_status;
	/* 6C */ i8 previous_level;
	/* 6D */ i8 previous_exp;
	/* 6E */ i8 previous_hp;

	/* 6F */ i8 change_hp;
	/* 70 */ i8 change_pow;
	/* 71 */ i8 change_skl;
	/* 72 */ i8 change_spd;
	/* 73 */ i8 change_def;
	/* 74 */ i8 change_res;
	/* 75 */ i8 change_lck;
	/* 76 */ i8 change_con;

	/* 77 */ i8 wexp_gain;
	/* 78 */ bool8 dealt_damage;
	/* 79 */ bool8 weapon_broke;
	/* 7A */ bool8 has_item_effect_target;

	/* CHAX */
	/* 7B */ i8 change_mag;

	u32 skills_bitfile[0x400 / 32];

	/* FC */ struct BattleUnitResult result;

	/* FE */ u8 previous_mp;	/* MP pool before the battle, for the banim bar */

	/* Set before SetBattleUnitWeapon() and cleared by InitBattleUnit(). */
	/* FF */ u8 combat_art;

	/* Keep the opening shield even after its last use. */
	/* 100 */ u8 shield_iid;  /* Zero means no shield. */
	/* 101 */ u8 shield_slot; /* Zero-based inventory slot. */
};

void BattleApplyGameStateUpdates(void);
void BattleGenerateSimulation(struct Unit *unit, struct Unit *target, int x, int y, int item_slot);
void BattleGenerateReal(struct Unit *instigator, struct Unit *target);
void BattleGenerateBallistaSimulation(struct Unit *unit, struct Unit *target, int x, int y);
void BattleGenerateBallistaReal(struct Unit *instigator, struct Unit *target);
void BattleGenerateDisplayStats(struct Unit *unit, i8 item_slot);
void BattleGenerateDisplayStatsArt(struct Unit *unit, i8 item_slot, u8 cid);
bool BattleRandRoll(u16 threshold, bool simResult);
int GetDevilReversalChance(int level);
void InitBattleUnit(struct BattleUnit *bu, struct Unit *unit);
void InitBattleUnitWithoutBonuses(struct BattleUnit *bu, struct Unit *unit);
void SetBattleUnitTerrainBonusesAuto(struct BattleUnit *bu);
void SetBattleUnitTerrainBonuses(struct BattleUnit *bu, int terrain);
int GetItemFromSlot(struct Unit *unit, int item_slot);
void SetBattleUnitWeapon(struct BattleUnit *bu, int item_slot);
void SetBattleUnitWeaponBallista(struct BattleUnit *bu);
void BattleInitTargetCanCounter(void);
void BattleUnitTargetSetEquippedWeapon(struct BattleUnit *bu);
void BattleUnitTargetCheckCanCounter(struct BattleUnit *bu);
void ComputeBattleUnitBaseDefense(struct BattleUnit *bu);
void ComputeBattleUnitStats(struct BattleUnit *attacker, struct BattleUnit *defender);
void ComputeBattleUnitEffectiveStats(struct BattleUnit *attacker, struct BattleUnit *defender);
void BattleApplyWeaponTriangleEffect(struct BattleUnit *attacker, struct BattleUnit *defender);
void ComputeBattleUnitSupportBonuses(struct BattleUnit *attacker, struct BattleUnit *defender);
void ClearBattleHits(void);
void BattleUnwind(void);
bool BattleGetFollowUpOrder(struct BattleUnit ** attacker, struct BattleUnit ** defender);
bool BattleGenerateHit(struct BattleUnit *attacker, struct BattleUnit *defender);
void BattleApplyExpGains(void);
void BattleApplyItemExpGains(void);
void BattleApplyMiscActionExpGains(void);
int GetStatIncrease(int growth);
int GetAutoleveledStatIncrease(int growth, int levelCount);
void CheckBattleUnitLevelUp(struct BattleUnit *bu);
void UnitPromote(struct Unit *unit, int jid);
void GenerateBattleUnitStatGainsComparatively(struct BattleUnit *bu, struct Unit *unit);
void CheckBattleUnitStatCaps(struct Unit *unit, struct BattleUnit *bu);
int GetBattleUnitUpdatedWeaponExp(struct BattleUnit *bu);
bool HasBattleUnitGainedWeaponLevel(struct BattleUnit *bu);
void UpdateUnitFromBattle(struct Unit *unit, struct BattleUnit *bu);
void UpdateUnitDuringBattle(struct Unit *unit, struct BattleUnit *bu);
void ClearBattleGlobalState(void);
void InitObstacleBattleUnit(void);
void BeginBattleAnimations(void);

enum AnimConfType {
	PLAY_ANIMCONF_ON = 0,
	PLAY_ANIMCONF_OFF = 1,
	PLAY_ANIMCONF_SOLO_ANIM = 2,
	PLAY_ANIMCONF_ON_UNIQUE_BG = 3,
};

int GetBattleAnimType(void);
void BattleInitItemEffect(struct Unit *instigator, int item_slot);
void BattleInitItemEffectTarget(struct Unit *unit);
void BattleApplyMiscAction(ProcPtr proc);
void BattleApplyItemEffect(ProcPtr proc);
int GetOffensiveStaffAccuracy(struct Unit *unit, struct Unit *target);
void BattleGenerateArena(struct Unit *unit);
void BattlePrintDebugUnitInfo(struct BattleUnit *actor, struct BattleUnit *target);
bool BattleIsTriangleAttack(void);
bool DidBattleUnitBreakWeapon(struct BattleUnit *bu);

extern struct BattleSt gBattleSt;

extern struct BattleUnit gBattleUnitA;
extern struct BattleUnit gBattleUnitB;

static inline bool IsBattleActor(const struct BattleUnit *bu)
{
	return !!(bu == &gBattleUnitA);
}

/*
 * One battle hit.  The first three fields are the kernel hit record; the
 * trailing fields are the per-hit side data the battle animations read back
 * through the round index (gBattleHitIt - gBattleHits), so a bar can move by
 * the resource change of the hit it is playing.
 *
 *   sid_actor / sid_target  skill ids of the round (see EfxSkkill.c)
 *   hp_cost        HP this hit's attacker paid before the hit (weapon HP cost)
 *   hp_recover     HP this hit's attacker gained (Nosferatu)
 *   mp_cost        MP this hit's attacker paid (gaiden magic)
 *   mp_recover     MP this hit's attacker gained (MpSiphon)
 *   target_mp_cost MP this hit's defender lost (ManaBurn)
 */
struct BattleHit {
	u16 attributes;
	u8 info;
	i8 damage;

	u16 sid_actor;
	u16 sid_target;
	u8 hp_cost;
	u8 hp_recover;
	u8 mp_cost;
	u8 mp_recover;
	u8 target_mp_cost;
};

#define BATTLE_HIT_MAX 20

extern struct BattleHit gBattleHits[];
extern struct BattleHit *gBattleHitIt;

void BattleHitAdvance(void);
void BattleHitTerminate(void);

/*
 * HP cost: an attacker may pay HP for a hit (fe8u cskillsys charges gaiden
 * magic this way).  The cost is paid before the hit is rolled and recorded on
 * gBattleHits[round].hp_cost so that the banim can drop the HP bar by the
 * cost before the hit's own damage.
 */
bool TryBattleHpCost(struct BattleUnit *bu, int hp_cost);
bool AddBattleHpCost(struct BattleUnit *bu, int round, int hp_cost);

/* HP paid per hit when attacking with a listed weapon, indexed by iid.
 * 0 means the weapon is free.  The table itself lives in the user data area,
 * so read it through the reloc cell and never take the table's address. */
extern u8 const *const gpWeaponHpCostList;

/* Charge the attacker's weapon HP cost for the current hit, if any. */
void BattleHit_CalcWeaponHpCost(struct BattleUnit *attacker);

/* True when the unit can pay one hit of the weapon's HP cost, i.e. the cost
 * stays strictly below the current HP.  Used to gate the attack menu and each
 * battle round, the same way gaiden magic gates on its MP. */
bool CanUnitPayWeaponHpCost(struct Unit *unit, int item);

/* HP cost of the weapon this battle unit is holding, or 0.  A gaiden book pays
 * MP instead, so it never reports an HP cost. */
int GetBattleUnitWeaponHpCost(struct BattleUnit *bu);

static inline int GetBattleHitRound(struct BattleHit *it)
{
	return it - gBattleHits;
}

#define CanBattleUnitGainExp(bu) ((bu)->unit.exp != 0xFF)

#endif // BATTLE_H

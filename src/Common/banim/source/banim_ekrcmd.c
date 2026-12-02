#include "prelude.h"
#include "banim.h"
#include "item.h"
#include "unit.h"
#include "battle.h"
#include "faction.h"
#include "hacks/str-mag.h"
#include "constants/iids.h"
#include "constants/banims.h"

const u16 RoundTypes_NormalPhy[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_HIT_CLOSE,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_HIT_CLOSE,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_HIT_CLOSE
};

const u16 RoundTypes_MissedPhy[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_MISS_CLOSE,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_MISS_CLOSE,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_MISS_CLOSE
};

const u16 RoundTypes_CriticalPhy[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_CRIT_CLOSE,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_CRIT_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_CRIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_CRIT_CLOSE,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_CRIT_CLOSE
};

const u16 RoundTypes_TargetMiss[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_TAKING_MISS_CLOSE,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_TAKING_MISS_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_TAKING_MISS_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_TAKING_MISS_CLOSE,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_TAKING_MISS_CLOSE
};

const u16 RoundTypes_TargetHitted[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_TAKING_HIT_CLOSE,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_TAKING_HIT_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_TAKING_HIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_TAKING_HIT_CLOSE,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_TAKING_HIT_CLOSE
};

const u16 RoundTypes_NormalMag[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_HIT_CLOSE,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_HIT_CLOSE
};

const u16 RoundTypes_CriticalMag[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_CRIT_FAR,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_CRIT_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_CRIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_CRIT_CLOSE,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_CRIT_CLOSE
};

const u16 RoundTypes_Dragon1[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_HIT_CLOSE,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_HIT_CLOSE,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_HIT_CLOSE,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_INVALID,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_INVALID
};

const u16 RoundTypes_Dragon2[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_NONCRIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_INVALID,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_INVALID
};

const u16 RoundTypes_Dragon3[EKR_DISTANCE_MAX] = {
	[EKR_DISTANCE_CLOSE]       = ANIM_ROUND_CRIT_FAR,
	[EKR_DISTANCE_FAR]         = ANIM_ROUND_CRIT_FAR,
	[EKR_DISTANCE_FARFAR]      = ANIM_ROUND_CRIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT]  = ANIM_ROUND_INVALID,
	[EKR_DISTANCE_PROMOTION]   = ANIM_ROUND_INVALID
};

const u8 BanimDefaultStandingTypes[5] = {
	[EKR_DISTANCE_FAR]        = ANIM_ROUND_TAKING_HIT_FAR,
	[EKR_DISTANCE_FARFAR]     = ANIM_ROUND_TAKING_HIT_FAR,

#if CONFIG_BANIM_ENTRY_FIX
	/**
	 * put entry to mode9, default as mode10
	 */
	[EKR_DISTANCE_CLOSE]      = ANIM_ROUND_TAKING_HIT_FAR,
	[EKR_DISTANCE_MONOCOMBAT] = ANIM_ROUND_TAKING_HIT_FAR,
	[EKR_DISTANCE_PROMOTION]  = ANIM_ROUND_TAKING_HIT_FAR
#else
	[EKR_DISTANCE_CLOSE]      = ANIM_ROUND_TAKING_HIT_CLOSE,
	[EKR_DISTANCE_MONOCOMBAT] = ANIM_ROUND_TAKING_HIT_CLOSE,
	[EKR_DISTANCE_PROMOTION]  = ANIM_ROUND_TAKING_HIT_CLOSE
#endif
};

const u8 BanimDefaultModeConfig[ANIM_ROUND_MAX * 4] = {
	/**
	 * 00: front mode
	 * 01: front priority
	 * 02: back mode
	 * 03: back priority
	*/

	/* ANIM_ROUND_HIT_CLOSE */
	BANIM_MODE_NORMAL_ATK, 0x64, BANIM_MODE_NORMAL_ATK_PRIORITY_L, 0x3C,

	/* ANIM_ROUND_CRIT_CLOSE */
	BANIM_MODE_CRIT_ATK, 0x64, BANIM_MODE_CRIT_ATK_PRIORITY_L, 0x3C,

	/* ANIM_ROUND_NONCRIT_FAR */
	BANIM_MODE_RANGED_ATK, 0x64, BANIM_MODE_INVALID, 0x3C,

	/* ANIM_ROUND_CRIT_FAR */
	BANIM_MODE_RANGED_CRIT_ATK, 0x64, BANIM_MODE_INVALID, 0x3C,

	/* ANIM_ROUND_TAKING_MISS_CLOSE */
	BANIM_MODE_CLOSE_DODGE, 0x28, BANIM_MODE_INVALID, 0x28,

	/* ANIM_ROUND_TAKING_MISS_FAR */
	BANIM_MODE_RANGED_DODGE, 0x28, BANIM_MODE_INVALID, 0x28,

	/* ANIM_ROUND_TAKING_HIT_CLOSE */
	BANIM_MODE_STANDING, 0x50, BANIM_MODE_INVALID, 0x28,

	/* ANIM_ROUND_STANDING */
	BANIM_MODE_STANDING2, 0x50, BANIM_MODE_INVALID, 0x28,

	/* ANIM_ROUND_TAKING_HIT_FAR */
	BANIM_MODE_RANGED_STANDING, 0x50, BANIM_MODE_INVALID, 0x28,

	/* ANIM_ROUND_MISS_CLOSE */
	BANIM_MODE_MISSED_ATK, 0x64, BANIM_MODE_INVALID, 0x28,
};

const u8 BanimTypesPosLeft[5] = {
	[EKR_DISTANCE_CLOSE]      = 0x5C,
	[EKR_DISTANCE_FAR]        = 0x44,
	[EKR_DISTANCE_FARFAR]     = 0x44,
	[EKR_DISTANCE_MONOCOMBAT] = 0x78,
	[EKR_DISTANCE_PROMOTION]  = 0x5C
};

const u8 BanimTypesPosRight[5] = {
	[EKR_DISTANCE_CLOSE]      = 0x94,
	[EKR_DISTANCE_FAR]        = 0xAC,
	[EKR_DISTANCE_FARFAR]     = 0xAC,
	[EKR_DISTANCE_MONOCOMBAT] = 0x78,
	[EKR_DISTANCE_PROMOTION]  = 0x94
};

const u16 BanimLeftDefaultPos[5] = {
	[EKR_DISTANCE_CLOSE]      = 0x00,
	[EKR_DISTANCE_FAR]        = 0x20,
	[EKR_DISTANCE_FARFAR]     = 0xF0,
	[EKR_DISTANCE_MONOCOMBAT] = 0x00,
	[EKR_DISTANCE_PROMOTION]  = 0x00
};

static const u16 s_forced_far_attack_anim_items[] = {
	IID_RUNESWORD,
	IID_HANDAXE,
	IID_TOMAHAWK,
	IID_FIRESTONE
};

static bool is_forced_far_attack_anim_item(u16 item)
{
	u32 i;

	for (i = 0; i < ARRAY_COUNT(s_forced_far_attack_anim_items); i++) {
		if (GetItemIid(item) == s_forced_far_attack_anim_items[i])
			return true;
	}

	return false;
}

/*
 * Write the next HP node of one side, cap < 0 means no upper bound.
 * Used both for damage and for HP drain healing.
 */
static void efx_hp_lut_advance(int pos, u16 *off, int delta, int cap)
{
	i16 new_hp;

	new_hp = GetEfxHp(ANIM_REF_OFFSET(*off, pos)) + delta;

	if (new_hp < 0)
		new_hp = 0;

	if (cap >= 0 && new_hp > cap)
		new_hp = cap;

	(*off)++;
	gEfxHpLut[ANIM_REF_OFFSET(*off, pos)] = new_hp;
}

/*
 * One round's resource changes for one side, split into the two stages the
 * banim gauge bars play: the cost paid before the hit and the hit's own
 * change.  HP and MP each get their own pair, so the HP bar and the MP bar
 * can consume the same step without re-deriving the battle hit.
 *
 * A stage only exists when its `has_*` flag is set, so a miss and a plain
 * attacker hit stay distinguishable from a zero change.
 *
 * The side is resolved from BATTLE_HIT_INFO_ACTORB and gBanimPosIsTarget,
 * exactly like the rest of ParseBattleHitToBanimCmd().
 */
struct EfxGaugeStep {
	i16 hp_cost;	/* HP paid before the hit (<= 0) */
	i16 hp_hit;	/* net HP change of the hit itself */
	i16 mp_cost;	/* MP paid before the hit (<= 0) */
	i16 mp_hit;	/* net MP change of the hit itself */
	bool has_hp_cost;
	bool has_hp_hit;
	bool has_mp_cost;
	bool has_mp_hit;
};

static void EfxGaugeStep_Get(int round, int pos, struct EfxGaugeStep *step)
{
	struct BattleHit *hit;
	int is_target, attacker_pos, defender_pos;

	step->hp_cost = 0;
	step->hp_hit = 0;
	step->mp_cost = 0;
	step->mp_hit = 0;
	step->has_hp_cost = false;
	step->has_hp_hit = false;
	step->has_mp_cost = false;
	step->has_mp_hit = false;

	if (round < 0 || round >= BATTLE_HIT_MAX)
		return;

	hit = &gBattleHits[round];
	is_target = !!(hit->info & BATTLE_HIT_INFO_ACTORB);

	if (gBanimPosIsTarget[POS_L] == is_target) {
		attacker_pos = POS_L;
		defender_pos = POS_R;
	} else {
		attacker_pos = POS_R;
		defender_pos = POS_L;
	}

	if (pos == attacker_pos) {
		if (hit->hp_cost > 0) {
			step->hp_cost = -hit->hp_cost;
			step->has_hp_cost = true;
		}

		/*
		 * Gaiden magic pays MP even when the hit misses, so the cost
		 * stage is not gated on BATTLE_HIT_ATTR_MISS.
		 */
		if (hit->mp_cost > 0) {
			step->mp_cost = -hit->mp_cost;
			step->has_mp_cost = true;
		}

		if (!(hit->attributes & BATTLE_HIT_ATTR_MISS)) {
			if (hit->attributes & BATTLE_HIT_ATTR_DEVIL) {
				step->hp_hit = -hit->damage;
				step->has_hp_hit = true;
			} else if (hit->attributes & BATTLE_HIT_ATTR_HPSTEAL) {
				step->hp_hit = hit->damage;
				step->has_hp_hit = true;
			}
		}

		/* MpSiphon pays the attacker on a landed hit. */
		if (hit->mp_recover > 0) {
			step->mp_hit = hit->mp_recover;
			step->has_mp_hit = true;
		}
	} else if (pos == defender_pos) {
		if (!(hit->attributes & BATTLE_HIT_ATTR_MISS) &&
		    !(hit->attributes & BATTLE_HIT_ATTR_DEVIL)) {
			step->hp_hit = -hit->damage;
			step->has_hp_hit = true;
		}

		/* ManaBurn drains the defender on a landed hit. */
		if (hit->target_mp_cost > 0) {
			step->mp_hit = -hit->target_mp_cost;
			step->has_mp_hit = true;
		}
	}
}

void ParseBattleHitToBanimCmd(void)
{
	u16 hp_off[2];
	i16 *anim_round;
	struct BattleHit *hit;
	struct BattleUnit *actor;
	i32 round;
	i32 is_target;
	i32 distance[2];
	i32 attacker_pos;
	i32 defender_pos;
	bool dark_breath[2];
	u32 i;

	hit = gBattleHits;

	for (i = 0; i < ARRAY_COUNT(gAnimRoundData); i++)
		gAnimRoundData[i] = 0xFFFF;

	for (i = 2; i < ARRAY_COUNT(gEfxHpLut); i++)
		gEfxHpLut[i] = 0xFFFF;

	if (gEkrDistanceType == EKR_DISTANCE_PROMOTION) {
		gAnimRoundData[POS_L] = ANIM_ROUND_TAKING_MISS_CLOSE;
		gAnimRoundData[POS_R] = ANIM_ROUND_TAKING_MISS_CLOSE;
		return;
	}

	if (gBattleSt.flags & BATTLE_FLAG_REFRESH) {
		gAnimRoundData[POS_L] = ANIM_ROUND_TAKING_HIT_CLOSE;
		gAnimRoundData[POS_R] = ANIM_ROUND_HIT_CLOSE;
		return;
	}

	distance[POS_L] = distance[POS_R] = gEkrDistanceType;

	if (gEkrDistanceType == EKR_DISTANCE_CLOSE) {
		if (is_forced_far_attack_anim_item(gpEkrBattleUnitLeft->weapon_before))
			distance[POS_L] = EKR_DISTANCE_FAR;

		if (is_forced_far_attack_anim_item(gpEkrBattleUnitRight->weapon_before))
			distance[POS_R] = EKR_DISTANCE_FAR;
	}

	/* FE6 keeps the Idunn random dragon animation, left side only. */
	dark_breath[POS_L] = GetItemIid(gpEkrBattleUnitLeft->weapon_before) == IID_DARKBREATH;
	dark_breath[POS_R] = false;

	gEfxHpLut[POS_L] = gEkrGaugeHp[POS_L];
	gEfxHpLut[POS_R] = gEkrGaugeHp[POS_R];

	hp_off[POS_L] = hp_off[POS_R] = 0;
	round = 0;

	for (; (hit->info & BATTLE_HIT_INFO_END) == 0; hit++, round++) {
		bool magic_attack;

		if (hit->info & BATTLE_HIT_INFO_ACTORB)
			is_target = true;
		else
			is_target = false;

		if (gBanimPosIsTarget[POS_L] == is_target) {
			attacker_pos = POS_L;
			defender_pos = POS_R;
			actor = gpEkrBattleUnitLeft;
		} else {
			attacker_pos = POS_R;
			defender_pos = POS_L;
			actor = gpEkrBattleUnitRight;
		}

		anim_round = &gAnimRoundData[ANIM_REF_OFFSET(round, 0)];

		if (round == 0)
			gEkrInitialHitSide = attacker_pos;

		magic_attack = IsMagicAttack(actor);

		/* Attacker round type. */
		if (hit->attributes & BATTLE_HIT_ATTR_CRIT) {
			if (!magic_attack)
				anim_round[attacker_pos] = RoundTypes_CriticalPhy[distance[attacker_pos]];
			else
				anim_round[attacker_pos] = RoundTypes_CriticalMag[distance[attacker_pos]];
		} else if (!dark_breath[attacker_pos]) {
			if (!magic_attack)
				anim_round[attacker_pos] = RoundTypes_NormalPhy[distance[attacker_pos]];
			else
				anim_round[attacker_pos] = RoundTypes_NormalMag[distance[attacker_pos]];
		} else {
			/* Idunn! */
			switch (BanimSpawnRandB(2)) {
			case 0:
				anim_round[attacker_pos] = RoundTypes_Dragon1[distance[attacker_pos]];
				break;

			case 1:
				anim_round[attacker_pos] = RoundTypes_Dragon2[distance[attacker_pos]];
				break;

			case 2:
				anim_round[attacker_pos] = RoundTypes_Dragon3[distance[attacker_pos]];
				break;

			default:
				break;
			}
		}

		/* Defender round type. */
		if (hit->attributes & BATTLE_HIT_ATTR_MISS) {
			if (!magic_attack)
				anim_round[attacker_pos] = RoundTypes_MissedPhy[distance[attacker_pos]];
			else
				anim_round[attacker_pos] = RoundTypes_NormalMag[distance[attacker_pos]];

			anim_round[defender_pos] = RoundTypes_TargetMiss[distance[defender_pos]];
		} else {
			anim_round[defender_pos] = RoundTypes_TargetHitted[distance[defender_pos]];
		}

		if ((hit->attributes & BATTLE_HIT_ATTR_MISS) == 0) {
			if (hit->attributes & BATTLE_HIT_ATTR_DEVIL)
				anim_round[attacker_pos] |= ANIM_ROUND_DEVIL;
			else if (!(hit->attributes & BATTLE_HIT_ATTR_HPSTEAL) &&
				 (hit->attributes & BATTLE_HIT_ATTR_POISON))
				anim_round[defender_pos] |= ANIM_ROUND_POISON;
		}

		/*
		 * HP cost: the attacker's bar drops by the cost before the hit's
		 * own HP bar, so C07Handler_HpCost() can play EfxHpCost() and the
		 * damage bar then continues from the paid value.
		 *
		 * The stages stay in the order the lut builder always used: cost,
		 * defender, then the attacker's own hit (devil self-damage or the
		 * HP steal heal).
		 */
		{
			struct EfxGaugeStep step;

			EfxGaugeStep_Get(round, attacker_pos, &step);
			if (step.has_hp_cost)
				efx_hp_lut_advance(attacker_pos, &hp_off[attacker_pos], step.hp_cost, -1);

			EfxGaugeStep_Get(round, defender_pos, &step);
			if (step.has_hp_hit)
				efx_hp_lut_advance(defender_pos, &hp_off[defender_pos], step.hp_hit, -1);

			EfxGaugeStep_Get(round, attacker_pos, &step);
			if (step.has_hp_hit) {
				int cap = (hit->attributes & BATTLE_HIT_ATTR_HPSTEAL)
					  ? gBanimMaxHP[attacker_pos] : -1;

				efx_hp_lut_advance(attacker_pos, &hp_off[attacker_pos], step.hp_hit, cap);
			}
		}
	}
}

bool CheckBattleHasHit(void)
{
	const struct BattleHit *hit = &gBattleHits[0];

	if (hit->info & BATTLE_HIT_INFO_FINISHES)
		return true;
	else
		return false;
}

int GetBanimUniquePal(struct Unit * unit)
{
	int idx = !!(UNIT_ATTRIBUTES(unit) & UNIT_ATTR_PROMOTED);

	return unit->pinfo->banim_pal[idx] - 1;
}

int GetBanimFactionPalette(u32 faction)
{
	u8 _faction = faction;

	switch (_faction) {
	case FACTION_RED:
		return BANIMPAL_RED;

	case FACTION_GREEN:
		return BANIMPAL_GREEN;

	case FACTION_PURPLE:
		return BANIMPAL_PURPLE;

	case FACTION_BLUE:
		return BANIMPAL_BLUE;
	}

	return BANIMPAL_BLUE;
}

void EkrPrepareBanimfx(struct Anim * anim, i16 index)
{
	gBanimIdx[GetAnimPosition(anim)] = index;
	UpdateBanimFrame();
	LoadAnimFrame(anim, ANIM_ROUND_TAKING_HIT_CLOSE);
}

i16 GetBattleAnimRoundType(int index)
{
	i16 * buf = (i16 *)gAnimRoundData;

	if (buf[index] == -1)
		return -1;
	else
		return buf[index] & (0xFFF);
}

i16 func_fe6_0804A57C(int index)
{
	i16 * buf = (i16 *)gAnimRoundData;

	if (buf[index] == -1)
		return 0;
	else
		return buf[index] & (~0xFFF);
}

i16 GetEfxHp(int index)
{
	return gEfxHpLut[index] & 0xFFF;
}

i16 func_fe6_0804A5C0(int index)
{
	i16 * buf = (i16 *)gEfxHpLut;

	return buf[index] & (~0xFFF);
}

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
	gpEkrTriangleUnits[POS_L] = gpEkrTriangleUnits[POS_R] = NULL;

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

		if (hit->attributes & BATTLE_HIT_ATTR_TRIANGLE_ATTACK) {
			gpEkrTriangleUnits[0] = gBattleSt.extra_unit_a;
			gpEkrTriangleUnits[1] = gBattleSt.extra_unit_b;
		}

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

		/*
		 * HP cost: the attacker's bar drops by the cost before the hit's
		 * own HP bar, so C07Handler_HpCost() can play EfxHpCost() and the
		 * damage bar then continues from the paid value.
		 */
		if (gBattleHitExpa[round].hp_cost > 0) {
			i16 new_hp;
			int hp_cost = gBattleHitExpa[round].hp_cost;

			if (gBanimPosIsTarget[POS_L] == is_target) {
				new_hp = GetEfxHp(ANIM_REF_OFFSET(hpoff_l, POS_L)) - hp_cost;

				if (new_hp < 0)
					new_hp = 0;

				hpoff_l++;
				gEfxHpLut[ANIM_REF_OFFSET(hpoff_l, POS_L)] = new_hp;
			} else {
				new_hp = GetEfxHp(ANIM_REF_OFFSET(hpoff_r, POS_R)) - hp_cost;

				if (new_hp < 0)
					new_hp = 0;

				hpoff_r++;
				gEfxHpLut[ANIM_REF_OFFSET(hpoff_r, POS_R)] = new_hp;
			}
		}

		if ((hit->attributes & BATTLE_HIT_ATTR_MISS) == 0) {
			if (hit->attributes & BATTLE_HIT_ATTR_DEVIL) {
				efx_hp_lut_advance(attacker_pos, &hp_off[attacker_pos], -hit->damage, -1);
				anim_round[attacker_pos] |= ANIM_ROUND_DEVIL;
				continue;
			}

			if (hit->attributes & BATTLE_HIT_ATTR_HPSTEAL) {
				efx_hp_lut_advance(defender_pos, &hp_off[defender_pos], -hit->damage, -1);
				efx_hp_lut_advance(attacker_pos, &hp_off[attacker_pos], hit->damage, gBanimMaxHP[attacker_pos]);
			} else {
				efx_hp_lut_advance(defender_pos, &hp_off[defender_pos], -hit->damage, -1);

				if (hit->attributes & BATTLE_HIT_ATTR_POISON)
					anim_round[defender_pos] |= ANIM_ROUND_POISON;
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

const u16 *GetBanimTriangleAttackPalette(i16 bid, u16 item)
{
	switch (bid) {
	case BANIM_67:
		switch (GetItemIid(item)) {
		case IID_BALLISTA:
			return Pal_08113FB8;

		case IID_LONGBALLISTA:
			return Pal_08113F98;

		case IID_KILLERBALLISTA:
			return Pal_08113FD8;

		default:
			return NULL;
		}
		break;

	default:
		return NULL;
	}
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

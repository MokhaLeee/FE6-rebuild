#include "prelude.h"
#include "unit.h"
#include "battle.h"

#include "klib.h"
#include "combat-art.h"

#include "constants/combat-arts.h"

/*
 * Per-art effects.
 *
 * These are the few arts whose behaviour is not expressible as a data row.
 * Keeping them here means the battle core only learns about "an art has a
 * hook"; adding another special art never touches PreBattleCalc/BattleHit.
 */

static void combat_art_prebattle_add_res(struct BattleUnit *bu,
					 struct BattleUnit *foe)
{
	bu->battle_attack += GetUnitResistance(&bu->unit);
}

static void combat_art_prebattle_add_missing_hp(struct BattleUnit *bu,
						struct BattleUnit *foe)
{
	bu->battle_attack += GetUnitMaxHp(&bu->unit) - GetUnitCurrentHp(&bu->unit);
}

/*
 * Blood tribute: every hit pays param_a percent of the wielder's current HP
 * and adds param_b percent of what was paid to the attack.  The payment goes
 * through AddBattleHpCost(), so the banim/manim HP-cost bar already shows it
 * and a hit the wielder cannot pay for is skipped by TryBattleHpCost().
 *
 * The real payment happens per hit; the forecast has to estimate it up front,
 * because the preview never runs a real hit.
 */
static void combat_art_prebattle_blood_tribute(struct BattleUnit *bu,
					       struct BattleUnit *foe)
{
	const struct CombatArtInfo *info = GetCombatArtInfo(bu->combat_art);
	int hp_cost, bonus;

	if (!(gBattleSt.flags & BATTLE_FLAG_SIMULATE))
		return;

	hp_cost = perc_of(GetUnitCurrentHp(&bu->unit), info->param_a);
	bonus = perc_of(hp_cost, info->param_b);

	bu->battle_attack += bonus;
}

static void combat_art_hit_blood_tribute(struct BattleUnit *bu,
					 struct BattleUnit *foe)
{
	const struct CombatArtInfo *info = GetCombatArtInfo(bu->combat_art);
	int hp_cost, bonus, round;

	if (!(gBattleSt.flags & BATTLE_FLAG_REAL))
		return;

	hp_cost = perc_of(GetUnitCurrentHp(&bu->unit), info->param_a);

	if (hp_cost <= 0)
		return;

	bonus = perc_of(hp_cost, info->param_b);
	round = GetBattleHitRound(gBattleHitIt);

	if (AddBattleHpCost(bu, round, hp_cost))
		gBattleSt.attack += bonus;
}

const struct CombatArtEffect gCombatArtEffectSoulblade = {
	.prebattle = combat_art_prebattle_add_res,
};

const struct CombatArtEffect gCombatArtEffectLightningAxe = {
	.prebattle = combat_art_prebattle_add_res,
};

const struct CombatArtEffect gCombatArtEffectVengeance = {
	.prebattle = combat_art_prebattle_add_missing_hp,
};

const struct CombatArtEffect gCombatArtEffectBloodTribute = {
	.prebattle = combat_art_prebattle_blood_tribute,
	.hit = combat_art_hit_blood_tribute,
};

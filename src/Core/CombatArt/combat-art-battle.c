#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "battle.h"
#include "action.h"
#include "faction.h"

#include "klib.h"
#include "combat-art.h"

#include "constants/combat-arts.h"

/*
 * Combat art battle integration.
 *
 * The art in force is a field of the battle unit, not a global keyed on a unit
 * id: both sides can carry one, it is reset by InitBattleUnit(), and the
 * battle preview runs the very same code because it goes through the same
 * battle units.
 */

bool IsCombatArtEffectiveAgainst(struct BattleUnit *attacker,
				 struct BattleUnit *defender)
{
	const struct CombatArtInfo *info;
	const u8 *list;
	int jid;

	if (!COMBART_VALID(attacker->combat_art))
		return false;

	info = GetCombatArtInfo(attacker->combat_art);
	list = info->eff_list;

	if (list == NULL)
		return false;

	if (!UNIT_IS_VALID(&defender->unit) || defender->unit.jinfo == NULL)
		return false;

	jid = UNIT_JID(&defender->unit);

	while (*list != 0) {
		if (*list == jid)
			return true;

		list++;
	}

	return false;
}

void PreBattleCalc_CombatArt(struct BattleUnit *attacker,
			     struct BattleUnit *defender)
{
	const struct CombatArtInfo *info;

	if (!COMBART_VALID(attacker->combat_art))
		return;

	info = GetCombatArtInfo(attacker->combat_art);

	attacker->battle_attack += info->atk;
	attacker->battle_defense += info->def;
	attacker->battle_hit += info->hit;
	attacker->battle_avoid += info->avo;
	attacker->battle_crit += info->crit;
	attacker->battle_dodge += info->dodge;

	if (info->effect != NULL && info->effect->prebattle != NULL)
		info->effect->prebattle(attacker, defender);
}

void CombatArt_OnHit(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	const struct CombatArtInfo *info;

	if (!COMBART_VALID(attacker->combat_art))
		return;

	info = GetCombatArtInfo(attacker->combat_art);

	if (info->effect != NULL && info->effect->hit != NULL)
		info->effect->hit(attacker, defender);
}

/*
 * Weapon uses one hit spends.  The vanilla path spends one; an art can spend
 * several, which is why BattleGenerateHitEffects() loops instead of calling
 * GetItemAfterUse() once.  Unbreakable weapons never spend anything.
 */
int GetCombatArtWeaponCost(struct BattleUnit *bu)
{
	const struct CombatArtInfo *info;

	if (GetItemAttributes(bu->weapon) & ITEM_ATTR_UNBREAKABLE)
		return 0;

	if (!COMBART_VALID(bu->combat_art))
		return 1;

	info = GetCombatArtInfo(bu->combat_art);

	if (info->cost <= 1)
		return 1;

	return info->cost;
}

static void combat_art_aoe_debuff(struct Unit *target,
				  const struct CombatArtInfo *info)
{
	FOR_UNITS_ALL(unit, {
		if (unit == target)
			continue;

		if (!UnitAvailable(unit))
			continue;

		if (!AreUnitIdsSameFaction(unit->id, target->id))
			continue;

		if (RECT_DISTANCE(unit->x, unit->y, target->x, target->y) > 1)
			continue;

		SetDuraStatusVal(unit, info->debuff_type, info->debuff_val);
	});
}

/*
 * Post-action debuff, run from the action hook list after the battle has been
 * applied.  A landed hit is required, and the target is the battle's defender,
 * so no extra state (hit flag, target position) has to be carried around.
 */
bool PostActionCombatArtDebuff(ProcPtr parent)
{
	const struct CombatArtInfo *info;
	struct Unit *target;

	if (gAction.id != ACTION_COMBAT)
		return false;

	if (!COMBART_VALID(gBattleUnitA.combat_art))
		return false;

	info = GetCombatArtInfo(gBattleUnitA.combat_art);

	if (info->debuff_val == 0)
		return false;

	if (!gBattleUnitA.result.hit)
		return false;

	target = GetUnit(gAction.target);

	if (target == NULL || !UnitAvailable(target))
		return false;

	SetDuraStatusVal(target, info->debuff_type, info->debuff_val);

	if (info->aoe_debuff)
		combat_art_aoe_debuff(target, info);

	return false;
}

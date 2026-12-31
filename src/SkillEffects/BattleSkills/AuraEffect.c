#include "prelude.h"
#include "unit.h"
#include "battle.h"
#include "faction.h"

#include "klib.h"
#include "skill-effects.h"
#include "skill-sys.h"
#include "str-mag.h"
#include "constants/skills.h"

/*
 * Pre-battle aura scan, after the fe8u cskillsys PreBattleCalcAuraEffect().
 *
 * The whole neighbourhood of the unit being calculated is walked once, and
 * every deployed unit in it is classified: same side or not, and at which
 * distance (the gRange*_In3x3 luts tell, for each entry of gVecs_3x3, whether
 * that tile is 1 or 2 tiles away; every entry is within 3).
 *
 * Drive Str uses the two-tile ally scan. The other counts are reserved for
 * the conditional effects listed below.
 *
 * The counts live in the stack frame only: no static, no bss, no eWRAM.  The
 * per-skill blocks will live in this same function and read them right here,
 * exactly like the upstream layout, so nothing has to outlive the call.
 */

struct BattleAuraSt
{
	u8 ally_r1, ally_r2, ally_r3;
	u8 enemy_r1, enemy_r2, enemy_r3;
	bool lord_r2;	/* a lord stands within 2 tiles */
};

void PreBattleCalc_AuraEffect(struct BattleUnit *attacker, struct BattleUnit *defender)
{
	struct BattleAuraSt aura;
	struct Unit *unit;
	int i, x, y;
	bool physical;

	memset(&aura, 0, sizeof(aura));

	/* An arena battle has no map to look at. */
	if (gBattleSt.flags & BATTLE_FLAG_ARENA)
		return;

	physical = !IsMagicAttack(attacker);
	for (i = 0; i < ARRAY_COUNT_RANGE3x3; i++) {
		x = attacker->unit.x + gVecs_3x3[i].x;
		y = attacker->unit.y + gVecs_3x3[i].y;

		unit = GetUnitAtPosition(x, y);

		if (!UNIT_IS_VALID(unit) || unit->id == attacker->unit.id)
			continue;

		/* Same filter as the upstream scan: off-map, dead and carried
		 * units are already accounted for elsewhere. */
		if (unit->flags & (UNIT_FLAG_HIDDEN | UNIT_FLAG_UNAVAILABLE | UNIT_FLAG_RESCUED))
			continue;

		/*
		 * fe8u AreUnitsAllied() pairs the player with the green units and
		 * the enemies with the fourth faction; AreUnitIdsAllied() is the
		 * FE6 name for that same test (id & 0x80).
		 */
		if (AreUnitIdsAllied(attacker->unit.id, unit->id)) {
			/* The scan is 3x3, so a unit found here is within 3. */
			aura.ally_r3++;

			if (gRange2_In3x3[i]) {
				aura.ally_r2++;

				if (physical && SkillTester(unit, SID_DriveStr))
					attacker->battle_attack += SKILL_EFF0(SID_DriveStr);

				if (UNIT_ATTRIBUTES(unit) & UNIT_ATTR_LORD)
					aura.lord_r2 = true;
			}

			if (gRange1_In3x3[i])
				aura.ally_r1++;

			/* TODO: the buff side of the upstream switch, one block per
			 * skill (DivinelyInspiring / LilysPoise / BloodTide / WhitePool
			 * / NightTide / Spur* / Drive* / Hone* / Charm / ...).  Each of
			 * them tests SkillTester(unit, sid) on the neighbour and adds
			 * SKILL_EFF* to the attacker's battle_* fields. */
		} else {
			aura.enemy_r3++;

			if (gRange2_In3x3[i])
				aura.enemy_r2++;

			if (gRange1_In3x3[i])
				aura.enemy_r1++;

			/* TODO: the debuff side of the same switch (Hex / Intimidate /
			 * VoiceOfPeace / Peacebringer / MaleficAura / ...). */
		}
	}

	/*
	 * TODO: the conditions these counts feed, still without their effects:
	 *
	 *	aura.ally_r3 != 0	OR skills that fire when anyone is near
	 *	aura.enemy_r3 != 0	their enemy-side counterparts
	 *	aura.enemy_r2 >= 2	...
	 *	aura.ally_r1 > 0	...
	 *	aura.ally_r3 == 0	InnerFlame1
	 *	aura.ally_r2 == 0	InnerFlame2 / >= 2: LawsOfSacae
	 *	aura.ally_r1 == 0	InnerFlame3
	 *	aura.lord_r2		Loyalty
	 *	aura.enemy_r1 - 1	surround penalty (avoid -10 each, def -5 at 3)
	 */
	(void) aura;
	(void) defender;
}

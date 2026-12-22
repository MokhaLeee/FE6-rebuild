#pragma once

#include "prelude.h"
#include "menu.h"
#include "proc.h"

/* Post-action skills */
bool PostActionSkill_AlertStance(ProcPtr parent);
bool PostActionSkill_HealAfterAction(ProcPtr parent);
bool PostActionSkill_HealAfterActionTarget(ProcPtr parent);
bool PostActionSkill_Mp(ProcPtr parent);
bool PostActionSkill_MpTarget(ProcPtr parent);

/* Pre-battle aura scan */
void PreBattleCalc_AuraEffect(struct BattleUnit *attacker, struct BattleUnit *defender);

/* Pre-phase skills */
bool PrePhaseSkill_ChillPow(ProcPtr parent);
bool PrePhaseSkill_ChillMag(ProcPtr parent);
bool PrePhaseSkill_ChillSkl(ProcPtr parent);
bool PrePhaseSkill_ChillSpd(ProcPtr parent);
bool PrePhaseSkill_ChillLck(ProcPtr parent);
bool PrePhaseSkill_ChillDef(ProcPtr parent);
bool PrePhaseSkill_ChillRes(ProcPtr parent);

/*
 * MP auras: the skills one unit radiates onto its neighbours.  The kind says
 * what the points are spent on, so the caller can floor / cap them its own way.
 */
enum mp_aura_kind {
	MP_AURA_COST_DOWN = 0,	/* gaiden magic, per hit */
	MP_AURA_RECOVER,	/* MP restored at the start of the turn */

	MP_AURA_KIND_MAX,
};

int GetMpAuraBonus(struct Unit *unit, enum mp_aura_kind kind);

/* Menu skills */
fu8 HealingFocus_Usability(const struct MenuEntInfo *self, int number);
fu8 HealingFocus_OnSelected(struct MenuProc *menu, struct MenuEntProc *ent);
bool Action_HealingFocus(ProcPtr proc);

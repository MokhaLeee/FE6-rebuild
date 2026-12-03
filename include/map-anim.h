#pragma once

#include "prelude.h"
#include "proc.h"

/*
 * Self-contained map animations.
 *
 * These are played on the map without the battle animation (manim) machinery:
 * no gManimSt, no gBattleUnitA, no gAction item slot, no
 * BeginBattleAnimations().  That makes them usable from a skill action and
 * from a post-action hook alike.
 *
 * The animation runs as a child of the given proc and locks it until the
 * animation is over; pass NULL to run detached in PROC_TREE_3.
 *
 * Hook users: the post-action hook list calls each hook once and stops at the
 * first one that returns true (the rest are picked up again after a frame),
 * so just start the animation and return true:
 *
 *	StartMapHealAnim(proc, unit, amount);
 *	return true;
 *
 * The Mp variants are the same act with the gauge reading mp instead of hp.
 * The amount is clamped to GetUnitMaxMp() and the gauge shows the mp pool:
 *
 *	StartMapMpAnim(proc, unit, amount);
 *	StartMapSkillMpAnim(proc, unit, amount, sid);
 *
 * StartMapSkillHealAnim() is the same heal with a skill activation in front of
 * it: the unit takes the "use item" pose and the skill icon pops up, then the
 * heal effect runs from that animation's callback.  No file-scope state is
 * needed, the heal request rides in the proc it spawns:
 *
 *	StartMapSkillHealAnim(proc, unit, amount, sid);
 *
 * StartMapHealEffect() runs only the heal itself (hp + glow + hp gauge) and
 * neither touches the Mu nor plays the "use item" pose.  A skill activation
 * animation that already has the unit in that pose uses it from its callback:
 *
 *	StartMapHealEffect(proc, unit, amount);
 */

void StartMapHealAnim(ProcPtr parent, struct Unit *unit, int amount);
void StartMapMpAnim(ProcPtr parent, struct Unit *unit, int amount);
void StartMapSkillHealAnim(ProcPtr parent, struct Unit *unit, int amount, u16 sid);
void StartMapSkillMpAnim(ProcPtr parent, struct Unit *unit, int amount, u16 sid);
void StartMapHealEffect(ProcPtr parent, struct Unit *unit, int amount);
void StartMapMpEffect(ProcPtr parent, struct Unit *unit, int amount);
/* Staff act: the caster takes the use-staff pose, then the mp effect plays on
 * each unit id in turn (camera first).  One id for the ranged staff, the
 * whole list for the area one. */
void StartMapMpStaffAct(ProcPtr parent, struct Unit *caster, u8 const *targets, int count, int amount);
bool MapHealAnimExists(void);
bool MapMpAnimExists(void);

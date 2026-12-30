#pragma once

#include "prelude.h"
#include "klib.h"

struct Unit;
struct BattleUnit;

struct ShieldInfo {
	u8 enabled : 1;
	u8 consume_on_attack : 1;
	u8 consume_on_defense : 1;
	u8 consume_on_hitted : 1;

	u8 pid; /* Zero means unrestricted. */
	i8 battle[BATTLE_STATUS_MAX];
	i8 growth[UNIT_STATUS_MAX];
	u16 skills[2];
};

extern const struct ShieldInfo gShieldTable[0x100];

bool IsItemShield(int item);
bool CanUnitEquipShield(const struct Unit *unit, int item);
int GetUnitShieldSlot(const struct Unit *unit);
bool ShieldGrantsSkill(const struct ShieldInfo *shield, int sid);
int GetUnitShieldIid(const struct Unit *unit);
const struct ShieldInfo *GetUnitShield(const struct Unit *unit);
void SetupBattleUnitShield(struct BattleUnit *bu, const struct Unit *unit);
void PreBattleCalcShieldBonus(struct BattleUnit *bu);
void BattleHit_ConsumeShield(struct BattleUnit *attacker, struct BattleUnit *defender);

void PutShieldItemMark(u16 *tm, const struct Unit *unit, int slot);

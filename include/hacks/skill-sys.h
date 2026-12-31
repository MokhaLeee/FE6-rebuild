#pragma once

#include "prelude.h"
#include "banim_sprite.h"
#include "menu.h"
#include "unit.h"

#define MAX_SKILL_NUM 0x400
#define SKILL_IS_VALID(sid) (sid != 0)

struct SkillInfo
{
	const u8 *icon;
	u16 msg_name, msg_desc;
};
extern struct SkillInfo const *const gpSkillInfo;

u16 GetSkillDescMsg(const u16 sid);
char *GetSkillDescStr(const u16 sid);
char *GetSkillNameStr(const u16 sid);
char *GetMenuSkillNameStr(const u16 sid);

struct SkillListSign
{
	const struct PInfo *pinfo;
	const struct JInfo *jinfo;
	i8 level, uid;
	u16 items[ITEMSLOT_INV_COUNT];
};

struct SkillList
{
	struct SkillListSign sign;

	u8 amt;
	u8 _pad_;
	u16 sid[31];
};

struct SkillList *GetSkillList(struct Unit *unit);
void SetupBattleUnitSkillList(struct BattleUnit *bu);
void SetupBattleSkillList(void);
void AppendSkillListInBattle(struct BattleUnit *bu, int sid);
void ResetSkillList(void);
bool PostAction_ResetSkillList(ProcPtr proc);

/* skill table */
struct SkillTable
{
	u16 sid[2];
};
extern struct SkillTable const *const gpSkillPTable;
extern struct SkillTable const *const gpSkillJTable;

/* skill eff */
struct SkillExtraInfo
{
	i8 priv[4];
};
extern struct SkillExtraInfo const *const gpSkillExtraInfo;
#define SKILL_EFF0(sid) (gpSkillExtraInfo[sid].priv[0])
#define SKILL_EFF1(sid) (gpSkillExtraInfo[sid].priv[1])
#define SKILL_EFF2(sid) (gpSkillExtraInfo[sid].priv[2])
#define SKILL_EFF3(sid) (gpSkillExtraInfo[sid].priv[3])

/* skill-testers */
bool JudgeSkillViaList(struct Unit *unit, int sid);
bool JudgeSkillFast(struct Unit *unit, int sid);
bool JudgeSkillInBattle(struct BattleUnit *bu, int sid);

/* Percentage points only. The caller checks eligibility and rolls separately. */
int GetSkillActivationRate(struct Unit *unit, int base_rate);
int GetBattleSkillActivationRate(struct BattleUnit *bu, int base_rate);

// Always able to use, generate skill-list when check on new unit
#define SkillTester(unit, sid)     unlikely(JudgeSkillViaList(unit, sid))
// Quick but can only check on plist/jlist/dynamic-skills
#define SkillFastTester(unit, sid) unlikely(JudgeSkillFast(unit, sid))
// Only able in battle-calc
#define BattleSkillTester(bu, sid) unlikely(JudgeSkillInBattle(bu, sid))

/**
 * efxskill
 */
u16 GetActorEfxSkill(int round);
u16 GetTargetEfxSkill(int round);
void RegisterActorEfxSkill(int round, const u16 sid);
void RegisterTargetEfxSkill(int round, const u16 sid);

void NewEkrSkill(struct Anim *anim);
bool EkrSkillExists(void);

void NewEfxSkill(struct Anim *anim, int sid);
bool EfxSkillExists(void);

bool MapAnimRoundAnim_DisplaySkillIcon(ProcPtr parent);
/* PROC_CALL step for the battle manim round script; the script then holds the
 * round on ManimSkillAnimExists() until both sides' effects have played. */
void StartManimRoundSkillAnim(ProcPtr proc);
bool ManimSkillAnimExists(void);
void NewMuSkillAnim(
		struct Unit *unit,
		u16 sid,
		ProcPtr parent,
		void (*callback1)(ProcPtr proc),
		void (*callback2)(ProcPtr proc));
void NewMuSkillAnimOnActiveUnit(
		u16 sid,
		ProcPtr parent,
		void (*callback1)(ProcPtr proc),
		void (*callback2)(ProcPtr proc));
bool MuSkillAnimExists(void);

/**
 * skill menu
 */
extern struct MenuEntInfo const *const gSkillMenuInfos[MAX_SKILL_NUM + 1];

fu8 UpperMenuSkill_Usability(const struct MenuEntInfo *self, int number);
fu8 UpperMenuSkill_OnSelected(struct MenuProc *menu, struct MenuEntProc *ent);

/**
 * skill action
 */
typedef bool (*SkillActionFunc_t)(ProcPtr proc);
extern SkillActionFunc_t const gSkillActionFuncTable[MAX_SKILL_NUM + 1];

bool ActionExecSkill(ProcPtr proc);

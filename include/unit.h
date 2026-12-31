#ifndef UNIT_H
#define UNIT_H

#include "prelude.h"
#include "bm.h"

#define UNIT_WEAPON_EXP_COUNT 8
#define UNIT_SUPPORT_COUNT 10
#define UNIT_DYNAMIC_SKILLS_COUNT 4
#define UNIT_LEVEL_MAX 99

// Number of levels a promoted unit is assumed to have gained in its
// pre-promotion class when autoleveling. Kept at the original 20-level cap so
// existing enemy stats do not change now that UNIT_LEVEL_MAX is higher.
#define UNIT_PROMOTED_AUTOLEVEL_LEVELS 19
#define UNIT_TORCH_MAX 4
#define UNIT_BARRIER_MAX 7

enum
{
	UNIT_AMOUNT_BLUE = 50,
	UNIT_AMOUNT_RED = 50,
	UNIT_AMOUNT_GREEN = 10,
	UNIT_AMOUNT_PURPLE = 5,
};

// flags constants for PInfo::attributes and JInfo::attributes
enum
{
	UNIT_ATTR_MOUNTED = 1 << 0,
	UNIT_ATTR_RE_MOVE = 1 << 1,
	UNIT_ATTR_STEAL = 1 << 2,
	UNIT_ATTR_THIEF = 1 << 3,
	UNIT_ATTR_DANCE = 1 << 4,
	UNIT_ATTR_PLAY = 1 << 5,
	UNIT_ATTR_CRITBONUS = 1 << 6,
	UNIT_ATTR_BALLISTA = 1 << 7,
	UNIT_ATTR_PROMOTED = 1 << 8,
	UNIT_ATTR_SUPPLY = 1 << 9,
	UNIT_ATTR_MOUNT_ICON = 1 << 10,
	UNIT_ATTR_WYVERN_ICON = 1 << 11,
	UNIT_ATTR_PEGASUS_ICON = 1 << 12,
	UNIT_ATTR_LORD = 1 << 13,
	UNIT_ATTR_FEMALE = 1 << 14,
	UNIT_ATTR_BOSS = 1 << 15,
	UNIT_ATTR_LOCK_ROY = 1 << 16,
	UNIT_ATTR_LOCK_MYRM = 1 << 17,
	UNIT_ATTR_LOCK_DRAGON = 1 << 18,
	UNIT_ATTR_LOCK_ZEPHIEL = 1 << 19,
	UNIT_ATTR_20 = 1 << 20,
	UNIT_ATTR_TRIANGLE_ATTACK_PEGASI = 1 << 21,
	UNIT_ATTR_TRIANGLE_ATTACK_ARMORS = 1 << 22,
	UNIT_ATTR_ALT_PINFO = 1 << 23,
	UNIT_ATTR_MAJOR_BOSS = 1 << 24,

	// Helpers
	UNIT_ATTR_REFRESHER = UNIT_ATTR_DANCE | UNIT_ATTR_PLAY,
	UNIT_ATTR_TRIANGLE_ATTACK_ANY = UNIT_ATTR_TRIANGLE_ATTACK_PEGASI | UNIT_ATTR_TRIANGLE_ATTACK_ARMORS,
};

// flag constants for Unit::flags
enum
{
	// this unit shouldn't be displayed
	UNIT_FLAG_HIDDEN = 1 << 0,

	// this units turn properly ended (it is "grayed out")
	UNIT_FLAG_TURN_ENDED = 1 << 1,

	// this unit is currently dead (note that only blue units remain in memory while dead)
	UNIT_FLAG_DEAD = 1 << 2,

	// this unit has not been deployed for this chapter
	UNIT_FLAG_NOT_DEPLOYED = 1 << 3,

	// this unit is rescuing another unit (its ID being found in Unit::rescue)
	UNIT_FLAG_RESCUING = 1 << 4,

	// this unit is being rescued by anther unit (its ID being found in Unit::rescue)
	UNIT_FLAG_RESCUED = 1 << 5,

	// this unit comitted to an action (but may still be in the process of ending its move)
	UNIT_FLAG_HAD_ACTION = 1 << 6,

	// this unit is under a roof
	UNIT_FLAG_UNDER_ROOF = 1 << 7,

	// this unit will fade in/out alongside the map during a map fade (used for rooves and fog)
	UNIT_FLAG_MAPFADE = 1 << 8,

	// this unit is concealed by the fog
	UNIT_FLAG_CONCEALED = 1 << 9,

	// this unit was processed by the AI driver and won't have its turn
	UNIT_FLAG_AI_PROCESSED = 1 << 10,

	// per unit battle animation config (first bit)
	UNIT_FLAG_SOLOANIM_1   = 1 << 14,

	// per unit battle animation config (second bit)
	UNIT_FLAG_SOLOANIM_2   = 1 << 15,

	// Helpers

	UNIT_FLAG_UNAVAILABLE = UNIT_FLAG_DEAD | UNIT_FLAG_NOT_DEPLOYED,
	UNIT_FLAG_SOLOANIM = UNIT_FLAG_SOLOANIM_1 | UNIT_FLAG_SOLOANIM_2,
};

// valid values for Unit::status
enum
{
	UNIT_STATUS_NONE,

	UNIT_STATUS_POISON,
	UNIT_STATUS_SLEEP,
	UNIT_STATUS_SILENCED,
	UNIT_STATUS_BERSERK,
};

// bits of the result of GetUnitUseBits
enum
{
	UNIT_USEBIT_WEAPON = 1 << 0,
	UNIT_USEBIT_STAFF = 1 << 1,
};

// item slot constants
enum
{
	// 0..4 are unit inventory

	ITEMSLOT_INV0,
	ITEMSLOT_INV1,
	ITEMSLOT_INV2,
	ITEMSLOT_INV3,
	ITEMSLOT_INV4,

	ITEMSLOT_INV_COUNT,

	ITEMSLOT_OVERFLOW = ITEMSLOT_INV_COUNT + 0,
	ITEMSLOT_ARENA_PLAYER = ITEMSLOT_INV_COUNT + 1,
	ITEMSLOT_ARENA_OPPONENT = ITEMSLOT_INV_COUNT + 2,
	ITEMSLOT_BALLISTA = ITEMSLOT_INV_COUNT + 3,

	/*
	 * Gaiden magic.  Nothing lives in Unit::items[] behind these slots;
	 * they are resolved by GetGaidenMagicItem() instead.
	 */
	ITEMSLOT_GAIDEN_BMAG1 = ITEMSLOT_INV_COUNT + 4,
	ITEMSLOT_GAIDEN_BMAG2,
	ITEMSLOT_GAIDEN_BMAG3,
	ITEMSLOT_GAIDEN_BMAG4,
	ITEMSLOT_GAIDEN_BMAG5,
	ITEMSLOT_GAIDEN_BMAG6,
	ITEMSLOT_GAIDEN_BMAG7,

	ITEMSLOT_GAIDEN_WMAG1,
	ITEMSLOT_GAIDEN_WMAG2,
	ITEMSLOT_GAIDEN_WMAG3,
	ITEMSLOT_GAIDEN_WMAG4,
	ITEMSLOT_GAIDEN_WMAG5,
	ITEMSLOT_GAIDEN_WMAG6,
	ITEMSLOT_GAIDEN_WMAG7,
};

// valid constants for JInfo::walk_speed
enum
{
	UNIT_WALKSPEED_FAST,
	UNIT_WALKSPEED_SLOW,
};

struct PInfo
{
	/* 00 */ u16 msg_name;
	/* 02 */ u16 msg_desc;
	/* 04 */ u8 id;
	/* 05 */ u8 jid_default;
	/* 06 */ u16 fid;
	/* 08 */ u8 chibi_id;
	/* 09 */ u8 affinity;
	/* 0A */ u8 sort_order_key;

	/* 0B */ i8 base_level;
	/* 0C */ i8 base_hp;
	/* 0D */ i8 base_pow;
	/* 0E */ i8 base_skl;
	/* 0F */ i8 base_spd;
	/* 10 */ i8 base_def;
	/* 11 */ i8 base_res;
	/* 12 */ i8 base_lck;
	/* 13 */ i8 bonus_con;

	/* 14 */ u8 wexp[UNIT_WEAPON_EXP_COUNT];

	/* 1C */ u8 growth_hp;
	/* 1D */ u8 growth_pow;
	/* 1E */ u8 growth_skl;
	/* 1F */ u8 growth_spd;
	/* 20 */ u8 growth_def;
	/* 21 */ u8 growth_res;
	/* 22 */ u8 growth_lck;

	/* 23 */ u8 banim_pal[2];

	/* msg */
	/* 25 */ i8 base_mag;
	/* 26 */ i8 growth_mag;
	/* 27 */ // pad

	/* 28 */ u32 attributes;

	/* 2C */ struct SupportInfo const *support_info;
};

struct JInfo
{
	/* 00 */ u16 msg_name;
	/* 02 */ u16 msg_desc;
	/* 04 */ u8 id;
	/* 05 */ u8 jid_promote;
	/* 06 */ u8 map_sprite;
	/* 07 */ u8 walk_speed;
	/* 08 */ u16 fid;
	/* 0A */ u8 sort_order_key;

	/* 0B */ i8 base_hp;
	/* 0C */ i8 base_pow;
	/* 0D */ i8 base_skl;
	/* 0E */ i8 base_spd;
	/* 0F */ i8 base_def;
	/* 10 */ i8 base_res;
	/* 11 */ i8 base_con;
	/* 12 */ i8 base_mov;

	/* 13 */ i8 max_hp;
	/* 14 */ i8 max_pow;
	/* 15 */ i8 max_skl;
	/* 16 */ i8 max_spd;
	/* 17 */ i8 max_def;
	/* 18 */ i8 max_res;
	/* 19 */ i8 max_mag;

	/* 1A */ i8 power_level;

	/* 1B */ i8 growth_hp;
	/* 1C */ i8 growth_pow;
	/* 1D */ i8 growth_skl;
	/* 1E */ i8 growth_spd;
	/* 1F */ i8 growth_def;
	/* 20 */ i8 growth_res;
	/* 21 */ i8 growth_lck;

	/* msg */
	/* 22 */ i8 growth_mag;
	/* 23 */ i8 base_mag;

	/* 24 */ u32 attributes;

	/* 28 */ u8 wexp[UNIT_WEAPON_EXP_COUNT];

	/* 30 */ const struct BanimInfoEnt *banim_info;

	/* 34 */ i8 const *mov_table;
	/* 38 */ i8 const *avo_terrain_table;
	/* 3C */ i8 const *def_terrain_table;
	/* 40 */ i8 const *res_terrain_table;

	/* 44 */ void const *unk_44;
};

struct Unit
{
	/* 00 */ struct PInfo const *pinfo;
	/* 04 */ struct JInfo const *jinfo;
	/* 08 */ i8 level;
	/* 09 */ u8 exp;
	/* 0A */ u8 ai_flags;
	/* 0B */ i8 id;
	/* 0C */ u16 flags;
	/* 0E */ i8 x;
	/* 0F */ i8 y;
	/* 10 */ i8 max_hp;
	/* 11 */ i8 hp;
	/* 12 */ i8 pow;
	/* 13 */ i8 skl;
	/* 14 */ i8 spd;
	/* 15 */ i8 def;
	/* 16 */ i8 res;
	/* 17 */ i8 lck;
	/* 18 */ i8 bonus_con;
	/* 19 */ u8 rescue;
	/* 1A */ i8 bonus_mov;

	/* CHAX */
	/* 1B */ u8 debuff_pow_sign : 1;
		u8 debuff_pow : 3;
		u8 debuff_mag_sign : 1;
		u8 debuff_mag : 3;

	/* 1C */ u16 items[ITEMSLOT_INV_COUNT];
	/* 26 */ u8 wexp[UNIT_WEAPON_EXP_COUNT];
	/* 2E */ u8 status : 4;
	/* 2E */ u8 status_duration : 4;

	/* CHAX */
	/* 2F */ u8 debuff_skl_sign : 1;
		u8 debuff_skl : 3;
		u8 debuff_spd_sign : 1;
		u8 debuff_spd : 3;

	/* 30 */ u8 debuff_lck_sign : 1;
		u8 debuff_lck : 3;
		u8 debuff_def_sign : 1;
		u8 debuff_def : 3;

	/* 31 */ u8 debuff_res_sign : 1;
		u8 debuff_res : 3;
		u8 debuff_mov_sign : 1;
		u8 debuff_mov : 3;

	/* 32 */ u8 torch : 4;
		u8 _unused_32 : 4;

	/* 33 */ u8 mp;

	/**
	 * two part of dynamic skills for allies:
	 * Unit::skills and SkillDynStat::skills
	 */
	/* 34 */ u16 skills[UNIT_DYNAMIC_SKILLS_COUNT];

	/* 3C */ struct UnitSprite *map_sprite;
	/* 40 */ u16 ai_config;
	/* 42 */ u8 ai_a;
	/* 43 */ u8 ai_a_pc;
	/* 44 */ u8 ai_b;
	/* 45 */ u8 ai_b_pc;
	/* 46 */ u8 ai_counter;

	/* CHAX */
	/* 47 */ i8 mag;
};

// UnitInfo is used for constructing new units
struct UnitInfo
{
	/* 00 */ u8 pid;
	/* 01 */ u8 jid;
	/* 02 */ u8 pid_lead;
	/* 03 */ u8 autolevel : 1;
	/* 03 */ u8 faction_id : 2;
	/* 03 */ u8 level : 5;
	/* 04 */ u8 x_load, y_load;
	/* 06 */ u8 x_move, y_move;
	/* 08 */ u8 items[4];
	/* 0C */ u8 ai[4];
};

void InitUnits(void);
void ClearUnit(struct Unit *unit);
void CopyUnit(struct Unit *src, struct Unit *dst);
struct Unit *GetFreeUnit(int faction);
int GetUnitFid(struct Unit *unit);
int GetUnitChibiId(struct Unit *unit);
int GetUnitLeaderPid(struct Unit *unit);
void SetUnitLeaderPid(struct Unit *unit, int pid);
void SetUnitHp(struct Unit *unit, int hp);
void AddUnitHp(struct Unit *unit, int amount);
int GetUnitVision(struct Unit *unit);
char const *GetUnitRescueName(struct Unit *unit);
char const *GetUnitStatusName(struct Unit *unit);
void SetUnitStatus(struct Unit *unit, int status);
struct Unit *GetUnit(int unit_id);
struct JInfo const *GetJInfo(int jid);
struct PInfo const *GetPInfo(int pid);
int GetUnitMapSprite(struct Unit *unit);
bool UnitAddItem(struct Unit *unit, int item);
void UnitRemoveItem(struct Unit *unit, int slot);
void UnitRemoveInvalidItems(struct Unit *unit);
int GetUnitItemCount(struct Unit *unit);
bool UnitHasItem(struct Unit *unit, int item);
int BatchCreateUnits(struct UnitInfo const *info);
struct Unit *CreateUnit(struct UnitInfo const *info);
void UnitInitFromInfo(struct Unit *unit, struct UnitInfo const *info);
void UnitInitStats(struct Unit *unit, struct PInfo const *pinfo);
void UnitInitSupports(struct Unit *unit);
void UnitAutolevelCore(struct Unit *unit, u8 jid, int levelCount);
void UnitApplyBonusLevels(struct Unit *unit, int levelCount);
void UnitAutolevel(struct Unit *unit);
void UnitAutolevelPlayer(struct Unit *unit);
void UnitCheckStatOverflow(struct Unit *unit);
struct Unit *GetUnitByPid(int pid);
bool CanUnitCarry(struct Unit *unit, struct Unit *other);
void UnitRescue(struct Unit *unit, struct Unit *other);
void UnitDropRescue(struct Unit *unit, int x, int y);
bool UnitGiveRescue(struct Unit *unit, struct Unit *other);
void KillUnit(struct Unit *unit);
void UnitChangeFaction(struct Unit *unit, int faction);
bool CanUnitCrossTerrain(struct Unit *unit, int terrain);
void UnitSyncMovement(struct Unit *unit);
void UnitGetDropPositionOnDeath(struct Unit *unit, int *x_out, int *y_out);
void UnitBeginAction(struct Unit *unit);
void UnitBeginReMoveAction(struct Unit *unit);
void func_fe6_08017EDC(int x, int y);
void ClearActiveFactionTurnEndedState(void);
void TickActiveFactionTurnAndListStatusHeals(void);
void ClearMapFadeUnits(void);
void UnitUpdateUsedItem(struct Unit *unit, int item_slot);
int GetUnitAid(struct Unit *unit);
int GetUnitMagRange(struct Unit *unit);
bool UnitKnowsMagic(struct Unit *unit);
void func_fe6_080181B0(struct Unit *unit, int x, int y);
int GetUnitKeyItemSlotForTerrain(struct Unit *unit, int terrain);
int GetAidIconFromAttributes(int attributes);
int GetUnitUseBits(struct Unit *unit);
bool CanActiveUnitStillMove(void);

extern struct Unit *const gUnitLut[0x100];

extern struct Unit *gActiveUnit;

extern u8 EWRAM_DATA gActiveUnitId;
extern struct Vec2i EWRAM_DATA gActiveUnitMoveOrigin;

extern struct Unit EWRAM_DATA gUnitArrayBlue[UNIT_AMOUNT_BLUE];
extern struct Unit EWRAM_DATA gUnitArrayRed[UNIT_AMOUNT_RED];
extern struct Unit EWRAM_DATA gUnitArrayGreen[UNIT_AMOUNT_GREEN];
extern struct Unit EWRAM_DATA gUnitArrayPurple[UNIT_AMOUNT_PURPLE];

#define UNIT_FACTION(unit) ((unit)->id & 0xC0)
#define UNIT_IS_VALID(unit) ((unit) && (unit)->pinfo)
#define UNIT_PID(unit) ((unit)->pinfo->id)
#define UNIT_JID(unit) ((unit)->jinfo->id)
#define UNIT_ATTRIBUTES(unit) (((unit)->pinfo->attributes) | ((unit)->jinfo->attributes))

/*
 * Per-class MP cap, kept outside JInfo so the vanilla job layout stays
 * untouched. Look it up through the reloc cell, never directly.
 */
struct ClassMaxMpConfig
{
	i8 mp;	/* 0..UNIT_MP_MAX; i8 keeps it well inside one byte */
};

extern const struct ClassMaxMpConfig gClassMaxMpConfigTable[0x100];
extern struct ClassMaxMpConfig const *const gpClassMaxMpConfigTable;

/*
 * Per-class MP restored at the start of every turn.  Like the cap it lives
 * outside JInfo, and the reloc cell is the only supported way to read it.
 * Unlisted jobs restore nothing.
 */
struct ClassMpRecoveryConfig
{
	i8 mp;	/* 0..UNIT_MP_MAX; the getter is the only reader */
};

extern const struct ClassMpRecoveryConfig gClassMpRecoveryConfigTable[0x100];
extern struct ClassMpRecoveryConfig const *const gpClassMpRecoveryConfigTable;

#define UNIT_HP_CAP(unit)  (UNIT_FACTION(unit) == FACTION_RED ? 80 : 60)
#define UNIT_POW_CAP(unit) ((unit)->jinfo->max_pow)
#define UNIT_MAG_CAP(unit) ((unit)->jinfo->max_mag)
#define UNIT_MP_CAP(unit)  (gpClassMaxMpConfigTable[UNIT_JID(unit)].mp)

/*
 * Absolute MP ceiling.  It is only a safety clamp: the real value comes from
 * UNIT_MP_CAP() plus the character modifier.  MsuPackedUnitAlly stores the pool
 * in a full byte, so the limit is the stat screen's two-digit field rather than
 * the old 4-bit (0..15) one -- keep it at or below 99.
 */
#define UNIT_MP_MAX (99)
#define UNIT_SKL_CAP(unit) ((unit)->jinfo->max_skl)
#define UNIT_SPD_CAP(unit) ((unit)->jinfo->max_spd)
#define UNIT_DEF_CAP(unit) ((unit)->jinfo->max_def)
#define UNIT_RES_CAP(unit) ((unit)->jinfo->max_res)
#define UNIT_LCK_CAP(unit) (30)
#define UNIT_CON_CAP(unit) (!!(UNIT_ATTRIBUTES(unit) & UNIT_ATTR_PROMOTED) ? 25 : 20) // ((unit)->jinfo->max_con)
#define UNIT_MOV_CAP(unit) (15)

#define UNIT_CON_BASE(unit) ((unit)->jinfo->base_con + (unit)->pinfo->bonus_con)
#define UNIT_MOV_BASE(unit) ((unit)->jinfo->base_mov)

#define UNIT_CON(unit) (UNIT_CON_BASE(unit) + (unit)->bonus_con)
#define UNIT_MOV(unit) ((unit)->bonus_mov + UNIT_MOV_BASE(unit))

// The following macros are helpers for building loops that go through all units
// whether or not those are necessary is debatable

#define FOR_UNITS(begin, end, var_name, body)        \
{                                                    \
	int _uid;                                    \
	struct Unit *var_name;                       \
	for (_uid = (begin); _uid < (end); ++_uid) { \
		var_name = GetUnit(_uid);            \
		if (!var_name)                       \
			continue;                    \
		if (!var_name->pinfo)                \
			continue;                    \
		body                                 \
	}                                            \
}

#define FOR_UNITS_FACTION(faction, var_name, body) \
	FOR_UNITS((faction) + 1, (faction) + 0x40, var_name, body)

#define FOR_UNITS_ALL(var_name, body) \
	FOR_UNITS(1, 0xC0, var_name, body)

/******************
 *   CHAX time!
 *****************/

/* status-getter */
int GetUnitCurrentHp(struct Unit *unit);
int GetUnitMaxHp(struct Unit *unit);
int GetUnitCurrentMp(struct Unit *unit);
int GetUnitMaxMp(struct Unit *unit);
int GetUnitMpRecovery(struct Unit *unit);
void RecoverUnitMp(struct Unit *unit);
int GetUnitMagic(struct Unit *unit);
int GetUnitPower(struct Unit *unit);
int GetUnitSkill(struct Unit *unit);
int GetUnitSpeed(struct Unit *unit);
int GetUnitDefense(struct Unit *unit);
int GetUnitResistance(struct Unit *unit);
int GetUnitLuck(struct Unit *unit);
int GetUnitMovement(struct Unit *unit);
int GetUnitCon(struct Unit *unit);

/**
 * max status
 * in replace of UNIT_HP_CAP
 */
struct UnitMaxStatusConfig
{
	i8 hp, mag, mp, pow, skl, spd, def, res, lck, con, mov;
	u8 _pad_[2];
};

extern const struct UnitMaxStatusConfig gUnitMaxStatusConfigTable[0x100];
extern struct UnitMaxStatusConfig const *const gpUnitMaxStatusConfigTable;

int GetUnitMaxStatusHp(struct Unit *unit);
int GetUnitMaxStatusPow(struct Unit *unit);
int GetUnitMaxStatusMag(struct Unit *unit);
int GetUnitMaxStatusMp(struct Unit *unit);
int GetUnitMaxStatusSkl(struct Unit *unit);
int GetUnitMaxStatusSpd(struct Unit *unit);
int GetUnitMaxStatusLck(struct Unit *unit);
int GetUnitMaxStatusDef(struct Unit *unit);
int GetUnitMaxStatusRes(struct Unit *unit);
int GetUnitMaxStatusMov(struct Unit *unit);
int GetUnitMaxStatusCon(struct Unit *unit);

/* dura status */
enum dura_status_type
{
	DURA_STATUS_POW = 0,
	DURA_STATUS_MAG,
	DURA_STATUS_SKL,
	DURA_STATUS_SPD,
	DURA_STATUS_LCK,
	DURA_STATUS_DEF,
	DURA_STATUS_RES,

	DURA_STATUS_MAX
};

int GetDuraStatusVal(struct Unit *unit, enum dura_status_type type);
void SetDuraStatusVal(struct Unit *unit, enum dura_status_type type, int val);
void TickDuraStatus(struct Unit *unit);
void CleanupDuraStatus(struct Unit *unit);

int MSG_DuraStatusPow(int status, struct Unit *unit);
int MSG_DuraStatusMag(int status, struct Unit *unit);
int MSG_DuraStatusSkl(int status, struct Unit *unit);
int MSG_DuraStatusSpd(int status, struct Unit *unit);
int MSG_DuraStatusLck(int status, struct Unit *unit);
int MSG_DuraStatusDef(int status, struct Unit *unit);
int MSG_DuraStatusRes(int status, struct Unit *unit);

#endif // UNIT_H

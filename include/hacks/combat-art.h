#pragma once

#include "prelude.h"
#include "proc.h"
#include "item.h"
#include "unit.h"

#include "constants/combat-arts.h"

struct BattleUnit;

/*
 * Combat arts, after the fe8u cskillsys kernel but reworked for this repo.
 *
 * An art is a data row: stat corrections, weapon cost, range, effectiveness
 * and debuff all live in struct CombatArtInfo, so adding an ordinary art is a
 * data edit.  The few arts that need code hang a struct CombatArtEffect off
 * the row instead of growing another switch in the battle core.
 *
 * Phase 1 scope (see docs/combat-art-port.md):
 *   - acquisition from rank tables and the weapon table
 *   - battle integration: stat corrections, effectiveness, magic attack,
 *     follow-up rule, per-hit weapon cost, debuff, per-hit hook
 *   - one two-step command (art list, then the normal target selection)
 * Phase 2 (target selection):
 *   - left/right cycle the pending art in the attack map select, exactly like
 *     the fe8u cskillsys kernel: only arts whose reach still covers the
 *     current target are accepted, so the cursor never jumps; up/down keep
 *     moving between targets
 *   - R shows the art panel (its description carries the numbers)
 * The art name inside the battle preview panel and the manim/banim
 * presentation are still later phases.
 */

#define COMBART_VALID(cid) (((cid) > CID_NONE) && ((cid) < 0xFF))
#define COMBART_WTYPE_ANY ((u8)(-1))

/*
 * How many arts one unit may pick from.  The roster is rebuilt from the tables
 * on demand, so this only caps the menu.
 */
#define COMBART_LIST_MAX 8

enum combat_art_double {
	/* The art never grants a follow-up. */
	COMBART_DOUBLE_DISABLED = 0,

	/* Follow-up is decided by the normal speed rule. */
	COMBART_DOUBLE_ENABLED,

	/* The art always grants a follow-up, regardless of speed. */
	COMBART_DOUBLE_FORCE_ENABLED,
};

/*
 * Code an art needs beyond its data row.  Both callbacks are optional and run
 * only while the art is in force on the battle unit.
 */
struct CombatArtEffect {
	/* Once per battle direction, after the vanilla stat calc. */
	void (*prebattle)(struct BattleUnit *bu, struct BattleUnit *foe);

	/* Every hit, after the critical roll and before damage is computed. */
	void (*hit)(struct BattleUnit *bu, struct BattleUnit *foe);
};

/*
 * One art.
 *
 * eff_list is a 0-terminated class id list in the same format as
 * IInfo::effectiveness (see JList_* in gameinfo/misc/itemuse_info.c).  NULL
 * means the art has no effectiveness of its own.
 *
 * param_a / param_b are free for the art's effect hook, mirroring the way a
 * skill reads SKILL_EFF0 / SKILL_EFF1.
 *
 * debuff_val == 0 means "no debuff"; otherwise debuff_type is applied to the
 * struck unit with that (negative) value through SetDuraStatusVal().
 */
struct CombatArtInfo {
	const u8 *icon;
	const u8 *eff_list;
	const struct CombatArtEffect *effect;

	u16 name, desc;

	/* Additional weapon range (bows and magic mostly). */
	i8 range_bonus;

	/* Battle stat corrections, applied before the skill loops. */
	i8 atk, def, hit, avo, crit, dodge;

	/* Parameters for effect->prebattle / effect->hit. */
	i8 param_a, param_b;

	/* Weapon uses spent per hit; 1 = the same as a plain attack, 0 = free. */
	u8 cost;

	/*
	 * MP spent once per attack (not per hit), before the first hit.  This is
	 * the art's main price; weapon durability is the secondary one.  0 means
	 * free.
	 */
	u8 mp_cost;

	/* ITEM_KIND_*, or COMBART_WTYPE_ANY. */
	u8 wtype;

	/* enum combat_art_double */
	u8 double_attack;

	/* Attacks with MAG and is answered by RES. */
	u8 magic_attack;

	/* enum dura_status_type, used when debuff_val != 0. */
	u8 debuff_type;
	i8 debuff_val;
	u8 aoe_debuff;
};

extern struct CombatArtInfo const gCombatArtInfo[0x100];
extern struct CombatArtInfo const *const gpCombatArtInfo;

/*
 * Weapon/rank acquisition tables.  All of them live in the user data area and
 * are reached through the gp* cells in src/reloc/Reloc.S.
 */
extern const u8 gCombatArtWeaponTable[0x100];
extern u8 const *const gpCombatArtWeaponTable;

#define COMBART_RANK_AMT (WPN_LEVEL_S + 1)

/*
 * "At this weapon rank, this weapon kind unlocks this art."  The table is far
 * bigger than the number of arts on purpose: designers fill sparse cells.
 */
struct CombatArtRankTable {
	u8 cid[UNIT_WEAPON_EXP_COUNT][COMBART_RANK_AMT];
};

extern struct CombatArtRankTable const gCombatArtRankPTable[0x100];
extern struct CombatArtRankTable const *const gpCombatArtRankPTable;
extern struct CombatArtRankTable const gCombatArtRankJTable[0x100];
extern struct CombatArtRankTable const *const gpCombatArtRankJTable;
extern struct CombatArtRankTable const gCombatArtRankDefaultTable;
extern struct CombatArtRankTable const *const gpCombatArtRankDefaultTable;

/*
 * Per-unit art roster.  Every entry remembers the inventory slot that grants
 * the art, so selecting it knows which weapon to equip.
 */
struct CombatArtListEnt {
	u8 cid;
	u8 slot;
};

struct CombatArtList {
	u8 amt;
	struct CombatArtListEnt ent[COMBART_LIST_MAX];
};

/* Info getters. */
const struct CombatArtInfo *GetCombatArtInfo(u8 cid);
u16 GetCombatArtNameId(u8 cid);
u16 GetCombatArtDescId(u8 cid);
char *GetCombatArtNameStr(u8 cid);
char *GetCombatArtDescStr(u8 cid);

/*
 * Palette bank the art icon must be drawn with.  Dedicated art icons live on
 * the main icon palette; the weapon-kind icon fallback lives on the second
 * one, so the caller has to ask instead of hardcoding BGPAL_ICONS.
 */
int GetCombatArtIconPalette(u8 cid);

/* Roster for the unit's inventory; rebuilt when any input changes. */
struct CombatArtList *GetCombatArtList(struct Unit *unit);
struct CombatArtList *GetCombatArtListForItem(struct Unit *unit, int item);
bool CanUnitPlayCombatArt(struct Unit *unit);

/*
 * MP price of one art.  This is the only place the price is computed, so the
 * discount ladder (own SID_MpCostDown plus the best aura in range) reaches
 * every consumer: the art command, the target-selection ring, the name plate
 * and the battle entry.  A priced art never drops below MP_COST_MIN.
 *
 * The price is charged once per attack, not once per hit: an art is a single
 * technique per exchange, so a forced follow-up does not double it.  The
 * battle entry is the only payer (BattleGenerateRealInternal), which keeps the
 * forecast free.
 */
int GetCombatArtMpCost(struct Unit *unit, u8 cid);
bool CanUnitPayCombatArt(struct Unit *unit, u8 cid);
bool TryPayCombatArtMpCost(struct Unit *unit, u8 cid);

/* Range helpers.  The bonus is 0 unless the art matches the item's kind. */
int GetCombatArtRangeBonus(u8 cid, int item);
int GetItemMaxRangeForArt(struct Unit *unit, int item, u8 cid);

/* Reach mask (bit N = distance N) for one art, and the union over the list. */
u32 GetCombatArtReach(struct Unit *unit, int item, u8 cid);
u32 GetUnitCombatArtReach(struct Unit *unit);

/*
 * Target-selection art switcher, the fe8u cskillsys behaviour.  Walk the
 * unit's art roster in direction `dir` (+1 = right, -1 = left, wrapping) and
 * return the first stop whose weapon still reaches (target_x, target_y),
 * leaving its inventory slot in *slot_out.  The ring ends with the no-art
 * stop: CID_NONE returned together with *plain_out = TRUE means "fight with
 * the equipped weapon, drop the art", so the caller can toggle the art off
 * without leaving target selection.  CID_NONE with *plain_out = FALSE means
 * nothing matched, so the caller can leave the horizontal press to the
 * vanilla target move.  cur_cid may be CID_NONE to start from the no-art
 * stop and walk back into the roster.
 *
 * The roster is only read; nothing global (target list, range maps) is
 * rewritten here, so a failed attempt leaves the map select untouched.
 */
u8 CombatArt_SwitchArtForTarget(struct Unit *unit, u8 cur_cid,
				int dir, int target_x, int target_y,
				int *slot_out, bool *plain_out);

/*
 * Target-selection name plate.  The rounded block lives on BG2 and is blended
 * with the map through BLDCNT (the promotion screen's side-panel recipe); the
 * name itself is drawn on BG0, which is outside the blend targets, so it stays
 * opaque.  Show() lays the plate out on the side the battle forecast is not
 * using, Redraw() repaints it after the forecast wipes the text layers, and
 * Hide() restores both layers plus the blend state.  A "SELECT" key-cap sprite
 * (the fe8u prep screen's button) hangs below the plate.
 */
void CombatArtBox_Show(u8 cid);
void CombatArtBox_Redraw(void);
void CombatArtBox_Hide(void);
bool CombatArtBox_GetAnchor(int *x_px, int *y_px);

extern u8 const Img_CombatArtSelectButton[];
extern u16 const Pal_CombatArtSelectButton[];

/*
 * Art range bonus for a unit that is currently fighting.  Only the battle
 * units carry an art; a map unit never does, so menu range display stays
 * vanilla unless the caller asks for a specific art.
 */
int GetUnitCombatArtRangeBonus(struct Unit *unit, int item);

/* Target list for "this unit, this weapon, this art"; used by the art menu. */
void ListCombatArtTargets(struct Unit *unit, int item, u8 cid);
/* Weapon's own reach plus every art it grants; for the art weapon menu. */
void ListWeaponAndArtTargets(struct Unit *unit, int item);

/* Battle integration. */
bool IsCombatArtEffectiveAgainst(struct BattleUnit *attacker,
				 struct BattleUnit *defender);
void PreBattleCalc_CombatArt(struct BattleUnit *attacker,
			     struct BattleUnit *defender);
void CombatArt_OnHit(struct BattleUnit *attacker, struct BattleUnit *defender);
int GetCombatArtWeaponCost(struct BattleUnit *bu);
bool PostActionCombatArtDebuff(ProcPtr parent);

/* Per-art effects referenced from the data rows. */
extern const struct CombatArtEffect gCombatArtEffectSoulblade;
extern const struct CombatArtEffect gCombatArtEffectVengeance;
extern const struct CombatArtEffect gCombatArtEffectLightningAxe;
extern const struct CombatArtEffect gCombatArtEffectBloodTribute;

#include "prelude.h"
#include "hardware.h"
#include "sound.h"
#include "spriteanim.h"
#include "unit.h"
#include "mu.h"
#include "bm.h"
#include "unitsprite.h"
#include "icon.h"
#include "ui.h"
#include "manim.h"

#include "map-anim.h"
#include "mapselect.h"
#include "skill-sys.h"
#include "constants/songs.h"
#include "constants/videoalloc_global.h"

/*
 * Map MP animation, the MP twin of HealAnim.c.
 *
 * Same three layers as the heal act, but the gauge and the value are the MP
 * pool instead of HP, and the effect is the pure water act instead of the heal
 * glow:
 * - StartMapMpAnim() is the outer "use item" act with the mp gauge.
 * - StartMapSkillMpAnim() puts the shared skill activation in front and runs
 *   the gauge from its callback.
 * - StartMapMpEffect() is the gauge itself: count the pool up to
 *   GetUnitMaxMp() with the bar and play the pure water fx.
 *
 * The HP path lives in HealAnim.c and does not know about this file; the two
 * only meet through the declarations in map-anim.h.
 */

enum {
	MP_ANIM_POSE_FRAMES = 30,	/* the "use item" pose before the effect */
	MP_ANIM_BAR_HOLD = 10,		/* full gauge, before it goes away */

	MP_BAR_DIGITS = 3,		/* mp number in front of the gauge */
	MP_BAR_SEGMENTS = 6,		/* gauge tiles, see gManimHpBarTilesBaseInfo */
	MP_BAR_WIDTH = MP_BAR_DIGITS + MP_BAR_SEGMENTS,

	/* "MP" label goes right after the gauge */
	MP_BAR_LABEL_X = MP_BAR_SEGMENTS,
	MP_BAR_LABEL_CHR = BGCHR_MANIM_HPBAR + 55,
	MP_BAR_LABEL_LEN = 2,

	/* The gauge art sits where the map ui / window frame keep their own chr,
	 * so the teardown below has to put those back (as Manim_Finish() does).
	 * The mp gauge uses the same info palette as the hp gauge; the map tile
	 * palettes are left alone.
	 */
	MP_BAR_PAL = BGPAL_MANIM_INFO,
};

/*
 * The mp gauge reuses the hp gauge art (Img_ManimHpBar) and its palette
 * (Pal_ManimWindowHpBar), with the fill ramp (indices 4..8, the orange ->
 * yellow -> green scale the art uses) rotated so its red moves into green and
 * its green into blue: the bar then reads as a cyan -> deep blue ramp.  The
 * frame and outline entries (0..3), the white (9) and the unused tail are
 * copied verbatim, so the gauge keeps its shape and only the fill changes.
 *
 * Index 4..8, source -> mp:
 *	0x8B5F (31,26, 2) -> 0x6BE0 ( 0,31,26)
 *	0x83FF (31,31, 0) -> 0x7FE0 ( 0,31,31)
 *	0x83FA (26,31, 0) -> 0x7F40 ( 0,26,31)
 *	0x83F2 (18,31, 0) -> 0x7E40 ( 0,18,31)
 *	0x83C1 ( 1,30, 0) -> 0x7820 ( 0, 1,30)
 */
static u16 const sMpBarPal[16] = {
	0x5355, 0x825D, 0x00CE, 0x96BF,
	0x6BE0, 0x7FE0, 0x7F40, 0x7E40,
	0x7820, 0xFFFF, 0x098F, 0x0129,
	0xEBFC, 0x5355, 0x5355, 0x5355,
};

/* 8x8 4bpp "M" and "P" tiles, colour index 9 (white in the bar palette). */
static u32 const sMpLabelM[8] = {
	0x09000090, 0x99000099, 0x09099090, 0x09900990,
	0x09000090, 0x09000090, 0x09000090, 0x00000000,
};

static u32 const sMpLabelP[8] = {
	0x00999999, 0x90000090, 0x90000090, 0x00999999,
	0x00000090, 0x00000090, 0x00000090, 0x00000000,
};

struct ProcMapMpAnim {
	PROC_HEADER;

	/* 2C */ struct Unit *unit;
	/* 30 */ int amount;

	/* 34 */ int mp_shown_q4;	/* displayed mp, manim keeps 4 fractional bits */
	/* 38 */ int mp_target;	/* clamped mp the gauge counts up to */
	/* 3C */ int bar_x;		/* BG0 tilemap spot of the number block */
	/* 40 */ int bar_y;
	/* 44 */ bool mu_generated;	/* we hid the sprite, so we put it back */
};

static void map_mp_bar_put(struct ProcMapMpAnim *proc)
{
	u16 *tm = gBg0Tm + TM_OFFSET(proc->bar_x, proc->bar_y);
	int value = proc->mp_shown_q4 >> 4;

	/* PutManimWindowNumber() takes the rightmost digit and writes leftwards. */
	PutManimWindowNumber(tm - 1, value,
		TILEREF(BGCHR_MANIM_INFOFRAME + 31, MP_BAR_PAL),
		MP_BAR_DIGITS, 0);

	PutManimWindowBar(tm, GetUnitMaxMp(proc->unit), value, 0,
		gManimHpBarTilesBaseInfo);

	/* "MP" right after the gauge. */
	tm[MP_BAR_LABEL_X] = TILEREF(MP_BAR_LABEL_CHR, MP_BAR_PAL);
	tm[MP_BAR_LABEL_X + 1] = TILEREF(MP_BAR_LABEL_CHR + 1, MP_BAR_PAL);

	EnableBgSync(BG0_SYNC_BIT);
}

static void map_mp_bar_clear(struct ProcMapMpAnim *proc)
{
	u16 *tm = gBg0Tm + TM_OFFSET(proc->bar_x - MP_BAR_DIGITS, proc->bar_y);
	int i;

	for (i = 0; i < MP_BAR_WIDTH + MP_BAR_LABEL_LEN; i++)
		tm[i] = 0;

	EnableBgSync(BG0_SYNC_BIT);
}

static void map_mp_anim_init(struct ProcMapMpAnim *proc)
{
	struct Unit *unit = proc->unit;
	struct MuProc *mu;

	/*
	 * Drop stale Mus (a battle leaves one behind), but do not rebuild the
	 * unit sprites here: during an action gMapUnit can be cleared for the
	 * unit, and RefreshUnitSprites() would then drop its map_sprite, leaving
	 * no sprite once the Mu goes away.
	 */
	EndAllMus();

	HideUnitSprite(unit);
	mu = StartMu(unit);
	proc->mu_generated = true;

	if (mu) {
		SetMuDefaultFacing(mu);
		FreezeSpriteAnim(mu->sprite_anim);
	}

	SetBlendNone();

	CameraMoveWatchPosition(proc, unit->x, unit->y);
}

static void map_mp_anim_pose(struct ProcMapMpAnim *proc)
{
	struct MuProc *mu = GetUnitMu(proc->unit);

	if (mu)
		StartMuActionAnim(mu);
}

static void map_mp_effect_apply(struct ProcMapMpAnim *proc)
{
	int value = GetUnitCurrentMp(proc->unit);
	int max = GetUnitMaxMp(proc->unit);

	/* The gauge starts at the current pool and counts up to the target; the
	 * pool itself follows the gauge in map_mp_effect_loop(), so the recovery
	 * is visible instead of the mp jumping to the new value up front. */
	proc->mp_shown_q4 = value << 4;

	value += proc->amount;

	if (value > max)
		value = max;

	proc->mp_target = value;
}

static void map_mp_effect_start_bar(struct ProcMapMpAnim *proc)
{
	struct Unit *unit = proc->unit;
	int x = SCREEN_TILE_X(unit->x);
	int y = SCREEN_TILE_Y(unit->y);

	UnpackManimWindowGraphics(Img_ManimHpBar);

	/* UnpackManimWindowGraphics() put the hp palette in place; swap in ours. */
	ApplyPalette(sMpBarPal, MP_BAR_PAL);

	/*
	 * The hp bar art ends at BGCHR_MANIM_HPBAR + 54; the two label tiles
	 * live right after it, outside the art that UnpackManimWindowGraphics
	 * rewrites.  Use the same VRAM base as that art (no GetBgChrOffset):
	 * the gauge is drawn in the BG0 chr window starting at VRAM.
	 */
	CpuFastCopy(sMpLabelM,
		(void *) (VRAM + CHR_SIZE * MP_BAR_LABEL_CHR),
		sizeof(sMpLabelM));
	CpuFastCopy(sMpLabelP,
		(void *) (VRAM + CHR_SIZE * (MP_BAR_LABEL_CHR + 1)),
		sizeof(sMpLabelP));

	/*
	 * The gauge is centered under the unit's feet (48 px against a 16 px
	 * sprite means it starts two tiles left), with the mp number right in
	 * front of its left end and the "MP" label after its right end.
	 */
	proc->bar_x = x - 2;
	proc->bar_y = y + 2;

	if (proc->bar_x < MP_BAR_DIGITS)
		proc->bar_x = MP_BAR_DIGITS;

	if (proc->bar_x > DISPLAY_WIDTH / 8 - (MP_BAR_SEGMENTS + MP_BAR_LABEL_LEN))
		proc->bar_x = DISPLAY_WIDTH / 8 - (MP_BAR_SEGMENTS + MP_BAR_LABEL_LEN);

	if (proc->bar_y > DISPLAY_HEIGHT / 8 - 1)
		proc->bar_y = DISPLAY_HEIGHT / 8 - 1;

	map_mp_bar_put(proc);
}

static void map_mp_effect_start_fx(struct ProcMapMpAnim *proc)
{
	/*
	 * The pure water act: its own proc applies Pal_ManimPureWater to the effect
	 * slot, so there is no one-frame palette flash to preload for, unlike the
	 * heal glow.  It also plays its own SE.
	 */
	StartManimAntitoxinFx(proc->unit, Img_ManimAntitoxin, Pal_ManimPureWater);
}

static void map_mp_effect_loop(struct ProcMapMpAnim *proc)
{
	int target_q4 = proc->mp_target << 4;
	int val = proc->mp_shown_q4;

	/*
	 * Same counting rate as the manim gauge: a quarter point per frame, one
	 * SONG_75 tick per whole point.
	 */
	if (val > target_q4) {
		val -= 16;
	} else if (val < target_q4) {
		val += 4;

		if (val % 16 == 0)
			PlaySe(SONG_75);
	}

	if (val != proc->mp_shown_q4) {
		proc->mp_shown_q4 = val;

		/* The pool rises with the gauge, which is the whole point of the act. */
		proc->unit->mp = val >> 4;

		map_mp_bar_put(proc);
	}

	if (val == target_q4 && !Proc_Exists(ProcScr_ManimAntitoxinFx))
		Proc_Break(proc);
}

static void map_mp_effect_end(struct ProcMapMpAnim *proc)
{
	map_mp_bar_clear(proc);

	/* Give the map ui/window frame their graphics and palettes back. */
	UnpackUiWindowFrameGraphics();
	ApplyIconPalettes(BGPAL_ICONS);

	InitBmBgLayers();
}

static void map_mp_anim_end(struct ProcMapMpAnim *proc)
{
	struct MuProc *mu = GetUnitMu(proc->unit);

	ShowUnitSprite(proc->unit);
	ForceSyncUnitSpriteSheet();

	/* Same as muskillanim_end(): keep the Mu until the action's EndAllMus(). */
	if (mu) {
		SetMuDefaultFacing(mu);
		ResetSpriteAnimClock(mu->sprite_anim);
	}

	ResetUnitSpritHover();
}

static void map_mp_anim_start_effect(struct ProcMapMpAnim *proc)
{
	StartMapMpEffect(proc, proc->unit, proc->amount);
}

static const struct ProcScr ProcScr_MapMpEffect[] = {
	PROC_YIELD,
	PROC_CALL(map_mp_effect_apply),
	PROC_CALL(map_mp_effect_start_bar),
	PROC_CALL(map_mp_effect_start_fx),
	PROC_REPEAT(map_mp_effect_loop),
	PROC_SLEEP(MP_ANIM_BAR_HOLD),
	PROC_CALL(map_mp_effect_end),
	PROC_END
};

static const struct ProcScr ProcScr_MapMpAnim[] = {
	PROC_YIELD,
	PROC_CALL(map_mp_anim_init),
	PROC_YIELD,
	PROC_CALL(map_mp_anim_pose),
	PROC_SLEEP(MP_ANIM_POSE_FRAMES),
	PROC_CALL(map_mp_anim_start_effect),
	PROC_YIELD,
	PROC_CALL(map_mp_anim_end),
	PROC_END
};

void StartMapMpAnim(ProcPtr parent, struct Unit *unit, int amount)
{
	struct ProcMapMpAnim *proc;

	if (parent)
		proc = SpawnProcLocking(ProcScr_MapMpAnim, parent);
	else
		proc = SpawnProc(ProcScr_MapMpAnim, PROC_TREE_3);

	proc->unit = unit;
	proc->amount = amount;
	proc->mu_generated = false;
}

/*
 * Skill shell: the mp request rides in the shell proc, the effect runs from
 * the animation callback through proc_parent, exactly like the heal shell.
 */
struct ProcMapSkillMpAnim {
	PROC_HEADER;

	/* 2C */ struct Unit *unit;
	/* 30 */ int amount;
	/* 34 */ u16 sid;
};

static void map_skill_mp_effect(ProcPtr proc)
{
	/* proc is the Mu skill animation started below, so its parent is us. */
	struct ProcMapSkillMpAnim *self =
		(struct ProcMapSkillMpAnim *) ((struct Proc *) proc)->proc_parent;

	StartMapMpEffect(proc, self->unit, self->amount);
}

static void map_skill_mp_start(struct ProcMapSkillMpAnim *proc)
{
	NewMuSkillAnim(proc->unit, proc->sid, proc, map_skill_mp_effect, NULL);
}

static const struct ProcScr ProcScr_MapSkillMpAnim[] = {
	PROC_YIELD,
	PROC_CALL(map_skill_mp_start),
	/* Locked by the animation child until the mp effect is over. */
	PROC_YIELD,
	PROC_END
};

void StartMapSkillMpAnim(ProcPtr parent, struct Unit *unit, int amount, u16 sid)
{
	struct ProcMapSkillMpAnim *proc;

	if (!SKILL_IS_VALID(sid)) {
		/* No icon to pop: the plain mp act is the whole animation. */
		StartMapMpAnim(parent, unit, amount);
		return;
	}

	if (parent)
		proc = SpawnProcLocking(ProcScr_MapSkillMpAnim, parent);
	else
		proc = SpawnProc(ProcScr_MapSkillMpAnim, PROC_TREE_3);

	proc->unit = unit;
	proc->amount = amount;
	proc->sid = sid;
}

void StartMapMpEffect(ProcPtr parent, struct Unit *unit, int amount)
{
	struct ProcMapMpAnim *proc;

	if (parent)
		proc = SpawnProcLocking(ProcScr_MapMpEffect, parent);
	else
		proc = SpawnProc(ProcScr_MapMpEffect, PROC_TREE_3);

	proc->unit = unit;
	proc->amount = amount;
	proc->mu_generated = false;
}

bool MapMpAnimExists(void)
{
	return Proc_Exists(ProcScr_MapMpAnim)
		|| Proc_Exists(ProcScr_MapSkillMpAnim)
		|| Proc_Exists(ProcScr_MapMpEffect);
}

/*
 * MP staff act.
 *
 * The caster takes the "use staff" pose first (a map Mu, no gManimSt), then
 * the mp effect plays on each target in turn.  The targets are not the ones
 * acting, so they only get StartMapMpEffect(): gauge plus pure water, no Mu
 * and no pose.
 *
 * The camera is moved before each gauge: the bar is built from the screen
 * position when the effect starts, so it has to wait for the camera to settle.
 *
 * Targets are unit ids: the caller's target list (gTargetList) does not
 * survive an animation, and a proc's user area is much smaller than 64 ids.
 */
enum {
	MP_STAFF_ACT_MAX_TARGETS = MAPSELECT_MAX_TARGETS,
	MP_STAFF_ACT_POSE_FRAMES = 30,	/* caster pose, same as the manim staffs */
};

static EWRAM_DATA u8 sMpStaffActTargets[MP_STAFF_ACT_MAX_TARGETS];

struct ProcMapMpStaffAct {
	PROC_HEADER;

	struct Unit *caster;
	int amount;
	int index, count;
	int phase;
};

static void map_mp_staff_act_init(struct ProcMapMpStaffAct *proc)
{
	struct Unit *target;
	struct MuProc *mu;

	proc->index = 0;
	proc->phase = 0;

	/* A battle leaves a Mu behind; drop it like the other map acts do. */
	EndAllMus();

	HideUnitSprite(proc->caster);
	mu = StartMu(proc->caster);

	if (mu) {
		target = proc->count > 0 ? GetUnit(sMpStaffActTargets[0]) : NULL;

		if (target)
			SetMuFacing(mu, GetFacingFromTo(proc->caster->x, proc->caster->y, target->x, target->y));
		else
			SetMuDefaultFacing(mu);

		FreezeSpriteAnim(mu->sprite_anim);
	}

	SetBlendNone();
	CameraMoveWatchPosition(proc, proc->caster->x, proc->caster->y);
}

static void map_mp_staff_act_pose(struct ProcMapMpStaffAct *proc)
{
	struct MuProc *mu = GetUnitMu(proc->caster);

	if (mu)
		StartMuActionAnim(mu);
}

static void map_mp_staff_act_target(struct ProcMapMpStaffAct *proc)
{
	struct Unit *unit;

	if (proc->index >= proc->count) {
		Proc_Break(proc);
		return;
	}

	switch (proc->phase) {
	case 0:
		unit = GetUnit(sMpStaffActTargets[proc->index]);
		proc->phase = 1;

		if (unit)
			CameraMoveWatchPosition(proc, unit->x, unit->y);

		break;

	case 1:
		/* The camera move locks us while it runs, so this normally
		 * passes on the frame it settles. */
		if (Proc_Exists(ProcScr_CamMove))
			return;

		unit = GetUnit(sMpStaffActTargets[proc->index]);
		proc->phase = 2;

		if (unit)
			StartMapMpEffect(proc, unit, proc->amount);

		break;

	default:
		/* The effect child locked us until it was over. */
		proc->index++;
		proc->phase = 0;
		break;
	}
}

static void map_mp_staff_act_end(struct ProcMapMpStaffAct *proc)
{
	struct MuProc *mu = GetUnitMu(proc->caster);

	ShowUnitSprite(proc->caster);
	ForceSyncUnitSpriteSheet();

	/* Leave the Mu to the action's EndAllMus(), as the other map acts do. */
	if (mu) {
		SetMuDefaultFacing(mu);
		ResetSpriteAnimClock(mu->sprite_anim);
	}

	ResetUnitSpritHover();
}

static const struct ProcScr ProcScr_MapMpStaffAct[] = {
	PROC_YIELD,
	PROC_CALL(map_mp_staff_act_init),
	PROC_WHILE_EXISTS(ProcScr_CamMove),
	PROC_CALL(map_mp_staff_act_pose),
	PROC_SLEEP(MP_STAFF_ACT_POSE_FRAMES),
	PROC_REPEAT(map_mp_staff_act_target),
	PROC_CALL(map_mp_staff_act_end),
	PROC_END
};

void StartMapMpStaffAct(ProcPtr parent, struct Unit *caster, u8 const *targets, int count, int amount)
{
	struct ProcMapMpStaffAct *proc;
	int i;

	if (count <= 0)
		return;

	if (count > MP_STAFF_ACT_MAX_TARGETS)
		count = MP_STAFF_ACT_MAX_TARGETS;

	for (i = 0; i < count; i++)
		sMpStaffActTargets[i] = targets[i];

	if (parent)
		proc = SpawnProcLocking(ProcScr_MapMpStaffAct, parent);
	else
		proc = SpawnProc(ProcScr_MapMpStaffAct, PROC_TREE_3);

	proc->caster = caster;
	proc->amount = amount;
	proc->index = 0;
	proc->count = count;
	proc->phase = 0;
}

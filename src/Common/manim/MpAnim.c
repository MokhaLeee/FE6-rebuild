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
#include "skill-sys.h"
#include "constants/songs.h"
#include "constants/videoalloc_global.h"

/*
 * Map MP animation, the MP twin of HealAnim.c.
 *
 * Same three layers as the heal act, but the gauge and the value are the MP
 * pool instead of HP:
 * - StartMapMpAnim() is the outer "use item" act with the mp gauge.
 * - StartMapSkillMpAnim() puts the shared skill activation in front and runs
 *   the gauge from its callback.
 * - StartMapMpEffect() is the gauge itself: add to Unit::mp, clamp to
 *   GetUnitMaxMp(), bloom the glow and count the bar up.
 *
 * The HP path lives in HealAnim.c and does not know about this file; the two
 * only meet through the declarations in map-anim.h.
 */

enum {
	MP_ANIM_POSE_FRAMES = 30,	/* the "use item" pose before the glow */
	MP_ANIM_BAR_HOLD = 10,		/* full gauge, before it goes away */
	MP_ANIM_ALPHA_MAX = 16,

	MP_BAR_DIGITS = 3,		/* mp number in front of the gauge */
	MP_BAR_SEGMENTS = 6,		/* gauge tiles, see gManimHpBarTilesBaseInfo */
	MP_BAR_WIDTH = MP_BAR_DIGITS + MP_BAR_SEGMENTS,

	/* The gauge art sits where the map ui / window frame keep their own chr,
	 * so the teardown below has to put those back (as Manim_Finish() does).
	 */
	MP_BAR_PAL = BGPAL_MANIM_INFO,
};

struct ProcMapMpAnim {
	PROC_HEADER;

	/* 2C */ struct Unit *unit;
	/* 30 */ int amount;

	/* 34 */ int mp_shown_q4;	/* displayed mp, manim keeps 4 fractional bits */
	/* 38 */ int bar_x;		/* BG0 tilemap spot of the number block */
	/* 3C */ int bar_y;
	/* 40 */ bool mu_generated;	/* we hid the sprite, so we put it back */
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

	EnableBgSync(BG0_SYNC_BIT);
}

static void map_mp_bar_clear(struct ProcMapMpAnim *proc)
{
	u16 *tm = gBg0Tm + TM_OFFSET(proc->bar_x - MP_BAR_DIGITS, proc->bar_y);
	int i;

	for (i = 0; i < MP_BAR_WIDTH; i++)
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

	proc->mp_shown_q4 = value << 4;

	value += proc->amount;

	if (value > max)
		value = max;

	proc->unit->mp = value;
}

static void map_mp_effect_start_bar(struct ProcMapMpAnim *proc)
{
	struct Unit *unit = proc->unit;
	int x = SCREEN_TILE_X(unit->x);
	int y = SCREEN_TILE_Y(unit->y);

	UnpackManimWindowGraphics(Img_ManimHpBar);

	/*
	 * The gauge is centered under the unit's feet (48 px against a 16 px
	 * sprite means it starts two tiles left), with the mp number right in
	 * front of its left end.
	 */
	proc->bar_x = x - 2;
	proc->bar_y = y + 2;

	if (proc->bar_x < MP_BAR_DIGITS)
		proc->bar_x = MP_BAR_DIGITS;

	if (proc->bar_x > DISPLAY_WIDTH / 8 - MP_BAR_SEGMENTS)
		proc->bar_x = DISPLAY_WIDTH / 8 - MP_BAR_SEGMENTS;

	if (proc->bar_y > DISPLAY_HEIGHT / 8 - 1)
		proc->bar_y = DISPLAY_HEIGHT / 8 - 1;

	map_mp_bar_put(proc);
}

static void map_mp_effect_start_fx(struct ProcMapMpAnim *proc)
{
	/*
	 * The vanilla fx proc draws its tiles one frame before it starts the
	 * blend, so preload the palette and start it fully transparent; otherwise
	 * that frame would show the glow with whatever palette slot 4 held.
	 */
	ApplyPalette(Pal_ManimHeal, BGPAL_MANIM_EFFECT);

	SetBlendAlpha(0, MP_ANIM_ALPHA_MAX);
	SetBlendTargetA(0, 0, 1, 0, 0);
	SetBlendBackdropA(0);
	SetBlendTargetB(0, 0, 0, 1, 1);
	SetBlendBackdropB(1);

	StartManimHealFx(proc->unit, Img_ManimHeal, Pal_ManimHeal, SONG_89);
}

static void map_mp_effect_loop(struct ProcMapMpAnim *proc)
{
	int target_q4 = GetUnitCurrentMp(proc->unit) << 4;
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
		map_mp_bar_put(proc);
	}

	if (val == target_q4 && !Proc_Exists(ProcScr_ManimHealFx))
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

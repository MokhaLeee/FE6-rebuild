#include "freemove-internal.h"

#include "action.h"
#include "bm.h"
#include "eventinfo.h"
#include "hardware.h"
#include "map.h"
#include "mapui.h"
#include "mapwork.h"
#include "mu.h"
#include "trap.h"
#include "unit.h"
#include "unitsprite.h"

/*
 * Per-tile walking.  One step is one Mu animation: show the Mu and hide the
 * map sprite, play a one-tile move script, then commit the coordinates.  The
 * Mu stays visible while the direction is still held (continuous walking) and
 * only switches back to the map sprite when the walk ends.
 */

/* 下标就是 FACING_LEFT/RIGHT/DOWN/UP */
static i8 CONST_DATA sDirectionDx[4] = { -1, +1, 0, 0 };
static i8 CONST_DATA sDirectionDy[4] = { 0, 0, +1, -1 };

static u8 FreeMove_GetHeldDirection(void)
{
	u16 held = gKeySt->held;

	if (held & KEY_DPAD_RIGHT)
		return FACING_RIGHT;
	if (held & KEY_DPAD_LEFT)
		return FACING_LEFT;
	if (held & KEY_DPAD_UP)
		return FACING_UP;
	if (held & KEY_DPAD_DOWN)
		return FACING_DOWN;

	return 0xFF;
}

static struct MuProc *FreeMove_CurrentMu(struct FreeMoveProc *fm)
{
	struct MuProc *mu = (fm->unit != NULL) ? GetUnitMu(fm->unit) : NULL;

	fm->mu = mu;

	return mu;
}

/*
 * 雾章走一格后重算视野，但不整屏 RenderMap。只有操控中的单位在动，所以
 * 「可见/不可见」发生变化的一定落在它旧/新位置的视野菱形并集里；把并集
 * 借 gMapOther 临时算出来（不新增 RAM），只重画并集里且在屏幕窗口内的格子。
 * 视野很大时并集可能比整屏还大，直接退回 RenderMap。
 */
static void FreeMove_RefreshFogAround(struct Unit *unit, int old_x, int old_y)
{
#if CONFIG_FREEMOVE_FOG_FAST_REFRESH
	int range = GetUnitVision(unit);
	int cam_x, cam_y, anchor_x, anchor_y;
	int x, y;
	bool changed = FALSE;

	if (range > 5) {
		RefreshEntityMaps();
		RenderMap();
		return;
	}

	MapFill(gMapOther, 0);
	MapAddInRange(old_x, old_y, range, +1);
	MapAddInRange(unit->x, unit->y, range, +1);

	RefreshEntityMaps();

	cam_x = gBmSt.camera.x >> 4;
	cam_y = gBmSt.camera.y >> 4;
	anchor_x = gBmSt.map_render_anchor.x;
	anchor_y = gBmSt.map_render_anchor.y;

	for (y = cam_y; y < cam_y + 10 && y < gMapSize.y; ++y) {
		if (y < 0)
			continue;

		for (x = cam_x; x < cam_x + 15 && x < gMapSize.x; ++x) {
			if (x < 0 || gMapOther[y][x] == 0)
				continue;

			PutMapMetatile(gBg3Tm,
				       (u16) (x - anchor_x) & 0xF,
				       (u16) (y - anchor_y) & 0xF,
				       x, y);
			changed = TRUE;
		}
	}

	if (changed)
		EnableBgSync(BG3_SYNC_BIT);
#else
	(void) unit;
	(void) old_x;
	(void) old_y;

	RefreshEntityMaps();
	RenderMap();
#endif
}

static bool FreeMove_HasStepTrap(struct Unit *unit)
{
	struct Trap *trap;

	if (unit == NULL)
		return FALSE;

	for (trap = GetTrap(0); trap->kind != TRAP_NONE; ++trap) {
		if (trap->x != unit->x || trap->y != unit->y)
			continue;

		if (trap->kind == TRAP_STEP_FIRE || trap->kind == TRAP_STEP_PIKE)
			return TRUE;
	}

	return FALSE;
}

static bool FreeMove_CanStep(struct Unit *unit, u8 dir)
{
	int x = unit->x + sDirectionDx[dir];
	int y = unit->y + sDirectionDy[dir];

	if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
		return FALSE;

	/* 目标格有单位（含友军）就挡住 */
	if (gMapUnit[y][x] != 0)
		return FALSE;

	/* 雾里的敌人 */
	if (gMapHidden[y][x] != 0)
		return FALSE;

	if (!CanUnitCrossTerrain(unit, gMapTerrain[y][x]))
		return FALSE;

	return TRUE;
}

bool FreeMove_TryStep(struct FreeMoveProc *fm)
{
	u8 dir;

	if (fm->unit == NULL)
		return FALSE;

	dir = FreeMove_GetHeldDirection();
	if (dir == 0xFF)
		return FALSE;

	if (!FreeMove_CanStep(fm->unit, dir))
		return FALSE;

	fm->pending_dir = dir;

	return TRUE;
}

static bool FreeMove_ShowWalkMu(struct FreeMoveProc *fm)
{
	struct Unit *unit = fm->unit;

	/* 只在 Mu 丢了的时候重建。EnsureMu 会 SetMuDefaultFacing，而
	 * SetMuFacing → SetSpriteAnimId → AnimRunFirstFrame 会把走路动画重置
	 * 回第一帧；每格都调的话，一格 8 帧、动画间隔 10 帧，看起来就永远
	 * 停在第一帧。 */
	FreeMove_CurrentMu(fm);

	if (fm->mu == NULL)
		FreeMove_EnsureMu(fm);

	if (fm->mu == NULL)
		return FALSE;	/* 4 个 Mu 槽全占：没有动画，CommitStep 直接落地 */

	SetMuScreenPosition(fm->mu, unit->x * 16, unit->y * 16);
	ShowMu(fm->mu);
	HideUnitSprite(unit);

	return TRUE;
}

static void FreeMove_StartStep(struct FreeMoveProc *fm, u8 dir)
{
	struct Unit *unit = fm->unit;
	u8 scr[MOVE_SCRIPT_MAX_LENGTH];

	fm->x_from = unit->x;
	fm->y_from = unit->y;
	fm->x_to = unit->x + sDirectionDx[dir];
	fm->y_to = unit->y + sDirectionDy[dir];
	fm->facing = dir;

	if (!FreeMove_ShowWalkMu(fm))
		return;

	fm->flags |= FREEMOVE_FLAG_WALKING;

	/* SetMuMoveScript 会整段拷走 0x40 字节，未用尾部填 END 兜底 */
	memset(scr, MOVE_CMD_END, sizeof(scr));

	scr[0] = MOVE_CMD_SET_SPEED;
	scr[1] = CONFIG_FREEMOVE_WALK_SPEED_Q4;
	scr[2] = MOVE_CMD_FACE_BASE + dir;
	scr[3] = MOVE_CMD_MOVE_BASE + dir;
	scr[4] = MOVE_CMD_HALT;

	SetMuMoveScript(fm->mu, scr);
}

void FreeMove_BeginStep(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	u8 dir = fm->pending_dir;

	fm->pending_dir = 0xFF;

	if (fm->unit == NULL) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	/* 这几帧里目标格可能已经不能走了：回 IDLE，不消耗这次按键 */
	if (dir == 0xFF || !FreeMove_CanStep(fm->unit, dir)) {
		Proc_Goto(proc, L_FREEMOVE_IDLE);
		return;
	}

	FreeMove_StartStep(fm, dir);
}

void FreeMove_WaitStep(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct MuProc *mu = FreeMove_CurrentMu(fm);

	/* 走路过程中按「这一步的目标格」画提示：一整步都可见，路过可交互格
	 * 不会只闪 1 帧。 */
	FreeMove_PutInteractHintAt(fm->unit, fm->x_to, fm->y_to);

	if (mu == NULL || !IsMuActive(mu))
		Proc_Break(proc);
}

bool FreeMove_CommitStep(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct Unit *unit = fm->unit;
	int x = fm->x_to;
	int y = fm->y_to;

	if (unit == NULL) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return TRUE;
	}

	/* 动画期间单位被外部动过、或目标格被占：放弃这一步，但要把精灵放回去 */
	if (unit->x == fm->x_from && unit->y == fm->y_from
	    && x >= 0 && y >= 0 && x < gMapSize.x && y < gMapSize.y
	    && gMapUnit[y][x] == 0 && gMapHidden[y][x] == 0
	    && CanUnitCrossTerrain(unit, gMapTerrain[y][x])) {
		gMapUnit[fm->y_from][fm->x_from] = 0;

		unit->x = x;
		unit->y = y;
		UnitSyncMovement(unit);

		gMapUnit[y][x] = unit->id;

		gBmSt.cursor.x = x;
		gBmSt.cursor.y = y;
		SetMapCursorPosition(x, y);
		gPlaySt.x_cursor = x;
		gPlaySt.y_cursor = y;

		if (gPlaySt.vision != 0)
			FreeMove_RefreshFogAround(unit, fm->x_from, fm->y_from);
	}

	/* 地图精灵要落到单位当前格；连续走时先藏回去，让 Mu 接着走 */
	RefreshUnitSprites();

	if (fm->flags & FREEMOVE_FLAG_WALKING)
		HideUnitSprite(unit);

	/* 火/桩：演出会占用 BG0/BG1 与 map UI 共享的 VRAM，先关面板；
	 * 陷阱演出用 gActiveUnit + gAction.instigator 找「被踩的人」 */
	gActiveUnit = unit;
	gAction.instigator = unit->id;

	if (!(UNIT_ATTRIBUTES(unit) & UNIT_ATTR_STEAL) && FreeMove_HasStepTrap(unit)) {
		fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;
		FreeMove_EndMapUi();
	}

	return DoHandleStepTraps(proc);
}

bool FreeMove_RunStepEvents(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	/* 落地事件（event_list_move）：命中时事件/弹窗要独占 BG0/BG1 的 VRAM，
	 * 所以先关掉地图面板，事件结束后回 IDLE 再同步+恢复 UI */
	if (!CheckAvailableMoveEvent())
		return TRUE;

	fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;

	FreeMove_EndMapUi();
	StartAvailableMoveEvent();

	return FALSE;
}

void FreeMove_EndWalk(struct FreeMoveProc *fm)
{
	struct Unit *unit = fm->unit;
	struct MuProc *mu;

	if (!(fm->flags & FREEMOVE_FLAG_WALKING))
		return;

	fm->flags &= ~FREEMOVE_FLAG_WALKING;

	mu = FreeMove_CurrentMu(fm);

	if (mu != NULL)
		HideMu(mu);

	if (unit != NULL)
		ShowUnitSprite(unit);
}

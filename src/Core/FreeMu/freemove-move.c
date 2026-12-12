#include "freemove-internal.h"

#include "bm.h"
#include "hardware.h"
#include "map.h"
#include "mu.h"
#include "unit.h"
#include "unitsprite.h"

/*
 * Per-tile walking.  One step is one Mu animation: show the Mu and hide the
 * map sprite, play a one-tile move script, then commit the coordinates and
 * let RefreshUnitSprites put the map sprite at the new tile.  C2 moves one
 * tile per key press; holding the direction only starts repeating once C3
 * switches the input to held.
 */

enum {
	FREEMOVE_STEP_SPEED = 0x18,	/* Q4；约 11 帧/格 */
};

/* 下标就是 FACING_LEFT/RIGHT/DOWN/UP */
static i8 CONST_DATA sDirectionDx[4] = { -1, +1, 0, 0 };
static i8 CONST_DATA sDirectionDy[4] = { 0, 0, +1, -1 };

static u8 FreeMove_GetPressedDirection(void)
{
	u16 pressed = gKeySt->pressed;

	if (pressed & KEY_DPAD_RIGHT)
		return FACING_RIGHT;
	if (pressed & KEY_DPAD_LEFT)
		return FACING_LEFT;
	if (pressed & KEY_DPAD_UP)
		return FACING_UP;
	if (pressed & KEY_DPAD_DOWN)
		return FACING_DOWN;

	return 0xFF;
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

	dir = FreeMove_GetPressedDirection();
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

	/* SetMuMoveScript 会整段拷走 0x40 字节，未用尾部填 END 兜底 */
	memset(scr, MOVE_CMD_END, sizeof(scr));

	scr[0] = MOVE_CMD_SET_SPEED;
	scr[1] = FREEMOVE_STEP_SPEED;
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
	struct MuProc *mu = GetUnitMu(fm->unit);

	/* Mu 可能被状态画面/事件 EndAllMus 掉；GetUnitMu 不会返回失效指针 */
	fm->mu = mu;

	if (mu == NULL || !IsMuActive(mu))
		Proc_Break(proc);
}

void FreeMove_CommitStep(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct Unit *unit = fm->unit;
	int x = fm->x_to;
	int y = fm->y_to;

	if (unit == NULL) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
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

		if (gPlaySt.vision != 0) {
			RefreshEntityMaps();
			RenderMap();
		}
	}

	/* 地图精灵要落到单位当前格；RefreshUnitSprites 同时会解除隐藏位 */
	RefreshUnitSprites();

	if (fm->mu != NULL)
		HideMu(fm->mu);
}

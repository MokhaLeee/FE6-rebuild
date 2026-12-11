# PlayerPhase：玩家阶段

源码：`src/Common/gameflow/playerphase.c`
头文件：`include/playerphase.h`
上游：`src/Common/map/bm.c`（`ProcScr_BmMain` 的阶段调度）
下游：`src/Common/action/`（动作执行）、`src/Common/menu/`（菜单）、
`src/Common/limit-view/`（移动/攻击范围显示）、`src/Core/Statscreen/`（状态画面）

一句话：**一个按标签跳转的 proc 脚本描述「玩家一个回合里的状态机」**，
每个状态要么是「每帧跑一个回调（`PROC_REPEAT`）等输入」，要么是「起一个加锁的子 proc
（菜单/战斗/状态画面/相机/事件）然后等它结束」。

---

## 1. 启动与结束

### 1.1 启动

`ProcScr_BmMain`（`bm.c`）的 `L_BMMAIN_DURINGPHASE` 里是
`PROC_REPEAT(BmMain_StartPhase)`：

```c
/* 见 bm.c 的 BmMain_StartPhase() */
void BmMain_StartPhase(ProcPtr proc)
{
	switch (gPlaySt.faction) {
	case FACTION_BLUE:
		SpawnProcLocking(ProcScr_PlayerPhase, proc);   // 玩家阶段，锁住 BmMain
		break;
	case FACTION_RED:
	case FACTION_GREEN:
		SpawnProcLocking(ProcScr_AiPhase, proc);
		break;
	}

	Proc_Break(proc);
}
```

所以 BmMain 在 `PROC_REPEAT` 上「每帧尝试启动一个阶段」，蓝色阵营时启动的是本文件的
`ProcScr_PlayerPhase`，并给 BmMain 加锁；**玩家阶段 proc 结束 → BmMain 解锁 → 下一阶段**。

另一条入口是读中断存档 / 竞技场返回（`bm.c`）：

```c
void BmMain_ResumePlayerPhase(ProcPtr proc)
{
	Proc_Goto(SpawnProcLocking(ProcScr_PlayerPhase, proc), L_PLAYERPHASE_ACTION);
	Proc_Break(proc);
}
```

它把脚本直接定位到 `L_PLAYERPHASE_ACTION`，跳过光标/移动选择，接着执行存档里记下的
`gAction`。

### 1.2 结束

玩家阶段 proc 结束只有两条路：

| 路径 | 位置 | 说明 |
|---|---|---|
| `L_PLAYERPHASE_END` → `PROC_END` | `playerphase.c` | 自然结束：`PlayerPhase_HandleAutoEnd()` 判定「没人能行动」 |
| `Proc_EndEach(ProcScr_PlayerPhase)` | `mapmenu.c` `MapMenu_End_Select` | 地图菜单选「回合结束」直接砍掉阶段 proc |

`PlayerPhase_HandleAutoEnd()`：开局（`L_PLAYERPHASE_BEGIN`）检查
`config_no_auto_end_turn == 0 && CountFactionMoveableUnits(faction) == 0` → 直接
`Proc_Goto(L_PLAYERPHASE_END)`，这就是「一个能行动的单位都没有就自动过回合」。

## 2. 脚本与标签

标签定义在 `include/playerphase.h`（数值即 `PROC_GOTO` 的立即数）：

| 标签 | 值 | 含义 |
|---|---|---|
| `L_PLAYERPHASE_BEGIN` | 0 | 阶段开始：刷新显示、存档点、自动结束检查 |
| `L_PLAYERPHASE_MOVE` | 1 | 移动选择 |
| `L_PLAYERPHASE_ACTION_SELECT` | 2 | 动作菜单 |
| `L_PLAYERPHASE_END` | 3 | 阶段结束 |
| `L_PLAYERPHASE_MAPFADE_MOVE` | 4 | 有视野/雾时的移动前淡入 |
| `L_PLAYERPHASE_5` | 5 | 地图上开状态画面后的归位 |
| `L_PLAYERPHASE_6` | 6 | 移动选择中开状态画面后的归位（重画地图、回 MOVE） |
| `L_PLAYERPHASE_ACTION` | 7 | 执行动作 + 收尾 |
| `L_PLAYERPHASE_8` | 8 | 胜利事件已触发：收音乐、回 BEGIN |
| `L_PLAYERPHASE_IDLE` | 9 | 空闲：光标移动与按键分派 |
| `L_PLAYERPHASE_10` | 10 | 仅作 5 的 fallthrough 标记 |
| `L_PLAYERPHASE_SEE_RANGE` | 11 | 只读查看（NOCONTROL 单位 / 敌方）范围 |

> **这些数字被 prep phase 借用**：`prepphase.c` 的注释写着
> 「`L_PLAYERPHASE_...` labels are also valid」，`ProcScr_PrepPhase` 用的就是同一批
> 0..11 号标签，`L_PREPPHASE_BEGINMAP` 才从 `0x32` 开始。之所以要共用：`mapmenu.c` /
> 单位菜单里 `Proc_Goto(proc, L_PLAYERPHASE_XXX)` 的目标 proc 既可能是玩家阶段，
> 也可能是 prep phase，两边脚本必须用同一套编号；否则同一句 `Proc_Goto` 在两种脚本里
> 会跳到不同的位置。

## 3. 主循环总图

```
                 ┌──────────────────────────────────────────────┐
                 ▼                                              │
      L_PLAYERPHASE_BEGIN  (0)                                  │
        PlayerPhase_Suspend            存 gAction.suspend_point   │
        RefreshEntityMaps / RenderMap / RefreshUnitSprites        │
        PlayerPhase_HandleAutoEnd      没人能动 → END             │
        StartMapSongBgm                                          │
                 ▼                                               │
      L_PLAYERPHASE_IDLE  (9)                                    │
        StartMapUi / ResetUnitSpritHover                         │
        ◄── REPEAT PlayerPhase_IdleLoop（每帧）                   │
                 │ A 按在己方可控单位上                          │
                 ▼                                               │
      L_PLAYERPHASE_MOVE  (1)                                    │
        EndMapUi / 等地图淡入结束                                 │
        PlayerPhase_BeginMoveSelect   起 Mu + 范围 + 路径         │
        ◄── REPEAT PlayerPhase_MoveSelectLoop                     │
                 │ 确认                           │ B 取消     │
                 ▼                                └──► IDLE ────┤
        PlayerPhase_BeginMove → REPEAT PlayerPhase_WaitForMove    │
        （等走路动画 Mu 结束）                                    │
                 ▼                                               │
      L_PLAYERPHASE_ACTION_SELECT  (2)                           │
        REPEAT PlayerPhase_BeginActionSelect → 开单位动作菜单     │
        （菜单期间 gBmSt.lock 冻结整个 tree 2，玩家随便选）        │
                 ▼                                               │
      L_PLAYERPHASE_ACTION  (7)                                  │
        WHILE_EXISTS(CamMove)                                     │
        CALL_2(PlayerPhase_BeginAction)   ACTION_* 预处理         │
        CALL_2(DoAction)                  真正执行（战斗/杖/…）    │
        CALL_2(DoHandleStepTraps)         踩地形陷阱              │
        YIELD / CALL(CallPostActionHook) / YIELD                  │
        CALL_2(StartAvailableMoveEvents)  move 事件              │
        CALL_2(PlayerPhase_WatchActiveUnit) 相机归位              │
        CALL(PlayerPhase_FinishAction)    落地/雾/再行动/胜利判定  │
                 │ 再行动（RE_MOVE）                 │ 否则        │
                 └──► MAPFADE_MOVE / MOVE            └──► BEGIN ─┘
```

## 4. 逐状态说明

### 4.1 `L_PLAYERPHASE_BEGIN`

```c
PROC_CALL(PlayerPhase_Suspend);   // gAction.suspend_point = SUSPEND_POINT_PLAYER_PHASE
                                  // （WriteSuspendSave 目前被注释，见 §9）
PROC_CALL(RefreshEntityMaps); PROC_CALL(RenderMap); PROC_CALL(RefreshUnitSprites);
PROC_CALL(PlayerPhase_HandleAutoEnd);
PROC_CALL(StartMapSongBgm);       // 阵营 BGM
// fallthrough
```

这一段既是「阶段开始」，也是「每个单位行动完之后的复位点」：`ACTION` 收尾完
`PROC_GOTO(BEGIN)`，于是地图重画、BGM 检查、自动结束检查都会重来一遍。

### 4.2 `L_PLAYERPHASE_IDLE`：光标与按键分派

`PROC_REPEAT(PlayerPhase_IdleLoop)`，每帧：

**第一步：`HandlePlayerMapCursor()`**

| 条件 | 行为 |
|---|---|
| 按住 B 且光标精灵坐标已对齐 8 像素 | 用 `gKeySt->pressed2`（单次按下）+ 步长 8：快速跨格 |
| 否则 | 用 `gKeySt->repeated` + 步长 4：逐格移动 |
| 移动后光标精灵未对齐 16 像素 | 把本帧的 A/B/START/R/L 全部从 `gKeySt->pressed` 里抹掉 —— 防止「跨格途中按 A」 |

**第二步：按键分派（按代码顺序即优先级）**

| 输入 | 条件 | 行为 |
|---|---|---|
| L | — | `TrySwitchViewedUnit()` 循环切到下一个己方单位，SE 6B |
| R | 光标下有单位且无地图淡入 | 存光标 → `StartModernStatScreen(unit, proc)` → `Proc_Goto(L_PLAYERPHASE_5)`（状态画面是加锁子 proc，脚本等它关掉才继续） |
| A | 光标格子单位类型 = `PLAYER_SELECT_NOUNIT` / `PLAYER_SELECT_TURNENDED` | `EndMapUi` → 存光标 → `StartAdjustedMenu(&MenuInfo_Map)` + `StartAvailableMapMenuEvent()` → `Proc_Goto(IDLE)`（地图菜单：单位一览、选项、回合结束……） |
| A | `PLAYER_SELECT_CONTROL` | `UnitBeginAction(unit)`（把该单位设为 `gActiveUnit`、清 `partial_actions_taken`、从 `gMapUnit` 摘掉）→ `PidStatsAddAct()` → `Proc_Break()` → 下一帧落进 `MOVE` |
| A | `PLAYER_SELECT_NOCONTROL` | `UnitBeginAction(unit)` → `swap_action_range_count = 0` → `Proc_Goto(SEE_RANGE)`：只能看范围，不能操作 |
| SELECT | — | 先把光标上的单位精灵显形、`EndMapUi` → 教学章开 `MenuInfo_TutorialInterruptMenu`，否则开地图菜单 → `Proc_Goto(IDLE)` |
| START（且没按 SELECT） | — | 同上做显形与 `EndMapUi`，然后 `StartMinimap()` |
| （兜底） | 每帧末尾 | `UnitSpriteHoverUpdate()` + `PutMapCursor(...)`，`put_cursor` 也是 `goto` 的目标 |

`PLAYER_SELECT_4`（prep phase 里的 Roy，见 `GetPlayerSelectKind()`）在这个 switch 里没有
case，等于「不处理」。

单位分类由 `GetPlayerSelectKind()` 决定：

```c
if (!unit) return PLAYER_SELECT_NOUNIT;
if (gBmSt.flags & BM_FLAG_PREP) {          // prep phase 里把所有人都当蓝色看
	if (unit->pinfo->id == PID_ROY) return PLAYER_SELECT_4;
	faction = FACTION_BLUE;
}
if (UNIT_FACTION(unit) != faction) return PLAYER_SELECT_NOCONTROL;   // 敌方/中立
if (unit->flags & UNIT_FLAG_TURN_ENDED) return PLAYER_SELECT_TURNENDED;
if (status != SLEEP && status != BERSERK) return PLAYER_SELECT_CONTROL;
return PLAYER_SELECT_NOCONTROL;            // 睡眠/狂暴：只能看
```

### 4.3 `L_PLAYERPHASE_MOVE`：移动选择

```
PROC_CALL(EndMapUi);
PROC_WHILE(IsMapFadeActive);        // 等上一个动作的地图淡入淡出收尾
PROC_CALL(ClearMapFadeUnits); PROC_CALL(RefreshUnitSprites);
PROC_CALL(PlayerPhase_BeginMoveSelect);
PROC_REPEAT(PlayerPhase_MoveSelectLoop);
PROC_CALL(PlayerPhase_BeginMove);
PROC_REPEAT(PlayerPhase_WaitForMove);
// fallthrough → ACTION_SELECT
```

`PlayerPhase_BeginMoveSelect()`：

1. `!MuExists() && 阵营相同` 且不是睡眠/狂暴 → `StartMu(gActiveUnit)` + `HideUnitSprite()`
   （把人从地图精灵换成 Mu 走路精灵）；
2. `SetAutoMuDefaultFacing()`；
3. `StartAvailableMoveSelectEvent()`（教学章专用，正常情况下没副作用）；
4. `gBmSt.flags |= BM_FLAG_LIMITCURSOR`（光标贴住移动范围边缘）；
5. `DisplayUnitActionRange(gActiveUnit)` → 见 §5；
6. 光标就在单位身上 → `InitMovePath(FALSE)`（初始化路径：`initMove`、起点、按光标算一次
   `UpdateMovePath()`），并播 SE 69；否则 `InitMovePath(TRUE)`（只重新装载路径图形，
   不改路径状态 —— 单位不在光标下时路径由 `RefreshMovePath()` 按光标逐帧更新）。

`PlayerPhase_MoveSelectLoop()` 是一个小状态机，先算 `act`（动作），再 `switch` 执行：

| act | 触发条件 |
|---|---|
| `ACT_EVENT` | A 按下且 `CheckAvailableMoveSelectConfirmEvent()` 为真（当前实现恒 `FALSE`，见 §9） |
| `ACT_SWAP_RANGES` | A 按下，单位不受控（`GetPlayerSelectKind != CONTROL`）、还没行动过（无 `UNIT_FLAG_HAD_ACTION`），且武器+杖两用 |
| `ACT_CANCEL` | A 按下、不受控、不是双武器 → 取消；或 B 按下但单位还没行动过 |
| `ACT_FAIL` | A 按下、可操作但目标格不可达（`CanSelectMoveTo()` 为假）；或 B 按下但已行动过（不能再取消） |
| `ACT_MOVE` | A 按下且目标格可达 |
| `ACT_INFOSCREEN` | R 按下 |
| `ACT_RESET_CURSOR` | L 按下 |

各分支效果：

| act | 效果 | 后续 |
|---|---|---|
| `ACT_FAIL` | SE 6C | 留在本状态 |
| `ACT_MOVE` | 相机看向起点、`EndLimitView()`、`Proc_Break()` | 进入 `PlayerPhase_BeginMove` |
| `ACT_CANCEL` | 恢复坐标（`EndAllMus`、清 `UNIT_FLAG_HIDDEN`、蓝色阵营把光标/相机拉回起点）、`EndLimitView`、`RefreshEntityMaps/RenderMap/RefreshUnitSprites`、SE 6B | `Proc_Goto(IDLE)` |
| `ACT_INFOSCREEN` | 取光标上的单位 id（光标在起点时用 `gActiveUnit->id`），`EndAllMus`、`SetStatScreenExcludedUnitFlags(...)`、`StartModernStatScreen(...)` | `Proc_Goto(L_PLAYERPHASE_6)` |
| `ACT_RESET_CURSOR` | 相机 + 光标回起点、SE 6B | 留在本状态 |
| `ACT_EVENT` | 目前是空实现（`// StartAvailableMoveSelectConfirmEvent();`） | — |
| `ACT_SWAP_RANGES` | `swap_action_range_count++`、`EndLimitView()` | `Proc_Goto(SEE_RANGE)`（换一套红/绿范围重画） |

`switch` 之后还有两条：受控单位 → `RefreshMovePath()` 重画路径；最后
`PutMapCursor(..., MAP_CURSOR_REGULAR)`。

`PlayerPhase_BeginMove()` 把路径变成 Mu 的移动脚本：

```c
GenMoveScriptFromMovePath();                 // 路径 → gWorkingMoveScr（移动指令序列）
ApplyWorkingMovScriptToAction(gActiveUnit->x, gActiveUnit->y);
SetAutoMuMoveScript(gWorkingMoveScr);
```

`PlayerPhase_WaitForMove()`：`!MuExistsActive()` 就 `Proc_Break()` ——
走路动画结束（或者被打断）就进动作选择。

### 4.4 `L_PLAYERPHASE_ACTION_SELECT`

```c
PROC_REPEAT(PlayerPhase_BeginActionSelect);
// fallthrough → ACTION
```

`PlayerPhase_BeginActionSelect()`：

1. `gActiveUnit->x/y = gAction.x_move/y_move` + `UnitSyncMovement()`：把单位挪到走路终点
   （逻辑上先到位，精灵还由 Mu 负责）；
2. 首次行动（未行动过 + `gAction.id == ACTION_NONE` + 没有部分行动）→
   `gAction.move_count = gMapMovement[y][x]`（记录实际走了几格，供 `UNIT_MOV`/再行动判断）；
3. `ResetTextFont()`；
4. 教学章有 action-select 事件时：`Proc_SetRepeatFunc(proc, func_fe6_0801BAB4)` 并返回 ——
   菜单推迟到下一帧由 `func_fe6_0801BAB4()` 打开（`ACTION_TRAPPED` 时不弹菜单）；
5. 否则 `StartCenteredMenu(&MenuInfo_UnitAction, ...)`，然后 `Proc_Break()`。

**菜单为什么能当「等待」用**：`StartCenteredMenu → StartAdjustedMenu → StartLockingMenuExt`，
`parent == NULL` 时调用 `LockGame()`（`menu.c`），`gBmSt.lock++`；`OnMain()` 里 tree 2
只在 `GetGameLock() == 0` 时跑，于是整个玩家阶段 proc 被冻结，菜单关掉才解冻。
菜单项（`src/Common/menu/unitmenu.c`）选中时只做一件事：写 `gAction.id`
（`UnitActionMenu_Wait_Select()` 写 `ACTION_WAIT` 等），然后
`MENU_ACTION_END | MENU_ACTION_CLEAR` 关菜单、解锁。

### 4.5 `L_PLAYERPHASE_ACTION`：执行动作

```c
PROC_WHILE_EXISTS(ProcScr_CamMove);          // 等相机
PROC_CALL_2(PlayerPhase_BeginAction);
PROC_CALL_2(DoAction);
PROC_CALL_2(DoHandleStepTraps);

PROC_YIELD;
PROC_CALL(CallPostActionHook);
PROC_YIELD;

PROC_CALL_2(StartAvailableMoveEvents);
PROC_CALL_2(PlayerPhase_WatchActiveUnit);
PROC_CALL(PlayerPhase_FinishAction);
PROC_GOTO(L_PLAYERPHASE_BEGIN);
```

> `PROC_CALL_2` 的返回值语义：返回 `FALSE` 只表示「本帧到此为止」，**pc 已经前进**，
> 所以回调只会被调用一次；真正的「等动作做完」靠动作内部
> `SpawnProcLocking(..., proc)` 给本 proc 加的锁。

**`PlayerPhase_BeginAction()`** 先做相机处理，再按 `gAction.id` 分派：

```c
camret = CameraMoveWatchPosition(proc, 发起者坐标);
camret ^= 1;                     // 相机刚好启动的那一帧返回 FALSE（本帧不再往下走）

switch (gAction.id) {
case ACTION_NONE:                // 菜单按 B 取消（没选任何动作）
	if (gBmSt.partial_actions_taken != 0) { gAction.id = ACTION_1C; break; }
	PlayerPhase_CancelAction(proc);      // 回 MOVE，重新选位置
	return TRUE;

case ACTION_TRADED:              // 交换完成 —— 算「用掉一次部分行动」
	gBmSt.partial_actions_taken |= PARTIAL_ACTION_TRADED;
	PlayerPhase_ContinueAction(proc);    // 回 ACTION_SELECT 继续选动作
	return TRUE;

case ACTION_TRADED_SUPPLY:       // 从运输队拿过东西
	gBmSt.partial_actions_taken |= PARTIAL_ACTION_SUPPLY;
	PlayerPhase_ContinueAction(proc);
	return TRUE;

case ACTION_TRADED_NOCHANGES:    // 交易界面里什么也没改：不算部分行动
	PlayerPhase_ContinueAction(proc);
	return TRUE;

case ACTION_GIVE:                // 交人 / 接人
case ACTION_TAKE:
	gBmSt.partial_actions_taken |= PARTIAL_ACTION_RESCUE_TRANSFER;
	PlayerPhase_ContinueAction(proc);
	return TRUE;
}

if (gAction.id != ACTION_WAIT && !gBmSt.just_resumed)
	gAction.suspend_point = SUSPEND_POINT_DURING_ACTION;   // 记录中断点
return camret;
```

`PlayerPhase_CancelAction()`：坐标回 `gActiveUnitMoveOrigin`、`UnitSyncMovement`、
清 `UNIT_FLAG_HIDDEN`、刷新地图/精灵，然后按是否行动过选
`UnitBeginAction()` / `UnitBeginReMoveAction()`，`HideUnitSprite` + `EndAllMus` + `StartMu`，
`Proc_Goto(L_PLAYERPHASE_MOVE)`。

`PlayerPhase_ContinueAction()`：`gAction.id = ACTION_NONE` + `Proc_Goto(ACTION_SELECT)`。

**`DoAction()`**（`src/Common/action/action.c`）按下表派发（`ACTION_*` 定义见
`include/action.h`）：

| `gAction.id` | 处理函数 |
|---|---|
| `ACTION_WAIT` / `ACTION_TRAPPED` | 置 `UNIT_FLAG_HAD_ACTION`，立刻返回 |
| `ACTION_COMBAT` | `DoCombatAction`（战斗 / 战斗预览 / 动画，全程加锁） |
| `ACTION_STAFF` / `ACTION_USEITEM` / `ACTION_DOOR` / `ACTION_CHEST` | 道具/杖相关 |
| `ACTION_RESCUE` / `ACTION_DROP` | 救出 / 放下 |
| `ACTION_VISIT` / `ACTION_SEIZE` | 访问 / 制压 |
| `ACTION_REFRESH` | 再动（跳舞/奏乐） |
| `ACTION_TALK` / `ACTION_SUPPORT` | 对话 / 支援 |
| `ACTION_STEAL` | 偷窃 |
| `ACTION_ARENA` | 斗技场 |
| `ACTION_SKILL` | `ActionExecSkill`（主动技能） |

**`DoHandleStepTraps()`**（`src/Common/map/trap.c`）：单位 HP > 0 时逐条扫陷阱表，
处理踩踏类陷阱（火、桩、毒气……）；这类处理会起子 proc/动画，同样加锁。

**`CallPostActionHook()`**（`src/Common/action/post-action.c`）：用
`SpawnHookProc(gPostActionFuncs, proc)` 起一个加锁子 proc，顺序执行后处理钩子：
`PostActionSkill_AlertStance`、`HealAfterAction`、`HealAfterActionTarget`、
`PostActionSkill_Mp`、`MpTarget`、`PostActionCombatArtDebuff`，最后 `ResetSkillList`。
两个 `PROC_YIELD` 把「动作本体结束」和「后处理结束」分开。

**`StartAvailableMoveEvents()`**：`CheckAvailableMoveEvent()` 命中章节的
`event_list_move` 事件 → `StartAvailableMoveEvent()` 并返回 `FALSE`（本帧收工，
事件 proc 加锁，脚本等它跑完）。

**`PlayerPhase_WatchActiveUnit()`**：`!CameraMoveWatchPosition(proc, 单位坐标)`
—— 相机刚好启动时返回 `FALSE`，把 `FinishAction` 推迟到下一帧（相机 proc 也会锁住本 proc）。

### 4.6 收尾：`PlayerPhase_FinishAction()`

```c
if (gPlaySt.vision != 0) {              // 有视野/雾的章节
	RenderMapForFade();
	func_fe6_08017EDC(gAction.x_move, gAction.y_move);   // 见下
	RefreshEntityMaps(); RenderMap();
	StartMapFade(FALSE);                 // 地图图层 16 帧混合淡变，重画后不闪
	RefreshUnitSprites();
} else {
	func_fe6_08017EDC(gAction.x_move, gAction.y_move);
	RefreshEntityMaps(); RenderMap();
}
SetMapCursorPosition(gActiveUnit->x, gActiveUnit->y);
gPlaySt.x_cursor = gBmSt.cursor.x; gPlaySt.y_cursor = gBmSt.cursor.y;

if (PlayerPhase_AttemptReMove(proc)) { HideUnitSprite(gActiveUnit); return; }
if (CheckAvailableVictoryEvent()) { …; StartAvailableVictoryEvent(); Proc_Goto(L_PLAYERPHASE_8); return; }
EndAllMus();
```

`func_fe6_08017EDC()`（`src/Core/UnitHooks/source/unit.c`）是「真正落地」：
写 `gActiveUnit->x/y`、置 `UNIT_FLAG_TURN_ENDED`、统计移动格数
（`PidStatsAddMove`）、HP 不为 0 时清 `UNIT_FLAG_HIDDEN`、`UnitSyncMovement`。

`PlayerPhase_AttemptReMove()` 判断「再行动」（`UNIT_ATTRIBUTES()`，即
`pinfo->attributes | jinfo->attributes` 里的 `UNIT_ATTR_RE_MOVE` 位，`include/unit.h`）：

```c
if (!(UNIT_ATTRIBUTES & UNIT_ATTR_RE_MOVE)) return FALSE;
if (flags & (HAD_ACTION | DEAD))            return FALSE;
if (gAction.id == ACTION_COMBAT || ACTION_STAFF) return FALSE;   // 战斗/杖后不能再动
if (UNIT_MOV(gActiveUnit) <= gAction.move_count) return FALSE;   // 一步都没走也不行
if (!CanActiveUnitStillMove())              return FALSE;
MapFill(gMapRange, 0);
UnitBeginReMoveAction(gActiveUnit);
flags |= UNIT_FLAG_HAD_ACTION; flags &= ~UNIT_FLAG_TURN_ENDED;
Proc_Goto(有雾 ? L_PLAYERPHASE_MAPFADE_MOVE : L_PLAYERPHASE_MOVE);
```

胜利判定：`CheckAvailableVictoryEvent()` = `CheckChapterVictory()`（看 `FLAG_3`，
终章还额外看 `FLAG_114`）→ 起胜利事件，`Proc_Goto(L_PLAYERPHASE_8)`。

### 4.7 `L_PLAYERPHASE_MAPFADE_MOVE`

`PROC_WHILE(IsMapFadeActive)` → `PROC_GOTO(MOVE)`：等雾淡入结束再进移动选择。

### 4.8 `L_PLAYERPHASE_5` / `_10`：地图状态画面返回

```
L_PLAYERPHASE_5:
    PROC_CALL(PlayerPhase_0801BD08);      // InitBmDisplay() + SetBlendNone()
L_PLAYERPHASE_10:
    PROC_START_CHILD_LOCKING(ProcScr_ReturnFromStatScreen);   // 相机看向刚看过的单位，1 帧
    PROC_GOTO(L_PLAYERPHASE_IDLE);
```

`_10` 只是 fallthrough 标记：整个仓库没有 `Proc_Goto(..., L_PLAYERPHASE_10)` 的调用点，
只有 `ProcScr_PlayerPhase` 和 `include/playerphase.h` 里出现过这个名字。

### 4.9 `L_PLAYERPHASE_6`：移动选择中的状态画面返回

```
PROC_CALL(PlayerPhase_0801BC84);      // 见下
PROC_GOTO(L_PLAYERPHASE_MOVE);
```

`PlayerPhase_0801BC84()` 把地图状态「还原成一个假动作」：

```c
gMapUnit[gActiveUnit->y][gActiveUnit->x] = gActiveUnit->id;   // 临时把单位放回地图
gActiveUnit->flags &= ~UNIT_FLAG_HIDDEN;
InitBmDisplay();                                              // 重画整屏
gMapUnit[gActiveUnit->y][gActiveUnit->x] = 0;
gActiveUnit->flags |= UNIT_FLAG_HIDDEN;                       // 再摘掉
switch (GetPlayerSelectKind(gActiveUnit)) {
case PLAYER_SELECT_CONTROL:   HideUnitSprite(gActiveUnit); break;   // 回移动选择
case PLAYER_SELECT_NOCONTROL: Proc_Goto(L_PLAYERPHASE_SEE_RANGE); break;
}
```

`prepphase.c` 也用这个函数（prep 里开完状态画面回地图）。

### 4.10 `L_PLAYERPHASE_8`：胜利事件之后

`PROC_YIELD` → `EndAllMus()` → `PROC_GOTO(BEGIN)`。胜利事件本身（章节事件脚本里的
`EvtCmd_NextChapter` / `EventEndBattleMap`）会置 `EVENT_FLAG_ENDMAPMAIN` 并在事件收尾时
`EndMapMain()` 收掉战场；这一段只负责等事件 proc 跑完、关掉音乐、回到 `BEGIN`
（若事件没结束战场，就继续下一回合的正常循环）。

### 4.11 `L_PLAYERPHASE_SEE_RANGE`：只看范围

```
PROC_CALL(EndMapUi);
PROC_WHILE(IsMapFadeActive);
PROC_CALL(PlayerPhase_BeginSeeActionRange);
PROC_REPEAT(PlayerPhase_MoveSelectLoop);
PROC_GOTO(L_PLAYERPHASE_IDLE);
```

`PlayerPhase_BeginSeeActionRange()`：SE 68、清 `BM_FLAG_LIMITCURSOR`
（光标不再贴边），`DisplayUnitActionRange()` 重画范围。

复用 `PlayerPhase_MoveSelectLoop` 的意思是：这个状态下 A 键走
`ACT_SWAP_RANGES`（红/绿范围互换，重点看敌方威胁范围）或 `ACT_CANCEL`，B 键退出回 IDLE；
因为单位不受控，`ACT_MOVE` 那一支永远走不到。

### 4.12 `L_PLAYERPHASE_END`

`PROC_WHILE(IsMapFadeActive)` → `PROC_END`：等死/淡出收尾后结束阶段 proc，
BmMain 解锁，接着 `ProcScr_AiPhase_Berserk`、`BmMain_UpdateTraps`、`BmMain_ChangePhase`
（切阵营、`DoTurnSupportExp`、回合事件）——这些都写在 `bm.c` 的 `ProcScr_BmMain` 里。

## 5. 范围显示子系统（LimitView）

`DisplayUnitActionRange()` 决定「显示什么范围的什么颜色」：

```c
int flags = LIMITVIEW_MMAP_BLUE;          // 默认：只在移动范围（MMAP）画蓝色
MapFlood_UpTo(gActiveUnit, UNIT_MOV(gActiveUnit) - gAction.move_count);   // 蓝色移动范围

if (!(gActiveUnit->flags & UNIT_FLAG_HAD_ACTION)) {
	switch (GetUnitUseBits(gActiveUnit)) {
	case 0:                                  // 无武器无杖：只显示移动范围
		MapFill(gMapRange, 0);
		break;
	case WEAPON | STAFF:                     // 两用：按 swap_action_range_count 换
		if (gBmSt.swap_action_range_count & 1) {
			BuildUnitCompleteStaffRange();   flags = RMAP_GREEN|MMAP_BLUE;
		} else {
			BuildUnitCompleteAttackRangeExt(unit, GetUnitCombatArtReach(unit));  // 含战技射程
			flags = RMAP_RED|MMAP_BLUE;
		}
		break;
	case STAFF:    BuildUnitCompleteStaffRange();                            flags = RMAP_GREEN|MMAP_BLUE; break;
	case WEAPON:   BuildUnitCompleteAttackRangeExt(unit, GetUnitCombatArtReach(unit)); flags = RMAP_RED|MMAP_BLUE; break;
	}
}

StartLimitView(flags);
```

`flags` 位定义在 `include/playerphase.h`：

| 位 | 名称 | 含义 |
|---|---|---|
| 1<<0 | `LIMITVIEW_MMAP_BLUE` | 移动范围（蓝色） |
| 1<<1 | `LIMITVIEW_RMAP_RED` | 攻击范围（红） |
| 1<<2 | `LIMITVIEW_RMAP_GREEN` | 杖范围（绿） |
| 1<<4 | `LIMITVIEW_RMAP_BLUE` | 攻击范围（蓝，本仓库 `/* CHAX */` 扩展） |
| 1<<5 | `LIMITVIEW_MMAP_RED` | 移动范围（红，扩展） |
| 1<<6 | `LIMITVIEW_MMAP_GREEN` | 移动范围（绿，扩展） |

三个 proc 分工：

| proc | 位置 | 职责 |
|---|---|---|
| `ProcScr_LimitView` | `playerphase.c` | 生命周期：`ONEND(LimitView_Deinit)` + `START_CHILD(ProcScr_OpenLimitView)` + `CALL(LimitView_Init)` + `REPEAT(LimitView_Loop)` |
| `ProcScr_OpenLimitView` | `playerphase.c` | 8 帧内把范围图块（`gOpenLimitViewImgLut[]`）逐帧搬进 `BGCHR_LIMITVIEW`，做「格子一个个亮起」的效果 |
| `LimitView_Loop` | `limit-view/limit-view.c` | 每帧按 `unk4A` 的 flags 给移动范围（MMAP，调色板 `BGPAL_LIMITVIEW`）和攻击范围（RMAP，`BGPAL_LIMITVIEW + 1`）的调色板做流动动画（相位 `GetGameTime()/2 & 0x1F`） |

`StartLimitView(flags)`：已有 `ProcScr_LimitView` → 就地 `LimitView_Init` +
`OpenLimitView_Init`（范围切换时不重建 proc）；否则在 **tree 4** 新起一个并把 `flags`
存进 `proc->unk4A`。

`LimitView_Init()`：置 `BM_FLAG_LIMITVIEW`、`RenderMap()`、把 15×10 格的
`PutLimitViewSquare()` 写进 BG2、按章节选混合系数、设置混合目标、`InitBmBgLayers()`。

`EndLimitView()`= `Proc_EndEach(ProcScr_LimitView)` → `LimitView_Deinit()`：
`unk4A & LIMITVIEW_MMAP_BLUE` 时清 BG2、`SetBlendConfig(0,0,0,0)`、
清 `BM_FLAG_LIMITCURSOR | BM_FLAG_LIMITVIEW`、`InitBmBgLayers()`。

外部模块也直接用这套 API 画范围：`src/Core/CombatArt/combat-art-menu.c` 与
`src/Core/GaidenMagic/gaiden-magic-menu.c` 用 `StartLimitView(...)` / `EndLimitView()`
在菜单里预览射程。

## 6. 主要辅助函数索引

| 函数 | 作用 |
| --- | --- |
| `HandlePlayerMapCursor` | 光标移动 + 跨格时屏蔽按键 |
| `PlayerPhase_IdleLoop` | IDLE 的每帧分派 |
| `DisplayUnitActionRange` | 算并显示范围（见 §5） |
| `PlayerPhase_BeginMoveSelect` | 起 Mu、贴边光标、显示范围、初始化路径 |
| `PlayerPhase_MoveSelectLoop` | 移动选择的 act 状态机（也被 SEE_RANGE 复用） |
| `PlayerPhase_BeginSeeActionRange` | 进「只看范围」模式 |
| `PlayerPhase_ContinueAction` | 部分行动后回动作菜单 |
| `PlayerPhase_CancelAction` | 取消移动，回移动选择 |
| `PlayerPhase_BeginAction` | 执行动作前的分类/取消/中断点 |
| `PlayerPhase_AttemptReMove` | 再行动判定 |
| `StartAvailableMoveEvents` | 移动后事件钩子 |
| `PlayerPhase_WatchActiveUnit` | 相机看当前单位 |
| `PlayerPhase_FinishAction` | 落地、视野刷新、再行动、胜利判定 |
| `func_fe6_0801BAB4` | 教学章：延后一帧开动作菜单的 repeat 回调 |
| `PlayerPhase_BeginActionSelect` | 落地同步、记录 move_count、开动作菜单 |
| `GetPlayerSelectKind` | 单位分类（见 §4.2） |
| `CanSelectMoveTo` | 目标格可否停留（空格 + 在移动图内） |
| `PlayerPhase_BeginMove` | 路径 → Mu 移动脚本 |
| `PlayerPhase_WaitForMove` | 等走路动画结束 |
| `PlayerPhase_0801BC84` | 状态画面回来后的地图复位 |
| `PlayerPhase_0801BD08` | `InitBmDisplay` + 关混合（地图状态画面返回） |
| `TrySetCursorOn` | 光标移到某个单位（跳过隐藏/已行动/死亡/睡眠/狂暴），相机 proc 的父 proc 用 `FindProc(ProcScr_PlayerPhase) ?: FindProc(ProcScr_PrepPhase)` |
| `TrySwitchViewedUnit` | L 键循环切单位（先找 uid 之后的，再绕回 1..uid） |
| `PlayerPhase_HandleAutoEnd` | 一个能动的单位都没有 → END |

## 7. 与外部模块的接口

| 方向 | 位置 | 说明 |
|---|---|---|
| 被启动 | `bm.c` `BmMain_StartPhase` | 蓝方阶段 → `SpawnProcLocking(ProcScr_PlayerPhase, ...)` |
| 被启动 | `bm.c` `BmMain_ResumePlayerPhase` | 读档/竞技场返回 → 直接 `Goto(L_PLAYERPHASE_ACTION)` |
| 被外部结束 | `mapmenu.c` `MapMenu_End_Select` | 「回合结束」→ `Proc_EndEach(ProcScr_PlayerPhase)` |
| 被 prep phase 复用 | `prepphase.c` | prep 的地图状态用 `PlayerPhase_BeginSeeActionRange`、`PlayerPhase_MoveSelectLoop`、`PlayerPhase_0801BC84`，标签号也共用 |
| 写 `gAction.id` | `menu/mapmenu.c`、`menu/unitmenu.c`、`menu/shop.c`、`menu/trademenu.c`、`item-sys/itemuse.c`、`arena/arena_ui.c` | 动作来源：菜单选择 |
| 画范围 | `Core/CombatArt/combat-art-menu.c`、`Core/GaidenMagic/gaiden-magic-menu.c` | 调 `StartLimitView` / `EndLimitView` |
| 地图菜单 | `menu/mapmenu.c` | IDLE 里 A/SELECT 打开 |

## 8. 一帧里的执行顺序（IDLE 为例）

1. `OnMain()` → `Proc_Run(tree2)` → BmMain 的 `PROC_REPEAT(BmMain_StartPhase)` 已 break，
   此时 BmMain 在等锁；`ProcScr_PlayerPhase` 的 `proc_repeat_func = PlayerPhase_IdleLoop`
   → 调用它一次；
2. `HandlePlayerMapCursor()` 读 `gKeySt`（`RefreshKeySt` 在 `OnMain` 开头做过）；
3. 按键分派 → 可能 `Proc_Break`（清 repeat func）或 `Proc_Goto`（改 pc）；
4. `put_cursor` 画光标；
5. 本帧结束，`OnVBlank` 里 `Sync*`、`ApplyDataMoves()` 落显存。

## 9. 当前移植的缺口（读代码时别被误导）

| 现象 | 位置 | 说明 |
|---|---|---|
| `WriteSuspendSave()` 被注释 | `playerphase.c` | 中断存档没写；`suspend_point` 只在内存里 |
| `CheckAvailableMoveSelectConfirmEvent()` 恒 `FALSE` | `eventinfo.c` | 移动确认事件 `ACT_EVENT` 走不到 |
| `ACT_EVENT` 分支是空的 | `playerphase.c` | `// StartAvailableMoveSelectConfirmEvent();` |
| `PLAYER_SELECT_4` 无人处理 | `playerphase.c` | prep phase 里 Roy 的分类，地图阶段不该出现 |
| `NewPlayRankTrail` 是空函数 | `playrank.c` | 试炼结算走空实现 |
| `GC_StartClassDemo` 只有声明 | `include/gamecontroller.h` | 演示模式见 `gamecontroller.md` §5.2 |

## 10. 修改这段代码时的注意点

1. **改标签顺序会同时改 prep phase**：`ProcScr_PrepPhase` 借用 0..11 号标签，
   `L_PREPPHASE_BEGINMAP` 从 `0x32` 起。要加新状态，从 `0x32` 之后取号，或只在本脚本用。
2. **想「等」什么，先想清楚是哪种等**：脚本层用 `PROC_WHILE*` / `PROC_REPEAT`；
   要是等 UI/子流程，用 `SpawnProcLocking` 或让菜单 `LockGame()`（见 README §2）。
3. **`PROC_CALL_2` 只延迟一帧，不重复调用**：别把它当「轮询」用。
4. **`gMapUnit` 与 `UNIT_FLAG_HIDDEN` 是一对**：`UnitBeginAction()` 会把单位从地图摘掉并置
   hidden，`func_fe6_08017EDC()` 落地后清 hidden，`PlayerPhase_0801BC84()` 用
   「放回 → 重画 → 再摘掉」的假动作重画地图；搬动这段逻辑时两步要一起改。
5. `EndLimitView()` 是幂等的（`Proc_EndEach` 找不到就什么也不做），所以取消/换范围路径里
   可以放心多调。

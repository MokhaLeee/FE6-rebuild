# 阶段 / 事件 / 章节：交叉调研笔记

> **性质：调研记录（不是模块参考手册）。** 这份笔记是设计 FreeMovement 时把
> `bm.c` / `playerphase.c` / `event.c` / `chapter.c` / 存档 / `mu.c` / UI 串起来读的
> 结果，记录「哪些结论被代码证实、哪些还是假设、下次改这几块代码先去哪看」。
> 设计稿见 [freemovement.md](freemovement.md)；各模块的正式参考手册见
> [README.md](README.md) 里的索引。
>
> 记录时间：2026-12-12（调研触发：FreeMovement 设计）。
>
> 约定：用函数 / 结构 / 宏的名字定位，不写「文件:行号」。

---

## 0. 一页纸：八条不变量

改这几块代码之前，先记住这八条；后面每一节都是在解释它们的证据和边界。

1. **一个阶段 = BmMain 挂的一个「加锁子 proc」。** 子 proc 结束 = 阶段结束；
   BmMain 不会「轮询阶段是否结束」，它只是被锁住。
2. **阶段切换只在 `BmMain_ChangePhase` 发生。** 回合数只在 `GREEN → BLUE` 时 `+1`；
   回合事件也在那里扫。`StartChapter` 把 faction 设成 `FACTION_GREEN`、`turn = 0`，
   所以第一章的第一个蓝方阶段是 **turn 1**。
3. **tree 2 只在 `GetGameLock() == 0` 时跑；tree 3 永远跑。** 所以事件、菜单、UI
   都在 tree 3，地图/阶段/单位在 tree 2。`LockGame()` 冻的是「地图」，不是「游戏」。
4. **章节结束的唯一入口是 `EndMapMain()`。** 它先 `Proc_EndEachMarked(PROC_MARK_1)`，
   再结束 BmMain（递归结束子 proc），最后给 GameController 的锁减一。
   任何「章节怎么结束」的问题都从这里查。
5. **事件 = tree 3 的 proc + `LockGame()`。** `Event_OnInit` 加锁、`Event_OnEnd` 解锁。
   事件期间 tree 2 完全不跑，所以**不能在 tree 2 里轮询 `IsEventRunning()`**。
6. **单位在地图上的「存在」是三件套：`unit->x/y`、`gMapUnit`、`map_sprite`。**
   `UNIT_FLAG_HIDDEN` 只属于特定流程（`UnitBeginAction` 摘人、落地放回、屋顶、雾），
   不是通用的「暂时不显示」开关；`HideUnitSprite` 是另一套（`map_sprite->config` 的
   0x80 位）。
7. **存档只存 `PlaySt` + `gAction` + 打包单位 + 陷阱 + 旗标。** `gBmSt` 不存，
   读档时 `ResetBmSt` 清零、光标从 `gPlaySt.x_cursor/y_cursor` 恢复、
   `gActiveUnit` 要从 `gAction.instigator` 之类重建。
8. **所有「等」都是锁，不是轮询。** 等菜单/事件/战斗/相机/状态画面，靠
   `LockGame()`（`gBmSt.lock`）或 proc 引用计数（`proc_lock_cnt`，`SpawnProcLocking`）。
   看到 `while (!条件)` 多半是错的。

---

## 1. 这次是按什么顺序读的

记录「问题 → 先看哪 → 再看哪 → 结论落在哪」，下次遇到同类问题可以照这个路径走。

| 问题 | 先看 | 再看 | 结论 |
|---|---|---|---|
| 阶段是谁起的、谁结束的 | `ProcScr_BmMain` 脚本 | `BmMain_StartPhase` / `BmMain_ChangePhase` | §2 |
| 玩家按键为什么没反应 | `PlayerPhase_IdleLoop` | `HandlePlayerMapCursor` / `gKeySt` / `gBmSt.lock` | §3.2 |
| 移动/动作的状态怎么转 | `ProcScr_PlayerPhase` 标签 | `BeginMoveSelect` / `MoveSelectLoop` / `BeginActionSelect` / `BeginAction` | §3.3–§3.4 |
| 事件怎么等、为什么卡住 | `Event_MainLoop` | `Event_OnInit` / `on_idle` / `StartEventInternal` | §4 |
| 事件结束为什么能继续跑 | `Event_OnEnd` | `Event_MaybeEndMapMain` / `EndMapMain` | §4.1、§5.2 |
| 读档为什么回到奇怪的位置 | `ResumeChapterFromSuspend` | `gAction.suspend_point` / `ResumeMapMainDuring*` | §5.3 |
| 新字段能不能进存档 | `EmsFuncs.c` 的 chunk 列表 | `ReadGameSavePlaySt` / `WriteSuspendSave` | §5.5 |
| 走路动画/相机怎么工作 | `mu.c` 的 `RunMuMoveScript` | `Mu_OnStateMovement` / `GetMuQ4MovementSpeed` | §3.6 |
| 单位为什么会叠影/消失 | `RefreshUnitSprites` | `HideUnitSprite` / `UNIT_FLAG_HIDDEN` | §3.5、§6 |

### 1.1 走过的死胡同（记录下来，避免重复试）

| 找什么 | 结果 | 结论 |
|---|---|---|
| `MuCtr_StartMoveTowards` | FE6 没有这个符号 | 别照搬 FE8U 的 MuCtr；用 `StartMu` + `SetMuMoveScript` |
| `EnsureCameraOntoPosition` | 没有 | 用 `CameraMoveWatchPosition`（会加锁）或直接写 `gBmSt.camera` |
| `ClearActionAndSave` | 没有 | 清 `gAction` 要自己写；存档走 `suspend_ui.c` 的菜单 |
| `ProcFindByName` | 没有（也不需要） | `FindProc(ProcScr_*)` 就够 |
| `gDirectionOffset` | 没有 | 自己写 `dx/dy` 小表 |
| `gEventSlot` | 没有 | 事件给 C 函数传参要走 `EvtFunc` 包装 + 全局/命令参数 |
| `PLAY_FLAG_7` 的引用 | 只有定义，没有使用者 | 可以安全改名复用 |
| `WriteSuspendSave` 的调用点 | 只有 `suspend_ui.c` 与测试；`playerphase.c` / `bm.c` / `AI` / 竞技场里都被注释 | 「中断」只有菜单这一条路径 |

---

## 2. BmMain：章节里的阶段调度器

### 2.1 脚本顺序

`ProcScr_BmMain`（tree 2，mark 2）的关键段：

```
L_BMMAIN_INIT         ProcScr_ChapterIntro（标题卡）→ 可选 beginning → bm_main_select_prep
                      仅准备分支：ProcScr_PrepPhase → ProcScr_ChapterIntroFadeToMap
L_BMMAIN_AFTER_PREP   可选 after_prep
L_BMMAIN_CHANGEPHASE  PROC_CALL_2(BmMain_ChangePhase) → PROC_CALL(BmMain_SuspendBeforePhase)
L_BMMAIN_STARTPHASE   ProcScr_InitPhaseCursor（非锁定）
                      ProcScr_PhaseIntro（锁定，阶段横幅）
                      PROC_WHILE_EXISTS(ProcScr_CamMove)
                      TickActiveFactionTurnAndListStatusHeals
                      ProcScr_StatusDecayDisplay / TerrainHealDisplay / PoisonDamageDisplay
                      BMapMain_PrePhaseHook
                      PROC_YIELD
                      ProcScr_InitPhaseCursor（锁定）
L_BMMAIN_DURINGPHASE  PROC_REPEAT(BmMain_StartPhase)
                      PROC_START_CHILD_LOCKING(ProcScr_AiPhase_Berserk)
                      PROC_CALL_2(BmMain_UpdateTraps)
                      PROC_GOTO(L_BMMAIN_CHANGEPHASE)
```

要点：

- `L_BMMAIN_INIT` 支持[事件控制出击准备](event-prep.md)。两段脚本各自按是否配置执行。
  第二章在 GREEN / 0 只执行 after_prep，准备由 `has_prep` 默认开启。旧章开场剧情仍可
  挂在 `event_list_turn` 的 `turn 1 / FACTION_BLUE` 条目，由 `BmMain_ChangePhase` 触发。
- `STARTPHASE` 的 `ProcScr_PhaseIntro` 会显示「玩家阶段/敌方阶段」横幅；它按
  `gPlaySt.faction` 取文字。想让自由移动有自己的横幅，改这里而不是改阶段 proc。
- `DURINGPHASE` 之后的三个动作是**阶段结束后固定要做的**：狂暴单位、陷阱更新、
  切阶段。任何「想跳过下一阶段」的改动都要先处理这三条。

### 2.2 `BmMain_StartPhase` 的契约

```c
switch (gPlaySt.faction) {
case FACTION_BLUE:  SpawnProcLocking(ProcScr_PlayerPhase, proc); break;
case FACTION_RED:
case FACTION_GREEN: SpawnProcLocking(ProcScr_AiPhase, proc);     break;
}
Proc_Break(proc);
```

- `SpawnProcLocking` 给 BmMain `proc_lock_cnt++`；阶段 proc 结束时自动 `--`。
- `Proc_Break(proc)` 清掉 `PROC_REPEAT`，但没有 `PROC_GOTO`；因为 BmMain 被锁，
  下一帧它不会跑，等锁释放后从 `PROC_REPEAT` 的下一条命令继续。
- **所以阶段 proc 结束一次，`StartPhase` 不会再被调用第二次。** 「同一阶段里换
  phase body」在不改 BmMain 结构的情况下做不到（设计稿 §4.5 明确写了这一点）。

### 2.3 `BmMain_ChangePhase` 到底做了什么

```c
ClearActiveFactionTurnEndedState();   /* 清上一阵营的 TURN_ENDED */
RefreshUnitSprites();
HandleChangePhase();                 /* faction 循环 + turn++（仅 GREEN→BLUE） */
if (CheckAvailableTurnEvent() == TRUE) {
	StartAvailableTurnEvents();
	return FALSE;                    /* 本帧到此为止，事件已经 LockGame */
}
return TRUE;
```

- `PROC_CALL_2` 的语义：返回 `FALSE` 只停这一帧（pc 已前进）；真正的等待靠事件锁。
- 回合事件的扫描条件是 `gPlaySt.faction == faction`（`EvtListCmd_Turn`）；`turn` 和
  `turn_max` 都在列表项里。
- `HandleChangePhase` 只有三段：BLUE→RED、RED→GREEN、GREEN→BLUE（+`turn++`、
  `DoTurnSupportExp`）。加第四阵营的成本见设计稿 §2.2。

### 2.4 阶段 proc 结束后发生了什么

1. 锁释放 → BmMain 从 `PROC_REPEAT(BmMain_StartPhase)` 后继续；
2. `ProcScr_AiPhase_Berserk`（加锁跑）；
3. `BmMain_UpdateTraps`：只在 `gPlaySt.faction == FACTION_GREEN` 时真正跑，起
   `ProcScr_UpdateTraps`；
4. `PROC_GOTO(L_BMMAIN_CHANGEPHASE)` → 下一轮。

也就是说「阶段结束」不是「回合结束」：真正的回合推进在 `HandleChangePhase` 里。

### 2.5 读档恢复的标签

`ResumeChapterFromSuspend` 根据 `gAction.suspend_point` 选：

| suspend point | 调用 | 最终标签 | 额外动作 |
|---|---|---|---|
| `SUSPEND_POINT_PLAYER_PHASE` / `AI_PHASE` | `ResumeMapMainDuringPhase` | `L_BMMAIN_2` → `DURINGPHASE` | 刷新实体/精灵、`SetDispEnable(0,0,0,0,0)` |
| `SUSPEND_POINT_DURING_ACTION` | `ResumeMapMainDuringAction` | `L_BMMAIN_4` → `BmMain_ResumePlayerPhase` → `Goto(L_PLAYERPHASE_ACTION)` | `gActiveUnit = GetUnit(gAction.instigator)`、从 `gMapUnit` 摘人、`HideUnitSprite`、`StartMu` |
| `SUSPEND_POINT_BERSERK_PHASE` | `ResumeMapMainDuringBerserk` | `L_BMMAIN_5` | 先跑狂暴 |
| `SUSPEND_POINT_DURING_ARENA` | `ResumeMapMainDuringArena` | `L_BMMAIN_8` → `BmMain_ResumePlayerPhase` | `ArenaResume` + 生成战斗 + 起结算画面 |
| `SUSPEND_POINT_CHANGE_PHASE` | `ResumeMapMainDuringPhaseChange` | `L_BMMAIN_6` → `STARTPHASE` | — |

注意：

- 这个 `switch` **没有 `default`**。新增 `SUSPEND_POINT_*` 而忘了加 case，表现为
  BmMain 停在 `L_BMMAIN_INIT`（重跑章节标题卡），不是崩溃。
- `L_BMMAIN_2` / `_4` / `_6` 都会 `RenderMap` + `StartMapSongBgm` + 淡入，
  所以读档后 BGM/地图是重画的。

### 2.6 改 BmMain 的风险清单

| 想改什么 | 先确认 |
|---|---|
| 加阶段/模式 | 是否只是蓝方阶段的另一种 proc 实现？是的话只动 `StartPhase`，不要动回合循环 |
| 改回合推进 | `HandleChangePhase` 与 `DoTurnSupportExp`、`CheckAvailableTurnEvent` 的顺序 |
| 改阶段结束行为 | `DURINGPHASE` 后面的 Berserk / UpdateTraps / GOTO 三条固定动作 |
| 改读档 | `ResumeChapterFromSuspend` 的 switch + `gAction.suspend_point` 的写入点 |
| 加 mark | `EndMapMain` 只清 `PROC_MARK_1`；阶段 proc 用 `PROC_MARK_2` |

---

## 3. PlayerPhase：两个输入循环 + 三条落地路径

### 3.1 标签与状态

| 标签 | 值 | 作用 |
|---|---|---|
| `L_PLAYERPHASE_BEGIN` | 0 | suspend 记录、刷实体/地图/精灵、自动结束检查、BGM |
| `L_PLAYERPHASE_IDLE` | 9 | 开地图 UI、`REPEAT(IdleLoop)` |
| `L_PLAYERPHASE_MOVE` | 1 | `EndMapUi`、等淡入、`BeginMoveSelect`、`REPEAT(MoveSelectLoop)`、走路 |
| `L_PLAYERPHASE_ACTION_SELECT` | 2 | 落地同步、动作菜单 |
| `L_PLAYERPHASE_ACTION` | 7 | 等相机、动作链、后处理、`FinishAction` |
| `L_PLAYERPHASE_MAPFADE_MOVE` | 4 | 雾图再移动的淡变 |
| `L_PLAYERPHASE_5` / `10` | 5/10 | IDLE 开状态画面 → `ProcScr_ReturnFromStatScreen` → IDLE |
| `L_PLAYERPHASE_6` | 6 | MOVE 开状态画面 → `PlayerPhase_0801BC84` → MOVE |
| `L_PLAYERPHASE_8` | 8 | 胜利事件 |
| `L_PLAYERPHASE_SEE_RANGE` | 11 | 查看敌方/不可控单位范围 |
| `L_PLAYERPHASE_END` | 3 | 等淡入 → `PROC_END` |

**0..11 与 `ProcScr_PrepPhase` 共用**（`L_PREPPHASE_BEGINMAP = 0x32`）。改标签号要
同时看 `prepphase.c`；新状态从 `0x32` 之后取号。

### 3.2 IDLE 的按键优先级与光标屏蔽

`PlayerPhase_IdleLoop`：

1. `HandlePlayerMapCursor()`：
   - B 按住且光标精灵 8 像素对齐 → 用 `gKeySt->pressed2`、步长 8（跨格）；
   - 否则用 `gKeySt->repeated`、步长 4（逐格）；
   - 光标精灵 x 或 y 的末 4 位非 0 → 把 A/B/START/R/L 从 `gKeySt->pressed` 抹掉。
2. `L` → `TrySwitchViewedUnit`；
3. `R` + 光标下有单位 → 状态画面 → `Goto(5)`；
4. `A` → `GetPlayerSelectKind`：
   - `NOUNIT` / `TURNENDED` → 地图菜单 → `Goto(IDLE)`；
   - `CONTROL` → `UnitBeginAction` → `PidStatsAddAct` → `Proc_Break`（进 MOVE）；
   - `NOCONTROL` → `UnitBeginAction` → `Goto(SEE_RANGE)`；
5. `SELECT` → 地图菜单 / 教学中断菜单；
6. `START`（未按 SELECT）→ 小地图；
7. 兜底：`UnitSpriteHoverUpdate` + `PutMapCursor`。

`GetPlayerSelectKind`：

```
!unit → NOUNIT
BM_FLAG_PREP 且 pid==PID_ROY → PLAYER_SELECT_4（两个 switch 都没 case）
BM_FLAG_PREP → 蓝方全按可操作
阵营不同 → NOCONTROL
TURN_ENDED → TURNENDED
睡眠/狂暴 → NOCONTROL
否则 → CONTROL
```

### 3.3 MOVE 与 act

`BeginMoveSelect` 做六件事：`StartMu` + `HideUnitSprite`（没有 Mu 且是己方）、
`SetAutoMuDefaultFacing`、`StartAvailableMoveSelectEvent`、置 `BM_FLAG_LIMITCURSOR`、
`DisplayUnitActionRange`、`InitMovePath`。

`MoveSelectLoop` 先算 `act`，再 switch；act 顺序：`ACT_FAIL`、`ACT_MOVE`、
`ACT_CANCEL`、`ACT_INFOSCREEN`、`ACT_RESET_CURSOR`、`ACT_EVENT`（死分支）、
`ACT_SWAP_RANGES`。A 的四个分支会 `goto do_act` 跳过 B/R/L 检查；只有落到
`ACT_MOVE` 才会继续判 B/R/L（同帧 B 会覆盖 A）。加按键时要记住这个覆盖顺序。

### 3.4 ACTION 链

`BeginActionSelect` 先把 `gActiveUnit->x/y` 设成 `gAction.x_move/y_move` 并
`UnitSyncMovement`；首次行动记 `move_count = gMapMovement[y][x]`；然后开
`MenuInfo_UnitAction`（教学章延后一帧）。

`BeginAction` 先 `CameraMoveWatchPosition(proc, 发起者坐标)`，`camret ^= 1`
（相机刚启动那帧返回真，停一帧）；然后处理 `ACTION_NONE`（取消或 `ACTION_1C`）、
`ACTION_TRADED*`、`ACTION_GIVE/TAKE`（部分行动 → `ContinueAction`），最后写
`SUSPEND_POINT_DURING_ACTION`（`ACTION_WAIT` 除外）。

`DoAction` → `UnitActionTable[gAction.id]`；`ACTION_NONE` 不在表里，返回真、什么都不做。

后处理：`DoHandleStepTraps`（踩踏陷阱，可能起加锁 proc）→ `CallPostActionHook`
（技能）→ `StartAvailableMoveEvents`（`event_list_move`）→ `WatchActiveUnit`
（相机归位）→ `FinishAction`。

### 3.5 三条「落地」路径，别混

| 路径 | 做了什么 | 用在哪 |
|---|---|---|
| `func_fe6_08017EDC(x, y)` | 写 `unit->x/y`、`TURN_ENDED`、`PidStatsAddMove`、清 `HIDDEN`（HP 非 0）、`UnitSyncMovement` | 玩家阶段动作结束 |
| `TryMoveUnit` | 写坐标、`UnitSyncMovement`、清 `HIDDEN/NOT_DEPLOYED`、`RefreshEntityMaps`；不碰行动标志 | 事件瞬移 |
| `DisplayMovement` + `WaitForMu_OnLoop` | `StartMu`、`HideUnitSprite`、置 `HIDDEN`、`gMapOther[终点] = uid` 占位、`SetMuMoveScript`；Mu 结束后写坐标、`ShowUnitSprite`、清 `HIDDEN`、`RefreshEntityMaps/RefreshUnitSprites` | 事件里的移动演出 |

共同点：**坐标、`gMapUnit`、精灵三者必须一起更新**。不同点：谁置/清 `HIDDEN`、
要不要刷新实体图、要不要写行动标志。

### 3.6 Mu 生命周期与相机

- `StartMu(unit)`：`StartMuInternal(unit->x, unit->y, jid, pal)`，设 `mu->unit`、
  `cam_b = TRUE`；`MuProc` 在 tree 5，mark `PROC_MARK_MU`。
- `SetMuMoveScript(mu, scr)`：把最多 `0x40` 字节拷进 `mu->config->movescr`，
  `pc = 0`，state = `MU_STATE_MOVEMENT`，播脚步 SE。
- `RunMuMoveScript` 逐条执行：`MOVE_*`（设朝向并进入移动）、`FACE_*`（只转向）、
  `SET_SPEED`（写 `mu->move_config`）、`SLEEP`、`BUMP`、`HALT`（state→INACTIVE）、
  `END`（结束 proc）。
- `Mu_OnStateMovement` 每帧推进 `move_clock_q4`；累计满 `16 << 4` 就对齐到格；
  `cam_b` 为真时直接写 `gBmSt.camera`（`GetCameraAdjustedX/Y`）。
- `GetMuQ4MovementSpeed` 优先级：`move_config` → `fast_walk_b` → 按住 A（非首周目）
  → `config_walk_speed`。
- `IsMuActive(mu)` / `GetUnitMu(unit)` 用来判断「这一格走完没有」；不要用
  `MuExistsActive()`（它把别的 Mu 也算进去）。
- 槽位 `MU_COUNT = 4`；`EndMu` 释放 config id。

### 3.7 改 PlayerPhase 的风险清单

| 想改什么 | 先确认 |
|---|---|
| 加按键 | 优先级位置；`HandlePlayerMapCursor` 的屏蔽列表；是否需要 `Proc_Goto(IDLE)` |
| 加 act | 局部 enum、A/B/R/L 覆盖顺序、`Proc_Break`/`Goto` 语义 |
| 加动作 | `include/action.h`、`menu/unitmenu.c`、`action/action.c` 的 `UnitActionTable`、`BeginAction` 的部分行动分支 |
| 改移动 | `gMapMovement`、`InitMovePath`、`gAction.move_count`、`UnitBeginReMoveAction` |
| 改落地 | 三条落地路径选哪条；`HIDDEN`/`gMapUnit` 成对；`RefreshUnitSprites` 的时机 |
| 加标签 | 0..11 与 prep phase 共用；新号从 `0x32` 起 |
| 改自动结束 | `PlayerPhase_HandleAutoEnd` + `config_no_auto_end_turn` |

---

## 4. Event：锁、队列、返回值

### 4.1 生命周期

```
SpawnProc(ProcScr_Event, PROC_TREE_3)
  PROC_MARK(PROC_MARK_6)
  PROC_ONEND(Event_OnEnd)        → UnlockGame()
  PROC_CALL(Event_OnInit)        → LockGame(); on_idle = NULL
  L(0) PROC_REPEAT(Event_MainLoop)
       PROC_REPEAT(Event_WaitForFaceEnd)
       PROC_YIELD
       PROC_CALL(Event_ResetText)
       PROC_YIELD
       PROC_CALL(Event_RestartFromQueued)
       PROC_CALL(Event_MaybeEndMapMain)
       PROC_END
```

- `Event_OnInit` 在 `SpawnProc` 的第一次 `StepProcScr` 里就执行，所以
  `StartEvent` 返回时游戏**已经**被锁。
- `Event_MaybeEndMapMain` 在 `EVENT_FLAG_ENDMAPMAIN` 时调 `EndMapMain()`。
- 队列 `gEventScriptQueue[8]`；已有事件时新事件只入队（`StartEventInternal` 返回
  现有 proc，不初始化、不覆盖）。

### 4.2 启动 API 三兄弟

| API | 锁 | 场景 |
|---|---|---|
| `StartEvent(script)` | 不锁调用者 | 从 UI/菜单/测试直接起 |
| `StartEventLocking(script, parent)` | `SpawnProcLocking` 锁 parent | 需要「事件结束再继续」 |
| `StartEventFromInfo(&info)` | 先 `SetFlag(info.flag)`，再 `StartEvent` | 触发层（列表扫描） |

**事件自己会 `LockGame()`，所以从 tree 2 起事件不需要额外锁。** 用
`StartEventLocking` 只会多一层 `proc_lock_cnt`，不是错，但容易和事件自身的锁算混。

### 4.3 返回值与 `on_idle`

| 返回 | pc | 本帧 |
|---|---|---|
| `CONTINUE` | 前进 `size` | 继续 while |
| `JUMPED` | 命令自己改 | 继续 while |
| `YIELD` | 前进 `size` | 结束 |
| `REPEAT` | 退回本条 | 结束 |

`on_idle != NULL` 时 `Event_MainLoop` 不解释脚本，只调它；回调必须在完成时清空，
否则永远等待。`sleep_duration` 是另一个阻塞字段。

### 4.4 跳过

`Event_SkipAllowed`：已跳过 / `DISABLESKIP` / 战斗播放中都返回假。跳过时置
`EVENT_FLAG_SKIPPED`、`no_map = TRUE`、压暗清文本、`Proc_LockEachMarked(PROC_MARK_5)`。
**新增演出命令必须在开头判 `SKIPPED` 并给退化路径**，否则按 START 会卡在等一个
不会出现的 proc 上。

### 4.5 tile 事件分派

`GetAvailableTileEventCommand(x, y)`：初始化 `EventInfo`（list_script/x/y），
`SearchAvailableEvent` 线性扫 `event_list_tile`，命中返回 `info.tile_command`。

`StartAvailableTileEvent(x, y)` 按 `tile_command` 分派：

| 命令 | 行为 |
|---|---|
| `VISIT` / `SEIZE` | `StartEventFromInfo`；若 `given_money == EVENT_MONEY_MAPCHANGE` 再补地图变更 |
| `PILLAGE` | `StartMapChangeEvent(GetMapChangeIdAt)` + `DisableEventSkip` |
| `DOOR` / `BRIDGE` | `EVENT_NOSCRIPT` → 只做地图变更 + 置旗标；否则跑脚本；最后关跳过 |
| `CHEST` | `given_iid == 0` → 地图变更 + 脚本；否则 `StartChestItemEvent` / `StartChestMoneyEvent`；置旗标、关跳过 |
| `ARMORY` / `VENDOR` / `SECRET` | `Start*ScreenOrphaned(gActiveUnit, script)`（菜单 proc，不是事件） |
| `SHOP_UNK` / `NONE` | 空操作 |

要点：

- 这个函数**不检查钥匙、不检查相邻**；原版是动作菜单/`DoItemKeyAction` 先检查、
  消耗钥匙，再调它。谁调用谁负责前置条件。
- `StartChestItemEvent` / `StartChestMoneyEvent` 都是 `StartEvent`，所以箱子奖励
  会 `LockGame`。
- `GetAvailableTileEventCommand` 可以被安全地反复调用（只读；`info.list_script`
  是局部变量）。

### 4.6 事件对世界状态的副作用 → 调用方要做什么

| 事件命令 | 副作用 | 调用方恢复 |
|---|---|---|
| `EvtLoadUnits` / `EvtLoadUnitsParty` | 新建/移动单位、`gActiveUnit` 可能变 | `RefreshEntityMaps` + `gActiveUnit = mover` |
| `EvtChangeFaction` | 阵营变 | 重新 `GetPlayerSelectKind` / `UNIT_FACTION` |
| `EvtMapChange` / `EvtSetMap` | 地形、地图变化 | `RenderMap` + `RefreshEntityMaps` |
| `EvtRemoveUnit` / `EvtRemoveUnitDisplayed` | 单位死亡/移除 | `RefreshEntityMaps` + 检查 mover 是否还活着 |
| `EvtGiveItem` / `EvtGiveMoney` | 背包/金钱 | 一般不用动；UI 会自己重画 |
| `EvtFadeToBlack` / `EvtExitMap` | 地图层被撤 | 不要在普通交互里用；要用就按脚本恢复显示 |
| `EvtNextChapter` / `EvtGameEnd` | `ENDMAPMAIN` + 淡出 | `EndMapMain` 会结束 BmMain，调用方通常已被结束 |

### 4.7 改 Event 的风险清单

| 想改什么 | 先确认 |
|---|---|
| 加命令 | `EVT_CMD_*` / `EvtXxx()` / `eventcmds.c` 的 `gEventCmdInfoTable` size / `EvtCmd_Xxx` 四处；size 含指令字 |
| 加等待 | `on_idle` + `YIELD`；完成时清 `on_idle` |
| 加跳过 | 开头判 `EVENT_FLAG_SKIPPED`；不要留下等 proc 的路径 |
| 改触发 | `SearchAvailableEvent` 的旗标检查；列表项 word0 高 16 位；`EvtListEnd` 之前不要有「命中但 script 为空」的条目 |
| 新增列表 | `ChapterEventInfo` 加字段要改所有章节数据；否则复用 `event_list_tile` + 新 `TILE_COMMAND_*` |

---

## 5. Chapter：开始 / 恢复 / 结束 / 存档

### 5.1 `StartChapter` 的顺序

```
InitBgs(NULL)
SetMainFunc(OnMain); SetOnVBlank(OnVBlank)
ResetBmSt()                    /* CpuFill16(0) 整个 gBmSt，保留 lock */
ApplySystemGraphics(); ApplyUnitSpritePalettes()
ResetChapterFlags(); ResetUnitSprites()
InitTraps()
gPlaySt.faction = FACTION_GREEN; gPlaySt.turn = 0
gPlaySt.vision  = GetChapterInfo(chapter)->fog
gPlaySt.weather = GetChapterInfo(chapter)->weather
InitBmBgLayers()
InitMapForChapter(chapter)
InitMapTraps()
gPlaySt.time_chapter_started = GetGameTime(); support_gain = 0
CreateInitialRedUnits()
StartMapMain(parent)           /* SpawnProc(BmMain, tree 2); parent->lock_cnt++ */
压黑 + backdrop
```

它**不**负责：开章事件和准备阶段（BmMain 的 INIT）、回合事件（切阵营时扫描）、
玩家单位编成（`InitUnits` / 事件 `EvtLoadUnitsParty` 等）。

### 5.2 `StartMapMain` / `EndMapMain`

```c
ProcPtr StartMapMain(struct Proc *parent)
{
	struct Proc *proc = SpawnProc(ProcScr_BmMain, PROC_TREE_2);
	proc->ptr = parent;
	parent->proc_lock_cnt++;
	StartBmVSync();
	SpawnProc(ProcScr_MapTask, PROC_TREE_4);
	return proc;
}

void EndMapMain(void)
{
	Proc_EndEachMarked(PROC_MARK_1);   /* 地图层 proc（LimitView 等） */
	mapmain = FindProc(ProcScr_BmMain);
	parent = mapmain->ptr;
	parent->proc_lock_cnt--;
	Proc_End(mapmain);                 /* 递归结束子 proc */
}
```

- `Proc_End` → `ClearProc`：先递归 `proc_prev` 链，再递归 `proc_child`，然后结束自己
  并在 `PROC_FLAG_BLOCKING` 时给 parent 的 `proc_lock_cnt--`。
  所以 BmMain 结束时，挂在它下面的阶段 proc（含自由移动/玩家阶段）会被一起结束。
- 「章节结束」的唯一信号是 `EndMapMain()`；由事件尾部 `Event_MaybeEndMapMain`
  或测试代码调用。阶段 proc 自己结束**不是**章节结束。

### 5.3 读档

`ResumeChapterFromSuspend(parent)`：

```
InitBgs; SetMainFunc/OnVBlank
ResetBmSt()
SetMapCursorPosition(gPlaySt.x_cursor, gPlaySt.y_cursor)
ApplySystemGraphics / palettes / ResetUnitSprites
InitMapForChapter(chapter)
gBmSt.just_resumed = TRUE
mapmain = StartMapMain(parent)
gBmSt.camera = 光标为中心的相机
switch (gAction.suspend_point) → ResumeMapMainDuring*  (见 §2.5)
压黑
```

注意 `gBmSt` 全部被 `ResetBmSt` 清零（除 `lock`），所以相机、`flags`、
`partial_actions_taken`、`just_resumed` 都要重新建立。

### 5.4 suspend point 与 `gAction`

- `gAction` 是**整个结构体**进中断存档的（`MSU_SaveActionRand` / `MSU_LoadActionRnad`）。
- 常规写入点：`PlayerPhase_Suspend`（阶段开始）、`PlayerPhase_BeginAction`
  （进入动作）、`BmMain_SuspendBeforePhase`（换阶段）、AI、竞技场。
- `WriteSuspandPlaterIdle`（`suspend_ui.c`）在菜单「中断」时**写死**
  `SUSPEND_POINT_PLAYER_PHASE`，然后 `WriteSuspendSave(SAVE_SUSPEND)`。
- `WriteSuspendSave` 只在 `!PLAY_FLAG_TUTORIAL`、`IsSaveWorking()` 时落盘；
  写完把 `gBmSt.just_resumed` 清掉。
- 读档时 `gActiveUnit` 不是存档字段；`ResumeMapMainDuringAction` 用
  `gAction.instigator` 重建，其他路径靠 BmMain 重新起阶段 proc。

### 5.5 存档 chunk 布局（要加字段先看这里）

`gMsaChunk`（普通存档）顺序：

```
PlaySt → supply items → PidStats → SkillDynStats → ChapterStats
→ permanent flags → 蓝方打包单位
```

`gMsuChunk`（中断存档）顺序：

```
PlaySt → PidStats → SkillDynStats
→ 蓝方打包单位 → 红方打包单位 → 绿方打包单位
→ traps → supply items → ChapterStats → chapter flags → permanent flags → Action
```

约束：

- `PlaySt` 必须第一个（`ReadGameSavePlaySt` / `ReadSuspendSavePlaySt` 按 offset 0 读）。
- chunk 不能跨 4K 扇区；flash 的 suspend 槽是 `0x4000`（4 个 block），注释里给了
  当前的打包结果，改 chunk 大小要重算。
- 所以「加一个 bit 到 `PlaySt`」是免费的；「加一个新 chunk」要动 `EmsFuncs.c` 和
  布局注释；「加一个独立 u8 全局」则根本不进存档。

### 5.6 改 Chapter 的风险清单

| 想改什么 | 先确认 |
|---|---|
| 加章节级状态 | 能不能塞进 `gPlaySt.flags` 的未用位（零布局改动） |
| 加存档字段 | `EmsFuncs.c` 的 chunk 顺序/大小、4K 限制、`PlaySt` 必须在最前 |
| 改章节开始 | `StartChapter` 的顺序；`ResetBmSt` 会清空 `gBmSt` |
| 改章节结束 | 只走 `EndMapMain`；它会杀 mark 1 + 结束 BmMain |
| 改读档 | `ResumeChapterFromSuspend` 的 switch 与 `gAction.suspend_point` |
| 新章节数据 | `ChapterEventInfo` / `chapterinfo_assets.c` / `ChapterInfoTable` 三处对齐 |

---

## 6. 跨模块隐性契约（本次新确认 / 新核对）

| 契约 | 证据（符号） | 违反后的症状 |
|---|---|---|
| `RefreshUnitSprites` 会重建 `map_sprite` 并把 `config` 重置成尺寸值 | `RefreshUnitSprites` 里 `unit->map_sprite = NULL`、`map_sprite->config = GetUnitSpriteInfo(...).size` | `HideUnitSprite` 的 0x80 被冲掉 → 地图精灵与 Mu 叠影 |
| `RefreshUnitSprites` 跳过 `HIDDEN`/`CONCEALED` 单位、跳过 `gMapUnit == 0` 的格 | 同上 | 只清 `gMapUnit` 不刷新，精灵会「留在原地」 |
| `GetUnitDisplayedSpritePalette` 对 `TURN_ENDED` 返回灰色 | `GetUnitDisplayedSpritePalette` | 自由移动/后置阶段里人变灰 |
| `gMapHidden` = 雾里看不见的敌人 | `RefreshEntityMaps` 里 `gMapHidden[y][x] = 1` + `UNIT_FLAG_CONCEALED` | 以为它是「隐藏机关」，判定写错 |
| 走不进 `gMapHidden` 格，原版是 BUMP + `ACTION_TRAPPED` | `MapMovementMarkFloodEdges` | 自由移动如果不查，会直接踩进雾里的敌人 |
| `TERRAIN_ROOF` 在全部 16 张移动表里都是 `-1` | `terrain_info.c` 的 `MoveTable_*` | 以为自由移动要处理「上屋顶」 |
| `TERRAIN_WALL_BREAKABLE` 在全部 16 张移动表里都是 `-1`（不可通行） | 同上 | 想给可破坏墙加「能走上去」规则 |
| 弩车地形是 `2`（可通行），陷阱只记次数 | `MoveTable_*` + `InitMapTraps` 的 `TRAP_BALLISTA` | 误以为弩车格不可走 |
| `StartAvailableTileEvent` 不检查钥匙/相邻 | 函数体 + `DoItemKeyAction` 的用法 | 自由移动直接调 → 没钥匙也能开箱 |
| 商店 proc 自己 `EndMapUi` + `LockGame` + `InitBmDisplay` | `StartShopScreen` / `ProcScr_ShopFadeIn` / `ProcScr_ShopFadeOut` | 商店关掉后地图 UI 没了 |
| `MenuInfo_Map` 的「終了」杀 `ProcScr_PlayerPhase` | `MapMenu_End_Select` | 换 phase body 后这个菜单项失效 |
| 菜单「中断」写死 `SUSPEND_POINT_PLAYER_PHASE` | `WriteSuspandPlaterIdle` | 新增 suspend point 后读档走错分支 |
| `ResumeChapterFromSuspend` 的 switch 无 `default` | 函数体 | 漏 case → 重跑章节标题卡 |
| `ClearProc` 递归结束 `proc_prev` + `proc_child` | `proc.c` | 以为 `Proc_End(BmMain)` 不会管子 proc |
| `Event_OnInit` 里 `LockGame()` | `event.c` | 从 tree 2 起事件后还去轮询，死等 |
| 事件队列容量 8，且**没有上界检查** | `StartEventInternal` 里直接 `gEventScriptQueue[gEventScriptQueueIt++] = script;` | 同时起 9 个以上事件会越界写内存（见 §9 第 5 条） |
| `StartAvailableTileEvent` 的 `EventInfo` 只初始化了部分字段 | 函数体 | 新分支读 `given_iid` 等可能拿到垃圾 |
| `TILE_COMMAND_*` 与 `ACTION_*` 数值重叠但安全 | `eventinfo.h` + 全仓库只有 `TILE_COMMAND_*` 比较 | 误以为不能加新值 |
| 地图 UI 在 tree 3、每帧读 `gBmSt.cursor` 与 `gMapUnit[cursor]` | `UnitMapUi_Loop` / `TerrainMapUi_Loop` | 光标不同步 → 面板不跟人/空面板 |
| `PutSysArrow` / `PutSysAButton` 是每帧临时绘制 | `bm.c` | 想为提示开 proc |
| Mu 速度优先级：`move_config` > `fast_walk_b` > 按住 A > `config_walk_speed` | `GetMuQ4MovementSpeed` | 改 `config_walk_speed` 想控自由移动速度 |
| 每格推进需要累计 `16 << 4` | `Mu_OnStateMovement` | 速度值算错 → 瞬移/极慢 |

---

## 7. 读代码的固定套路

| 症状 | 第一步 | 第二步 |
|---|---|---|
| 「这个状态是谁在跑」 | `FindProc(ProcScr_*)` | 看 `proc_mark` / tree / 是否被锁 |
| 「按键没反应」 | `gKeySt->pressed` 是否被 `HandlePlayerMapCursor` 抹掉 | `gBmSt.lock > 0`？光标对齐？ |
| 「卡住了」 | 事件 `on_idle` / `sleep_duration` | 是否有子 proc 锁着（`proc_lock_cnt`） |
| 「事件不触发」 | `SearchAvailableEvent` 的旗标 | 坐标/`tile_command`/`pid` 传对没 |
| 「读档不对」 | `gAction.suspend_point` | `ResumeChapterFromSuspend` 走了哪个 case |
| 「单位不见了」 | `UNIT_FLAG_HIDDEN` | `gMapUnit[y][x]` 是否为 0；`map_sprite` 是否被重建 |
| 「单位叠成两个」 | 是否在 `RefreshUnitSprites` 后忘了 `HideUnitSprite` | Mu 与地图精灵谁在画 |
| 「商店/状态画面回来 UI 没了」 | 它们是否调了 `EndMapUi` / `InitBmDisplay` | 是否需要 `StartMapUi` |
| 「章节结束没反应」 | `EndMapMain` 是否被调用 | `EVENT_FLAG_ENDMAPMAIN` 是否置 |
| 「流程跳错」 | `next_action` / `GAME_ACTION_*` | 对应 `GC_Post*` 分派 |

## 8. 本次用到的检索模板

```sh
# 阶段调度 / 锁
grep -rn "SpawnProcLocking\|proc_lock_cnt\|LockGame\|UnlockGame" src include

# 谁在写某个全局/字段
grep -rn "gAction\.\|gBmSt\.\|gPlaySt\." src/Common src/Core | grep -v '\.o:'

# 存档 chunk 与字段
grep -rn "gMsaChunk\|gMsuChunk\|EMS_BLOCK" src/Core/SaveData

# 事件命令表
grep -n "EVT_CMD_" include/eventscript.h include/event.h | head -80

# 单位隐藏/精灵
grep -rn "UNIT_FLAG_HIDDEN\|HideUnitSprite\|RefreshUnitSprites" src/Common src/Core

# 地形可通行
grep -n "TERRAIN_ROOF\|TERRAIN_WALL_BREAKABLE" gameinfo/misc/terrain_info.c

# 挂起点
grep -rn "SUSPEND_POINT_\|suspend_point" src include

# 除法检查（仓库宪法）
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'
```

---

## 9. 未验证 / 下次要确认

按「影响面 × 不确定性」排序：

1. **商店从 tree 2 直接起的稳定性**：`StartAvailableTileEvent` 用
   `StartArmoryScreenOrphaned(..., NULL)` 在 tree 3 起 proc，自己 `LockGame`；
   实测要看「关店后 `gBmSt.lock` 是否回 0」「地图 UI 是否需要手动恢复」。
   （参考实现正是这里出问题，见设计稿 §13.3。）
2. **雾图逐格刷新的开销与观感**：每格 `RefreshEntityMaps + RenderMap` 是否正确
   揭示视野、是否掉帧；可能需要「只在进入新雾区时刷」。
3. **Mu `cam_b` 与地图 UI 的帧序**：`Mu` 在 tree 5、事件在 tree 3、地图 UI 在 tree 3，
   `OnMain` 的顺序是 tree2 → tree3 → tree5，所以相机在同一帧的更新会晚于 UI 读取；
   看起来没问题，但还没实测。
4. **`WriteSuspendSave` 全链路**：当前只有菜单「中断」会写；`PlayerPhase_Suspend`
   的写盘调用是注释。恢复自由移动的 flag 依赖 `PlaySt` 已落盘，需要真机确认。
5. **事件队列溢出（已确认是隐患）**：`gEventScriptQueue` 只有 8 个槽，
   `StartEventInternal` 入队时**只做 `gEventScriptQueue[gEventScriptQueueIt++] = script`
   没有上界检查**。`gEventScriptQueue[8]` 定义在 `iwram-data.c`，第 9 个事件会越界
   写坏数组后面的 IWRAM 数据（`gSpriteAllocIt` 等）。
   改事件密集的流程（自由移动连起交互、批量增援）时要特别小心；修的话在入队前加
   `if (gEventScriptQueueIt >= ARRAY_COUNT(gEventScriptQueue)) { ... }`，
   但这是独立 bugfix，别混进功能提交。
6. **`StartAvailableTileEvent` 的未初始化 `EventInfo`**：现有数据下没炸，但不确定
   是否有 `EvtListFunc` 混进 `event_list_tile`。
7. **`GetUnitKeyItemSlotForTerrain` 对「已开门/已开箱」地形**：地形变了以后是否还
   返回钥匙槽，需要按实际地图验证。
8. **`MenuInfo_Map` 换成自定义菜单后的帮助框/光标行为**：没读
   `MenuActionHelpBox` 的细节。

---

## 10. 参考实现（FE8U）的调研方法

### 10.1 为什么二进制补丁也能读

`MokhaLeee/FreeMovement` 是一个 FE8U 的「补丁工程」：`FreeMovement.event` 用
`PUSH/ORG/POIN` 改原版地址，真正的逻辑在 `cFreeMU/src/*.c`，用 `lyn` 编成
`.lyn.event` 再塞进 ROM。读它的正确姿势：

1. 先读 `Readme-cFreeMU.txt`（作者自己列了 bug，信息量最大）；
2. 再读 `FreeMovementInternal.event`（proc 脚本 = 状态机）；
3. 再读 `src/FreeMU_Core.c` / `_Event.c` / `_ButtonPress.c` / `_Extra.c`（行为）；
4. 最后才看 `asm/*.s` 和 `MU6Cfix`（引擎补丁，通常和原版状态机强耦合，不能照搬）。

### 10.2 FE6 没有对应物的符号

这些是 FE8U 专属，看到就要想「FE6 用什么替代」：

| FE8U 符号 | FE6 现状 | 替代 |
|---|---|---|
| `MuCtr_StartMoveTowards` | 无 MuCtr | `StartMu` + `SetMuMoveScript` |
| `ClearActionAndSave` | 无 | 手写清 `gAction`；存档走菜单 |
| `EnsureCameraOntoPosition` | 无 | `CameraMoveWatchPosition` / 直接写 `gBmSt.camera` |
| `ProcFindByName` | 无 | `FindProc(ProcScr_*)` |
| `gEventSlot` | 无 | `EvtFunc` 包装 + 全局/新命令参数 |
| `RunMiscBasedEvents` | 无 | `CheckAvailableMoveEvent` / `StartAvailableMoveEvent` |
| `RunLocationEvents` | 无 | `StartAvailableTileEvent` |
| `CheckForCharacterEvents` | 无 | `CheckAvailableTalkEvent` |

### 10.3 批判性判断的三条标准

评估一个 FE8U 的「自由移动/交互」实现能不能搬：

1. **是否依赖原版 6C/MU 状态机**？依赖得越深，越需要打补丁；FE6 的 Mu 是 C 实现、
   接口更窄，逐格脚本反而更简单。
2. **是否依赖存档扩展**？依赖 `ExpandedModularSave` 的方案在 FE6 要改 chunk 布局；
   能塞进 `PlaySt` 的 bit 就别扩。
3. **是否依赖事件队列时序**？用 `held` 每帧起事件、或一次按键起多个事件，都会踩
   队列（容量 8）与 `SetFlag` 先于播放的坑；能用 `pressed` + 单事件解决就别绕。

### 10.4 本次实际采纳/否决的清单

| 参考实现做法 | 采纳？ | 原因 |
|---|---|---|
| phase body 替换 | 采纳 | 和 FE6 的 BmMain 模型一致 |
| flag 放 iWRAM | 否决 | 不进存档；改 `PlaySt.flags` |
| 自动存档 | 否决 | 卡顿；FE6 只有菜单中断 |
| `held` 判交互键 | 否决 | 会重复触发；改用 `pressed` |
| A 键 bool 短路链 | 采纳 | 结构清晰 |
| trap id + ASMC 表 | 暂不 | FE6 有 `event_list_tile`，先复用 |
| 6C/MU 补丁 | 否决 | 逐格脚本不需要 |
| 到达新格才跑自动事件 | 采纳 | 对应 FE6 的 `event_list_move` |

---

## 11. 术语补充

| 术语 | 含义 |
|---|---|
| 阶段 proc / phase body | 一个阵营回合里真正执行的那个 proc |
| 落地 | 移动结束后把逻辑坐标/`gMapUnit`/精灵更新到位 |
| 锁平衡 | `LockGame`/`UnlockGame` 与 `SpawnProcLocking`/proc 结束必须成对 |
| 挂起点 | `gAction.suspend_point`，决定读档后从哪恢复 |
| chunk | 存档的一个数据块；`PlaySt` 必须第一个 |
| mark | proc 的分类标签；`EndMapMain` 只清 `PROC_MARK_1`，阶段 proc 用 `PROC_MARK_2` |

---

## 12. 建议回填到模块文档的内容

这份笔记是「交叉」视角；下面这些发现更适合放进对应的模块文档，等下次改那块代码时顺手补：

| 发现 | 建议回填到 |
|---|---|
| `RefreshUnitSprites` 会重置 `map_sprite->config`，冲掉 `HideUnitSprite` | `playerphase.md` §12「隐性约定」；如果将来有 `unitsprite` 文档则放那里 |
| 事件队列 `gEventScriptQueue[8]` 入队没有上界检查 | `event-engine.md` §3.2（队列） |
| `Event_OnInit` 在 `SpawnProc` 第一次 `StepProcScr` 里就 `LockGame` | `event-engine.md` §3.1 / §4 |
| `WriteSuspandPlaterIdle` 写死 `SUSPEND_POINT_PLAYER_PHASE` | `playerphase.md` §12 或 `gamecontroller.md` §5.7 |
| `ResumeChapterFromSuspend` 的 switch 没有 `default` | `gamecontroller.md` §5.7 |
| 全部 16 张移动表里 `TERRAIN_ROOF` / `TERRAIN_WALL_BREAKABLE` 不可通行、弩车可通行 | 新增 `map` 模块文档，或 `playerphase.md` §5.1 |
| `StartAvailableTileEvent` 不查钥匙/相邻，钥匙由 `DoItemKeyAction` 负责 | `eventinfo.md` §5.3 |
| `MenuInfo_Map` 的「終了」杀 `ProcScr_PlayerPhase` | `playerphase.md` §1.2 |
| `GetPlayerSelectKind` 的 `PLAYER_SELECT_4` 两个 switch 都没 case | `playerphase.md` §4.3（已写，补一句 prep 的来源即可） |

回填时保持一条原则：**模块文档讲「这个模块怎么工作」，跨模块的耦合与「改 A 会踩 B」
留在本笔记里**，避免两边各写一半、日后不同步。

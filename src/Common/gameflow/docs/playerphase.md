# PlayerPhase：玩家阶段

> 面向「要改这个模块的人」。目标：能回答玩家现在处于哪个子状态、按键为什么没反应、
> 加一个动作/按键/范围显示要动哪里、以及各处依赖的隐性约定。

源码：`src/Common/gameflow/playerphase.c`、头文件 `include/playerphase.h`
上游：`src/Common/map/bm.c`（`ProcScr_BmMain` 的阶段调度）
下游：`action/`（动作执行）、`menu/`（菜单）、`limit-view/`（范围显示）、
`movepath.c`（移动路径）、`mu/`（走路动画）、`Core/Statscreen/`（状态画面）

> 约定：用函数 / 结构 / 宏的名字定位，不写「文件:行号」。

---

## 0. 一页纸

- 玩家阶段 = **一个 proc**（`ProcScr_PlayerPhase`）+ **两张表**：
  - 脚本标签表（§2）决定「现在处于哪个大状态」；
  - `GAME_ACTION` 动作表（§7）决定「这个单位这一个行动做了什么」。
- 输入处理全部在 **每帧回调**里（IDLE 的 `PlayerPhase_IdleLoop`、移动选择/
  范围显示的 `PlayerPhase_MoveSelectLoop`），脚本标签只负责「进出状态」。
- 需要等人（菜单、战斗、状态画面、相机、事件、走路动画）时，**不是轮询**，而是：
  - 子 proc `SpawnProcLocking` 给本 proc 加锁；或
  - 菜单 `LockGame()` 冻结整棵 tree 2；
  - 脚本停在原地，锁释放后继续。
- 一个「正常回合」的路径：

```
BEGIN(0) ─► IDLE(9) ─(A 在可控单位上)─► MOVE(1) ─(A 确认)─► 走路 ─►
ACTION_SELECT(2) ─(选动作)─► ACTION(7) ─► 收尾 ─► BEGIN
   │  │                                          └─(再移动)─► MAPFADE_MOVE(4)/MOVE
   │  └─(R)─► 状态画面 ─► 5
   └─(A 在空格/已行动单位上 / SELECT / START)─► 菜单/小地图 ─► IDLE
```

---

## 1. 启动、结束与调度

### 1.1 谁启动它

`bm.c` 的 `ProcScr_BmMain` 在 `L_BMMAIN_DURINGPHASE` 里 `PROC_REPEAT(BmMain_StartPhase)`：

```c
void BmMain_StartPhase(ProcPtr proc)
{
	switch (gPlaySt.faction) {
	case FACTION_BLUE:
		SpawnProcLocking(ProcScr_PlayerPhase, proc);   // 锁住 BmMain
		break;
	case FACTION_RED:
	case FACTION_GREEN:
		SpawnProcLocking(ProcScr_AiPhase, proc);
		break;
	}
	Proc_Break(proc);
}
```

- BmMain 本身是 proc tree 2；玩家阶段 proc 是它的子 proc，**同树**。
- `Proc_Break(proc)` 清掉 BmMain 自己的 repeat；此后 BmMain 只等锁。

另一条入口（读中断存档 / 竞技场返回）：

```c
void BmMain_ResumePlayerPhase(ProcPtr proc)
{
	Proc_Goto(SpawnProcLocking(ProcScr_PlayerPhase, proc), L_PLAYERPHASE_ACTION);
	Proc_Break(proc);
}
```

它直接定位到 `L_PLAYERPHASE_ACTION(7)`，跳过光标/移动选择，沿用存档里的 `gAction`。

### 1.2 谁结束它

| 路径 | 机制 | 何时发生 |
|---|---|---|
| `L_PLAYERPHASE_END` → `PROC_END` | 脚本自然结束 | `PlayerPhase_HandleAutoEnd()` 判定没人能行动 |
| `Proc_EndEach(ProcScr_PlayerPhase)` | 外部强杀 | 地图菜单「回合结束」（`MapMenu_End_Select`） |
| `GotoToChapter` 类流程 | `Proc_EndEach` | 直接跳章 / 章节被事件收掉 |

proc 结束时 BmMain 自动解锁 → BmMain 继续跑 `ProcScr_AiPhase_Berserk`、
`BmMain_UpdateTraps`（绿方）、`BmMain_ChangePhase` 等，见 `gamecontroller.md` §6。

### 1.3 调度上的隐性约定

1. **本 proc 在 tree 2**：`gBmSt.lock > 0`（菜单开着）时整棵树停跑，所以菜单期间
   IDLE/MOVE 回调都不会执行——这是「等菜单」的唯一机制，不要自己写轮询。
2. **相机/事件/状态画面/战斗都会** `SpawnProcLocking(..., 玩家阶段 proc)`：同样靠锁等待。
3. **`PROC_CALL_2` 返回 FALSE 只停一帧**（pc 已前进），不是「重复执行」；需要每帧重试
   必须返回 `REPEAT`（本模块的脚本里用 `PROC_WHILE`/`PROC_REPEAT` 表达）。

---

## 2. 脚本与标签

标签定义在 `include/playerphase.h`（数值即 `PROC_GOTO` 的立即数，**被 prep phase 借用**）：

| 标签 | 值 | 进入条件 | 内容 | 退出 |
|---|---|---|---|---|
| `BEGIN` | 0 | 阶段开始 / 每次行动结束 | `PlayerPhase_Suspend` → 刷新实体图/地图/精灵 → `HandleAutoEnd` → BGM | fallthrough IDLE |
| `IDLE` | 9 | BEGIN、菜单/小地图/状态画面返回 | `StartMapUi` + `ResetUnitSpritHover` → `REPEAT(IdleLoop)` | 按键分支 |
| `MOVE` | 1 | IDLE 确认可控单位、SEE_RANGE 取消、MAPFADE_MOVE | `EndMapUi` → 等淡入 → 清淡入单位 → `BeginMoveSelect` → `REPEAT(MoveSelectLoop)` | ACT_MOVE → 走路；ACT_CANCEL → IDLE |
| `ACTION_SELECT` | 2 | 走路结束（fallthrough） | `REPEAT(BeginActionSelect)`：落地同步 → 开动作菜单 | 菜单关 → ACTION |
| `ACTION` | 7 | ACTION_SELECT fallthrough；读档恢复 | 等相机 → 动作执行链（§6） | `GOTO(BEGIN)` / 再移动 |
| `END` | 3 | `HandleAutoEnd` | 等淡入收尾 → `PROC_END` | — |
| `MAPFADE_MOVE` | 4 | 有雾章节的再移动 | 等淡入 → `GOTO(MOVE)` | — |
| `_5` | 5 | IDLE 里开状态画面 | `PlayerPhase_0801BD08`（重画 + 关混合）→ fallthrough 10 | |
| `_6` | 6 | MOVE 里开状态画面（ACT_INFOSCREEN） | `PlayerPhase_0801BC84`（地图复位）→ `GOTO(MOVE)` | |
| `_8` | 8 | 胜利事件已起 | `YIELD` → `EndAllMus` → `GOTO(BEGIN)` | |
| `_10` | 10 | 仅作 5 的 fallthrough | `PROC_START_CHILD_LOCKING(ProcScr_ReturnFromStatScreen)` → `GOTO(IDLE)` | |
| `SEE_RANGE` | 11 | IDLE 的 NOCONTROL 分支；ACT_SWAP_RANGES | `EndMapUi` → 等淡入 → `BeginSeeActionRange` → `REPEAT(MoveSelectLoop)` → `GOTO(IDLE)` | |

> **数字被 prep phase 共用**：`ProcScr_PrepPhase` 用同一批 0..11 号标签，
> `L_PREPPHASE_BEGINMAP` 从 `0x32` 起。原因：`mapmenu.c` / 单位菜单里的
> `Proc_Goto(proc, L_PLAYERPHASE_XXX)` 目标 proc 可能是玩家阶段也可能是 prep phase，
> 两边必须同号。**改标签顺序会同时改 prep phase 的行为**；新增状态请从 `0x32` 之后取号。

### 2.1 脚本原文

```
PROC_19
PROC_MARK(PROC_MARK_2)
PROC_YIELD

L_PLAYERPHASE_BEGIN(0)
  PROC_CALL(PlayerPhase_Suspend)            // gAction.suspend_point = PLAYER_PHASE（写盘被注释）
  PROC_CALL(RefreshEntityMaps) PROC_CALL(RenderMap) PROC_CALL(RefreshUnitSprites)
  PROC_CALL(PlayerPhase_HandleAutoEnd)
  PROC_CALL(StartMapSongBgm)
  // fallthrough

L_PLAYERPHASE_IDLE(9)
  PROC_CALL(StartMapUi) PROC_CALL(ResetUnitSpritHover)
  PROC_REPEAT(PlayerPhase_IdleLoop)
  // fallthrough

L_PLAYERPHASE_MOVE(1)
  PROC_CALL(EndMapUi)
  PROC_WHILE(IsMapFadeActive)
  PROC_CALL(ClearMapFadeUnits) PROC_CALL(RefreshUnitSprites)
  PROC_CALL(PlayerPhase_BeginMoveSelect)
  PROC_REPEAT(PlayerPhase_MoveSelectLoop)
  PROC_CALL(PlayerPhase_BeginMove)          // 路径 → Mu 移动脚本
  PROC_REPEAT(PlayerPhase_WaitForMove)
  // fallthrough

L_PLAYERPHASE_ACTION_SELECT(2)
  PROC_REPEAT(PlayerPhase_BeginActionSelect) // 落地 + 开动作菜单
  // fallthrough

L_PLAYERPHASE_ACTION(7)
  PROC_WHILE_EXISTS(ProcScr_CamMove)
  PROC_CALL_2(PlayerPhase_BeginAction)       // ACTION_* 预处理（返回 bool）
  PROC_CALL_2(DoAction)                      // 动作表派发（返回 bool）
  PROC_CALL_2(DoHandleStepTraps)             // 踩踏陷阱
  PROC_YIELD
  PROC_CALL(CallPostActionHook)              // 技能/道具后处理（Chax）
  PROC_YIELD
  PROC_CALL_2(StartAvailableMoveEvents)      // move 事件
  PROC_CALL_2(PlayerPhase_WatchActiveUnit)   // 相机归位
  PROC_CALL(PlayerPhase_FinishAction)        // 落地/雾/再移动/胜利
  PROC_GOTO(L_PLAYERPHASE_BEGIN)

L_PLAYERPHASE_MAPFADE_MOVE(4)
  PROC_WHILE(IsMapFadeActive)
  PROC_GOTO(L_PLAYERPHASE_MOVE)

L_PLAYERPHASE_5
  PROC_CALL(PlayerPhase_0801BD08)
  // fallthrough
L_PLAYERPHASE_10
  PROC_START_CHILD_LOCKING(ProcScr_ReturnFromStatScreen)
  PROC_GOTO(L_PLAYERPHASE_IDLE)

L_PLAYERPHASE_6
  PROC_CALL(PlayerPhase_0801BC84)
  PROC_GOTO(L_PLAYERPHASE_MOVE)

L_PLAYERPHASE_8
  PROC_YIELD
  PROC_CALL(EndAllMus)
  PROC_GOTO(L_PLAYERPHASE_BEGIN)

L_PLAYERPHASE_SEE_RANGE(11)
  PROC_CALL(EndMapUi)
  PROC_WHILE(IsMapFadeActive)
  PROC_CALL(PlayerPhase_BeginSeeActionRange)
  PROC_REPEAT(PlayerPhase_MoveSelectLoop)
  PROC_GOTO(L_PLAYERPHASE_IDLE)

L_PLAYERPHASE_END(3)
  PROC_WHILE(IsMapFadeActive)
  PROC_END
```

### 2.2 状态转移表

| 从 | 触发 | 到 |
|---|---|---|
| BEGIN | （总是） | IDLE |
| IDLE | A 在可控单位上 | MOVE（`Proc_Break`） |
| IDLE | A 在空格 / 已行动单位上 | IDLE（开地图菜单，`Goto(IDLE)`） |
| IDLE | R + 光标下有单位 | 5 → 10 → IDLE |
| IDLE | SELECT | IDLE（地图菜单 / 教学中断菜单） |
| IDLE | START（未按 SELECT） | IDLE（小地图） |
| MOVE | ACT_MOVE | 走路 → ACTION_SELECT |
| MOVE | ACT_CANCEL | IDLE |
| MOVE | ACT_RESET_CURSOR | MOVE（不跳转） |
| MOVE | ACT_INFOSCREEN | 6 → MOVE |
| MOVE | ACT_SWAP_RANGES | SEE_RANGE |
| ACTION_SELECT | 菜单选择（写完 `gAction.id`） | ACTION |
| ACTION_SELECT | 菜单取消（`ACTION_NONE`） | 若 `partial_actions_taken==0` → MOVE（撤销移动）；否则 ACTION（`ACTION_1C` 强制等待） |
| ACTION | 动作完成 | BEGIN（或 8，或再移动进 MOVE/MAPFADE_MOVE） |
| ACTION | 部分行动（交易/供应/交人） | ACTION_SELECT（继续选动作） |
| ACTION | 再移动条件满足 | MAPFADE_MOVE / MOVE |
| ACTION | 胜利事件 | 8 → BEGIN |
| SEE_RANGE | ACT_CANCEL（B） | IDLE |
| SEE_RANGE | ACT_SWAP_RANGES（A，双武器） | SEE_RANGE |
| 任意 | 地图菜单「回合结束」 | proc 被 `Proc_EndEach` 结束 |

---

## 3. 数据结构与全局状态

### 3.1 `struct Action`（`gAction`，`include/action.h`）

| 字段 | 谁写 | 用途 |
|---|---|---|
| `id` | 菜单/动作函数 | `ACTION_*`，决定 `DoAction` 派发 |
| `instigator` | `UnitBeginAction` | 发起者单位 id；`DoAction` 用它取 `gActiveUnit` |
| `target` | 战斗/杖/偷窃等 | 目标单位 id |
| `x_move` / `y_move` | 路径/移动 | 走路终点（`PlayerPhase_FinishAction` 用它落地） |
| `move_count` | `BeginActionSelect` / 路径 | 实际移动格数，再移动与 `UNIT_MOV` 比较用 |
| `item_slot` | 道具/杖 | 使用的道具槽 |
| `x_target` / `y_target` | 战斗/访问 | 目标格 |
| `suspend_point` | `PlayerPhase_Suspend` / `BeginAction` | 中断点类型（`SUSPEND_POINT_*`） |
| `combat_art` / `skill_sid` | 战技/技能选择 | 待执行战技/技能 |

### 3.2 `gBmSt` 里与本模块相关的字段

| 字段 | 用在哪 | 注意 |
|---|---|---|
| `cursor` / `cursor_previous` | 逻辑格 | 菜单/事件导航用 |
| `cursor_sprite` / `cursor_sprite_target` | 光标的像素位置/目标 | `HandlePlayerMapCursor` 每帧推进；x、y 任一未对齐 16 像素时本帧屏蔽按键 |
| `camera` / `camera_max` | 相机 | `CameraMoveWatchPosition` 会起 `ProcScr_CamMove`（加锁） |
| `flags` | `BM_FLAG_*` | 本模块用 `BM_FLAG_LIMITCURSOR`（光标贴边）、`BM_FLAG_LIMITVIEW`（范围显示中）、`BM_FLAG_PREP`（prep 阶段判定） |
| `swap_action_range_count` | 武器+杖单位 A 切换范围 | 奇偶决定显示攻击/杖范围 |
| `partial_actions_taken` | 交易/供应/交人后继续 | 三个位：`PARTIAL_ACTION_RESCUE_TRANSFER` / `_TRADED` / `_SUPPLY` |
| `just_resumed` | 读中断存档 | `BeginAction` 里跳过「写中断点」 |
| `lock` | 游戏锁 | 菜单开着时 > 0 |

### 3.3 单位状态（改动时最容易踩）

| 字段/标志 | 谁置 | 谁清 | 语义 |
|---|---|---|---|
| `gActiveUnit` | `UnitBeginAction` / `UnitBeginReMoveAction` / `DoAction` | 无（一直指最后行动者） | 当前被操作单位 |
| `gActiveUnitMoveOrigin` | `UnitBeginAction` | — | 本回合移动起点（取消/AI 回退用） |
| `gActiveUnitId` | `UnitBeginAction` | — | 发起者 id |
| `UNIT_FLAG_HIDDEN` | `UnitBeginAction` | `func_fe6_08017EDC`（落地）/ `CancelAction` / 状态画面返回 | 单位从地图上「摘掉」 |
| `gMapUnit[y][x]` | `UnitBeginAction` 置 0 | 落地/取消恢复 | 地图占用表；隐藏期间该格为空 |
| `UNIT_FLAG_HAD_ACTION` | 动作（`Wait` 等） | 新一轮阶段（`ClearActiveFactionTurnEndedState`） | 本回合已行动 |
| `UNIT_FLAG_TURN_ENDED` | `func_fe6_08017EDC` | 新回合 | 本回合已结束（含「已行动」的显示态） |
| `UNIT_FLAG_DEAD` | 战斗 | — | |
| `gAction.move_count` | `BeginActionSelect` / 再移动 | — | 与 `UNIT_MOV` 比较判断「还能不能再动」 |

### 3.4 地图与工作区

| 全局 | 用途 |
|---|---|
| `gMapMovement` | 可达格表（`MAP_MOVEMENT_MAX` 之外不可达） |
| `gMapRange` | 攻击/杖范围表 |
| `gMapOther` | 通用暂存（范围显示/事件） |
| `gMapUnit` | 每格单位 id（0 = 空） |
| `gWorkingMoveScr` | 当前路径对应的 `MOVE_CMD_*` 序列（走路动画的输入） |

---

## 4. IDLE 状态：光标与按键分派

`PROC_REPEAT(PlayerPhase_IdleLoop)`，每帧两段。

### 4.1 第一段：`HandlePlayerMapCursor()`

| 条件 | 行为 |
|---|---|
| 按住 B 且光标精灵坐标已对齐 8 像素（`!(x&7) && !(y&7)`） | 用 `gKeySt->pressed2`（单次按下）+ 步长 8：**快速跨格**（一次 8 像素） |
| 否则 | 用 `gKeySt->repeated` + 步长 4：逐格移动 |
| 移动后光标精灵未对齐 16 像素（x 或 y 的末 4 位非 0） | 把本帧的 A/B/START/R/L 从 `gKeySt->pressed` 抹掉 |

最后一条是「跨格途中按键无效」的实现：光标在格子中间时不允许确认/取消，防止半格操作。

### 4.2 第二段：按键分派（代码顺序即优先级）

| 输入 | 条件 | 行为 | 后续 |
|---|---|---|---|
| L | — | `TrySwitchViewedUnit()` 切到下一个己方单位；SE | 继续本帧绘制 |
| R | 光标下有单位 且 `!IsMapFadeActive()` | `EndMapUi` → `StartModernStatScreen(unit, proc)`（**不存光标**） | `Proc_Goto(5)`（状态画面是加锁子 proc） |
| A | 单位类型 = `PLAYER_SELECT_NOUNIT` / `TURNENDED` | `EndMapUi` → 存光标 → `StartAdjustedMenu(&MenuInfo_Map)`（左侧 x=1、右侧 23）+ `StartAvailableMapMenuEvent()` | `Proc_Goto(IDLE)` |
| A | `PLAYER_SELECT_CONTROL` | `UnitBeginAction(unit)` → `PidStatsAddAct()` → `Proc_Break()` | 下一帧进 MOVE |
| A | `PLAYER_SELECT_NOCONTROL` | `UnitBeginAction(unit)` → `swap_action_range_count = 0` | `Proc_Goto(SEE_RANGE)` |
| SELECT | — | 若光标下有单位：`EndAllMus` + `ShowUnitSprite`；`EndMapUi` → 教学章开 `MenuInfo_TutorialInterruptMenu`，否则地图菜单 + `StartAvailableMapMenuEvent()` | `Proc_Goto(IDLE)` |
| START（未按 SELECT） | — | 同上做显形/`EndMapUi` → `StartMinimap()` | `Proc_Goto(IDLE)` |
| 兜底 | 每帧 | `UnitSpriteHoverUpdate()` + `PutMapCursor(...)`；`put_cursor` 也是 `goto` 目标 | |

### 4.3 单位分类 `GetPlayerSelectKind`

```
if (!unit) return PLAYER_SELECT_NOUNIT;
if (gBmSt.flags & BM_FLAG_PREP) {         // prep 阶段：
	if (unit->pinfo->id == PID_ROY) return PLAYER_SELECT_4;
	faction = FACTION_BLUE;               // 把所有蓝方都当「可操作」
}
if (UNIT_FACTION(unit) != faction) return PLAYER_SELECT_NOCONTROL;  // 敌方/中立
if (unit->flags & UNIT_FLAG_TURN_ENDED) return PLAYER_SELECT_TURNENDED;
if (status != SLEEP && status != BERSERK) return PLAYER_SELECT_CONTROL;
return PLAYER_SELECT_NOCONTROL;            // 睡眠/狂暴：只能看
```

- `PLAYER_SELECT_4` 在 IDLE 的 switch 与 `PlayerPhase_0801BC84` 里都没有 case → 不处理。
  它是 prep phase 专用分类（Roy 由 prep 菜单控制）。
- 想加「某种单位不能被选中」的规则，改这里 + 两个 switch（IDLE、`0801BC84`）。

### 4.4 教学与事件钩子

| 钩子 | 调用点 | 现状 |
|---|---|---|
| `StartAvailableMapMenuEvent()` | IDLE 打开地图菜单（A 在空格 / SELECT） | 教学章走 `Tutorial_StartMapMenuEvent()`，其余无副作用 |
| `StartAvailableMoveSelectEvent()` | `BeginMoveSelect` | 教学章走 `Tutorial_StartMoveSelectEvent()`；返回值恒 FALSE |
| `CheckAvailableMoveSelectConfirmEvent()` / `StartAvailableMoveSelectConfirmEvent()` | `MoveSelectLoop` 的 A 分支 | **恒 FALSE / 空实现**（缺口，见 §12） |
| `StartAvailableActionSelectEvent()` | `BeginActionSelect` | 教学章有 action-select 事件时返回 TRUE，菜单延后一帧开 |
| `StartAvailableAttackMenuEvent()` / `StartAvailableAttackMenuItemEvent()` | 攻击菜单（`menu/`） | 教学章用 |
| `CheckAvailableVictoryEvent()` / `StartAvailableVictoryEvent()` | `FinishAction` | 见 §6.5 |

---

## 5. MOVE 与范围显示

### 5.1 `PlayerPhase_BeginMoveSelect()`

1. `!MuExists() && UNIT_FACTION(gActiveUnit) == gPlaySt.faction` 且状态不是睡眠/狂暴 →
   `StartMu(gActiveUnit)` + `HideUnitSprite()`（把地图精灵换成 Mu 走路精灵）；
2. `SetAutoMuDefaultFacing()`；
3. `StartAvailableMoveSelectEvent()`（教学）；
4. `gBmSt.flags |= BM_FLAG_LIMITCURSOR`（光标贴住移动范围边缘）；
5. `DisplayUnitActionRange(gActiveUnit)`（见 §8）；
6. 光标就在单位身上 → `InitMovePath(FALSE)`（初始化路径：`initMove`、起点、
   `UpdateMovePath()`）+ SE 69；否则 `InitMovePath(TRUE)`（只重装路径图形，
   路径由 `RefreshMovePath()` 按光标逐帧更新）。

### 5.2 `PlayerPhase_MoveSelectLoop()`：act 状态机

先算 `act`（`u8 act = -1`），再 `switch`。act 枚举是函数内局部 enum：

| act | 值 | 触发条件（A 分支） |
|---|---|---|
| `ACT_FAIL` | 0 | A 按下、可操作，但 `!CanSelectMoveTo(cursor)` |
| `ACT_MOVE` | 1 | A 按下、可操作、目标格可达 |
| `ACT_CANCEL` | 2 | A 按下、不受控（`GetPlayerSelectKind != CONTROL`）、未行动、非「武器+杖」；或 B 按下且单位还没行动过 |
| `ACT_INFOSCREEN` | 3 | R 按下 |
| `ACT_RESET_CURSOR` | 4 | L 按下 |
| `ACT_EVENT` | 5 | A 按下且 `CheckAvailableMoveSelectConfirmEvent()` 为真（现状恒假） |
| `ACT_SWAP_RANGES` | 6 | A 按下、不受控、未行动、武器+杖两用 |

A 分支的完整判定顺序：

```
if (pressed & A) {
	if (CheckAvailableMoveSelectConfirmEvent()) act = ACT_EVENT;         // ⑤
	else if (不受控 && 未行动) {
		if (武器+杖) act = ACT_SWAP_RANGES;                              // ⑥
		else         act = ACT_CANCEL;                                    // ②
	}
	else if (!CanSelectMoveTo(cursor)) act = ACT_FAIL;                    // ⓪
	else act = ACT_MOVE;                                                  // ①
}
if (pressed & B)  act = (HAD_ACTION ? ACT_FAIL : ACT_CANCEL);
else if (pressed & R) act = ACT_INFOSCREEN;
else if (pressed & L) act = ACT_RESET_CURSOR;
```

> A 的 `ACT_FAIL` / `ACT_CANCEL` / `ACT_EVENT` / `ACT_SWAP_RANGES` 分支都直接 `goto do_act`，
> 会跳过 B/R/L 的检查；只有落到 `ACT_MOVE` 时才会继续判 B/R/L——这种情况下同帧的 B 会覆盖 A。

各 act 的效果：

| act | 效果 | 后续 |
|---|---|---|
| `ACT_FAIL` | SE 6C | 留在本状态 |
| `ACT_MOVE` | `CameraMoveWatchPosition(proc, 起点)`、`EndLimitView()`、`Proc_Break()` | 进 `BeginMove` |
| `ACT_CANCEL` | `EndAllMus` → 清 `HIDDEN` → 蓝色阵营：相机+光标回起点 → `EndLimitView` → `RefreshEntityMaps/RenderMap/RefreshUnitSprites` → SE 6B | `Goto(IDLE)` |
| `ACT_INFOSCREEN` | `uid = gMapUnit[cursor]`；光标在起点则用 `gActiveUnit->id`；`uid==0` 直接 break；`EndAllMus`、`SetStatScreenExcludedUnitFlags(...)`、`StartModernStatScreen(GetUnit(uid), proc)` | `Goto(6)` |
| `ACT_RESET_CURSOR` | 相机+光标回起点、SE 6B | 留在本状态 |
| `ACT_EVENT` | 空实现（`// StartAvailableMoveSelectConfirmEvent();`） | — |
| `ACT_SWAP_RANGES` | `swap_action_range_count++`、`EndLimitView()` | `Goto(SEE_RANGE)` |

`switch` 之后：受控单位 → `RefreshMovePath()` 重画路径；最后
`PutMapCursor(..., MAP_CURSOR_REGULAR)`。

### 5.3 走路动画

- `PlayerPhase_BeginMove()`：`GenMoveScriptFromMovePath()`（路径 → `MOVE_CMD_*` 序列）→
  `ApplyWorkingMovScriptToAction(gActiveUnit->x, gActiveUnit->y)`（应用到 `gAction`）→
  `SetAutoMuMoveScript(gWorkingMoveScr)`。
- `PlayerPhase_WaitForMove()`：`!MuExistsActive()` 才 `Proc_Break()`。
- 走路被打断（例如单位死亡）时 `MuExistsActive` 也会变假，因此这里不区分原因。

---

## 6. ACTION_SELECT 与 ACTION

### 6.1 `PlayerPhase_BeginActionSelect()`

1. `gActiveUnit->x/y = gAction.x_move/y_move` + `UnitSyncMovement()`：先逻辑到位；
2. **首次行动**（未行动 + `gAction.id == ACTION_NONE` + `no partial actions`）→
   `gAction.move_count = gMapMovement[y][x]`（记录实际走了几格）；
3. `ResetTextFont()`；
4. 教学章有 action-select 事件：`Proc_SetRepeatFunc(proc, func_fe6_0801BAB4)` 并返回 ——
   下一帧由它开菜单（`ACTION_TRAPPED` 时不弹菜单，直接 `Proc_Break`）；
5. 否则 `StartCenteredMenu(&MenuInfo_UnitAction, ...)` → `Proc_Break()`。

菜单等待机制：`StartCenteredMenu → StartAdjustedMenu → StartLockingMenuExt`，
`parent == NULL` 时 `LockGame()`（`gBmSt.lock++`）→ tree 2 冻结 → 菜单关掉才解冻。
菜单项（`menu/unitmenu.c`）选中时只做「写 `gAction.id`」+ 关菜单。

### 6.2 `PlayerPhase_BeginAction()`：动作前分类

```c
camret = CameraMoveWatchPosition(proc, 发起者坐标);
camret ^= 1;                 // 相机刚好启动的那一帧返回 FALSE（本帧不再往下走）

switch (gAction.id) {
case ACTION_NONE:            // 菜单按 B 取消
	if (gBmSt.partial_actions_taken != 0) { gAction.id = ACTION_1C; break; }
	PlayerPhase_CancelAction(proc);          // 回 MOVE
	return TRUE;

case ACTION_TRADED:          // 交换（trademenu 写完）
	gBmSt.partial_actions_taken |= PARTIAL_ACTION_TRADED;
	PlayerPhase_ContinueAction(proc);        // 回 ACTION_SELECT
	return TRUE;

case ACTION_TRADED_SUPPLY:   // 从运输队拿过东西
	gBmSt.partial_actions_taken |= PARTIAL_ACTION_SUPPLY;
	PlayerPhase_ContinueAction(proc);
	return TRUE;

case ACTION_TRADED_NOCHANGES: // 交易界面什么也没改：不算部分行动
	PlayerPhase_ContinueAction(proc);
	return TRUE;

case ACTION_GIVE:            // 交人 / 接人
case ACTION_TAKE:
	gBmSt.partial_actions_taken |= PARTIAL_ACTION_RESCUE_TRANSFER;
	PlayerPhase_ContinueAction(proc);
	return TRUE;
}

if (gAction.id != ACTION_WAIT && !gBmSt.just_resumed)
	gAction.suspend_point = SUSPEND_POINT_DURING_ACTION;
return camret;
```

辅助函数：

- `PlayerPhase_CancelAction()`：坐标回 `gActiveUnitMoveOrigin`、`UnitSyncMovement`、
  清 `HIDDEN`、刷新地图/精灵，按是否行动过选 `UnitBeginAction` / `UnitBeginReMoveAction`，
  `HideUnitSprite` + `EndAllMus` + `StartMu`，`Goto(MOVE)`。
- `PlayerPhase_ContinueAction()`：`gAction.id = ACTION_NONE` + `Goto(ACTION_SELECT)`。

### 6.3 `DoAction`：动作表

`action/action.c` 的 `UnitActionTable[ACTION_AMT]`：

| `gAction.id` | 处理 | 典型等待方式 |
|---|---|---|
| `ACTION_WAIT` / `ACTION_TRAPPED` | 置 `HAD_ACTION`，立即返回 | 无 |
| `ACTION_COMBAT` | `DoCombatAction`（战斗预览/动画/结算） | 起加锁子 proc |
| `ACTION_STAFF` / `ACTION_USEITEM` / `ACTION_DOOR` / `ACTION_CHEST` | 道具/杖流程（`item-sys`） | 子 proc / 加锁 |
| `ACTION_RESCUE` / `ACTION_DROP` | 救出/放下 | 子 proc |
| `ACTION_VISIT` / `ACTION_SEIZE` | 访问/制压 | 事件（加锁） |
| `ACTION_REFRESH` | 再动（跳舞/奏乐） | 演出 |
| `ACTION_TALK` / `ACTION_SUPPORT` | 对话/支援 | 事件/对话 |
| `ACTION_STEAL` | 偷窃 | 子 proc |
| `ACTION_ARENA` | 斗技场 | 子 proc |
| `ACTION_SKILL` | `ActionExecSkill`（主动技能） | 技能系统 |

`ACTION_NONE`（0）不在表里 → `DoAction` 返回 true，什么都不做（正常流程里不会走到）。

### 6.4 动作后续

| 步骤 | 函数 | 关键行为 |
|---|---|---|
| 踩踏陷阱 | `DoHandleStepTraps`（`trap.c`） | HP > 0 时扫陷阱表，处理火/桩/毒气等；可能起演出 |
| 后处理钩子 | `CallPostActionHook`（`post-action.c`） | `SpawnHookProc(gPostActionFuncs, proc)`（加锁）顺序执行：`AlertStance`、`HealAfterAction`、`HealAfterActionTarget`、`Mp`、`MpTarget`、`CombatArtDebuff`，最后 `ResetSkillList` |
| move 事件 | `StartAvailableMoveEvents` | `CheckAvailableMoveEvent()` 命中 `event_list_move` → `StartAvailableMoveEvent()` 并返回 FALSE（本帧收工） |
| 相机归位 | `PlayerPhase_WatchActiveUnit` | `!CameraMoveWatchPosition(proc, 单位坐标)`；相机刚启动时返回 FALSE |
| 收尾 | `PlayerPhase_FinishAction` | 见 §6.5 |

**这三个 `PROC_CALL_2` 的 FALSE 只停一帧**；真正的等待靠各自的锁。

### 6.5 `PlayerPhase_FinishAction()`

```
if (gPlaySt.vision != 0) {          // 有视野/雾
	RenderMapForFade();
	func_fe6_08017EDC(x_move, y_move);
	RefreshEntityMaps(); RenderMap();
	StartMapFade(FALSE);            // 地图图层 16 帧混合淡变
	RefreshUnitSprites();
} else {
	func_fe6_08017EDC(x_move, y_move);
	RefreshEntityMaps(); RenderMap();
}
SetMapCursorPosition(单位坐标);
gPlaySt.x_cursor/y_cursor = gBmSt.cursor;

if (PlayerPhase_AttemptReMove(proc)) { HideUnitSprite(); return; }
if (CheckAvailableVictoryEvent()) {
	EndAllMus(); RefreshEntityMaps(); RenderMap(); RefreshUnitSprites();
	StartAvailableVictoryEvent();
	Proc_Goto(8);
	return;
}
EndAllMus();
```

`func_fe6_08017EDC()`（`Core/UnitHooks` 的 `unit.c`）是「真正落地」：
写 `gActiveUnit->x/y`、置 `TURN_ENDED`、`PidStatsAddMove(move_count)`、HP 非 0 时清
`HIDDEN`、`UnitSyncMovement`。

### 6.6 再移动（re-move / canto）

`PlayerPhase_AttemptReMove()`：

```c
if (!(UNIT_ATTRIBUTES(gActiveUnit) & UNIT_ATTR_RE_MOVE)) return FALSE;
if (flags & (HAD_ACTION | DEAD))            return FALSE;
if (gAction.id == ACTION_COMBAT || ACTION_STAFF) return FALSE;
if (UNIT_MOV(gActiveUnit) <= gAction.move_count) return FALSE;   // 没走过剩余移动力
if (!CanActiveUnitStillMove())              return FALSE;
MapFill(gMapRange, 0);
UnitBeginReMoveAction(gActiveUnit);
flags |= HAD_ACTION; flags &= ~TURN_ENDED;
Proc_Goto(gPlaySt.vision ? MAPFADE_MOVE : MOVE);
```

- 此时 `func_fe6_08017EDC` 已经把单位落到终点，`UnitBeginReMoveAction` 会把**落点**格从
  `gMapUnit` 摘掉并置 `HIDDEN`，再移动路径从落点开始。
- 再移动不重启 Mu；进 MOVE 后由 `BeginMoveSelect` 重新 `StartMu`。
- 改判断条件（例如禁止某些职业再移动）就改这里；`UNIT_ATTR_RE_MOVE` 是职业数据位。

---

## 7. 动作（`ACTION_*`）全表

`include/action.h`，数值按原 ROM：

| 值 | 名称 | 含义 | 本模块相关行为 |
|---|---|---|---|
| 0 | `ACTION_NONE` | 未选 | `BeginAction` 里视为取消 / 强制等待 |
| 1 | `ACTION_WAIT` | 待机 | 置 `HAD_ACTION` |
| 2 | `ACTION_COMBAT` | 战斗 | 战斗流程 |
| 3 | `ACTION_STAFF` | 杖 | 道具流程 |
| 4 | `ACTION_REFRESH` | 再动 | 演出 |
| 6 | `ACTION_STEAL` | 偷窃 | |
| 7 | `ACTION_RESCUE` | 救出 | |
| 8 | `ACTION_DROP` | 放下 | |
| 9 | `ACTION_TAKE` | 接人 | 部分行动 |
| 0x0A | `ACTION_GIVE` | 交人 | 部分行动 |
| 0x0C | `ACTION_TALK` | 对话 | 事件 |
| 0x0D | `ACTION_SUPPORT` | 支援 | |
| 0x0E | `ACTION_VISIT` | 访问 | 事件 |
| 0x0F | `ACTION_SEIZE` | 制压 | 胜利/下一章 |
| 0x10 | `ACTION_DOOR` | 开门 | |
| 0x12 | `ACTION_CHEST` | 宝箱 | |
| 0x14 | `ACTION_SHOPPED` | 商店完成 | |
| 0x16 | `ACTION_ARENA` | 斗技场 | |
| 0x17 | `ACTION_USEITEM` | 用道具 | |
| 0x18 | `ACTION_TRADED` | 交易完成 | 部分行动 |
| 0x19 | `ACTION_TRADED_SUPPLY` | 运输队取物 | 部分行动 |
| 0x1A | `ACTION_TRADED_NOCHANGES` | 交易无变化 | 不算部分行动 |
| 0x1B | `ACTION_TRAPPED` | 被困（陷阱） | 不弹动作菜单 |
| 0x1C | `ACTION_1C` | 强制等待（`BeginAction` 里由 `ACTION_NONE` + 部分行动产生） | 跳过动作菜单的「假动作」 |
| 0x1D | `ACTION_SKILL` | 主动技能 | 技能系统 |
| — | `ACTION_AMT` | 表长 | |

> FE8U 用 `UNIT_ACTION_*`，编号从 `WAIT=1` 到 `EXIT_BALLISTA=0x22`，与上表**不同号**
> （例如 FE8U 的 `TRAPPED=0x1E`、`TRADED=0x1B`）。跨版本搬代码必须重新映射。

---

## 8. 范围显示（LimitView）

### 8.1 谁决定显示什么：`DisplayUnitActionRange()`

```
int flags = LIMITVIEW_MMAP_BLUE;
MapFlood_UpTo(gActiveUnit, UNIT_MOV - gAction.move_count);   // 蓝色移动范围

if (!(gActiveUnit->flags & UNIT_FLAG_HAD_ACTION)) {
	switch (GetUnitUseBits(gActiveUnit)) {
	case 0:                       // 无武器无杖：只显示移动范围
		MapFill(gMapRange, 0);
		break;
	case WEAPON | STAFF:          // 双用：按 swap_action_range_count 换
		if (gBmSt.swap_action_range_count & 1) {
			BuildUnitCompleteStaffRange();  flags = RMAP_GREEN|MMAP_BLUE;
		} else {
			BuildUnitCompleteAttackRangeExt(unit, GetUnitCombatArtReach(unit)); // 含战技射程
			flags = RMAP_RED|MMAP_BLUE;
		}
		break;
	case STAFF:  BuildUnitCompleteStaffRange(); flags = RMAP_GREEN|MMAP_BLUE; break;
	case WEAPON: BuildUnitCompleteAttackRangeExt(unit, GetUnitCombatArtReach(unit));
	             flags = RMAP_RED|MMAP_BLUE; break;
	}
}
StartLimitView(flags);
```

- `GetUnitUseBits` 决定「武器/杖/双用/无」；
- 战技射程用 `GetUnitCombatArtReach()` 预判（注释说明：范围预览是威胁显示，必须包含
  战技可能带来的射程）；
- `MapFlood_UpTo` 的步数是「移动力 - 已走格数」，所以再移动后范围会变小。

### 8.2 标志位（`include/playerphase.h`）

| 位 | 名称 | 含义 |
|---|---|---|
| 1<<0 | `LIMITVIEW_MMAP_BLUE` | 移动范围（蓝），也决定 Deinit 时是否清 BG2 |
| 1<<1 | `LIMITVIEW_RMAP_RED` | 攻击范围（红） |
| 1<<2 | `LIMITVIEW_RMAP_GREEN` | 杖范围（绿） |
| 1<<4 | `LIMITVIEW_RMAP_BLUE` | 攻击范围（蓝，`/* CHAX */` 扩展） |
| 1<<5 | `LIMITVIEW_MMAP_RED` | 移动范围（红，扩展） |
| 1<<6 | `LIMITVIEW_MMAP_GREEN` | 移动范围（绿，扩展） |

MMAP = 移动范围（BG2 上的格子图块），RMAP = 攻击/杖范围（另一层调色板）。

### 8.3 三个 proc

| proc | 职责 |
|---|---|
| `ProcScr_LimitView` | 生命周期：`ONEND(LimitView_Deinit)` + `START_CHILD(ProcScr_OpenLimitView)` + `CALL(LimitView_Init)` + `REPEAT(LimitView_Loop)` |
| `ProcScr_OpenLimitView` | 8 帧内把 `gOpenLimitViewImgLut[]` 的图块逐帧搬进 `BGCHR_LIMITVIEW`（「格子一个个亮起」） |
| `LimitView_Loop`（`limit-view/limit-view.c`） | 每帧按 `unk4A` 的 flags 给移动范围（调色板 `BGPAL_LIMITVIEW`）和攻击范围（`BGPAL_LIMITVIEW+1`）的调色板做流动动画，相位 `GetGameTime()/2 & 0x1F` |

### 8.4 初始化 / 反初始化

- `LimitView_Init()`：`SetWinEnable(0,0,0)`、置 `BM_FLAG_LIMITVIEW`、`RenderMap()`、
  15×10 格 `PutLimitViewSquare()` 写 BG2、按章节选混合系数
  （8/8X/14X/16/20X_I/24/FINAL 用 `SetBlendAlpha(12,7)`，其余 `(10,6)`）、
  设混合目标、`InitBmBgLayers()`。
- `LimitView_Deinit()`：`unk4A & LIMITVIEW_MMAP_BLUE` 时清 BG2；
  `SetBlendConfig(0,0,0,0)`；清 `BM_FLAG_LIMITCURSOR | BM_FLAG_LIMITVIEW`；`InitBmBgLayers()`。
- `StartLimitView(flags)`：已有 `ProcScr_LimitView` → 就地 `LimitView_Init` +
  `OpenLimitView_Init`（范围切换不重建）；否则 tree 4 新起一个，`flags` 存 `proc->unk4A`。
- `EndLimitView()` = `Proc_EndEach(ProcScr_LimitView)`，**幂等**（没有就什么也不做），
  所以取消/换范围路径里可以多调。

### 8.5 外部用法

`Core/CombatArt/combat-art-menu.c` 与 `Core/GaidenMagic/gaiden-magic-menu.c` 用
`StartLimitView(LIMITVIEW_MMAP_BLUE | LIMITVIEW_RMAP_RED)` / `EndLimitView()` 在菜单里预览射程。
改 flags 的语义时要同时看这两个调用点。

---

## 9. 状态画面往返（两条路径）

| 路径 | 进入 | 返回处理 | 差异 |
|---|---|---|---|
| IDLE → R | `StartModernStatScreen(unit, proc)` | `Goto(5)` → `PlayerPhase_0801BD08`（`InitBmDisplay` + `SetBlendNone`）+ `START_CHILD_LOCKING(ProcScr_ReturnFromStatScreen)`（相机看向刚看过的单位，1 帧）→ IDLE | 从「空闲」进，回来后整屏重画 |
| MOVE → R（ACT_INFOSCREEN） | 同上，`Goto(6)` | `PlayerPhase_0801BC84`：临时把单位放回 `gMapUnit` 并清 `HIDDEN` → `InitBmDisplay` → 再摘掉 → 按分类决定 `HideUnitSprite`（回 MOVE）或 `Goto(SEE_RANGE)` | 从「移动选择」进，回来后保持移动选择状态 |

两条路径都依赖「状态画面是 `SpawnProcLocking(..., 玩家阶段 proc)`」：`Proc_Goto` 在屏幕
关掉后才生效。

`prepphase.c` 也复用 `PlayerPhase_0801BC84`（prep 里开完状态画面回地图）。

---

## 10. 外部接口一览

| 方向 | 位置 | 说明 |
|---|---|---|
| 启动 | `bm.c` 的 `BmMain_StartPhase` | 蓝方 `SpawnProcLocking(ProcScr_PlayerPhase, ...)` |
| 启动 | `bm.c` 的 `BmMain_ResumePlayerPhase` | 读档/竞技场返回 → `Goto(L_PLAYERPHASE_ACTION)` |
| 强杀 | `menu/mapmenu.c` 的 `MapMenu_End_Select` | 「回合结束」→ `Proc_EndEach(ProcScr_PlayerPhase)` |
| 跳转 | `menu/mapmenu.c` | 「单位」等命令用 `Proc_Goto(proc, L_PLAYERPHASE_XXX)`，目标可能是本 proc 或 prep 的 proc |
| 复用 | `prepscreen/prepphase.c` | 用 `PlayerPhase_BeginSeeActionRange`、`PlayerPhase_MoveSelectLoop`、`PlayerPhase_0801BC84`，标签同号 |
| 写 `gAction.id` | `menu/unitmenu.c`、`menu/mapmenu.c`、`menu/shop.c`、`menu/trademenu.c`、`item-sys/itemuse.c`、`arena/arena_ui.c` | 动作来源 |
| 画范围 | `Core/CombatArt/*`、`Core/GaidenMagic/*` | `StartLimitView` / `EndLimitView` |
| 状态画面 | `Core/Statscreen/modern-screen` | `StartModernStatScreen(unit, proc)`（加锁） |
| 事件 | `event/eventinfo.c` | `StartAvailable*` 系列；胜利/回合/移动事件 |

---

## 11. 扩展指南

### 11.1 加一个按键分支（IDLE）

1. 在 `PlayerPhase_IdleLoop` 的分派链里选优先级位置（越靠前优先级越高）；
2. 若需要在「跨格途中」屏蔽，确认 `HandlePlayerMapCursor` 的屏蔽列表包含你的键；
3. 需要停在 IDLE：`Proc_Goto(proc, L_PLAYERPHASE_IDLE)` + `return`；
   需要进入下一状态：`Proc_Break(proc)`（清 repeat，让脚本 fallthrough 到 MOVE）；
4. 如果开了菜单，确认菜单是 `LockGame()` 型（`StartMenu`/`StartAdjustedMenu`），
   否则本 proc 不会被冻结。

### 11.2 加一个 `act`（移动选择）

1. 在 `PlayerPhase_MoveSelectLoop` 的局部 enum 里加值；
2. 在「先算 act」段落里加触发条件（注意 A/B/R/L 的覆盖顺序）；
3. 在 `switch` 里加效果；决定「留在本状态 / `Proc_Break` / `Proc_Goto(某标签)`」；
4. 若新增标签，注意 prep phase 共用 0..11（§2），从 `0x32` 之后取号。

### 11.3 加一个动作类型（动作菜单）

1. `include/action.h` 加 `ACTION_*`（数值避开已用的）；
2. `menu/unitmenu.c` 的菜单项写 `gAction.id`；
3. `action/action.c` 的 `UnitActionTable` 加处理函数（注意返回 bool 与「是否加锁」）；
4. 若是「部分行动」类（不消耗行动），照 `ACTION_TRADED` 的样子在
   `PlayerPhase_BeginAction` 里加 case：置 `partial_actions_taken` 位 + `ContinueAction`；
5. 若是「假动作/强制等待」类，参考 `ACTION_1C`。

### 11.4 改范围显示

- 颜色/范围种类：改 `DisplayUnitActionRange` 的 flags 组合；
- 动画/调色板：`limit-view.c` 的 `LimitView_Loop`；
- 打开动画：`OpenLimitView_Init/Loop`（帧数 8）；
- 章节级混合差异：`LimitView_Init` 的 `switch (gPlaySt.chapter)`；
- 注意 `LIMITVIEW_MMAP_BLUE` 同时是「清 BG2」的判据，不要随便去掉。

### 11.5 改再移动

- 判定：`PlayerPhase_AttemptReMove`；
- 职业位：`UNIT_ATTR_RE_MOVE`（数据表，不在本文件）；
- 中断点/雾：`Proc_Goto` 的目标标签；
- 想加「再移动也消耗行动」之类的规则，注意 `HAD_ACTION`/`TURN_ENDED` 的置位位置
  （现在是 `func_fe6_08017EDC` 置 `TURN_ENDED`，AttemptReMove 置 `HAD_ACTION`）。

---

## 12. 已知缺口与坑

| 项 | 现状 | 影响 / 改法 |
|---|---|---|
| `WriteSuspendSave()` | `PlayerPhase_Suspend` 与 `BeginAction` 里**被注释** | 中断存档不写；要恢复就取消注释并确认存档布局 |
| `CheckAvailableMoveSelectConfirmEvent()` | 恒 `FALSE` | `ACT_EVENT` 是死分支；移动确认事件（教程）走不到 |
| `ACT_EVENT` 分支 | 空实现 | 同上 |
| `PLAYER_SELECT_4` | 两个 switch 都没 case | prep phase 的分类，地图阶段不该出现 |
| `_10` 标签 | 无 `Goto(10)` 入口，仅 fallthrough | 加单位一览等入口时可复用 |
| 教程 move-select 钩子 | `StartAvailableMoveSelectEvent()` 只调教程函数并恒返回 FALSE | 想加「移动前事件」可在这里接 |
| `NewPlayRankTrail` | 空函数 | 试炼结算 |
| 状态画面 | 使用本仓库的现代版（`StartModernStatScreen`），不是原版 `StartStatScreen` | 改状态画面与 `Goto(5/6)` 的配合时注意 |

**隐性约定（改代码前必读）**：

1. `gMapUnit` 与 `UNIT_FLAG_HIDDEN` 必须成对维护：`UnitBeginAction` 摘、`func_fe6_08017EDC`
   落、`PlayerPhase_0801BC84` 用「放回 → 重画 → 再摘掉」的假动作重画地图。
2. 菜单/状态画面/战斗/相机/事件都用锁；**不要**在回调里自己轮询这些 proc。
3. 同一帧内多个 act 可能被覆盖（A → B/R/L 的顺序），加输入时想清楚优先级。
4. prep phase 与本模块共用标签号：**加状态先看 `prepphase.c`**。
5. `MoveSelectLoop` 同时服务 MOVE 与 SEE_RANGE；改它要确认「不受控单位」分支仍成立。

---

## 13. 排错手册

| 症状 | 优先检查 |
|---|---|
| 地图上按 A 没反应 | 光标精灵是否未对齐 16 像素（按键被屏蔽）；`GetPlayerSelectKind` 返回什么；单位是否 `HIDDEN` |
| A 能选中但走不了 | `CanSelectMoveTo`（目标格是否有单位/超出移动图）；`InitMovePath` 是否被调用 |
| 走路卡住 | `MuExistsActive()` 是否一直为真（Mu 未结束）；`gWorkingMoveScr` 是否有效 |
| 动作菜单不弹 | `gBmSt.lock` 是否已 > 0（有别的菜单没关）；教学 action-select 事件是否挂住；`ACTION_TRAPPED` |
| 选完动作没执行 | `gAction.id` 是否被菜单写入；`PlayerPhase_BeginAction` 是否把它改成 `ACTION_1C`/取消；相机是否还在移动 |
| 行动完单位还在原地 | `gAction.x_move/y_move` 是否正确；`func_fe6_08017EDC` 是否执行；`gPlaySt.vision` 分支 |
| 回合结束按钮无反应 | `MapMenu_End_Select` 的 proc 查找；本 proc 是否已被别的路径结束 |
| 再移动不触发 | `UNIT_ATTR_RE_MOVE`、`UNIT_MOV > move_count`、`CanActiveUnitStillMove`、是否战斗/杖 |
| 范围显示残留 | `EndLimitView` 是否成对调用（注意它是幂等的）；`LimitView_Deinit` 的 flags |
| 状态画面回来位置错 | `Goto(5/6)` 是否正确；`ProcScr_ReturnFromStatScreen` 的相机目标；`0801BC84` 的假动作 |

---

## 14. 与 FE8U 的差异摘要（`~/fireemblem8u/src/playerphase.c`）

| 主题 | FE6（本仓库） | FE8U |
|---|---|---|
| 标签 | 0 begin / 1 move / 2 action-select / 3 end / 4 mapfade / 5,6 statscreen / 7 action / 8 victory / 9 idle / 10 fallthrough / 11 see-range | 0 begin / 9 idle / 1 move / 2 apply+menu / 7 action / 4 mapfade / 5,6 statscreen / 8 end / 10 unit-list / 11 self-range / 12 danger-zone / 3 end |
| 阶段开始 | Suspend(不写盘) + 刷新 + 自动结束 + BGM | 额外 `StartPlayerPhaseStartTutorialEvent` + `WHILE(EventEngineExists)` |
| 动作菜单 | `StartCenteredMenu(&MenuInfo_UnitAction)` | `StartSemiCenteredOrphanMenu(&gUnitActionMenuDef)` |
| 地图菜单 | `StartAdjustedMenu(&MenuInfo_Map)` | `StartOrphanMenuAdjusted(&gMapMenuDef)` |
| 动作 id | `ACTION_*`（0x1B=TRAPPED，0x1C=强制等待） | `UNIT_ACTION_*`（0x1B=TRADED，0x1E=TRAPPED，0x1F=FORCE_WAIT） |
| 再移动 | `UNIT_ATTR_RE_MOVE` + `UnitBeginReMoveAction` | `CA_CANTO` + `UnitBeginCantoAction` + `US_CANTOING`，教程有 `PlayPhaseForceActiveUnitCanto` |
| 危险区 | 无 | `PlayerPhase_DisplayDangerZone` + label 12 + `LIMITVIEW_UNK` |
| 弩车 | `CanSelectMoveTo` 只查空格+移动图 | `CanMoveActiveUnitTo` 额外查弩车陷阱 |
| 范围位 | `LIMITVIEW_MMAP_*` / `RMAP_*`（含 CHAX 扩展） | `LIMITVIEW_BLUE/RED/GREEN/UNK` |
| 范围混合 | 按章节选 `(12,7)` / `(10,6)` | 固定 `(10,6)` |
| 事件钩子 | `StartAvailable*` + `event_list_move` | `RunTutorialEvent(TUTORIAL_EVT_TYPE_*)` + `specialEventsWhenUnitSelected/WhenDestSelected/AfterUnitMoved` + `CheckForWaitEvents` |
| 后处理 | `DoHandleStepTraps` + `CallPostActionHook`（Chax 技能）+ `StartAvailableMoveEvents` | `HandlePostActionTraps` + `RunPotentialWaitEvents`（无技能后处理） |
| 状态画面 | `StartModernStatScreen`（本仓库重写） | `StartStatScreen` + `SetStatScreenConfig` |
| 中断存档 | 注释 | 真写盘 |

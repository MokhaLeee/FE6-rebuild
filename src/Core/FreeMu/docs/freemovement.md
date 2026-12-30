# FreeMovement：地图自由移动（设计稿）

> **状态：A–E 阶段全部落地（含 E3 `TILE_COMMAND_INTERACT`），F 验收进行中。**
> 实现按模块拆在 `src/Core/FreeMu/`：`freemove.c`（proc 脚本与生命周期）、
> `freemove-unit.c`（操控单位 / 相机 / 隐藏 Mu）、`freemove-move.c`（逐格移动）、
> `freemove-interact.c`（交互层）、`freemove-ui.c`（菜单 / 状态画面 / 小地图）、
> `freemove-internal.h`（模块内私有契约）。进度见 [freemovement-plan.md](freemovement-plan.md)；下文早期草案里出现的
> `src/Common/gameflow/freemove.c` 均指这个模块目录。
>
> 本文只给方案、边界与改动点，不含代码改动。战斗场景往返（自由移动中触发一场
> 可操作战斗、打完回原图）与存档扩展的讨论记录见
> [freemovement-scene-return.md](freemovement-scene-return.md)。
> 参考实现：[MokhaLeee/FreeMovement](https://github.com/MokhaLeee/FreeMovement)
> （FE8U 的 `cFreeMU` 补丁，作者 Mokha，原型来自 Sme）。本文 §13 对它做批判性对照。
> 代码调研过程、跨模块隐性契约与「改这几块代码前先看什么」见
> [phase-internals.md](../../../Common/gameflow/docs/phase-internals.md)。
>
> 约定：用函数 / 结构 / 宏的名字定位，不写「文件:行号」。

---

## 0. 一页纸

先给结论：

1. **不要新建阵营，也不要在回合循环里加一个「FreeMovement phase」。**
   FE6 的 phase 是「阵营 + 回合」，硬编码在 `BmMain_ChangePhase` / `HandleChangePhase`
   里；而阵营值本身就是单位 id 的高位掩码（`FACTION_BLUE = 0x00`、`FACTION_GREEN = 0x40`、
   `FACTION_RED = 0x80`、`FACTION_PURPLE = 0xC0`）。再加一个值，会同时破坏 id 掩码、
   回合事件过滤、AI 派发、`CountFactionMoveableUnits` 和存档语义（详见 §2）。
2. **也不要把它塞进 `PlayerPhase_IdleLoop` 当子模式。**
   那会把「光标驱动 + 每回合一次行动」的整套契约变成条件分支：`HandlePlayerMapCursor`
   的像素级光标与按键屏蔽、`MoveSelectLoop` 的 `gMapMovement` 预算、`ACTION_*` 表、
   `PlayerPhase_HandleAutoEnd` 的自动结束、`FinishAction` 里的 `TURN_ENDED` 与
   `PidStatsAddMove`……playerphase.c 会变成两台状态机，而且标签号还要继续和
   prep phase 共享（详见 §3）。
3. **推荐：把自由移动做成「蓝方阶段的另一种实现」——一个新的、与 `ProcScr_PlayerPhase`
   平级的 proc `ProcScr_FreeMove`。** 在 `BmMain_StartPhase` 的 `FACTION_BLUE` 分支里
   按一个开关二选一。对 BmMain 来说它就是一个 phase body；对代码来说它独立、可单独调试。
   行走动画、相机、地图 UI、事件触发层全部复用现成积木——`ProcScr_PrepPhase` 正是这么
   复用的先例（见 §3.2）。
4. **交互全部走事件层，不新造脚本 VM。**
   站在 / 面向某个格按 A，先问「这个格有没有事件」（`GetAvailableTileEventCommand`），
   有就 `StartAvailableTileEvent` / `StartEventFromInfo`。事件 proc 在 `Event_OnInit`
   里自己 `LockGame()`，tree 2 自动冻结；事件结束 `UnlockGame()`，自由移动下一帧继续。
   箱子、村庄、商店、门、对话、给道具、切章全部是现有事件命令，C 侧只负责
   「决定跑哪个脚本」和「前置条件」。
5. **开关标志放在 `gPlaySt.flags`**：当前 `PLAY_FLAG_7` 没人用，改名为
   `PLAY_FLAG_FREEMOVE`。它随 `struct PlaySt` 一起进普通存档和中断存档，
   **不需要改存档布局**（见 §9.2）。
6. **不加 `SUSPEND_POINT_*`**：自由移动发生在蓝方阶段内部，中断点仍是
   `SUSPEND_POINT_PLAYER_PHASE`；读档后 `BmMain_StartPhase` 会按标志重新选中
   `ProcScr_FreeMove`。代价是「读档从当前格重新进入 idle」，这正好是想要的语义（见 §9.5）。
7. **不自动存档。** 参考实现每停几步就 `ClearActionAndSave`，是它操作卡顿的主因之一；
   本仓库的「中断」走 `suspend_ui.c` 的菜单，保留这条路径即可（见 §13.3）。
8. **不置 `UNIT_FLAG_HIDDEN`。** 待机时可见的是普通地图精灵，**只有走路期间**才
   `ShowMu` + `HideUnitSprite`，停步由 `FreeMove_EndWalk` 切回精灵；`gMapUnit` 始终
   指向本人，这样地图 UI、事件、AI 的查询都一致。注意 `RefreshUnitSprites` 会重建
   `map_sprite->config`：走路中刷新要重新隐藏精灵，落地刷新则正好让精灵可见
   （见 §6.4 与 §14）。

一句话：**自由移动 = 蓝方回合的另一种 phase body + 事件驱动的交互层。**

> **怎么读这篇文档：** 先读 §4–§9 定方案，再照 **附录 A（函数级规格）** 写代码、
> **附录 B（逐帧时序）** 对时序；附录 C–G 是查表（Mu 命令、交互数据模板、UI、
> 性能、边界场景），附录 H–I 是实施与验收。正文讲「为什么」，附录讲「具体怎么写」。

---

## 0.1 先记住五条「不这样写就会出事」

1. **交互用 `pressed`，移动用 `held`。** 用 `held` 判 A/B/L/START 会一帧触发一次。
2. **事件自己会 `LockGame`，起完事件直接 `return`**，不要在 tree 2 里轮询
   `IsEventRunning()`。
3. **`RefreshUnitSprites` 会覆盖精灵的隐藏位。** 走路中刷新要重新 `HideUnitSprite`，
   否则地图精灵和 `Mu` 叠影；**落地时的刷新是故意的**，让精灵回到新格可见。
4. **不要碰 `UNIT_FLAG_HIDDEN`**；每格提交时手动维护 `gMapUnit`。
5. **`StartModernStatScreen` 会 `EndAllMus` 并 `ShowUnitSprite`**；从状态画面回来
   必须重建隐藏 Mu、显示地图精灵、恢复地图 UI（见 §8.2 与附录 E）。

---

## 1. 问题拆成三个

| # | 问题 | 结论 | 章节 |
|---|---|---|---|
| 1 | 控制权归谁：新 phase、改 player phase，还是平级 proc | 平级 proc，蓝方 phase body 二选一 | §2–§4 |
| 2 | 怎么走：逐格移动、碰撞、动画、相机、视野 | 复用 `Mu`，一格一个 move script | §5–§6 |
| 3 | 怎么交互：数据驱动、事件执行、一次性语义 | 复用 `event_list_tile` / `_talk` / `_move`，必要时加 `TILE_COMMAND_INTERACT` | §7 |

这三个问题**可以分开做**：先让单位能走（问题 2），再让 A 键能触发已有的地形事件
（问题 3 的第一层），最后才谈新列表、菜单、提示 UI。§10 的 P0–P3 就是按这个顺序排的。

---

## 2. 为什么不是新 phase

### 2.1 「phase」在本仓库意味着什么

`bm.c` 的 `ProcScr_BmMain` 用脚本位置表示章节状态，`L_BMMAIN_DURINGPHASE` 里
`PROC_REPEAT(BmMain_StartPhase)`：

```c
void BmMain_StartPhase(ProcPtr proc)
{
	switch (gPlaySt.faction) {
	case FACTION_BLUE:
		SpawnProcLocking(ProcScr_PlayerPhase, proc);
		break;

	case FACTION_RED:
	case FACTION_GREEN:
		SpawnProcLocking(ProcScr_AiPhase, proc);
		break;
	}

	Proc_Break(proc);
}
```

阶段结束（子 proc 自然结束或被 `Proc_EndEach`）→ BmMain 解锁 → 继续执行
`ProcScr_AiPhase_Berserk`、`BmMain_UpdateTraps`，然后 `PROC_GOTO(L_BMMAIN_CHANGEPHASE)`。

`BmMain_ChangePhase` 里做三件事：清「本回合已结束」状态、`HandleChangePhase` 切阵营、
扫回合事件。`HandleChangePhase` 是硬编码的三段循环：

```
BLUE → RED → GREEN → BLUE（并在 GREEN → BLUE 时 turn++、DoTurnSupportExp）
```

**所谓 phase，在这个仓库里 = 一个阵营 + 一个 turn 计数 + 一棵挂在 BmMain 下的 proc。**

### 2.2 加第四个阵营会踩到什么

`faction.h` 的值不是枚举序号，而是单位 id 的高位：

```c
enum
{
	FACTION_BLUE   = 0x00,
	FACTION_RED    = 0x80,
	FACTION_GREEN  = 0x40,
	FACTION_PURPLE = 0xC0,
};
```

全场都在用这个编码：

| 位置 | 用法 | 加第五个值会怎样 |
|---|---|---|
| `AreUnitIdsSameFaction` / `AreUnitIdsAllied` | `uid & 0xC0` / `uid & 0x80` | 新值落不进掩码，永远被判成「同阵营」或「敌对」 |
| `gMapUnit` | 存单位 id，高位就是阵营 | 地图占用表、`GetPlayerSelectKind`、`TrySwitchViewedUnit` 的 `0xC0` 判断失效 |
| `CountFactionMoveableUnits` | `for (i = faction + 1; i < faction + 0x40; ++i)` | id 区间重叠 |
| `ClearActiveFactionTurnEndedState` | 同上 | 会清错人 |
| `EvtListCmd_Turn` | `gPlaySt.faction == faction` | 回合事件要重新定义「哪些阵营算敌方」 |
| `BmMain_StartPhase` / AI | 按 faction 派发 | 要么走 AI（自由移动没有 AI），要么再加分支 |
| `gPlaySt.faction` | 进存档 | 存档布局不变，但读档端所有 `switch` 都要认识新值 |

结论：**「新阵营」是最贵、回归面最大的做法，否决。**

### 2.3 加一个「阶段」但不加阵营呢

例如在 BmMain 里加一个 `L_BMMAIN_FREEMOVE`，每个章节进一次。这避免了 §2.2，
但引入了新的问题：

- 它和回合循环的关系没有定义：自由移动结束之后回哪个标签？回 `CHANGEPHASE` 会
  白送一个敌方回合；回 `DURINGPHASE` 会立刻再进蓝方。
- `L_BMMAIN_STARTPHASE` 的 `ProcScr_PhaseIntro`（阶段横幅）、状态治疗/中毒演出、
  `BMapMain_PrePhaseHook` 都是为「战斗阶段」写的，自由移动要么跳过它们，要么改它们。
- `ResumeChapterFromSuspend` 的 `switch` 只覆盖玩家阶段 / 动作执行 / 敌阶段 /
  狂暴 / 竞技场 / 换阶段这几条；新增一个 `SUSPEND_POINT_*` 就必须加 case，
  而这个 `switch` **没有 `default`**——漏改会让 BmMain 停在 `L_BMMAIN_INIT`，
  表现为重跑章节标题卡。

所以：**「新 phase 标签」也不推荐**，除非将来确实需要「不占回合的整段探索」，
那时再按 §4.6 的扩展方案单独设计。

---

## 3. 为什么也不推荐直接塞进 player phase

### 3.1 直接扩展 `PlayerPhase_IdleLoop` 的冲突清单

| player phase 的契约 | 具体位置 | 与自由移动的冲突 |
|---|---|---|
| 光标是第一公民 | `HandlePlayerMapCursor`：8 像素快速跨格、4 像素逐格、未对齐 16 像素时把 A/B/START/R/L 从 `gKeySt->pressed` 里抹掉 | 自由移动没有光标；这套「半格屏蔽」会把方向之外的所有按键吞掉 |
| 移动 = 选一个可达格 | `PlayerPhase_BeginMoveSelect`：`MapFlood_UpTo(UNIT_MOV - move_count)`、`InitMovePath`、`DisplayUnitActionRange`、`StartLimitView` | 自由移动没有移动力预算，也不该显示范围/路径 |
| 移动选择是 act 状态机 | `PlayerPhase_MoveSelectLoop` + 局部 enum（`ACT_MOVE`/`ACT_CANCEL`/`ACT_INFOSCREEN`/…） | 输入模型不同：这里的方向键移动光标，自由移动的方向键移动人 |
| 一次行动 = 一个 `ACTION_*` | `PlayerPhase_BeginActionSelect` → `MenuInfo_UnitAction` → `PlayerPhase_BeginAction` → `DoAction` | 自由移动没有「行动」概念，也不该每走一步弹菜单 |
| 落地=结束行动 | `func_fe6_08017EDC`：置 `UNIT_FLAG_TURN_ENDED`、`PidStatsAddMove` | 自由移动每走一格都落地，不能置 `TURN_ENDED` |
| 全员行动完自动结束 | `PlayerPhase_HandleAutoEnd`（`CountFactionMoveableUnits == 0` → `L_PLAYERPHASE_END`） | 自由移动永远不该被这条规则结束 |
| 再移动 | `PlayerPhase_AttemptReMove`（`UNIT_ATTR_RE_MOVE` + `move_count`） | 语义不适用 |
| 中断点 | `PlayerPhase_Suspend` 写 `SUSPEND_POINT_PLAYER_PHASE`；`BmMain_ResumePlayerPhase` 直接 `Goto(L_PLAYERPHASE_ACTION)` | 读档会把自由移动恢复成「动作执行中」 |
| 地图菜单 | `MenuInfo_Map` 的「終了」是 `MapMenu_End_Select` → `Proc_EndEach(ProcScr_PlayerPhase)` | 自由移动里「終了」应表示「离开探索」，不是「结束玩家阶段」；而且它杀的是 player phase，不是自由移动 proc |
| 标签号 | `0..11` 与 `ProcScr_PrepPhase` 共用（`L_PREPPHASE_BEGINMAP` 从 `0x32` 起） | 在 player phase 里加状态，等于给 prep phase 加风险 |

一句话：这些不是「加几个 `if`」的问题，而是两套互相矛盾的输入/生命周期模型共用同一张
脚本表。**能复用积木，但不要共用状态机。**

### 3.2 折中方案：复用整个 `ProcScr_PlayerPhase`，只加一个新标签

技术上可行，而且有先例：`ProcScr_PrepPhase` 就是另一个 proc 复用了
`L_PLAYERPHASE_BEGIN/IDLE/MOVE/ACTION_SELECT/5` 这批标签号，并直接调用
`PlayerPhase_BeginSeeActionRange` / `PlayerPhase_MoveSelectLoop` / `PlayerPhase_0801BC84`。
同理，可以：

```c
/* BmMain_StartPhase，蓝方分支 */
proc = SpawnProcLocking(ProcScr_PlayerPhase, proc);
if (gPlaySt.flags & PLAY_FLAG_FREEMOVE)
	Proc_Goto(proc, L_PLAYERPHASE_FREEMOVE);   /* 新标签，取 0x32 之后 */
```

然后在 `L_PLAYERPHASE_FREEMOVE` 里接一套自己的 loop。

优点：不新增 proc、树和锁的关系完全不变、`L_PLAYERPHASE_BEGIN` 的刷新代码白送。
缺点：

- `L_PLAYERPHASE_BEGIN` 里的 `PlayerPhase_HandleAutoEnd` 必须先跳过（要么加条件，
  要么在 `L_PLAYERPHASE_BEGIN` 之前就 `Goto`），否则「没人能行动」会直接结束阶段。
- `MOVE` / `ACTION_SELECT` / `ACTION` 三条路径对自由移动必须是不可达的；脚本是线性的，
  只能靠 `Goto` 维护这个不变量，读脚本的人很难一眼确认。
- `Proc_EndEach(ProcScr_PlayerPhase)`（地图菜单「終了」）会连自由移动一起杀掉——行为上
  也许正好，但语义上要写清楚。
- 想单独跑一个「只有自由移动」的测试场景时，仍然要先构造一个完整 player phase 上下文。

**裁决：可以作为 1 天原型的方案（B+），不作为长期形态。** 长期用 §4 的独立 proc。

### 3.3 参考实现的选择

FE8U 的参考实现也是「替换 phase body」而不是「新阵营」：它把
`NewPlayerPhaseEvaluationFunc` 补丁到 phase 评估点，flag 开着就
`ProcStartBlocking(FreeMovementControlProc, ParentProc)`，否则照常起 `gProc_PlayerPhase`。
这说明 §4 的方向和成熟实现是一致的（细节对照见 §13）。

---

## 4. 目标架构

### 4.1 总览

```
ProcScr_BmMain（tree 2，mark 2）
  L_BMMAIN_INIT         PrepPhase（有准备阶段时） + ChapterIntro（章节标题卡）
  L_BMMAIN_CHANGEPHASE  BmMain_ChangePhase → 蓝方 turn 1 的回合事件（章节开场事件在这里）
  L_BMMAIN_STARTPHASE   阶段横幅、状态/中毒/地形治疗演出、PrePhaseHook
  L_BMMAIN_DURINGPHASE  PROC_REPEAT(BmMain_StartPhase)
                          ├─ flag 关：ProcScr_PlayerPhase（现有）
                          └─ flag 开：ProcScr_FreeMove（新增，本文）
                        PROC_START_CHILD_LOCKING(ProcScr_AiPhase_Berserk)
                        PROC_CALL_2(BmMain_UpdateTraps)
                        PROC_GOTO(L_BMMAIN_CHANGEPHASE)
```

关键点：

- 自由移动**仍然**是「蓝方回合」。回合数、敌方回合、回合事件、AI、章节结束全部不变。
- 章节开场事件是 `event_list_turn` 里 `turn = 1, faction = FACTION_BLUE` 的条目
  （`EvtListTurn(flag, EventScr_..., 1, 0, FACTION_BLUE)`），它在
  `BmMain_ChangePhase` → `StartAvailableTurnEvents` 里跑，**早于**
  `L_BMMAIN_STARTPHASE` 与 `BmMain_StartPhase`。所以在开场事件里打开开关，正好能在
  第一次 `BmMain_StartPhase` 生效。这也是参考实现「在 beginning event 里
  `EnableFreeMovement`」在 FE6 的对应做法。
- 自由移动结束 = 蓝方阶段结束 → BmMain 继续走敌 AI / 陷阱 / 下一回合。

### 4.2 `BmMain_StartPhase` 的改动（唯一必须改的调度点）

```c
void BmMain_StartPhase(ProcPtr proc)
{
	switch (gPlaySt.faction) {
	case FACTION_BLUE:
		if (gPlaySt.flags & PLAY_FLAG_FREEMOVE)
			SpawnProcLocking(ProcScr_FreeMove, proc);
		else
			SpawnProcLocking(ProcScr_PlayerPhase, proc);
		break;

	case FACTION_RED:
	case FACTION_GREEN:
		SpawnProcLocking(ProcScr_AiPhase, proc);
		break;
	}

	Proc_Break(proc);
}
```

改动量：一个 `if/else`。**不要**在这里清 flag——flag 的生命周期由 §4.3 管，
否则「结束自由移动」和「进入下一阶段」会互相踩。

### 4.3 开关标志的生命周期

| 时机 | 谁 | 动作 |
|---|---|---|
| 章节开场事件（或任意事件） | 脚本 | `EvtFunc(FreeMove_EnableEvent)` → 置 `PLAY_FLAG_FREEMOVE` |
| 第一次蓝方 `BmMain_StartPhase` | 调度 | 读 flag，起 `ProcScr_FreeMove` |
| 自由移动正常退出（B / 菜单） | `FreeMove_Exit` | 清 flag、`EndMapUi`、结束 proc |
| 章节切换 | `StartChapter` | 防御性 `gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE` |
| 中断存档 | `WriteSuspandPlaterIdle` | 不需要动；flag 已随 `PlaySt` 落盘 |

为什么放 `gPlaySt.flags`：

- `struct PlaySt` 是 `gMsaChunk`（普通存档）与 `gMsuChunk`（中断存档）共用的第一个
  chunk（`ReadGameSavePlaySt` / `ReadSuspendSavePlaySt` 都按 offset 0 读），
  加一个 bit **不改任何 chunk 大小**。
- `PLAY_FLAG_7` 当前无人使用（`PLAY_FLAG_COMPLETE/HARD/TUTORIAL/PREP` 都在用）。
- 不要学参考实现把 flag 放在 iWRAM 的固定地址（`0x2028924`）——它自己在 Readme 里
  承认「这个标志没有存进存档，请自行用 ExpandedModularSave 保存」。我们不需要
  扩存档，白捡。

边界：

- `StartChapter` 清 flag 只影响「新章节」；`ResumeChapterFromSuspend` 不经过
  `StartChapter`，所以读中断存档时 flag 保留——这正是要的。
- `EvtSetMap`（`JumpToChapterDirectly`）不经过 `StartChapter`，flag 也保留；
  如果希望「换图后回到普通战斗」，在事件里显式 `FreeMove_Disable`。

### 4.4 退出路径

| 触发 | 行为 | 备注 |
|---|---|---|
| 玩家按 B（可配置） | `FreeMove_Exit`：清 flag、`EndMapUi`、`ShowUnitSprite`、`EndMu`、`Proc_End` | 等价于「结束蓝方阶段」，BmMain 进敌方阶段 |
| 菜单选「离开探索」 | 同上，可加确认框（`EvtTalk` 选项） | 推荐给「探索章」，避免误按 |
| 事件里 `EvtFunc(FreeMove_DisableEvent)` | 只清 flag，不结束 proc；下一次 `BmMain_StartPhase` 才生效 | 用于「探索结束 → 下一回合进战斗」 |
| 事件 `EvtNextChapter` / `EvtGameEnd` | 事件尾部 `Event_MaybeEndMapMain` → `EndMapMain` → 结束 BmMain（连带结束 FreeMove 子 proc） | 探索章的常见收尾 |
| 章节被外部强杀 | `EndMapMain` 的 `Proc_EndEachMarked(PROC_MARK_1)` 不命中我们（mark 2），但 BmMain 结束时 `ClearProc` 会递归结束子 proc | 见 §5.4 的锁契约 |

> **不能**用「按 B 直接 `Proc_EndEach(ProcScr_PlayerPhase)`」那套（`MapMenu_End_Select`），
> 因为自由移动不是 `ProcScr_PlayerPhase`。要么给自由移动自己的「结束」入口，要么
> 让菜单项调 `FreeMove_Exit`。

### 4.5 与「探索 → 战斗」的回合关系

自由移动是**蓝方阶段**，所以「结束自由移动」= 「结束蓝方阶段」，接下来必然是
敌方阶段（`ProcScr_AiPhase`），再下一回合才是普通 player phase。这带来两种用法：

1. **探索章**：地图上没有敌人，或敌人不行动；探索结束用事件 `EvtNextChapter` 收章。
   B 键可禁用（`FreeMove_Enable` 的参数），避免误触。
2. **探索 + 战斗同章**：开场事件开 flag → 蓝方 turn 1 是探索 → 事件 `FreeMove_Disable`
   + 结束探索 → 敌阶段 → turn 2 蓝方是普通 player phase。代价是中间白送一个敌方回合；
   如果敌方单位此时不该动，用 `EvtSetAi` 把他们的 AI 设成待机，或者干脆在探索结束时
   用 `EvtSetMap` 切到战斗地图。

**明确不支持**（本设计）：在同一蓝方阶段里「探索到一半直接切普通 player phase」。
原因见 §5.4：`BmMain_StartPhase` 已经 `Proc_Break`，子 proc 结束后 BmMain 不会重跑
`StartPhase`，而是在锁释放后继续执行 `AiPhase_Berserk` / `UpdateTraps` / `CHANGEPHASE`。
要做「同阶段切换」，得给 BmMain 加停放标签，属于 §4.6 的扩展，不在本期。

### 4.6 扩展（不做，只记录）

如果将来需要「不占回合的整段探索」（例如战后自由走动、城镇探索），做法是给 BmMain
加一个停放点：`L_BMMAIN_FREEMOVE_PARK`，用 `PROC_REPEAT(BmMain_WaitFreeMoveRequest)`
停住，由事件 `SpawnProcLocking(ProcScr_FreeMove, bmproc)` 进入、退出后 `Proc_Break`
回到停放点之前的流程。必须同时定义好：敌方 AI 是否暂停、陷阱是否计时、回合事件是否
继续、`EndMapMain` 是否还能结束章节。这些都没定义之前，不要先写代码。

---

## 5. `ProcScr_FreeMove`

### 5.1 标签表

建议把标签定义在 `include/freemove.h`，从 `0x40` 起取号，**不要**复用
`L_PLAYERPHASE_*`（避免和 prep phase 的共用号缠在一起）。

| 标签 | 值 | 进入 | 内容 | 退出 |
|---|---|---|---|---|
| `L_FREEMOVE_INIT` | 0x40 | proc 启动 / 读档恢复 | 初始化 gAction、选单位、刷地图、`EnsureMu`（建好即隐藏）、开地图 UI、定位相机 | fallthrough IDLE |
| `L_FREEMOVE_IDLE` | 0x41 | INIT、走完一格、交互返回、菜单返回 | `REPEAT(FreeMove_IdleLoop)`：方向→走；A→交互；L→菜单；R→状态；START→小地图；B→退出；SELECT→换人 | `Proc_Break` 进 WALK / `Goto` |
| `L_FREEMOVE_WALK` | 0x42 | IDLE 里确认方向 | `FreeMove_BeginStep` → `REPEAT(FreeMove_WaitStep)` → `CALL_2(FreeMove_CommitStep)` | fallthrough STEP_EVENT |
| `L_FREEMOVE_STEP_EVENT` | 0x43 | 走完一格（陷阱演出结束后也会落到这里） | `CALL_2(FreeMove_RunStepEvents)`（`event_list_move`） | Goto IDLE |
| `L_FREEMOVE_INTERACT` | 0x44 | IDLE 按 A | `CALL_2(FreeMove_StartInteract)`：`EndMapUi` → 起脚下事件（返回 FALSE 本帧停） | Goto IDLE |
| `L_FREEMOVE_STATUS` | 0x45 | IDLE 按 R | `FreeMove_OpenStatus` → `YIELD` → `FreeMove_AfterStatus` | Goto IDLE |
| `L_FREEMOVE_MENU` | 0x46 | IDLE 按 L | `FreeMove_OpenMenu` → `YIELD` → `FreeMove_AfterMenu` | Goto IDLE |
| `L_FREEMOVE_MINIMAP` | 0x47 | IDLE 按 START | `FreeMove_OpenMinimap` → `YIELD` → `FreeMove_AfterMinimap` | Goto IDLE |
| `L_FREEMOVE_EXIT` | 0x48 | B / 菜单 / 事件请求 | `FreeMove_Exit` | `PROC_END` |

> STATUS / MENU / MINIMAP 的 `Open*` 都会起一个自己 `LockGame` 的 proc；`SpawnProc`
> / `LockGame` 的锁从下一帧才挡住本 proc，所以脚本里 `Open*` 之后必须 `PROC_YIELD`
> 一帧，再把返回后的恢复逻辑放在 `After*`。

### 5.2 脚本骨架

```c
struct ProcScr CONST_DATA ProcScr_FreeMove[] = {
	PROC_19,
	PROC_MARK(PROC_MARK_2),
	PROC_ONEND(FreeMove_OnEnd),
	PROC_YIELD,

PROC_LABEL(L_FREEMOVE_INIT),
	PROC_CALL(FreeMove_Init),		/* 内建隐藏 Mu、显示地图精灵 */
	PROC_CALL(RefreshEntityMaps),
	PROC_CALL(RenderMap),
	PROC_CALL(RefreshUnitSprites),
	PROC_CALL(StartMapUi),
	PROC_YIELD,

	/* fallthrough */

PROC_LABEL(L_FREEMOVE_IDLE),
	PROC_REPEAT(FreeMove_IdleLoop),

	/* fallthrough：IdleLoop 用 Proc_Break 进 WALK */

PROC_LABEL(L_FREEMOVE_WALK),
	PROC_CALL(FreeMove_BeginStep),
	PROC_REPEAT(FreeMove_WaitStep),
	PROC_CALL_2(FreeMove_CommitStep),

	/* fallthrough：踩到陷阱时 CommitStep 返回 FALSE，演出结束后才继续 */

PROC_LABEL(L_FREEMOVE_STEP_EVENT),
	PROC_CALL_2(FreeMove_RunStepEvents),
	PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_STATUS),
	PROC_CALL(FreeMove_OpenStatus),
	PROC_YIELD,				/* 锁从下一帧才挡住本 proc */
	PROC_CALL(FreeMove_AfterStatus),
	PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_MENU),
	PROC_CALL(FreeMove_OpenMenu),
	PROC_YIELD,
	PROC_CALL(FreeMove_AfterMenu),
	PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_MINIMAP),
	PROC_CALL(FreeMove_OpenMinimap),
	PROC_YIELD,
	PROC_CALL(FreeMove_AfterMinimap),
	PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_EXIT),
	PROC_CALL(FreeMove_Exit),
	PROC_END,
};
```

说明：

- 标签顺序不能乱：`IDLE` 必须 fallthrough 到 `WALK`，`WALK` 必须 fallthrough 到
  `STEP_EVENT`。这样 `Proc_Break` 的语义就是「离开当前状态」，和 player phase 的
  `L_PLAYERPHASE_IDLE → MOVE` 是同一个写法。
- `L_FREEMOVE_STEP_EVENT` 用 `PROC_CALL_2(FreeMove_RunStepEvents)`：如果这一格触发了
  事件，返回 `FALSE` 让本帧到此为止（pc 已前进），下一帧（事件解锁后）继续
  `GOTO(IDLE)`；如果没有事件，返回 `TRUE` 继续。
- `PROC_MARK(PROC_MARK_2)` 与 player phase 一致。`EndMapMain` 只杀 `PROC_MARK_1`
  的「地图层」，而 `Proc_End(BmMain)` 会递归结束它的 `proc_prev` 链与 `proc_child`（`ClearProc`），
  所以自由移动 proc 不需要额外的 mark。
- `StartMapSongBgm` 在这里是多余的：进入蓝方阶段时 BmMain 已经起过章节 BGM。

### 5.3 状态转移表

| 从 | 触发 | 到 |
|---|---|---|
| INIT | 总是 | IDLE |
| IDLE | 按住方向且目标格可走 | WALK |
| IDLE | 按 A 且交互命中 | INTERACT →（事件锁定 → 解锁）→ IDLE |
| IDLE | 按 A 但无交互 | IDLE（SE） |
| IDLE | 按 L | MENU → IDLE |
| IDLE | 按 R | STATUS →（锁释放）→ IDLE |
| IDLE | 按 START | MINIMAP →（锁释放）→ IDLE |
| IDLE | 按 SELECT 且还有可切换单位 | IDLE（换人、相机跳过去） |
| IDLE | 按 B（且允许结束） | EXIT |
| WALK | `IsMuActive(mu)` 变假 | 提交 → STEP_EVENT |
| STEP_EVENT | 有落地事件 | 事件（锁定）→ IDLE |
| STEP_EVENT | 无事件 | IDLE |
| 任意 | 事件里 `EvtNextChapter` / `EvtGameEnd` | 章节结束，proc 被连带结束 |
| 任意 | 外部 `Proc_EndEach(ProcScr_FreeMove)` | EXIT 清理不保证执行，见 §5.4 |

### 5.4 锁契约

- `SpawnProcLocking(ProcScr_FreeMove, BmMain)` → 给 BmMain `proc_lock_cnt++`；
  proc 结束时自动 `--`。tree 2 因此在本 proc 存活期间不会继续跑 BmMain。
- 自由移动里起的事件（`StartEvent` / `StartAvailableTileEvent`）会让事件 proc 在
  `Event_OnInit` 里 `LockGame()`，于是**整棵 tree 2 冻结**——本 proc 自己也会被冻结。
  这是「等事件」的唯一机制，**不要在 proc 里轮询 `IsEventRunning()`**（它根本不会跑）。
- 商店等菜单自己 `LockGame()` / `UnlockGame()`，行为同上。
- 如果 proc 被外部 `Proc_End` 而不是走 `L_FREEMOVE_EXIT`，`FreeMove_Exit` 不会执行：
  flag 不会清、Mu 不会收、地图 UI 不会关。所以：
  - 正常路径一律 `Proc_Goto(L_FREEMOVE_EXIT)`；
  - `PROC_ONEND(FreeMove_OnEnd)` 里做「幂等的兜底清理」（清 flag、`EndAllMus`、
    确保 `ShowUnitSprite`），但不要依赖它做存档/流程决策。

---

## 6. 移动

### 6.1 输入

| 按键 | 来源 | 用途 |
|---|---|---|
| 十字键 | `gKeySt->held` | 持续行走：按住就一直走；方向优先级固定（例如 右 > 左 > 上 > 下），不要用 `repeated` |
| A | `gKeySt->pressed` | 交互（边沿触发一次） |
| B | `gKeySt->pressed` | 退出（可配置）；**绝不能用 held**，否则长按会连续触发 |
| L | `gKeySt->pressed` | 地图菜单 |
| R | `gKeySt->pressed` | 状态画面（可选；player phase 的 R 在 IDLE 上有效） |
| SELECT | `gKeySt->pressed` | 切换操控单位 |
| START | `gKeySt->pressed` | 小地图 / 或空 |

参考实现（§13）用 `heldKeys` 判 A/B/L/R/SELECT，导致「按住 A 会反复触发交互」。
本仓库的 `KeySt` 分得很清楚：

- `held`：当前按住；
- `pressed`：这一帧刚按下；
- `repeated`：长按自动重复（有 `repeat_delay` / `repeat_interval`）。

**移动用 `held`，一切「动作」用 `pressed`。**

### 6.2 单格可走判定

```c
static bool CanFreeMoveStep(struct Unit *unit, int x, int y)
{
	if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
		return FALSE;

	/* 目标格有单位（含自己以外的任何人） */
	if (gMapUnit[y][x] != 0)
		return FALSE;

	/*
	 * gMapHidden 在 FE6 表示「雾里的敌人」：踩上去在原版是
	 * MOVE_CMD_BUMP + ACTION_TRAPPED（见 MapMovementMarkFloodEdges）。
	 * 自由移动直接挡住即可，也可以演一个 BUMP。
	 */
	if (gMapHidden[y][x] != 0)
		return FALSE;

	/* mov_table[terrain] > 0：地形能不能进 */
	if (!CanUnitCrossTerrain(unit, gMapTerrain[y][x]))
		return FALSE;

	return TRUE;
}
```

要点：

- **不看 `UNIT_MOV`、不看 `gMapMovement`、不看 `gAction.move_count`。** 自由移动没有
  移动力预算；能不能进只看「地形 + 占位 + 雾」。
- **不查 `gMapOther`。** 那是范围显示/事件的暂存，自由移动不该占用它；如果同帧有事件
  正在用 `gMapOther` 做临时占位（`DisplayMovement` 会），因为事件把 tree 2 冻住了，
  我们的判定根本不会跑到。
- 陷阱（火/毒气/桩）不是「不可走」，而是「走上去触发」——留给 §6.4 的 `DoHandleStepTraps`。
- 弩车：它是一格**可站**的地形（`TERRAIN_BALLISTA` / `LONGBALLISTA` / `KILLERBALLISTA`），
  `InitMapTraps` 只给这格挂一个 `TRAP_BALLISTA` 记录剩余次数；自由移动默认允许站上去，
  但「站上弩车开炮」是另一套交互，第一版不做。可破坏墙（`TERRAIN_WALL_BREAKABLE`）
  是不可通行地形，`CanUnitCrossTerrain` 已经挡住，不需要额外判定。

### 6.3 单格执行：一个 move script

`Mu` 的 `RunMuMoveScript` 按命令逐条执行，遇 `MOVE_CMD_HALT` 就 `HaltMu`（state 变
`MU_STATE_INACTIVE`），遇 `MOVE_CMD_MOVE_*` 就设朝向并进入移动。于是「走一格」就是：

```c
/* 下标就是 FACING_LEFT/RIGHT/DOWN/UP */
static i8 CONST_DATA sDirectionDx[4] = { -1, +1,  0,  0 };
static i8 CONST_DATA sDirectionDy[4] = {  0,  0, +1, -1 };

static void FreeMove_StartStep(struct FreeMoveProc *proc, int dir)
{
	u8 scr[8];   /* SetMuMoveScript 会整段拷进 mu->config，栈上数组是安全的 */
	int n = 0;

	scr[n++] = MOVE_CMD_SET_SPEED;
	scr[n++] = CONFIG_FREEMOVE_WALK_SPEED_Q4;  /* Q4；0x20 = 2 px/帧，8 帧/格 */
	scr[n++] = MOVE_CMD_FACE_BASE + dir;   /* 先转向，再迈步 */
	scr[n++] = MOVE_CMD_MOVE_BASE + dir;
	scr[n++] = MOVE_CMD_HALT;
	scr[n++] = MOVE_CMD_END;

	proc->x_from = gActiveUnit->x;
	proc->y_from = gActiveUnit->y;
	proc->x_to = gActiveUnit->x + sDirectionDx[dir];
	proc->y_to = gActiveUnit->y + sDirectionDy[dir];
	proc->facing = dir;

	SetMuMoveScript(proc->mu, scr);
}
```

要点：

- `MOVE_CMD_SET_SPEED` 写的是 `mu->move_config`（Q4），`GetMuQ4MovementSpeed` 优先
  返回它。速度换算：每格需要累计 `16 << 4 = 256`，所以「每格帧数 ≈ 256 / speed」。
  `0x10` = 16 帧/格，`0x18` = 约 11 帧，`0x20` = 8 帧。**这就是参考实现
  `FreeMU_MovingSpeed` 的 FE6 等价物，不需要打补丁。** E4 起用
  `CONFIG_FREEMOVE_WALK_SPEED_Q4`（`include/configs/configs.h`，默认 `0x20`）。
- `SetMuMoveScript` 固定拷贝 `0x40` 字节。不要传 6 字节的栈数组（读越界），用
  `u8 scr[MOVE_SCRIPT_MAX_LENGTH]` 并把尾部填 `MOVE_CMD_END`（`0xFF`）——注意
  `0x00` 是 `MOVE_CMD_MOVE_LEFT`，尾部不清零一旦越过 `HALT` 就会继续走。
- `MOVE_CMD_FACE_*` 是「不移动只转向」，后面还能跟移动命令；如果不需要，可以省略。
- 不要用 `MovePath` / `InitMovePath` / `UpdateMovePath` / `GenMoveScriptFromMovePath`：
  那套是「光标选终点 + 移动力预算 + 路径图形」，和逐格自由移动是两种东西。

### 6.4 落地提交

每走完一格，把逻辑状态从「原地」推进到「新格」。核心是**手动维护 `gMapUnit`**，
而不是 `UNIT_FLAG_HIDDEN`：

```c
static bool FreeMove_CommitStep(struct FreeMoveProc *proc)
{
	struct FreeMoveProc *fm = proc;
	struct Unit *unit = fm->unit;
	int x = fm->x_to;
	int y = fm->y_to;

	/* 目标格可能在这几帧里被占：不再合法就放弃提交 */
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
	}

	if (gPlaySt.vision != 0) {
		RefreshEntityMaps();
		RenderMap();
	}

	/* 地图精灵落到新格；还在连续走就藏回去，让 Mu 接着走 */
	RefreshUnitSprites();

	if (fm->flags & FREEMOVE_FLAG_WALKING)
		HideUnitSprite(unit);

	/* 火/桩：命中时会 SpawnProcLocking 并返回 FALSE（PROC_CALL_2 停帧等演出） */
	gActiveUnit = unit;
	gAction.instigator = unit->id;

	return DoHandleStepTraps(proc);
}
```

> **待机/走路的精灵切换（2026-12-12 修订）**：待机显示普通地图精灵，只有走路时
> 显示 Mu。`BeginStep` 里 `ShowMu(mu)` + `HideUnitSprite(unit)` 并置
> `FREEMOVE_FLAG_WALKING`；`CommitStep` 末尾必须 `RefreshUnitSprites()` 让地图精灵
> 落到新格（重建会覆盖 `0x80` 隐藏位），若还在连续走就再 `HideUnitSprite` 把精灵藏
> 回去、继续露出 Mu；停步时由 `FreeMove_EndWalk` 统一 `HideMu` + `ShowUnitSprite`。
> 非雾章不需要 `RefreshEntityMaps` / `RenderMap`——那两步只有 `gPlaySt.vision != 0`
> 时才做。

> 屋顶/室内的好消息：全部 16 张移动表里 `TERRAIN_ROOF` 都是 `-1`，
> `CanUnitCrossTerrain` 一律返回假，所以**自由移动根本走不上屋顶格**，
> `UnitHideIfUnderRoof` / `UpdateRoofedUnits` 不需要在提交时调用。只有事件把单位
> 放到屋顶下（`UNIT_FLAG_UNDER_ROOF`）时才需要关心，见 §14。

为什么**不**用 `UNIT_FLAG_HIDDEN`：

1. `UNIT_FLAG_HIDDEN` 的契约是与 `gMapUnit` 成对（见 `playerphase.md` §12）：
   `UnitBeginAction` 摘人、`func_fe6_08017EDC` 落人、`PlayerPhase_0801BC84` 用
   「放回 → 重画 → 再摘掉」的假动作重画地图。自由移动没有「行动」这个生命周期，
   引入 HIDDEN 只会制造半吊子状态。
2. `RefreshUnitSprites` 对 HIDDEN 单位直接 `continue`；把 HIDDEN 一置，单位就从地图
   精灵层消失，而 `Mu` 又只在移动时存在——中间会出现「人不见了」。
3. 地图 UI 用 `gMapUnit[cursor]` 找单位（`UnitMapUi_Loop`）；HIDDEN + `gMapUnit = 0`
   会让面板空掉。

为什么 `RefreshUnitSprites` 和隐藏位要配合好：

`RefreshUnitSprites` 会 `unit->map_sprite = NULL` 然后重建，并把
`map_sprite->config = GetUnitSpriteInfo(...).size`——之前 `HideUnitSprite` 写的
`0x80` 位被覆盖。于是：

- **走路中**（`FREEMOVE_FLAG_WALKING`）刷新后要重新 `HideUnitSprite`，否则地图精灵
  会和 `Mu` 同时出现（叠影）；
- **落地停步**时刷新正好让地图精灵回到新格可见，由 `FreeMove_EndWalk` 收掉 Mu；如果
  刷新后马上又走下一格，就再藏回去。

`FreeMove_EndWalk` 是走/停切换的唯一收尾点：清 `WALKING`、`GetUnitMu`（防失效指针）
后 `HideMu`，最后 `ShowUnitSprite`。

`DoHandleStepTraps` 的前提（读 `trap.c` 确认）：

- 读 `gActiveUnit->x/y` 找陷阱；
- 演出里用 `gAction.instigator` 取「被踩的人」，用 `gAction.extra` 记伤害；
- 可能 `SpawnProcLocking(ProcScr_StepPikeTrap / ProcScr_StepFireTrap, proc)`。

所以调用前要保证 `gActiveUnit = unit`、`gAction.instigator = unit->id`。
如果不想在自由移动里触发踩踏陷阱，就不要调它——但那样「火/桩」会失效，需要在设计上
明确取舍。

### 6.5 连续走

IDLE 每帧检查 `held`；只要方向仍按着且目标格可走，就 `Proc_Break` 进 WALK。
WALK 等 `IsMuActive(mu)` 变假（一格走完），提交、回跑 IDLE，再判一次。
于是「按住方向」= 一格接一格地走。

**连续走期间的精灵**：待机策略要求普通地图精灵可见，所以走路期间用
`FREEMOVE_FLAG_WALKING` 表示「当前正在走」。`BeginStep` 置位并显示 Mu；`CommitStep`
落地后如果这个位还在，就 `RefreshUnitSprites` + `HideUnitSprite`（把精灵重建到新格
但先藏回去），让 Mu 不断档；只有 IDLE 里 `TryStep` 失败（松手/撞墙）或按动作键时
才调 `FreeMove_EndWalk`：清位、`HideMu`、`ShowUnitSprite`。这样连续走不闪精灵，
停步瞬间自然回到普通精灵。

节奏与手感：

- 每格之间会经过 1 帧左右（提交后 `GOTO(IDLE)`），`Mu` 短暂处于 `INACTIVE`——
  这一帧就是脚步动画的「落地帧」。连续走时地图精灵保持隐藏，画面不会闪。
  如果觉得顿，可以改成在 `STEP_EVENT` 里直接判下一个方向并 `Goto(WALK)`，
  省掉这一帧。
- 长按方向时不要用 `repeated` 去「跳格」，否则会跳帧/瞬移。
- 换方向：`Mu` 正在走一格时忽略新方向（`IsMuActive` 为真），走完再转向。
  参考实现为了「急转」去打了 6C 补丁（§13）；本仓库逐格脚本天然不需要。
- 斜向：`Mu` 只有四方向，不要支持八方向。
- 方向优先级固定（右 > 左 > 上 > 下）；按住两个方向时只看高优先级那个，它被挡住也
  不会自动换低优先级的方向。

### 6.6 与 player phase 移动的差异

| 维度 | `ProcScr_PlayerPhase` | `ProcScr_FreeMove` |
|---|---|---|
| 选择方式 | 光标选终点 | 方向键逐格 |
| 预算 | `UNIT_MOV - gAction.move_count`，`MapFlood_UpTo` | 无 |
| 路径图形 | `InitMovePath` / `RefreshMovePath` | 无 |
| 范围显示 | `DisplayUnitActionRange` + `LimitView` | 无（可选：只高亮交互格） |
| 走路 | `PlayerPhase_BeginMove` → `GenMoveScriptFromMovePath` → `SetAutoMuMoveScript` | 每格一个手写 move script |
| 落地 | `func_fe6_08017EDC`：置 `TURN_ENDED`、`PidStatsAddMove` | 手动维护坐标/`gMapUnit`，不置任何行动标志 |
| 结束 | 动作/再移动/自动结束 | B / 菜单 / 事件 |
| 相机 | `CameraMoveWatchPosition`（`CamMove` proc，锁定等待） | `Mu` 的 `cam_b` 直接跟随，不用 `CamMove` |

### 6.7 速度、动画、相机

- **速度**：`MOVE_CMD_SET_SPEED`，见 §6.3。用 `CONFIG_FREEMOVE_WALK_SPEED_Q4`
  （默认 `0x20` = 2 px/帧，与普通步兵步行一致）；不要直接改
  `gPlaySt.config_walk_speed`（那会影响普通阶段和事件）。
- **动画**：`Mu` 的地图精灵按 `sMuWalkSpeedLut` / `mu->move_config` 播放；`MOVE_CMD_HALT`
  会把 state 打成 `INACTIVE`，`Mu_OnLoop` 不再推进。注意 `SetMuFacing` →
  `SetSpriteAnimId` → `AnimRunFirstFrame` 会**重置动画到第一帧**，所以不能每格
  调 `SetMuDefaultFacing`/`EnsureMu`；只在 Mu 刚创建或丢失时做一次，连续走时让
  `sprite_anim` 的时钟自己跑。想要「跑步动画」连贯，可以在
  连续走时把每格的脚本改成 `{MOVE_CMD_SET_SPEED, s, MOVE_CMD_MOVE_*, }`（不带 HALT），
  但那样 `IsMuActive` 一直是 TRUE，需要自己数 `mu->move_clock_q4` 或另设状态。
  第一版建议就用 HALT + 每格一次，先保证正确。
- **相机**：`StartMu` 会把 `mu->cam_b = TRUE`，`Mu_OnStateMovement` 里
  `gBmSt.camera.x/y = GetCameraAdjustedX/Y(mu->x_q4>>4)`，即「单位保持在屏幕中央
  安全区，越界才滚」。这比 `CameraMoveWatchPosition` 更适合自由移动；
  代价是 `CamMove` proc 不存在，地图 UI 的 `FindProc(ProcScr_CamMove) == NULL`
  分支永远成立（这正好）。
- **初始化相机**：`FreeMove_Init` 里直接
  `gBmSt.camera.x = GetCameraCenteredX(unit->x * 16)`（clamp 到 `camera_max`），
  不要 `CameraMoveWatchPosition(proc, ...)`——它会 `SpawnProcLocking(ProcScr_CamMove)`
  锁住 proc，等相机动画，而 `Mu` 下一帧就会覆盖相机，白等。

---

## 7. 交互（核心）

### 7.1 交互源与优先级

按 A 时，依次问下面几张「表」，**第一个命中的胜出**（参考实现的 hook list 也是这个
语义：返回 TRUE 就短路）：

| 顺序 | 源 | 查询函数 | 覆盖 |
|---|---|---|---|
| 1 | 自己脚下 | `GetAvailableTileEventCommand(x, y)` | 村庄、制压、宝箱、武器店/道具店/秘密店（原版全部按「脚下」） |
| 2 | 相邻四格（门/吊桥） | 同上 | 门、吊桥（原版 `DoItemKeyAction` 查四邻） |
| 3 | 相邻单位 | `CheckAvailableTalkEvent(pid_a, pid_b)` | 对话、说得 |
| 4 | 自定义交互列表（新，可选） | `GetAvailableInteract...` | 地面道具、告示牌、机关 |
| 5 | 陷阱（可选） | `GetTrapAt(x, y)` | 参考实现用 trap id + ASMC 表 |

「脚下」vs「四邻」的细节：

- 原版里访问、宝箱、商店、制压都是**站在格上**触发（`DoVisitAction` 用
  `gActiveUnit->x/y` 调 `StartAvailableTileEvent`；商店的
  `UnitActionMenu_Armory_Available` 也查 `gActiveUnit` 脚下）；只有门/吊桥是
  `DoItemKeyAction` 查**四邻**。
- 自由移动：先查脚下（村庄/宝箱/商店/制压），再扫四邻找门/吊桥，最后查对话。
  不要一上来查四邻，否则站在两个门中间会不知道开哪个；四邻扫描按
  上、下、左、右的固定顺序。
- **不看朝向**（2026-12-12 用户决定）：待机显示普通 unit sprite 后没有可见朝向，
  也没有「原地转身」操作，门/吊桥一律按四邻判定。`fm->facing` 只作为内部状态
  （最近一次成功移动方向）保留，供 Bump 之类的可选演出使用。

### 7.2 执行模型：事件引擎自带锁

这是整个设计里最省事的一点：

```
FreeMove_IdleLoop
  └─ FreeMove_TryInteract
       ├─ GetAvailableTileEventCommand(x, y)   // 只读扫描
       └─ StartAvailableTileEvent(x, y)
            ├─ SearchAvailableEvent(&info)     // 线性扫描 event_list_tile
            ├─ StartEventFromInfo(&info)       // SetFlag + StartEvent
            │    └─ StartEvent
            │         └─ SpawnProc(ProcScr_Event, PROC_TREE_3)
            │              └─ Event_OnInit → LockGame()      // ← tree 2 全冻
            └─ return
```

- 事件在 tree 3，**不受 `gBmSt.lock` 影响**；tree 2（含自由移动）被 `LockGame` 冻住。
- 事件结束时 `Event_OnEnd` → `UnlockGame()`，自由移动下一帧从 `GOTO(IDLE)` 继续。
- 因此**不需要** `StartEventLocking(script, freeMoveProc)`：事件自己的 `LockGame`
  已经提供了同步；用 `StartEventLocking` 反而会让 proc 的 `proc_lock_cnt` 多一层，
  事件结束时还要再解锁，容易算错。
- **不要**在 `FreeMove_TryInteract` 里 `while (IsEventRunning())`：本 proc 在 tree 2，
  事件期间根本不会执行，那个循环会永远等不到（或者说，等到事件结束才继续，但写法
  会误导后来人）。正确写法就是 `return`，让脚本回 IDLE。

例外：**商店**。`StartShopScreen` 自己 `EndMapUi()` + `LockGame()`（在
`ProcScr_ShopFadeIn` 里），结束时 `UnlockGame()` + `InitBmDisplay()` + `StartMapSongBgm()`。
所以：

- 商店返回后地图 UI 没了，需要 `FreeMove_RestoreMapUi()`（`FindProc(ProcScr_UnitMapUi)`
  为空才 `StartMapUi()`）；
- 商店期间 tree 2 被锁，自由移动不会乱走——这是它能工作的原因；
- 但 `StartAvailableTileEvent` 的 ARMORY/VENDOR/SECRET 分支是
  `StartArmoryScreenOrphaned(gActiveUnit, script)`，`parent = NULL`，proc 在 tree 3。
  如果将来把它改成 `SpawnProcLocking(..., freeMoveProc)`，解锁会由 proc 管理，
  反而更稳；第一版先按现状调用并测。

### 7.3 一次性语义

FE6 的一次性不靠「交互系统」，靠**列表项的旗标**：

- `EventListScr` 的 word0 高 16 位是命中后要置的旗标（`EvtListTile` 的第一个参数）；
- `SearchAvailableEvent` 里 `if (!CheckFlag(EVT_CMD_HI(word0)))` 才会执行该条；
- `StartEventFromInfo` 在启动前就 `SetFlag(info.flag)`。

所以：

- **要一次性，旗标必须非 0**；旗标 0 = 每次命中都触发（可重复事件，比如「可反复
  查看的告示牌」）。
- 参考实现「宝箱/村庄/对话可以反复触发」的 bug，在 FE6 里只要数据写对旗标就不会
  发生；真正要小心的是**同一个事件脚本被不同列表项引用**、以及**旗标被别人清掉**。
- 自己按 A 时，**不要**用 `held` + 每帧调用，否则即使旗标为 0 也会一帧触发一次；
  用 `pressed` 边沿，一次按键只扫一次。

### 7.4 钥匙与前置条件

`StartAvailableTileEvent` 本身**不检查钥匙**——原版是动作菜单先检查、再用
`DoItemKeyAction` 消耗钥匙，最后才调 `StartAvailableChestTileEvent` /
`StartAvailableDoorTileEvent`。自由移动要自己补这段：

```c
static bool FreeMove_HasKeyFor(struct Unit *unit, int x, int y)
{
	int slot = GetUnitKeyItemSlotForTerrain(unit, gMapTerrain[y][x]);

	return slot >= 0;
}

static void FreeMove_ConsumeKeyFor(struct Unit *unit, int x, int y)
{
	int slot = GetUnitKeyItemSlotForTerrain(unit, gMapTerrain[y][x]);

	if (slot >= 0)
		UnitUpdateUsedItem(unit, slot);
}
```

要点：

- `GetUnitKeyItemSlotForTerrain` 已经处理了「盗贼（`UNIT_ATTR_STEAL`）用 `IID_LOCKPICK`」
  和「`TERRAIN_CHEST/DOOR/DRAWBRIDGE` 对应 `IID_CHESTKEY/DOORKEY/BRIDGEKEY`」。
- 开锁杖（`IID_UNLOCKSTAFF`）是 `ACTION_STAFF` 流程，不是「钥匙」；第一版不在自由移动
  里支持，或者把它作为一个单独的交互项（选目标 → 起杖动画）。
- **先判断有没有可交互对象，再消耗钥匙**，否则会出现「钥匙用掉了但门没开」。
- 如果想让「地面道具」不消耗钥匙，用 §7.6 的 `TILE_COMMAND_INTERACT`，不要复用
  `TILE_COMMAND_CHEST` 的钥匙逻辑。

### 7.5 商店类

`TILE_COMMAND_ARMORY/VENDOR/SECRET` 走的是 `StartArmoryScreenOrphaned` 等，
不在事件引擎里，属于「菜单 proc」：

- 它们会 `EndMapUi()`、`LockGame()`、切 BGM、结束时 `InitBmDisplay()`。
- 它们依赖 `gActiveUnit`（买/卖的是谁）。
- `SECRET` 还要求队里有 `IID_MEMBERCARD`（`CheckAvailableShopTileEvent` 会查）。

设计上把商店当成「一次交互 → 一个独立菜单 proc」；返回后由 §7.2 的
`FreeMove_RestoreMapUi` 恢复 UI。不要试图把商店塞进事件脚本里（参考实现正是这里坏了）。

### 7.6 新增交互列表（P2）

#### 方案 A（推荐）：复用 `event_list_tile`，新增 `TILE_COMMAND_INTERACT`

`TILE_COMMAND_*` 的数值和 `ACTION_*` 共用一段空间（`VISIT=0x0E`、`SEIZE=0x0F`、…
`PILLAGE=0x1D`），新增 `0x1E` 不会撞车：

```c
enum
{
	/* ... */
	TILE_COMMAND_INTERACT = 0x1E,
};
```

`StartAvailableTileEvent` 加一个 case：

```c
case TILE_COMMAND_INTERACT:
	StartEventFromInfo(&info);
	return;
```

数据仍然写在每章的 `event_list_tile` 里：

```c
EvtListTile(FLAG_CH1_POT, EventScr_Ch1_Pot, 7, 9, TILE_COMMAND_INTERACT)
```

脚本照常是事件：

```c
EventScr CONST_DATA EventScr_Ch1_Pot[] = {
	EvtTalk(MSG_CH1_POT)
	EvtClearTalk
	EvtGiveItem(IID_VULNERARY)
	EvtEnd
};
```

优点：

- 零结构体改动、零数据 churn；`EventListScr` 的「条件（坐标/旗标）+ 脚本」模型原样复用。
- `GetAvailableTileEventCommand` 是统一入口，自由移动、测试代码、未来的「高亮可交互格」
  都用同一个查询。
- 不会影响 `commandflags.c` 的「访问/制压可用性」判断（它只比较 `VISIT/SEIZE`），
  也不会影响 AI（AI 的 tile 事件走 `ai_perform.c` 自己的判断）。

注意：

- 数值重叠没有关系：`tile_command` 只和 `TILE_COMMAND_*` 常量比较，不会被当成
  `ACTION_*` 喂给 `UnitActionTable`；已有的 `TILE_COMMAND_PILLAGE = 0x1D`
  与 `ACTION_SKILL` 同值也没出过问题。
- `StartAvailableTileEvent` 的 `info` 是**未初始化**的局部结构，`SearchAvailableEvent`
  只清 `script/flag`；`TILE_COMMAND_INTERACT` 分支如果只读 `info.script`/`info.flag`
  没问题，但如果将来读 `given_iid` 之类的字段，先 `struct EventInfo info = { 0 };`
  （顺手也建议把现有函数改成清零初始化，属于 §14 的可选清理）。
- 同一个坐标不要同时被 `TILE_COMMAND_CHEST` 和 `TILE_COMMAND_INTERACT` 命中：
  扫描是按列表顺序、先命中先跑。

#### 方案 B：给 `ChapterEventInfo` 加 `event_list_interact`

优点是可以定义「非坐标条件」（`EvtListFunc` + 自定义判定）、和 tile 列表解耦。
代价：`ChapterEventInfo` 每个章节都有一份初始化，要改所有 `events/chN.c` 与
`chapterinfo_assets.c`，数据 churn 大；而且 `EvtListFunc` 不设置 `tile_command`，
需要自己约定字段。**除非确实需要复杂条件，否则不要选。**

#### 方案 C：独立的 `FreeMoveProp` 表

适合「运行时生成的道具」（掉落物、商店刷新）。表放在章节数据或 EWRAM，扫描线性，
与 `event_list_tile` 并行。第一版不做；要做的话，注意「表本身不存档」，持久化要靠
旗标或陷阱。

### 7.7 交互提示 UI

- 在可交互格上放一个 `A` 键提示：`PutSysAButton(SCREEN_TILE_IX(x), SCREEN_TILE_IY(y), pal)`
  （`bm.c`；`SCREEN_TILE_IX/IY` 在 `bm.h`）。位置/调色板是手感问题，实测调。
- 需要「向下箭头」时用 `PutSysArrow(x, y, TRUE/FALSE)`（`bm.c`），它已经带 8 帧动画。
- 这些是 `PutSprite(4, ...)` 的临时绘制，每帧重画即可；不要为此开 proc。
- 不要用 `LimitView` 做提示——它是 BG2 的整片格子图 + 调色板混合，重且会和
  `BM_FLAG_LIMITVIEW/LIMITCURSOR` 的状态纠缠。`StartLimitView/EndLimitView` 留给
  普通阶段和战斗预览。

### 7.8 事件返回后的复原

事件可能改了很多东西。每次从 `INTERACT` 回到 `IDLE`，做一次「重新认人 + 复原 UI」：

```c
static void FreeMove_AfterEvent(struct FreeMoveProc *proc)
{
	struct Unit *unit = GetUnit(gAction.instigator);

	/* 单位没了 / 死了 / 换了阵营 / 被救出：直接退出探索 */
	if (unit == NULL || unit->pinfo == NULL
		|| (unit->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_RESCUED | UNIT_FLAG_NOT_DEPLOYED))
		|| UNIT_FACTION(unit) != FACTION_BLUE
		|| unit->x < 0 || unit->y < 0) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	gActiveUnit = unit;
	proc->unit = unit;

	/* 事件可能把我们脚下的人挪走了；重建地图占用与精灵 */
	RefreshEntityMaps();
	RenderMap();
	RefreshUnitSprites();

	/* 回到 idle：确保 Mu 存在但隐藏，地图精灵可见 */
	FreeMove_EndWalk((void *)proc);
	FreeMove_EnsureMu((void *)proc);

	gBmSt.cursor.x = unit->x;
	gBmSt.cursor.y = unit->y;
	SetMapCursorPosition(unit->x, unit->y);

	FreeMove_RestoreMapUi();
}
```

注意：

- **`gActiveUnit` 必须重新指向 mover**：事件里 `EvtLoadUnits` / `EvtChangeFaction` /
  `LoadUnitWrapper` 都可能改 `gActiveUnit`；参考实现的 `pFMU_OnInit` 每次回 IDLE 都重设
  `gActiveUnit`，就是为这个。
- `RefreshEntityMaps` 会重建 `gMapUnit` 与 `gMapFog`；如果事件移动了别的单位（增援、
  撤退），这是让地图恢复一致的唯一正确做法。
- 事件里如果 `EvtExitMap` 之类把地图层撤了，`RenderMap`/`RefreshUnitSprites` 的时机要
  跟着事件脚本走；第一版不要在交互事件里用 `EvtExitMap`。

### 7.9 地图道具 vs 持有道具

两件事，不要混：

| 类型 | 例子 | 走什么 |
|---|---|---|
| 地图上的道具/对象 | 宝箱、村庄、地上的伤药、告示牌、机关 | 事件层：`event_list_tile` / 新 `TILE_COMMAND_INTERACT` |
| 单位持有的道具 | 伤药、钥匙、开锁杖、武器 | 道具菜单（`ACTION_USEITEM` / `ACTION_STAFF`）+ `item-sys` |

第一版**只做地图道具**。原因：持有道具的使用流程（`DoItem...`、`gAction.item_slot`、
`BeginBattleAnimations`、耐久、`UNIT_FLAG_HAD_ACTION` 的后续）都是围绕「一次行动」
写的；在自由移动里复用它，要么把「使用道具」定义成「不结束行动」的特例，要么另写
一套。等地图交互稳定后，再按「白名单」方式加（只允许伤药/解毒/钥匙这类不进入战斗
结算的道具，走 `DoItem...` 但跳过 `FinishAction`）。

---

## 8. UI 与按键

### 8.1 建议键位

| 键 | 行为 | 可配置 |
|---|---|---|
| 十字键 | 逐格移动（held） | — |
| A | 交互（pressed）；无交互时播失败 SE | — |
| B | 离开探索（pressed） | `FreeMove_Enable` 的 flags 里可禁用 |
| L | 地图菜单 | — |
| R | 状态画面（当前操控单位） | 可选 |
| SELECT | 切换操控单位 | — |
| START | 小地图 | 可选 |

### 8.2 地图 UI / 光标 / 状态画面 / 小地图

- **地图 UI**：直接复用 `StartMapUi` / `EndMapUi`。`UnitMapUi_Loop` / `TerrainMapUi_Loop`
  每帧读 `gBmSt.cursor` 和 `gMapUnit[cursor]`，所以只要每走一格同步
  `gBmSt.cursor = unit 坐标`，面板就跟着人走。
  - 进交互/菜单/状态画面前 `EndMapUi()`（否则事件背景/菜单下面还压着地图面板）；
  - 返回后 `FreeMove_RestoreMapUi()`（`FindProc(ProcScr_UnitMapUi)` 为空才开，
    避免重复 spawn）。
- **光标**：不画 `PutMapCursor`。`gBmSt.cursor` 仍然要维护（UI、存档、事件都读它），
  但 `cursor_sprite` 不参与绘制。这样不会出现「一个光标 + 一个人」的视觉噪音。
- **状态画面**：`StartModernStatScreen(unit, proc)` 是加锁子 proc；从自由移动里调用后
  直接 `Proc_Goto(IDLE)`，等锁释放即可。它结束时会 `EndAllMus()` + `InitBmDisplay()`，
  返回后 `SyncFromWorld` 会重建隐藏 Mu 并恢复地图 UI。
- **小地图**：`StartMinimap()` 是独立 proc（自己 `LockGame`）；返回后
  `RestoreMapUi()`，并把小地图留下的相机/光标拉回操控单位
  （`GetCameraCenteredX` + `SetMapCursorPosition` + `RenderMap`）。
- **单位面板显示「灰色」**：`GetUnitDisplayedSpritePalette` 对
  `UNIT_FLAG_TURN_ENDED` 返回灰色。自由移动若发生在回合中途（扩展用法），记得
  这会让地图精灵变灰；第一版在蓝方阶段起始进入，通常没有这个问题。

### 8.3 菜单

- 不要直接用 `MenuInfo_Map`：它的「終了」是 `MapMenu_End_Select` →
  `Proc_EndEach(ProcScr_PlayerPhase)`，对自由移动无效（会把菜单关掉但不结束探索）。
- 建议做 `MenuInfo_FreeMove`：`Status`（复用 `MapMenu_Status_Select`）、
  `Options`（复用 `MapMenu_Options_Select`）、`Suspend`（复用
  `MapMenu_Suspend_Select`，见 §9.5）、`Leave`（`FreeMove_Exit`）。
- 菜单用 `StartAdjustedMenu(&MenuInfo_FreeMove, ...)`；`StartAdjustedMenu` 会
  `LockGame()`，tree 2 冻结，菜单关闭后 `UnlockGame()`，和 player phase 一致。
- **「探索終了」确认**：菜单项只置 `FREEMOVE_FLAG_LEAVE_CONFIRM` 并关菜单；
  `AfterMenu` 看到它后 `StartMenu(&MenuInfo_FreeMoveConfirm)`（はい/いいえ，
  独立 LockGame 菜单，避免主菜单 DOOM 把子菜单一起结束）。`IdleLoop` 在
  `FREEMOVE_FLAG_CONFIRMING` 时等 `ProcScr_Menu` 消失：はい已置
  `PENDING_END` 走 EXIT；いいえ则 `RestoreMapUi()` 继续探索。
- `MenuInfo_Map` 的「中断」是 `MapMenu_Suspend_Select` → `StartSuspendEvent()`，
  里面 `WriteSuspandPlaterIdle` 写死 `SUSPEND_POINT_PLAYER_PHASE`。见 §9.5 的两种做法。

---

## 9. 数据结构与 API

### 9.1 `struct FreeMoveProc`

```c
struct FreeMoveProc
{
	/* 00 */ PROC_HEADER;

	/* 2C */ struct Unit *unit;     /* 当前操控单位，通常等于 gActiveUnit */
	/* 30 */ struct MuProc *mu;     /* 常驻但隐藏的 Mu；走路时才 ShowMu */
	/* 34 */ i8 x_from, y_from;     /* 本步起点 */
	/* 36 */ i8 x_to, y_to;         /* 本步终点 */
	/* 38 */ u8 facing;             /* FACING_*：最后一次成功移动方向（仅内部） */
	/* 39 */ u8 pending_dir;        /* IdleLoop 选中、WALK 消费的方向（0xFF = 无） */
	/* 3A */ u8 flags;              /* FREEMOVE_FLAG_* */
};
```

字段说明：

- `mu` 常驻但隐藏：`StartMu` 一次后立刻 `HideMu(mu)`，**待机时可见的是普通地图
  精灵**（`ShowUnitSprite`）。只在走路期间 `ShowMu(mu)` + `HideUnitSprite(unit)`，
  停步后反向切回。这样待机画面和普通章节一致，又不必每格 `StartMu`/`EndMu`
  （会反复解压图形、抢 4 个 Mu 槽位，`MU_COUNT = 4`）。
- `x_from/y_from` 是「提交时要从 `gMapUnit` 摘掉哪一格」的依据；不要用
  `unit->x/y`（那时已经改成终点了）。
- `facing` 用 `Mu` 的朝向常量（`FACING_LEFT/RIGHT/DOWN/UP`），和 `MOVE_CMD_*` 的
  低两位一致。

### 9.2 全局与开关

```c
/* include/bm.h：把现有没人用的 PLAY_FLAG_7 直接改名，不新增位 */
enum
{
	/* ... */
	PLAY_FLAG_FREEMOVE = (1 << 7),
};
```

配套：

- `StartChapter` 里 `gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;`（防御性清零）。
- 不要新增 `gFreeMoveActive` 这种 EWRAM 全局来做「是否探索」的唯一真相——它不存档，
  会和参考实现一样在中断读档后丢状态。运行时状态（`proc->unit` 等）放 proc 里没问题，
  但「是否处于探索模式」必须能从 `gPlaySt.flags` 推出来。

### 9.3 C API

```c
/* include/freemove.h；逐个函数的规格见附录 A.1 */
extern struct ProcScr CONST_DATA ProcScr_FreeMove[];

bool IsFreeMoveEnabled(void);
void FreeMove_Enable(void);        /* 置 PLAY_FLAG_FREEMOVE，下一次 BmMain_StartPhase 生效 */
void FreeMove_Disable(void);       /* 清 flag，不结束当前 proc */

void FreeMove_Exit(void);          /* 请求当前 proc 走 L_FREEMOVE_EXIT */

/* 事件侧包装：EvtFunc 的函数签名是 void (*)(ProcPtr)，见 §9.4 */
void FreeMove_EnableEvent(ProcPtr proc);
void FreeMove_DisableEvent(ProcPtr proc);
void FreeMove_ExitEvent(ProcPtr proc);
```

> 头文件最终只留 `ProcScr_FreeMove` 与 `FreeMove_Enable`；`IsEnabled/Disable/Exit`
> 先作为 `freemove.c` 的 static 内部函数，等真实脚本需要时再加 wrapper。

语义：

- `FreeMove_Enable` 只改 flag；真正起 proc 的是 `BmMain_StartPhase`。这样事件里调用
  不会立刻在事件内部起一个锁定 proc（那会死锁：事件已经把树锁了）。
- `FreeMove_Disable` 只改 flag；当前 proc 继续跑，直到下一次 `BmMain_StartPhase`
  或显式 `FreeMove_Exit`。
- `FreeMove_Exit` 只对「当前存在 `ProcScr_FreeMove`」有意义；不存在时是空操作。

### 9.4 事件侧包装

`EvtFunc(f)` 的调用约定是 `f(struct EventProc *)`：

```c
void FreeMove_EnableEvent(ProcPtr unused)
{
	FreeMove_Enable();
}
```

脚本：

```c
EvtFunc(FreeMove_EnableEvent)
```

不需要新增事件命令。如果将来想要「在事件里指定操控哪个单位」，再加
`EvtFreeMoveStart(pid)` 这类带参数的命令（要按 `event-engine.md` §7 的四处改动走：
`EVT_CMD_*`、`EvtXxx()` 宏、`eventcmds.c` 的 `gEventCmdInfoTable[]`、`EvtCmd_Xxx`）。第一版用默认选择规则：

1. `PID_ROY` 在蓝方且存活、在场上 → 用它；
2. 否则蓝方第一个满足「存活、已部署、未被救出、不在屋顶、不在雾里隐藏、
   不在睡眠/狂暴」的单位；
3. 都没有 → 直接 `Proc_Goto(EXIT)`，并清 flag（避免下一帧又起一个空 proc）。

### 9.5 中断与读档

推荐做法（**零存档布局改动**）：

- 自由移动**不设置**新 `SUSPEND_POINT_*`。它发生在蓝方阶段内部，`gPlaySt.flags` 里的
  自由移动位随 `PlaySt` 落盘，`ResumeChapterFromSuspend` → `ResumeMapMainDuringPhase`
  → `L_BMMAIN_2` → `DURINGPHASE` → `BmMain_StartPhase` 自然重新选中 `ProcScr_FreeMove`。
- `gActiveUnit` 不存档；`FreeMove_Init` 用 `gAction.instigator`（随 `gAction` 落盘）
  恢复单位；如果该 id 无效，回落到 §9.4 的默认选择。
- 单位坐标随 `MsuPackedUnit` 落盘，所以读档后人就在最后一次提交的格子上。
- `gBmSt` 不存档（`ResetBmSt` 清零），相机/光标在 `FreeMove_Init` 里按单位坐标重建。

如果坚持要一个独立的 `SUSPEND_POINT_FREEMOVE`（便于调试/区分），必须同时改两处：

1. `suspend_ui.c` 的 `WriteSuspandPlaterIdle`：它**写死**
   `gAction.suspend_point = SUSPEND_POINT_PLAYER_PHASE;`，不改的话菜单「中断」永远
   记成玩家阶段；
2. `ResumeChapterFromSuspend` 的 `switch` 加 case（它没有 `default`，漏了会让 BmMain
   停在 `L_BMMAIN_INIT`，表现为重跑章节开场）。

`WriteSuspendSave` 目前只在 `suspend_ui.c` 与测试里被调用（player phase / AI / 竞技场
里的调用都被注释掉了），所以「自由移动的中断」本质上就是「菜单中断」这一条路径。
不要自动存档：参考实现每停 0xA 帧就 `ClearActionAndSave`，是它卡顿的主因之一；
本仓库连普通阶段都不自动存，没有理由为自由移动破例。

---

## 10. 分阶段实施

| 阶段 | 内容 | 验收 |
|---|---|---|
| P0 探针 | `ProcScr_FreeMove` 空壳：INIT 刷地图、开 UI、按 B 退出；`BmMain_StartPhase` 分支 + flag 生命周期 | 能进能出；普通章节行为不变；`make all` 通过 |
| P1 能走 | `CanFreeMoveStep` + 单格 Mu + 提交 + 相机 + 地图 UI 跟随 + 换人 | 能在地图上连续走，不穿墙、不叠人、不出现叠影；中断读档后人还在原地 |
| P2 交互 | A 键 → `GetAvailableTileEventCommand` → `StartAvailableTileEvent`；钥匙检查/消耗；商店 UI 恢复；事件后复原 | 村庄/宝箱/门/商店/对话都能触发；一次性旗标不重复；事件结束能继续走 |
| P3 打磨 | `TILE_COMMAND_INTERACT`、提示 A 按钮、`MenuInfo_FreeMove`、状态画面、小地图、悬停高亮 | 手感与 UI 完整；`event_list_tile` 新命令不影响 AI / 普通阶段 |

建议每个阶段单独提交，P1/P2 之间不要混重构。P0/P1 只需要动 `bm.c`、`bm.h`、
`chapter.c`、新增 `freemove.c/h`；P2/P3 才碰 `eventinfo.c/h` 和菜单。

> 更细的施工计划（30 个小步，每步的 diff 预算、肉眼确认、功能验证、回退与阶段门禁）
> 见 [freemovement-plan.md](freemovement-plan.md)。

---

## 11. 验证清单

本仓库约定：提交 patch 只做到 `make all`；**不要自行启动模拟器测试**（需要先得到
用户明确指令）。所以文档阶段的「验证」是：

1. `make all` 通过；
2. `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 无输出（新代码里如果有除法/
   取模，按宪法用 `k_udiv` / `k_umod`；除以 2 的幂常量可以直接写）；
3. `git diff` 自查：只改计划内的文件；没有顺手格式化；没有动 `ProcScr_PlayerPhase`
   的标签号；
4. 静态检查：
   - `grep -rn "PLAY_FLAG_7"` 确认没有遗留引用；
   - 自由移动 proc 的 `PROC_MARK` 是 `PROC_MARK_2`；
   - `StartMapUi` / `EndMapUi` 成对；`StartMu` / `EndMu` 成对；
   - 走路中 `RefreshUnitSprites` 之后有 `HideUnitSprite`；停步走 `FreeMove_EndWalk`
     把 `HideMu` + `ShowUnitSprite` 收尾；
5. 如果用户要求跑测试，优先按 AGENTS.md §4 的「同步自检 case」写进 testmenu，
   而不是按键脚本：`FreeMove_CanStep` 是纯逻辑，适合直接断言。

---

## 12. 排错手册

| 症状 | 优先检查 |
|---|---|
| 按方向不动 | `proc->mu` 是否为空；`IsMuActive` 是否卡在 TRUE（上一格没走完）；`CanFreeMoveStep` 被什么挡住（`gMapUnit` / `gMapHidden` / 地形） |
| 走一步后站着不动，方向键失效 | `FreeMove_WaitStep` 是否在 `IsMuActive` 变假后 `Proc_Break`；`Mu` 是否被 `EndAllMus` 提前收了 |
| 人叠成两个 | `BeginStep` 没 `HideUnitSprite`；或走路中刷了 `RefreshUnitSprites` 没重新隐藏 |
| 人不见了 | 设了 `UNIT_FLAG_HIDDEN`；或者 `gMapUnit` 被清成 0 但没恢复；或者 `EndWalk` 没把精灵 `ShowUnitSprite` 回来 |
| 停步后还是 Mu（不回到精灵） | `FREEMOVE_FLAG_WALKING` 没清；`EndWalk` 没在松手/撞墙/动作键前调用 |
| 地图面板不跟人 | `gBmSt.cursor` 没在提交时同步；`UnitMapUi` proc 被 `EndMapUi` 关掉后没 `StartMapUi` |
| 按 A 没反应 | 用成了 `held`；`GetAvailableTileEventCommand` 返回 NONE（坐标/命令写错）；事件队列满（8） |
| 按 A 反复触发 | 用了 `held`；列表项旗标写了 0（可重复）；事件里又调了一次交互 |
| 事件放完人不能动 | 事件 proc 没结束（`EvtStop`/`on_idle` 卡住）；`gBmSt.lock` 没回到 0；`UnlockGame` 配对错 |
| 商店结束后 UI 没了 | 没调 `FreeMove_RestoreMapUi`；`StartShopScreen` 里的 `EndMapUi` 是故意的 |
| 钥匙用掉但门没开 | 先消耗后判定；`GetUnitKeyItemSlotForTerrain` 的 terrain 传错；门在四邻而不是脚下 |
| 读档后回到普通玩家阶段 | flag 没随存档落盘（检查 `PlaySt` 里的 bit 与 `StartChapter` 的清零）；或者 `ResumeChapterFromSuspend` 走了别的 case |
| 读档后重跑章节标题卡 | 新增了 `SUSPEND_POINT_*` 但 `ResumeChapterFromSuspend` 没有对应 case |
| 相机在走第一步时跳一下 | `FreeMove_Init` 用 `CameraMoveWatchPosition` 锁了 proc，然后 `Mu` 又覆盖；改成直接设 `gBmSt.camera` |
| 地图精灵变灰 | 单位带 `UNIT_FLAG_TURN_ENDED`（`GetUnitDisplayedSpritePalette`）；自由移动应在阶段起始进入，或临时清标志 |

---

## 13. 与 FE8U 参考实现的对照与批判

参考仓库：[MokhaLeee/FreeMovement](https://github.com/MokhaLeee/FreeMovement)。它是
FE8U 的二进制补丁（`cFreeMU`），不是可编译的完整工程；下面的结论来自它的源码与
`Readme-cFreeMU.txt`。

### 13.1 它怎么做的

```
FreeMovement.event
  EnableFreeMovement → ASMC EnableFreeMovementASMC → 置 iWRAM flag（0x2028924）

FreeMovementInternal.event
  补丁 phase 评估点：
    NewPlayerPhaseEvaluationFunc
      if (GetFreeMovementState())
          ProcStartBlocking(FreeMovementControlProc, ParentProc)
      else
          ProcGoto(ProcStartBlocking(gProc_PlayerPhase, ParentProc), 0x7)
  补丁 phase controller：
    NewMakePhaseControllerFunc
      if (flag == 0) 用 gProc_PlayerPhase / gProc_CpPhase
      else           用 FreeMovementControlProc

FreeMovementControlProc（6C proc，mark 2）
  INIT：ClearActionAndSave → RefreshFogAndUnitMaps → UpdateGameTilesGraphics
        → SMS_UpdateFromGameData → UpdatePlayMapMusic → reset hover → 计时器
  IDLE：pFMU_OnInit（gActiveUnit = FMUnit）→ CorrectCameraPosition
        loop：if MU_Exists() 等；else MoveUnit（读 held 方向 → CanUnitBeOnPos →
              MuCtr_StartMoveTowards(unit, x, y, 0x10)）
  非移动状态：HandleKeyMisc（held 判 A/B/L/R/SELECT/START）→ 挂起
              RunLocBasedAsmcAuto（自动事件）→ HandleSave（计时自动存档）

A 键 hook 链（FMU_FunctionList_OnPressA，返回 TRUE 短路）
  FMUmisc_RunMapEvents   ：GetLocationEventCommandAt + RunLocationEvents
                           （chest/visit/armory/vendor/secret，门查四邻）
  FMUmisc_RunTalkEvents  ：CheckForCharacterEvents / RunCharacterEvents
  FMU_RunTrapASMC        ：trap id → FMU_TrapList_OnPressA 里的 ASMC

B 键：End6CInternal_FreeMU → 清 flag → ProcGoto(0xF) → 6C_END（阶段结束）
L 键：StartMenuAdjusted(FreeMovementLMenu)
SELECT：ChangeControlledUnit（下一个蓝方单位）
```

### 13.2 值得借鉴的

1. **替换 phase body，而不是加阵营/加回合。** 和本文 §4 一致。
2. **逐格移动 + `MU_Exists()` 门控。** 它用 `MuCtr_StartMoveTowards`，我们等价地
   用 `SetMuMoveScript` 写一格脚本；思路相同。
3. **A 键处理链是「返回 bool 的短路表」。** 这个模式很好：每个交互源一个函数，
   顺序固定、互不污染。我们的 `FreeMove_TryInteract` 就是它的 C 版。
4. **交互走原版地形事件分发器**（它用 `GetLocationEventCommandAt` /
   `RunLocationEvents`，我们用 `GetAvailableTileEventCommand` /
   `StartAvailableTileEvent`）。这样内容仍然是事件脚本，不需要新的脚本 VM。
5. **「到达新格才跑自动事件」**（`pFMU_RunLocBasedAsmcAuto` 用 `proc->xCur/yCur`
  去重）。我们在 `STEP_EVENT` 里跑 `CheckAvailableMoveEvent` 是同一个想法，
   而且用的是 FE6 现成的 `event_list_move`。

### 13.3 不要照抄的（以及我们的对策）

| 参考实现的问题 | 根因 | 我们的做法 |
|---|---|---|
| 自动存档导致卡顿 | `pFMU_HandleSave` 每停 0xA 帧就 `ClearActionAndSave` | 不自动存；只保留菜单「中断」 |
| 商店（Armory/Vendor/Secret）触发不了 | 交互 handler 里直接调商店 proc；商店自己 `EndMapUi`/`LockGame`/切 BGM，返回后没人恢复 UI/上下文 | 交互 handler 返回后 `FreeMove_RestoreMapUi`；商店单独作为一个交互结果测；必要时给商店传 parent |
| 宝箱/村庄/对话可反复触发 | A 用 `held`，且 handler 不区分「同一次按键」；另外列表项旗标/去重逻辑不在 handler 里 | 用 `pressed`；一次性靠 `EventListScr` 旗标；扫描前先 `GetAvailableTileEventCommand` |
| 长距离移动时地图精灵跑步动画不对 | 逐格调用 `MuCtr` 时，原版 6C 状态机只预期「一条完整路径」；他们为此打了 `MU_ExecCmd_FixForFreeMU` / `MU_GetSpeed_FixForFreeMU` 补丁 | 不碰 6C；每格一个独立 move script，`MOVE_CMD_SET_SPEED` 控速；动画连贯性是 P3 打磨项 |
| 移速控制混乱 | 原版速度由 `config_walk_speed`/`fast_walk_b` 决定，他们用补丁覆盖 `MU_GetSpeed` | `MOVE_CMD_SET_SPEED` 在脚本层覆盖，不改进程 |
| flag 不存档（自述） | flag 放 iWRAM 固定地址 | 放 `gPlaySt.flags`，随两种存档落盘 |
| `IsPosInvaild` 条件写错 | `(x<0) & (x>gMapSize.x) & (y<0) & (y>gMapSize.y)` 四个条件互斥，永远为假；真正的检查在 `FMU_CanUnitBeOnPos` | 我们的 `CanFreeMoveStep` 用 `||`，边界/占位/雾分开写 |
| `proc->xTo = x; proc->xTo = y;` | 笔误，`yTo` 从未赋值（字段也没被真正使用） | 提交时只信 `x_to/y_to`，并在 `FreeMove_StartStep` 里成对赋值 |
| 指针有效性检查 `(u32)ptr>>0x11 & 1` | 没有类型/生命周期信息，靠位运算「猜」指针合法 | 用 `GetUnit(id)` + `pinfo` + flags 判定；不猜地址 |
| `ProcFindByName("E_FREEMOVE")` | FE8U 的 `ProcFind` 按 script 指针查，补丁后拿不到，只好按名字查 | 本仓库 `FindProc(ProcScr_FreeMove)` 就够；不需要给 proc 起名字 |
| `ChangeControlledUnit` 的循环 | `while (IsCharNotOnMap(UnitNext))` 只递增不设上界，可能越界读单位数组 | 遍历 `1 .. UNIT_AMOUNT_BLUE`，显式跳过无效项，最多绕一圈 |

### 13.4 符号映射

| FE8U 参考实现 | 本仓库对应 |
|---|---|
| `NewPlayerPhaseEvaluationFunc` 补丁 | `BmMain_StartPhase` 的 `FACTION_BLUE` 分支 |
| `FreeMovementControlProc`（6C proc） | `ProcScr_FreeMove`（C 的 `struct ProcScr`） |
| `MU_Exists()` | `IsMuActive(mu)` / `GetUnitMu(unit)` |
| `MuCtr_StartMoveTowards(unit, x, y, speed)` | `SetMuMoveScript(mu, {MOVE_CMD_SET_SPEED, s, MOVE_CMD_MOVE_*, MOVE_CMD_HALT, MOVE_CMD_END})` |
| `FMU_CanUnitBeOnPos` | `CanFreeMoveStep`（`CanUnitCrossTerrain` + `gMapUnit` + `gMapHidden`） |
| `GetLocationEventCommandAt` | `GetAvailableTileEventCommand` |
| `RunLocationEvents` | `StartAvailableTileEvent` |
| `RunMiscBasedEvents`（手写 ASM） | `CheckAvailableMoveEvent` / `StartAvailableMoveEvent`（已有） |
| `CheckForCharacterEvents` / `RunCharacterEvents` | `CheckAvailableTalkEvent` / `StartAvailableTalkEvent` |
| `FMU_FunctionList_OnPressA` | `FreeMove_TryInteract` 的顺序表 |
| `FreeMoveFlag`（iWRAM，不存档） | `PLAY_FLAG_FREEMOVE`（`gPlaySt.flags`） |
| `pFMU_HandleSave` | 不做；`suspend_ui.c` 的菜单中断 |
| `FMU_MovingSpeed` + `MU_GetSpeed` 补丁 | `MOVE_CMD_SET_SPEED` |
| `FreeMovementLMenu` | 新的 `MenuInfo_FreeMove`（§8.3） |
| `ProcFindByName` | `FindProc(ProcScr_FreeMove)` |

### 13.5 我们会新踩的坑

参考实现没有 FE6 的这些问题，需要我们自己盯：

1. **`gMapUnit` / `UNIT_FLAG_HIDDEN` 成对契约**（playerphase.md §12）：我们选择
   不碰 HIDDEN，就要自己维护 `gMapUnit`（§6.4）。
2. **`RefreshUnitSprites` 重建精灵并覆盖隐藏位**（§6.4）：走路中刷新要重新
   `HideUnitSprite`；落地刷新则是为了让地图精灵回到可见。FE8U 的精灵系统不同。
3. **地图 UI 跟随 `gBmSt.cursor`**：参考实现用的是 FE8U 的菜单系统，没有 FE6 这种
   跟随光标的地图面板，所以没有「面板跟不跟人」的问题。
4. **`MenuInfo_Map` 的「終了」杀的是 `ProcScr_PlayerPhase`**：必须换菜单（§8.3）。
5. **`WriteSuspendSave` 只从菜单走**：没有「自动存档」这条路径可复用（§9.5）。
6. **`SUSPEND_POINT_*` 的 switch 没有 default**：新增枚举必须同步（§9.5）。
7. **prep phase 与 player phase 共用标签号**：不要在 player phase 里加自由移动状态
   （§3.2）；如果走 §3.2 的折中方案，新标签取 `0x32` 之后，并检查 `prepphase.c`。

---

## 14. 已知缺口与风险

| 项 | 现状 / 风险 | 处置 |
|---|---|---|
| 「同阶段探索→战斗」切换 | 不支持；结束探索必然结束蓝方阶段（§4.5） | 用回合/事件编排规避；需要时按 §4.6 扩展 |
| 雾之章视野 | 每格 `RefreshEntityMaps + RenderMap` 可能偏重；不刷又会看到旧雾 | 第一版逐格刷；掉帧再改成「进入新雾区才刷」 |
| 屋顶/室内 | 移动表里 `TERRAIN_ROOF` 都不可通行，自由移动走不上去；但事件可以把单位放到屋顶下并置 `UNDER_ROOF` / `HIDDEN` | 交互事件里不要用「把人放到屋顶下」当演出；真遇到时按 `UpdateRoofedUnits` 的规则恢复 |
| 踩踏陷阱 | `DoHandleStepTraps` 依赖 `gAction.instigator` / `gAction.extra`，还会起加锁 proc | 提交前设置 `gAction.instigator`；演出期间 proc 被锁是正常的 |
| 死亡 | 自由移动里被陷阱/事件打死，没有 `PlayerPhase_HandleAutoEnd` 兜底 | `FreeMove_AfterEvent` / 提交后检查 `HP == 0`，按章节规则决定游戏结束或退出 |
| 事件队列 | 事件未结束时再 `StartEvent` 只会入队（容量 8），且 `SetFlag` 已发生 | 交互一次只起一个事件；不要在同一帧连起多个 |
| 商店/状态画面后的 UI | 它们会 `EndMapUi` / `InitBmDisplay` | `FreeMove_RestoreMapUi` + 恢复地图精灵（`EndWalk` / `EnsureMu`） |
| 存档 flag 泄漏 | 普通存档也带 `PLAY_FLAG_FREEMOVE` | `StartChapter` 清零；`EvtSetMap` 场景按需显式清 |
| 未初始化 `EventInfo` | `GetAvailableTileEventCommand` / `StartAvailableTileEvent` 的局部 `info` 只被部分初始化 | 新增分支不要读未初始化字段；顺手改成 `= { 0 }` 是独立清理，别混进功能提交 |
| `MOVE_CMD_SET_SPEED` 的 Q4 语义 | 速度值直接决定帧数，写错会瞬移/极慢 | 用 §6.3 的换算；P1 实测调 |
| Mu 槽位 | `MU_COUNT = 4`，事件/战斗也会用 | 探索期常驻一个但 `HideMu`；退出时 `EndAllMus`；不要每格 `StartMu` |
| proc 被外部结束 | `FreeMove_Exit` 不执行，flag/UI/Mu 残留 | `PROC_ONEND` 兜底清理；正常路径只走 `L_FREEMOVE_EXIT` |

---

## 15. 术语

| 术语 | 含义 |
|---|---|
| phase body | 一个阵营回合里真正执行的那个 proc（`ProcScr_PlayerPhase` / `ProcScr_AiPhase` / 本文的 `ProcScr_FreeMove`） |
| 自由移动 / FreeMove | 玩家用方向键逐格操控一个单位，不受移动力与行动次数限制 |
| 交互（interact） | 按 A 查询当前/相邻格，命中就启动对应事件或菜单 |
| 地形事件 | `event_list_tile` 里的条目（`TILE_COMMAND_*`），按坐标查询、按脚本执行 |
| 一次性 | `EventListScr` word0 高 16 位的旗标非 0；`SearchAvailableEvent` 会跳过已置位的条目 |
| 锁定 | `LockGame()`（`gBmSt.lock`，冻结 tree 2）与 proc 引用计数（`proc_lock_cnt`） |
| 提交（commit） | 一格走完后，把逻辑坐标、`gMapUnit`、光标、视野更新到位 |

---

## 附录 A：函数级规格（实现时照这个填）

> 下面是**伪代码级规格**，不是已实现代码。函数名、结构体名可以按仓库风格调整；
> 关键是每步的前置条件、副作用与失败路径。所有 `Start*` / `End*` / `Refresh*`
> 都是仓库里已有的符号。

### A.1 函数清单

| 函数 | 签名 | 职责 | 前置 / 约束 |
|---|---|---|---|
| `FreeMove_Init` | `void (ProcPtr)` | 选人、清 `gAction`、刷地图、开 UI、定位相机、建 Mu | 只跑一次；失败则 `Goto(EXIT)` |
| `FreeMove_IdleLoop` | `void (ProcPtr)` | 每帧输入分派 + 交互提示 | 在 `IDLE` 的 `PROC_REPEAT` 里 |
| `FreeMove_BeginStep` | `void (ProcPtr)` | 把 `pending_dir` 变成 move script | 目标格已在 IdleLoop 校验过 |
| `FreeMove_WaitStep` | `void (ProcPtr)` | 等这一格走完 | `Mu` 可能被外部 `EndAllMus` |
| `FreeMove_CommitStep` | `void (ProcPtr)` | 落地：坐标/`gMapUnit`/光标/视野/陷阱 | 提交前再校验一次目标格 |
| `FreeMove_RunStepEvents` | `bool (ProcPtr)` | 落地事件（`event_list_move`） | 返回 `FALSE` 表示已起事件 |
| `FreeMove_Interact` | `void (ProcPtr)` | `EndMapUi` → 找目标 → 执行 | 起事件后由 `INTERACT` 标签的 `AfterEvent` 收尾 |
| `FreeMove_OpenMenu` | `void (ProcPtr)` | 开地图菜单 | 菜单自己 `LockGame` |
| `FreeMove_Exit` | `void (ProcPtr)` | 清 flag、收 UI/Mu、显示精灵 | 正常退出唯一入口 |
| `FreeMove_OnEnd` | `void (ProcPtr)` | 幂等兜底清理 | `PROC_ONEND` |
| `FreeMove_GetHeldDirection` | `u8 (void)` | 四方向取一个 | 返回 `0xFF` 表示没有 |
| `FreeMove_CanStep` | `bool (struct Unit *, u8)` | 单格可走判定 | 不查移动力 |
| `FreeMove_StartStep` | `void (struct FreeMoveProc *, u8)` | 写 move script | `mu` 必须有效 |
| `FreeMove_GetFacingTile` | `void (struct Unit *, int *, int *)` | 算面朝格（可选；门/吊桥已改为四邻） | 出界返回原坐标 |
| `FreeMove_FindInteractTarget` | `bool (struct Unit *, struct FreeMoveInteractTarget *)` | 按优先级找交互目标 | 只读 |
| `FreeMove_TryTileEvent` | `bool (struct Unit *, int, int)` | 地形事件 | 含钥匙/会员卡检查 |
| `FreeMove_RunInteractTarget` | `bool (struct Unit *, ...)` | 执行找到的目标 | 失败要恢复 UI |
| `FreeMove_CheckKey` / `FreeMove_ConsumeTileKey` | `bool` / `void` | 钥匙判定与消耗 | 先判定后消耗 |
| `FreeMove_EnsureMu` | `void (struct FreeMoveProc *)` | 没有 Mu 就建，隐藏地图精灵 | `StartMu` 可能失败 |
| `FreeMove_RestoreMapUi` | `void (void)` | 幂等开地图 UI | 先查已有 proc |
| `FreeMove_AfterStatScreen` | `void (struct FreeMoveProc *)` | 状态画面返回的复原 | 必须 `InitBmDisplay` |
| `FreeMove_SyncFromWorld` | `bool (struct FreeMoveProc *)` | 重新认人 + 刷实体/精灵 | 事件可能改了世界 |
| `FreeMove_SelectDefaultUnit` | `struct Unit * (void)` | 默认操控单位 | `PID_ROY` 优先 |
| `FreeMove_UnitIsControllable` | `bool (struct Unit *)` | 单位能否被操控 | 见 A.5 |
| `FreeMove_SwitchUnit` | `void (struct FreeMoveProc *)` | SELECT 换人 | 先 `EndAllMus` |
| `FreeMove_PutInteractHint` | `void (struct Unit *)` | 画 A 按钮提示 | 只在 idle 调 |
| `FreeMove_Enable/Disable/IsEnabled` | `void` / `bool` | 开关 flag | 只改 `gPlaySt.flags` |

### A.2 生命周期

> 本小节里的 `NEEDS_SYNC` 标志是早期方案，已被附录 J/M 的独立标签 + `PROC_CALL`
> 取代；读时序时以附录 M 与实际 `src/Core/FreeMu/` 为准。

```c
void FreeMove_Init(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct Unit *unit = gActiveUnit;

    /* 开场事件可能改过 gActiveUnit；按规则重新选一次 */
    if (!FreeMove_UnitIsControllable(unit))
        unit = FreeMove_SelectDefaultUnit();

    if (unit == NULL) {
        Proc_Goto(proc, L_FREEMOVE_EXIT);
        return;
    }

    fm->unit = unit;
    fm->facing = FACING_DOWN;
    fm->flags = 0;
    fm->mu = NULL;
    fm->pending_dir = 0xFF;

    gActiveUnit = unit;
    gActiveUnitId = unit->id;

    /* 只清与本模式相关的字段，不要整个 memset（action_rand_st 要留给战斗） */
    gAction.id = ACTION_NONE;
    gAction.instigator = unit->id;
    gAction.move_count = 0;
    gAction.skill_sid = 0;
    gBmSt.partial_actions_taken = 0;

    /* 地图占用以 gMapUnit 为准；若开场事件挪过人，这里重建一次 */
    RefreshEntityMaps();
    gMapUnit[unit->y][unit->x] = unit->id;

    gBmSt.cursor.x = unit->x;
    gBmSt.cursor.y = unit->y;
    SetMapCursorPosition(unit->x, unit->y);
    gPlaySt.x_cursor = unit->x;
    gPlaySt.y_cursor = unit->y;

    /* 直接定位相机，别用 CameraMoveWatchPosition（会锁 proc，Mu 下一帧又覆盖） */
    gBmSt.camera.x = GetCameraCenteredX(unit->x * 16);
    gBmSt.camera.y = GetCameraCenteredY(unit->y * 16);

    FreeMove_EnsureMu(fm);
}
```

```c
void FreeMove_IdleLoop(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    u16 pressed = gKeySt->pressed;
    u8 dir;

    if (IsMapFadeActive())
        return;

    if (fm->flags & FREEMOVE_FLAG_PENDING_END) {
        Proc_Goto(proc, L_FREEMOVE_EXIT);
        return;
    }

    if (fm->flags & FREEMOVE_FLAG_NEEDS_SYNC) {
        fm->flags &= ~FREEMOVE_FLAG_NEEDS_SYNC;
        if (!FreeMove_SyncFromWorld(fm)) {
            Proc_Goto(proc, L_FREEMOVE_EXIT);
            return;
        }
    }

    FreeMove_PutInteractHint(fm->unit);

    if (pressed & KEY_BUTTON_A) {
        if (FreeMove_TryInteract(proc))
            return;                 /* 事件/商店已起，锁由它们负责 */
        PlaySe(SONG_6C);
        return;
    }

    if (pressed & KEY_BUTTON_B) {
        Proc_Goto(proc, L_FREEMOVE_EXIT);
        return;
    }

    if (pressed & KEY_BUTTON_L) {
        Proc_Goto(proc, L_FREEMOVE_MENU);
        return;
    }

    if (pressed & KEY_BUTTON_SELECT) {
        FreeMove_SwitchUnit(fm);
        return;
    }

    dir = FreeMove_GetHeldDirection();
    if (dir == 0xFF)
        return;

    if (!FreeMove_CanStep(fm->unit, dir))
        return;

    fm->pending_dir = dir;
    Proc_Break(proc);               /* 下一帧进 WALK */
}
```

> `Proc_Break` 只清 `proc_repeat_func`；`PROC_REPEAT` 已经把 pc 推到下一条，
> 所以 `L_FREEMOVE_WALK` 的代码在**下一帧**才跑（`ProcCmd_Repeat` 的语义）。

```c
void FreeMove_Exit(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct Unit *unit = fm->unit;

    gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;

    EndMapUi();
    EndAllMus();

    if (FreeMove_UnitIsControllable(unit)) {
        gActiveUnit = unit;
        ShowUnitSprite(unit);

        RefreshEntityMaps();
        RenderMap();
        RefreshUnitSprites();

        gBmSt.cursor.x = unit->x;
        gBmSt.cursor.y = unit->y;
        SetMapCursorPosition(unit->x, unit->y);
        gPlaySt.x_cursor = unit->x;
        gPlaySt.y_cursor = unit->y;
    }
}

void FreeMove_OnEnd(ProcPtr proc)
{
    /* 只做幂等清理；不要在这里写存档、改流程 */
    gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;
    EndAllMus();

    if (gActiveUnit != NULL && gActiveUnit->pinfo != NULL
        && gActiveUnit->map_sprite != NULL)
        ShowUnitSprite(gActiveUnit);
}
```

### A.3 移动

```c
u8 FreeMove_GetHeldDirection(void)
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
```

> 方向优先级写死（右 > 左 > 上 > 下），不要做「最后按下的方向优先」。

```c
bool FreeMove_CanStep(struct Unit *unit, u8 dir)
{
    int x = unit->x + sDirectionDx[dir];
    int y = unit->y + sDirectionDy[dir];

    if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
        return FALSE;

    if (gMapUnit[y][x] != 0)          /* 任何人（含友军）都挡住 */
        return FALSE;

    if (gMapHidden[y][x] != 0)        /* 雾里的敌人 */
        return FALSE;

    if (!CanUnitCrossTerrain(unit, gMapTerrain[y][x]))
        return FALSE;

    return TRUE;
}

void FreeMove_BeginStep(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    u8 dir = fm->pending_dir;

    fm->pending_dir = 0xFF;

    if (fm->unit == NULL || dir == 0xFF || !FreeMove_CanStep(fm->unit, dir)) {
        Proc_Goto(proc, L_FREEMOVE_IDLE);
        return;
    }

    FreeMove_StartStep(fm, dir);   /* 见 §6.3；内部 ShowMu + HideUnitSprite */
}

void FreeMove_WaitStep(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct MuProc *mu = (fm->unit != NULL) ? GetUnitMu(fm->unit) : NULL;

    fm->mu = mu;

    if (mu == NULL || !IsMuActive(mu))
        Proc_Break(proc);
}

void FreeMove_CommitStep(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct Unit *unit = fm->unit;
    int x = fm->x_to;
    int y = fm->y_to;

    if (unit == NULL) {
        Proc_Goto(proc, L_FREEMOVE_EXIT);
        return;
    }

    /* 动画期间单位被外部动过、或目标格被占：放弃这一步，但精灵仍要放回去 */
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

    RefreshUnitSprites();

    if (fm->flags & FREEMOVE_FLAG_WALKING)
        HideUnitSprite(unit);       /* 连续走：保持 Mu，精灵先藏好 */

    DoHandleStepTraps(proc);        /* C5 */
}

void FreeMove_EndWalk(struct FreeMoveProc *fm)
{
    if (!(fm->flags & FREEMOVE_FLAG_WALKING))
        return;

    fm->flags &= ~FREEMOVE_FLAG_WALKING;

    if (fm->mu != NULL)
        HideMu(fm->mu);

    if (fm->unit != NULL)
        ShowUnitSprite(fm->unit);
}
```

bool FreeMove_RunStepEvents(ProcPtr proc)
{
    /* 内部：CheckAvailableMoveEvent() 命中就 StartAvailableMoveEvent() 并返回 FALSE */
    return StartAvailableMoveEvents(proc);
}
```

`StartAvailableMoveEvents` 在 `playerphase.h`；它读 `gActiveUnit->x/y`，所以调用前坐标
必须已经提交。

### A.4 交互

```c
enum
{
    FM_INTERACT_NONE,
    FM_INTERACT_TILE,
    FM_INTERACT_TALK,
    FM_INTERACT_LIST,
};

struct FreeMoveInteractTarget
{
    u8 kind;
    u8 x, y;
    u8 uid;
    int cmd;
};

/* 四邻顺序：上、下、左、右（只用于兜底，顺序不重要） */
static i8 CONST_DATA sNeighborDx[4] = {  0,  0, -1, +1 };
static i8 CONST_DATA sNeighborDy[4] = { -1, +1,  0,  0 };

void FreeMove_GetFacingTile(struct Unit *unit, int *x, int *y)
{
    int tx = unit->x + sDirectionDx[unit->facing];
    int ty = unit->y + sDirectionDy[unit->facing];

    if (tx < 0 || ty < 0 || tx >= gMapSize.x || ty >= gMapSize.y) {
        tx = unit->x;
        ty = unit->y;
    }

    *x = tx;
    *y = ty;
}

bool FreeMove_FindInteractTarget(struct Unit *unit,
                                 struct FreeMoveInteractTarget *out)
{
    int x, y, i;

    out->kind = FM_INTERACT_NONE;

    /* 1. 脚下：访问/制压/宝箱/商店 */
    out->cmd = GetAvailableTileEventCommand(unit->x, unit->y);
    if (out->cmd != TILE_COMMAND_NONE) {
        out->kind = FM_INTERACT_TILE;
        out->x = unit->x;
        out->y = unit->y;
        return TRUE;
    }

    /* 2. 四邻：门/吊桥（不看朝向） */
    FreeMove_GetFacingTile(unit, &x, &y);
    out->cmd = GetAvailableTileEventCommand(x, y);
    if (out->cmd == TILE_COMMAND_DOOR || out->cmd == TILE_COMMAND_BRIDGE) {
        out->kind = FM_INTERACT_TILE;
        out->x = x;
        out->y = y;
        return TRUE;
    }

    /* 3. 四邻兜底：站在两个门中间时，按顺序找第一个能开的 */
    for (i = 0; i < 4; ++i) {
        x = unit->x + sNeighborDx[i];
        y = unit->y + sNeighborDy[i];

        if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
            continue;

        out->cmd = GetAvailableTileEventCommand(x, y);
        if (out->cmd == TILE_COMMAND_DOOR || out->cmd == TILE_COMMAND_BRIDGE) {
            out->kind = FM_INTERACT_TILE;
            out->x = x;
            out->y = y;
            return TRUE;
        }
    }

    /* 4. 相邻对话（两种 pid 顺序都试） */
    for (i = 0; i < 4; ++i) {
        struct Unit *target;
        int uid;

        x = unit->x + sNeighborDx[i];
        y = unit->y + sNeighborDy[i];

        if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
            continue;

        uid = gMapUnit[y][x];
        if (uid == 0)
            continue;

        target = GetUnit(uid);

        if (target == NULL || target->pinfo == NULL)
            continue;

        if (target->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_HIDDEN))
            continue;

        if (CheckAvailableTalkEvent(unit->pinfo->id, target->pinfo->id)
            || CheckAvailableTalkEvent(target->pinfo->id, unit->pinfo->id)) {
            out->kind = FM_INTERACT_TALK;
            out->x = x;
            out->y = y;
            out->uid = uid;
            return TRUE;
        }
    }

    return FALSE;
}

bool FreeMove_RunInteractTarget(struct Unit *unit,
                                struct FreeMoveInteractTarget const *t)
{
    switch (t->kind) {
    case FM_INTERACT_TILE:
        return FreeMove_TryTileEvent(unit, t->x, t->y);

    case FM_INTERACT_TALK: {
        struct Unit *target = GetUnit(t->uid);

        if (target == NULL || target->pinfo == NULL)
            return FALSE;

        if (CheckAvailableTalkEvent(unit->pinfo->id, target->pinfo->id))
            StartAvailableTalkEvent(unit->pinfo->id, target->pinfo->id);
        else
            StartAvailableTalkEvent(target->pinfo->id, unit->pinfo->id);

        return TRUE;
    }
    }

    return FALSE;
}
```

```c
bool FreeMove_CheckTilePrecondition(struct Unit *unit, int x, int y, int cmd)
{
    switch (cmd) {
    case TILE_COMMAND_VISIT:
    case TILE_COMMAND_PILLAGE:
        return TRUE;

    case TILE_COMMAND_SEIZE:
        return (UNIT_ATTRIBUTES(unit) & UNIT_ATTR_LORD) ? TRUE : FALSE;

    case TILE_COMMAND_CHEST:
    case TILE_COMMAND_DOOR:
    case TILE_COMMAND_BRIDGE:
        return FreeMove_CheckKey(unit, x, y);

    case TILE_COMMAND_ARMORY:
    case TILE_COMMAND_VENDOR:
        return TRUE;

    case TILE_COMMAND_SECRET:
        return FindUnitItemSlot(unit, IID_MEMBERCARD) >= 0;

    default:
        return FALSE;
    }
}

bool FreeMove_CheckKey(struct Unit *unit, int x, int y)
{
    return GetUnitKeyItemSlotForTerrain(unit, gMapTerrain[y][x]) >= 0;
}

void FreeMove_ConsumeTileKey(struct Unit *unit, int x, int y, int cmd)
{
    int slot;

    if (cmd != TILE_COMMAND_CHEST && cmd != TILE_COMMAND_DOOR
        && cmd != TILE_COMMAND_BRIDGE)
        return;

    slot = GetUnitKeyItemSlotForTerrain(unit, gMapTerrain[y][x]);
    if (slot >= 0)
        UnitUpdateUsedItem(unit, slot);
}

bool FreeMove_TryInteract(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct FreeMoveInteractTarget target;

    EndMapUi();                       /* 事件/商店会自己重画，先收掉 */

    if (!FreeMove_FindInteractTarget(fm->unit, &target)) {
        FreeMove_RestoreMapUi();
        return FALSE;
    }

    if (!FreeMove_RunInteractTarget(fm->unit, &target)) {
        FreeMove_RestoreMapUi();       /* 前置条件不满足（没钥匙等） */
        return FALSE;
    }

    fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;
    return TRUE;
}
```

> 只有真的起了事件/商店才置 `NEEDS_SYNC`：事件结束后回 IDLE 的第一帧要重新认人、
> 重建 `gMapUnit`、恢复 UI。没找到目标或前置条件不满足时立刻恢复 UI 并返回 `FALSE`，
> 由 IdleLoop 播失败音。

### A.5 UI 与单位

```c
void FreeMove_RestoreMapUi(void)
{
    if (FindProc(ProcScr_UnitMapUi) != NULL)
        return;
    if (FindProc(ProcScr_UnitBurstMapUi) != NULL)
        return;
    if (FindProc(ProcScr_TerrainMapUi) != NULL)
        return;

    StartMapUi();
}

void FreeMove_EnsureMu(struct FreeMoveProc *fm)
{
    struct Unit *unit = gActiveUnit;
    struct MuProc *mu;

    if (unit == NULL)
        return;

    /* StartMu 在 4 个槽全占时会解引用 NULL，所以先问 CanStartMu */
    mu = GetUnitMu(unit);
    if (mu == NULL && CanStartMu())
        mu = StartMu(unit);

    fm->mu = mu;

    if (mu != NULL) {
        /* 待机用地图精灵可见；Mu 只 HideMu 留好，走路时再 ShowMu */
        SetMuDefaultFacing(mu);
        HideMu(mu);
    }

    ShowUnitSprite(unit);
}

bool FreeMove_SyncFromWorld(struct FreeMoveProc *fm)
{
    struct Unit *unit = GetUnit(gAction.instigator);

    if (!FreeMove_UnitIsControllable(unit)) {
        unit = FreeMove_SelectDefaultUnit();
        if (unit == NULL)
            return FALSE;

        gAction.instigator = unit->id;
    }

    fm->unit = unit;
    gActiveUnit = unit;
    gActiveUnitId = unit->id;

    RefreshEntityMaps();
    RenderMap();
    RefreshUnitSprites();

    gBmSt.cursor.x = unit->x;
    gBmSt.cursor.y = unit->y;
    SetMapCursorPosition(unit->x, unit->y);
    gPlaySt.x_cursor = unit->x;
    gPlaySt.y_cursor = unit->y;

    FreeMove_EnsureMu(fm);
    FreeMove_RestoreMapUi();

    return TRUE;
}

void FreeMove_AfterStatScreen(struct FreeMoveProc *fm)
{
    InitBmDisplay();
    SetBlendNone();

    FreeMove_SyncFromWorld(fm);
}
```

> `StartModernStatScreen` 会 `EndAllMus()` + 清 `HIDDEN` + `ShowUnitSprite`，
> 而它的脚本结束时**不**调 `InitBmDisplay`（player phase 是由 `L_PLAYERPHASE_5`
> 里的 `PlayerPhase_0801BD08` 补的）。自由移动必须自己补。

```c
bool FreeMove_UnitIsControllable(struct Unit *unit)
{
    if (unit == NULL || unit->pinfo == NULL)
        return FALSE;

    if (UNIT_FACTION(unit) != FACTION_BLUE)
        return FALSE;

    if (unit->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_NOT_DEPLOYED
                       | UNIT_FLAG_RESCUED | UNIT_FLAG_HIDDEN
                       | UNIT_FLAG_UNDER_ROOF))
        return FALSE;

    if (unit->status == UNIT_STATUS_SLEEP || unit->status == UNIT_STATUS_BERSERK)
        return FALSE;

    if (unit->x < 0 || unit->y < 0)
        return FALSE;

    return TRUE;
}

struct Unit *FreeMove_SelectDefaultUnit(void)
{
    struct Unit *roy = GetUnitByPid(PID_ROY);
    int i;

    if (FreeMove_UnitIsControllable(roy))
        return roy;

    for (i = 1; i <= UNIT_AMOUNT_BLUE; ++i) {
        struct Unit *unit = GetUnit(i);

        if (FreeMove_UnitIsControllable(unit))
            return unit;
    }

    return NULL;
}

void FreeMove_SwitchUnit(struct FreeMoveProc *fm)
{
    struct Unit *current = fm->unit;
    int start = (current != NULL) ? current->id : 0;
    int i;

    if (current == NULL)
        return;

    for (i = 1; i <= UNIT_AMOUNT_BLUE; ++i) {
        int id = start + i;
        struct Unit *unit;

        if (id > UNIT_AMOUNT_BLUE)
            id -= UNIT_AMOUNT_BLUE;

        unit = GetUnit(id);
        if (!FreeMove_UnitIsControllable(unit))
            continue;

        EndAllMus();                 /* 旧 Mu 必须先收，否则槽位不够 */

        fm->unit = unit;
        fm->facing = FACING_DOWN;

        gActiveUnit = unit;
        gActiveUnitId = unit->id;
        gAction.instigator = unit->id;

        FreeMove_CenterCamera(unit);
        RenderMap();                 /* 相机跨屏跳过去，必须整屏重画 */

        gBmSt.cursor.x = unit->x;
        gBmSt.cursor.y = unit->y;
        SetMapCursorPosition(unit->x, unit->y);
        gPlaySt.x_cursor = unit->x;
        gPlaySt.y_cursor = unit->y;

        FreeMove_EnsureMu(fm);       /* 新单位的 Mu 建好即隐藏、精灵可见 */
        return;
    }

    PlaySe(SONG_6C);                 /* 只有一个人可操控 */
}
```

### A.6 开关、事件包装与菜单

```c
bool FreeMove_IsEnabled(void)
{
    return (gPlaySt.flags & PLAY_FLAG_FREEMOVE) ? TRUE : FALSE;
}

void FreeMove_Enable(void)  { gPlaySt.flags |= PLAY_FLAG_FREEMOVE; }
void FreeMove_Disable(void) { gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE; }

/* EvtFunc 的签名是 void (*)(ProcPtr) */
void FreeMove_EnableEvent(ProcPtr unused)  { FreeMove_Enable(); }
void FreeMove_DisableEvent(ProcPtr unused) { FreeMove_Disable(); }

void FreeMove_ExitEvent(ProcPtr unused)
{
    struct FreeMoveProc *fm = (void *) FindProc(ProcScr_FreeMove);

    if (fm != NULL)
        fm->flags |= FREEMOVE_FLAG_PENDING_END;
}
```

```c
static fu8 FreeMoveMenu_Leave_Select(struct MenuProc *menu, struct MenuEntProc *ent)
{
    struct FreeMoveProc *fm = (void *) FindProc(ProcScr_FreeMove);

    if (fm != NULL)
        fm->flags |= FREEMOVE_FLAG_PENDING_END;

    return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A | MENU_ACTION_CLEAR;
}

struct MenuEntInfo CONST_DATA MenuEntInfo_FreeMove[] = {
    {
        .label = TEXT("　状況", " Status"),
        .msg_help = MSG_655,
        .available = MenuEntryEnabled,
        .on_select = MapMenu_Status_Select,
    },
    {
        .label = TEXT("　設定", " Options"),
        .msg_help = MSG_656,
        .available = MenuEntryEnabled,
        .on_select = MapMenu_Options_Select,
    },
    {
        .label = TEXT("　中断", " Suspend"),
        .msg_help = MSG_657,
        .available = MapMenu_Suspend_Available,
        .on_select = MapMenu_Suspend_Select,
    },
    {
        .label = TEXT("　探索終了", " Leave"),
        .msg_help = MSG_658,
        .available = MenuEntryEnabled,
        .on_select = FreeMoveMenu_Leave_Select,
    },
    { 0 },
};

struct MenuInfo CONST_DATA MenuInfo_FreeMove = {
    .rect = { 1, 2, 6, 0 },
    .entries = MenuEntInfo_FreeMove,
    .on_b_press = MenuActionClose,
    .on_r_press = MenuActionHelpBox,
    .on_help_box = MenuHelpBoxRegular,
};
```

> `MSG_655/656/657/658` 是 `MenuInfo_Map` 用的帮助文本 id。菜单里的「中断」沿用
> `MapMenu_Suspend_Select`，最终写死 `SUSPEND_POINT_PLAYER_PHASE`（§9.5）。

### A.7 需要补的 extern

| 符号 | 位置 | 说明 |
|---|---|---|
| `ProcScr_StartMapUi` | `mapui.h` | 目前只在 `mapui.c`；要在 `RestoreMapUi` 里判重用 |
| `StartAvailableMoveEvents` | `playerphase.h` | 已有 |
| `GetUnitKeyItemSlotForTerrain` / `UnitUpdateUsedItem` | `unit.h` / `item.h` | 已有 |
| `GetAvailableTileEventCommand` / `StartAvailableTileEvent` | `eventinfo.h` | 已有 |
| `FindUnitItemSlot` | `item.h` | 已有 |
| `GetUnitByPid` | `unit.h` | 已有 |

---

## 附录 B：逐帧时序（示意）

假设速度 `0x18`（约 11 帧/格），没有淡入淡出；帧号只是示意。

| 帧 | tree 2（地图/阶段） | tree 3（事件/UI/菜单） | tree 5（Mu） | lock |
|---|---|---|---|---|
| 0 | BmMain 在 `DURINGPHASE`，`SpawnProcLocking(ProcScr_FreeMove)`；FreeMove 到 `PROC_YIELD` | — | — | 0 |
| 1 | FreeMove `Init`：选人/清 gAction/刷实体/相机/`EnsureMu`（建好即隐藏） | 无 | Mu 已建、`INACTIVE`、隐藏 | 0 |
| 2 | `Init` 末尾 `PROC_YIELD`；脚本进 `IDLE`；地图精灵可见 | — | — | 0 |
| 3 | `IdleLoop`：`held` 有右 → `CanStep` 通过 → `pending_dir` → `Proc_Break` | 地图 UI 跟随 cursor | — | 0 |
| 4 | `BeginStep`：`ShowMu` + `HideUnitSprite`，`WALKING=1`，`SetMuMoveScript`（SET_SPEED/FACE/MOVE/HALT/…） | — | state=`MOVEMENT`，逐帧推进 | 0 |
| 5–14 | `WaitStep`：`IsMuActive` 为真 | — | 精灵逐像素移动；`cam_b` 写相机 | 0 |
| 15 | `WaitStep`：到格 → `HALT` → `INACTIVE` → `Proc_Break` | — | `INACTIVE` | 0 |
| 16 | `CommitStep`：坐标/`gMapUnit`/cursor/视野；`RefreshUnitSprites`；仍 `WALKING` → `HideUnitSprite` | — | 仍在终点、可见 | 0 |
| 17 | `GOTO(IDLE)`：同一帧 `IdleLoop` 仍按住右 → 下一格（回帧 4）；松手则 `EndWalk` | — | `HideMu`，地图精灵显示 | 0 |
| 18 | `IDLE`：A → `Goto(INTERACT)` → `EndMapUi` → 命中宝箱 → `StartAvailableTileEvent` | 事件 proc 在 `SpawnProc` 里 `LockGame()` | — | 1 |
| 19+ | **tree 2 不跑** | 事件解释器逐条执行 | `INACTIVE` | 1 |
| N | — | `EvtEnd` → `Event_OnEnd` → `UnlockGame` | — | 0 |
| N+1 | FreeMove 的 `AfterEvent` → `SyncFromWorld`（重认人、刷实体/精灵、`EnsureMu`、`RestoreMapUi`） | 地图 UI 重开 | 隐藏 Mu 重建 | 0 |

关键点：

- `LockGame` 发生在**事件 proc 的第一次执行**里（`SpawnProc` 的 `StepProcScr`），
  也就是帧 18 的 tree 2 还没退出时；tree 2 这一帧剩下的代码照跑，下一帧才冻。
- `UnlockGame` 发生在 tree 3 的事件结束帧；tree 2 这一帧**已经跑过了**，
  所以自由移动要到下一帧才继续。
- 返回后的恢复逻辑放在脚本的 `FreeMove_AfterEvent`（`INTERACT` 标签里
  `PROC_CALL` 之后执行），而不是靠 tree 2 每帧轮询 `IsEventRunning()`。
- 帧 16、17 之间还会经过 `STEP_EVENT`（`PROC_CALL_2(RunStepEvents)`）；
  没有落地事件时同帧继续回 IDLE。

---

## 附录 C：Mu 命令编码与速度

### C.1 命令字节

`SetMuMoveScript` 按字节逐条执行；`MOVE_CMD_END = -1` 存进去就是 `0xFF`。

| 命令 | 值 | 参数 | 行为 |
|---|---|---|---|
| `MOVE_CMD_MOVE_LEFT` | `0` | — | 设朝向左，state=`MOVEMENT` |
| `MOVE_CMD_MOVE_RIGHT` | `1` | — | 同上，右 |
| `MOVE_CMD_MOVE_DOWN` | `2` | — | 同上，下 |
| `MOVE_CMD_MOVE_UP` | `3` | — | 同上，上 |
| `MOVE_CMD_HALT` | `4` | — | `HaltMu`：state=`INACTIVE` |
| `MOVE_CMD_FACE_LEFT` | `5` | — | 只转向，继续读下一条 |
| `MOVE_CMD_FACE_RIGHT` | `6` | — | 同上 |
| `MOVE_CMD_FACE_DOWN` | `7` | — | 同上 |
| `MOVE_CMD_FACE_UP` | `8` | — | 同上 |
| `MOVE_CMD_SLEEP` | `9` | 1 字节帧数 | `move_clock_q4 = n`，`SLEEPING`，每帧 -1，到 0 回 `MOVEMENT` |
| `MOVE_CMD_BUMP` | `10` | — | 撞墙演出（`StartMuFogBump`），结束后继续脚本 |
| `MOVE_CMD_UNK11` | `11` | — | 未知/未用 |
| `MOVE_CMD_SET_SPEED` | `12` | 1 字节 Q4 速度 | 写 `mu->move_config` |
| `MOVE_CMD_CAMERA_ON` | `13` | — | `cam_b = TRUE` |
| `MOVE_CMD_CAMERA_OFF` | `14` | — | `cam_b = FALSE` |
| `MOVE_CMD_END` | `0xFF` | — | 结束 Mu proc（不要用在每格脚本里） |

### C.2 速度与帧数

每格需要累计 `16 << 4 = 256`（`Mu_OnStateMovement` 的阈值是
`(move_clock_q4 >> 4) >= 16`）。每帧加 `speed`，所以：

```
每格帧数 ≈ ceil(256 / speed)
```

| `SET_SPEED` | 帧/格 | 感觉 |
|---|---|---|
| `0x08` | 32 | 很慢（演出） |
| `0x10` | 16 | 默认偏慢 |
| `0x14` | 13 | 接近原版步行 |
| `0x18` | 11 | 推荐起点 |
| `0x20` | 8 | 快走 |
| `0x40` | 4 | 跑 |
| `0x80` | 2 | 很快 |
| `0xFF` | 2 | 极限 |

- `speed == 0` 时 `GetMuQ4MovementSpeed` 回落到默认速度（0 表示「没设」），不是停住。
- 想按职业/地形调速，在 `FreeMove_StartStep` 里选值；不要改 `config_walk_speed`。

### C.3 撞墙演出（P3）

```c
u8 bump[4];

bump[0] = MOVE_CMD_FACE_BASE + dir;
bump[1] = MOVE_CMD_BUMP;
bump[2] = MOVE_CMD_HALT;
bump[3] = MOVE_CMD_END;

SetMuMoveScript(fm->mu, bump);
```

像正常一步一样等 `IsMuActive` 变假，但不提交坐标。

---

## 附录 D：各交互类型的数据与脚本模板

> 数据写在每章 `events/chN.c` 的 `event_list_tile` / `event_list_talk` 里；脚本是普通
> `EventScr`。**C 侧只做前置检查**，效果全部交给事件。

### D.1 村庄（访问）

```c
EvtListTileMapChange(FLAG_CH1_VILLAGE, EventScr_Ch1_Village, 12, 19, TILE_COMMAND_VISIT)
```

```c
EventScr CONST_DATA EventScr_Ch1_Village[] = {
    EvtTalk(MSG_CH1_VILLAGE)
    EvtClearTalk
    EvtGiveItem(IID_VULNERARY)
    EvtEnd
};
```

`EvtListTileMapChange` 会在事件后自动补一次地图变更（村庄变成已访问）；一次性靠第一个
参数旗标。

### D.2 制压

```c
EvtListTile(FLAG_3, EVENT_NOSCRIPT, 20, 2, TILE_COMMAND_SEIZE)
```

`EVENT_NOSCRIPT` = 只置 `FLAG_3`、不进脚本；胜利由 `CheckChapterVictory` /
`event_script_victory` 走。调用方要检查 `UNIT_ATTR_LORD`。

### D.3 宝箱

```c
EvtListChest(FLAG_CH1_CHEST, IID_VULNERARY, 0, 5, 20, TILE_COMMAND_CHEST)
EvtListChest(FLAG_CH3_GOLDCHEST, IID_GOLD, 3000, 22, 12, TILE_COMMAND_CHEST)
```

- 第二个参数是 `iid`；`IID_GOLD` 时第三个参数是金额。
- `StartAvailableTileEvent` 走 `StartChestItemEvent` / `StartChestMoneyEvent`
  （都是 `StartEvent`，会 `LockGame`）。
- 钥匙由调用方检查/消耗：原版链路是 `UnitActionMenu_Chest_Select`
  （设 `gAction.id = ACTION_CHEST`、`item_slot`）→ `DoAction` →
  `DoItemAction` → `DoItemKeyAction()`（`UnitUpdateUsedItem` +
  `StartAvailableChestTileEvent` + 邻接门 + SE）。自由移动在
  `FreeMove_StartInteract` 里直接设好 `gAction` 后调用 `DoItemKeyAction()`，
  不再自己重复消耗逻辑；没钥匙时只有失败音（原版是菜单项隐藏）。

### D.4 门 / 吊桥

```c
EvtListDoor(FLAG_CH12_DOOR1, EVENT_NOSCRIPT, 7, 20, TILE_COMMAND_DOOR)
EvtListDrawbridge(FLAG_CH12_BRIDGE, EVENT_NOSCRIPT, 9, 7, TILE_COMMAND_BRIDGE)
```

`EVENT_NOSCRIPT` 时 `StartAvailableTileEvent` 直接做地图变更 + 置旗标。原版按四邻查；
自由移动先查脚下，再扫四邻（门/吊桥不看朝向）。

### D.5 商店

```c
EvtListShop(FLAG_CH1_ARMORY, ShopItems_Ch1_Armory, 4, 22, TILE_COMMAND_ARMORY)
EvtListShop(FLAG_CH1_VENDOR, ShopItems_Ch1_Vendor, 6, 18, TILE_COMMAND_VENDOR)
EvtListShop(FLAG_CH1_SECRET, ShopItems_Ch1_Secret, 11, 6, TILE_COMMAND_SECRET)
```

```c
u16 CONST_DATA ShopItems_Ch1_Armory[] = {
    IID_IRONSWORD,
    IID_JAVELIN,
    IID_VULNERARY,
    0,
};
```

秘店要额外检查 `IID_MEMBERCARD`；商店是菜单 proc，返回后要 `RestoreMapUi`。

### D.6 对话

```c
EvtListTalk(FLAG_CH2_ROYDIECK, EventScr_Ch2_DieckTalk, PID_ROY, PID_DIECK)
EvtListTalk(FLAG_CH2_ROYDIECK, EventScr_Ch2_DieckTalk, PID_DIECK, PID_ROY)
```

`EvtListCmd_Talk` 按顺序比较 `(pid_a, pid_b)`；建议两种顺序都查（数据里通常也写两条，
共用同一个旗标）。

### D.7 落地事件（`event_list_move`）

```c
EvtListFlag(FLAG_CH2_REINFORCE, EventScr_Ch2_Reinforce, FLAG_101)
EvtListArea(FLAG_CH2_TRAPROOM, EventScr_Ch2_TrapRoom, 3, 10, 8, 15)
EvtListFunc(FLAG_CH2_AMBUSH, EventScr_Ch2_Ambush, Chapter2_CheckAmbush)
```

扫描时 `EventInfo.x_location/y_location` 填的是**落地格**（`CheckAvailableMoveEvent`
用 `gActiveUnit->x/y`），列表项类型不限。旗标为 0 的条目每次都会触发，落地事件一般
要写旗标。

### D.8 地面道具

1. **复用宝箱数据**：放在 `TERRAIN_CHEST` 上，`EvtListChest(flag, iid, 0, x, y, TILE_COMMAND_CHEST)`。
2. **新增 `TILE_COMMAND_INTERACT`**：

   ```c
   EvtListTile(FLAG_CH1_POT, EventScr_Ch1_Pot, 7, 9, TILE_COMMAND_INTERACT)
   ```

   ```c
   EventScr CONST_DATA EventScr_Ch1_Pot[] = {
       EvtTalk(MSG_CH1_POT)
       EvtClearTalk
       EvtGiveItem(IID_VULNERARY)
       EvtEnd
   };
   ```

   `StartAvailableTileEvent` 加 case：

   ```c
   case TILE_COMMAND_INTERACT:
       StartEventFromInfo(&info);
       return;
   ```

   这条路径不消耗钥匙，适合「地上的东西/告示牌/机关」。

### D.9 一次性 vs 可重复

| 需求 | 列表项第一个参数 |
|---|---|
| 只能触发一次 | 非 0 旗标（注意章旗标 32 / 永久旗标 40 的上限） |
| 每次都触发 | `0` |
| 触发后置旗标但不跑脚本 | `EVENT_NOSCRIPT` |
| 条件触发 | `EvtListFunc(flag, script, MyCheck)` |

---

## 附录 E：UI 细则

### E.1 地图 UI 生命周期

| 动作 | 谁做 | 说明 |
|---|---|---|
| 开 | `StartMapUi()` | spawn `ProcScr_StartMapUi`（tree 3），等淡入后 `DoStartMapUi` |
| 关 | `EndMapUi()` | 结束三个 MapUi proc，`SetBlendNone` + `ClearUi` |
| 跟人 | 每格提交时同步 `gBmSt.cursor` | 两个 Loop 每帧读它 |
| 恢复 | `FreeMove_RestoreMapUi()` | 先查已有 proc，避免重复 spawn |

进事件 / 商店 / 状态画面 / 小地图 / 菜单前先 `EndMapUi()`；返回后统一
`RestoreMapUi()`。

- **VRAM 别名（2026-12-12 修过）**：`DoStartMapUi` 把 `Img_MapUiElements` 解压到
  `BGCHR_MAPUI_100`，即 **0x06002000**；获得道具等弹窗的文字字形用
  `BGCHR_0_TEXT_POPUP`，也是 0x2000。所以事件/陷阱演出前必须先 `EndMapUi()`，
  结束后再 `RestoreMapUi()`（`StartMapUi` 会重新解压 `Img_MapUiElements`）。
  落地事件走 `FREEMOVE_FLAG_NEEDS_SYNC`：`RunStepEvents` 起事件前 `EndMapUi`，
  回 IDLE 时 `SyncFromWorld` 统一恢复 UI；踩到火/桩时 `CommitStep` 也先 `EndMapUi`。
- **交互/事件入口要用 `PROC_CALL_2`**：`RunCore` 在 `StepProcScr` 之后会立刻跑
  新的 repeat 函数。`L_FREEMOVE_INTERACT` 如果写成 `PROC_CALL(StartInteract)` +
  `PROC_GOTO(IDLE)`，同一帧 IDLE 就会看到 `NEEDS_SYNC` 而 `RestoreMapUi`，
  在事件真正开始前把面板重新铺到 0x2000。返回 FALSE 让本帧停在 `CALL_2` 上才安全。
- **`FreeMove_EndMapUi`**：`EndMapUi` 不会结束 `RestoreMapUi` 刚 spawn 的
  `ProcScr_StartMapUi`；自由移动要连它一起 `Proc_EndEach`，否则事件期间它仍会
  `DoStartMapUi`。

### E.2 状态画面

```c
EndMapUi();
StartModernStatScreen(gActiveUnit, proc);   /* SpawnProcLocking，锁住本 proc */
Proc_Goto(proc, L_FREEMOVE_IDLE);           /* 等锁释放 */
```

返回后的第一帧：

```c
InitBmDisplay();            /* 等价 PlayerPhase_0801BD08 */
SetBlendNone();
FreeMove_SyncFromWorld(fm);
```

`StartModernStatScreen` 会 `EndAllMus()`、清 `HIDDEN`、`ShowUnitSprite`；它结束时
**不**调 `InitBmDisplay`，所以这三步必须自己补。

### E.3 小地图

```c
EndMapUi();
StartMinimap();             /* tree 3，内部 LockGame + ClearUi + 关门后 UnlockGame */
Proc_Goto(proc, L_FREEMOVE_IDLE);
```

返回后 `RestoreMapUi()`。

### E.4 交互提示（A 按钮）

```c
void FreeMove_PutInteractHint(struct Unit *unit)
{
    if (IsMapFadeActive())
        return;

    if (GetAvailableTileEventCommand(unit->x, unit->y) != TILE_COMMAND_VISIT)
        return;

    /* 和 config.c 一样：A 按钮图形用 Pal_PlayRankTimeOBJ */
    ApplyPalette(Pal_PlayRankTimeOBJ, 0x10 + FREEMOVE_A_PAL);

    PutSysAButton(SCREEN_TILE_IX(unit->x) + 4,
                  SCREEN_TILE_IY(unit->y) - 4,
                  FREEMOVE_A_PAL);
}
```

- `SCREEN_TILE_IX(x) = x * 16 - gBmSt.camera.x`，`SCREEN_TILE_IY` 同理。
- **调色板**：`PutSysAButton` 的 CHR 来自 `Img_SystemObjects`，但颜色要用
  `Pal_PlayRankTimeOBJ`（`config.c` 也是 `ApplyPalette(Pal_PlayRankTimeOBJ, 0x12)`
  后 `PutSysAButton(..., 0x12)`）。自由移动里把它加载到空闲的
  `OBPAL_MOVEPATH`（3），每帧画提示时重设（状态画面/事件会冲掉 OBJ 调色板）。
- `OnMain` 每帧开头 `ClearSprites()`，所以不用手动擦除。**idle 时按脚下格画，
  走路时（`FreeMove_WaitStep`）按「本步目标格」每帧画**：一整步约 8 帧都可见，
  路过可交互格不会只闪 1 帧；停下后自然切回脚下格。
- 每帧扫 `event_list_tile` 可以接受；嫌重就只在位置变化时算一次并缓存。
  走路帧扫描用的是目标格 `(fm->x_to, fm->y_to)`（`FreeMove_PutInteractHintAt`），
  所以提示会提前一步出现在要踏上的格子上。
- D1 起按 A 会 `EndMapUi` + `StartAvailableTileEvent(x,y)` 起脚下事件，回 IDLE 后
  由 `NEEDS_SYNC` 的 `SyncFromWorld` 恢复。

### E.5 光标

不画 `PutMapCursor`；`gBmSt.cursor` 仍要维护（地图 UI/存档/事件都读）。
`SetMapCursorPosition(x,y)` 只影响光标精灵，没有副作用。要做「相邻格提示」用
`PutSysArrow` / `PutSysAButton`，不要用 `LimitView`。

---

## 附录 F：性能与刷新策略

| 操作 | 量级 | 每格都做？ | 替代 |
|---|---|---|---|
| `gMapUnit[old] = 0; gMapUnit[new] = id` | O(1) | 是 | — |
| `SetMapCursorPosition` | O(1) | 是 | — |
| `RefreshEntityMaps` | O(地图格 + 单位) | 仅 `vision != 0` | 必须每格（还要更新 `gMapUnit`/hidden） |
| `RenderMap` | O(屏幕格 15×10) | 仅 `vision != 0` / 地图变化 | 雾章改成只重画 `gMapFog` 变化的格子（E2） |
| `RefreshUnitSprites` | O(单位 + 陷阱) | **每格提交一次**（把精灵放到新格） | 可改为只挪 `map_sprite->x/y`（E2） |
| `GetAvailableTileEventCommand` | O(列表条数) | 仅 idle | 缓存 |
| `DoHandleStepTraps` | O(陷阱数 32) | 是 | — |
| `StartMu` / `EndAllMus` | 解压/抢槽 | **不是**每格 | 整个探索期一个（隐藏）Mu |

第一版策略：

1. 室外章（`vision == 0`）：每格更新 `gMapUnit` + cursor + 陷阱；提交时
   `RefreshUnitSprites` 一次把地图精灵放到新格（连续走时再 `HideUnitSprite`）。
2. 雾章：每格 `RefreshEntityMaps` 后，只重画「操控单位旧/新位置视野菱形的并集」
   里且在屏幕窗口内的格子（E2）。并集借 `gMapOther` 临时算，不新增 RAM；
   视野大于 5 时退回整屏 `RenderMap`。相机滚动时新进屏的列/行由 map task 自己
   补画，所以不需要整屏刷新。整段由 `CONFIG_FREEMOVE_FOG_FAST_REFRESH` 控制，
   置 0 即回到逐格整屏刷新。
3. 走路动画期间不要刷精灵；提交时的这次刷新是必须的。要省，可以只更新
   `unit->map_sprite->x/y`，但要确认精灵按 y 排序的规则（见 E2）。

---

## 附录 G：边界场景清单

| 场景 | 期望行为 | 处理位置 |
|---|---|---|
| 按住方向撞墙 | 不移动；可选 BUMP 演出 | `CanStep` / 附录 C.3 |
| 方向键斜按 | 按固定优先级取一个 | `GetHeldDirection` |
| 地图边缘 | 相机 clamp；`CanStep` 挡住 | `GetCameraCenteredX/Y` |
| 雾里的敌人 | 挡住（原版是 BUMP + `ACTION_TRAPPED`） | `CanStep` 查 `gMapHidden` |
| 目标格被增援占了 | 放弃这一步 | `CommitStep` 二次校验 |
| 动画中途人被事件挪走 | 放弃提交，刷新精灵即可（当前实现不置 `NEEDS_SYNC`） | `CommitStep` |
| Mu 被 `EndAllMus` 收掉 | 视为一格结束；重建 Mu | `WaitStep` / `EnsureMu` |
| 4 个 Mu 槽全占 | 没有 Mu 动画，`CommitStep` 直接落地；地图精灵始终可见 | `EnsureMu` |
| 陷阱打死自己 | 退出探索 / 游戏结束规则 | `CommitStep` 后查 HP |
| 事件把自己移走/删掉 | 退出探索 | `SyncFromWorld` 返回 `FALSE` |
| 事件改阵营 | 重新判 `UnitIsControllable` | `SyncFromWorld` |
| 事件切地图 | 章节流程接管 | `EvtSetMap` / `EndMapMain` |
| 事件里又起事件 | 入队（容量 8，注意越界） | 事件层 |
| A 按住不放 | 只触发一次 | 用 `pressed` |
| 交互后仍按方向 | 回 idle 立即继续走 | `IdleLoop`（可选要求重按） |
| 按 B（禁用退出） | 无操作或提示 | `flags` 配置 |
| SELECT 只有一个可控单位 | SE 失败音 | `SwitchUnit` |
| 换到的人不在场 | 跳过 | `UnitIsControllable` |
| 商店没开成 | 商店自己处理；回来恢复 UI | `RestoreMapUi` |
| 秘店没会员卡 | 不触发 | `CheckTilePrecondition` |
| 宝箱/门没钥匙 | 不触发，SE | `CheckKey` |
| 宝箱旗标已置 | `GetAvailableTileEventCommand` 返回 NONE | 数据 |
| 探索中被事件结束章节 | `EndMapMain` 结束 BmMain（连带本 proc） | 事件层 |
| 读档 flag 在但单位无效 | 默认选人；都没有则退出 | `Init` / `SyncFromWorld` |

---

## 附录 H：实施 diff 计划

| 文件 | 阶段 | 改动 | 风险 |
|---|---|---|---|
| `include/bm.h` | P0 | `PLAY_FLAG_7` → `PLAY_FLAG_FREEMOVE` | 低 |
| `include/freemove.h` | P0 | 新文件：标签、结构、API | 低 |
| `src/Common/gameflow/freemove.c` | P0–P3 | 新文件：proc + 移动 + 交互 + UI | 中 |
| `src/Common/map/bm.c` | P0 | `BmMain_StartPhase` 蓝方分支 `if/else` | 低 |
| `src/Common/chapter/chapter.c` | P0 | `StartChapter` 清 flag | 低 |
| `include/mapui.h` | P1（可选） | 补 `ProcScr_StartMapUi` extern | 低 |
| `include/eventinfo.h` + `eventinfo.c` | P3 | `TILE_COMMAND_INTERACT` + case | 低 |
| `gameinfo/chapterinfo/events/chN.c` | P2+ | 测试章的交互数据 | 低 |
| `src/Test/fixtures/test-chapter.c` | 测试 | 开场事件里 `EvtFunc(FreeMove_EnableEvent)` | 低（需许可才跑） |

提交切片：

1. **P0**：flag 改名 + proc 空壳 + `BmMain_StartPhase` 分支 + `StartChapter` 清零。
2. **P1**：`CanStep` + 单格 Mu + 提交 + 相机 + 地图 UI + 换人 + 状态画面/小地图恢复。
3. **P2**：交互（tile/talk/钥匙/商店恢复/事件后同步）。
4. **P3**：`TILE_COMMAND_INTERACT` + A 按钮提示 + 自定义菜单 + 撞墙/跑步动画。

每片单独 `make all`；不要混重构/格式化。

---

## 附录 I：验证与观测

> 本仓库约定：`make all` 通过即算 patch 完成；**未经用户明确要求不要跑模拟器测试**。

### I.1 静态检查

```sh
make all
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'     # 应无输出
grep -rn "PLAY_FLAG_7" src include                    # 应无残留
```

### I.2 代码自查

| 检查项 | 说明 |
|---|---|
| `PROC_MARK(PROC_MARK_2)` | 与 player phase 一致 |
| `StartMapUi` / `EndMapUi` 成对 | 交互/菜单/状态画面前关，返回后开 |
| `StartMu` / `EndMu` 成对 | 退出时 `EndAllMus`；每格不要重开 |
| 走路中 `RefreshUnitSprites` 后 `HideUnitSprite` | 否则叠影；落地刷新是故意的 |
| `gMapUnit` 与坐标一致 | 每次提交成对更新 |
| 事件起完后 `return` | 不要在 tree 2 轮询 |
| `pressed` 只用于动作，`held` 只用于方向 | 否则重复触发 |

### I.3 手动验收清单（若用户要求测试）

| 场景 | 期望 |
|---|---|
| 普通章节（flag 关） | 与改动前完全一致 |
| 测试章开场开 flag | 进入探索；能走；相机跟随 |
| 撞墙/边界/雾中敌人 | 不移动，无卡死 |
| A 在村庄/宝箱/门/商店上 | 触发对应流程；结束后能继续走 |
| 宝箱无钥匙 / 秘店无会员卡 | 不触发 |
| 对话 | 播完能继续走 |
| 按 B | 回敌方阶段（或按配置禁用） |
| 菜单 → 中断 → 读档 | 仍在探索、人在最后格 |
| 菜单 → 状态画面 / 小地图 | 回来后地图/精灵/UI 正常 |
| 事件里 `EvtNextChapter` | 正常切章，不残留 flag/UI/Mu |
| SELECT 换人 | 相机跟过去；旧单位不再被操控 |

### I.4 自动化建议

优先按 AGENTS.md §4 的「同步自检 case」：`FreeMove_CanStep`、
`FreeMove_UnitIsControllable`、`FreeMove_CheckTilePrecondition` 都是纯逻辑，适合在
testmenu 里直接断言；地图/事件行为放 `CHAPTER_TEST` 的 turn-1 事件，用
`gTestMenuProbe.case_id` 门控。不要用按键脚本测移动手感（帧时序不稳），除非被测
对象就是 UI。

---

## 附录 J：完整头文件（可直接落地）

> 这是按第一部分结论收敛后的**最终接口**。与附录 A 的速查相比，状态机把
> INTERACT / STATUS / MENU / MINIMAP 拆成了独立标签（不再用 `NEEDS_SYNC` 标志），
> 因为「等事件/等菜单」本来就该由脚本位置表达，而不是运行时布尔。
>
> 示例代码用 4 空格缩进便于阅读；落地时按仓库 kernel style 转成 Tab
> （`agent-guides/style/convert.py`）。

> **只暴露跨 TU 契约。** `bm.c` 只需要 `ProcScr_FreeMove`；A5 的测试章只需要
> `FreeMove_Enable`。标签、`struct FreeMoveProc`、`FreeMoveInteractTarget`、菜单表、
> proc 回调、纯判定、`Disable/IsEnabled/RequestExit` 和 Mu/UI 辅助函数全部是
> `freemove.c` 的内部实现，落地时加 `static`——否则改状态机就会牵动头文件和别的 TU。
> 等真实章节脚本要开关时，再在头文件加一个 `FreeMove_EnableEvent` wrapper。

```c
/* include/freemove.h */
#pragma once

#include "prelude.h"
#include "proc.h"

/*
 * FreeMovement: a map mode where the player walks the controlled unit
 * tile by tile and interacts with map objects through the event layer.
 *
 * Only the cross-file contract lives here.  Everything else (script
 * labels, struct FreeMoveProc, the menu table, the proc callbacks, the
 * pure checks and the Mu/UI helpers) is static inside freemove.c.
 */

extern struct ProcScr CONST_DATA ProcScr_FreeMove[];

/*
 * The test chapter enables the mode directly.  Real chapter scripts get
 * a FreeMove_EnableEvent wrapper once one needs it; until then the
 * disable/pending-exit helpers stay static inside freemove.c.
 */
void FreeMove_Enable(void);
```

---

## 附录 K：完整实现草案（`src/Core/FreeMu/`）

> ⚠️ **2026-12-12：本附录是早期草案，已落后于实际实现，不要照抄。** 当前代码按职责
> 拆在 `src/Core/FreeMu/`：
> - `freemove.c`：`ProcScr_FreeMove`、`Init/IdleLoop/Exit/OnEnd`、`FreeMove_Enable`；
> - `freemove-unit.c`：选人、可操控判定、`gAction` 锚点、相机、隐藏 Mu、`SyncFromWorld`；
> - `freemove-move.c`：单格判定 / Mu 动画 / 落地提交 / `EndWalk`（C2–C3 已落地）；
> - `freemove-ui.c`：地图 UI、L 菜单、R 状态画面、START 小地图；
> - `freemove-internal.h`：模块内私有契约。
>
> 精灵策略以 §6.4 / §9.1 的「待机显示普通 unit sprite，只有走路时显示 Mu」修订为
> 准；下文脚本里 INIT 的 `FreeMove_HideSprite`、`EnsureMu` 里的 `HideUnitSprite`、
> `CommitStep` 里的 `HideUnitSprite` 都已过时。下面的代码仍可用来看思路，但字段、
> 函数名和锁/让帧细节以实际源码为准。

> 下面是**按最终状态机写全的实现草案**。它不是从仓库里摘出来的（仓库还没有这个
> 文件），但每个被调用的符号都存在。落地时先过一遍 `make all`，再按附录 L 的
> 小步 diff 分开提交。
>
> **函数体里省略了 `static`，只为阅读。** 除 `ProcScr_FreeMove` 和
> `FreeMove_Enable` 外，本附录里的所有函数、结构体、标签和菜单表都应私有到模块内；
> `freemove.h` 不应出现它们。

### K.1 include 与静态表

```c
#include "freemove.h"

#include "hardware.h"
#include "faction.h"
#include "bm.h"
#include "unit.h"
#include "map.h"
#include "mapwork.h"
#include "playerphase.h"
#include "mu.h"
#include "eventinfo.h"
#include "mapui.h"
#include "minimap.h"
#include "menu.h"
#include "menuinfo.h"
#include "item.h"
#include "action.h"
#include "trap.h"
#include "sound.h"
#include "statscreen.h"
#include "text.h"

#include "constants/iids.h"
#include "constants/msg.h"
#include "constants/pids.h"
#include "constants/songs.h"
#include "constants/videoalloc_global.h"

/* 速度由 CONFIG_FREEMOVE_WALK_SPEED_Q4 决定（默认 0x20 = 2 px/帧） */

/* 下标就是 FACING_LEFT/RIGHT/DOWN/UP */
static i8 CONST_DATA sDirectionDx[4] = { -1, +1,  0,  0 };
static i8 CONST_DATA sDirectionDy[4] = {  0,  0, +1, -1 };

/* 四邻：上、下、左、右（只用于兜底） */
static i8 CONST_DATA sNeighborDx[4] = {  0,  0, -1, +1 };
static i8 CONST_DATA sNeighborDy[4] = { -1, +1,  0,  0 };

static void FreeMove_StartStep(struct FreeMoveProc *fm, u8 dir);
static void FreeMove_EnsureMuAuto(ProcPtr proc);
static void FreeMove_HideSprite(ProcPtr proc);
static fu8 FreeMoveMenu_Leave_Select(struct MenuProc *menu, struct MenuEntProc *ent);
```

### K.2 proc 脚本

```c
struct ProcScr CONST_DATA ProcScr_FreeMove[] = {
    PROC_19,
    PROC_MARK(PROC_MARK_2),
    PROC_ONEND(FreeMove_OnEnd),
    PROC_YIELD,

PROC_LABEL(L_FREEMOVE_INIT),
    PROC_CALL(FreeMove_Init),
    PROC_YIELD,

    PROC_CALL(RefreshEntityMaps),
    PROC_CALL(RenderMap),
    PROC_CALL(RefreshUnitSprites),
    PROC_CALL(FreeMove_HideSprite),
    PROC_CALL(FreeMove_EnsureMuAuto),
    PROC_CALL(StartMapSongBgm),

    PROC_CALL(StartMapUi),
    PROC_YIELD,

    /* fallthrough */

PROC_LABEL(L_FREEMOVE_IDLE),
    PROC_REPEAT(FreeMove_IdleLoop),

    /* fallthrough：IdleLoop 用 Proc_Break 进走路 */

PROC_LABEL(L_FREEMOVE_WALK),
    PROC_CALL(FreeMove_BeginStep),
    PROC_REPEAT(FreeMove_WaitStep),
    PROC_CALL(FreeMove_CommitStep),

    /* fallthrough */

PROC_LABEL(L_FREEMOVE_STEP_EVENT),
    PROC_CALL_2(FreeMove_RunStepEvents),
    PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_INTERACT),
    PROC_CALL_2(FreeMove_StartInteract),
    PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_STATUS),
    PROC_CALL(FreeMove_OpenStatus),
    /* SpawnProcLocking 的锁只从下一帧开始挡住 proc；这里让出一帧再恢复 */
    PROC_YIELD,
    PROC_CALL(FreeMove_AfterStatus),
    PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_MENU),
    PROC_CALL(FreeMove_OpenMenu),
    /* 菜单自己 LockGame；让出一帧，锁生效后再跑恢复 */
    PROC_YIELD,
    PROC_CALL(FreeMove_AfterMenu),
    PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_MINIMAP),
    PROC_CALL(FreeMove_OpenMinimap),
    /* 小地图自己 LockGame；同样让出一帧 */
    PROC_YIELD,
    PROC_CALL(FreeMove_AfterMinimap),
    PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_EXIT),
    PROC_CALL(FreeMove_Exit),
    PROC_END,
};
```

> 为什么 INTERACT / STATUS / MENU / MINIMAP 各自成标签：这些动作都会起一个
> **加锁的子 proc / 菜单 / 事件**。把「起它」和「它结束后的复原」写成相邻的两条
> `PROC_CALL`，锁释放后自然执行下一条，不需要 `NEEDS_SYNC` 之类的布尔，也不会
> 在 IDLE 里漏掉一次复原。

### K.3 生命周期

```c
void FreeMove_Init(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct Unit *unit = gActiveUnit;

    fm->unit = NULL;
    fm->mu = NULL;
    fm->x_from = 0;
    fm->y_from = 0;
    fm->x_to = 0;
    fm->y_to = 0;
    fm->facing = FACING_DOWN;
    fm->pending_dir = 0xFF;
    fm->flags = 0;

    if (!FreeMove_UnitIsControllable(unit))
        unit = FreeMove_SelectDefaultUnit();

    if (unit == NULL) {
        /* 没人可操控：清开关并退出，避免下一帧又起一个空 proc */
        FreeMove_Disable();
        Proc_Goto(proc, L_FREEMOVE_EXIT);
        return;
    }

    fm->unit = unit;

    gActiveUnit = unit;
    gActiveUnitId = unit->id;

    /* 只清与本模式相关的字段；action_rand_st 要留给战斗 */
    gAction.id = ACTION_NONE;
    gAction.instigator = unit->id;
    gAction.move_count = 0;
    gAction.skill_sid = 0;
    gBmSt.partial_actions_taken = 0;

    gBmSt.cursor.x = unit->x;
    gBmSt.cursor.y = unit->y;
    SetMapCursorPosition(unit->x, unit->y);
    gPlaySt.x_cursor = unit->x;
    gPlaySt.y_cursor = unit->y;

    /* 直接定位相机；CameraMoveWatchPosition 会锁 proc，而 Mu 下一帧就覆盖相机 */
    gBmSt.camera.x = GetCameraCenteredX(unit->x * 16);
    gBmSt.camera.y = GetCameraCenteredY(unit->y * 16);
}
```

```c
void FreeMove_IdleLoop(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    u16 pressed = gKeySt->pressed;
    u8 dir;

    if (IsMapFadeActive())
        return;

    if (fm->flags & FREEMOVE_FLAG_PENDING_END) {
        Proc_Goto(proc, L_FREEMOVE_EXIT);
        return;
    }

    FreeMove_PutInteractHint(fm->unit);

    if (pressed & KEY_BUTTON_A) {
        Proc_Goto(proc, L_FREEMOVE_INTERACT);
        return;
    }

    if (pressed & KEY_BUTTON_B) {
        Proc_Goto(proc, L_FREEMOVE_EXIT);
        return;
    }

    if (pressed & KEY_BUTTON_L) {
        Proc_Goto(proc, L_FREEMOVE_MENU);
        return;
    }

    if (pressed & KEY_BUTTON_R) {
        Proc_Goto(proc, L_FREEMOVE_STATUS);
        return;
    }

    if (pressed & KEY_BUTTON_START) {
        Proc_Goto(proc, L_FREEMOVE_MINIMAP);
        return;
    }

    if (pressed & KEY_BUTTON_SELECT) {
        FreeMove_SwitchUnit(fm);
        return;
    }

    dir = FreeMove_GetHeldDirection();
    if (dir == 0xFF)
        return;

    if (!FreeMove_CanStep(fm->unit, dir))
        return;

    fm->pending_dir = dir;
    Proc_Break(proc);            /* 下一帧进 WALK */
}
```

```c
void FreeMove_Exit(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct Unit *unit = fm->unit;

    FreeMove_Disable();

    EndMapUi();
    EndAllMus();

    if (FreeMove_UnitIsControllable(unit)) {
        gActiveUnit = unit;
        ShowUnitSprite(unit);

        RefreshEntityMaps();
        RenderMap();
        RefreshUnitSprites();

        gBmSt.cursor.x = unit->x;
        gBmSt.cursor.y = unit->y;
        SetMapCursorPosition(unit->x, unit->y);
        gPlaySt.x_cursor = unit->x;
        gPlaySt.y_cursor = unit->y;
    }
}

void FreeMove_OnEnd(ProcPtr proc)
{
    /* 幂等兜底：正常路径已经做过一遍，这里只保证 flag / Mu / 精灵不残留 */
    FreeMove_Disable();
    EndAllMus();

    if (gActiveUnit != NULL && gActiveUnit->pinfo != NULL
        && gActiveUnit->map_sprite != NULL)
        ShowUnitSprite(gActiveUnit);
}
```

### K.4 移动

```c
u8 FreeMove_GetHeldDirection(void)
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

bool FreeMove_CanStep(struct Unit *unit, u8 dir)
{
    int x = unit->x + sDirectionDx[dir];
    int y = unit->y + sDirectionDy[dir];

    if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
        return FALSE;

    if (gMapUnit[y][x] != 0)          /* 任何人（含友军）都挡住 */
        return FALSE;

    if (gMapHidden[y][x] != 0)        /* 雾里的敌人 */
        return FALSE;

    if (!CanUnitCrossTerrain(unit, gMapTerrain[y][x]))
        return FALSE;

    return TRUE;
}

static void FreeMove_StartStep(struct FreeMoveProc *fm, u8 dir)
{
    u8 scr[8];
    u8 n = 0;

    scr[n++] = MOVE_CMD_SET_SPEED;
    scr[n++] = CONFIG_FREEMOVE_WALK_SPEED_Q4;
    scr[n++] = MOVE_CMD_FACE_BASE + dir;
    scr[n++] = MOVE_CMD_MOVE_BASE + dir;
    scr[n++] = MOVE_CMD_HALT;
    scr[n++] = MOVE_CMD_END;

    fm->x_from = gActiveUnit->x;
    fm->y_from = gActiveUnit->y;
    fm->x_to = fm->x_from + sDirectionDx[dir];
    fm->y_to = fm->y_from + sDirectionDy[dir];
    fm->facing = dir;

    SetMuMoveScript(fm->mu, scr);
}

void FreeMove_BeginStep(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;

    /* Mu 可能被状态画面 / EndAllMus 收掉；没有就重建 */
    FreeMove_EnsureMu(fm);

    if (fm->mu == NULL) {
        fm->pending_dir = 0xFF;
        Proc_Goto(proc, L_FREEMOVE_IDLE);
        return;
    }

    FreeMove_StartStep(fm, fm->pending_dir);
    fm->pending_dir = 0xFF;
}

void FreeMove_WaitStep(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct MuProc *mu = (gActiveUnit != NULL) ? GetUnitMu(gActiveUnit) : NULL;

    fm->mu = mu;

    if (mu == NULL || !IsMuActive(mu))
        Proc_Break(proc);
}

void FreeMove_CommitStep(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct Unit *unit = gActiveUnit;
    int x = fm->x_to;
    int y = fm->y_to;

    if (unit == NULL)
        return;

    /*
     * 动画期间单位被事件/状态画面动过：不能按原目标提交。
     * 重新同步一次，脚本继续走 STEP_EVENT -> IDLE。
     */
    if (unit->x != fm->x_from || unit->y != fm->y_from) {
        FreeMove_SyncFromWorld(fm);
        return;
    }

    /* 目标格在这几帧里可能被增援/事件占了 */
    if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
        return;
    if (gMapUnit[y][x] != 0 || gMapHidden[y][x] != 0)
        return;
    if (!CanUnitCrossTerrain(unit, gMapTerrain[y][x]))
        return;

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
        RefreshUnitSprites();
        FreeMove_HideUnitSprite();      /* 刷新会重建 map_sprite，隐藏位要重设 */
    }

    FreeMove_EnsureMu(fm);
    DoHandleStepTraps(proc);
}

bool FreeMove_RunStepEvents(ProcPtr proc)
{
    /* StartAvailableMoveEvents：命中 event_list_move 就起事件并返回 FALSE */
    return StartAvailableMoveEvents(proc);
}
```

### K.5 交互

```c
void FreeMove_GetFacingTile(struct Unit *unit, int *x, int *y)
{
    int tx = unit->x + sDirectionDx[unit->facing];
    int ty = unit->y + sDirectionDy[unit->facing];

    if (tx < 0 || ty < 0 || tx >= gMapSize.x || ty >= gMapSize.y) {
        tx = unit->x;
        ty = unit->y;
    }

    *x = tx;
    *y = ty;
}

bool FreeMove_FindInteractTarget(struct Unit *unit,
                                 struct FreeMoveInteractTarget *out)
{
    int x, y, i;

    out->kind = FM_INTERACT_NONE;
    out->cmd = TILE_COMMAND_NONE;

    /* 1. 脚下：访问 / 制压 / 宝箱 / 商店 */
    out->cmd = GetAvailableTileEventCommand(unit->x, unit->y);
    if (out->cmd != TILE_COMMAND_NONE) {
        out->kind = FM_INTERACT_TILE;
        out->x = unit->x;
        out->y = unit->y;
        return TRUE;
    }

    /* 2. 面朝格：门 / 吊桥 */
    FreeMove_GetFacingTile(unit, &x, &y);
    out->cmd = GetAvailableTileEventCommand(x, y);
    if (out->cmd == TILE_COMMAND_DOOR || out->cmd == TILE_COMMAND_BRIDGE) {
        out->kind = FM_INTERACT_TILE;
        out->x = x;
        out->y = y;
        return TRUE;
    }

    /* 3. 四邻兜底：站在两个门中间时按顺序找第一个 */
    for (i = 0; i < 4; ++i) {
        x = unit->x + sNeighborDx[i];
        y = unit->y + sNeighborDy[i];

        if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
            continue;

        out->cmd = GetAvailableTileEventCommand(x, y);
        if (out->cmd == TILE_COMMAND_DOOR || out->cmd == TILE_COMMAND_BRIDGE) {
            out->kind = FM_INTERACT_TILE;
            out->x = x;
            out->y = y;
            return TRUE;
        }
    }

    /* 4. 相邻对话：两种 pid 顺序都试 */
    for (i = 0; i < 4; ++i) {
        struct Unit *target;
        int uid;

        x = unit->x + sNeighborDx[i];
        y = unit->y + sNeighborDy[i];

        if (x < 0 || y < 0 || x >= gMapSize.x || y >= gMapSize.y)
            continue;

        uid = gMapUnit[y][x];
        if (uid == 0)
            continue;

        target = GetUnit(uid);
        if (target == NULL || target->pinfo == NULL)
            continue;

        if (target->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_HIDDEN))
            continue;

        if (CheckAvailableTalkEvent(unit->pinfo->id, target->pinfo->id)
            || CheckAvailableTalkEvent(target->pinfo->id, unit->pinfo->id)) {
            out->kind = FM_INTERACT_TALK;
            out->x = x;
            out->y = y;
            out->uid = uid;
            return TRUE;
        }
    }

    return FALSE;
}
```

```c
bool FreeMove_CheckKey(struct Unit *unit, int x, int y)
{
    return GetUnitKeyItemSlotForTerrain(unit, gMapTerrain[y][x]) >= 0;
}

void FreeMove_ConsumeTileKey(struct Unit *unit, int x, int y, int cmd)
{
    int slot;

    if (cmd != TILE_COMMAND_CHEST && cmd != TILE_COMMAND_DOOR
        && cmd != TILE_COMMAND_BRIDGE)
        return;

    slot = GetUnitKeyItemSlotForTerrain(unit, gMapTerrain[y][x]);
    if (slot >= 0)
        UnitUpdateUsedItem(unit, slot);
}

bool FreeMove_CheckTilePrecondition(struct Unit *unit, int x, int y, int cmd)
{
    switch (cmd) {
    case TILE_COMMAND_VISIT:
    case TILE_COMMAND_PILLAGE:
        return TRUE;

    case TILE_COMMAND_SEIZE:
        return (UNIT_ATTRIBUTES(unit) & UNIT_ATTR_LORD) ? TRUE : FALSE;

    case TILE_COMMAND_CHEST:
    case TILE_COMMAND_DOOR:
    case TILE_COMMAND_BRIDGE:
        return FreeMove_CheckKey(unit, x, y);

    case TILE_COMMAND_ARMORY:
    case TILE_COMMAND_VENDOR:
        return TRUE;

    case TILE_COMMAND_SECRET:
        return FindUnitItemSlot(unit, IID_MEMBERCARD) >= 0;

    default:
        return FALSE;
    }
}

bool FreeMove_TryTileEvent(struct Unit *unit, int x, int y)
{
    int cmd = GetAvailableTileEventCommand(x, y);

    if (cmd == TILE_COMMAND_NONE)
        return FALSE;

    if (!FreeMove_CheckTilePrecondition(unit, x, y, cmd))
        return FALSE;

    FreeMove_ConsumeTileKey(unit, x, y, cmd);
    StartAvailableTileEvent(x, y);

    return TRUE;
}

bool FreeMove_RunInteractTarget(struct Unit *unit,
                                struct FreeMoveInteractTarget const *target)
{
    switch (target->kind) {
    case FM_INTERACT_TILE:
        return FreeMove_TryTileEvent(unit, target->x, target->y);

    case FM_INTERACT_TALK: {
        struct Unit *other = GetUnit(target->uid);

        if (other == NULL || other->pinfo == NULL)
            return FALSE;

        if (CheckAvailableTalkEvent(unit->pinfo->id, other->pinfo->id))
            StartAvailableTalkEvent(unit->pinfo->id, other->pinfo->id);
        else
            StartAvailableTalkEvent(other->pinfo->id, unit->pinfo->id);

        return TRUE;
    }
    }

    return FALSE;
}

void FreeMove_Interact(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;
    struct FreeMoveInteractTarget target;

    EndMapUi();

    if (!FreeMove_FindInteractTarget(fm->unit, &target)
        || !FreeMove_RunInteractTarget(fm->unit, &target)) {
        PlaySe(SONG_6C);
        return;
    }
}
```

### K.6 UI 与复原

```c
void FreeMove_AfterEvent(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;

    if (!FreeMove_SyncFromWorld(fm))
        Proc_Goto(proc, L_FREEMOVE_EXIT);
}

void FreeMove_OpenStatus(ProcPtr proc)
{
    EndMapUi();
    StartModernStatScreen(gActiveUnit, proc);   /* SpawnProcLocking，锁住本 proc */
}

void FreeMove_AfterStatus(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;

    InitBmDisplay();          /* 等价 PlayerPhase_0801BD08 */
    SetBlendNone();

    if (!FreeMove_SyncFromWorld(fm))
        Proc_Goto(proc, L_FREEMOVE_EXIT);
}

void FreeMove_OpenMenu(ProcPtr proc)
{
    EndMapUi();
    StartAdjustedMenu(&MenuInfo_FreeMove, 1, 1, 23);   /* LockGame 型菜单 */
}

void FreeMove_OpenMinimap(ProcPtr proc)
{
    EndMapUi();
    StartMinimap();           /* tree 3；内部 LockGame / ClearUi */
}

void FreeMove_RestoreMapUi(void)
{
    if (FindProc(ProcScr_UnitMapUi) != NULL)
        return;
    if (FindProc(ProcScr_UnitBurstMapUi) != NULL)
        return;
    if (FindProc(ProcScr_TerrainMapUi) != NULL)
        return;

    StartMapUi();
}

void FreeMove_HideUnitSprite(void)
{
    if (gActiveUnit != NULL)
        HideUnitSprite(gActiveUnit);
}

static void FreeMove_HideSprite(ProcPtr proc)
{
    FreeMove_HideUnitSprite();
}

void FreeMove_EnsureMu(struct FreeMoveProc *fm)
{
    struct Unit *unit = gActiveUnit;
    struct MuProc *mu;

    if (unit == NULL)
        return;

    mu = GetUnitMu(unit);
    if (mu == NULL)
        mu = StartMu(unit);

    fm->mu = mu;

    if (mu != NULL) {
        SetAutoMuDefaultFacing();
        HideUnitSprite(unit);
    } else {
        /* 4 个 Mu 槽都被占：退回地图精灵，至少人还看得见 */
        ShowUnitSprite(unit);
    }
}

static void FreeMove_EnsureMuAuto(ProcPtr proc)
{
    FreeMove_EnsureMu((void *) proc);
}
```

```c
bool FreeMove_SyncFromWorld(struct FreeMoveProc *fm)
{
    struct Unit *unit = GetUnit(gAction.instigator);

    if (!FreeMove_UnitIsControllable(unit)) {
        unit = FreeMove_SelectDefaultUnit();

        if (unit == NULL)
            return FALSE;

        gAction.instigator = unit->id;
    }

    fm->unit = unit;
    gActiveUnit = unit;
    gActiveUnitId = unit->id;

    RefreshEntityMaps();
    RenderMap();
    RefreshUnitSprites();

    gBmSt.cursor.x = unit->x;
    gBmSt.cursor.y = unit->y;
    SetMapCursorPosition(unit->x, unit->y);
    gPlaySt.x_cursor = unit->x;
    gPlaySt.y_cursor = unit->y;

    FreeMove_EnsureMu(fm);
    FreeMove_RestoreMapUi();

    return TRUE;
}
```

```c
void FreeMove_PutInteractHint(struct Unit *unit)
{
    struct FreeMoveInteractTarget target;

    if (IsMapFadeActive())
        return;

    if (!FreeMove_FindInteractTarget(unit, &target))
        return;

    PutSysAButton(SCREEN_TILE_IX(target.x) + 4,
                  SCREEN_TILE_IY(target.y) - 4,
                  OBPAL_SYSTEM_OBJECTS);
}
```

### K.7 单位选择与切换

```c
bool FreeMove_UnitIsControllable(struct Unit *unit)
{
    if (unit == NULL || unit->pinfo == NULL)
        return FALSE;

    if (UNIT_FACTION(unit) != FACTION_BLUE)
        return FALSE;

    if (unit->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_NOT_DEPLOYED
                       | UNIT_FLAG_RESCUED | UNIT_FLAG_HIDDEN
                       | UNIT_FLAG_UNDER_ROOF))
        return FALSE;

    if (unit->status == UNIT_STATUS_SLEEP || unit->status == UNIT_STATUS_BERSERK)
        return FALSE;

    if (unit->x < 0 || unit->y < 0)
        return FALSE;

    return TRUE;
}

struct Unit *FreeMove_SelectDefaultUnit(void)
{
    struct Unit *roy = GetUnitByPid(PID_ROY);
    int i;

    if (FreeMove_UnitIsControllable(roy))
        return roy;

    for (i = 1; i <= UNIT_AMOUNT_BLUE; ++i) {
        struct Unit *unit = GetUnit(i);

        if (FreeMove_UnitIsControllable(unit))
            return unit;
    }

    return NULL;
}

void FreeMove_SwitchUnit(struct FreeMoveProc *fm)
{
    int start = fm->unit->id;
    int i;

    for (i = 1; i <= UNIT_AMOUNT_BLUE; ++i) {
        int id = start + i;
        struct Unit *unit;

        if (id > UNIT_AMOUNT_BLUE)
            id -= UNIT_AMOUNT_BLUE;

        unit = GetUnit(id);
        if (!FreeMove_UnitIsControllable(unit))
            continue;

        EndAllMus();               /* 旧 Mu 先收，否则槽位可能不够 */

        fm->unit = unit;
        gActiveUnit = unit;
        gActiveUnitId = unit->id;
        gAction.instigator = unit->id;

        gBmSt.camera.x = GetCameraCenteredX(unit->x * 16);
        gBmSt.camera.y = GetCameraCenteredY(unit->y * 16);
        gBmSt.cursor.x = unit->x;
        gBmSt.cursor.y = unit->y;
        SetMapCursorPosition(unit->x, unit->y);

        FreeMove_EnsureMu(fm);
        return;
    }

    PlaySe(SONG_6C);
}
```

### K.8 开关、事件包装与菜单

```c
bool FreeMove_IsEnabled(void)
{
    return (gPlaySt.flags & PLAY_FLAG_FREEMOVE) ? TRUE : FALSE;
}

void FreeMove_Enable(void)
{
    gPlaySt.flags |= PLAY_FLAG_FREEMOVE;
}

void FreeMove_Disable(void)
{
    gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;
}

void FreeMove_RequestExit(void)
{
    struct FreeMoveProc *fm = (void *) FindProc(ProcScr_FreeMove);

    if (fm != NULL)
        fm->flags |= FREEMOVE_FLAG_PENDING_END;
}

void FreeMove_EnableEvent(ProcPtr unused)  { FreeMove_Enable(); }
void FreeMove_DisableEvent(ProcPtr unused) { FreeMove_Disable(); }
void FreeMove_ExitEvent(ProcPtr unused)    { FreeMove_RequestExit(); }
```

```c
static fu8 FreeMoveMenu_Leave_Select(struct MenuProc *menu, struct MenuEntProc *ent)
{
    FreeMove_RequestExit();

    return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A | MENU_ACTION_CLEAR;
}

struct MenuEntInfo CONST_DATA MenuEntInfo_FreeMove[] = {
    {
        .label = TEXT("　状況", " Status"),
        .msg_help = MSG_655,
        .available = MenuEntryEnabled,
        .on_select = MapMenu_Status_Select,
    },
    {
        .label = TEXT("　設定", " Options"),
        .msg_help = MSG_656,
        .available = MenuEntryEnabled,
        .on_select = MapMenu_Options_Select,
    },
    {
        .label = TEXT("　中断", " Suspend"),
        .msg_help = MSG_657,
        .available = MapMenu_Suspend_Available,
        .on_select = MapMenu_Suspend_Select,
    },
    {
        .label = TEXT("　探索終了", " Leave"),
        .msg_help = MSG_658,
        .available = MenuEntryEnabled,
        .on_select = FreeMoveMenu_Leave_Select,
    },
    { 0 },
};

struct MenuInfo CONST_DATA MenuInfo_FreeMove = {
    .rect = { 1, 2, 6, 0 },
    .entries = MenuEntInfo_FreeMove,
    .on_b_press = MenuActionClose,
    .on_r_press = MenuActionHelpBox,
    .on_help_box = MenuHelpBoxRegular,
};
```

### K.9 这个实现刻意没做的事

| 没做 | 原因 | 什么时候做 |
|---|---|---|
| 八方向移动 | `Mu` 只有四方向；斜向会让 facing/动画/朝向表都变复杂 | 不做 |
| 自动存档 | 卡顿；仓库只有菜单中断 | 不做 |
| 每格 `RefreshUnitSprites` | 会丢隐藏位、变慢 | 只在视野/事件后刷 |
| 逐格 `StartMu` | 解压图形/抢槽 | 常驻一个并 `HideMu`，走路才 `ShowMu` |
| 新 `SUSPEND_POINT_*` | 会把 `suspend_ui` 与 `ResumeChapterFromSuspend` 都拖进来 | 需要时按 §9.5 两处一起改 |
| 新阵营/新回合 | 见 §2 | 不做 |
| `gBmSt.cursor` 驱动输入 | 光标不是自由移动的模型 | 不做 |

---

## 附录 L：精确改动清单（每个文件改哪一段）

> 这里用「改前 / 改后」而不是 unified diff——仓库文档不写行号，行号会漂。
> 每个改动都标了阶段、风险和验证点。

### L.1 `include/bm.h`：把没人用的 `PLAY_FLAG_7` 改名

改前：

```c
enum
{
	PLAY_FLAG_STATSCREENPAGE0 = (1 << 0),
	PLAY_FLAG_STATSCREENPAGE1 = (1 << 1),
	PLAY_FLAG_2 = (1 << 2),
	PLAY_FLAG_TUTORIAL = (1 << 3),
	PLAY_FLAG_PREP = (1 << 4),
	PLAY_FLAG_COMPLETE = (1 << 5),
	PLAY_FLAG_HARD = (1 << 6),
	PLAY_FLAG_7 = (1 << 7),
	...
};
```

改后（只改名字，值不动）：

```c
	PLAY_FLAG_FREEMOVE = (1 << 7),
```

- 阶段：P0。
- 风险：低。全仓库只有定义，没有使用者（用 `grep -rn "PLAY_FLAG_7"` 确认）。
- 验证：`grep -rn "PLAY_FLAG_7" src include` 无输出；`make all` 通过。

### L.2 `src/Common/map/bm.c`：蓝方阶段二选一

改前：

```c
void BmMain_StartPhase(ProcPtr proc)
{
	switch (gPlaySt.faction) {
	case FACTION_BLUE:
		SpawnProcLocking(ProcScr_PlayerPhase, proc);
		break;

	case FACTION_RED:
	case FACTION_GREEN:
		SpawnProcLocking(ProcScr_AiPhase, proc);
		break;
	}

	Proc_Break(proc);
}
```

改后（并在文件头加 `#include "freemove.h"`）：

```c
void BmMain_StartPhase(ProcPtr proc)
{
	switch (gPlaySt.faction) {
	case FACTION_BLUE:
		if (gPlaySt.flags & PLAY_FLAG_FREEMOVE)
			SpawnProcLocking(ProcScr_FreeMove, proc);
		else
			SpawnProcLocking(ProcScr_PlayerPhase, proc);
		break;

	case FACTION_RED:
	case FACTION_GREEN:
		SpawnProcLocking(ProcScr_AiPhase, proc);
		break;
	}

	Proc_Break(proc);
}
```

- 阶段：P0。
- 风险：低。`Proc_Break` 之后的行为不变（仍是阶段 proc 结束 → BmMain 走
  Berserk/UpdateTraps/CHANGEPHASE）。
- 验证：flag 关闭时普通章节行为逐帧不变；flag 打开时测试章进入自由移动。
- 注意：**不要**在这里清 flag。flag 由 `FreeMove_Exit` / `StartChapter` 管。

### L.3 `src/Common/chapter/chapter.c`：章节开始时清 flag

改前（`StartChapter` 里）：

```c
	ResetChapterFlags();
	ResetUnitSprites();
	InitTraps();
```

改后：

```c
	ResetChapterFlags();
	gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;
	ResetUnitSprites();
	InitTraps();
```

- 阶段：P0。
- 理由：普通存档也带 `PlaySt`，不清会让「上一章探索模式」泄漏到下一章。
- 不放在 `JumpToChapterDirectly`：`EvtSetMap` 可能想在同一模式下换图，是否清由事件
  显式决定（`FreeMove_DisableEvent`）。

### L.4 `include/mapui.h`：补 `ProcScr_StartMapUi` 的 extern（可选）

`ProcScr_StartMapUi` 目前只在 `mapui.c` 里定义。`FreeMove_RestoreMapUi` 想判重时
需要它：

```c
extern CONST_DATA struct ProcScr ProcScr_StartMapUi[];
```

改后 `FreeMove_RestoreMapUi` 可以更严格：

```c
void FreeMove_RestoreMapUi(void)
{
	if (FindProc(ProcScr_StartMapUi) != NULL)
		return;
	if (FindProc(ProcScr_UnitMapUi) != NULL)
		return;
	if (FindProc(ProcScr_UnitBurstMapUi) != NULL)
		return;
	if (FindProc(ProcScr_TerrainMapUi) != NULL)
		return;

	StartMapUi();
}
```

- 阶段：P1（可选）。
- 不加也能工作：只查三个 MapUi proc，代价是「淡入期间连按两次 A」可能重复 spawn。

### L.5 `include/eventinfo.h` + `src/Common/event/eventinfo.c`：`TILE_COMMAND_INTERACT`（P3）

`eventinfo.h`：

```c
enum
{
	TILE_COMMAND_NONE,

	TILE_COMMAND_VISIT    = 0x0E,
	...
	TILE_COMMAND_SHOP_UNK = 0x16,

	TILE_COMMAND_PILLAGE  = 0x1D,
	TILE_COMMAND_INTERACT = 0x1E,   /* 新增 */
};
```

`eventinfo.c` 的 `StartAvailableTileEvent` 加 case：

```c
	case TILE_COMMAND_INTERACT:
		StartEventFromInfo(&info);
		return;
```

- 阶段：P3。
- 风险：低。`tile_command` 只和 `TILE_COMMAND_*` 常量比较；`0x1E` 与
  `ACTION_AMT` 同值没有影响。
- 数据：`EvtListTile(flag, script, x, y, TILE_COMMAND_INTERACT)`。

### L.6 新文件

| 文件 | 内容 | 行数（估） |
|---|---|---|
| `include/freemove.h` | 附录 J 的头文件 | 120 |
| `src/Common/gameflow/freemove.c` | 附录 K 的实现 | 500–650 |

Makefile 用 `find-src` 自动收集 `src/**/*.c`，不需要改 Makefile。

### L.7 不需要改的东西

| 看起来要改 | 为什么不需要 |
|---|---|
| `Makefile` | `find-src` 自动收集 |
| `PlayerPhase` 脚本/标签 | 自由移动是另一个 proc |
| `ProcScr_BmMain` 脚本 | 只改 `BmMain_StartPhase` 的分支 |
| 存档 chunk 布局 | flag 塞进 `PlaySt` 的未用位 |
| `ResumeChapterFromSuspend` | 不加新 suspend point |
| `MenuInfo_Map` | 用新的 `MenuInfo_FreeMove` |
| `event_list_*` 结构 | 交互复用现有列表 |

---

## 附录 M：状态机与逐回调规格

### M.1 标签/状态总表

| 标签 | 进入条件 | 脚本内容 | 退出 |
|---|---|---|---|
| `L_FREEMOVE_INIT` | `BmMain_StartPhase` spawn | `Init`（选人/锚点/相机/`EnsureMu` 建好即隐藏）→ 刷实体/地图/精灵 → `StartMapUi` → `YIELD` | fallthrough `IDLE` |
| `L_FREEMOVE_IDLE` | INIT、各动作返回 | `PROC_REPEAT(IdleLoop)` | `Proc_Break` → `WALK`；`Goto` → `STATUS/MENU/MINIMAP/EXIT` |
| `L_FREEMOVE_WALK` | IDLE 确认方向 | `BeginStep` → `REPEAT(WaitStep)` → `CALL_2(CommitStep)` | fallthrough `STEP_EVENT` |
| `L_FREEMOVE_STEP_EVENT` | 提交后 / 陷阱结束后 | `CALL_2(RunStepEvents)` | 有事件：本帧停（锁）；无事件：`Goto(IDLE)` |
| `L_FREEMOVE_INTERACT` | A | `CALL_2(StartInteract)`：`EndMapUi` → `StartAvailableTileEvent`（返回 FALSE 本帧停） | 事件结束后 `Goto(IDLE)`；`NEEDS_SYNC` → `SyncFromWorld` |
| `L_FREEMOVE_STATUS` | R | `OpenStatus` → `YIELD` → `AfterStatus` | `Goto(IDLE)`；失败 `Goto(EXIT)` |
| `L_FREEMOVE_MENU` | L | `OpenMenu` → `YIELD` → `AfterMenu` | `Goto(IDLE)`；「探索終了」走 `EXIT` |
| `L_FREEMOVE_MINIMAP` | START | `OpenMinimap` → `YIELD` → `AfterMinimap` | `Goto(IDLE)` |
| `L_FREEMOVE_EXIT` | B / 菜单离开 / 失败 | `Exit` | `PROC_END` |

### M.2 每个回调的「可以做 / 不可以做」

| 回调 | 调用时机 | 可以做 | 不可以做 | 退出时应满足 |
|---|---|---|---|---|
| `FreeMove_Init` | spawn 后第一帧 | 选人、写 `gActiveUnit`/`gAction`、cursor、相机、`EnsureMu`（建好立刻隐藏） | 起事件、开菜单 | `fm->unit` 有效或已 `Goto(EXIT)` |
| `FreeMove_IdleLoop` | 每帧 | 读键、`EndWalk`、`Goto`、`Break` | 起事件后继续读写世界（事件会锁） | 返回时 proc 仍在 IDLE 或已 `Goto/Break` |
| `FreeMove_TryStep` | IDLE 里 | 读 `held`、`CanStep`、写 `pending_dir` | 改坐标/`gMapUnit` | 返回 TRUE 才 `Proc_Break` |
| `FreeMove_BeginStep` | 进 WALK | `ShowMu` + `HideUnitSprite`、`SetMuMoveScript` | 改坐标/`gMapUnit` | `fm->mu` 有效且脚本已设，或已 `Goto(IDLE)` |
| `FreeMove_WaitStep` | 每帧 | 读 `GetUnitMu` / `IsMuActive` | 提交坐标、刷精灵 | `mu` 无效或 `!IsMuActive` 时 `Break` |
| `FreeMove_CommitStep` | 走完一格 | 更新坐标/`gMapUnit`/cursor/视野、`RefreshUnitSprites`、连续走时 `HideUnitSprite` | 置 `TURN_ENDED`/`HAD_ACTION`、`PidStatsAddMove` | 坐标与 `gMapUnit` 一致；目标格合法 |
| `FreeMove_EndWalk` | 松手/撞墙/动作键前 | 清 `WALKING`、`HideMu`、`ShowUnitSprite` | 改坐标 | 幂等；没在走时立刻返回 |
| `FreeMove_SwitchUnit` | SELECT | 找下一个可控单位、`EndAllMus`、相机 + `RenderMap`、`EnsureMu` | 改坐标/`gMapUnit` | `fm->unit` 已换、精灵可见 |
| `FreeMove_RunStepEvents` | 提交后 | `StartAvailableMoveEvents` | 直接改坐标 | 返回 TRUE/FALSE 与「是否起事件」一致 |
| `FreeMove_Interact` | 按 A | `EndMapUi`、扫描、起事件/商店、SE | 在事件已起后继续改世界 | 事件/商店已起，或播了失败音 |
| `FreeMove_AfterEvent` | 事件/商店解锁后 | `SyncFromWorld`（重认人、刷实体/精灵、恢复 UI） | 起新事件 | mover 无效时 `Goto(EXIT)` |
| `FreeMove_OpenStatus` | 按 R | `EndMapUi`、`StartModernStatScreen(proc)` | 自己 `InitBmDisplay`（返回时做） | 状态画面 proc 已起且锁住本 proc |
| `FreeMove_AfterStatus` | 状态画面结束 | `InitBmDisplay` + `SetBlendNone` + `SyncFromWorld` | 重复 `StartModernStatScreen` | 地图/精灵/UI 恢复 |
| `FreeMove_OpenMenu` | 按 L | `EndMapUi`、`StartAdjustedMenu` | 起事件 | 菜单已开且 `LockGame` |
| `FreeMove_AfterMenu` | 菜单关闭后 | `RestoreMapUi`；`PENDING_END` 时 `Goto(EXIT)` | 重复开菜单 | 面板恢复或已退出 |
| `FreeMove_OpenMinimap` | 按 START | `EndMapUi`、`StartMinimap` | 起事件 | 小地图 proc 已起 |
| `FreeMove_AfterMinimap` | 小地图关闭后 | 相机拉回操控单位 + `SyncFromWorld` | 重复开小地图 | 地图/面板/相机回到单位 |
| `FreeMove_Exit` | 退出 | 清 flag、收 UI/Mu、显示精灵、刷实体 | 起事件、写存档 | flag 已清、精灵可见 |
| `FreeMove_OnEnd` | proc 结束 | 幂等清 flag/Mu/精灵 | 改流程、写存档 | 与 `Exit` 重复调用也安全 |

### M.3 完整场景轨迹

#### M.3.1 按住右走两格

1. 帧 N：`IdleLoop` 读到 `held & KEY_DPAD_RIGHT`，`CanStep` 通过 → `pending_dir =
   FACING_RIGHT`，`Proc_Break`。
2. 帧 N+1：`BeginStep` → `StartStep`：先 `EnsureMu`（已有隐藏 Mu）→
   `SetMuScreenPosition` → `ShowMu` + `HideUnitSprite` → `WALKING = 1` → 写
   `{SET_SPEED,0x18,FACE_RIGHT,MOVE_RIGHT,HALT,…}` → `REPEAT(WaitStep)`。
3. 帧 N+2..N+12：`WaitStep` 每帧读 `GetUnitMu`/`IsMuActive`；`Mu` 推进，`cam_b` 写相机。
4. 帧 N+13：`Mu` 到 `HALT` → `INACTIVE` → `WaitStep` `Proc_Break`。
5. 帧 N+14：`CommitStep` 更新坐标/`gMapUnit`/cursor；`vision==0` 不刷额外内容；
   `RefreshUnitSprites` 后因为 `WALKING` 还在，再 `HideUnitSprite`（Mu 继续）。
6. 同一帧脚本 `Goto(IDLE)` → `IdleLoop` 仍按住右 → `TryStep` 成功 → `Proc_Break`；
   下一帧 `BeginStep` 走第二格（重复 2–5）。
7. 松手：`IdleLoop` 的 `TryStep` 失败 → `EndWalk`：清 `WALKING`、`HideMu`、
   `ShowUnitSprite`，停在新格上。
8. 第 5、6 步之间还会经过 `STEP_EVENT`（`PROC_CALL_2(RunStepEvents)`）；无事件时同帧回到 IDLE。

#### M.3.2 按 A 开宝箱（有钥匙）

1. `IdleLoop` 见 `pressed & A` → `Goto(INTERACT)`。
2. `FreeMove_Interact`：`EndMapUi`；`FindInteractTarget` 命中脚下
   `TILE_COMMAND_CHEST`；`CheckTilePrecondition` 找到钥匙槽；
   `ConsumeTileKey` 扣一次；`StartAvailableTileEvent`。
3. `StartAvailableTileEvent` → `SearchAvailableEvent` → `StartChestItemEvent`（或 money）
   → `StartEvent` → 事件 proc 在 `SpawnProc` 里 `LockGame`。
4. `FreeMove_Interact` 返回；脚本下一条 `AfterEvent` **不会**在本帧执行（proc 已被锁，
   下一帧起 tree 2 不跑）。
5. 事件结束：`Event_OnEnd` → `UnlockGame`（tree 3 内）。
6. 下一帧：tree 2 恢复，`AfterEvent` → `SyncFromWorld`：重认人、`RefreshEntityMaps`、
   `RenderMap`、`RefreshUnitSprites`、`EnsureMu`、`RestoreMapUi`；`Goto(IDLE)`。

#### M.3.3 按 A 但没交互

1. `Goto(INTERACT)`；`EndMapUi`；`FindInteractTarget` 返回 FALSE；
2. `PlaySe(SONG_6C)`；
3. 脚本 `AfterEvent` → `SyncFromWorld`（刷一次 + 恢复地图 UI）→ `Goto(IDLE)`。
4. 玩家感觉：顿一下、播失败音，UI 回来。

#### M.3.4 按 L 开菜单后离开

1. `Goto(MENU)`；`OpenMenu` → `EndMapUi` → `StartAdjustedMenu`（`LockGame`）。
2. 菜单内选「探索終了」→ `FreeMoveMenu_Leave_Select` → `FreeMove_RequestExit` 置
   `PENDING_END` → 菜单关闭 → `UnlockGame`。
3. 脚本 `AfterEvent` → `SyncFromWorld` → `Goto(IDLE)`。
4. 下一帧 `IdleLoop` 看到 `PENDING_END` → `Goto(EXIT)` → `Exit` 清 flag、收 Mu、显示精灵。
5. `PROC_END` → `OnEnd` 幂等清理。

> 为什么不在菜单 handler 里直接 `Proc_End`：菜单 proc 还在 tree 3 的调用栈里，
> 直接结束自由移动 proc 会让菜单的 parent/锁状态不好算；用「请求 + IDLE 检查」
> 最稳。

#### M.3.5 按 R 看状态画面

1. `Goto(STATUS)`；`OpenStatus`：`EndMapUi`；`StartModernStatScreen(gActiveUnit, proc)`
   → `EndAllMus`、清 `HIDDEN`、`ShowUnitSprite`、`SpawnProcLocking`。
2. 状态画面期间 tree 2 冻结。
3. 关闭后：脚本 `AfterStatus` → `InitBmDisplay`（`PlayerPhase_0801BD08` 的等价）
   + `SetBlendNone` + `SyncFromWorld`（重建 Mu、重隐藏、恢复 UI）。
4. `Goto(IDLE)`。

#### M.3.6 事件把 mover 移走/杀死

1. `AfterEvent` → `SyncFromWorld`：`GetUnit(gAction.instigator)` 无效或不可控；
2. `SelectDefaultUnit` 找替代；找不到 → 返回 FALSE；
3. `AfterEvent` `Goto(EXIT)`；`Exit` 清理（`fm->unit` 可能指向已死单位，`UnitIsControllable`
   挡住显示逻辑）。
4. 如果整个章节被事件结束，`EndMapMain` 会先结束 BmMain（连带本 proc），`OnEnd` 兜底。

#### M.3.7 按 B 退出

1. `IdleLoop` → `Goto(EXIT)`；
2. `Exit`：清 flag；`EndMapUi`；`EndAllMus`；`ShowUnitSprite`；`RefreshEntityMaps/RenderMap/
   RefreshUnitSprites`；cursor/`x_cursor` 归位；
3. `PROC_END` → `OnEnd`；BmMain 解锁 → 继续 `AiPhase_Berserk` / `UpdateTraps` / `CHANGEPHASE`
   → 敌方阶段。

### M.4 锁与生命周期不变量

1. 本 proc 存活期间，BmMain 的 `proc_lock_cnt` 至少 1（`SpawnProcLocking`）。
2. 事件/商店/菜单/状态画面/小地图期间，`gBmSt.lock > 0` 或本 proc 被 `proc_lock_cnt`
   锁住；tree 2 不跑。
3. `FreeMove_Exit` 与 `FreeMove_OnEnd` 都可能执行；两者必须幂等。
4. `StartMapUi` / `EndMapUi` 在任意时刻最多「一份」地图 UI；`RestoreMapUi` 先查 proc。
5. `EndAllMus` 之后 `fm->mu` 立即视为失效；所有用 Mu 的地方重新 `GetUnitMu`。
6. `gMapUnit` 与 `unit->x/y` 必须同步；唯一允许暂时不同步的窗口是「Mu 正在走一格」
   （逻辑坐标仍在上一个格，`gMapUnit` 也指上一个格）。

---

## 附录 N：交互矩阵（全部 `TILE_COMMAND_*`）

| 命令 | 触发位置 | 前置检查 | 消耗 | 触发物 | 锁 | 返回后 | 一次性来源 |
|---|---|---|---|---|---|---|---|
| `VISIT` | 脚下 | 无（`EvtListTileMapChange` 时事件后补地图变更） | 无 | 事件 | `LockGame` | `AfterEvent` | 列表项旗标 |
| `SEIZE` | 脚下 | `UNIT_ATTR_LORD` | 无 | 事件 / `EVENT_NOSCRIPT` 只置旗标 | `LockGame` | `AfterEvent` | 列表项旗标（通常是 `FLAG_3`） |
| `CHEST` | 脚下 | 钥匙/盗贼锁镐（`GetUnitKeyItemSlotForTerrain`） | 钥匙 1 次（`UnitUpdateUsedItem`） | `StartChestItemEvent`/`StartChestMoneyEvent`（事件） | `LockGame` | `AfterEvent` | 列表项旗标 |
| `DOOR` | 四邻（不看朝向） | 钥匙 | 钥匙 1 次 | `EVENT_NOSCRIPT` → 地图变更；否则事件 | `LockGame` | `AfterEvent` | 列表项旗标 + 地形变化 |
| `BRIDGE` | 四邻（不看朝向） | 钥匙（吊桥钥匙） | 钥匙 1 次 | 同上 | `LockGame` | `AfterEvent` | 同上 |
| `ARMORY` | 脚下 | 无 | 无 | `StartArmoryScreenOrphaned`（菜单 proc） | 商店自己 `LockGame` | `AfterEvent` | 货单不改旗标；可反复进 |
| `VENDOR` | 脚下 | 无 | 无 | `StartVendorScreenOrphaned` | 同上 | `AfterEvent` | 可反复进 |
| `SECRET` | 脚下 | `IID_MEMBERCARD` | 无 | `StartSecretShopScreenOrphaned` | 同上 | `AfterEvent` | 可反复进 |
| `SHOP_UNK` | — | — | — | `asm("nop")` | — | — | 原版残留，别用 |
| `PILLAGE` | 脚下 | 无 | 无 | `StartMapChangeEvent` + 关跳过 | 事件 | `AfterEvent` | 列表项旗标 |
| `INTERACT`（新） | 脚下/四邻 | 由数据/脚本决定 | 不消耗 | `StartEventFromInfo` | `LockGame` | `AfterEvent` | 列表项旗标 |
| `NONE` | — | — | — | — | — | — | — |

补充：

- **对话**不在 `TILE_COMMAND_*` 里：它走 `event_list_talk` + `CheckAvailableTalkEvent`，
  触发物是事件、锁是 `LockGame`、返回后同样 `AfterEvent`。
- **落地事件**走 `event_list_move`，在 `STEP_EVENT` 里自动触发，不需要按键。
- **陷阱**（火/桩）不是交互：走 `DoHandleStepTraps`，在 `CommitStep` 里自动触发。

### N.1 交互失败的原因表

| 现象 | 原因 | 检查点 |
|---|---|---|
| A 完全没反应 | `FindInteractTarget` 没命中 | `GetAvailableTileEventCommand` 的坐标/命令 |
| 宝箱打不开 | 没钥匙/不是盗贼 | `GetUnitKeyItemSlotForTerrain` 返回 -1 |
| 门打不开 | 钥匙地形传错（门/吊桥） | `gMapTerrain[y][x]` |
| 秘店不开 | 没会员卡 | `FindUnitItemSlot(unit, IID_MEMBERCARD)` |
| 村庄反复触发 | 列表项旗标为 0 | `EvtList*` 第一个参数 |
| 对话不触发 | pid 顺序与数据相反 | 两种顺序都查 |
| 商店关掉后 UI 没了 | 没 `RestoreMapUi` | `AfterEvent` |
| 事件后不能走 | `gActiveUnit`/`gMapUnit` 没同步 | `SyncFromWorld` |

---

## 附录 O：存档 / 读档逐字段

### O.1 会进存档的

| 数据 | 存档 chunk | 说明 |
|---|---|---|
| `struct PlaySt`（含 `PLAY_FLAG_FREEMOVE`） | `gMsaChunk` / `gMsuChunk` 第一个 | 普通存档 / 中断存档都带 |
| `struct Action`（`gAction`） | `gMsuChunk` 最后一个 | `instigator` 用于恢复 `gActiveUnit` |
| 蓝方打包单位（含坐标/装备/状态） | `gMsuChunk` | 读档后人站在最后一次提交的格 |
| 红/绿打包单位 | `gMsuChunk` | 事件/增援的移动也会保留 |
| 陷阱表（32 条） | `gMsuChunk` | 火/桩的位置与状态 |
| 章节旗标 / 永久旗标 | `gMsuChunk` | 交互的一次性语义靠它们 |
| 运输队 / 章节统计 / PidStats | `gMsuChunk` | 与自由移动无直接关系 |

### O.2 不进存档的

| 数据 | 读档后的值 | 谁负责重建 |
|---|---|---|
| `gBmSt` 全部字段 | `ResetBmSt` 清零（保留 `lock`） | `ResumeChapterFromSuspend` |
| `gActiveUnit` / `gActiveUnitId` | 不存 | `FreeMove_Init` / `SyncFromWorld` |
| `gBmSt.cursor` / `camera` | 0 | `ResetBmSt` + `FreeMove_Init` 按单位坐标重建 |
| `struct FreeMoveProc` 全部字段 | 新 proc | spawn 时初始化 |
| `fm->mu` | 无 | `EnsureMu` 重建 |
| 地图 UI / 菜单 proc | 无 | `StartMapUi` |

### O.3 读档恢复的完整步骤

1. 玩家在自由移动中打开菜单 → 「中断」→ `StartSuspendEvent`；
2. `WriteSuspandPlaterIdle` 写 `gAction.suspend_point = SUSPEND_POINT_PLAYER_PHASE`；
3. `WriteSuspendSave` 落盘 `gMsuChunk`（`PlaySt` 里带 `PLAY_FLAG_FREEMOVE`）；
4. 重启 / 读档 → `GC_PostMainMenu` 选「继续中断存档」→ `L_GAMECTRL_LOADSUSPEND`；
5. `ResumeChapterFromSuspend`：`ResetBmSt`、光标从 `PlaySt`、`InitMapForChapter`、
   `just_resumed = TRUE`、`StartMapMain`、相机居中；
6. `switch (suspend_point)` → `SUSPEND_POINT_PLAYER_PHASE` → `ResumeMapMainDuringPhase`
   → `L_BMMAIN_2` → `DURINGPHASE`；
7. `BmMain_StartPhase` 看到 `PLAY_FLAG_FREEMOVE` → `SpawnProcLocking(ProcScr_FreeMove)`；
8. `FreeMove_Init`：`gActiveUnit` 无效 → `SelectDefaultUnit`（`PID_ROY` 优先）；
   `gAction.instigator` 保留着上次的 mover id，所以优先恢复它；
9. 脚本刷实体/精灵、建 Mu、开地图 UI；
10. 玩家看到的是「人站在最后一次提交的格、相机在附近、处于 idle」。

### O.4 如果要独立 suspend point（不推荐，但写清楚）

两处必须同时改：

1. `suspend_ui.c`：

```c
void WriteSuspandPlaterIdle(void)
{
	struct FreeMoveProc *fm = (void *) FindProc(ProcScr_FreeMove);

	if (fm != NULL)
		gAction.suspend_point = SUSPEND_POINT_FREEMOVE;
	else
		gAction.suspend_point = SUSPEND_POINT_PLAYER_PHASE;

	WriteSuspendSave(SAVE_SUSPEND);
}
```

2. `ResumeChapterFromSuspend` 的 `switch` 加：

```c
	case SUSPEND_POINT_FREEMOVE:
		ResumeMapMainDuringPhase(mapmain);
		break;
```

并把 `SUSPEND_POINT_FREEMOVE` 放进 `include/action.h` 的 enum（用 `SUSPEND_POINT_8`
那个位置改名，避免值冲突）。

- 不推荐原因：多一个枚举、多一个 case、还要改 `suspend_ui`；收益只是「调试时能一眼
  看出是自由移动」，而 `gAction.instigator` + flag 已经足够。
- 如果漏改 `ResumeChapterFromSuspend`：BmMain 停在 `L_BMMAIN_INIT`，表现为重跑章节
  标题卡（不是崩溃）。

### O.5 读档验证清单

| 检查 | 期望 |
|---|---|
| `PlaySt.flags` 的 bit7 | 读档后仍为 1 |
| `gAction.instigator` | 等于最后操控的单位 id |
| 单位坐标 | 等于最后一次 `CommitStep` 的格子 |
| `gBmSt.cursor` | 初始化后等于单位坐标 |
| 地图 UI | 出现且显示该单位 |
| 再按方向 | 能继续走 |

---

---

## 附录 P：失败恢复与兜底

### P.1 失败分类

| 失败 | 现象 | 恢复策略 | 代码位置 |
|---|---|---|---|
| mover 被事件移走/删除/改阵营 | `gActiveUnit` 无效，继续走会操作错人 | `SyncFromWorld` 返回 FALSE → `Goto(EXIT)` | `AfterEvent` |
| mover 死亡（陷阱/事件） | HP 0；原版由 `FLAG_101` + `EventScr_GameOver` 处理 | 不要自己写 game over；让落地事件扫描跑 | `STEP_EVENT` |
| 目标格被占（增援/事件） | 提交时 `gMapUnit != 0` | 放弃这一步，回 IDLE | `CommitStep` |
| 动画中途坐标被改 | `unit->x/y != from` | `SyncFromWorld` 后放弃提交 | `CommitStep` |
| Mu 被 `EndAllMus` 收掉 | `GetUnitMu` 返回 NULL | `EnsureMu` 重建；重建失败则退回地图精灵 | `BeginStep` / `CommitStep` |
| 4 个 Mu 槽全占 | `StartMu` 返回 NULL | 显示地图精灵，暂不能走；下一帧再试 | `EnsureMu` |
| 事件结束章节 | `EndMapMain` 结束 BmMain，连带本 proc | `OnEnd` 幂等清理 | `OnEnd` |
| 外部 `Proc_EndEach(ProcScr_FreeMove)` | 不走 `Exit` | `OnEnd` 清 flag / Mu / 精灵 | `OnEnd` |
| 商店/状态画面回来 UI 没了 | `EndMapUi` 没恢复 | `AfterEvent` / `AfterStatus` → `RestoreMapUi` | 脚本 |
| `gBmSt.lock` 不平衡 | tree 2 永久冻结 | **不要自己 `UnlockGame`**；找未结束的事件/菜单 proc | 诊断 |
| 事件队列溢出 | 内存被写坏（见 §9 第 5 条） | 交互一次只起一个事件；修 `StartEventInternal` 的上界 | 事件层 |
| 读档后回到普通阶段 | flag 没落盘 / 被 `StartChapter` 清掉 | 查 `PlaySt` bit、`StartChapter`、`ResumeChapterFromSuspend` | 存档 |

### P.2 兜底代码

```c
bool FreeMove_SyncFromWorld(struct FreeMoveProc *fm)
{
    struct Unit *unit = GetUnit(gAction.instigator);

    if (!FreeMove_UnitIsControllable(unit))
        unit = FreeMove_SelectDefaultUnit();

    if (unit == NULL)
        return FALSE;

    gAction.instigator = unit->id;

    fm->unit = unit;
    gActiveUnit = unit;
    gActiveUnitId = unit->id;

    RefreshEntityMaps();
    RenderMap();
    RefreshUnitSprites();

    gBmSt.cursor.x = unit->x;
    gBmSt.cursor.y = unit->y;
    SetMapCursorPosition(unit->x, unit->y);
    gPlaySt.x_cursor = unit->x;
    gPlaySt.y_cursor = unit->y;

    FreeMove_EnsureMu(fm);
    FreeMove_RestoreMapUi();

    return TRUE;
}

void FreeMove_AfterEvent(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;

    if (!FreeMove_SyncFromWorld(fm))
        Proc_Goto(proc, L_FREEMOVE_EXIT);
}

void FreeMove_AfterStatus(ProcPtr proc)
{
    struct FreeMoveProc *fm = (void *) proc;

    InitBmDisplay();
    SetBlendNone();

    if (!FreeMove_SyncFromWorld(fm))
        Proc_Goto(proc, L_FREEMOVE_EXIT);
}
```

### P.3 外部强杀的清理

`PROC_ONEND(FreeMove_OnEnd)` 在三种情况下都会跑：

1. `L_FREEMOVE_EXIT` 的 `FreeMove_Exit` 之后；
2. 外部 `Proc_EndEach(ProcScr_FreeMove)`；
3. `EndMapMain` → `Proc_End(BmMain)` → 递归结束子 proc。

所以 `OnEnd` 必须幂等：

```c
void FreeMove_OnEnd(ProcPtr proc)
{
    FreeMove_Disable();
    EndAllMus();

    if (gActiveUnit != NULL && gActiveUnit->pinfo != NULL
        && gActiveUnit->map_sprite != NULL)
        ShowUnitSprite(gActiveUnit);
}
```

- **不要**在这里 `StartMapUi`：章节可能正在销毁，UI proc 会跟着被清。
- **不要**在这里 `WriteSuspendSave`。
- **不要**在这里改 `gPlaySt.faction`/`turn`。

### P.4 `gBmSt.lock` 诊断

在 IDLE 里临时加：

```c
if (GetGameLock() != 0)
    /* 说明还有事件/菜单没结束；正常路径不该出现 */
    ;
```

- **不要**用 `UnlockGame()` 强行配平：多减会让下一个菜单/事件在无锁状态下跑，
  问题更大。
- 正确做法：`FindProc(ProcScr_Event)`、`FindProc(ProcScr_Shop)`、菜单 proc 是否还活着；
  看树 3 的 proc 列表。

### P.5 事件队列上界（独立 bugfix，不要混进功能提交）

```c
ProcPtr StartEventInternal(EventScr const *script, ProcPtr parent)
{
    struct EventProc *proc = FindProc(ProcScr_Event);

    if (proc) {
        if (gEventScriptQueueIt >= ARRAY_COUNT(gEventScriptQueue))
            return proc;          /* 或者 ASSERT / 丢弃并记录 */

        gEventScriptQueue[gEventScriptQueueIt] = script;
        gEventScriptQueueIt++;

        return proc;
    }
    ...
}
```

这是 `event.c` 的独立修改，和自由移动没有依赖关系；建议单独一个 patch 提交。

---

## 附录 Q：测试章的完整数据与事件脚本

> 以 `src/Test/fixtures/test-chapter.c` 为蓝本。实际坐标要按 `CHAPTER_TEST` 的地图
> 改；下面用 `X_*`/`Y_*` 占位，落地时替换。

### Q.1 开场事件：打开自由移动

```c
static void TestFreeMove_Setup(struct EventProc *proc)
{
    if (gTestMenuProbe.case_id != TEST_CASE_FREE_MOVE)
        return;

    FreeMove_Enable();
}

static EventScr const EventScr_TestBattle_Opening[] = {
    EvtLoadUnits(UnitInfo_TestLevel_Blue)
    EvtMoveWait
    EvtFunc(TestBmSupply_Setup)
    EvtFunc(TestSoloAnim_Setup)
    EvtFunc(TestFreeMove_Setup)        /* 新增 */
    EvtFunc(TestLevelCap_SetupBattle)
    EvtFunc(TestHpBar_SetupDummy)
    EvtFunc(TestCombatArtBattle)
    EvtClearSkip
    EvtEnd
};
```

要点：

- 这个事件由 `EvtListTurn(0, EventScr_TestBattle_Opening, 1, 0, FACTION_BLUE)` 触发，
  在 `BmMain_ChangePhase` 里跑，**早于** `BmMain_StartPhase`，所以 flag 一定赶得上。
- `EvtLoadUnits` 之后才选人，`FreeMove_Enable` 只置 flag，不选人。

### Q.2 交互数据：村庄 / 宝箱 / 门 / 商店 / 对话 / 地面道具

```c
/* 测试地图上的坐标，按实际地图替换 */
enum
{
    X_VILLAGE = 5,  Y_VILLAGE = 6,
    X_CHEST   = 8,  Y_CHEST   = 5,
    X_DOOR    = 10, Y_DOOR    = 7,
    X_ARMORY  = 3,  Y_ARMORY  = 9,
    X_POT     = 6,  Y_POT     = 8,
};

static EventScr const EventScr_TestFree_Village[] = {
    EvtTalk(MSG_2FD)          /* 先借一句现有文本，避免加新消息 */
    EvtClearTalk
    EvtGiveItem(IID_VULNERARY)
    EvtEnd
};

static EventScr const EventScr_TestFree_Pot[] = {
    EvtTalk(MSG_2FD)
    EvtClearTalk
    EvtGiveItem(IID_ANTITOXIN)
    EvtEnd
};

static u16 const ShopItems_TestFree_Armory[] = {
    IID_IRONSWORD,
    IID_JAVELIN,
    IID_VULNERARY,
    0,
};

static EventListScr const EventListScr_TestFree_Tile[] = {
    EvtListTileMapChange(FLAG_101, EventScr_TestFree_Village,
                         X_VILLAGE, Y_VILLAGE, TILE_COMMAND_VISIT)
    EvtListChest(FLAG_102, IID_VULNERARY, 0, X_CHEST, Y_CHEST, TILE_COMMAND_CHEST)
    EvtListDoor(FLAG_103, EVENT_NOSCRIPT, X_DOOR, Y_DOOR, TILE_COMMAND_DOOR)
    EvtListShop(FLAG_104, ShopItems_TestFree_Armory,
                X_ARMORY, Y_ARMORY, TILE_COMMAND_ARMORY)
    EvtListTile(FLAG_105, EventScr_TestFree_Pot, X_POT, Y_POT, TILE_COMMAND_INTERACT)
    EvtListEnd
};

static EventListScr const EventListScr_TestFree_Talk[] = {
    EvtListTalk(FLAG_106, EventScr_TestFree_Village, PID_ROY, PID_WADE)
    EvtListTalk(FLAG_106, EventScr_TestFree_Village, PID_WADE, PID_ROY)
    EvtListEnd
};

static EventListScr const EventListScr_TestFree_Move[] = {
    EvtListTile(FLAG_107, EventScr_TestFree_Pot, X_POT, Y_POT, TILE_COMMAND_INTERACT)
    EvtListEnd
};
```

注意：

- `FLAG_101` 在原版是 GameOver 用的旗标；测试里借用前先确认不会和别的列表冲突
  （`event_list_move` 里如果也有 `FLAG_101` 的 GameOver 条目，会互相影响）。
- 宝箱/门要用 `TILE_COMMAND_CHEST`/`DOOR` 且地图地形是 chest/door；否则
  `GetAvailableTileEventCommand` 不会命中。
- 地面道具用 `TILE_COMMAND_INTERACT`，需要先落 L.5 的改动。

### Q.3 挂到 `ChapterEventInfo_Test`

```c
struct ChapterEventInfo const ChapterEventInfo_Test = {
    .event_list_turn  = EventListScr_TestBattle_Turn,
    .event_list_talk  = EventListScr_TestFree_Talk,
    .event_list_tile  = EventListScr_TestFree_Tile,
    .event_list_move  = EventListScr_TestFree_Move,
    .units_red        = UnitInfo_Test_Red,
    .units_blue       = UnitInfo_TestPrep_Blue,
    .event_script_victory = EventScr_TestBattle_Victory,
};
```

### Q.4 testmenu 入口

```c
/* 与 game_cases.c 的写法一致 */
static fu8 free_move_on_select(struct MenuProc *menu, struct MenuEntProc *ent)
{
    test_probe_set_case(TEST_CATEGORY_FREE_MOVE, TEST_CASE_FREE_MOVE);
    test_scene_start_chapter(CHAPTER_TEST);

    return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}
```

需要在 `include/hacks/test_cases.h` 里加：

```c
TEST_CATEGORY_FREE_MOVE,
...
TEST_CASE_FREE_MOVE,
```

以及 testmenu 的分类菜单项（照 `game_cases.c` 抄）。

---

## 附录 R：测试用例与观测点

> 本仓库禁止未经许可跑模拟器测试；下面是**将来要测时**的用例设计。

### R.1 纯逻辑用例（同步自检，不需要地图操作）

| 用例 | 设置 | 断言 | probe |
|---|---|---|---|
| `CanStep` 边界 | 单位放在 (0, y) | 向左 FALSE，向右取决于地形 | value0=0/1 |
| `CanStep` 占位 | 相邻格放友军 | FALSE | value1 |
| `CanStep` 地形 | 相邻格放墙/河 | FALSE | value2 |
| `CanStep` 雾 | 相邻格放 `gMapHidden=1` | FALSE | value3 |
| `UnitIsControllable` | 依次构造死亡/未部署/被救/睡眠/狂暴 | 全部 FALSE | flags 位 |
| `CheckTilePrecondition` | CHEST 有/无钥匙；SECRET 有/无会员卡；SEIZE 有/无领主 | 对应 TRUE/FALSE | value[] |

写法（放在 `CHAPTER_TEST` 的 turn-1 事件里，或 testmenu 同步 case）：

```c
static void TestFreeMove_CanStep(struct EventProc *proc)
{
    struct Unit *unit = GetUnitByPid(PID_ROY);
    bool pass = TRUE;
    u32 v0 = 0;

    if (unit == NULL) {
        test_probe_finish(FALSE);
        return;
    }

    unit->x = 0;
    unit->y = 1;
    v0 = FreeMove_CanStep(unit, FACING_LEFT);   /* 越界，必须 FALSE */
    pass &= (v0 == FALSE);

    test_probe_set_value(0, v0);
    test_probe_finish(pass);
}
```

### R.2 事件驱动用例（需要地图/真实事件）

| 用例 | 步骤 | 断言 |
|---|---|---|
| 进入自由移动 | 选 case → 开场事件置 flag → 等一帧 | `FindProc(ProcScr_FreeMove) != NULL`，`ProcScr_PlayerPhase == NULL` |
| 村庄交互 | 把单位放到村庄旁，模拟 A | `FLAG_101` 置位、背包多一件 |
| 宝箱无钥匙 | 单位不带钥匙站到宝箱上，A | 旗标不置、背包不变 |
| 宝箱有钥匙 | 带 `IID_CHESTKEY`，A | 旗标置、钥匙次数 -1、背包多一件 |
| 秘店无会员卡 | 站秘店格，A | 不弹商店、旗标不置 |
| 一次性 | 同一格按两次 A | 第二次不触发（旗标已置） |
| 对话 | 相邻 NPC，A | `FLAG_106` 置位 |
| 事件后继续走 | 交互完再按方向 | 坐标变化 |
| 退出 | 按 B | `PLAY_FLAG_FREEMOVE` 清、`ProcScr_FreeMove` 结束 |
| 中断读档 | 菜单中断 → reset → 读档 | 仍在自由移动、坐标不变 |

### R.3 观测量

- `gTestMenuProbe.value[0..3]`：坐标、旗标、背包数量、布尔结果。
- `gTestMenuProbe.flags`：位标记（例如 bit0=进入成功、bit1=退出成功）。
- `FindProc(ProcScr_FreeMove)` / `FindProc(ProcScr_PlayerPhase)` 判断阶段体。
- `gBmSt.lock` 应为 0（IDLE 时）。

### R.4 不要用按键脚本测的部分

- 移动手感、相机跟随、动画速度：帧时序不稳，录屏/人工看。
- 事件对话内容：属于事件脚本测试，不属于自由移动。

---

## 附录 S：兼容性矩阵（章节特性 × 自由移动）

| 章节特性 | 行为 | 风险 | 建议 |
|---|---|---|---|
| 无雾（`vision == 0`） | 每格只更新 `gMapUnit`/cursor/陷阱 | 低 | 默认 |
| 有雾 | 每格 `RefreshEntityMaps + RenderMap` | 掉帧 | 先逐格；掉帧再改成雾变化才刷 |
| 室内 / 屋顶 | `TERRAIN_ROOF` 不可通行；楼梯/地板正常 | 低 | 事件不要把人放到屋顶下 |
| 商店 | 支持；关店后 `AfterEvent` 恢复 UI | 中 | 实测锁/UI；秘店查会员卡 |
| 竞技场 | **不支持**（原版走 `ACTION_ARENA` 菜单） | 中 | 需要时加 `TILE_COMMAND_INTERACT` + 起竞技场 proc |
| 弩车 | 可站，但**不能使用** | 中 | 需要时加交互项 |
| 运输队 | **不支持**（原版走菜单） | 中 | 可加 `StartBmSupply` 菜单项 |
| 交易/救出/放下 | **不支持**（原版走单位动作菜单） | 中 | 不在本期范围 |
| 使用持有道具 | **不支持**（见 §7.9） | 中 | 白名单方式后续加 |
| 踩踏陷阱（火/桩） | `CommitStep` 里触发 | 低 | 必须设 `gAction.instigator` |
| 回合陷阱（火/毒气/箭） | 不触发（自由移动里 turn 不推进） | 低 | 原版也是按 turn 计数 |
| 准备阶段章节 | 准备阶段结束后才进自由移动 | 低 | 开场事件置 flag |
| 教程章 | 不建议启用（教程钩子走 player phase） | 高 | 教程章不要开 flag |
| 试炼章 | 同普通章节 | 低 | — |
| 世界地图开场 | 在章节前，不受影响 | 低 | — |
| 中断存档 | 支持（flag 在 `PlaySt`） | 低 | 实测一次 |
| 普通存档 | `StartChapter` 清 flag；重开章节后由开场事件重新置 | 低 | 别在 `EvtSetMap` 里误清 |
| 章节结束（事件） | `EndMapMain` 结束 BmMain（连带 proc） | 低 | `OnEnd` 幂等 |
| 全灭/GameOver | 由 `FLAG_101` + `EventScr_GameOver` 在落地事件里处理 | 中 | 确认测试章没有借用该旗标 |
| 通信/联机 | 不涉及 | — | — |

---

## 附录 T：性能测量与调优

### T.1 先量什么

| 指标 | 怎么量 | 期望 |
|---|---|---|
| 每格帧数 | `BeginStep` 记 `GetGameTime()`，`CommitStep` 再记，差值存 probe | ≈ `ceil(256/speed)` |
| 每帧是否掉帧 | 模拟器 frame counter / 录屏；或 `OnMain` 计数与 VBlank 计数比较 | 不明显掉 |
| 交互延迟 | 按 A 到事件第一句台词的帧数 | < 10 帧 |
| 地图 UI 跟随 | 面板是否每格更新 | 无闪烁/空面板 |
| Mu 槽 | `GetUnitMu` / 4 个槽 | 探索期只占 1 个 |

### T.2 调优顺序

1. **先保证正确**：逐格 `RefreshEntityMaps + RenderMap`（雾章）。
2. **再省**：只在「进入新雾区」时刷（比较 `gMapFog` 在视野半径内是否变化；
   或记录上一次刷新格，走 4 格才刷一次）。
3. **再省提示**：`PutInteractHint` 只在 idle 且「位置/朝向变化」时重算，结果缓存在
   `fm->flags`/字段里；不要每帧扫 `event_list_tile`。
4. **最后调速度**：调 `CONFIG_FREEMOVE_WALK_SPEED_Q4`；不要在 `CommitStep` 里 sleep。

### T.3 不要做的优化

- 不要为了省 `RefreshUnitSprites` 而手动维护 `map_sprite` 列表——出错就是叠影。
- 不要在走路期间 `EndMapUi`/`StartMapUi` 来回切——UI proc 的淡入会抖。
- 不要把 `RefreshEntityMaps` 放进 `IdleLoop` 每帧跑——它是 O(地图) 的。

---

## 附录 U：扩展指南

### U.1 加一种新交互

1. 数据：`EvtListTile(flag, script, x, y, TILE_COMMAND_INTERACT)`（或新命令）；
2. 如果要新命令：`eventinfo.h` 加 `TILE_COMMAND_*`、`StartAvailableTileEvent` 加 case；
3. 前置条件：在 `FreeMove_CheckTilePrecondition` 里加 case；
4. 钥匙/消耗：在 `FreeMove_ConsumeTileKey` 里加；
5. 不需要改状态机。

### U.2 多单位 / 队伍切换

- 现在 SELECT 只切「下一个蓝方可控单位」；如果要按编成顺序，改用
  `gUnitArrayBlue` 的顺序（`GetUnit(i)`，i 从 1 起）。
- 如果要「队伍列表菜单」，加 `MenuInfo_FreeMoveParty`，选中后 `FreeMove_SwitchUnitTo(id)`；
  注意 `EndAllMus` + 重建 Mu。
- 每个单位的速度/朝向不需要单独存，`facing` 只影响交互，切人时重置为 `FACING_DOWN`。

### U.3 坐骑 / 飞行 / 地形

- `CanUnitCrossTerrain` 已经按 `unit->jinfo->mov_table` 判；马/飞行的差异自动生效。
- 速度可以按 `UNIT_ATTR_MOUNTED` 或 `jinfo->walk_speed` 调：
  ```c
  u8 speed = (UNIT_ATTRIBUTES(unit) & UNIT_ATTR_MOUNTED) ? 0x20 : 0x18;
  ```
- 不要用 `UNIT_MOV` 做步数限制；自由移动没有预算。

### U.4 雾 / 视野

- 现在每次提交都会 `RefreshEntityMaps` + `RenderMap`；如果掉帧，改成：
  ```c
  int fog_changed = (gMapFog[unit->y][unit->x] == 0);
  if (gPlaySt.vision != 0 && fog_changed) { ... }
  ```
  （具体判定按 `gMapFog` 的语义写；`RefreshEntityMaps` 会重算它。）
- 雾中敌人由 `gMapHidden` 挡住，不要试图「走过去撞出来」——原版是 BUMP +
  `ACTION_TRAPPED`，自由移动直接不响应更简单。

### U.5 屋顶 / 室内

- `TERRAIN_ROOF` 在全部移动表里不可通行，自由移动走不上去。
- 事件如果把人放到屋顶下（`UNIT_FLAG_UNDER_ROOF | HIDDEN`），下一次提交/同步会
  `RefreshEntityMaps` 跳过它；`UpdateRoofedUnits` 负责离开时恢复。
- 不要在自由移动里主动 `UnitHideIfUnderRoof`。

### U.6 弩车 / 炮台

- 弩车格可站；要使用需要「站上去 + 选目标」的菜单，属于新交互：
  - 数据：`TILE_COMMAND_INTERACT` + 脚本；
  - C 侧：在 `CheckTilePrecondition` 里加「地形是 `TERRAIN_BALLISTA` 且有剩余次数」；
  - 触发物：`StartBallistaScreen` 之类的菜单 proc（需要先读 `trap.c` 的
    `GetBallistaTrapAt` / `GetBallistaItemAt`）。
- 第一版不做。

### U.7 商店 / 竞技场 / 运输队

- 商店已支持（`TILE_COMMAND_ARMORY/VENDOR/SECRET`）。
- 竞技场、运输队、交易、救出都需要「单位动作菜单」，不是地图交互；如果要支持，
  建议加菜单项而不是塞进 A 键：
  - `L` 菜单加 `Supply`/`Arena`/`Trade` 项，handler 里起对应 proc；
  - 这些 proc 通常会 `LockGame`，回来后 `AfterEvent` 复原。
- 不要把「使用道具/战斗」塞进 A 键：它们会结束行动/改 `HAD_ACTION`，和自由移动的
  「不消耗回合」冲突。

### U.8 战斗

- 自由移动里遇敌**不会**自动进战斗；需要事件/脚本显式触发。
- 若要做「接触敌人开战」：在 `CanStep` 里检测目标格有敌方单位 → 不移动，改为
  `StartEvent(EventScr_...Fight...)`（用 `EvtFightScript`）或走正常 `ACTION_COMBAT`
  流程（那会引入行动/回合语义，不建议）。
- 第一版不做战斗。

### U.9 存档扩展

- 只有需要额外持久化状态（例如「探索进度」「已拾取道具列表」）时才扩 chunk；
  能用章节/永久旗标表达的就用旗标。
- 扩 chunk 的步骤见 `phase-internals.md` §5.5；注意 4K 扇区、`PlaySt` 必须第一。

---

## 附录 V：逐文件实施步骤（带验证命令）

### V.0 基线

```sh
git status --short
make all
```

确认工作区干净、基线可构建。记下 `fe6re.gba` 的 sha256（用于后面比较「flag 关闭时
没变化」）。

### V.1 P0：flag + 空壳 proc

改动：

1. `include/bm.h`：`PLAY_FLAG_7` → `PLAY_FLAG_FREEMOVE`；
2. `include/freemove.h`：附录 J；
3. `src/Common/gameflow/freemove.c`：先只实现 `Init/IdleLoop/Exit/OnEnd` +
   `Enable/Disable/IsEnabled/RequestExit` + 事件包装 + 空菜单；
4. `src/Common/map/bm.c`：`BmMain_StartPhase` 分支；
5. `src/Common/chapter/chapter.c`：`StartChapter` 清 flag；
6. `src/Test/fixtures/test-chapter.c`：`TestFreeMove_Setup` + 开场事件。

验证：

```sh
make all
grep -rn "PLAY_FLAG_7" src include        # 应无输出
```

手测（需用户许可）：普通章节 flag 关闭时行为不变；测试章 flag 打开时能进、按 B 能出。

### V.2 P1：能走

实现：

- `GetHeldDirection` / `CanStep` / `StartStep` / `BeginStep` / `WaitStep` / `CommitStep` /
  `EnsureMu` / `SwitchUnit` / `PutInteractHint`（可先空实现）；
- `FreeMove_OpenStatus` / `AfterStatus` / `OpenMinimap` / `RestoreMapUi`。

验证：

- 走一步、连续走、撞墙、地图边缘、雾章；
- 状态画面/小地图返回后能继续走；
- 中断读档后仍在原地。

### V.3 P2：交互

实现：

- `FindInteractTarget` / `TryTileEvent` / `RunInteractTarget` / `CheckTilePrecondition` /
  `CheckKey` / `ConsumeTileKey` / `AfterEvent`。

验证：

- 村庄/宝箱/门/商店/对话；
- 无钥匙/无会员卡不触发；
- 一次性旗标不重复；
- 商店关掉后 UI 回来。

### V.4 P3：打磨

实现：

- `TILE_COMMAND_INTERACT`；
- `MenuInfo_FreeMove` + 离开确认；
- A 按钮提示；
- 撞墙 BUMP / 跑步动画（可选）。

验证：

- 新交互类型；
- 菜单各项；
- 手柄长时间走动不卡。

### V.5 每步提交信息模板

```
gameflow: add FreeMove phase body skeleton

- add include/freemove.h and src/Common/gameflow/freemove.c
- BmMain_StartPhase picks ProcScr_FreeMove when PLAY_FLAG_FREEMOVE is set
- StartChapter clears the flag defensively

Co-Authored-By: ...
```

（按 AGENTS：未获许可不要提交。）

---

## 附录 W：常见问题（FAQ）

**Q：为什么不直接给 `ProcScr_PlayerPhase` 加一个 `FREEMOVE` 标签？**
A：可行（§3.2），但两套输入/生命周期共用一张脚本表，`HandleAutoEnd`、`ACTION_*`、
`MOVE` 预算都要特判；独立 proc 更容易测试、也更容易删。prep phase 的复用是「同一个
`MoveSelectLoop`」，不是「同一个状态机」，别混淆。

**Q：为什么不用 `gBmSt.cursor` 当「自由移动的光标」？**
A：光标是「选格子」的模型；自由移动是「选人 + 方向」。保留 `gBmSt.cursor` 只为了
地图 UI/存档/事件，不参与输入。

**Q：为什么每格不 `StartMu`/`EndMu`？**
A：`StartMu` 会解压图形、抢 4 个槽；每格重建会慢、会抖、会抢不到槽。常驻一个（隐藏），
每格只换 move script。

**Q：为什么不用 `GenMoveScriptFromMovePath`？**
A：那是「光标选终点 + 移动力预算 + 路径图形」；自由移动是逐格，一步一个脚本。

**Q：为什么交互不自己写「宝箱逻辑」？**
A：原版已经有一整套 `StartAvailableTileEvent` 分派；自己写会漏掉地图变更、旗标、
跳过、popup、金币/道具分支。C 侧只做前置检查。

**Q：为什么事件起完直接 return，不等待？**
A：事件在 tree 3、`Event_OnInit` 里 `LockGame`；本 proc 在 tree 2，下一帧起就不跑。
你在 tree 2 里 `while (IsEventRunning())` 会永远等不到（或误导后来人）。

**Q：为什么状态画面回来要 `InitBmDisplay`？**
A：`StartModernStatScreen` 会 `EndAllMus`、切显示，但它的脚本结束时**不**恢复地图
显示（player phase 是 `PlayerPhase_0801BD08` 补的）。自由移动得自己补。

**Q：为什么商店后 UI 没了？**
A：`StartShopScreen` 第一行 `EndMapUi()`；结束时只 `InitBmDisplay`，不重开地图 UI。
`AfterEvent` 的 `RestoreMapUi` 负责。

**Q：为什么读档后没回到自由移动？**
A：三种可能：`PlaySt` 的 bit 没落盘（没设 flag）、`StartChapter` 清掉了（普通存档
重开章节正常）、`ResumeChapterFromSuspend` 走了别的 case（如果加了新 suspend point）。

---

## 附录 X：与第一部分/附录 A 的差异说明

附录 A 是「速查初稿」，附录 J–K 是「最终实现草案」。差异：

| 主题 | 附录 A 初稿 | 附录 J–K 最终 |
|---|---|---|
| INTERACT / MENU / STATUS | 用 `NEEDS_SYNC` 标志回 IDLE 处理 | 各自独立标签，`PROC_CALL` 相邻两条 |
| `FreeMove_Init` | 自己刷实体 + `EnsureMu` | 脚本里刷实体 + `EnsureMu`（顺序更清楚） |
| 菜单离开 | `fm->flags` 直接置位 | `FreeMove_RequestExit()`（可被事件复用） |
| 事件后同步 | `NEEDS_SYNC` 标志 | `AfterEvent` 紧跟 `Interact` |
| 状态画面 | `AfterStatScreen` 里 `SyncFromWorld` | `AfterStatus` 里先 `InitBmDisplay` 再同步 |

实现时以附录 J–K 为准；附录 A 只用来快速查函数签名。

---

## 附录 Y：被复用/被改动的既有函数，逐步解剖

> 改 `bm.c` / `playerphase.c` / `event.c` / `chapter.c` 时最怕「以为它只做 A，其实还做 B」。
> 这一节把这次真正读过、并且自由移动会踩到的函数按「输入 → 步骤 → 副作用 → 改动风险」
> 拆开。所有步骤都以当前代码为准；行号会漂，所以只写符号。

### Y.1 `bm.c`：阶段调度

#### `BmMain_StartPhase(proc)`

1. 读 `gPlaySt.faction`；
2. `FACTION_BLUE` → `SpawnProcLocking(ProcScr_PlayerPhase, proc)`；
3. `FACTION_RED` / `FACTION_GREEN` → `SpawnProcLocking(ProcScr_AiPhase, proc)`；
4. `Proc_Break(proc)`。

副作用：

- `SpawnProcLocking` 给 BmMain 的 `proc_lock_cnt++`；
- `Proc_Break` 清掉 `PROC_REPEAT(BmMain_StartPhase)` 的 repeat func。

改动风险：

- 这里**只能**决定「起哪个 proc」；不要顺手清 flag、改 faction、改 turn。
- 加分支后，`L_BMMAIN_DURINGPHASE` 后面的 `AiPhase_Berserk` / `UpdateTraps` /
  `CHANGEPHASE` 仍然会对**任何**阶段 proc 结束生效。自由移动退出后必然进敌方阶段，
  这是设计选择，不是 bug。

#### `BmMain_ChangePhase(proc)`

1. `ClearActiveFactionTurnEndedState()`：对 `gPlaySt.faction + 1 .. +0x40` 的每个单位
   清 `UNIT_FLAG_TURN_ENDED | UNIT_FLAG_HAD_ACTION | UNIT_FLAG_AI_PROCESSED`；
2. `RefreshUnitSprites()`；
3. `HandleChangePhase()`：`BLUE → RED`、`RED → GREEN`、`GREEN → BLUE`（后者 `turn++`、
   `DoTurnSupportExp`）；
4. `CheckAvailableTurnEvent()`：
   - TRUE → `StartAvailableTurnEvents()`（会起事件、`LockGame`）→ `return FALSE`；
   - FALSE → `return TRUE`。

副作用：

- 回合事件在**切阵营之后**扫，所以 `EvtListTurn` 的 `faction` 参数要和「新阵营」一致；
- 返回 FALSE 只停一帧，pc 已前进；BmMain 靠事件的锁继续等。

改动风险：

- 在 `ClearActiveFactionTurnEndedState` 之前做任何「按 TURN_ENDED 过滤」的事都会拿到
  上一阵营的残留；
- 自由移动不参与这里，但它的 flag 会在 `StartPhase` 被读；别在这里清。

#### `BmMain_UpdateTraps(proc)`

1. `gPlaySt.faction != FACTION_GREEN` → `return TRUE`；
2. 否则 `SpawnProcLocking(ProcScr_UpdateTraps, proc)` → `return FALSE`。

副作用：回合陷阱（火/毒气/箭）只在绿方阶段结束后结算。

对自由移动的影响：

- 自由移动期间 `turn` 不推进，回合陷阱本来就不该结算；
- **踩踏陷阱**（`TRAP_STEP_FIRE/PIKE`）是 `DoHandleStepTraps` 在每格提交时处理的，
  和这个函数无关。

#### `EndMapMain()`

1. `Proc_EndEachMarked(PROC_MARK_1)`：清地图层 proc（`LimitView`、`OpenLimitView` 等）；
2. `FindProc(ProcScr_BmMain)` → 取 `parent = mapmain->ptr`；
3. `parent->proc_lock_cnt--`；
4. `Proc_End(mapmain)` → `ClearProc` 递归结束 `proc_prev` 链 + `proc_child`。

对自由移动的影响：

- `ProcScr_FreeMove` 是 BmMain 的 child，会一起被结束；
- 所以 `OnEnd` 必须能在「章节正在销毁」时安全跑：只碰 flag/Mu/精灵，不碰 UI/存档。

### Y.2 `playerphase.c`：输入与动作（对照 FreeMove）

#### `HandlePlayerMapCursor()`

1. 若 `B` 按住且 `cursor_sprite` 的 x/y 都已 8 像素对齐 → 用 `pressed2`、步长 8；
2. 否则用 `repeated`、步长 4；
3. `HandleMoveMapCursor(step)`：把 `cursor_sprite` 朝 `cursor_sprite_target` 推进一步；
4. `HandleMoveCameraWithMapCursor(step)`：按 `CAMERA_MARGIN_*` 滚相机；
5. 若 `(cursor_sprite.x | cursor_sprite.y) & 0xF` 非 0 → 从 `gKeySt->pressed` 抹掉
   `A/B/START/R/L`。

对自由移动的启示：

- **不要复用这个函数**：它会吞键、会动光标；
- 但它的「相机边距」思路可以借鉴：Mu 的 `cam_b` 用的是同一套
  `GetCameraAdjustedX/Y`。

#### `PlayerPhase_IdleLoop(proc)`

1. `HandlePlayerMapCursor()`；
2. `L` → `TrySwitchViewedUnit` + SE；
3. `R` 且光标下有单位 → `EndMapUi`、`StartModernStatScreen`、`Goto(5)`；
4. `A` → `GetPlayerSelectKind`：
   - `NOUNIT` / `TURNENDED` → 存 `x_cursor`、开 `MenuInfo_Map`、`Goto(IDLE)`；
   - `CONTROL` → `UnitBeginAction`、`PidStatsAddAct`、`Proc_Break`；
   - `NOCONTROL` → `UnitBeginAction`、`Goto(SEE_RANGE)`；
5. `SELECT` → 菜单；
6. `START` → 小地图；
7. 兜底：`UnitSpriteHoverUpdate` + `PutMapCursor`。

关键副作用：`UnitBeginAction` 会

- `gActiveUnit = unit`、`gActiveUnitId`、`gActiveUnitMoveOrigin`；
- `gAction.instigator/id/move_count/skill_sid`；
- `gBmSt.partial_actions_taken = 0`、`gBmSt.unk_3F = 0xFF`；
- `ClearBattleGlobalState()`；
- `unit->flags |= UNIT_FLAG_HIDDEN`；
- `gMapUnit[unit->y][unit->x] = 0`。

自由移动**不能**直接调 `UnitBeginAction`：它会把单位从地图上摘掉、置 HIDDEN，
而自由移动要一直保持「单位在地图上」。

#### `PlayerPhase_BeginMoveSelect(proc)`

1. 没有 Mu 且是己方、非睡眠/狂暴 → `StartMu(gActiveUnit)` + `HideUnitSprite`；
2. `SetAutoMuDefaultFacing()`；
3. `StartAvailableMoveSelectEvent()`（教学）；
4. `gBmSt.flags |= BM_FLAG_LIMITCURSOR`；
5. `DisplayUnitActionRange(gActiveUnit)`；
6. 光标在单位身上 → `InitMovePath(FALSE)` + SE 69；否则 `InitMovePath(TRUE)`。

与自由移动的差异：

- 自由移动不调 `InitMovePath`、不置 `LIMITCURSOR`、不显示范围；
- 但「`StartMu` + `HideUnitSprite` + `SetAutoMuDefaultFacing`」这三步是一样的。

#### `PlayerPhase_MoveSelectLoop(proc)` 的 act 覆盖顺序

1. `HandlePlayerMapCursor()`；
2. `pressed & A`：
   - `CheckAvailableMoveSelectConfirmEvent()` → `ACT_EVENT`（死分支）；
   - 不受控且未行动：武器+杖 → `ACT_SWAP_RANGES`，否则 `ACT_CANCEL`；
   - `!CanSelectMoveTo` → `ACT_FAIL`；否则 `ACT_MOVE`；
   - 以上四个分支 `goto do_act`，**跳过** B/R/L 判断；
3. 只有落到 `ACT_MOVE` 才继续判 B/R/L；同帧 B 会覆盖 A；
4. `switch(act)` 执行效果。

对自由移动的启示：按键优先级要写死、不要出现「同帧两个动作都执行」；自由移动里
A/B/L/R/START/SELECT 是互斥的 `else if` 链。

#### `PlayerPhase_BeginActionSelect(proc)`

1. `gActiveUnit->x/y = gAction.x_move/y_move` + `UnitSyncMovement`；
2. 首次行动条件（未 HAD_ACTION、`ACTION_NONE`、`partial_actions_taken == 0`）→
   `gAction.move_count = gMapMovement[y][x]`；
3. `ResetTextFont()`；
4. 教学 action-select 事件 → 设 repeat func、返回；
5. 否则 `StartCenteredMenu(&MenuInfo_UnitAction, ...)` → `Proc_Break`。

自由移动的对应：**没有**这一步。自由移动不记 `move_count`、不开动作菜单。

#### `PlayerPhase_BeginAction(proc)`

1. `camret = CameraMoveWatchPosition(proc, 发起者坐标)`；`camret ^= 1`；
2. `switch (gAction.id)`：
   - `ACTION_NONE` + `partial_actions_taken != 0` → `gAction.id = ACTION_1C`；
   - `ACTION_NONE` → `PlayerPhase_CancelAction`，返回 TRUE；
   - `ACTION_TRADED*` / `ACTION_GIVE/TAKE` → 置 partial 位 + `ContinueAction`，返回 TRUE；
3. 非 `ACTION_WAIT` 且非 `just_resumed` → `suspend_point = SUSPEND_POINT_DURING_ACTION`
   （写盘调用被注释）；
4. 返回 `camret`。

自由移动的对应：不碰 `gAction.id` 的 `ACTION_*` 语义，只借用 `gAction.instigator`
做「当前操控者」的存档锚点。

#### `PlayerPhase_FinishAction(proc)`

1. `gPlaySt.vision != 0` → `RenderMapForFade`、`func_fe6_08017EDC(x_move, y_move)`、
   `RefreshEntityMaps`、`RenderMap`、`StartMapFade(FALSE)`、`RefreshUnitSprites`；
2. 否则 `func_fe6_08017EDC` + `RefreshEntityMaps` + `RenderMap`；
3. `SetMapCursorPosition(单位坐标)`；`gPlaySt.x_cursor/y_cursor = gBmSt.cursor`；
4. `PlayerPhase_AttemptReMove` → 成功则 `HideUnitSprite` + return；
5. `CheckAvailableVictoryEvent` → `EndAllMus` + 刷新 + `StartAvailableVictoryEvent` +
   `Goto(8)`；
6. `EndAllMus()`。

自由移动的对应：`CommitStep` 只做 1/2/3 的「单格版」，不调 `func_fe6_08017EDC`
（它会置 `TURN_ENDED` + `PidStatsAddMove`），也不做再移动/胜利判断（落地事件会覆盖
胜利/GameOver）。

#### `func_fe6_08017EDC(x, y)`

1. `gActiveUnit->x/y = x/y`；
2. `flags |= UNIT_FLAG_TURN_ENDED`；
3. `PidStatsAddMove(pid, gAction.move_count)`；
4. HP 非 0 → `flags &= ~UNIT_FLAG_HIDDEN`；
5. `UnitSyncMovement(gActiveUnit)`。

自由移动绝不调用它；对应的是自己的 `CommitStep`（第 4 步换成手动 `gMapUnit` +
`ShowUnitSprite`/Mu）。

#### `PlayerPhase_0801BC84` / `PlayerPhase_0801BD08`

- `0801BC84`（MOVE → R → 6 → MOVE）：
  1. 把单位放回 `gMapUnit`、清 HIDDEN；
  2. `InitBmDisplay()`；
  3. 再把单位从 `gMapUnit` 摘掉、置 HIDDEN；
  4. 按 `GetPlayerSelectKind`：CONTROL → `HideUnitSprite`；NOCONTROL → `Goto(SEE_RANGE)`。
- `0801BD08`（IDLE → R → 5 → 10 → IDLE）：
  1. `InitBmDisplay()`；
  2. `SetBlendNone()`。

自由移动的对应：`AfterStatus` 做 `InitBmDisplay + SetBlendNone`，然后
`SyncFromWorld` 重建 `gMapUnit`/Mu；不需要「放回→摘掉」的假动作，因为自由移动
从来不置 HIDDEN。

### Y.3 `event.c` / `eventinfo.c`：锁、队列、分派

#### `Event_MainLoop(proc)`

1. `SubtitleHelpDarkener / IsSubtitleHelpActive / IsMapFadeActive` → return；
2. `START` 且 `Event_SkipAllowed` → 跳过流程 → return；
3. `sleep_duration != 0` → `--` → return；
4. `on_idle != NULL` → 调它 → return；
5. `while (TRUE)`：
   - `cmd = *script++`；
   - `result = gEventCmdInfoTable[cmd].func(proc)`；
   - `JUMPED` → continue；
   - `REPEAT` → `script--` → return；
   - 否则 `script = script - 1 + size`；`YIELD` → return。

对自由移动的意义：事件期间 tree 2 完全不跑；不要轮询。

#### `StartEventInternal(script, parent)`

1. `FindProc(ProcScr_Event)`；
2. 已有 → `gEventScriptQueue[it++] = script`，返回现有 proc（**没有上界检查**）；
3. 没有 → `SpawnProc/ SpawnProcLocking`（按 parent 是树号还是 proc）；
4. 初始化 `script_start/script`、`on_idle/on_skip = NULL`、`msg_param = 0`、
   `flags = EVENT_FLAG_UNITCAM`、`sleep_duration = 0`、`background = -1`、
   `no_map = FALSE`；
5. `MapFill(gMapOther, 0)`；
6. 若首条是 `EvtNoSkip` / `EvtNoSkipNoTextSkip`，提前执行并 `script++`。

副作用：`Event_OnInit` 在 `SpawnProc` 的第一次 `StepProcScr` 里执行 → `LockGame()`。

#### `SearchAvailableEvent(info)`

1. `info->script = NULL; info->flag = 0`；
2. 循环：
   - `cmdid = LO(word0)`；
   - 若 `!CheckFlag(HI(word0))` 且 `gEventListCmdInfoTable[cmdid].func(info)`：
     - `info->script != NULL` → 返回 info；
     - `info->script == NULL` → **停止扫描**（`EvtListEnd` 的语义）；
   - `info->list_script += length`。

陷阱：命中但没设 `script` 的条目会提前结束整张列表；新增交互列表时要么保证
`script` 非空，要么用 `EVENT_NOSCRIPT`。

#### `StartAvailableTileEvent(x, y)`

1. 初始化 `EventInfo`（`list_script/x/y`，其余未初始化）；
2. `SearchAvailableEvent`，NULL 则返回；
3. `switch (info.tile_command)`：
   - `VISIT` / `SEIZE`：`StartEventFromInfo`；若 `given_money == EVENT_MONEY_MAPCHANGE`
     再 `StartMapChangeEvent(GetMapChangeIdAt)` + `DisableEventSkip`；
   - `PILLAGE`：地图变更 + 关跳过；
   - `DOOR` / `BRIDGE`：`EVENT_NOSCRIPT` → 地图变更 + `SetFlag`；否则
     `StartEventFromInfo`；最后关跳过；
   - `CHEST`：`given_iid == 0` → 地图变更 + `StartEventFromInfo`；否则
     `StartChestItemEvent` / `StartChestMoneyEvent`；`SetFlag` + 关跳过；
   - `ARMORY` / `VENDOR` / `SECRET`：`Start*ScreenOrphaned(gActiveUnit, script)`；
   - `SHOP_UNK` / `NONE`：`nop`。

对自由移动的意义：C 侧的前置检查（钥匙、会员卡、领主）必须在调用**之前**做；
这个函数只负责分派。

#### `StartEventFromInfo(info)`

1. `info->script == NULL` → 返回；
2. `SetFlag(info->flag)`；
3. `script != EVENT_NOSCRIPT` → `StartEvent(script)`。

副作用：旗标在事件**播放前**就置了；如果事件还没播（排队），旗标已经是「已触发」。

### Y.4 `chapter.c`：章节开始 / 恢复 / 结束

#### `StartChapter(parent)`

1. `InitBgs(NULL)`、`SetMainFunc(OnMain)`、`SetOnVBlank(OnVBlank)`；
2. `ResetBmSt()`（`CpuFill16(0)` 整个结构，保留 `lock`）；
3. `ApplySystemGraphics`、`ApplyUnitSpritePalettes`、`ResetChapterFlags`、
   `ResetUnitSprites`、`InitTraps`；
4. `gPlaySt.faction = FACTION_GREEN`、`turn = 0`、`vision/weather` 从章节数据；
5. `InitBmBgLayers`、`InitMapForChapter`、`InitMapTraps`；
6. `time_chapter_started`、`support_gain = 0`；
7. `CreateInitialRedUnits()`；
8. `StartMapMain(parent)`（锁 GameController）；
9. 压黑 + backdrop。

自由移动要插的只有第 3 步附近：`gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE`。

#### `ResumeChapterFromSuspend(parent)`

1. `InitBgs`、`SetMainFunc/OnVBlank`；
2. `ResetBmSt()`；
3. `SetMapCursorPosition(gPlaySt.x_cursor, gPlaySt.y_cursor)`；
4. 系统图形/单位精灵调色板/`ResetUnitSprites`；
5. `InitMapForChapter`；
6. `gBmSt.just_resumed = TRUE`；
7. `StartMapMain(parent)`；
8. 相机 = 光标居中；
9. `switch (gAction.suspend_point)` → `ResumeMapMainDuring*`；
10. 压黑。

自由移动不新增 case：`SUSPEND_POINT_PLAYER_PHASE` → `L_BMMAIN_2` → `DURINGPHASE`
→ `BmMain_StartPhase` 按 flag 选中 `ProcScr_FreeMove`。

#### `StartMapMain(parent)`

1. `SpawnProc(ProcScr_BmMain, PROC_TREE_2)`；
2. `proc->ptr = parent`；
3. `parent->proc_lock_cnt++`；
4. `StartBmVSync()`；
5. `SpawnProc(ProcScr_MapTask, PROC_TREE_4)`。

#### `ResumeMapMainDuringPhase/Action/Berserk/Arena/PhaseChange`

共同点：

- `RefreshEntityMaps()` + `RefreshUnitSprites()`；
- `SetDispEnable(0, 0, 0, 0, 0)`；
- `Proc_Goto(mapmain, L_BMMAIN_*)`。

差异：

- `DuringAction` 额外恢复 `gActiveUnit = GetUnit(gAction.instigator)`、从 `gMapUnit`
  摘掉、`HideUnitSprite`、`StartMu`；
- `DuringArena` 额外 `ArenaResume` + `BattleGenerateArena` + `BeginBattleAnimations` +
  `StartArenaResultsScreen`；
- `DuringPhaseChange` 只 `Goto(L_BMMAIN_6)`。

### Y.5 `mu.c`：一步是怎么走完的

#### `StartMu(unit)`

1. `StartMuInternal(unit->x, unit->y, unit->jinfo->id, GetUnitSpritePalette(unit))`；
2. `mu->unit = unit`；
3. `mu->cam_b = TRUE`；
4. 返回 `mu`（槽满时 NULL）。

`StartMuInternal`：

1. `GetNewMuConfig()`（4 个槽，`id = i + 1`）；
2. 已有 Mu → `soundDelay = 254`；
3. `SpawnProc(ProcScr_Mu, PROC_TREE_5)`；
4. 初始化 `state = INACTIVE`、`x_q4/y_q4`、`facing = 11`、`move_clock_q4 = 0`、
   `step_sound_clock`、`jid`、`hidden_b = FALSE`；
5. `StartSpriteAnim`、`SetSpriteAnimId(4)`、`Decompress` 图形、设置 `oam2`。

#### `SetMuMoveScript(mu, scr)`

1. 把 `scr` 的前 `0x40` 字节拷进 `mu->config->movescr`；
2. `pc = 0`；
3. `state = MU_STATE_MOVEMENT`；
4. `PlayMuStepSe(mu)`（脚步 SE）。

#### `RunMuMoveScript(mu)`

逐条读 `movescr[pc++]`：

| 命令 | 处理 |
|---|---|
| `MOVE_*` | 若朝向不同 → `SetMuFacing`；`state = MOVEMENT`；**return** |
| `FACE_*` | 只 `SetMuFacing`，继续 |
| `SET_SPEED` | `move_config = 下一个字节`，继续 |
| `SLEEP` | `move_clock_q4 = 下一个字节`，`state = SLEEPING`，return |
| `BUMP` | `EndMuMovement`、`state = BUMPING`、`StartMuFogBump(屏幕坐标)`，return |
| `HALT` | `HaltMu`（`state = INACTIVE`），return |
| `END` | `EndMuMovement` + `EndMu`，return |

#### `Mu_OnStateMovement(mu)`

1. `speed = GetMuQ4MovementSpeed(mu)`；
2. `move_clock_q4 += speed`；
3. `x_q4 += speed * dx[facing]`；`y_q4 += speed * dy[facing]`；
4. 若 `(move_clock_q4 >> 4) >= 16`：
   - `move_clock_q4 -= 16 << 4`；
   - 回退多余像素；
   - `x_q4/y_q4` 对齐到 16 像素；
5. `cam_b` → `gBmSt.camera = GetCameraAdjustedX/Y(x_q4>>4)`；
6. `UpdateMuStepSounds`。

#### `GetMuQ4MovementSpeed(mu)`

1. `move_config != 0` → 返回它；
2. `fast_walk_b` → `16 << 4`；
3. 非首周目且按住 A → `8 << 4`；
4. `config_walk_speed == 0` → `sMuWalkSpeedLut[jinfo->walk_speed] << 4`；
5. 否则 `4 << 4`。

#### `GetUnitMu(unit)`

遍历 4 个槽；`sMuConfig[i].id != 0 && proc->unit == unit` 才返回。
`Mu_OnEnd` 只清 `config->id`，所以槽里可能留着已释放的 proc 指针——这个函数会过滤。

#### `EndMu` / `EndAllMus` / `HaltMu`

- `EndMu(mu)` → `Proc_End(mu)` → `Mu_OnEnd`：`config->id = 0`、`EndSpriteAnim`；
- `EndAllMus()` → `Proc_EndEach(ProcScr_Mu)`；
- `HaltMu()` → `EndMuMovement` + `state = INACTIVE`（proc 还在）。

### Y.6 UI / 单位精灵

#### `RefreshEntityMaps()`

1. `MapFill(gMapUnit, 0)`；
2. `MapFill(gMapFog, vision == 0 ? 1 : 0)`；
3. `MapFill(gMapHidden, 0)`；
4. `SetWorkingMap(gMapFog)`；
5. 蓝/绿（id `1 .. FACTION_RED`）：
   - 跳过 HIDDEN；
   - `gMapUnit[y][x] = id`；
   - `vision != 0` → `MapAddInRange(x, y, GetUnitVision(unit), +1)`；
6. 红/紫（`FACTION_RED+1 .. FACTION_PURPLE+6`）：
   - 非红方阶段：跳过 HIDDEN；雾中未点亮 → `gMapHidden = 1` + `CONCEALED`；
     否则 `gMapUnit = id` + 清 `CONCEALED`（若曾被遮 → `MAPFADE`）；
   - 红方阶段：跳过 HIDDEN；按雾设置/清 `CONCEALED`；**总是**写 `gMapUnit`。

自由移动每格提交后调用它（雾章），保证 `gMapUnit`/`gMapHidden`/`gMapFog` 一致。

#### `RefreshUnitSprites()`

1. 重置 `gNextFreeUnitSprite`；
2. 遍历 `1 .. FACTION_PURPLE+6`：
   - 无单位/无 `pinfo` → 跳过；
   - `unit->map_sprite = NULL`；
   - HIDDEN 或 CONCEALED → 跳过（不建精灵）；
   - `gMapUnit[y][x] == 0` → 跳过；
   - `AddUnitSprite`、设 `x/y/oam2`、`config = GetUnitSpriteInfo(...).size`；
   - `MAPFADE` → `config += 3`；
3. 遍历陷阱表，给弩车等加特殊精灵；
4. （后续）注册 VRAM 传输。

关键：`config` 被重置 → `HideUnitSprite` 的 0x80 丢失。自由移动在每次调用后要
重新 `HideUnitSprite`。

#### `HideUnitSprite` / `ShowUnitSprite`

- `HideUnitSprite(unit)`：`unit->map_sprite` 非空 → `config |= 0x80`；
- `ShowUnitSprite(unit)`：`config &= ~0x80`；
- `GetUnitSpriteHiddenFlag`：读这个位。

#### `StartMapUi` / `DoStartMapUi` / `EndMapUi`

- `StartMapUi()`：`SpawnProc(ProcScr_StartMapUi, tree 3)`；
- `ProcScr_StartMapUi`：`WHILE(IsMapFadeActive)` → `DoStartMapUi`；
- `DoStartMapUi`：
  1. `SetWinEnable(0,0,0)`、窗口/混合配置；
  2. `SetBgOffset(0/1/2, 0, 0)`；
  3. `Decompress(Img_MapUiElements, ...)`、拷贝数字图、调色板；
  4. `ResetTextFont()`；
  5. `config_terrain_mapui == 0` → spawn `ProcScr_TerrainMapUi`；
  6. `config_unit_mapui == 0` → spawn `ProcScr_UnitMapUi`；`== 1` → `UnitBurstMapUi`。
- `EndMapUi()`：`Proc_EndEach` 三个 MapUi proc + `SetBlendNone` + `ClearUi`。

#### `UnitMapUi_Loop(proc)`

1. `unit = GetUnit(gMapUnit[gBmSt.cursor.y][gBmSt.cursor.x])`；
2. `unit_clock++`；`UnitMapUiUpdate`；
3. 每 0x3F 帧 `PutUnitMapUi`；
4. 记录 `x_cursor_prev/y_cursor_prev`，读 `gBmSt.cursor`；
5. 光标没变 → return；
6. 有单位且没有 `CamMove` → 按屏幕侧决定 `Goto(1)` 或 `Break`；
7. 否则 `Break`（由 `UnitMapUi_UnitChange` 处理）。

#### `PutSysAButton(x, y, palid)`

```c
u8 frame = (GetGameTime() % 0x10) & 8;
PutSprite(4, x, y, Sprite_16x16,
          OAM2_CHR(OBCHR_SYSTEM_OBJECTS + (frame ? 0x50 : 0x10)) + OAM2_PAL(palid));
```

- 16x16，每 8 帧切一帧；
- `OnMain` 开头 `ClearSprites()`，所以每帧画一次即可。

### Y.7 商店 / 状态画面的完整时序

#### `StartShopScreen(unit, iid_list, type, parent)`

1. `EndMapUi()`；
2. `parent != NULL` → `SpawnProcLocking(ProcScr_Shop, parent)`；否则
   `SpawnProc(ProcScr_Shop, PROC_TREE_3)`；
3. 设 `shopType/unit`，拷贝/解析货单。

`ProcScr_Shop` 关键段：

1. `StartShopFadeIn`：
   - `LockGame()`；
   - `SLEEP(1)`；
   - 淡出 BGM；
   - 淡黑；
   - `LockBmDisplay()`；
2. `Shop_Start` / `Shop_InitBuyState` / 画手 / 淡入 / 入场对话；
3. 买/卖循环；
4. `ProcScr_ShopFadeOut`：
   - `ClearTalk()`；
   - `UnlockBmDisplay()`；
   - `InitBmDisplay()`；
   - `StartMapSongBgm()`；
   - 淡入；
   - `UnlockGame()`。

自由移动的影响：`EndMapUi` 已经关掉地图 UI；`UnlockGame` 后 `AfterEvent` 负责
`RestoreMapUi`。

#### `StartModernStatScreen(unit, parent)`

1. `EndAllMus()`；
2. `unit->flags &= ~UNIT_FLAG_HIDDEN`；
3. `ShowUnitSprite(unit)`；
4. `mss_start`：
   - `gMssSt.unit = unit`；`help = NULL`；
   - `PidStatsAddStatView(pid)`；
   - `PlaySe(SONG_6A)`；
   - `SpawnProcLocking(ProcScr_modern_statscreen, parent)`；
   - 设 page 字段。

结束（`PL_MSS_END`）：

1. `mss_spawn_slide_out`；
2. `YIELD`；
3. `mss_end`；
4. `YIELD`；
5. `mss_set_last_unit`；
6. `EndGreenText`；
7. `PROC_END`。

**没有** `InitBmDisplay`、没有 `StartMapSongBgm`、没有 `RestoreMapUi` —— 这些是
调用方（player phase 的 `L_PLAYERPHASE_5`；自由移动的 `AfterStatus`）的责任。

### Y.8 调用图

```
BmMain_StartPhase
  └─ SpawnProcLocking(ProcScr_FreeMove)
       ├─ FreeMove_Init
       │    ├─ FreeMove_UnitIsControllable / SelectDefaultUnit
       │    ├─ gAction / gActiveUnit / cursor / camera
       │    └─ (返回后脚本) RefreshEntityMaps / RenderMap / RefreshUnitSprites
       │                   / HideUnitSprite / EnsureMu / StartMapUi
       ├─ FreeMove_IdleLoop
       │    ├─ PutInteractHint → FindInteractTarget → GetAvailableTileEventCommand
       │    ├─ Goto INTERACT/STATUS/MENU/MINIMAP/EXIT
       │    └─ CanStep → pending_dir → Break
       ├─ FreeMove_WALK
       │    ├─ BeginStep → EnsureMu → StartStep → SetMuMoveScript
       │    │                                   └─ Mu_OnStateMovement
       │    ├─ WaitStep → GetUnitMu / IsMuActive
       │    └─ CommitStep → gMapUnit / cursor / RefreshEntityMaps
       │                    / EnsureMu / DoHandleStepTraps
       ├─ FreeMove_STEP_EVENT
       │    └─ RunStepEvents → StartAvailableMoveEvents → StartEvent
       ├─ FreeMove_INTERACT
       │    ├─ Interact → EndMapUi → FindInteractTarget → RunInteractTarget
       │    │              └─ StartAvailableTileEvent
       │    │                   ├─ SearchAvailableEvent
       │    │                   ├─ StartEventFromInfo → SetFlag + StartEvent
       │    │                   │                    └─ Event_OnInit → LockGame
       │    │                   └─ Start*ScreenOrphaned (商店)
       │    └─ AfterEvent → SyncFromWorld → RefreshEntityMaps / EnsureMu / RestoreMapUi
       ├─ FreeMove_STATUS
       │    ├─ OpenStatus → StartModernStatScreen → SpawnProcLocking
       │    └─ AfterStatus → InitBmDisplay / SetBlendNone / SyncFromWorld
       ├─ FreeMove_MENU
       │    ├─ OpenMenu → StartAdjustedMenu → StartLockingMenuExt → LockGame
       │    └─ AfterEvent
       └─ FreeMove_EXIT
            └─ Exit → Disable / EndMapUi / EndAllMus / ShowUnitSprite / refresh
```

### Y.9 字段所有权表（自由移动会读写的全局）

| 字段 | 谁写 | 谁读 | 自由移动要不要碰 | 备注 |
|---|---|---|---|---|
| `gPlaySt.flags` bit7 | `FreeMove_Enable/Disable`、`StartChapter` | `BmMain_StartPhase` | 是 | 持久化 |
| `gPlaySt.x_cursor/y_cursor` | `CommitStep`/`Exit`/存档 | 光标恢复、UI | 是 | 读档用 |
| `gPlaySt.faction/turn` | BmMain | 全局 | 否 | 自由移动不改 |
| `gBmSt.cursor` | `CommitStep`/`Init`/`SwitchUnit` | 地图 UI、存档 | 是 | 必须同步 |
| `gBmSt.camera` | `Mu` 的 `cam_b`、`Init`、`SwitchUnit` | 渲染 | 是 | 像素坐标 |
| `gBmSt.lock` | `LockGame/UnlockGame` | `OnMain` | 否 | 不手动配平 |
| `gBmSt.partial_actions_taken` | `Init` | `BeginActionSelect` | 是（清零） | 避免残留 |
| `gBmSt.just_resumed` | `ResumeChapterFromSuspend` | `BeginAction` | 否 | 自由移动不读 |
| `gAction.instigator` | `Init`/`SwitchUnit`/`Sync` | `SyncFromWorld`、存档 | 是 | 恢复锚点 |
| `gAction.id` | `Init` | `DoAction` | 是（清 `ACTION_NONE`） | 不参与自由移动 |
| `gAction.move_count` | `Init` | 再移动 | 是（清零） | — |
| `gActiveUnit` | `Init`/`Sync`/`Switch` | 大量 | 是 | 必须指向 mover |
| `gActiveUnitId` | 同上 | 存档/调试 | 是 | — |
| `gMapUnit` | `CommitStep`/`Init`/`Sync`/`RefreshEntityMaps` | 占用/UI/事件 | 是 | 与坐标一致 |
| `gMapHidden` | `RefreshEntityMaps` | `CanStep` | 只读 | 雾中敌人 |
| `gMapFog` | `RefreshEntityMaps` | UI/雾 | 只读 | 雾章 |
| `gMapTerrain` | 地图/事件 | `CanStep`/钥匙 | 只读 | — |
| `unit->x/y` | `CommitStep`/`Sync` | 全局 | 是 | 提交时改 |
| `unit->flags` HIDDEN | 不碰 | `RefreshUnitSprites` | **否** | 只 `HideUnitSprite` |
| `unit->map_sprite->config` 0x80 | `HideUnitSprite` | 渲染 | 是 | 刷新后重设 |
| `pinfo->id` | 不碰 | 对话/存档 | 只读 | — |
| `gEventScriptQueue` | 事件 | 事件 | 否 | 一次交互只起一个事件 |

---

## 附：一句话回答「建新 phase 还是用 player phase」

- **建新 phase（新阵营/新回合标签）**：错。FE6 的阵营是 id 高位掩码，回合循环是硬编码的
  三段；新 phase 会污染 id 掩码、回合事件、AI、存档，回归面最大。
- **直接用 player phase（扩 `IdleLoop`）**：错。光标、移动预算、`ACTION_*`、自动结束、
  `TURN_ENDED` 全是「每回合一次行动」的契约，改成两种模式共用会让 playerphase.c 变成
  两台状态机，还牵连 prep phase 的共用标签。
- **正确做法**：新增一个与 `ProcScr_PlayerPhase` 平级的 `ProcScr_FreeMove`，在
  `BmMain_StartPhase` 的蓝方分支按 `PLAY_FLAG_FREEMOVE` 二选一；交互全部交给事件层
  （`event_list_tile` / `_talk` / `_move`，必要时加 `TILE_COMMAND_INTERACT`）。
  这就是 FE8U 参考实现的做法，也是本仓库 prep phase 已经用过的「平级 proc + 复用积木」模式。

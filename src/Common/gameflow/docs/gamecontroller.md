# GameController：游戏主状态机

源码：`src/Common/gameflow/gamecontroller.c`
头文件：`include/gamecontroller.h`
相关：`src/Common/gameflow/opanim.c`（序章动画）、`src/Common/gameflow/titlescreen.c`（标题画面）、
`src/Common/menu/savemenu.c`（主菜单 / 存档菜单）、`src/Common/chapter/chapter.c`（章节）

一句话：**一个常驻 proc，用它自己的脚本位置（proc_script_pc）表示「游戏现在在哪个大环节」**，
所有子环节（动画、标题、菜单、章节）都是它 spawn 出来并加锁的子 proc；子 proc 结束，
脚本继续往下走到 `PROC_GOTO` 指定的下一个标签。

---

## 1. 入口

```
src/Common/crt0/main.c 的 main()
    SetOnVBlank(OnVBlank);      // 见 bm.c 的 OnVBlank()
    StartGame();                // 见 gamecontroller.c 的 StartGame()
    while (TRUE) { RunMainFunc(); SoftResetIfKeyCombo(); }
```

`StartGame()` 做的事：

```c
SetMainFunc(OnMain);            // 主循环换成地图主循环（每帧跑 proc 树）
SetOnVBlank(OnVBlank);

proc = SpawnProc(ProcScr_GameController, PROC_TREE_3);
proc->next_action  = GAME_ACTION_0;   // 初始「从主菜单开始」
proc->next_chapter = 0;               // 0 = 还没有下一章
proc->demo_counter = 0;
```

放在 **tree 3** 是关键：`OnMain()` 里 tree 2（地图/章节/玩家阶段）会被 `gBmSt.lock`
挡住，而 tree 3 永远跑，所以菜单、UI、事件、GameController 本身在「游戏被锁住」时仍然运转。

`GetGameController()`（`gamecontroller.c`）用 `FindProc(ProcScr_GameController)` 取回它，
`SetNextGameAction()` / `SetNextChapter()` / `HasNextChapter()` 都是通过它在别处写状态。

## 2. 脚本与标签

标签定义在 `include/gamecontroller.h`：

| 标签 | 值 |
|---|---|
| `L_GAMECTRL_OPENINGSEQ` | 0 |
| `L_GAMECTRL_CLASSDEMO` | 1 |
| `L_GAMECTRL_SCENEDEMO` | 2 |
| `L_GAMECTRL_TITLE` | 3 |
| `L_GAMECTRL_MAINMENU` | 4 |
| `L_GAMECTRL_CHAPTER` | 5 |
| `L_GAMECTRL_LOADSUSPEND` | 6 |
| `L_GAMECTRL_POSTCHAPTER` | 7 |
| `L_GAMECTRL_POSTTRIAL` | 8 |
| `L_GAMECTRL_TUTORIAL` | 9 |
| `L_GAMECTRL_LINK` | 10 |
| `L_GAMECTRL_TRIAL` | 11 |
| `L_GAMECTRL_PREENDING` | 12 |
| `L_GAMECTRL_ENDING` | 13 |
| `L_GAMECTRL_SRAMRESET` | 14 |

脚本头部（`gamecontroller.c`）在进入标签体系之前还有几条初始化命令：

```
PROC_19                      // 空命令占位（原 ROM 残留）
PROC_MARK(PROC_MARK_GAMECTRL)// mark = 11，CleanupGame() 靠它认「谁是主状态机」
PROC_19

PROC_CALL(GC_CheckSramResetKeyCombo)   // 开机时按住 SELECT+R+L → 直接进重置画面
PROC_CALL(GC_InitFastStartCheck)       // clock = 20
PROC_REPEAT(GC_FastStartCheck)         // 开机一直按住 START 满 20 帧 → 跳过序章进主菜单
```

`GC_FastStartCheck()`：START 一松手就 `Proc_Break()` 正常往下走（进序章）；
一直按住则 `clock--`，`< 0` 时 `Proc_Goto(L_GAMECTRL_MAINMENU)`。注意 `PROC_REPEAT` 被
`Proc_Break` 清掉后，脚本从下一条命令（`L_GAMECTRL_OPENINGSEQ`）继续，所以这是「快进」而不是「跳转 + 返回」。

## 3. 状态机总图

```
                 ┌────────────── 开机（GC_CheckSramResetKeyCombo / 快进检查）──────────────┐
                 │                                                                          │
                 ▼                                                                          │
   ┌──► L_GAMECTRL_OPENINGSEQ ──────────────────────────────────────────┐                   │
   │        ForceEnableSounds                                            │                   │
   │        START_CHILD_LOCKING(ProcScr_OpAnim)   序章动画（可跳过）      │                   │
   │        GC_PostIntro()                                               │                   │
   │        PROC_YIELD → GOTO TITLE                                      │                   │
   │                                                                     │                   │
   │   ┌─ L_GAMECTRL_TITLE ◄─────────────────────────────────────────┐   │                   │
   │   │    ForceEnableSounds                                         │   │                   │
   │   │    START_CHILD_LOCKING(ProcScr_TitleScreenHandler) → 标题     │   │                   │
   │   │    GC_PostIntro() → GOTO OPENINGSEQ（循环回序章）             │   │                   │
   │   │                                                              │   │                   │
   │   │   L_GAMECTRL_MAINMENU                                        │   │                   │
   │   │    ForceEnableSounds / StartMainMenu() （子 proc + 锁）        │   │                   │
   │   │    GC_PostMainMenu() → 见 §4 跳转表                           │   │                   │
   │   │        │                                                     │   │                   │
   │   │        ├─ CHAPTER ──┐                                        │   │                   │
   │   │        ├─ LOADSUSPEND ─┐                                     │   │                   │
   │   │        ├─ TITLE ───────┼──────────────────────────────────────┘   │                   │
   │   │        ├─ LINK / TUTORIAL / TRIAL                                │                   │
   │   │                                                              │   │                   │
   │   └─ L_GAMECTRL_CHAPTER ──────────────────────────────────────────┘   │                   │
   │        GC_CheckForGameEnded() （PLAY_FLAG_COMPLETE → ENDING）          │                   │
   │        START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)  章节前事件     │                   │
   │        GC_DarkenScreen()                                              │                   │
   │        PROC_YIELD                                                     │                   │
   │        StartChapter()  → BmMain（子 proc，锁住本 proc，章节整体在这）   │                   │
   │        ▼ 章节结束（EndMapMain）                                        │                   │
   │   L_GAMECTRL_POSTCHAPTER                                              │                   │
   │        PROC_YIELD / GC_PostChapter() （0→TITLE，2→PREENDING）           │                   │
   │        GC_InitNextChapter()   下一章号 + 清单位                          │                   │
   │        StartSaveMenu()        战后存档菜单                              │                   │
   │        PROC_GOTO(CHAPTER)  ───────────────────────────────────────────┘                   │
   │                                                                                          │
   └─ L_GAMECTRL_SRAMRESET（开机键位）→ 播放壁画 → GOTO OPENINGSEQ ───────────────────────────┘
```

各分支的实际跳转由 §4 的 `next_action` 决定，脚本本身只写「按状态分派」。

## 4. `next_action`（GAME_ACTION_*）的含义与设置点

`GAME_ACTION_*` 没有统一语义（`include/gamecontroller.h` 的注释就是「含义随状态而变」），
它只在**特定标签**里被解释：

| 解释位置 | 值 | 去向 |
|---|---|---|
| `GC_PostIntro` | 0 | MAINMENU（新游戏 / 读档后进入游戏） |
| | 1 | 演示：`demo_counter & 1` 偶数 → CLASSDEMO，奇数 → SCENEDEMO |
| | 2 | TITLE（序章动画被跳过，或从标题回来） |
| `GC_PostDemo` | 0 | TITLE |
| | 1 | OPENINGSEQ（演示结束回序章循环） |
| `GC_PostMainMenu` | 0/1/2 | CHAPTER（对应三个存档位） |
| | 3 | LOADSUSPEND（读中断存档） |
| | 4 | TITLE（回标题） |
| | 5 | LINK（通信斗技场，脚本里是空实现） |
| | 8 | TUTORIAL（教学模式） |
| | 6 | TRIAL（试炼 / 追加地图） |
| | 7 | **没有 case**：函数直接返回，脚本顺着 fallthrough 落进 CHAPTER |
| `GC_PostChapter` | 0 | TITLE |
| | 2 | PREENDING（最终章结束） |
| | 1 | 什么都不做 → 走 POSTCHAPTER 剩余的存档流程进下一章 |
| `GC_PostLoadSuspend` | — | 直接看 `PLAY_FLAG_COMPLETE`：已完成 → POSTTRIAL，否则 → POSTCHAPTER |

谁在写它（全仓库设置点）：

| 位置 | 值 | 时机 |
|---|---|---|
| `titlescreen.c` `Title_Idle` | 1 | 标题停留 `gTitleDuration` 帧没按键 → 进演示 |
| `titlescreen.c` `Title_Idle` | 0 | 标题画面按 A/START → 主菜单 |
| `opanim.c` `OpAnimfxTerminator_Loop` | 2 | 序章动画中按 A/B/START → 跳过 |
| `savemenu.c` | 5 / 8 / 7 | 主菜单「追加」子菜单里的三个指定选项（`sel_index` 2 / 4 / 8） |
| `savemenu.c` | 3 | 选「继续中断存档」 |
| `savemenu.c` | `0 + slot` | 选「继续游戏」的第 slot 个存档 |
| `savemenu.c` | 0 | 「新游戏」 |
| `savemenu.c` | 4 | 存档菜单里选「回主菜单」 |
| `chapter.c` `GC_SaveDataPostChapter` | 2 | 终章通关存档（写通关记录） |
| `event.c` `EvtCmd_NextChapter` | 1 | 事件脚本切下一章 |
| `event.c` `EvtCmd_EndGame` | 2 | 事件脚本结束游戏 |
| `eventfunctions.c` `DemoScene_StartMonologue` | 1 | 演示场景开始 |
| `eventfunctions.c` `DemoSceneIntro_Init` | 0 | 演示场景被按键打断 |
| `menu/suspend_ui.c` `PostGameOverHandler` | 0 | 全灭后回主菜单 |

## 5. 各标签的细节

### 5.1 OPENINGSEQ

`ForceEnableSounds()` 关掉存档里的静音设置 → `PROC_START_CHILD_LOCKING(ProcScr_OpAnim)`。

`ProcScr_OpAnim`（`opanim.c`）负责序章动画本身：初始化 BG → 起一个可跳过子 proc
`ProcScr_OpAnimfxTerminator` → 锁定跑 `ProcScr_OpAnim6`（雷霆 / 龙的特效段）→ 收掉
terminator → 锁定跑 `ProcScr_TitleScreenFromOp`（`gamedata/scenes/opanim6.s`，
「在动画背景上淡入标题」）→ 结束。也就是说**标题画面其实是在序章动画脚本内部长出来的**，
`L_GAMECTRL_OPENINGSEQ` 之后那段 `GC_PostIntro()` 要等标题 proc 结束（玩家按键或超时）才执行。

跳过机制：terminator 检测 A/B/START → `SetNextGameAction(GAME_ACTION_2)` +
`bool_opanim_03005284 = true` → `Proc_EndEachMarked(PROC_MARK_OPANIM)` 砍掉动画各层；
`Title_EndIfOpAnimSkipped()`（`titlescreen.c`）在标题 proc 里看到这个标志就
`Proc_End` 自己，标题直接收场，`GC_PostIntro` 看到 `GAME_ACTION_2` → 跳 TITLE。

### 5.2 CLASSDEMO / SCENEDEMO

吸引模式（演示）的两个分支，脚本里基本是空壳：

- `L_GAMECTRL_CLASSDEMO` → `GC_PostDemo()` → GOTO OPENINGSEQ；
- `L_GAMECTRL_SCENEDEMO` → `GC_InitDemo()`（`demo_counter++`，决定下次走哪个分支）→
  真正的演示事件 `PROC_CALL_ARG(StartDemoSceneEvent, 0)` 与 `CleanupGame` **被注释掉了**
  → `GC_PostDemo()` → GOTO OPENINGSEQ。

结论：当前移植里演示模式只是「序章 ↔ 标题」的循环，`GC_StartClassDemo()` 只有声明
（`include/gamecontroller.h`）没有定义，`previous_demo_class_set` 字段也没人用。

### 5.3 TITLE

`PROC_START_CHILD_LOCKING(ProcScr_TitleScreenHandler)`（`opanim.c`，里面再锁定
`ProcScr_TitleScreen`）→ 标题画面。标题 proc 结束（按键或超时）后 `GC_PostIntro()`
按 `next_action` 分派，然后 `PROC_GOTO(OPENINGSEQ)`。

> 注意这里是**回 OPENINGSEQ**，不是直接回标题：所以从主菜单按「回标题」会重新跑一遍序章动画，
> 这是原版行为。

### 5.4 MAINMENU

`StartMainMenu()`（`savemenu.c`）= `SpawnProcLocking(ProcScr_SaveMenu, parent)`，
锁住 GameController 直到菜单退出；菜单退出前 `SaveMenu_Finish()` 把选择写进
`SetNextGameAction()`。回到脚本后 `GC_PostMainMenu()` 分派，中间两个 `PROC_YIELD`
各让出一帧，然后落进 CHAPTER。

### 5.5 CHAPTER

```
GC_CheckForGameEnded()                       // PLAY_FLAG_COMPLETE → GOTO ENDING
START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)
GC_DarkenScreen()                            // 混合压暗（遮罩层生效）
PROC_YIELD
StartChapter()                               // ← 章节真正的入口，锁住本 proc
```

`GC_CheckForGameEnded()` 只看 `gPlaySt.flags & PLAY_FLAG_COMPLETE`，通关后回到这里
直接去结局，不再开章节。

`ProcScr_WorldMapIntroEvent`（`worldmap/worldmap.c`）是「章节前的世界地图事件」：
`sleep 1 → StartWmEvent() → PROC_WHILE(IsEventRunning)`。

`StartChapter()`（`chapter.c`）：

1. `InitBgs`、`ResetBmSt()`、清章标志、`InitTraps()`；
2. `gPlaySt.faction = FACTION_GREEN`、`turn = 0`，读 `vision` / `weather`；
3. `InitMapForChapter()` → `InitMapTraps()` → `CreateInitialRedUnits()`；
4. `StartMapMain(parent)`：`SpawnProc(ProcScr_BmMain, PROC_TREE_2)` 并把 **parent 的
   `proc_lock_cnt++`**（所以 `PROC_CALL(StartChapter)` 之后的脚本命令要等整个章节结束）；
5. 起 `StartBmVSync()` 与 `ProcScr_MapTask`，最后压黑。

章节的结束不是本文件决定的：事件脚本命令（`EvtCmd_NextChapter` / `EvtCmd_EndGame` /
`EventEndBattleMap`）会置 `EVENT_FLAG_ENDMAPMAIN`，事件 proc 收尾时
`Event_MaybeEndMapMain()`（`event.c`）调用 `EndMapMain()`（`chapter.c`），
它把 parent 解锁 —— GameController 脚本这才继续执行 `L_GAMECTRL_POSTCHAPTER`。
地图菜单的「回合结束」（`MapMenu_End_Select`，`mapmenu.c`）只结束**玩家阶段 proc**，
让 BmMain 走到下一个阶段，离章节结束还早。

### 5.6 POSTCHAPTER

```
PROC_YIELD                    // 给战场收尾一帧
GC_PostChapter()              // 0 → TITLE；2 → PREENDING；1 → 不动
PROC_YIELD
GC_InitNextChapter()          // RegisterChapterStats + chapter = next_chapter + 清单位
StartSaveMenu()               // 战后存档（锁住 proc）
PROC_YIELD
PROC_GOTO(CHAPTER)            // 直接开下一章
```

> 顺序上先 `GC_InitNextChapter()` 再 `StartSaveMenu()`，所以战后存档里记的已经是新章号。
> 是否还有下一章由 `HasNextChapter()` 判断（`next_chapter != 0`）。

### 5.7 LOADSUSPEND

`GC_DarkenScreen` → `ResumeChapterFromSuspend()`（`chapter.c`：重建战场、按
`gAction.suspend_point` 选 `ResumeMapMainDuringAction/Phase/Berserk/Arena/PhaseChange`
把 BmMain 定位到存档那一刻的检查点，并置 `gBmSt.just_resumed = TRUE`）→
`GC_PostLoadSuspend()`：已完成通关 → POSTTRIAL，否则 → POSTCHAPTER。

### 5.8 TRIAL/ POSTTRIAL

试炼（追加地图）：`GC_InitTrialChapter()`（清战斗统计、清动态技能、清单位）→
`StartChapter()`（fallthrough 到 POSTTRIAL）→ 跑完章节 → `GC_PostChapter()` →
`GC_ClearSuspend()`（作废中断存档）→ `NewPlayRankTrail()`（`playrank.c` 里是空函数占位）→
回 TITLE。**不走存档菜单**，因为试炼成绩不存盘。

### 5.9 TUTORIAL

`GC_InitTutorial()`：`InitPlayConfig(FALSE)`、`PLAY_FLAG_TUTORIAL`、清永久/章节标志、
`InitUnits()`、`gPlaySt.chapter = CHAPTER_TUTORIAL` → 世界地图事件 → `StartChapter()` →
回 MAINMENU。

### 5.10 LINK

通信斗技场入口，`StartLinkArenaMainMenu()` 被注释，脚本只 `PROC_YIELD` 后回 MAINMENU。

### 5.11 PREENDING / ENDING

`GC_SaveDataPostChapter()`（`chapter.c`）：`SetNextGameAction(GAME_ACTION_2)`、
记下 `ending_id`、写通关存档 → `StartSaveMenu()` → 进 ENDING →
`StartGameEndingScene()`（结局演出）→ 回 TITLE。

### 5.12 SRAMRESET

开机时 `GC_CheckSramResetKeyCombo()` 命中（`held == SELECT|RIGHT|L`，注意是**精确相等**）才进来：
`GC_InitSramResetScreen()`（初始化系统图形 + `StartMuralBackground()` 壁画）→
淡入 → （原版此处调 `StartEvent_SioXmap_0803C080`，已注释）→ 淡出 →
`EndMuralBackground()` → GOTO OPENINGSEQ，等于软重置一次开场。

## 6. 辅助 API

| 函数 | 说明 |
| --- | --- |
| `GetFurthestSaveChapter()` | 扫 `SAVE_GAME0..SAVE_GAME2`，按 `index_gaiden` 取「进度最靠后」的章节号，返回 0 表示没有存档 |
| `EndIfNotGameController()` | `proc_mark != PROC_MARK_GAMECTRL` 的 proc 全部结束 |
| `CleanupGame()` | 清调色板、用 `Proc_ForAll(EndIfNotGameController)` 砍掉除主状态机以外的一切、恢复主循环；演示/场景切换用 |
| `RestartGameAndChapter()` | 砍掉旧 GameController，重起一个并 `Proc_Goto(CHAPTER)` |
| `RestartGameAndLoadSuspend()` | 同上，但进 LOADSUSPEND |
| `ForceEnableSounds()` | 清掉 BGM/SE 静音配置（每个大环节入口都会调） |
| `func_fe6_08013A64()` | 把整份 `config_*` 重置成默认值（演示场景用） |

## 7. `ProcScr_Unused_GameController_085C4A1C`

 的小脚本（`GC_InitFastStartCheck` + `GC_FastStartCheck`）是快进检查的早期版本，
现在没人引用，保留只为对齐符号。

## 8. 阅读 / 修改这段代码时的注意点

1. **跳转是「写状态 + 等子 proc 结束」两步**：`GC_PostXxx()` 里的 `Proc_Goto()` 只改 pc，
   真正的等待发生在子 proc 的锁上（`StartSaveMenu`、`StartChapter`、`OPANIM`）。
   想插新环节，照抄「`PROC_START_CHILD_LOCKING` 或 `SpawnProcLocking` + 归位 `PROC_GOTO`」。
2. **`next_action` 只在一个标签里有意义**：同一个数值在不同标签下含义完全不同，加新分支时
   先把 `GC_PostMainMenu()` 那张表看全。
3. **章节的返回点只有 POSTCHAPTER / POSTTRIAL**：`StartChapter()` 之后脚本停在原地，
   章节怎么结束由事件/菜单决定，不由本文件决定。
4. 新增环节时记得同步 `ForceEnableSounds()`（否则继承上一段设置的静音状态）。

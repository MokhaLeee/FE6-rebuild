# GameController：游戏主状态机

> 面向「要改这个模块的人」。读完应该能回答：游戏现在在哪个环节、下一步会去哪、
> 想加一个环节要动哪几处、卡住了先查什么。

源码：`src/Common/gameflow/gamecontroller.c`、头文件 `include/gamecontroller.h`
强相关：`src/Common/gameflow/opanim.c`（序章动画）、`titlescreen.c`（标题）、
`src/Common/menu/savemenu.c`（主菜单 / 存档菜单）、`src/Common/chapter/chapter.c`（章节启动）、
`src/Common/event/event.c`（事件里的章节切换）

> 约定：本文档用**函数 / 结构 / 宏的名字**定位，不写「文件:行号」——代码一改行号就漂。

---

## 0. 一页纸

- **一个常驻 proc**（`ProcScr_GameController`，在 proc tree 3）用它自己的脚本位置表示
  「游戏现在在哪个大环节」。
- 所有子环节（序章动画、标题、主菜单、章节、结局）都是它 **spawn 出来并加锁**的子 proc；
  子 proc 结束 → 锁释放 → 脚本继续执行下一条命令。
- 环节之间的选择由 `next_action`（`GAME_ACTION_*`）+ `next_chapter` 两个字段决定；
  `next_action` 的语义**只在特定标签里有意义**（见 §4）。
- 章节本体不在本文件：`StartChapter()` 起 `ProcScr_BmMain` 并锁住本 proc，
  直到 `EndMapMain()` 才回来（见 §7）。

```
AgbMain() → StartGame() → ProcScr_GameController
                          │
   序章动画 ⇄ 标题 ⇄ 主菜单 ─┬→ 章节 → 章节后 → 下一章 …
                             ├→ 读中断存档 → 章节后 …
                             ├→ 试炼 / 教学 / 通信 / 结局
                             └→ 擦档（软重置）
```

---

## 1. 入口与运行环境

### 1.1 开机到主状态机

```
src/Common/crt0/main.c 的 AgbMain()
    gba_init_hardware()
    GameInit(&gba_init_ops)
    gba_start_game()
        SetOnVBlank(OnVBlank)
        StartGame_TestMenu() 或 StartGame()
    while (TRUE) { RunMainFunc(); SoftResetIfKeyCombo(); }
```

`GameInit` 和主函数调度位于 [game_runtime.c](../game_runtime.c)。开启 `CONFIG_TEST_MENU` 时先进入测试菜单。下文描述正常游戏入口。

`StartGame()`：

```c
SetMainFunc(OnMain);                    // 主循环切到地图主循环（每帧跑 proc 树）
SetOnVBlank(OnVBlank);

proc = SpawnProc(ProcScr_GameController, PROC_TREE_3);
proc->next_action  = GAME_ACTION_0;     // 初始：从主菜单方向开始
proc->next_chapter = 0;                 // 0 = 没有下一章
proc->demo_counter = 0;
```

- **tree 3** 是关键：`OnMain()` 里 tree 2（地图/章节/玩家阶段）只在 `GetGameLock() == 0`
  时运行，而 tree 3 永远运行。所以「游戏被菜单锁住」时，主状态机、菜单、事件、UI 照样跑。
- `AgbMain()` 里 `RunMainFunc()` 每次迭代执行一次当前回调，正常地图流程使用 `OnMain()`；`SoftResetIfKeyCombo()`
  是 A+B+START+SELECT 软复位（与本模块无直接关系）。

#### 输入采样与帧结束

地图 `OnMain()`、战斗 `InBattleMainRoutine()` 和战斗过渡 `OnMainBas()` 各自在帧首调用
`RefreshKeySt(gKeySt)`。硬件读取在 `sys/input_hw.c`，按键状态计算在 `sys/input.c`。
给定已初始化的 `KeySt`，也可直接用 `RefreshKeyStFromKeys(state, keys)` 处理一份
按下为 1 的按键掩码。每份输入只推进一次，否则连按计时也会多走一次。

三条路径在帧尾调用 `EndMainFrame()`，依次标记主循环完成、记录扫描线、等待 VBlank。
等待仍由当前回调负责，不能再在 `RunMainFunc()` 里等一次。通信错误画面有独立的
`OnVBlank_SioError()`，不提交普通游戏帧。

### 1.2 proc 命令语义（读脚本前必须知道）

| 命令 | 语义 | 备注 |
|---|---|---|
| `PROC_CALL(f)` | 调 `f(proc)`，忽略返回值，本帧继续 | 普通动作 |
| `PROC_CALL_2(f)` | 调 `f(proc)`，返回 `FALSE` 则本帧停止（pc 已前进） | 「先跑一帧再说」 |
| `PROC_REPEAT(f)` | 设 `proc_repeat_func = f` 并停住；之后每帧只跑 `f`，直到 `f` 里 `Proc_Break` | 等输入/等条件 |
| `PROC_YIELD` | `PROC_SLEEP(0)`，本帧结束 | |
| `PROC_SLEEP(n)` | 停 n 帧 | |
| `PROC_WHILE(f)` | `f(proc) == TRUE` 原地重试 | 等淡入淡出 |
| `PROC_WHILE_EXISTS(scr)` | 场景里有 `scr` 的 proc 就等 | 等相机 |
| `PROC_START_CHILD(scr)` | 起子 proc，父子各跑各的 | |
| `PROC_START_CHILD_LOCKING(scr)` | 起子 proc 并给父 proc 加锁，子 proc 结束才解锁 | **同步等待** |
| `PROC_LABEL(n)` / `PROC_GOTO(n)` | 标签 / 跳转 | 运行期 label 是 nop |
| `PROC_MARK(n)` | 打 mark，供 `*Marked` 批量操作 | `PROC_MARK_GAMECTRL = 11` |
| `PROC_ONEND(f)` | proc 结束时调用 f | |
| `PROC_19` | 空命令占位 | 原 ROM 残留 |

锁的两种来源：`gBmSt.lock`（`LockGame()`，菜单用）与 proc 引用计数
（`SpawnProcLocking()`，给父 proc 的 `proc_lock_cnt++`）。两者都表现为「这个 proc 本帧没跑」。

### 1.3 本模块依赖的全局

| 全局 | 相关性 |
|---|---|
| `gPlaySt` | `chapter`、`faction`、`flags`（`PLAY_FLAG_COMPLETE`/`PLAY_FLAG_TUTORIAL`/`PLAY_FLAG_HARD`）、`config_*` 玩家设置、`x_cursor/y_cursor`、`ending_id` |
| `gBmSt` | `lock`（游戏锁计数）、`camera/cursor`（章节起始位置） |
| `gKeySt` | `held`（SRAM 重置键位、START 快进）、`pressed` |
| `gActiveUnit` / `gAction` | 章节内由玩家阶段维护；本文件只在章节启动/恢复时间接影响 |

---

## 2. `struct GameController`

| 字段 | 谁写 | 谁读 | 含义 / 生命周期 |
|---|---|---|---|
| `next_action` | 各子环节（标题、菜单、事件、章节） | 本文件的 `GC_Post*` 分派函数 | 下一个环节，语义随标签变化（§4） |
| `next_chapter` | `SetNextChapter()`（事件、章节切换） | `GC_InitNextChapter()` | 下一章章号；0 表示「没有下一章」 |
| `demo_counter` | `GC_InitDemo()`（SCENEDEMO 入口） | `GC_PostIntro` | 演示分支轮换计数器，`& 1` 选 CLASSDEMO / SCENEDEMO |
| `previous_demo_class_set` | 无人写 | 无人读 | 反编译遗留字段（见 §12） |
| `clock` | `GC_InitFastStartCheck()` | `GC_FastStartCheck()` | 开机按住 START 的快进倒计时（初始 20 帧） |

`GetGameController()` 用 `FindProc(ProcScr_GameController)` 取回；`SetNextGameAction()`
等 API 内部都走它。**本 proc 必须常驻唯一**（`StartGame` 与 `Restart*` 都会先
`Proc_EndEach(ProcScr_GameController)` 再重建）。

---

## 3. 脚本逐条与标签

标签定义在 `include/gamecontroller.h`，值见下表；脚本头部（`PROC_MARK` 之前/之后的两条
`PROC_19`）是原 ROM 占位。

| 标签 | 值 | 语义 |
|---|---|---|
| `L_GAMECTRL_OPENINGSEQ` | 0 | 序章动画（内含标题的「从动画里长出来」） |
| `L_GAMECTRL_CLASSDEMO` | 1 | 吸引模式：职业演示 |
| `L_GAMECTRL_SCENEDEMO` | 2 | 吸引模式：剧情演示 |
| `L_GAMECTRL_TITLE` | 3 | 标题画面 |
| `L_GAMECTRL_MAINMENU` | 4 | 主菜单（存档菜单本体） |
| `L_GAMECTRL_CHAPTER` | 5 | 章节（含章前世界地图事件） |
| `L_GAMECTRL_LOADSUSPEND` | 6 | 读中断存档 |
| `L_GAMECTRL_POSTCHAPTER` | 7 | 章节后（存档菜单 + 切下一章） |
| `L_GAMECTRL_POSTTRIAL` | 8 | 试炼后（试炼结算，不进存档菜单） |
| `L_GAMECTRL_TUTORIAL` | 9 | 教学关 |
| `L_GAMECTRL_LINK` | 10 | 通信斗技场（本移植为空） |
| `L_GAMECTRL_TRIAL` | 11 | 试炼开场 |
| `L_GAMECTRL_PREENDING` | 12 | 结局前（写通关存档） |
| `L_GAMECTRL_ENDING` | 13 | 结局演出 |
| `L_GAMECTRL_SRAMRESET` | 14 | 擦档 / 软重置 |

脚本全文（注释为行为说明）：

```
PROC_19                                  // 占位
PROC_MARK(PROC_MARK_GAMECTRL)            // mark = 11
PROC_19

PROC_CALL(GC_CheckSramResetKeyCombo)     // held == SELECT|RIGHT|L → Goto(SRAMRESET)
PROC_CALL(GC_InitFastStartCheck)         // clock = 20
PROC_REPEAT(GC_FastStartCheck)           // 按住 START 满 20 帧 → Goto(MAINMENU)；松手 → Break

L_GAMECTRL_OPENINGSEQ
  PROC_CALL(ForceEnableSounds)
  PROC_START_CHILD_LOCKING(ProcScr_OpAnim)   // 序章动画（内部含标题）
  PROC_CALL(GC_PostIntro)
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_TITLE)

L_GAMECTRL_CLASSDEMO
  PROC_CALL(GC_PostDemo)
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_OPENINGSEQ)

L_GAMECTRL_SCENEDEMO
  PROC_CALL(GC_InitDemo)                     // demo_counter++
  // PROC_CALL_ARG(StartDemoSceneEvent, 0)   // 已注释：真正的演示事件
  // PROC_YIELD
  // PROC_CALL(CleanupGame)
  PROC_CALL(GC_PostDemo)
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_OPENINGSEQ)

L_GAMECTRL_TITLE
  PROC_CALL(ForceEnableSounds)
  PROC_START_CHILD_LOCKING(ProcScr_TitleScreenHandler)
  PROC_CALL(GC_PostIntro)
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_OPENINGSEQ)

L_GAMECTRL_MAINMENU
  PROC_CALL(ForceEnableSounds)
  PROC_CALL(StartMainMenu)
  PROC_YIELD
  PROC_CALL(GC_PostMainMenu)
  PROC_YIELD
  // fallthrough

L_GAMECTRL_CHAPTER
  PROC_CALL(GC_CheckForGameEnded)            // PLAY_FLAG_COMPLETE → ENDING
  PROC_START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)
  PROC_CALL(GC_DarkenScreen)
  PROC_YIELD
  PROC_CALL(StartChapter)                    // 起 BmMain，锁住本 proc
  // fallthrough

L_GAMECTRL_POSTCHAPTER
  PROC_YIELD
  PROC_CALL(GC_PostChapter)
  PROC_YIELD
  PROC_CALL(GC_InitNextChapter)
  PROC_CALL(StartSaveMenu)
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_CHAPTER)

L_GAMECTRL_LOADSUSPEND
  PROC_CALL(GC_DarkenScreen)
  PROC_YIELD
  PROC_CALL(ResumeChapterFromSuspend)
  PROC_CALL(GC_PostLoadSuspend)
  PROC_GOTO(L_GAMECTRL_POSTCHAPTER)

L_GAMECTRL_TRIAL
  PROC_CALL(GC_InitTrialChapter)
  PROC_CALL(StartChapter)
  // fallthrough

L_GAMECTRL_POSTTRIAL
  PROC_YIELD
  PROC_CALL(GC_PostChapter)
  PROC_YIELD
  PROC_CALL(GC_ClearSuspend)
  PROC_CALL(NewPlayRankTrail)
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_TITLE)

L_GAMECTRL_TUTORIAL
  PROC_CALL(GC_InitTutorial)
  PROC_START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)
  PROC_CALL(StartChapter)
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_MAINMENU)

L_GAMECTRL_LINK
  // PROC_CALL(StartLinkArenaMainMenu)      // 已注释
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_MAINMENU)

L_GAMECTRL_PREENDING
  PROC_CALL(GC_SaveDataPostChapter)          // 写通关存档，next_action = 2
  PROC_CALL(StartSaveMenu)
  PROC_YIELD
  // fallthrough

L_GAMECTRL_ENDING
  PROC_CALL(StartGameEndingScene)
  PROC_YIELD
  PROC_GOTO(L_GAMECTRL_TITLE)

L_GAMECTRL_SRAMRESET
  PROC_CALL(GC_InitSramResetScreen)
  PROC_CALL(StartMidFadeFromBlack)
  PROC_REPEAT(WhileFadeExists)
  // PROC_CALL(StartEvent_SioXmap_0803C080)  // 已注释：原版擦档事件
  PROC_YIELD
  PROC_CALL(StartMidFadeToBlack)
  PROC_REPEAT(WhileFadeExists)
  PROC_CALL(EndMuralBackground)
  PROC_GOTO(L_GAMECTRL_OPENINGSEQ)

  PROC_END
```

> 注意：`L_GAMECTRL_SRAMRESET` 之后还能执行到 `PROC_END`，因为中间都是 `PROC_GOTO`，
> 正常路径不会落到这里；`PROC_END` 是给「脚本跑飞」兜底的。

---

## 4. `next_action`（`GAME_ACTION_*`）

### 4.1 为什么不能把它当「枚举」

`include/gamecontroller.h` 里它是匿名 enum `GAME_ACTION_0..GAME_ACTION_8`，文件里的注释写着
「含义取决于状态机当前所处的位置」。真实语义由五个分派函数各自解释：

| 分派函数 | 所在标签 | 值 → 去向 |
|---|---|---|
| `GC_PostIntro` | OPENINGSEQ / TITLE | 0 → MAINMENU；1 → 演示（`demo_counter & 1` 偶=CLASSDEMO，奇=SCENEDEMO）；2 → TITLE |
| `GC_PostDemo` | CLASSDEMO / SCENEDEMO | 0 → TITLE；1 → OPENINGSEQ |
| `GC_PostMainMenu` | MAINMENU | 0/1/2 → CHAPTER（对应三个存档位）；3 → LOADSUSPEND；4 → TITLE；5 → LINK；6 → TRIAL；8 → TUTORIAL；7 → 无 case（函数直接返回，脚本 fallthrough 进 CHAPTER） |
| `GC_PostChapter` | POSTCHAPTER / POSTTRIAL | 0 → TITLE；2 → PREENDING；1 → 什么都不做（继续 POSTCHAPTER 的存档流程） |
| `GC_PostLoadSuspend` | LOADSUSPEND | 不看 `next_action`，看 `PLAY_FLAG_COMPLETE`：已完成 → POSTTRIAL，否则 → POSTCHAPTER |

### 4.2 全仓库设置点

| 设置点 | 值 | 时机 |
|---|---|---|
| `titlescreen.c` 的 `Title_Idle` | 1 | 标题停留 `gTitleDuration` 帧没按键（吸引演示） |
| `titlescreen.c` 的 `Title_Idle` | 0 | 标题按 A/START |
| `opanim.c` 的 `OpAnimfxTerminator_Loop` | 2 | 序章动画中按 A/B/START（跳过） |
| `savemenu.c` 的 `SaveMenu_Finish` | 5 / 8 / 7 | 主菜单「追加」子菜单的三个指定选项（`sel_index` 2 / 4 / 8） |
| 同上 | 3 | 选「继续中断存档」 |
| 同上 | `0 + slot` | 选「继续游戏」的第 slot 个存档（slot = 0..2） |
| 同上 | 0 | 「新游戏」 |
| 同上 | 4 | 存档菜单里选「回主菜单」 |
| `chapter.c` 的 `GC_SaveDataPostChapter` | 2 | 终章通关（写通关记录） |
| `event.c` 的 `EvtCmd_NextChapter` | 1 | 事件脚本切下一章 |
| `event.c` 的 `EvtCmd_EndGame` | 2 | 事件脚本结束游戏 |
| `eventfunctions.c` 的 `DemoScene_StartMonologue` | 1 | 演示场景开始 |
| `eventfunctions.c` 的 `DemoSceneIntro_Init` | 0 | 演示场景被按键打断 |
| `menu/suspend_ui.c` 的 `PostGameOverHandler` | 0 | 全灭后回主菜单 |

### 4.3 新增/修改 `next_action` 的注意点

1. 只有当你想让**某个标签**换去向时才加分支；同一个数值在别的标签下不要复用。
2. `GC_Post*` 里的 `Proc_Goto` 只是改 pc：**真正的等待发生在子 proc 的锁上**。所以顺序是
   「起子 proc（加锁）→ 子 proc 结束 → 下一帧 `GC_Post*` 读 `next_action` → 跳转」。
3. 若在 `next_action` 还没写入时子 proc 就结束了，`GC_Post*` 会看到旧值——所以设置点必须
   在子 proc 结束**之前**执行（标题/菜单/事件都满足）。
4. 值域只用 0..8；新值要同步在 `include/gamecontroller.h` 的匿名 enum 里追加，并确认没有
   别的读该值的地方。

---

## 5. 各状态详解

统一的读法：**进入时世界状态 → 逐步动作（含锁） → 退出条件 / 去向 → 副作用与边界**。

### 5.1 OPENINGSEQ（序章动画）

- 进入：开机（除非 SRAM 键位或 START 快进）、以及每次从 CHAPTER/MAINMENU/TITLE 回到这里。
- 动作：
  1. `ForceEnableSounds()` 清 `config_bgm_disable` / `config_se_disable`（避免继承存档设置）；
  2. `PROC_START_CHILD_LOCKING(ProcScr_OpAnim)`：序章动画脚本（`opanim.c`）。
- `ProcScr_OpAnim` 内部顺序：`OpAnim_Init` → 起可跳过的 `ProcScr_OpAnimfxTerminator`
  → 锁定跑 `ProcScr_OpAnim6` → 收掉 terminator → 锁定跑 `ProcScr_TitleScreenFromOp`
  （在动画背景上淡入标题并进入 `Title_Idle`）。
- `ProcScr_OpAnim6` 在 `gamedata/scenes/opanim6_data.s`，脚本顺序是：
  `OpAnim6_StartBGM` → `OpAnim6_PutThunderStormGfx` → 30 帧 → `REPEAT(OpAnim6_StartThunderStorm)`
  （每帧检查是否该结束）→ 6 帧 → `OpAnim6_PutIdunnGfx` → 1 帧 → `func_fe6_0809AD3C`
  （关混合）→ 0 帧 → `func_fe6_0809AD64`（关显示）→ 30 帧 → END。
  它带 `PROC_MARK_OPANIM(9)`，所以跳过时 `Proc_EndEachMarked(PROC_MARK_OPANIM)` 能一次砍掉。
- `ProcScr_TitleScreenFromOp` 在 `gamedata/scenes/opanim6.s`：标题在动画背景上淡入，
  进入 `Title_Idle` 后由按键/超时结束。
- 关键设计：**标题画面是在序章动画脚本内部长出来的**，所以本状态返回要等标题 proc 结束
  （玩家按键或 `Title_Idle` 超时）。
- 跳过机制：terminator 检测 A/B/START → `SetNextGameAction(GAME_ACTION_2)`、
  `bool_opanim_03005284 = true`、`Proc_EndEachMarked(PROC_MARK_OPANIM)`、重置显示、
  淡出 BGM。`Title_EndIfOpAnimSkipped()`（在标题 proc 开头）看到标志就 `Proc_End` 自己；
  `GC_PostIntro` 看到 `GAME_ACTION_2` 跳 TITLE。
- 退出：`GC_PostIntro` 按 `next_action` 跳转，脚本再 `PROC_GOTO(TITLE)`。
  **注意是先去 TITLE 再回 OPENINGSEQ**：所以「从主菜单回标题」会重新跑序章动画。
- 边界：`PROC_YIELD` 在 `GC_PostIntro` 之后，保证菜单/标题的收尾绘制先落显存。

### 5.2 CLASSDEMO / SCENEDEMO（吸引模式）

- 进入：标题超时（`Title_Idle` 设 `GAME_ACTION_1`）→ `GC_PostIntro` 按 `demo_counter & 1`
  分派到这两个标签。
- 现状：两条都基本是空壳。
  - CLASSDEMO 直接 `GC_PostDemo`；
  - SCENEDEMO 先 `GC_InitDemo()`（`demo_counter++`，决定下次走哪个分支），
    真正的演示事件 `StartDemoSceneEvent` 与 `CleanupGame` **被注释掉**。
- 退出：`GC_PostDemo` 按 `next_action` 回 TITLE 或 OPENINGSEQ，随后脚本
  `PROC_GOTO(OPENINGSEQ)`，形成「序章 ↔ 标题 ↔ 演示」循环。
- 遗留下来的符号：`GC_StartClassDemo()` 只有声明没有定义；`previous_demo_class_set`
  无人使用。原版这里应该是「按存档进度选一组职业做演示」。

### 5.3 TITLE（标题）

- 动作：`ForceEnableSounds()` → `PROC_START_CHILD_LOCKING(ProcScr_TitleScreenHandler)`
  （`opanim.c`；内部再锁定 `ProcScr_TitleScreen`）→ 等标题 proc 结束。
- 标题 proc 的退出由 `Title_Idle` 决定：按键 → `GAME_ACTION_0`；计时到 `gTitleDuration`
  → `GAME_ACTION_1`。
- 退出：`GC_PostIntro` → `PROC_YIELD` → `PROC_GOTO(OPENINGSEQ)`。
- 边界：如果是从序章动画跳过来的（`GAME_ACTION_2`），标题 proc 已被
  `Title_EndIfOpAnimSkipped` 结束，`GC_PostIntro` 直接跳 TITLE（不再跑标题本体的演出）。

### 5.4 MAINMENU（主菜单 / 存档菜单）

- 动作：`StartMainMenu()` = `SpawnProcLocking(ProcScr_SaveMenu, parent)`，菜单用
  `SAVEMENU_ACTION_MAIN_MENU` 模式；锁住 GameController 直到菜单退出。
- 菜单退出前 `SaveMenu_Finish()` 把选择写进 `SetNextGameAction()`（见 §4.2），所以
  回到脚本时 `next_action` 已就绪。
- 退出：`GC_PostMainMenu()` 分派，两个 `PROC_YIELD` 各让一帧，然后 fallthrough 进 CHAPTER。
- 边界：主菜单也能进「读中断存档」「通信」「试炼」「教学」「回标题」——都通过 `next_action`。
- 失败态：值 7 没有 case，会顺着 fallthrough 进 CHAPTER（一般不会出现）。

### 5.5 CHAPTER（章节）

- 进入前检查：`GC_CheckForGameEnded()`：若 `gPlaySt.flags & PLAY_FLAG_COMPLETE`，
  直接 `Proc_Goto(ENDING)`，不再开章节。
- 章前世界地图：`PROC_START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)`：
  该 proc 是 `SLEEP(1) → StartWmEvent() → PROC_WHILE(IsEventRunning)`；
  `StartWmEvent` 取 `gpChapterAssets[chapterinfo->asset_event_info_wm]` 的事件脚本。
  没有该资产的章节会直接返回。
- 黑幕：`GC_DarkenScreen()` = `SetBlendDarken(0x10)` + 全屏混合目标 + backdrop，
  随后 `PROC_YIELD` 让黑幕生效。
- 章节本体：`StartChapter()`（`chapter.c`）：
  1. `InitBgs`、`ResetBmSt()`（保留 `gBmSt.lock`）、清章标志、`InitTraps`；
  2. `gPlaySt.faction = FACTION_GREEN`、`turn = 0`，读 `vision` / `weather`；
  3. `InitMapForChapter()` → `InitMapTraps()` → `CreateInitialRedUnits()`；
  4. `StartMapMain(parent)`：`SpawnProc(ProcScr_BmMain, PROC_TREE_2)` 并给 parent
     （= 本 GameController proc）加锁 → **脚本停在这里，直到整个章节结束**；
     `StartBmVSync()` + `ProcScr_MapTask` 也在这时启动；
  5. 压黑 + backdrop；
- 章节结束：事件脚本命令置 `EVENT_FLAG_ENDMAPMAIN`，事件 proc 收尾时
  `Event_MaybeEndMapMain()` 调 `EndMapMain()`（`chapter.c`）：解除 parent 锁、结束 BmMain、
  砍掉 `PROC_MARK_1` 下的地图层 proc。
- 回到脚本后 fallthrough 到 POSTCHAPTER。

### 5.6 POSTCHAPTER（章节后）

- `PROC_YIELD`（战场收尾一帧）→ `GC_PostChapter()`（0→TITLE，2→PREENDING，1→继续）→
  `PROC_YIELD` → `GC_InitNextChapter()`：
  `RegisterChapterStats(&gPlaySt)` → `gPlaySt.chapter = next_chapter` →
  `CleanupUnitsBeforeChapter()`。
- `StartSaveMenu()`：`SAVEMENU_ACTION_SAVE_SCREEN`，锁住 proc；存档里记的是**新章号**
  （因为先切章再存档）。
- `PROC_YIELD` → `PROC_GOTO(CHAPTER)`：直接开下一章，中间不再经过标题/主菜单。
- 边界：`next_chapter == 0` 时也会这么走（`HasNextChapter()` 只是给别人判断用）；
  实际由事件/菜单保证值正确。

### 5.7 LOADSUSPEND（读中断存档）

- `GC_DarkenScreen()` → `ResumeChapterFromSuspend()`（`chapter.c`）：
  重建 BGs/战场、`ResetBmSt()`、光标回 `gPlaySt.x_cursor/y_cursor`、
  `InitMapForChapter`、`gBmSt.just_resumed = TRUE`、`StartMapMain(parent)`（同样锁住本 proc），
  然后按 `gAction.suspend_point` 选
  `ResumeMapMainDuringAction/Phase/Berserk/Arena/PhaseChange` 把 BmMain 定位到检查点；
- `GC_PostLoadSuspend()`：`PLAY_FLAG_COMPLETE` 已置 → POSTTRIAL，否则 POSTCHAPTER。
- 注意：`just_resumed` 会让玩家阶段跳过「写中断点」等动作（见 `playerphase.md`）。

### 5.8 TRIAL / POSTTRIAL（试炼 / 追加地图）

- `GC_InitTrialChapter()`：`ClearPidStats()`、`ClearDynSkillStats()`、
  `CleanupUnitsBeforeChapter()`（试炼不继承本篇统计）。
- `StartChapter()`（fallthrough 进 POSTTRIAL）。
- 跑完章节：`GC_PostChapter()`（试炼一般 `next_action` 不是 0/2，所以继续）→
  `GC_ClearSuspend()`（`InvalidateSuspendSave(SAVE_SUSPEND)`）→ `NewPlayRankTrail()`
  （`playrank.c` 里当前是空函数）→ `PROC_GOTO(TITLE)`。
- 与 POSTCHAPTER 的差异：**不走存档菜单**（试炼成绩不存盘）。
- 边界：`POSTTRIAL` 也会被 `GC_PostLoadSuspend` 在「已完成通关 + 读档」时进入，
  这时前面的 `StartChapter` 不执行，直接走后面的清理。

### 5.9 TUTORIAL（教学关）

- `GC_InitTutorial()`：`InitPlayConfig(FALSE)`、`gPlaySt.flags |= PLAY_FLAG_TUTORIAL`、
  `ResetPermanentFlags()`、`ResetChapterFlags()`、`InitUnits()`、
  `gPlaySt.chapter = CHAPTER_TUTORIAL`。
- 世界地图事件 → `StartChapter()` 跑教学章 → `PROC_GOTO(MAINMENU)`。
- 注意：教学章的行为在别处（`eventfunctions.c` 的 `Tutorial_*`、事件列表的
  `EventListScr_Tutorial_ActionSelect`、`playerphase.c` 的教程钩子），本文件只负责建立状态。

### 5.10 LINK（通信斗技场）

- 本移植为空：`StartLinkArenaMainMenu()` 被注释，脚本只 `PROC_YIELD` 后回 MAINMENU。
- 若要接上，入口是 `include/` 里的 sio/arena 相关模块，并需要把返回值写成
  `next_action`（原版用 `GAME_ACTION_5`）。

### 5.11 PREENDING / ENDING（通关）

- `GC_SaveDataPostChapter()`（`chapter.c`）：`SetNextGameAction(GAME_ACTION_2)`、
  `gPlaySt.ending_id = GetEndingId()`、`RegisterChapterStats`、
  `WriteCompletedPlaythroughSaveData()`。
- `StartSaveMenu()` 让玩家存档 → `StartGameEndingScene()`（结局演出）→ 回 TITLE。
- 边界：结局用的是通关存档 + 结局 id，结局内容由 `ending/` 模块按 id 播放。

### 5.12 SRAMRESET（擦档 / 软重置）

- 进入条件：脚本头 `GC_CheckSramResetKeyCombo()` 里
  `gKeySt->held == (SELECT | DPAD_RIGHT | L)` —— **精确相等**，多按一个键就不触发。
- `GC_InitSramResetScreen()`：`InitBgs(NULL)`、`ApplySystemGraphics()`、
  把 `config_talk_speed` 设为普通、`StartMuralBackground(PROC_TREE_3, NULL, -1)`（壁画）。
- 之后：淡入 →（原版这里 `StartEvent_SioXmap_0803C080` 走擦档事件，已注释）→ 淡出 →
  `EndMuralBackground()` → `PROC_GOTO(OPENINGSEQ)`。
- 注意：真正的「擦档」在本移植里没有事件，只有重置演出；如果需要恢复擦档功能，
  要补上那个事件脚本。

---

## 6. 章节子流程（`ProcScr_BmMain` 概览）

本模块把整个章节交给 `bm.c` 的 `ProcScr_BmMain`。改章节相关行为时这张表能省时间：

| BmMain 标签/命令 | 作用 |
|---|---|
| `L_BMMAIN_INIT` | [标题卡 → 可选开章事件 → 按需准备并恢复地图 → 可选出击后事件](event-prep.md)，均在第一次切阵营之前 |
| `L_BMMAIN_CHANGEPHASE` | `PROC_CALL_2(BmMain_ChangePhase)`：切阵营（蓝→红→绿→蓝）、回合数 +1、`DoTurnSupportExp`，并有 `CheckAvailableTurnEvent`/`StartAvailableTurnEvents` |
| `L_BMMAIN_STARTPHASE` | 阶段光标、`ProcScr_PhaseIntro`、状态治疗/中毒/地形 heal 的展示、`BMapMain_PrePhaseHook` |
| `L_BMMAIN_DURINGPHASE` | `PROC_REPEAT(BmMain_StartPhase)`：蓝方起 `ProcScr_PlayerPhase`，红/绿起 `ProcScr_AiPhase`（都 `Proc_StartBlocking`） |
| `L_BMMAIN_2/4/6/8/5` | 读档/竞技场等恢复路径，用 `ResumeMapMainDuring*` 定位 |
| 阶段后 | `ProcScr_AiPhase_Berserk`、`BmMain_UpdateTraps`（绿方时）、再切阵营 |

对 GameController 的契约只有两条：
1. `StartChapter`/`ResumeChapterFromSuspend` 会 `parent->proc_lock_cnt++`，`EndMapMain` 会减一；
2. 章节结束的唯一信号是 `EndMapMain()`（由事件或测试代码调用），不是 BmMain 自己。

---

## 7. 辅助 API

| 函数 | 用途 | 调用者 / 约束 |
|---|---|---|
| `GetFurthestSaveChapter()` | 扫 `SAVE_GAME0..SAVE_GAME2`，按 `index_gaiden` 取进度最靠后的章号，返回 0 表示没有存档 | 标题/主菜单相关逻辑用；会读盘 |
| `EndProcIfNotGameController()` | 结束 `proc_mark != PROC_MARK_GAMECTRL` 的 proc | `CleanupGame` 的回调 |
| `CleanupGame()` | 清调色板 + 砍掉除主状态机外的所有 proc + `SetMainFunc(OnMain)` | 演示/场景切换用（当前被注释掉的路径会用到） |
| `RestartGameAndChapter()` | 砍旧 GC、重建、`Goto(CHAPTER)` | 章节重开（例如全灭/重试流程） |
| `RestartGameAndLoadSuspend()` | 同上，`Goto(LOADSUSPEND)` | 读中断存档失败重试等 |
| `ForceEnableSounds()` | 清 BGM/SE 静音配置 | 每个大环节入口都调 |
| `func_fe6_08013A64()` | 把 `config_*` 重置成默认（战斗动画 ON、文字速度普通、走路速度 0、静音 SE、窗口蓝、独立调色板 0） | 演示场景用 |
| `GC_InitFastStartCheck` / `GC_FastStartCheck` | 开机快进：clock 初始 20，按住 START 每帧 -1，<0 跳 MAINMENU；松手 Break | 脚本头 |
| `GC_CheckSramResetKeyCombo` | 精确键位进 SRAMRESET | 脚本头 |
| `GC_InitSramResetScreen` | 初始化系统图形 + 壁画 | SRAMRESET |
| `GC_DarkenScreen` | 压暗 + backdrop | CHAPTER / LOADSUSPEND |
| `GC_InitTutorial` / `GC_InitTrialChapter` / `GC_InitNextChapter` / `GC_ClearSuspend` / `GC_InitDemo` | 见 §5 | |
| `GC_CheckForGameEnded` / `GC_PostLoadSuspend` | 通关判定 / 读档后去向 | |
| `SetNextGameAction` / `SetNextChapter` / `HasNextChapter` / `GetGameController` | 外部写状态 | 见 §4.2 |
| `GC_SaveDataPostChapter` | 写通关存档（定义在 `chapter.c`，声明在 `chapter.h`） | PREENDING |

---

## 8. 扩展指南

### 8.1 新增一个「大环节」

1. 在 `include/gamecontroller.h` 的标签 enum 末尾加 `L_GAMECTRL_XXX`（值自动递增，注意
   别人是否硬编码了标签数值；本仓库里 `Proc_Goto(proc, 数字)` 只出现在脚本自身）。
2. 在 `ProcScr_GameController` 里加一段：
   ```
   L_GAMECTRL_XXX
     PROC_CALL(ForceEnableSounds)          // 继承静音状态会很难查
     PROC_CALL(你的一次性初始化)
     PROC_START_CHILD_LOCKING(你的子 proc) // 或 SpawnProcLocking 自己起
     PROC_CALL(你的分派)                    // 读 next_action / next_chapter
     PROC_YIELD
     PROC_GOTO(下一站)
   ```
3. 在某个 `GC_Post*` 里加 case 跳过来；或在别处 `SetNextGameAction()` 后让主循环回到
   对应标签。
4. 子 proc 结束时必须让父 proc 解锁（用 `*_LOCKING` / `SpawnProcLocking` 自动完成，
   不要手动 `proc_lock_cnt--`）。
5. 环节退出前把 `next_action` 写好；否则分派函数会读旧值。

### 8.2 让章节结束后去新地方

- 章节结束回到 `L_GAMECTRL_POSTCHAPTER`，先看 `GC_PostChapter`：
  加 case 即可（例如 `GAME_ACTION_新值 → 新标签`）。
- 如果不想进存档菜单，照 `POSTTRIAL` 的样子写一段独立流程，而不是在 `POSTCHAPTER` 里加判断。

### 8.3 改章节启动

- 章前事件：`ProcScr_WorldMapIntroEvent`；想换/加一段演出，起一个新的 locking 子 proc 即可。
- 章节数据初始化：`StartChapter` 里按顺序做 BGs/地图/单位；注意它会 `ResetBmSt()`
  （保留 `lock`），在它之前写的 `gBmSt` 字段会被清掉。
- 章节结束：不要在 `StartChapter` 之后假设能拿到控制权；控制权要等 `EndMapMain()`。

---

## 9. 排错手册

| 症状 | 优先检查 |
|---|---|
| 开机卡在黑屏/标题前 | `ProcScr_OpAnim` 是否被跳过逻辑提前结束；`bool_opanim_03005284` 是否为脏值；`Title_EndIfOpAnimSkipped` 是否把标题提前结束 |
| 一直困在标题 | `Title_Idle` 的 `gTitleDuration` 是否被改；`GC_PostIntro` 的 `next_action` 是否被写成 2 |
| 主菜单退出后不进章节 | `SaveMenu_Finish` 是否写了 `next_action`；`GC_PostMainMenu` 的 case 是否覆盖该值 |
| 章节结束后黑屏/停在战场 | `EndMapMain()` 是否被调；事件尾部 `Event_MaybeEndMapMain` 是否拿到 `EVENT_FLAG_ENDMAPMAIN`；parent 的锁是否被别处多加了 |
| 章节后存档里章号不对 | `GC_InitNextChapter` 与 `StartSaveMenu` 的先后（必须先切章再开菜单） |
| 读中断存档回来位置不对 | `ResumeChapterFromSuspend` 的 `suspend_point` 分支；`gPlaySt.x_cursor/y_cursor` |
| 擦档键位没反应 | `GC_CheckSramResetKeyCombo` 是**精确相等**，SELECT+R+L 之外不能多按 |
| 通关后回到标题又进章节 | `PLAY_FLAG_COMPLETE` 是否被清；`GC_CheckForGameEnded` 是否在章节入口被判 |
| 菜单能开但游戏还在跑 | 菜单是否用了 `StartMenu`（会 `LockGame`），而不是直接 `SpawnProc` |

调试建议：在 `GC_Post*` 与各标签入口用 `dprintf` 打印 `next_action`/`next_chapter`/
`gPlaySt.flags`；本仓库的 `CONFIG_TEST_MENU` 构建会从 `StartGame_TestMenu` 进测试菜单，
不影响本文件逻辑。

---

## 10. 与 FE8U 的对应关系（改代码时可参考 `~/fireemblem8u/src/gamecontrol.c`）

| FE6 | FE8U | 差异要点 |
|---|---|---|
| `L_GAMECTRL_OPENINGSEQ` | `LGAMECTRL_GAME_INTRO_UI(0)` + `OP_ANIM(1)` | FE8U 多一个「预序章 UI」（`ProcScr_GameEarlyStartUI`） |
| CLASSDEMO / SCENEDEMO | `CLASS_REEL(2)` + 未命名 `3` | FE8U 真跑 `StartClassReel(GetTitleClassReelSet())`，按存档进度选职业组 |
| TITLE | `TITLE_DIRECT(4)` + `24`/`25` + `POST_TITLE_IDLE(26)` | FE8U 有三种标题入口（带音乐 / flag true / flag false） |
| MAINMENU | `EXEC_SAVEMENU(5)` + `SwitchPostSaveMenu` | 分派函数名不同，机制相同 |
| CHAPTER | `EXEC_BM(7)` + `EXEC_BM_EXT(6)` + `8` | FE8U 有 `GmDataInit`、`RememberChapterId/RestoreChapterId`、`WorldMapWrapper`、`StartBattleMap` |
| POSTCHAPTER | `POST_NORMAL_CHAPTER(9)` + `19` | FE8U 的 `GameControl_ChapterSwitch` 还做 RN 状态保存、排名计算、清单位 |
| LOADSUSPEND | `8`（`StartResumedGame`） | |
| TRIAL/POSTTRIAL | `POST_EXTRA_MAP(10)`/`14` + `GameCtrlStartExtraMap` | FE8U 是「追加地图（`chapterIndex=0x7F`）」，没有 playrank |
| TUTORIAL | 无独立标签（`sub_8009C5C` + `GAME_ACTION_5`） | |
| LINK | `12`（`StartLinkArenaMainMenu`） | FE8U 实现完整 |
| PREENDING/ENDING | `16` + `EXEC_ENDING_SCENE(17)` | FE8U 多 `StartFinScreen` + `_SetGameEndFlag` + 30 帧 |
| SRAMRESET | `ERASE_SAVE(18)` | FE8U 真跑 `CallEraseSaveEvent` |
| `GAME_ACTION_0..8` | `GAME_ACTION_*` 命名 enum（`include/types.h`） | 编号语义不同：FE6 3=读中断、4=回标题；FE8U 3=通关过、4=读中断 |

---

## 11. 已知缺口 / 遗留符号

| 项 | 现状 | 影响 |
|---|---|---|
| `GC_StartClassDemo()` | 只有声明 | 吸引模式无职业演示 |
| `previous_demo_class_set` | 无人使用 | 同上 |
| SCENEDEMO 的演示事件 | 被注释 | 吸引模式只剩「序章↔标题」循环 |
| `StartLinkArenaMainMenu()` | 被注释 | 通信斗技场不可用 |
| SRAMRESET 的擦档事件 | 被注释 | 只有重置演出，不真擦档 |
| `ProcScr_Unused_GameController_085C4A1C` | 无人引用 | 早期快进检查版本，仅供符号对齐 |

> 改这些「被注释掉的路径」时，注意它们默认隐含了 `GAME_ACTION_*` 的写入点，恢复时要一并补。

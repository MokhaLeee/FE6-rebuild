# Event 引擎（event.c）

源码：`src/Common/event/event.c`（指令表在 `eventcmds.c`）；头文件 `include/event.h`、`include/eventscript.h`
触发层见 [eventinfo.md](eventinfo.md)，世界地图命令见
[../../worldmap/docs/worldmap.md](../../worldmap/docs/worldmap.md)。

> 约定：用函数 / 结构 / 宏的名字定位，不写「文件:行号」。

---

## 0. 一页纸

事件脚本是 `u32[]`，由**一个常驻 EventProc** 每帧解释：

```
脚本 = { 指令字, 参数…, 指令字, 参数…, …, EVT_CMD_END }
```

- 每条指令的参数个数由 `gEventCmdInfoTable[cmd].size` 决定（含指令字本身）；
- 执行一条就 `script += size`；命令可以**改 pc**（`JUMPED`）、**就地重试**（`REPEAT`）、
  **等一帧**（`YIELD`）；
- 「等某个东西」统一走 `proc->on_idle`：命令先把 `on_idle` 设成条件检查函数再 `YIELD`；
- 同一时刻只有一个 EventProc；再启动的事件进 `gEventScriptQueue[]`（容量 8）排队；
- 事件 proc 的 mark 是 `PROC_MARK_6`，启动时 `LockGame()`、结束时 `UnlockGame()`；
- 按 START 跳过时置 `EVENT_FLAG_SKIPPED`，每条命令自己决定「跳过时怎么退化」；
- 结束时依次：等头像淡出 → 恢复字体 → 取队列下一条（或结束）→ `EndMapMain`（若置了
  `EVENT_FLAG_ENDMAPMAIN`）。

---

## 1. 文件与角色

| 文件 | 角色 |
|---|---|
| `include/eventscript.h` | `EVT_CMD_*` 指令 id、`EvtXxx()` 脚本宏、`EvtListXxx()` 列表宏 |
| `include/event.h` | `EventProc`、`EventCmdInfo`、`Event_*` API、`EVENT_FLAG_*` |
| `event.c` | 解释器 + 全部 `EvtCmd_*` + 结束清理 + 世界地图/对话等命令的胶水 |
| `eventcmds.c` | 指令表 `gEventCmdInfoTable[]`：每条 `EVT_CMD_*` 的处理函数与参数个数 |
| `eventfunctions.c` | 脚本可用 `EvtFunc()` 调的角色函数（增援、开关门、教程、结局……） |
| `gameinfo/chapterinfo/events/chN.c` | 每章的 `EventScr_*` / `EventListScr_*` / `UnitInfo_*` |
| `gameinfo/chapterinfo/event_scripts/*.c` | 各章长脚本（开场/胜利/败北） |
| `src/Common/worldmap/worldmap_eventscr.c` | 世界地图开场脚本（`EventScr_Wm_ChN`） |

---

## 2. `struct EventProc`

| 字段 | 类型 | 谁写 | 谁读 | 说明 |
|---|---|---|---|---|
| `proc_script` / `proc_script_pc` | 来自 `PROC_HEADER` | 引擎 | 引擎 | proc 自己的脚本（`ProcScr_Event`） |
| `proc_repeat_func` | 来自 `PROC_HEADER` | `PROC_REPEAT` | 引擎 | 非空时每帧只调它，**脚本不前进** |
| `script_start` | `EventScr const *` | `StartEventInternal` / `EvtCmd_Jump` | `EventGotoLabel` | 标签查找的基准 |
| `script` | `EventScr const *` | VM / 命令 | VM | 当前 pc（指向「下一条要读的指令」） |
| `on_skip` | `void (*)(void)` | `EvtCmd_FuncOnSkip` | `Event_MainLoop` 跳过分支 | 跳过时先调它 |
| `on_idle` | `void (*)(EventProc *)` | 各等待命令 | `Event_MainLoop` | 每帧等待回调；非空时脚本不前进 |
| `unit_info` | `UnitInfo const *` | `EvtCmd_LoadUnits*` | `EventUnitLoadWait` | 刷部队的游标 |
| `msg_param` | `i32` | 外部（模板脚本） | `EvtCmd_TalkAuto` 等 | 模板参数：消息 |
| `background` | `i8` | 背景命令 | 背景/清场逻辑 | `-1` = 无背景；否则背景号 |
| `no_map` | `bool8` | 跳过 / 世界地图 / 淡出 | 各演出命令 | 地图层已撤掉（不再依赖地图显示） |
| `flags` | `u8` | 各命令 | 全引擎 | `EVENT_FLAG_*`，见 §5 |
| `sleep_duration` | `u16` | `EvtCmd_Sleep` / `EventClearTalkDisplayed` | 主循环 | 睡帧计数 |
| `cmd_short` / `cmd_byte` | `i16`/`u8` | 命令私有 | 同命令 | 临时槽（锁计数、高亮 id、对话框行偏移……） |
| `money_param` / `iid_param` / `pid_param` / `map_change_param` | | 模板启动器 | `EvtCmd_*` | 模板参数（§3.3） |

**不变量**：
- `script` 永远指向「下一条还没执行的指令」；
- `on_idle != NULL` 时 `Event_MainLoop` 不解释脚本；
- `script_start` 只在 `StartEventInternal` 与 `EvtCmd_Jump` 时改变；
- `flags & EVENT_FLAG_SKIPPED` 之后，大部分演出命令直接 `CONTINUE`。

---

## 3. proc、启动与队列

### 3.1 `ProcScr_Event`

```
PROC_MARK(PROC_MARK_6)             // IsEventRunning() 就靠它
PROC_ONEND(Event_OnEnd)            // UnlockGame()
PROC_CALL(Event_OnInit)            // LockGame(); on_idle = NULL
L(0)  PROC_REPEAT(Event_MainLoop)  // 跑脚本
      PROC_REPEAT(Event_WaitForFaceEnd)  // 等头像淡出
      PROC_YIELD
      PROC_CALL(Event_ResetText)   // 恢复字体/窗口框（NOAUTOCLEAR 时跳过）
      PROC_YIELD
      PROC_CALL(Event_RestartFromQueued)  // 队列非空 → Goto(0)
      PROC_CALL(Event_MaybeEndMapMain)    // ENDMAPMAIN → EndMapMain()
      PROC_END
```

- 结束流程里两个 `PROC_YIELD` 是给淡出/绘制收尾的；
- `Event_RestartFromQueued` 会清 `EVENT_FLAG_SKIPPED` 再用新脚本 `Goto(0)`，
  所以**排队的第二个事件不会继承上一个事件的跳过状态**。

### 3.2 启动 API

| API | 行为 |
|---|---|
| `StartEvent(script)` | `StartEventInternal(script, PROC_TREE_3)`；不锁调用者 |
| `StartEventLocking(script, parent)` | 以 `parent` 为父 proc；`parent` 是 proc 时用 `SpawnProcLocking`（锁住 parent），是树号（< 8）时用 `SpawnProc` |
| `StartEventInternal` | 见下 |
| `StartEventFromInfo(&info)` | 触发层入口：`SetFlag(info.flag)` + 启动（`EVENT_NOSCRIPT` 时只置旗标） |

`StartEventInternal` 的三步：

1. 已有 EventProc → **排队**：`gEventScriptQueue[gEventScriptQueueIt++] = script`，
   返回现有 proc（**不初始化、不覆盖**）；
2. 没有 → 起 `ProcScr_Event`（按 parent 决定是否锁），初始化
   `script_start/script`、`on_idle/on_skip = NULL`、`msg_param = 0`、
   `flags = EVENT_FLAG_UNITCAM`、`sleep_duration = 0`、`background = -1`、`no_map = FALSE`；
   `MapFill(gMapOther, 0)`；
3. 若脚本**第一条**是 `EvtNoSkip` / `EvtNoSkipNoTextSkip`，提前执行它
   （让「不可跳过」在第一个演出命令之前就生效），`script++` 跳过该命令。

队列是 `IWRAM_DATA EventScr const *gEventScriptQueue[8]`，索引 `gEventScriptQueueIt`。
**同帧连续 `StartEvent` 的第二条起都会排队**，不会并行播放。

### 3.3 模板脚本与 `*_param`

很多「通用事件」用参数 0 占位，由启动器填 `proc->*_param`：

| 启动器 | 脚本 | 填的参数 |
|---|---|---|
| `StartGiveItemEvent(iid)` | `EventScr_Item` | `iid_param` |
| `StartGiveItemToEvent(pid, iid)` | `EventScr_ItemTo` | `pid_param` + `iid_param` |
| `StartGiveMoneyEvent(amount)` | `EventScr_Money` | `money_param` |
| `StartMapChangeEvent(id)` | `EventScr_MapChange` | `map_change_param` |
| `StartChestItemEvent(iid, id)` | `EventScr_ItemChest` | `iid_param` + `map_change_param` |
| `StartChestMoneyEvent(amount, id)` | `EventScr_MoneyChest` | `money_param` + `map_change_param` |

对应的命令在参数为「哨兵值」时回落到 `proc->*_param`：
`EvtGiveItem(0)`、`EvtGiveItemTo(0,0)`、`EvtGiveMoney(0)`、`EvtMapChange(-1)`。

> 模板脚本不是线程安全的：**同时只能有一个模板事件在跑**（队列机制保证），
> 但要注意「先 Start 再填参数」之间不要插入别的 `StartEvent`。

---

## 4. 主循环与返回值契约

`Event_MainLoop(proc)` 每帧按顺序：

```
1. 字幕帮助（SubtitleHelpDarkener）/ IsSubtitleHelpActive / IsMapFadeActive → return
2. 按 START 且 Event_SkipAllowed() → 跳过流程（§5）→ return
3. sleep_duration != 0 → --，return
4. on_idle != NULL → 调用它，return
5. while (TRUE):
     cmd = *script++
     result = gEventCmdInfoTable[cmd].func(proc)
     JUMPED  → continue
     REPEAT  → script--（回到本条）; return
     否则      script = script - 1 + size; 若 YIELD → return
```

### 4.1 四种返回值

| 返回值 | 含义 | pc | 本帧 |
|---|---|---|---|
| `EVENT_CMDRET_CONTINUE` | 完成，继续下一条 | 前进到 `size` 之后 | 继续 while |
| `EVENT_CMDRET_JUMPED` | 命令自己改了 `proc->script`（Goto/Jump/Func 内跳转） | 已改写 | 继续 while |
| `EVENT_CMDRET_YIELD` | 本帧结束（可能等锁） | 前进到 `size` 之后 | 结束 |
| `EVENT_CMDRET_REPEAT` | 本条没做完，下帧重试 | **退回**本条 | 结束 |

要点：
- `YIELD` 后 pc **已经前进**，下帧从下一条开始（不是重试本条）；
- `REPEAT` 必须由命令自己保证「下一次调用还能重新执行」；
- `PROC_WHILE(func)` 是在 proc 脚本层的等待（本模块的 `Event_MainLoop` 里不用它）；
- 事件 proc 被锁（`SpawnProcLocking` 的子 proc 未结束）时，主循环根本不会被调用。

### 4.2 `on_idle` 等待表

| 回调 | 谁设置 | 完成条件 | 说明 |
|---|---|---|---|
| `EventTalkWait` | `EvtTalk*` | 对话不活跃或对话被锁；跳过时 `EndTalk()` 并清空 | 对话 |
| `EventUnitLoadWait` | `EvtLoadUnits` | 刷完全部 `UnitInfo` 或跳过/无地图（直接 `LoadUnitWrapper(info, NULL)` 瞬移） | 刷部队；结束时切到 `EventMovementWait` |
| `EventMovementWait` | `EvtLoadUnits` / `EvtMoveWait` | `!MuExistsActive()` | 刷部队后的移动 / 走路 |
| `EventFlashCursorWait` | `EvtFlashCursor*` | `ProcScr_FlashCursor` 不存在 | 闪烁光标（60 帧） |
| `EventRemoveDisplayedWait` | `EvtRemoveUnitDisplayed` | 死亡淡出 proc（加锁）结束 | 之后 `ClearUnit` |
| `EventFadeFromSkipWait` | `EvtNoSkip`（被跳过时） | 淡入完成 | 回退到可跳过状态 |
| `EventScriptedBattleWait` / `...B` | `EvtFightScript` | 游戏锁回到记录值 → 改回 `PROC_MARK_6` | 脚本战斗 |
| `EventWmZoomWait` | `EvtWmZoomTo/Back` | `!WmZoomExists()`；跳过时 `EndWmZoom()` | 世界地图缩放 |
| `EventWmRemoveHighlightWait` | `EvtWmRemoveHighlight` | 指定高亮不存在 | |
| `EventWmRemoveHighlightsWait` | `EvtWmRemoveBothHighlights` | 两侧高亮都不存在 | |

`Event_MainLoop` 里 `if (proc->on_idle) { proc->on_idle(proc); return; }` —— 回调负责在
完成时把 `on_idle = NULL`，否则会**永久等待**。

---

## 5. 跳过（START）机制

### 5.1 触发条件

`Event_SkipAllowed(proc)`：

```c
if (flags & EVENT_FLAG_SKIPPED) return FALSE;     // 已经跳过
if (flags & EVENT_FLAG_DISABLESKIP) return FALSE; // EvtNoSkip 之后
if (IsBattleDeamonActive()) return FALSE;         // 战斗播放中
return TRUE;
```

### 5.2 跳过动作（主循环里）

```c
if (proc->on_skip) proc->on_skip();
proc->flags |= EVENT_FLAG_SKIPPED;

if (!IsTalkDebugActive()) {
	proc->no_map = TRUE;
	if (WmSpriteExists()) Event_ClearTextOnSkip(proc);           // 世界地图：直接清
	else                  Event_DarkenThenFunc(Event_ClearTextOnSkip, proc); // 先压暗再清
}
Proc_LockEachMarked(PROC_MARK_5);
```

- `Event_ClearTextOnSkip`：`Fade_CommonCallBack()`、结束 `ProcScr_TalkOpen`、
  非背景状态时恢复 Mu 速度；
- `Event_DarkenThenFunc`：`ProcScr_DarkenThenFunc`（加锁）把混合压到全暗再回调；
- `PROC_MARK_5` 的 proc 被锁住（跳过后不再跑，等事件结束统一清理）。

### 5.3 各命令的跳过行为（速查）

| 命令 | 跳过时 |
|---|---|
| `EvtSleep` | `YIELD`（不睡） |
| `EvtEnd` / `EvtKill` | 清 Face（有的话），`YIELD` |
| `EvtTalk*` | `CONTINUE`；`EvtTalkContinue` 会 `EndTalk()` |
| `EvtBackground*` | `CONTINUE`（不动 BG） |
| `EvtCamera*` / `EvtMove*` | 瞬移 + `YIELD`，或 `CONTINUE` |
| `EvtFade*` / `EvtWm*` | 基本 `CONTINUE` |
| `EvtWmEnd` | `YIELD` |
| `EvtLoadUnits` | 一次瞬移刷完、清 `on_idle` |
| `EvtGiveItem` / `EvtGiveMoney` | 仍执行（发道具/钱），只是不演出 |
| `EvtNoSkip` | 回退：清 SKIPPED、重建系统图形、淡回 |

> 新增演出命令时**必须**在函数开头判断 `EVENT_FLAG_SKIPPED` 并给出退化路径，
> 否则按 START 后事件会卡在等一个不会出现的 proc 上。

---

## 6. 命令详解

> 指令 id 见 `include/eventscript.h`；参数个数与处理函数见 `eventcmds.c` 的
> `gEventCmdInfoTable[]`（`struct EventCmdInfo` 定义在 `include/event.h`）。

### 6.1 流程控制

| 命令 | 参数 | 行为 | 返回 |
|---|---|---|---|
| `EvtEnd` | — | `Proc_Break()`；跳过中：有 Face 则 `ClearTalk()`；否则 `EventClearTalkDisplayed()`（有头像 → 淡出 + 睡 8 帧） | `YIELD` |
| `EvtKill` | — | 直接转调 `EvtCmd_End` | 同上 |
| `EvtStop` | — | 永久停在这里（用于「等外部改脚本」） | `REPEAT` |
| `EvtLabel(id)` | id | 跳转目标 | `CONTINUE` |
| `EvtGoto(id)` | id | `EventGotoLabel()`：从 `script_start` 线性扫到 `EVT_CMD_END`，找 `LABEL + id`；命中 `script = label + size` + `JUMPED`；**找不到 → `YIELD`（本帧停，pc 已越过该命令 → 跳转被忽略）** | 见左 |
| `EvtJump(scr)` | 脚本地址 | `script = script_start = 新脚本` | `JUMPED` |
| `EvtFunc(f)` | 函数地址 | 调 `f(proc)`；若 f 改了 `proc->script` → `JUMPED` | 见左 |
| `EvtRequestPrep` / `EvtCancelPrep` | `EvtFunc` | [开章脚本](../../gameflow/docs/event-prep.md)将准备请求置 1 / 0，最后一次写入生效 | `CONTINUE` |
| `EvtGotoIfPrepSave(id)` | `EvtGotoIfFunc` | 开章时从准备存档进入则跳至标签 id | `JUMPED` / `CONTINUE` |
| `EvtFuncUntil(f)` | 函数地址 | 每帧调；返回 TRUE 才继续 | `CONTINUE` / `REPEAT` |
| `EvtFuncWhile(f)` | 函数地址 | 返回 TRUE 就重试 | `REPEAT` / `CONTINUE` |
| `EvtSleep(n)` | n | `sleep_duration = n-1`（n>0），`YIELD`；跳过时直接 `YIELD` | `YIELD` |
| `EvtGotoIfNotAlive(id, pid)` | label, pid | 蓝方里没有活着该 pid → 跳 | 跳 / `YIELD` |
| `EvtGotoIfNotInTeam(id, pid)` | label, pid | 蓝方里没有该 pid（含死亡）→ 跳 | |
| `EvtGotoIfFunc(id, f)` | label, func | `f(proc)` 为真 → 跳 | |
| `EvtGotoIfNotFunc(id, f)` | label, func | 假 → 跳 | |
| `EvtGotoIfSkipped(id)` | label | `EVENT_FLAG_SKIPPED` → 跳 | |
| `EvtGotoIfFlag(id, flag)` / `IfNotFlag` | label, flag | 旗标 | |
| `EvtGotoIfActive(id, pid)` | label, pid | `gActiveUnit->pinfo->id == pid` → 跳 | |

> 所有条件跳转共用同一种「线性扫 label」逻辑；找不到 label 时静默忽略（表现为
> 「这条 Goto 没生效」），这是排查事件不跳转的第一检查点。

### 6.2 对话与背景

| 命令 | 行为 | 关键副作用 |
|---|---|---|
| `EvtTalk(msg)` | 清 `TEXTSKIPPED`；跳过 → `CONTINUE`；`InitTalk(0x80,2,TRUE)` + `StartTalkMsg(1,1,msg)`；`DISABLETEXTSKIP` 时加 `TALK_FLAG_NOSKIP` | `on_idle = EventTalkWait` |
| `EvtTalkMore(msg)` | 续接（不 `InitTalk`）；文本已被手动跳过 → `CONTINUE` | 同上 |
| `EvtTalkAuto` | 用 `proc->msg_param` 开框（模板） | 同上 |
| `EvtTalkContinue` | `ResumeTalk()`（`EvtTalkMore` 之后的「按键继续」）；跳过时 `EndTalk()` | 同上 |
| `EvtClearTalk` | `background == -1` → 直接清框；否则走背景淡出 proc 并置 `background = -1` | 淡出加锁 |
| `EvtClearSkip` | 跳过状态才动：起 `ProcScr_SceneEndFade` 收尾 | |
| `EvtDisableAutoClear` | 置 `NOAUTOCLEAR`：`EvtEnd` / `Event_WaitForFaceEnd` 不再自动清对话 | |
| `EvtBackground(n)` / `EvtBackgroundMore(n)` | 首次（`background == -1`）`LockBmDisplay()` + `LockMus()`；`More` 版不先清屏 | 背景表 `gBackgroundTable[]` |

### 6.3 相机、移动、部队

| 命令 | 行为 |
|---|---|
| `EvtCamera(x,y)` / `EvtCameraUnit(pid)` | 跳过或无地图：直接设 `gBmSt.camera` + `RenderMap()`；否则 `CameraMoveWatchPosition(proc,…)`（起相机 proc，锁住事件） |
| `EvtMove(x,y,tox,toy)` / `EvtMoveUnit(pid,…)` | 找单位 → 逻辑移动；`CanDisplayUnitMovement` 成立时用 Mu 演出（`UNITCAM` 会先等相机），否则瞬移 |
| `EvtMoveScript` / `EvtMoveUnitScript` | 同上，移动脚本由脚本给出（`MOVE_CMD_*`） |
| `EvtMoveUnitNextTo(pid, pid_to)` | 移到目标单位相邻格 |
| `EvtMoveWait` | `MuExistsActive()` 时 `REPEAT`，否则清 `gMapOther` 并 `YIELD` |
| `EvtLoadUnits(info)` | `unit_info = info`；按 `EventUnitLoadWait` 逐条刷（每条等一个 Mu 演出）；跳过/无地图时一次性 `LoadUnitWrapper(info, NULL)` 瞬移 |
| `EvtLoadUnitsParty(info)` | 蓝方按编成分配：`GetNextAvailableBlueUnitId()` + `FakeLoadUnit`；**有准备阶段且已有蓝方存活单位时直接返回**（不覆盖编成） |
| `EvtUnitCameraOn/Off` | 置/清 `EVENT_FLAG_UNITCAM`（移动时相机跟随） |

### 6.4 世界状态

| 命令 | 行为 |
|---|---|
| `EvtSetFlag` / `EvtClearFlag` | 旗标 |
| `EvtGiveItem(iid)` | `iid==0` 用 `iid_param`；`StartGiveItem(unit, iid, proc)` 起加锁 proc：popup → 真给 |
| `EvtGiveItemTo(pid, iid)` | `pid==0` 用 `pid_param` |
| `EvtGiveMoney(n)` | 只有蓝方真加钱；popup `StartPopup_080120D0()`（蓝/非蓝两套文案） |
| `EvtMapChange(id)` / `EvtMapChangePosition(x,y)` | 地图变更（村庄/宝箱/门）；`id == -1` 用 `map_change_param` |
| `EvtChangeFaction(pid, faction)` | 改单位阵营 |
| `EvtFlashCursor(x,y)` / `EvtFlashCursorUnit(pid)` | 起 `ProcScr_FlashCursor`（60 帧闪烁），`on_idle = EventFlashCursorWait` |
| `EvtPutCursor(x,y)` | 起 `ProcScr_EventCursor`（持续显示光标） |
| `EvtRemoveCursor` | 结束所有 `ProcScr_EventCursor` |
| `EvtRemoveUnit(pid)` | `ClearUnit` + 刷新（无演出） |
| `EvtRemoveUnitDisplayed(pid)` | `HideUnitSprite` + `StartMu` + `StartMuDeathFade`（加锁），`on_idle = EventRemoveDisplayedWait`，`sleep_duration = 60`；之后 `ClearUnit` |
| `EvtSetAi(pid, …)` / `EvtSetAiPosition(x,y,…)` | 写单位 AI 三字节 |
| `EvtSetBgm` / `EvtOverrideBgm` / `EvtRestoreBgm` / `EvtFadeBgmOut` / 音量 / `EvtPlaySe` | 音乐音效；跳过时多数 `CONTINUE` |
| `EvtWeather(w)` | `SpawnProcLocking(ProcScr_WeatherChangeFade)`：淡白 → `DoChangeWeather` → 30 帧 → 淡回 |

### 6.5 画面与章节流程

| 命令 | 行为 |
|---|---|
| `EvtFadeToBlack(n)` / `FromBlack` / `ToWhite` / `FromWhite` | `StartLockingFade*(n, proc)`，锁住事件直到淡完；跳过时 `CONTINUE` |
| `EvtExitMap` / `EvtEnterMap` | `Event_SetExitMap/EnterMap`（地图退场/入场演出） |
| `EvtFightScript(a, b, hits, ballista)` | 脚本战斗：灌 `BattleHit` 数组、`BeginBattleAnimations`；`cmd_short = GetGameLock()` 记录锁值，proc mark 改成 `PROC_MARK_EVENT_ANIM`；结束后 `AiEndMuAndRefreshUnits` 并改回 `PROC_MARK_6` |
| `EvtNextChapter(n)` | `EndAllMus` + `SetNextChapter(n)` + `SetNextGameAction(GAME_ACTION_1)` + 置 `ENDMAPMAIN` + 淡黑（跳过时不淡） |
| `EvtGameEnd` | `SetNextGameAction(GAME_ACTION_2)` + 置 `ENDMAPMAIN` |
| `EvtSetMap(ch,x,y)` | `gPlaySt.chapter = ch` → `JumpToChapterDirectly()` → `CleanupUnitsBeforeChapter()` → 相机定位 → 重画 |

### 6.6 世界地图命令

`EvtWmStart` / `EvtWmEnd` / `EvtWmZoomTo` / `EvtWmZoomBack` / `EvtWmPutFace` /
`EvtWmRemoveFace` / `EvtWmMoveFace` / `EvtWmTalk` / `EvtWmTalkBoxTop|Bottom|Remove` /
`EvtWmPutArrow` / `EvtWmPutHighlight` / `EvtWmRemove*` / `EvtWmDot` / `EvtWmFlag` /
`EvtWmMapText` 及其 Remove 版本——逐条映射与跳过行为见
[../../worldmap/docs/worldmap.md](../../worldmap/docs/worldmap.md) §5。

---

## 7. 指令表的维护

新增一条命令最少动四处：

| 位置 | 内容 |
|---|---|
| `include/eventscript.h` 的 `EVT_CMD_*` | 指令 id（顺序即编号，**只能追加**） |
| 同文件 `EvtXxx()` 宏 | 参数打包（`_EvtParams2/_4`） |
| `eventcmds.c` 的 `gEventCmdInfoTable[]` | `[EVT_CMD_X] = { 处理函数, 参数个数+1 }` |
| `event.c` | `EvtCmd_Xxx` 实现，并加声明 |

检查清单：

1. **size 含指令字本身**：`EvtSleep` = 2、`EvtFightScript` = 5；写错会让 VM 从参数中间
   开始解释，表现为「随机乱跳/卡死」。
2. 不要插入到已有 id 之间（会改变所有后续命令的编号）；追加在 `EVT_CMD_WM_MAPTEXT_REMOVE`
   之后，并同步 `eventcmds.c` 的 `gEventCmdInfoTable[]` 数组顺序（它用指定初始化器，顺序不强制但建议一致）。
3. 需要每帧等待的命令：设 `on_idle` + `YIELD`；需要「重试本条」：`REPEAT`。
4. 需要参数模板：在 `EvtCmd_*` 里用 `if (x == 0) x = proc->*_param;`。
5. 跳过路径：开头判 `EVENT_FLAG_SKIPPED` 并决定 `CONTINUE` / `YIELD` / 忽略。

---

## 8. 结束与清理链

```
EvtEnd / EvtKill
  ├─ Proc_Break()（清主循环的 repeat）
  ├─ 跳过中：有 Face → ClearTalk()
  └─ 否则 EventClearTalkDisplayed()：有头像 → 淡出 + sleep_duration = 8
        ↓
Event_WaitForFaceEnd：无头像（或 NOAUTOCLEAR）→ Break
PROC_YIELD
Event_ResetText：恢复系统字体 / 窗口框 / 窗口框图形（NOAUTOCLEAR 时跳过）
PROC_YIELD
Event_RestartFromQueued：队列非空 → 取脚本、清 SKIPPED、Goto(0)
Event_MaybeEndMapMain：flags & ENDMAPMAIN → EndMapMain()
PROC_END → Event_OnEnd → UnlockGame()
```

`EndMapMain()` 会把 GameController 的锁释放（见 `gamecontroller.md` §5.5），
所以「章节结束」在事件层面 = 一条 `EvtNextChapter` / `EvtGameEnd` / `EventEndBattleMap`。

---

## 9. 常用脚本片段

### 9.1 一段带对话与拉近的演出

```c
EvtNoSkipNoTextSkip
EvtFuncOnSkip(SomeFadeBgmOut)
EvtWmStart                       // 世界地图（或 EvtBackground / EvtCamera）
EvtSleep(40)
EvtYesSkip
EvtCamera(x, y)
EvtTalk(MSG_X)
EvtTalkContinue
EvtTalk(MSG_Y)
EvtClearTalk
EvtWmEnd                         // 或 EvtFadeToBlack
EvtSleep(0)
EvtFunc(SomeCleanup)             // 必须的收尾（世界地图要 EndWmSprite）
EvtEnd
```

### 9.2 刷一波增援

```c
EvtLoadUnits(UnitInfo_ChapterX_Reinforce)   // 每条等一个走路演出
EvtMoveWait
```

### 9.3 一回合事件（由 `EvtListTurn` 触发）

```c
EvtSetFlag(FLAG_X)
EvtCameraUnit(PID_BOSS)
EvtTalk(MSG_BOSS)
EvtClearTalk
EvtEnd
```

### 9.4 章节切换

```c
EvtFadeToBlack(16)
EvtNextChapter(CHAPTER_NEXT)     // 自动置 next_action/ENDMAPMAIN
EvtEnd
```

---

## 10. 排错手册

| 症状 | 优先检查 |
|---|---|
| 事件不触发 | 触发层的列表/旗标（见 `eventinfo.md`）；`StartEventFromInfo` 是否因 `EVENT_NOSCRIPT` 只置旗标 |
| 事件卡住不动 | 是否某条命令设了 `on_idle` 但完成条件永远不成立；是否等锁（子 proc 未结束）；`Event_MainLoop` 的前三个 `return`（字幕/淡入）；`sleep_duration` 是否被写成极大值 |
| 按 START 后卡住 | 某条演出命令跳过了但仍在等 proc；`EvtNoSkip` 的回退路径是否走完；`PROC_MARK_5` 的 proc 是否被误用 |
| 跳转没生效 | `EventGotoLabel` 找不到 label（拼错/在 `EvtJump` 之后的老脚本里找） |
| pc 乱飞/死循环 | 命令的 `size` 写错（最常见）；宏参数个数与实现不一致 |
| 事件结束但地图没恢复 | `EvtEnd` 的清理是否被 `NOAUTOCLEAR` 跳过；背景 `background` 是否停在非 -1 |
| 第二个事件不播 | 队列容量 8 是否溢出；是否在事件未结束时反复 `StartEvent` 覆盖参数 |

---

## 11. 与 FE8U 的差异（`~/fireemblem8u/src/event.c` 等）

| 主题 | FE6（本仓库） | FE8U |
|---|---|---|
| 事件查找 | `FindProc(ProcScr_Event)` + 队列数组 | `EventEngineExists()` + `CallEvent(scr, EV_EXEC_*)`，执行模式（正常/过场）是显式参数 |
| 事件触发 | `StartEventFromInfo` + `StartAvailable*` | `StartEventFromInfo(info, EV_EXEC_CUTSCENE)` + `specialEventsWhenUnitSelected/WhenDestSelected/AfterUnitMoved` + `tutorialEvents` |
| 过渡/跳过 | `EVENT_FLAG_SKIPPED` + `PROC_MARK_5` | 同样的 flag + `EventEngineExists`/`EV_EXEC_CUTSCENE` 区分 |
| 章节切换 | `EvtNextChapter` | `EvtCmd_NextChapter`（`eventscr.c`）|
| 数据 | `ChapterEventInfo`（turn/talk/tile/move + units + victory + beginning/after_prep） | `ChapterEventGroup`（turn/character/location/misc + 3 个 special + tutorial + traps + 多套编成） |
| 结束事件 | `ShouldCallEndEvent` / `MaybeCallEndEvent_` | 同名同义 |
| 等待事件 | `StartAvailableMoveEvents`（`event_list_move`） | `CheckForWaitEvents` / `RunWaitEvents`（misc 列表 + `x/y`） |

> 关键差异：FE8U 的「事件执行模式」（普通 vs 过场）是显式参数，FE6 用「是否加锁 /
> `no_map`」隐式表达。搬 FE8U 代码时不要把 `EV_EXEC_CUTSCENE` 丢掉。

---

## 12. 相关 proc 表

| proc | 用途 |
|---|---|
| `ProcScr_Event` | 解释器本体 |
| `ProcScr_Event_Unused_085C4104` | 旧版本（无人引用） |
| `ProcScr_DarkenThenFunc` | 跳过时的「压暗再执行回调」 |
| `ProcScr_EventWaitForMu` | 等待某个 Mu（由 `TryMoveUnitDisplayed` 等使用） |
| `ProcScr_FlashCursor` | 闪烁光标（60 帧） |
| `ProcScr_EventCursor` | 持续光标 |
| `ProcScr_WeatherChangeFade` | 天气切换的淡白/淡回 |
| `ProcScr_WmEventShowFace/HideFace/MoveFace` | 世界地图头像 |
| `ProcScr_SceneReturnFromBackgroundTalk` / `ProcScr_SceneEndFade` | 背景对话/跳过的收尾淡出 |
| `ProcScr_GiveItem` | 给道具的 popup + 真给 |
| `ProcScr_Event_...` 之外的 `ProcScr_*` | 见 `event.h` 的 extern 列表 |

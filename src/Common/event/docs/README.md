# 事件系统文档

`src/Common/event/` 是脚本事件（EventScr）的**解释器 + 触发器**，外加整整一层章节事件数据和
角色辅助函数。这份目录按三份文档来拆：

| 文档 | 覆盖 |
|---|---|
| [event-engine.md](event-engine.md) | 解释器：`ProcScr_Event`、`Event_MainLoop`、命令表、跳过机制、事件队列、结束/清理链 |
| [eventinfo.md](eventinfo.md) | 触发器：`EventListScr` 检索、`StartAvailable*` 钩子表、章节胜利/教程事件、数据放在哪 |
| 本文件 | 全局结构、文件职责、一次事件的生命周期、命令速查 |

外部相关：`src/Common/gameflow/`（谁在什么时候调 `StartAvailable*`，见
[../../gameflow/docs/playerphase.md](../../gameflow/docs/playerphase.md)）、
`src/Common/worldmap/`（`EvtWm*` 命令，见 [../../worldmap/docs/worldmap.md](../../worldmap/docs/worldmap.md)）。

> 约定：本文档用**函数 / 结构 / 宏的名字**定位，不写「文件:行号」——代码一改行号就漂，
> 找符号比找行可靠。文件名只用来指目录归属。

---

## 1. 三个层次

```
  数据层（谁写的脚本）                   触发层（什么时候跑）              执行层（怎么跑）
  ─────────────────────────────────────────────────────────────────────────────────────
  include/eventscript.h                src/Common/event/eventinfo.c      src/Common/event/event.c
  ├─ EVT_CMD_* 指令 id                  ├─ struct EventInfo               ├─ struct EventProc
  ├─ EvtXxx() 脚本宏  ────────────┐     ├─ SearchAvailableEvent()         ├─ ProcScr_Event
  └─ EvtListXxx() 列表宏          │     ├─ StartEventFromInfo()          ├─ Event_MainLoop()
                                  │     └─ StartAvailableTurn/Talk/...   ├─ gEventCmdInfoTable[]
  gameinfo/chapterinfo/events/*.c ┘          │                          └─ EvtCmd_* 实现
  ├─ UnitInfo_*（部队编成）
  ├─ EventListScr_*（turn/talk/tile/move 列表）───► EventInfo.list_script
  ├─ EventScr_*（脚本本体）──────────────────────► EventInfo.script
  └─ struct ChapterEventInfo  ──► gpChapterAssets[asset_event_info]
```

一句话：**`EventListScr` 回答「现在有没有事件该跑」，`EventScr` 回答「跑起来做什么」**。
两者都是 `uptr` 编码的整数数组，靠 `gEventCmdInfoTable[]` / `gEventListCmdInfoTable[]`
里的 `size` 前进。

## 2. 文件职责

| 文件 | 职责 |
|---|---|
| `include/eventscript.h` | 指令 id 枚举、`EvtXxx()` 脚本宏（自动带参数）、`EvtListXxx()` 列表宏 |
| `include/event.h` | `EventProc` / `EventCmdInfo` / `Event_*` API、`_EventCmds` 指令表、`EVENT_FLAG_*` |
| `include/eventinfo.h` | `EventInfo` / `EventListScr`、检索 API、`EVENT_NOSCRIPT` 等哨兵 |
| `include/chapterevents.h` | 各章 `EventScr_*` / `EventListScr_*` / `UnitInfo_*` 的 extern 声明 |
| `include/eventfunctions.h` | 脚本可 `EvtFunc()` 调用的角色函数 + 教程高亮 proc |
| `src/Common/event/event.c` | 解释器本体：`ProcScr_Event`、`Event_MainLoop`、全部 `EvtCmd_*` |
| `src/Common/event/eventinfo.c` | 列表检索与触发钩子（`SearchAvailableEvent`、`StartAvailable*`、宝箱/门/商店分派） |
| `src/Common/event/eventfunctions.c` | 章节专用 `EvtFunc` 目标（开关门、增援、教程、结局……） |
| `src/Common/event/eventinfo_data.c` | 战斗对话表（`gBattleTalkList`、`gBattleTalkExtList`、三角攻击等） |
| `gameinfo/chapterinfo/events/chN.c` | 每章的编成 `UnitInfo_*`、事件列表 `EventListScr_*`、脚本 `EventScr_*`、`ChapterEventInfo_ChapterN` |
| `gameinfo/chapterinfo/event_scripts/*.c` | 各章的开场 / 胜利 / 败北等长脚本 |
| `gameinfo/chapterinfo/chapterinfo_data.c` | `ChapterInfoTable`：`asset_event_info` / `asset_event_info_wm` 指向上面两者 |
| `src/Common/worldmap/worldmap_eventscr.c` | 40 个世界地图开场脚本（`EventScr_Wm_ChN`） |

## 3. 一次事件的生命周期

```
每帧某个系统检查条件
  │  e.g. bm.c::BmMain_ChangePhase → CheckAvailableTurnEvent()
  ▼
SearchAvailableEvent(&info)            定义在 eventinfo.c
  │  扫描 EventListScr_*，命中后填 info.script / info.flag / info.tile_command…
  ▼
StartEventFromInfo(&info)              定义在 eventinfo.c
  │  SetFlag(info.flag) （事件一次性）
  │  script == EVENT_NOSCRIPT 就只置 flag，不起 proc
  ▼
StartEvent(script) / StartEventLocking(script, parent)  定义在 event.c
  │  已有事件在跑 → 脚本进 gEventScriptQueue[] 排队（最多 8 条）
  │  否则 SpawnProc(ProcScr_Event) （parent 是 proc 时用 Locking，锁住调用者）
  ▼
ProcScr_Event                          定义在 event.c
  PROC_MARK(6) / ONEND(Event_OnEnd → UnlockGame) / CALL(Event_OnInit → LockGame)
  LABEL(0) → REPEAT(Event_MainLoop)
  ▼
Event_MainLoop                         定义在 event.c
  while (TRUE) { cmd = *script++; result = gEventCmdInfoTable[cmd].func(proc); … }
  · CONTINUE → 跳过 params，继续下一条
  · JUMPED   → pc 已被命令改写，继续
  · REPEAT   → pc 退回本条，本帧结束（下帧重跑同一条）
  · YIELD    → pc 前进到 params 之后，本帧结束
  ▼
EvtEnd（或 EvtKill）
  Proc_Break → REPEAT(Event_WaitForFaceEnd) （等头像淡出）
  → CALL(Event_ResetText) → YIELD
  → CALL(Event_RestartFromQueued) （队列里还有脚本就 Goto(0) 重来）
  → CALL(Event_MaybeEndMapMain) （EVENT_FLAG_ENDMAPMAIN 时 EndMapMain）
  → PROC_END → Event_OnEnd → UnlockGame()
```

## 4. 命令速查（宏 → 指令 → 一句话）

完整语义见 [event-engine.md](event-engine.md) §5，这里只做索引。

### 流程控制

| 宏 | 指令 | 作用 |
|---|---|---|
| `EvtEnd` | `EVT_CMD_END` | 结束事件（清对话、等头像淡出） |
| `EvtKill` | `EVT_CMD_KILL` | 同 `EvtEnd`（当前实现直接转调） |
| `EvtStop` | `EVT_CMD_STOP` | 原地停住（等于死循环，本帧起不再前进） |
| `EvtSleep(n)` | `EVT_CMD_SLEEP` | 睡 n 帧（跳过时直接 yield） |
| `EvtLabel(id)` / `EvtGoto(id)` | `LABEL` / `GOTO` | 标签 / 跳转（跳转从 `script_start` 里线性找 `LABEL`） |
| `EvtJump(scr)` | `EVT_CMD_JUMP` | 换脚本继续（改 `script_start`） |
| `EvtGotoIfNotAlive/InTeam/Func/Skipped/Flag/Active` | `GOTO_IF*` | 条件跳转 |
| `EvtFunc(f)` | `EVT_CMD_FUNC` | 调 `f(proc)`，返回后继续（f 可以改 pc） |
| `EvtFuncUntil(f)` / `EvtFuncWhile(f)` | `FUNC_UNTIL` / `FUNC_WHILE` | 每帧调 f，直到返回 TRUE / 只要返回 TRUE 就重试 |
| `EvtFuncOnSkip(f)` | `FUNC_ONSKIP` | 把 f 挂成 `on_skip`（**不是**当场调用） |

### 演出（对话 / 背景 / 相机 / 移动）

| 宏 | 作用 |
|---|---|
| `EvtTalk(msg)` / `EvtTalkMore(msg)` / `EvtTalkAuto` / `EvtTalkContinue` | 对话：开框、续接、自动、继续（`on_idle = EventTalkWait`） |
| `EvtClearTalk` / `EvtClearSkip` / `EvtDisableAutoClear` | 关框 / 清掉跳过后的残留 / 关自动清理 |
| `EvtBackground(n)` / `EvtBackgroundMore(n)` | 切背景（第一次会 `LockBmDisplay` + `LockMus`） |
| `EvtCamera(x, y)` / `EvtCameraUnit(pid)` | 相机移到坐标 / 单位 |
| `EvtMove(x, y, to_x, to_y)` / `EvtMoveUnit(pid, x, y)` / `EvtMoveScript` / `EvtMoveUnitScript` / `EvtMoveUnitNextTo(pid, pid)` | 单位移动（走 Mu 动画） |
| `EvtMoveWait` | 等所有移动结束（`on_idle = EventMovementWait`） |
| `EvtLoadUnits(info)` / `EvtLoadUnitsParty(info)` | 按 `UnitInfo` 一次刷出部队（红蓝都行；part 版本按编成分配蓝方） |
| `EvtUnitCameraOn` / `EvtUnitCameraOff` | 开/关「移动时相机跟随」（`EVENT_FLAG_UNITCAM`） |

### 世界状态

| 宏 | 作用 |
|---|---|
| `EvtSetFlag` / `EvtClearFlag` | 旗标 |
| `EvtGiveItem` / `EvtGiveItemTo` / `EvtGiveMoney` | 给道具 / 给人道具 / 给钱（走 popup + `StartGiveItem*Event`） |
| `EvtMapChange(id)` / `EvtMapChangePosition(x, y)` | 地图变更（宝箱/村庄/门） |
| `EvtChangeFaction(pid, faction)` | 改阵营 |
| `EvtPutCursor` / `EvtFlashCursor` / `EvtFlashCursorUnit` / `EvtRemoveCursor` | 光标 |
| `EvtRemoveUnit` / `EvtRemoveUnitDisplayed` | 删除单位（带死亡演出） |
| `EvtSetAi` / `EvtSetAiPosition` | 改 AI |
| `EvtSetBgm` / `EvtOverrideBgm` / `EvtRestoreBgm` / `EvtFadeBgmOut` / `EvtLowerBgmVolume` / `EvtRaiseBgmVolume` / `EvtPlaySe` | 音乐 / 音效 |
| `EvtWeather(w)` | 天气（带淡出 proc） |

### 画面 / 流程

| 宏 | 作用 |
|---|---|
| `EvtFadeToBlack(speed)` / `EvtFadeFromBlack` / `EvtFadeToWhite` / `EvtFadeFromWhite` | 淡入淡出（加锁版） |
| `EvtNoSkip` / `EvtNoSkipNoTextSkip` / `EvtYesSkip` | 关跳过（含跳过中「回退」）/ 关跳过+关文本跳过 / 重新允许 |
| `EvtExitMap` / `EvtEnterMap` | 地图退场 / 入场演出 |
| `EvtFightScript(a, b, hits, ballista)` | 脚本战斗 |
| `EvtNextChapter(n)` / `EvtGameEnd` / `EvtSetMap(ch, x, y)` | 下一章（置 `GAME_ACTION_1` + 结束战场）/ 结束游戏（`GAME_ACTION_2`）/ 原地换图 |

### 世界地图（`EvtWm*`）

`EvtWmStart`、`EvtWmEnd`、`EvtWmZoomTo`、`EvtWmZoomBack`、`EvtWmPutFace`、`EvtWmRemoveFace`、
`EvtWmTalk`、`EvtWmTalkBoxTop/Bottom/Remove`、`EvtWmPutArrow`、`EvtWmPutHighlight`、
`EvtWmRemoveBothHighlights`、`EvtWmDot`、`EvtWmFlag`、`EvtWmMapText` 及其 Remove 版本，
见 [../../worldmap/docs/worldmap.md](../../worldmap/docs/worldmap.md) §5。

## 5. 和 gameflow 的衔接

| 衔接点 | 位置 | 说明 |
|---|---|---|
| 章节开头世界地图事件 | `gamecontroller.c` `PROC_START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)` | → `StartWmEvent()` → `StartEvent(EventScr_Wm_ChN)` |
| 回合事件 | `bm.c` `BmMain_ChangePhase` → `CheckAvailableTurnEvent` / `StartAvailableTurnEvents` | 每回合切换阵营时 |
| 移动事件 | `playerphase.c` `StartAvailableMoveEvents` | 单位落地后 |
| 胜利事件 | `playerphase.c` `CheckAvailableVictoryEvent` / `StartAvailableVictoryEvent` | `FLAG_3` 被置起时 |
| 章节结束 | `EvtCmd_NextChapter` / `EvtCmd_EndGame` → `EVENT_FLAG_ENDMAPMAIN` → `EndMapMain()` | 事件 proc 收尾时执行 |
| 中断/存档提示、地图菜单 | `suspend_ui.c`、`mapmenu.c` | 直接 `StartEvent(EventScr_*)` |

## 6. 读代码时最容易踩的三点

1. **`EVENT_FLAG_SKIPPED` 会改变命令语义**：大部分演出命令在跳过时直接 `CONTINUE`，
   但 `EvtSleep`、`EvtEnd`、`EvtWmEnd` 等在跳过时返回 `YIELD`（多等一帧）。
   新写命令要显式检查这个 flag，否则按 START 跳过时会卡住或演出残留。
2. **`YIELD` 之后 pc 已经前进**：下一次进入 `Event_MainLoop` 从下一条命令开始；
   需要「每帧重试同一条」必须返回 `REPEAT`（并且不要自己动 pc）。
3. **事件是加锁的**：`Event_OnInit` 里 `LockGame()`，`Event_OnEnd` 里 `UnlockGame()`；
   用 `StartEventLocking` 还会额外锁住调用者 proc。所以「等事件放完」= 等锁。

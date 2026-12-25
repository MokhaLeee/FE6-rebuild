# 事件系统文档

`src/Common/event/` 是脚本事件（`EventScr`）的**解释器 + 触发器**，外加一层章节事件数据和
角色辅助函数。这组文档按「读代码 → 写脚本 → 查数据」三条线组织：

| 文档 | 覆盖 | 什么时候看 |
|---|---|---|
| [event-engine.md](event-engine.md) | 解释器：`ProcScr_Event`、主循环与返回值契约、命令表、跳过机制、事件队列、结束清理链、常用脚本片段、指令表维护 | 要加/改事件命令、事件卡住、pc 乱飞 |
| [eventinfo.md](eventinfo.md) | 触发器：`EventInfo`/`EventListScr` 编码、扫描算法、各系统触发点、地形事件分派、章节胜利、数据布局、新增事件步骤 | 事件「不触发」「只触发一次」「触发在错误章节」 |
| 本文件 | 全局结构、文件职责、一次事件的生命周期、命令速查、术语、FAQ | 第一次接触事件系统 |

外部：`src/Common/gameflow/`（谁在什么时候调 `StartAvailable*`，见
[../../gameflow/docs/playerphase.md](../../gameflow/docs/playerphase.md)）、
`src/Common/worldmap/`（`EvtWm*` 命令，见 [../../worldmap/docs/worldmap.md](../../worldmap/docs/worldmap.md)）。

> 约定：本文档用**函数 / 结构 / 宏的名字**定位，不写「文件:行号」——代码一改行号就漂。

---

## 1. 三层结构

```
  数据层（脚本）                     触发层（什么时候跑）                 执行层（怎么跑）
  ──────────────────────────────────────────────────────────────────────────────────
  include/eventscript.h             src/Common/event/eventinfo.c        src/Common/event/event.c
  ├─ EVT_CMD_* 指令 id               ├─ struct EventInfo                 ├─ struct EventProc
  ├─ EvtXxx() 脚本宏  ──────┐        ├─ SearchAvailableEvent()           ├─ ProcScr_Event
  └─ EvtListXxx() 列表宏     │        ├─ StartEventFromInfo()            ├─ Event_MainLoop()
                             │        └─ StartAvailable*()             ├─ EvtCmd_* 实现
  gameinfo/chapterinfo/      │             │                            └─ gEventCmdInfoTable[]（eventcmds.c）
  events/chN.c               └─────────────┘
  ├─ UnitInfo_*（编成）
  ├─ EventListScr_*（turn/talk/tile/move 列表）──► EventInfo.list_script
  ├─ EventScr_*（脚本本体）──────────────────────► EventInfo.script
  └─ struct ChapterEventInfo  ──► gpChapterAssets[asset_event_info]
```

一句话：**`EventListScr` 回答「现在有没有事件该跑」，`EventScr` 回答「跑起来做什么」**。
两者都是 `uptr` 编码的整数数组，靠 `gEventCmdInfoTable[]` / `gEventListCmdInfoTable[]`
里的 `size` 前进。

---

## 2. 文件职责

| 文件 | 职责 |
|---|---|
| `include/eventscript.h` | 指令 id 枚举、`EvtXxx()` 脚本宏（自动带参数）、`EvtListXxx()` 列表宏 |
| `include/event.h` | `EventProc` / `EventCmdInfo` / `Event_*` API、`EVENT_FLAG_*` |
| `include/eventinfo.h` | `EventInfo` / `EventListScr`、检索 API、`EVENT_NOSCRIPT` 等哨兵 |
| `include/chapterevents.h` | 各章 `EventScr_*` / `EventListScr_*` / `UnitInfo_*` 的 extern 声明 |
| `include/eventfunctions.h` | 脚本可 `EvtFunc()` 调的角色函数 + 教程高亮 proc |
| `src/Common/event/event.c` | 解释器本体：`ProcScr_Event`、`Event_MainLoop`、全部 `EvtCmd_*`、结束清理 |
| `src/Common/event/eventcmds.c` | 指令表 `gEventCmdInfoTable[]`（`EvtCmd_*` 处理函数与参数个数） |
| `src/Common/event/eventinfo.c` | 列表检索与触发钩子（`SearchAvailableEvent`、`StartAvailable*`、宝箱/门/商店分派） |
| `src/Common/event/eventfunctions.c` | 章节专用 `EvtFunc` 目标（开关门、增援、教程、结局……） |
| `src/Common/event/eventinfo_data.c` | 战斗对话表（`gBattleTalkList`、`gBattleTalkExtList`、三角攻击） |
| `gameinfo/chapterinfo/events/chN.c` | 每章编成 `UnitInfo_*`、事件列表 `EventListScr_*`、脚本 `EventScr_*`、`ChapterEventInfo_ChapterN` |
| `gameinfo/chapterinfo/event_scripts/*.c` | 各章开场 / 胜利 / 败北等长脚本 |
| `gameinfo/chapterinfo/chapterinfo_data.c` | `ChapterInfoTable`：`asset_event_info` / `asset_event_info_wm` 指向上面两者 |
| `src/Common/worldmap/worldmap_eventscr.c` | 40 个世界地图开场脚本（`EventScr_Wm_ChN`） |

---

## 3. 一次事件的生命周期

```
每帧某个系统检查条件（见 eventinfo.md §4）
  │
  ▼
SearchAvailableEvent(&info)            扫 EventListScr_*，命中后填 script/flag/tile_command…
  │
  ▼
StartEventFromInfo(&info)              SetFlag(info.flag)；EVENT_NOSCRIPT 则只置旗标
  │
  ▼
StartEvent(script) / StartEventLocking(script, parent)
  │  已有事件在跑 → 进 gEventScriptQueue[] 排队（容量 8）
  │  否则 SpawnProc(ProcScr_Event)（parent 是 proc 时用 Locking，锁住调用者）
  ▼
ProcScr_Event                          MARK(6) / ONEND(UnlockGame) / CALL(LockGame)
  L(0) → REPEAT(Event_MainLoop)
  ▼
Event_MainLoop                         每帧：字幕/淡入检查 → 跳过 → sleep → on_idle → 解释脚本
  ▼
EvtEnd / EvtKill
  Proc_Break → REPEAT(Event_WaitForFaceEnd)（等头像淡出）
  → CALL(Event_ResetText) → YIELD
  → CALL(Event_RestartFromQueued)（队列非空 → Goto(0)）
  → CALL(Event_MaybeEndMapMain)（ENDMAPMAIN → EndMapMain）
  → PROC_END → Event_OnEnd → UnlockGame()
```

---

## 4. 命令速查（宏 → 指令 → 一句话）

完整语义（参数、跳过行为、返回值）见 [event-engine.md](event-engine.md) §6。

### 流程控制

| 宏 | 指令 | 作用 |
|---|---|---|
| `EvtEnd` | `EVT_CMD_END` | 结束事件（清对话、等头像淡出） |
| `EvtKill` | `EVT_CMD_KILL` | 同 `EvtEnd`（直接转调） |
| `EvtStop` | `EVT_CMD_STOP` | 原地停住（不再前进） |
| `EvtSleep(n)` | `EVT_CMD_SLEEP` | 睡 n 帧（跳过时直接 yield） |
| `EvtLabel(id)` / `EvtGoto(id)` | `LABEL` / `GOTO` | 标签 / 跳转（从 `script_start` 线性找 label） |
| `EvtJump(scr)` | `EVT_CMD_JUMP` | 换脚本继续（`script_start` 一起换） |
| `EvtGotoIfNotAlive/InTeam/Func/Skipped/Flag/Active` | `GOTO_IF*` | 条件跳转；找不到 label 时静默忽略 |
| `EvtFunc(f)` | `EVT_CMD_FUNC` | 调 `f(proc)`，返回后继续（f 可以改 pc） |
| `EvtFuncUntil(f)` / `EvtFuncWhile(f)` | `FUNC_UNTIL` / `FUNC_WHILE` | 每帧调，直到 TRUE / 只要 TRUE 就重试 |
| `EvtFuncOnSkip(f)` | `FUNC_ONSKIP` | 把 f 挂成 `on_skip`（不是当场调用） |

### 演出（对话 / 背景 / 相机 / 移动）

| 宏 | 作用 |
|---|---|
| `EvtTalk` / `EvtTalkMore` / `EvtTalkAuto` / `EvtTalkContinue` | 对话：开框、续接、模板、继续 |
| `EvtClearTalk` / `EvtClearSkip` / `EvtDisableAutoClear` | 关框 / 清跳过残留 / 关自动清理 |
| `EvtBackground(n)` / `EvtBackgroundMore(n)` | 切背景（首次会 `LockBmDisplay` + `LockMus`） |
| `EvtCamera(x,y)` / `EvtCameraUnit(pid)` | 相机移到坐标 / 单位 |
| `EvtMove` / `EvtMoveUnit` / `EvtMoveScript` / `EvtMoveUnitScript` / `EvtMoveUnitNextTo` | 单位移动（走 Mu 动画） |
| `EvtMoveWait` | 等所有移动结束 |
| `EvtLoadUnits(info)` / `EvtLoadUnitsParty(info)` | 按 `UnitInfo` 刷部队（红蓝通用 / 蓝方按编成） |
| `EvtUnitCameraOn` / `EvtUnitCameraOff` | 开/关「移动时相机跟随」 |

### 世界状态

| 宏 | 作用 |
|---|---|
| `EvtSetFlag` / `EvtClearFlag` | 旗标 |
| `EvtGiveItem` / `EvtGiveItemTo` / `EvtGiveMoney` | 给道具 / 给人道具 / 给钱（popup + 真给） |
| `EvtMapChange(id)` / `EvtMapChangePosition(x,y)` | 地图变更（村庄/宝箱/门） |
| `EvtChangeFaction(pid, faction)` | 改阵营 |
| `EvtPutCursor` / `EvtFlashCursor` / `EvtFlashCursorUnit` / `EvtRemoveCursor` | 光标 |
| `EvtRemoveUnit` / `EvtRemoveUnitDisplayed` | 删除单位（带死亡演出） |
| `EvtSetAi` / `EvtSetAiPosition` | 改 AI |
| `EvtSetBgm` / `EvtOverrideBgm` / `EvtRestoreBgm` / `EvtFadeBgmOut` / 音量 / `EvtPlaySe` | 音乐 / 音效 |
| `EvtWeather(w)` | 天气（淡白 → 切换 → 淡回） |

### 画面 / 章节 / 世界地图

| 宏 | 作用 |
|---|---|
| `EvtFadeToBlack` / `EvtFadeFromBlack` / `EvtFadeToWhite` / `EvtFadeFromWhite` | 淡入淡出（加锁） |
| `EvtNoSkip` / `EvtNoSkipNoTextSkip` / `EvtYesSkip` | 关跳过（含跳过中回退）/ 关文本跳过 / 重新允许 |
| `EvtExitMap` / `EvtEnterMap` | 地图退场 / 入场演出 |
| `EvtFightScript(a, b, hits, ballista)` | 脚本战斗 |
| `EvtNextChapter(n)` / `EvtGameEnd` / `EvtSetMap(ch,x,y)` | 下一章（置 `GAME_ACTION_1` + 结束战场）/ 结束游戏 / 原地换图 |
| `EvtWm*` | 世界地图（见 `worldmap.md` §5） |

---

## 5. 术语表

| 术语 | 含义 |
|---|---|
| `EventScr` | 脚本：`u32[]`，指令字 + 参数，`EVT_CMD_END` 结尾 |
| `EventListScr` | 事件列表项：条件 + 脚本 + 命中旗标（3 个字，`END` 1 个） |
| `EventInfo` | 扫描用的「查询 + 结果」结构（输入坐标/pid，输出脚本/旗标） |
| 事件队列 | `gEventScriptQueue[8]`：已有事件在跑时，新事件排队 |
| `on_idle` | 等待回调：非空时主循环只调它，不解释脚本 |
| `on_skip` | 跳过回调（`EvtFuncOnSkip` 设置） |
| `EVENT_FLAG_*` | 事件状态位：跳过、禁跳过、禁文本跳过、结束战场、关自动清理、单位相机 |
| `EVENT_NOSCRIPT` | 哨兵：只置旗标、不跑脚本 |
| 一次性事件 | 列表项 word0 高位写的旗标，置位后不再触发 |

---

## 6. 常见问题（按症状找文档）

| 问题 | 去看 |
|---|---|
| 事件完全不触发 | `eventinfo.md` §4（触发点）与 §3（扫描/旗标） |
| 事件只触发一次 / 每次都触发 | `eventinfo.md` §3.1（word0 高位旗标） |
| 事件卡住不动 | `event-engine.md` §4（主循环）、§4.2（`on_idle`） |
| 按 START 后卡住 | `event-engine.md` §5（跳过行为） |
| 跳转/label 不生效 | `event-engine.md` §6.1（`EventGotoLabel` 找不到就忽略） |
| 想加一条新事件命令 | `event-engine.md` §7（四处改动 + 检查清单） |
| 想加回合/地形/自定义事件 | `eventinfo.md` §6（新增事件步骤） |
| 章节结束不结算 | `event-engine.md` §8（清理链）+ `eventinfo.md` §5.1（胜利） |
| 世界地图命令怎么用 | `worldmap.md` §5/§8 |

---

## 7. 改动纪律（本仓库约定）

1. 事件脚本是**数据**，改脚本优先于改引擎；改引擎先确认没有脚本依赖旧行为。
2. 加命令必须同时改「宏 / id / 指令表 / 实现」，size 写错会让 VM 跑飞（见 event-engine §7）。
3. 新增演出命令必须处理 `EVENT_FLAG_SKIPPED`，否则按 START 会卡。
4. 新增一次性事件记得填 word0 高位旗标，否则会反复触发。

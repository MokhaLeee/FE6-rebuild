# Event 引擎（event.c）

源码：`src/Common/event/event.c`
头文件：`include/event.h`（结构 / API / 指令表）、`include/eventscript.h`（指令 id 与宏）

这份文档讲**执行层**：事件脚本怎么被一帧一帧地跑、每条命令怎么改 pc、怎么等待、怎么跳过、
怎么收尾。触发层见 [eventinfo.md](eventinfo.md)。

---

## 1. 数据结构

### 1.1 `EventProc`（`include/event.h`）

```c
struct EventProc
{
	/* 00 */ PROC_HEADER;
	/* 2C */ EventScr const *script_start;  // 标签查找 / Jump 的基准
	/* 30 */ EventScr const *script;        // 当前 pc
	/* 34 */ void (*on_skip)(void);         // 被跳过时调（EvtFuncOnSkip 设置）
	/* 38 */ void (*on_idle)(struct EventProc *);  // 每帧等待回调（等待状态）
	/* 3C */ struct UnitInfo const *unit_info;
	/* 40 */ i32 msg_param;                 // 供模板脚本填的「消息」
	/* 44 */ i8 background;                 // -1 = 没有背景，>=0 = 当前背景号
	/* 45 */ bool8 no_map;                  // 地图层已撤掉（跳过 / 世界地图）
	/* 46 */ u8 flags;                      // EVENT_FLAG_*
	/* 48 */ u16 sleep_duration;            // EvtSleep / 关框动画
	/* 4A */ i16 cmd_short;                 // 命令自己的临时槽（打斗等）
	/* 4C */ u8 cmd_byte;                   // 命令自己的临时槽（高亮 id 等）
	/* 50 */ i32 money_param;               // 模板脚本：钱
	/* 54 */ u16 iid_param;                 // 模板脚本：道具
	/* 56 */ u8 pid_param;                  // 模板脚本：人
	/* 57 */ u8 map_change_param;           // 模板脚本：地图变更 id
};
```

`EventScr` 是 `uptr`（`include/event.h`），脚本就是 `u32[]`：

```
脚本 = { 指令字, 参数0, 参数1, ... , 指令字, 参数... , EVT_CMD_END }
```

每条指令的参数个数由 `gEventCmdInfoTable[cmd].size` 决定（`size` 含指令字本身），
执行完一条后 `proc->script = proc->script - 1 + size`（`event.c`）。
多参数的打包宏 `_EvtParams2` / `_EvtParams4` 见 `include/eventscript.h`。

### 1.2 `ProcScr_Event`（`event.c`）

```c
struct ProcScr CONST_DATA ProcScr_Event[] = {
	PROC_MARK(PROC_MARK_6),
	PROC_ONEND(Event_OnEnd),          // UnlockGame()

	PROC_CALL(Event_OnInit),          // LockGame()；on_idle = NULL

PROC_LABEL(0),                        // ← Event_RestartFromQueued 的回来点
	PROC_REPEAT(Event_MainLoop),      // 跑脚本
	PROC_REPEAT(Event_WaitForFaceEnd),// 等头像淡出
	PROC_YIELD,

	PROC_CALL(Event_ResetText),       // 恢复字体/窗口框
	PROC_YIELD,

	PROC_CALL(Event_RestartFromQueued),// 队列里还有脚本？Goto(0)
	PROC_CALL(Event_MaybeEndMapMain),  // ENDMAPMAIN → EndMapMain()
	PROC_END,
};
```

mark 是 `PROC_MARK_6`，所以 `IsEventRunning()`（`event.c`）=
`FindMarkedProc(PROC_MARK_6) != NULL`；`KillTalkAndEvent()`（`event.c`）按
mark 6 / `PROC_MARK_EVENT_ANIM` / `PROC_MARK_5` 批量砍。

## 2. 启动与队列

```c
ProcPtr StartEvent(EventScr const *script)                        // 实现见 event.c
    → StartEventInternal(script, PROC_TREE_3)
ProcPtr StartEventLocking(EventScr const *script, ProcPtr parent) // 实现见 event.c
    → StartEventInternal(script, parent)
```

`StartEventInternal`（`event.c`）的三件事：

1. **已在跑就排队**：`FindProc(ProcScr_Event)` 命中 → 写 `gEventScriptQueue[]`
   （`src/Common/sys/iwram-data.c`，容量 8）并返回现有 proc；
2. **parent < 8 当树号**（`SpawnProc`），否则当 proc 用 `SpawnProcLocking` 锁住调用者；
3. 初始化 `script_start` / `script` / `on_idle` / `on_skip` / `flags` / `background = -1`，
   然后看脚本**第一条**是不是 `EvtNoSkip` / `EvtNoSkipNoTextSkip`，是就提前执行掉
   （这样「被跳过」的事件在开头就能锁住跳过开关）。

队列在事件结束前由 `Event_RestartFromQueued()`（`event.c`）消费：
`gEventScriptQueueIt--` → 取脚本 → 清 `EVENT_FLAG_SKIPPED` → `Proc_Goto(proc, 0)` 回到主循环。
所以**同一时刻只有一个 EventProc**，连续触发的多个事件会依次播放。

## 3. 主循环 `Event_MainLoop`（`event.c`）

每帧按顺序：

```
1. 字幕帮助 / 地图淡入淡出在跑        → return（事件暂停）
2. 按 START 且 Event_SkipAllowed()    → 跳过：on_skip()、置 SKIPPED、撤地图、锁 PROC_MARK_5，return
3. sleep_duration != 0                → 减一，return
4. on_idle 非空                       → 调用它，return（这是「等待某件事」的统一出口）
5. while (TRUE) 逐条执行：
     cmd = *script++;
     result = gEventCmdInfoTable[cmd].func(proc);
     JUMPED  → continue（pc 已被命令改写）
     REPEAT  → script--（回到本条），return
     否则 script = script - 1 + size；result == YIELD 则 return
```

### 3.1 四种返回值

| 返回值 | 含义 | pc 变化 | 本帧 |
|---|---|---|---|
| `EVENT_CMDRET_CONTINUE` | 命令完成，继续下一条 | 前进到参数之后 | 继续 while |
| `EVENT_CMDRET_JUMPED` | 命令自己改了 pc（Goto / Jump / Func 内跳转） | 已由命令改写 | 继续 while |
| `EVENT_CMDRET_YIELD` | 等一帧（或等锁） | 前进到参数之后 | 结束 |
| `EVENT_CMDRET_REPEAT` | 本条**没做完**，下帧重来 | 退回本条 | 结束 |

**易错点**：`YIELD` 之后 pc 已经前进，下帧从**下一条**开始；
要「每帧重试本条」必须 `REPEAT`（`EvtCmd_Stop` 就是「永远 REPEAT」，把事件钉死）。

### 3.2 `on_idle`：等待的标准写法

命令先副作用（起子 proc / 起动画 / 起对话），再把 `proc->on_idle` 设成一个「条件检查函数」并
返回 `YIELD`；之后每帧 `Event_MainLoop` 调它，条件满足就 `on_idle = NULL`，脚本继续。

| 回调 | 位置 | 等什么 |
|---|---|---|
| `EventTalkWait` | `event.c` | 对话结束 / 被解锁（跳过时 `EndTalk()`） |
| `EventUnitLoadWait` | `event.c` | 部队刷出的移动动画结束 |
| `EventMovementWait` | `event.c` | `EvtMoveWait`：所有 Mu 结束 |
| `EventFlashCursorWait` | `event.c` | 闪烁光标 proc 结束 |
| `EventRemoveDisplayedWait` | `event.c` | 单位死亡演出结束 |
| `EventFadeFromSkipWait` | `event.c` | 跳过中点 `EvtNoSkip` 后的淡入 |
| `EventScriptedBattleWait` | `event.c` | 脚本战斗：等游戏锁回落到命令开始时的值 |
| `EventWmZoomWait` | `event.c` | 世界地图缩放结束 |
| `EventWmRemoveHighlightWait` | `event.c` | 指定高亮淡出完 |
| `EventWmRemoveHighlightsWait` | `event.c` | 两侧高亮都淡出完 |

## 4. 跳过（START）机制

`Event_SkipAllowed()`（`event.c`）：已跳过 / `EVENT_FLAG_DISABLESKIP` / 战斗播放中
（`IsBattleDeamonActive()`）任一为真就不允许。

允许时（`event.c`）：

```c
if (proc->on_skip) proc->on_skip();
proc->flags |= EVENT_FLAG_SKIPPED;

if (!IsTalkDebugActive()) {
	proc->no_map = TRUE;
	if (WmSpriteExists()) Event_ClearTextOnSkip(proc);      // 世界地图：直接清
	else                  Event_DarkenThenFunc(Event_ClearTextOnSkip, proc); // 先压暗再清
}
Proc_LockEachMarked(PROC_MARK_5);
```

`Event_ClearTextOnSkip()`（`event.c`）：清淡入淡出、砍对话 proc、恢复 Mu 速度。
`Event_DarkenThenFunc()`（`event.c`）用 `ProcScr_DarkenThenFunc` 把屏幕压到全暗再执行回调。

**跳过之后，命令自己的 `if (proc->flags & EVENT_FLAG_SKIPPED)` 分支决定怎么退化**，
常见是 `CONTINUE`（不演出，直接往下走），少部分是 `YIELD`（`EvtSleep`、`EvtEnd`、`EvtWmEnd`）。

跳过开关：

| 宏 | 效果 |
|---|---|
| `EvtNoSkip` | 置 `DISABLESKIP`；若当前已被跳过，清 `SKIPPED`、重建系统图形、`on_idle = EventFadeFromSkipWait` 淡回 |
| `EvtNoSkipNoTextSkip` | 同上再置 `DISABLETEXTSKIP`（对话里的文本跳过也禁用） |
| `EvtYesSkip` | 两个 flag 都清掉 |

另外两条与「跳过」相关但不是 flag 的命令：

- `EvtClearSkip`：若当前是跳过状态，起 `ProcScr_SceneEndFade` 收尾（世界地图/背景残留）；
- `EvtFuncOnSkip(f)`（`event.c`）：**只把 f 存进 `on_skip`，不当场调用**。

## 5. 命令详解（按类别）

> 指令 id 见 `include/eventscript.h`，参数个数见 `include/event.h` 的 `_EventCmds`，
> 表本体在 `event.c`。

### 5.1 流程控制

| 命令 | 行为 |
| --- | --- |
| `EvtEnd` | `Proc_Break()`（清掉主循环的 repeat）→ 若跳过中且有 Face，`ClearTalk()`；否则 `EventClearTalkDisplayed()`（有头像就淡出并睡 8 帧） |
| `EvtKill` | 直接转调 `EvtCmd_End` |
| `EvtStop` | 返回 `REPEAT`，事件永久停在这里 |
| `EvtLabel` | `CONTINUE`（仅作为跳转目标存在） |
| `EvtGoto` | 调 `EventGotoLabel()`：**从 `script_start` 线性扫**到 `EVT_CMD_END`，找 `LABEL + id`，命中就 `script = label + size` 并 `JUMPED`；找不到则 `YIELD`（跳转被忽略，脚本从下一条继续） |
| `EvtJump` | 换脚本：`script = script_start = 新脚本`，`JUMPED`（**label 查找范围也随之改变**） |
| `EvtFunc` | 调 `f(proc)`；若 f 改了 `proc->script` 就返回 `JUMPED`，否则 `CONTINUE` |
| `EvtFuncUntil` | 每帧调 f，返回 TRUE 才继续（否则 `REPEAT`） |
| `EvtFuncWhile` | 每帧调 f，返回 TRUE 就 `REPEAT` |
| `EvtGotoIf*` | 条件跳转，全部走同一种「线性扫 LABEL」逻辑；**找不到 label 时返回 `YIELD`**（本帧停下，但 pc 已越过这条命令，等于这次跳转被静默忽略） |
| `EvtSleep(n)` | `sleep_duration = n-1`，`YIELD`；跳过时直接 `YIELD` |

> 条件跳转里 `EvtGotoIfNotFunc` / `EvtGotoIfFunc` 的 f 是 `bool fn(struct EventProc *)`；
> `EvtGotoIfSkipped` 看 `EVENT_FLAG_SKIPPED`；`EvtGotoIfFlag/NotFlag` 看旗标；
> `EvtGotoIfActive(pid)` 看 `gActiveUnit->pinfo->id`。

### 5.2 对话与背景

| 命令 | 行为 |
| --- | --- |
| `EvtTalk` | 清 `TEXTSKIPPED`、跳过则 `CONTINUE`；`InitTalk(0x80,2,TRUE)` + `StartTalkMsg(1,1,msg)`，`on_idle = EventTalkWait`，`YIELD` |
| `EvtTalkMore` | 续接同一对话框（不重新 `InitTalk`）；若文本已被手动跳过则 `CONTINUE` |
| `EvtTalkAuto` | 用 `proc->msg_param` 开框（模板脚本用） |
| `EvtTalkContinue` | `ResumeTalk()` 继续上次的对话（`EvtTalkMore` 之后的「按键继续」） |
| `EvtClearTalk` | 有背景 → 走背景淡出 proc 后置 `background = -1`；否则直接清框 |
| `EvtDisableAutoClear` | 置 `NOAUTOCLEAR`：`EvtEnd` / `Event_WaitForFaceEnd` 不再自动清对话 |
| `EvtBackground` / `EvtBackgroundMore` | 切背景图；首次（`background == -1`）`LockBmDisplay()` + `LockMus()`；`More` 版不清屏直接叠 |

`DisplayBackground()` 用 `gBackgroundTable[]`（`include/event.h`）取
`{img, tsa, pal}`。

### 5.3 相机、移动、部队

| 命令 | 行为 |
| --- | --- |
| `EvtCamera` / `EvtCameraUnit` | 跳过或无地图时直接改 `gBmSt.camera` + `RenderMap()`；否则 `CameraMoveWatchPosition(proc,…)`（起相机 proc，锁住事件） |
| `EvtMove` / `EvtMoveUnit` | 找单位 → `TryMoveUnit()` 逻辑移动；可演出时用 Mu（`DisplayMovement()`），否则瞬移；`UNITCAM` 打开时相机先跟过去 |
| `EvtMoveScript` / `EvtMoveUnitScript` | 同上，但移动脚本由脚本给出（`MOVE_CMD_*` 序列） |
| `EvtMoveUnitNextTo(pid, pid_to)` | 移到目标单位相邻格 |
| `EvtMoveWait` | `!MuExistsActive()` 才继续（`EventMovementWait`） |
| `EvtLoadUnits(info)` | 按 `struct UnitInfo` 数组刷部队；红蓝阵营通用（`unit_info`、`FakeLoadUnit`、`LoadUnitWrapper`） |
| `EvtLoadUnitsParty(info)` | 蓝方按编成空位分配，`GetNextAvailableBlueUnitId()` |
| `EvtUnitCameraOn/Off` | 置/清 `EVENT_FLAG_UNITCAM` |

### 5.4 世界状态

| 命令 | 要点 |
| --- | --- |
| `EvtSetFlag` / `EvtClearFlag` | `SetFlag` / `ClearFlag` |
| `EvtGiveItem` | `iid == 0` 用 `proc->iid_param`（模板脚本）；`StartGiveItem()` 起加锁 proc（popup → 真给） |
| `EvtGiveItemTo` | `pid == 0` 用 `proc->pid_param` |
| `EvtGiveMoney` | 只有蓝方真加钱，然后 popup（`StartPopup_080120D0`） |
| `EvtMapChange` / `EvtMapChangePosition` | 改地图（村庄/宝箱/门），`id == -1` 时用 `proc->map_change_param` |
| `EvtChangeFaction` | 改单位阵营 |
| `EvtFlashCursor*` / `EvtPutCursor` / `EvtRemoveCursor` | 光标点/闪烁；闪烁用 `ProcScr_FlashCursor` |
| `EvtRemoveUnit` / `EvtRemoveUnitDisplayed` | 删除单位；带演出版会起死亡动画并等 |
| `EvtSetAi` / `EvtSetAiPosition` | 改 AI 三字节 |
| `EvtSetBgm` / `EvtOverrideBgm` / `EvtRestoreBgm` / `EvtFadeBgmOut` / 音量 / `EvtPlaySe` | 音乐与音效；跳过时大部分直接 `CONTINUE` |
| `EvtWeather` | 起 `ProcScr_WeatherChangeFade`（加锁），淡完后 `DoChangeWeather()` |

### 5.5 画面与章节流程

| 命令 | 要点 |
| --- | --- |
| `EvtFadeToBlack/FromBlack/ToWhite/FromWhite` | `StartLockingFade*`，锁住事件直到淡完；跳过时 `CONTINUE` |
| `EvtExitMap` / `EvtEnterMap` | 亮/暗 + 单位退场/入场 (`Event_SetExitMap` / `Event_SetEnterMap`) |
| `EvtFightScript` | **脚本战斗**：把 `BattleHit` 数组灌进战斗系统、起动画；`cmd_short = GetGameLock()` 记录起始锁计数，`on_idle = EventScriptedBattleWait`，并把 proc mark 改成 `PROC_MARK_EVENT_ANIM`，战斗结束后改回 `PROC_MARK_6` |
| `EvtNextChapter(n)` | `SetNextChapter(n)` + `SetNextGameAction(GAME_ACTION_1)` + 置 `EVENT_FLAG_ENDMAPMAIN` + 淡黑 |
| `EvtGameEnd` | `SetNextGameAction(GAME_ACTION_2)` + 置 `EVENT_FLAG_ENDMAPMAIN` |
| `EvtSetMap(ch, x, y)` | 原地换章：`gPlaySt.chapter = ch` → `JumpToChapterDirectly()` → 相机定位 → 重画 |

### 5.6 世界地图（细节见 `../../worldmap/docs/worldmap.md`）

| 命令 | 调用的 WM API |
| --- | --- |
| `EvtWmStart` | `StartWorldMap()` + `SetFaceConfig(gWmEventFaceConfig)` + `StartWmSprite()` + `StartWmZoomIntro(proc)` + `PlayWmIntroBGM()` |
| `EvtWmEnd` | `StartSlowLockingFadeToBlack(proc)`，置 `no_map` |
| `EvtWmZoomTo` / `EvtWmZoomBack` | `StartWmZoomTo/Back` + `on_idle = EventWmZoomWait`（`ZoomTo` 还会 `func_fe6_0809347C` 让精灵层跟着缩放） |
| `EvtWmPutFace` / `RemoveFace` / `MoveFace` | `ProcScr_WmEventShowFace/HideFace/MoveFace` |
| `EvtWmTalk` / `TalkBoxTop` / `TalkBoxBottom` / `TalkBoxRemove` | 世界地图对话框 |
| `EvtWmPutArrow` | `DisplayWmArrow(id, color)`（按 `gWmArrowConf` 的坐标） |
| `EvtWmPutHighlight` / `Remove*` / `RemoveBoth` | `StartWmHighlight(nation, id)` / `WmHighlightFadeOut()`，Remove 版会把 `on_idle` 挂到淡出完成 |
| `EvtStartWmDot` / `RemoveDot` | `StartWmDot/EndWMDot`（槽位 2 个） |
| `EvtWmPutFlag` / `RemoveFlag` | `StartWmFlag/EndWmFlag`（槽位 4 个） |
| `EvtWmPutMapText` / `RemoveMapText` | `StartWmMapText/EndWmMapText`（槽位 2 个） |
| `EvtWmNop54/55` | 空实现（占位，保持指令表对齐） |

### 5.7 参数模板（`*_param`）

`EvtGiveItem(0)` / `EvtGiveMoney(0)` / `EvtMapChange(-1)` 这种「参数写 0」不是真给 0，而是
**模板脚本**：调用方先 `StartEvent(EventScr_Item)`，再往返回的 proc 里填参数：

```c
void StartGiveItemEvent(u16 iid)        // 实现见 event.c
{
	struct EventProc *proc = StartEvent(EventScr_Item);
	proc->iid_param = iid;
}
```

同理 `StartGiveMoneyEvent`（`money_param`）、`StartMapChangeEvent`（`map_change_param`）、
`StartChestItemEvent`（`iid_param + map_change_param`）、`StartChestMoneyEvent`。
模板脚本本体在 `event.c` 尾部（`EventScr_Item` / `EventScr_Money` / `EventScr_MapChange` 等，
文件末尾）。

## 6. 结束与清理链

```
EvtEnd / EvtKill
  ├─ Proc_Break()：清掉主循环的 repeat
  ├─ 跳过中：有 Face 就 ClearTalk()
  └─ 否则 EventClearTalkDisplayed()：有头像 → 淡出 + 睡 8 帧
        ↓（脚本继续）
Event_WaitForFaceEnd      没有头像（或 NOAUTOCLEAR）就 Break
PROC_YIELD
Event_ResetText           恢复系统字体/窗口框（NOAUTOCLEAR 时跳过）
PROC_YIELD
Event_RestartFromQueued   队列非空 → 取下一个脚本，Goto(0) 重新开始
Event_MaybeEndMapMain     EVENT_FLAG_ENDMAPMAIN → EndMapMain()
PROC_END → Event_OnEnd    UnlockGame()
```

`EndMapMain()` 之后 GameController 的脚本才继续（见
[../../gameflow/docs/gamecontroller.md](../../gameflow/docs/gamecontroller.md) §5.5），
所以「章节结束」在事件层面就是一条 `EvtNextChapter` / `EvtGameEnd`。

## 7. 指令表（新增命令要改的地方）

| 位置 | 内容 |
|---|---|
| `include/eventscript.h` | `EVT_CMD_*` id 枚举（顺序即编号） |
| `include/eventscript.h+` | `EvtXxx()` 宏（打包参数） |
| `include/event.h` `_EventCmds` | `[EVT_CMD_X] = { 处理函数, 参数个数+1 }` |
| `event.c` | `gEventCmdInfoTable[]`（展开 `_EventCmds`） |
| `include/event.h+` | `EvtCmd_Xxx` 声明 |

加一条命令最少动四处：id、宏、`_EventCmds`、`EvtCmd_Xxx` 实现；**参数个数写错会直接跑飞**
（VM 靠它算下一条的位置）。

## 8. 陷阱清单

1. **`size` 必须含指令字本身**：`EvtSleep` 是 2（指令 + 时长），`EvtFightScript` 是 5。
2. **跳过分支必须显式处理**：新增演出命令若在 `SKIPPED` 时还去等 proc，就会卡住。
3. **`EvtJump` 会同时改 `script_start`**：跳到的新脚本里 `EvtLabel` 才能被 `EvtGoto` 找到。
4. **`EventGotoLabel` 找不到 label 时返回 `YIELD`**，脚本会停在原地每秒重试——写错 label 的表现是「卡住」而不是报错。
5. **事件是 `LockGame()` 的**：事件期间 tree 2（地图/玩家阶段）不跑；用 `StartEvent`（parent 传树号）
   还是 `StartEventLocking`（parent 传 proc）决定调用者是否也被锁。
6. **`EvtFunc` 里改 pc 是被允许的**（返回值 `JUMPED`），`EvtFunc` 内不要假设脚本会继续往下走。

# Event 触发层（eventinfo.c）

源码：`src/Common/event/eventinfo.c`
数据：`gameinfo/chapterinfo/events/chN.c`、`gameinfo/chapterinfo/event_scripts/*.c`、
`src/Common/event/eventinfo_data.c`
头文件：`include/eventinfo.h`、`include/chapterevents.h`、`include/chapterinfo.h`

这份文档讲**触发层**：`EventListScr` 列表怎么编码、怎么被扫描、每个系统在什么时机调哪个
`Check*` / `StartAvailable*`。解释器见 [event-engine.md](event-engine.md)。

---

## 1. 数据结构

### 1.1 `struct EventInfo`（`include/eventinfo.h`）

```c
struct EventInfo
{
	/* 00 */ EventListScr const *list_script;  // 当前扫到的列表项（会前进）
	/* 04 */ void const *script;               // 命中后要跑的 EventScr
	/* 08 */ u32 flag;                        // 命中后要置的旗标（事件一次性）
	/* 0C */ u32 tile_command;                // 地形事件类型（TILE_COMMAND_*）
	/* 10 */ u32 given_money;                 // 宝箱/村庄的钱，或 EVENT_MONEY_MAPCHANGE
	/* 14 */ u32 given_iid;                   // 宝箱/商店的道具
	/* 18 */ i8 x_location, y_location;       // 调用方填：所在格
	/* 1A */ u8 pid_a, pid_b;                 // 调用方填：对话/支援的两个人
};
```

调用者只填「输入字段」（位置 / 两人 / 列表指针），`SearchAvailableEvent` 填「输出字段」。

### 1.2 `EventListScr` 的编码

`typedef uptr EventListScr`（`include/eventinfo.h`），列表项是 3 个字的定长记录
（`END` 除外）：

```
word0 = 低 16 位「列表指令 id」，高 16 位「命中后要置的旗标」
word1 = 事件脚本地址（或商店货单 / EVENT_NOSCRIPT）
word2 = 参数（最多 4 个字节，用 EvtList/Turn/Tile 宏打包）
```

拆包就是 `eventinfo.c` 那组本地宏（注释里写着 TODO：本该挪到公共头）：

```c
#define EVT_CMD_LO(cmd) ((cmd) & 0x0000FFFF)
#define EVT_CMD_HI(cmd) (((cmd) & 0xFFFF0000) >> 16)
#define EVT_CMD_B1(cmd) ((cmd) & 0xFF)            // 第 1 字节
#define EVT_CMD_B2(cmd) (((cmd) & 0xFF00) >> 8)   // 第 2 字节
#define EVT_CMD_B3(cmd) (((cmd) & 0xFF0000) >> 16)
#define EVT_CMD_B4(cmd) (((cmd) & 0xFF000000) >> 24)
```

### 1.3 `gEventListCmdInfoTable`（`eventinfo.c`）

| id | 宏 | 长度（字） | 命中条件 |
|---|---|---|---|
| `EVT_LIST_CMD_END` | `EvtListEnd` | 1 | 列表结束（返回 TRUE，`script == NULL` → 扫描失败） |
| `EVT_LIST_CMD_FLAG` | `EvtListFlag(f, scr, flag)` | 3 | `CheckFlag(flag)` |
| `EVT_LIST_CMD_TURN` | `EvtListTurn(f, scr, turn, turn_max, faction)` | 3 | `gPlaySt.turn` 在 `[turn, turn_max]`（`turn_max == 0` 表示只匹配单回合）且 `gPlaySt.faction` 相同 |
| `EVT_LIST_CMD_TURN_HARD` | `EvtListTurnHard(...)` | 3 | 额外要求 `PLAY_FLAG_HARD` 且 `!FLAG_2` |
| `EVT_LIST_CMD_TALK` | `EvtListTalk(f, scr, pid_a, pid_b)` | 3 | `info->pid_a/pid_b` 与列表项一致 |
| `EVT_LIST_CMD_TILE` | `EvtListTile(f, scr, x, y, cmd)` | 3 | 坐标一致；命中后填 `tile_command` |
| `EVT_LIST_CMD_TILE_MAPCHANGE` | `EvtListTileMapChange(...)` | 3 | 同 TILE，且把 `given_money` 置成 `EVENT_MONEY_MAPCHANGE` |
| `EVT_LIST_CMD_CHEST` | `EvtListChest(f, iid, money, x, y, cmd)` | 3 | 坐标一致；`script = EVENT_NOSCRIPT`，道具/钱直接写进 `given_*` |
| `EVT_LIST_CMD_DOOR` | `EvtListDoor(...)` | 3 | 坐标一致 |
| `EVT_LIST_CMD_DRAWBRIDGE` | `EvtListDrawbridge(...)` | 3 | 坐标一致 |
| `EVT_LIST_CMD_SHOP` | `EvtListShop(f, items, x, y, cmd)` | 3 | 坐标一致；`SECRET` 商店还要求身上有会员卡 |
| `EVT_LIST_CMD_AREA` | `EvtListArea(f, scr, x1, y1, x2, y2)` | 3 | `gActiveUnit` 在矩形内（**用当前行动单位，不是光标**） |
| `EVT_LIST_CMD_AREA_HARD` | `EvtListAreaHard(...)` | 3 | 额外要求困难模式 |
| `EVT_LIST_CMD_FUNC` | `EvtListFunc(f, scr, func)` | 3 | 调 `func(&info)`，可用于任意自定义条件 |

> 注意 `SearchAvailableEvent` 在命中但 `script == NULL` 时直接停止扫描（`eventinfo.c`），
> 这是给 `EVT_LIST_CMD_END` 用的；而 `EVENT_NOSCRIPT`（`= 1`，`include/eventinfo.h`）
> 表示「只置旗标，不跑脚本」，两者不要混。

## 2. 扫描算法

```c
struct EventInfo *SearchAvailableEvent(struct EventInfo *info)     // 实现见 eventinfo.c
{
	info->script = NULL;
	info->flag = 0;

	for (;;) {
		int cmdid = EVT_CMD_LO(info->list_script[0]);

		if (!CheckFlag(EVT_CMD_HI(info->list_script[0]))) {          // 该条还没用过
			if (gEventListCmdInfoTable[cmdid].func(info) == TRUE) {
				if (info->script != NULL)
					return info;
				break;                                                // 命中 END
			}
		}

		info->list_script += gEventListCmdInfoTable[cmdid].length;    // 下一条
	}

	return NULL;
}
```

三个要点：

1. **「事件一次性」靠 `word0` 高位旗标**：命中后 `StartEventFromInfo` 会 `SetFlag`，
   下次扫描时 `CheckFlag(Hi(word0))` 为真就跳过这一条。旗标写 0 表示**可重复触发**。
2. `SearchNextAvailableEvent()`（`eventinfo.c`）先前进一条再扫，用于「一次把同回合的
   事件全部起掉」。
3. 输入字段（`x_location` / `pid_a` 等）**必须由调用方先填好**；没填就是 0，会误命中
   「坐标 0,0」之类的条目。

## 3. 触发点（谁在什么时候扫哪个列表）

| 触发点 | 位置 | 扫描的列表 | 说明 |
|---|---|---|---|
| 回合事件 | `bm.c` `BmMain_ChangePhase` | `event_list_turn` | `CheckAvailableTurnEvent()`（`eventinfo.c`）只问有没有；有则 `StartAvailableTurnEvents()` 起**全部**同回合事件 |
| 对话事件 | `action/vanilla-action.c`、`ai/source/ai_perform.c` | `event_list_talk` | `StartAvailableTalkEvent(pid_a, pid_b)` |
| 支援对话 | `src/Core/BwlSupport/support.c` | 支援表 `gSupportTalkList` | `StartAvailableSupportEvent(pid_a, pid_b, level)`，按 C/B/A 查 `msg_talk_c/b/a` |
| 地形事件 | `action/vanilla-action.c`、`ai/source/ai_perform.c`、`menu/mapmenu.c` | `event_list_tile` | `GetAvailableTileEventCommand()` 问类型，`StartAvailableTileEvent()` 执行 |
| 宝箱 | `item-sys/source/itemaction.c` | `event_list_tile` | `StartAvailableChestTileEvent()` |
| 门 / 吊桥 | `item-sys/source/itemaction.c`、`manim/manim.c` | `event_list_tile` | `StartAvailableDoorTileEvent()` / `StartAvailableBridgeTileEvent()` |
| 移动事件 | `playerphase.c` `StartAvailableMoveEvents`、`manim/masseffect.c` | `event_list_move` | `CheckAvailableMoveEvent()` / `StartAvailableMoveEvent()`，输入是当前单位的 `x/y` |
| 胜利事件 | `playerphase.c`、`ai/source/ai_perform.c` | `ChapterEventInfo::event_script_victory` | 见 §5 |
| 地图菜单 | `playerphase.c`（`StartAvailableMapMenuEvent`）、`menu/mapmenu.c` | 教学专用列表 | 教学章才有副作用 |
| 教程动作选择 | `playerphase.c` | `EventListScr_Tutorial_ActionSelect`（`ch0.c`） | `StartAvailableActionSelectEvent()` |
| 移动确认 | `playerphase.c` | — | `CheckAvailableMoveSelectConfirmEvent()` 目前恒 `FALSE` |

> 注意 `CheckAvailable*` 与 `StartAvailable*` 是**成对但分开**的：前者只判断，后者才真正
> `StartEvent`。调用点通常写成「检查 → 起事件 → `return` 或者继续」，例如
> `playerphase.c` 的 `StartAvailableMoveEvents()`。

## 4. 地形事件的分派

`StartAvailableTileEvent()`（`eventinfo.c`）在扫描命中后按 `info.tile_command` 分派：

| `TILE_COMMAND_*` | 行为 |
|---|---|
| `VISIT` / `SEIZE` | `StartEventFromInfo()`；若 `given_money == EVENT_MONEY_MAPCHANGE` 再补一个地图变更（fallthrough 到 PILLAGE） |
| `PILLAGE` | `StartMapChangeEvent(GetMapChangeIdAt(x, y))` + `DisableEventSkip()` |
| `DOOR` / `BRIDGE` | `EVENT_NOSCRIPT` → 直接地图变更 + 置旗标；否则跑脚本；最后关跳过 |
| `CHEST` | `given_iid == 0` → 地图变更 + 跑脚本；否则走 `StartChestItemEvent` / `StartChestMoneyEvent`；置旗标、关跳过 |
| `ARMORY` / `VENDOR` | `StartArmoryScreenOrphaned()` / `StartVendorScreenOrphaned()`（`info.script` 是货单） |
| `SECRET` | `StartSecretShopScreenOrphaned()` |
| `SHOP_UNK` / `NONE` | 空实现（`asm("nop")`，保持原 ROM 行为） |

配套的 `CheckAvailable*TileEvent` 只是一层「当前格是不是这类事件」的封装
（例如 `CheckAvailableVisitTileEvent` / `CheckAvailableDoorTileEvent`）。

## 5. 章节胜利

```c
bool CheckChapterVictory(void)                 // 实现见 eventinfo.c
{
	if (gPlaySt.chapter == CHAPTER_FINAL && CheckFlag(FLAG_114))  // 终章：Boss 已死
		SetFlag(FLAG_3);

	return CheckFlag(FLAG_3);                  // 通关旗标
}

void StartChapterVictoryEvent(void)            // 实现见 eventinfo.c
{
	if (!CheckFlag(FLAG_3)) return;

	if (chapter == FINAL) { if (IsBossDefeated()) StartEvent(event_script_victory); }
	else                  { if (CheckAvailableVictoryEvent()) StartEvent(event_script_victory); }
}
```

- `playerphase.c` 在 `PlayerPhase_FinishAction()` 里调用 `CheckAvailableVictoryEvent()` +
  `StartAvailableVictoryEvent()`，之后 `Proc_Goto(L_PLAYERPHASE_8)`；
- 胜利脚本自己负责 `EvtNextChapter` / `EvtGameEnd`，于是事件尾部
  `Event_MaybeEndMapMain()` → `EndMapMain()` 把战场收掉（见 [event-engine.md](event-engine.md) §6）。

## 6. 数据放在哪

```
gameinfo/chapterinfo/
├── chapterinfo_data.c        ChapterInfoTable[] —— .asset_event_info / .asset_event_info_wm
├── chapterinfo_assets.c      gpChapterAssets[]  —— PLIST_* → 真实数据指针
├── events/chN.c              每章：UnitInfo_* / EventListScr_* / EventScr_* / ChapterEventInfo_ChapterN
└── event_scripts/*.c         每章：开场 / 胜利 / 败北等长脚本
```

取用路径：

```c
GetChapterInfo(chapter)->asset_event_info        // → PLIST_CHn_EVENT
  gpChapterAssets[PLIST_CHn_EVENT]               // → struct ChapterEventInfo
GetChapterEventInfo(chapter)                     // 实现见 chapterinfo.c
  → &ChapterEventInfo_ChapterN
      .event_list_turn / .event_list_talk / .event_list_tile / .event_list_move
      .units_red / .units_blue
      .event_script_victory
```

一个典型章节文件（`gameinfo/chapterinfo/events/ch1.c`）：

```c
static EventListScr const EventListScr_Chapter1_Turn[] = {
	EvtListTurn(0, EventScr_Chapter1_Opening, 1, 0, FACTION_BLUE)
	EvtListTurn(FLAG_CHAPTER1_TURN1, EventScr_Chapter1_FirstRedTurn, 1, 0, FACTION_RED)
	...
	EvtListEnd
};

struct ChapterEventInfo const ChapterEventInfo_Chapter1 = {
	.event_list_turn = EventListScr_Chapter1_Turn,
	.event_list_talk = EventListScr_Chapter1_Talk,
	.event_list_tile = EventListScr_Chapter1_Tile,
	.event_list_move = EventListScr_Chapter1_Move,
	.units_red = UnitInfo_Chapter1_RedDummy,
	.units_blue = UnitInfo_Chapter1_BlueA,
	.event_script_victory = EventScr_Chapter1_Victory,
};
```

世界地图开场脚本走另一条线：`chapterinfo->asset_event_info_wm` →
`gpChapterAssets[...]` → `EventScr_Wm_ChN`（`src/Common/worldmap/worldmap_eventscr.c`），
由 `StartWmEvent()` 启动（见 [../../worldmap/docs/worldmap.md](../../worldmap/docs/worldmap.md)）。

## 7. 辅助判定函数

| 函数 | 用途 |
|---|---|
| `EvtListCmd_*` | 列表项条件 |
| `EventInfoCheckTalk` | 只比较 pid 对（某些自定义 `EvtListFunc` 会用它） |
| `CheckActiveUnitArea` | `gActiveUnit` 是否在矩形内 |
| `CheckAnyBlueUnitArea` / `CheckAnyRedUnitArea` | 任意蓝/红单位是否在矩形内（跳过死者） |
| `Chapter6_CheckNoBlueInSouth` 等章节专用判定 | 各章 `EvtListFunc` 的目标函数 |
| `evt` 变量 | `EvtListFunc` 传入的 `EventInfo *`，函数可以读 `list_script` 里的参数（多用 `EVT_CMD_B1..B4`） |

## 8. 战斗对话（`eventinfo_data.c`）

| 表 | 结构 | 用途 |
|---|---|---|
| `gBattleTalkList` | `struct BattleTalkEnt` | 角色专属战斗对话（pid + 章节 + msg + flag） |
| `gBattleTalkExtList` | `struct BattleTalkExtEnt` | 带额外条件的战斗对话（Boss、终章等） |
| `gTriangleAttackTalkList` | `struct BattleTalkEnt` | 三角攻击对话 |

这些表不进 `EventListScr`，由战斗系统（`BattleSys`）直接扫描。

## 9. 注意点与已知缺口

1. **`CheckAvailableMoveSelectConfirmEvent()` 恒 `FALSE`**（`eventinfo.c`）：
   所以移动确认事件（`ACT_EVENT`）走不到，`StartAvailableMoveSelectConfirmEvent()` 同样空转。
2. **`CheckAvailableActionSelectEvent()` 只看教学章**（`eventinfo.c`），
   其余章节的动作选择不会触发事件。
3. **`EvtListCmd_ItemChest` 里 `given_money` 被赋值两次**（`eventinfo.c`）：
   先写 `money = EVT_CMD_B4(...)`，随后又被 `info->given_money = EVT_CMD_HI(info->list_script[1])`
   覆盖，前者是死赋值。改这块要对照原 ROM 行为。
4. **`AREA` 用的是 `gActiveUnit`**，不是光标位置；在非玩家阶段调用要自己保证
   `gActiveUnit` 有效。
5. **`SearchAvailableEvent` 每个调用点都会从头扫列表**，`CheckAvailable*` 被高频调用
   （每帧）时列表长的章节会有开销；写 `EvtListFunc` 时别做重活。
6. `gSupportTalkList` 等支援表由 `src/Core/BwlSupport/support.c` 扫描，
   与 `event_list_talk` 是两套机制（一个是「两人对话脚本」，一个是「支援等级对话」）。

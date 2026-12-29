# Event 触发层（eventinfo.c）

源码：`src/Common/event/eventinfo.c`；数据在 `gameinfo/chapterinfo/` 下；
头文件 `include/eventinfo.h`、`include/chapterevents.h`、`include/chapterinfo.h`。
解释器见 [event-engine.md](event-engine.md)。

> 约定：用函数 / 结构 / 宏的名字定位，不写「文件:行号」。

---

## 0. 一页纸

- 每章有一张 `ChapterEventInfo`，包含四条**事件列表**（`EventListScr[]`）：
  `event_list_turn` / `event_list_talk` / `event_list_tile` / `event_list_move`；
- 每个列表项 = 「条件 + 命中后跑哪个 `EventScr` + 命中后置哪个旗标」；
- 各系统在合适的时机调 `SearchAvailableEvent()` 扫列表，命中就 `StartEventFromInfo()`：
  - 置 `info.flag`（一次性事件）
  - 启动 `info.script`（除非是 `EVENT_NOSCRIPT`）
- 「一次性」靠列表项 **word0 高位 16 位**的旗标：置位后下次扫描跳过。
- 没有花哨的注册机制：**列表就是数据，扫描就是线性遍历**。

---

## 1. 数据结构

### 1.1 `struct EventInfo`

```c
struct EventInfo {
	EventListScr const *list_script;  // 输入：列表指针（扫描中会前进）
	void const *script;               // 输出：命中的脚本
	u32 flag;                         // 输出：命中后要置的旗标（word0 高位）
	u32 tile_command;                 // 输出：地形事件类型（TILE_COMMAND_*）
	u32 given_money;                  // 输出：钱 / EVENT_MONEY_MAPCHANGE
	u32 given_iid;                    // 输出：道具
	i8 x_location, y_location;        // 输入：格子（tile/move 事件用）
	u8 pid_a, pid_b;                  // 输入：对话双方（talk/支援用）
};
```

| 字段 | 谁填 | 备注 |
|---|---|---|
| `list_script` | 调用方（从 `ChapterEventInfo` 取） | 扫描时前进 |
| `script` / `flag` / `tile_command` / `given_*` | 列表指令函数 | `SearchAvailableEvent` 开头会清 `script`/`flag` |
| `x_location` / `y_location` | 调用方 | 不填就是 0（会误命中 (0,0) 的条目） |
| `pid_a` / `pid_b` | 调用方 | 同上，不填就是 0 |

> 调用方必须把输入字段填好再扫；`SearchAvailableEvent` **不会**替你填。

### 1.2 `EventListScr` 编码

`typedef uptr EventListScr`；一条记录 3 个字（`END` 只有 1 个字）：

```
word0: 低 16 位 = 列表指令 id（EVT_LIST_CMD_*）
       高 16 位 = 命中后要置的旗标（EVT_FLAG(x) 即 x；0 = 可重复触发）
word1: EventScr 地址 / 商店货单 / EVENT_NOSCRIPT
word2: 参数（≤4 字节，用 EvtList/Turn/Tile/... 宏打包）
```

解包宏（`eventinfo.c` 里本地定义，注释里写着 TODO：本该挪到公共头）：

```c
#define EVT_CMD_LO(cmd) ((cmd) & 0x0000FFFF)
#define EVT_CMD_HI(cmd) (((cmd) & 0xFFFF0000) >> 16)
#define EVT_CMD_B1(cmd) ((cmd) & 0xFF)
#define EVT_CMD_B2(cmd) (((cmd) & 0xFF00) >> 8)
#define EVT_CMD_B3(cmd) (((cmd) & 0xFF0000) >> 16)
#define EVT_CMD_B4(cmd) (((cmd) & 0xFF000000) >> 24)
```

哨兵：

| 名字 | 值 | 含义 |
|---|---|---|
| `EVENT_NOSCRIPT` | 1 | `script` 为它时**只置旗标，不跑脚本** |
| `EVENT_MONEY_MAPCHANGE` | 3 | `given_money` 为它时表示「访问事件同时做地图变更」 |

### 1.3 `struct ChapterEventInfo`

| 字段 | 用途 |
|---|---|
| `event_list_turn` | 回合事件（切阶段时扫） |
| `event_list_talk` | 对话事件（两人对话时扫） |
| `event_list_tile` | 地形事件（访问/宝箱/门/桥/商店/制压） |
| `event_list_move` | 移动事件（单位落地后扫） |
| `units_red` / `units_blue` | 初始编成（`*UnitInfo` 数组） |
| `event_script_victory` | 胜利脚本 |
| `event_script_beginning` | 标题卡结束后的可选开章脚本，准备读档时也执行。用 `EvtRequestPrep` / `EvtCancelPrep` 覆盖 `has_prep` 默认值 |
| `event_script_after_prep` | 可选脚本，出击后地图恢复完毕、首次切阵营前执行，跳过准备也会调用，见[开章流程](../../gameflow/docs/event-prep.md) |

`GetChapterEventInfo(chapter)` 取法：

```
GetChapterInfo(chapter)->asset_event_info
  → gpChapterAssets[...]           // PLIST_CHn_EVENT
  → &ChapterEventInfo_ChapterN
```

> FE8U 对应的是 `ChapterEventGroup`：多出 `characterBasedEvents`、`miscBasedEvents`、
> `specialEventsWhenUnitSelected/WhenDestSelected/AfterUnitMoved`、`tutorialEvents`、
> `traps`、多套编成（普通/困难/遭遇战三选一）。FE6 只有四条列表。

---

## 2. `gEventListCmdInfoTable`：列表指令

| id | 宏 | 长度 | 命中条件 | 额外输出 |
|---|---|---|---|---|
| `EVT_LIST_CMD_END` | `EvtListEnd` | 1 | 总是 TRUE（扫描器看到 `script == NULL` 就停） | — |
| `EVT_LIST_CMD_FLAG` | `EvtListFlag(f, scr, flag)` | 3 | `CheckFlag(flag)` | — |
| `EVT_LIST_CMD_TURN` | `EvtListTurn(f, scr, turn, turn_max, faction)` | 3 | `gPlaySt.faction == faction` 且回合匹配：`turn_max==0` 时要求 `turn ==`；否则 `turn..turn_max` 闭区间 | — |
| `EVT_LIST_CMD_TURN_HARD` | `EvtListTurnHard(...)` | 3 | 额外要求 `PLAY_FLAG_HARD` 且 `!FLAG_2` | — |
| `EVT_LIST_CMD_TALK` | `EvtListTalk(f, scr, pid_a, pid_b)` | 3 | `info->pid_a/pid_b` 与列表项完全一致 | — |
| `EVT_LIST_CMD_TILE` | `EvtListTile(f, scr, x, y, cmd)` | 3 | 坐标一致 | `tile_command`；`CHEST` 时清 `given_iid` |
| `EVT_LIST_CMD_TILE_MAPCHANGE` | `EvtListTileMapChange(...)` | 3 | 同 TILE | 另置 `given_money = EVENT_MONEY_MAPCHANGE` |
| `EVT_LIST_CMD_CHEST` | `EvtListChest(f, iid, money, x, y, cmd)` | 3 | 坐标一致 | `script = EVENT_NOSCRIPT`；`given_iid` / `given_money` 直接给 |
| `EVT_LIST_CMD_DOOR` | `EvtListDoor(...)` | 3 | 坐标一致 | `given_money` |
| `EVT_LIST_CMD_DRAWBRIDGE` | `EvtListDrawbridge(...)` | 3 | 坐标一致 | `given_money` |
| `EVT_LIST_CMD_SHOP` | `EvtListShop(f, items, x, y, cmd)` | 3 | 坐标一致；`SECRET` 商店还要求 `gActiveUnit` 身上有会员卡 | `script` = 货单 |
| `EVT_LIST_CMD_AREA` | `EvtListArea(f, scr, x1,y1,x2,y2)` | 3 | **`gActiveUnit`** 在矩形内 | — |
| `EVT_LIST_CMD_AREA_HARD` | `EvtListAreaHard(...)` | 3 | 额外要求困难模式 | — |
| `EVT_LIST_CMD_FUNC` | `EvtListFunc(f, scr, func)` | 3 | 调 `func(&info)`（自定义条件） | — |

要点：
- **TURN 的 `faction` 是 `gPlaySt.faction` 比较**，所以「敌方回合」事件要写对应阵营。
- **AREA 用的是当前行动单位**（`gActiveUnit`），不是光标；在非玩家阶段调用要自己保证有效。
- `TILE` 的坐标是**触发格**（访问/宝箱所在地），不是单位移动路径上的格。
- `FUNC` 是最灵活的一类：函数里通常用 `EVT_CMD_B1..B4(info->list_script[2])` 读参数，
  再调 `CheckActiveUnitArea` / `CheckAnyBlueUnitArea` 之类的判定。

---

## 3. 扫描算法

```c
struct EventInfo *SearchAvailableEvent(struct EventInfo *info)
{
	info->script = NULL;
	info->flag = 0;

	for (;;) {
		int cmdid = EVT_CMD_LO(info->list_script[0]);

		if (!CheckFlag(EVT_CMD_HI(info->list_script[0]))) {   // 该条还没用过
			if (gEventListCmdInfoTable[cmdid].func(info) == TRUE) {
				if (info->script != NULL)
					return info;
				break;                                        // 命中 END
			}
		}

		info->list_script += gEventListCmdInfoTable[cmdid].length;
	}

	return NULL;
}
```

- `SearchNextAvailableEvent(info)`：先前进一条再扫（用于「起掉所有同回合事件」）；
- `StartEventFromInfo(info)`：

```c
if (info->script == NULL) return;
SetFlag(info->flag);
if ((int) info->script != EVENT_NOSCRIPT)
	StartEvent(info->script);
```

### 3.1 三个易错点

1. **旗标写 0 = 可重复触发**；写非 0 = 一次性。写错会导致「事件只触发一次/每次都触发」。
2. `SearchAvailableEvent` 在「命中但 `script == NULL`」时停止扫描 —— 这是给
   `EvtListEnd` 用的；如果某条命中却忘了设 `script`，会**提前结束整张列表**。
3. 输入字段（`x_location` / `pid_*`）不填就扫，会把 (0,0) / pid 0 的条目录生。

---

## 4. 触发点

| 触发点 | 调用方 | 扫描 | 时机 / 说明 |
|---|---|---|---|
| 回合事件 | `bm.c` 的 `BmMain_ChangePhase` | `event_list_turn` | `CheckAvailableTurnEvent()` 判断，`StartAvailableTurnEvents()` 起**全部**同回合事件（while + `SearchNextAvailableEvent`） |
| 对话事件 | `action/vanilla-action.c`、`ai/source/ai_perform.c` | `event_list_talk` | `StartAvailableTalkEvent(pid_a, pid_b)` |
| 支援对话 | `Core/BwlSupport/support.c` | 支援表 `gSupportTalkList` | `StartAvailableSupportEvent(pa, pb, level)`：按 C/B/A 取 `msg_talk_c/b/a`，启动对话并 `DisableEventSkip()` |
| 地形事件 | `action/vanilla-action.c`、`ai/source/ai_perform.c`、`menu/mapmenu.c` | `event_list_tile` | `GetAvailableTileEventCommand()` 问类型，`StartAvailableTileEvent()` 执行 |
| 宝箱 | `item-sys/source/itemaction.c` | `event_list_tile` | `StartAvailableChestTileEvent()` |
| 门 / 吊桥 | `item-sys/source/itemaction.c`、`manim/manim.c` | `event_list_tile` | `StartAvailableDoorTileEvent()` / `StartAvailableBridgeTileEvent()` |
| 移动事件 | `playerphase.c` 的 `StartAvailableMoveEvents`、`manim/masseffect.c` | `event_list_move` | `CheckAvailableMoveEvent()` / `StartAvailableMoveEvent()`；输入是 `gActiveUnit->x/y` |
| 胜利事件 | `playerphase.c` 的 `FinishAction`、`ai/source/ai_perform.c` | `ChapterEventInfo::event_script_victory` | 见 §5 |
| 地图菜单事件 | `playerphase.c` 的 IDLE | 教学专用 | `StartAvailableMapMenuEvent()`（教学章有副作用） |
| 动作选择事件 | `playerphase.c` 的 `BeginActionSelect` | `EventListScr_Tutorial_ActionSelect` | `StartAvailableActionSelectEvent()` |
| 移动确认 | `playerphase.c` 的 `MoveSelectLoop` | — | `CheckAvailableMoveSelectConfirmEvent()` **恒 FALSE**（缺口） |
| 攻击菜单 | `menu/`（攻击菜单） | 教学专用 | `StartAvailableAttackMenuEvent()` / `...ItemEvent()` |
| 直接启动 | `menu/suspend_ui.c`、`menu/mapmenu.c`、`gamecontroller.c` 等 | — | 直接 `StartEvent(EventScr_*)`，不经过列表 |

> `CheckAvailable*` 与 `StartAvailable*` 是**成对但分开**的：前者只判断，后者才真正
> `StartEvent`。调用点一般写成「检查 → 起事件 → return/继续」。

---

## 5. 特殊触发

### 5.1 章节胜利

```c
bool CheckChapterVictory(void)
{
	if (chapter == CHAPTER_FINAL && CheckFlag(FLAG_114))   // 终章：Boss 已死
		SetFlag(FLAG_3);
	return CheckFlag(FLAG_3);                              // 通关旗标
}

void StartChapterVictoryEvent(void)
{
	if (!CheckFlag(FLAG_3)) return;

	if (chapter == FINAL) {
		if (IsBossDefeated()) StartEvent(event_script_victory);
	} else {
		if (CheckAvailableVictoryEvent()) StartEvent(event_script_victory);
	}
}
```

- `FLAG_3` 是「章节目标达成」；`FLAG_114` 是终章 Boss 相关。
- 胜利脚本自己负责 `EvtNextChapter` / `EvtGameEnd`，章节真正结束靠事件尾部的
  `Event_MaybeEndMapMain`。

### 5.2 教程事件

- `EventListScr_Tutorial_ActionSelect`（`gameinfo/chapterinfo/events/ch0.c`）：
  一个 `EvtListFlag(0, 脚本, FLAG_TUTORIAL_x)` 列表；
- `StartAvailableMapMenuEvent()` / `StartAvailableMoveSelectEvent()` 内部调
  `Tutorial_StartMoveSelectEvent()` / `Tutorial_StartMapMenuEvent()`（`eventfunctions.c`）；
- 教程脚本通常用 `EvtFunc` 调 `Tutorial_*` 辅助函数（高亮、强制按键等）。

> FE8U 有一套统一的教程类型（`TUTORIAL_EVT_TYPE_PHASE CHANGE/POSTACTION/ONSELECT/
> DESTSELECTED/AFTERMOVE/FORECAST/PLAYERPHASE`），FE6 没有对应枚举，靠上面这些散钩子。

### 5.3 地形事件分派

`StartAvailableTileEvent()` 扫到后按 `info.tile_command` 分派：

| `TILE_COMMAND_*` | 行为 |
|---|---|
| `VISIT` / `SEIZE` | `StartEventFromInfo()`；若 `given_money == EVENT_MONEY_MAPCHANGE` 再补一次地图变更（fallthrough 到 PILLAGE） |
| `PILLAGE` | `StartMapChangeEvent(GetMapChangeIdAt(x,y))` + `DisableEventSkip()` |
| `DOOR` / `BRIDGE` | `script == EVENT_NOSCRIPT` → 直接地图变更 + 置旗标；否则跑脚本；最后 `DisableEventSkip()` |
| `CHEST` | `given_iid == 0` → 地图变更 + 跑脚本；否则 `StartChestItemEvent` / `StartChestMoneyEvent`（`IID_GOLD` 走钱）；置旗标、关跳过 |
| `ARMORY` / `VENDOR` | `StartArmoryScreenOrphaned()` / `StartVendorScreenOrphaned()`（`script` 是货单） |
| `SECRET` | `StartSecretShopScreenOrphaned()` |
| `SHOP_UNK` / `NONE` | 空实现（`asm("nop")`，保持原 ROM 行为） |

配套的 `CheckAvailable*TileEvent`（Visit/Shop/Chest/Door/Bridge）只是
「当前格是不是这类事件」的封装，判断本身还是扫列表。

---

## 6. 数据组织与新增事件

### 6.1 数据位置

```
gameinfo/chapterinfo/
├── chapterinfo_data.c      ChapterInfoTable[]：.asset_event_info / .asset_event_info_wm
├── chapterinfo_assets.c    gpChapterAssets[]：PLIST_* → 实际数据指针
├── events/chN.c            每章的 UnitInfo_* / EventListScr_* / EventScr_* / ChapterEventInfo_ChapterN
└── event_scripts/*.c       每章的长脚本（开场/胜利/败北）
src/Common/worldmap/worldmap_eventscr.c   世界地图开场脚本 EventScr_Wm_ChN
```

### 6.2 新增一条回合事件

1. 在对应 `gameinfo/chapterinfo/events/chN.c` 里写一段 `EventScr`（或复用已有的）；
2. 在该章的 `EventListScr_..._Turn[]` 里加一行：

   ```c
   EvtListTurn(FLAG_CHAPTERx_TURN2, EventScr_..., 2, 0, FACTION_RED)
   ```

   - 第 1 个参数 = 命中后置的旗标（0 = 每次都触发）；
   - `turn` / `turn_max`：`turn_max == 0` 表示只匹配单回合；
   - 最后一个参数 = 阵营；
3. 放在 `EvtListEnd` 之前；列表按顺序匹配，**先命中的先跑**。

### 6.3 新增一个地形事件（宝箱/村庄）

1. 数据：`EvtListTile(flag, EventScr, x, y, TILE_COMMAND_VISIT)` 或
   `EvtListTileMapChange(...)`（访问同时改地图）或
   `EvtListChest(flag, iid, money, x, y, TILE_COMMAND_CHEST)`；
2. 地图上该格是否可触发由 `TILE_COMMAND_*` 与地图数据决定（`InitMapTraps` 那边）；
3. 若需要「访问后地图变化」：用 `EvtListTileMapChange`；
4. 若只需要置旗标不跑脚本（例如据点压制后由别处处理）：
   `EvtListTile(flag, EVENT_NOSCRIPT, x, y, TILE_COMMAND_SEIZE)`。

### 6.4 新增一个「自定义条件」事件

1. 写 `bool MyCheck(struct EventInfo *info)`，需要读参数时用
   `EVT_CMD_B1(info->list_script[2])`；
2. 列表项：`EvtListFunc(flag, EventScr, MyCheck)`；
3. 判定里不要做重活：**扫描是每帧可能发生的**（turn/tile/move 都会反复扫）。

### 6.5 新增一章的事件数据

1. `events/chN.c` 里定义四条列表 + `struct ChapterEventInfo ChapterEventInfo_ChapterN`；
2. `chapterinfo_assets.c` 加 `[PLIST_CHn_EVENT] = &ChapterEventInfo_ChapterN`；
3. `ChapterInfoTable[CHAPTER_N].asset_event_info = PLIST_CHn_EVENT`；
4. 需要世界地图开场脚本时同时配 `asset_event_info_wm` 与 `[PLIST_CHn_EVENTWM]`。

---

## 7. 辅助判定函数

| 函数 | 用途 |
|---|---|
| `EvtListCmd_*` | 列表项条件实现（§2） |
| `EventInfoCheckTalk(info, pa, pb)` | 只比较 pid 对（自定义 `EvtListFunc` 常用） |
| `CheckActiveUnitArea(x1,y1,x2,y2)` | `gActiveUnit` 是否在矩形内 |
| `CheckAnyBlueUnitArea` / `CheckAnyRedUnitArea` | 任意蓝/红单位（跳过死者）是否在矩形内 |
| `Chapter6_CheckNoBlueInSouth` 等 | 各章专用 `EvtListFunc` 目标（读 `EventInfo` 参数 + 区域判定） |
| `GetAvailableTileEventCommand(x,y)` | 只返回该格的 `tile_command`（不执行） |
| `CheckAvailableVisitTileEvent` / `Shop` / `Chest` / `Door` / `Bridge` | 该格是否是某类地形事件 |
| `CheckAvailableTurnEvent` / `CheckAvailableTalkEvent` | 只判断是否有事件 |

---

### 7.1 已知怪点

- `EvtListCmd_ItemChest` 里 `given_money` 被赋值两次：先写第 4 字节（`EVT_CMD_B4`），
  随后又被 `EVT_CMD_HI(word1)` 覆盖，前者是死赋值。改宝箱逻辑时以**第二次**为准
  （钱来自 `EvtListChest` 的第 2 个参数的高 16 位，或直接由 `given_iid == IID_GOLD` 区分）。
- `EventInfoCheckTalk` 与 `EvtListCmd_Talk` 逻辑重复：前者供自定义 `EvtListFunc` 复用，
  后者是列表指令，改其时注意别只改一处。

## 8. 战斗对话表（`eventinfo_data.c`）

| 表 | 结构 | 用途 |
|---|---|---|
| `gBattleTalkList` | `struct BattleTalkEnt` | 角色专属战斗对话（pid + 章节 + msg + flag + 终章替换） |
| `gBattleTalkExtList` | `struct BattleTalkExtEnt` | 带额外条件的战斗对话（Boss/终章等） |
| `gTriangleAttackTalkList` | `struct BattleTalkEnt` | 三角攻击对话 |

这些表**不经过** `EventListScr`：由战斗系统直接扫描（`battle`/`banim` 相关代码），
改动时不要按事件列表的思路找触发点。

---

## 9. 排错手册

| 症状 | 优先检查 |
|---|---|
| 回合事件不触发 | 阵营参数是否匹配 `gPlaySt.faction`；`turn`/`turn_max` 边界；该条旗标是否已被置（一次性的被前一次消费） |
| 地形事件不触发 | 坐标是否写对；`tile_command` 是否与地图数据一致（访问点/宝箱点）；`SECRET` 商店需要会员卡 |
| 事件触发一次后不再触发 | 列表项 word0 高位写了旗标 = 一次性；要去掉就写 0 |
| 事件在错误章节触发 | `ChapterInfoTable[].asset_event_info` 指错；`gpChapterAssets` 的 PLIST 编号错 |
| 扫描到一半停止 | 某条命中但 `script == NULL`（例如 `EvtListTile` 的脚本参数漏写）；`EvtListEnd` 之前有异常项 |
| 移动事件不进 | `StartAvailableMoveEvents` 是否被调用（玩家阶段落地后）；`x/y` 是否为**落地格** |
| 胜利不结算 | `FLAG_3` 是否置；终章还要 `FLAG_114` + `IsBossDefeated`；`event_script_victory` 是否为空 |
| 支援对话不播 | `gSupportTalkList` 里的 pid 对/等级消息；`support_level` 是否传对 |

---

## 10. 与 FE8U 的差异

| 主题 | FE6（本仓库） | FE8U |
|---|---|---|
| 章节事件结构 | `ChapterEventInfo`：turn/talk/tile/move + units + victory + beginning/after_prep | `ChapterEventGroup`：turn/character/location/misc + 3 个 special + tutorial + traps + 多套编成 |
| 触发封装 | `CheckAvailable*` / `StartAvailable*` | `RunTutorialEvent(TUTORIAL_EVT_TYPE_*)` + `TryCallSelectEvents` / `StartDestSelectedEvent` / `StartAfterUnitMovedEvent` / `CheckForWaitEvents` / `RunWaitEvents` |
| 事件执行模式 | 隐式（加锁/`no_map`） | 显式 `CallEvent(scr, EV_EXEC_CUTSCENE)` |
| 分队/遭遇战 | 无（不涉及） | 编成三选一（`playerUnitsChoice*` / `enemyUnitsChoice*`） |
| 事件注册 | 无注册表，线性扫描 | 有 `gActiveEventRegistry`（FE8U 的 `ClearActiveEventRegistry`） |

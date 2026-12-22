# 要害改动登记（essential notes）

引擎/事件层里「会影响其他子系统或以后数据写法」的改动登记在这里。
每条写明：日期、相关 commit、改了什么、为什么、兼容性、怎么验证。新条目往下追加。

---

## 2026-12-12 — 新增 `TILE_COMMAND_INTERACT`（FreeMovement E3）

> 相关 commit：`8575a098 freemove: E3 add TILE_COMMAND_INTERACT for ground items`

### 改了什么

- `include/eventinfo.h`：`enum` 里新增
  ```c
  /* free movement: ground items / signs / mechanisms; no key involved */
  TILE_COMMAND_INTERACT = 0x1E,
  ```
  `0x17`–`0x1C` 仍空闲；`0x1D` 是 `TILE_COMMAND_PILLAGE`。
- `src/Common/event/eventinfo.c`：`StartAvailableTileEvent()` 的 `switch` 新增
  ```c
  case TILE_COMMAND_INTERACT:
      /* free-movement ground items/signs: plain event, no key */
      StartEventFromInfo(&info);
      return;
  ```

### 行为

- `event_list_tile` 里用 `TILE_COMMAND_INTERACT` 的数据，命中后直接
  `StartEventFromInfo()`：`SetFlag(列表项旗标)` + `StartEvent(脚本)`。
- **不检查、不消耗钥匙**（不同于 `CHEST/DOOR/BRIDGE`）；旗标为 0 时可重复，
  非 0 则一次性，和 `TILE_COMMAND_VISIT` 一致。
- 事件脚本里照常使用 `EvtTalk / EvtGiveItem / EvtGiveItemTo / EvtGiveMoney` 等。

### 兼容性

- 只是新增一个枚举值和一个 `switch` 分支；未使用该命令的章节数据行为不变。
- `GetAvailableTileEventCommand()` 会返回 `0x1E`；现有查询函数
  （`CheckAvailableVisitTileEvent` / `...ChestTileEvent` / `...ShopTileEvent` 等）
  都按具体命令比较，不会误判。
- 目前只有 FreeMovement 的脚下交互（`src/Core/FreeMu/freemove-interact.c` 的
  `FreeMove_IsFootCommandInteractable`）把它当作可交互命令。

### 数据写法（示例）

```c
EvtListTile(FLAG_GROUND_POT, EventScr_Ch1_Pot, 4, 6, TILE_COMMAND_INTERACT)
```

### 验证

- `make all` 通过；
- 测试章 `Test → Free Move → Walk Test`：走到 `(4,6)` 按 A → 事件给 Alen 一瓶
  伤药（`EvtGiveItemTo(IID_VULNERARY, PID_ALEN)`），不消耗钥匙，一次性。

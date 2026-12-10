# Known issues

已知但暂不处理的问题。每条写清现象、影响、怎么判断、将来怎么修。

约定：

- 新问题往下追加，编号递增；不重排已有条目（commit message 和 memory 会引用编号）。
- 修掉后**不删条目**：标题打上删除线，补一行 `已修：<commit> — 一句话`。
- 只是「还没实现」的功能不算 issue，进 `docs/game-design/todo-list.md` 或对应设计文档。

## 1. 蓝军单位池（`UNIT_AMOUNT_BLUE = 50`）小于可玩角色数

> 引入于 `9c5dd48 Core: size the unit pool and the save records at 50 allies`。

**现象**：`include/unit.h` 里 `UNIT_AMOUNT_BLUE` 从 62 降到 50，`gUnitArrayBlue` 只剩
50 个槽。

**为什么不是「够出场人数就行」**：一章里**所有已加入的我方角色都占蓝军槽**，不只是出场的
那十几个；没上场的只是带 `UNIT_FLAG_NOT_DEPLOYED`（见 `src/Core/UnitHooks/CleanupUnits.c`
和 `ReorderPlayerUnitsBasedOnDeployment()` 的两次扫描），槽照占。池子要装得下「已招募总数」。

可核对的数字：`include/constants/pids.h` 的 `PID_ROY(0x01)..PID_GUINIVERE(0x44)` 共 68 个
pid，去掉 `*_ALT` / `*_NPC` 变体（11 个）还剩 **57** 个角色，比 50 多。

**影响**：

- `GetFreeUnit()` 扫到池尾返回 NULL → `CreateUnit()` 返回 NULL；
- 事件里的 `EvtLoadUnits()` → `EventUnitLoadWait()` → `LoadUnitWrapper()`
  （`src/Common/event/event.c`）：按 pid 找不到既有单位就 `CreateUnit()`，拿不到也照样
  往下走 `UnitApplyBonusLevels()` / `MoveUnitFromInfo()`，等于拿 NULL 指针写——轻则该角色
  不在场，重则崩；
- `BatchCreateUnits()` 不看返回值，批量加载会静默少人。

**触发条件**：单章已加入我方角色超过 50。现在章节事件只 dump 了前两章（蓝军最多 12 个），
所以暂时不触发；后期章节招募满才会。

**怎么修**（二选一）：

1. 先把上限调回够用（62 或更大）：`UNIT_AMOUNT_BLUE` 一起带 `gUnitLut` 的
   `[FACTION_BLUE + ...]` / `[FACTION_GREEN + ...]` 项，以及存档 chunk 尺寸与 4K 装箱
   （`SAV` / `SUS` 总量，见 `src/Core/SaveData/README.md` §4）。
2. 改成「只有出场单位进数组」的池子模型：pid 与槽位解耦，未部署角色只留在存档记录里。
   要动 prep 的 `gPrepUnitList`、`UnitRearrange*`、各处 `FOR_UNITS*` 扫描和
   `pid_stats` 的对应关系，不是改一个常量能解决的。

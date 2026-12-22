# FreeMovement：战斗场景往返与存档扩展讨论记录

> 状态：**讨论记录（未实现）**
> 时间：2026-12-13
> 相关：[freemovement.md](freemovement.md)（设计稿）、[freemovement-plan.md](freemovement-plan.md)（计划）
>
> 本文记录「自由移动中触发一场**玩家可操作**的战斗 → 跳到专用地图 → 战斗结束回原图原状态」
> 的可行性与存档方案讨论。**已排除 `EvtFightScript`**（脚本演出战）：那里只能演动画，
> 结果默认不回写，不是本文目标。

---

## 1. 结论摘要

1. 「跳图 + 玩家可操作战斗 + 回到原状态」**不能只靠事件数据**：它等价于在一个章节会话里
   再开一段独立章节会话，需要 **场景快照/恢复 + 游戏流程钩子**。
2. 战斗图本身做成一个**普通章节**（map/units/events/victory，`has_prep = false`），
   用现有 player phase 打；不要试图在事件里手搓战斗流程。
3. **优先方案（L1）**：外层状态用**中断存档（suspend）**保存；战斗结束时把 party 的
   运行态合并回去。不需要扩展章节存档（`Msa`），也不需要新增 FreeMove chunk。
4. 唯一要补的存档 bug：**`MsuPackedUnitAlly` 的 `status/status_duration` 没有被
   pack/unpack**，所以“中毒”目前无法通过 suspend 往返；补上即可（不改 size）。
5. 若以后希望**普通章节存档**也记录「当前 HP/MP」或「自由移动中途状态」，那是一次独立的
   存档系统扩展（版本/布局/读档路径），与本次场景往返分开做。

---

## 2. 事实基础（代码现状）

### 2.1 两套单位存档结构

| | `MsaPackedUnit`（章节存档，`gMsaChunk`） | `MsuPackedUnitAlly`（中断存档，`gMsuChunk`） |
|---|---|---|
| 尺寸 | 0x30 | 0x38 |
| 用途 | 章节检查点，读档走 `StartChapter` | 中途状态，读档走 `ResumeChapterFromSuspend` |
| 当前 HP/MP | **无**；`unpack_msa_unit()` 固定 `SetUnitHp(max)`、`mp=max` | 有 `hp`、`mp` |
| status/中毒 | 字段有，但 **pack/unpack 都没写** | 字段有，但 **pack/unpack 都没写** |
| debuff | 无 | 有 |
| torch | 字段有，未使用 | 有（pack/unpack 都处理） |
| barrier | 字段有，未使用 | 无 |
| traps / 章旗标 / Action | 无 | 有 |

- 位置：`src/Core/SaveData/modular-save/EmsFuncs.c`
  （`MsaPackedUnit` 在文件开头，`MsuPackedUnitAlly` 在 ~0xF3 行）。
- `unpack_msa_unit()` 的注释明确写了设计意图：
  「Game saves do not store current HP; units resume at full HP… a chapter save is a chapter start」。
- `gMsaChunk` / `gMsuChunk` 的 chunk 尺寸在 `EmsFuncs.c`，四块 SRAM 槽布局与尺寸在
  `include/savelayout.h`；chunk 偏移是**按顺序累加 size** 算出来的，没有固定 offset。

### 2.2 章节切换会改什么

`CleanupUnitsBeforeChapter()`（`src/Core/UnitHooks/CleanupUnits.c`）：

- 红/绿单位：`ClearUnit()`（**外层敌人会消失**）；
- 蓝方单位：`torch=0`、`rescue=0`、`mp=max`、`hp=max`、状态清空、
  `CleanupDuraStatus`；flags 只保留 `DEAD|SOLOANIM`，再打上 `HIDDEN|NOT_DEPLOYED`；
- `gPlaySt.flags &= ~PLAY_FLAG_PREP`。

调用者：`GC_InitNextChapter()`（普通章节流）、`EvtCmd_SetMap()`、测试场景。

### 2.3 现有可复用的能力

- `EvtNextChapter(chapter)`：走正常章节流（`SetNextChapter` + `EndMapMain` +
  `GC_InitNextChapter` + `StartChapter`），战斗章是**真正可玩**的。
- `WriteSuspendSave(SAVE_SUSPEND)` / `ReadSuspendSave(SAVE_SUSPEND)`：
  序列化/恢复 `PlaySt`、`Action`、蓝/红/绿单位、traps、supply、pid stats、
  chapter stats、permanent flags、chapter flags。
- `ResumeChapterFromSuspend(parent)`：恢复地图/单位后，按 `gAction.suspend_point`
  回到 `BmMain` 的对应阶段；`PLAY_FLAG_FREEMOVE` 仍在时，`BmMain_StartPhase` 会
  重新 spawn `ProcScr_FreeMove`，`FreeMove_Init` 用 `gBmSt.just_resumed` +
  `gAction.instigator` 认回操控单位。
- `ReadSuspendSave` 内部 `InitUnits()` + chunk `load`，会把 units 整体重写
  （`Msu_LoadUnit_Ally` 直接写 `gUnitArrayBlue`，**包括 pid==0 的空槽和 x/y**）。

### 2.4 已知坑

- `JumpToChapterDirectly()` 每次 `SpawnProc(ProcScr_MapTask)` 但不结束旧的
  （只 `EndBmVSync`）→ 中途反复 `EvtSetMap` 会累积 map task。
- `WriteSuspendSave` 在 `PLAY_FLAG_TUTORIAL` 下直接 return，且要求 `IsSaveWorking()`。
- `WriteGameSave` / `ReadGameSave` / `WriteNewGameSave` 会
  `InvalidateSuspendSave(SAVE_SUSPEND)`：**战斗章里一旦存/读章节档，场景的 S1 就废了**。
- `SAVE_MAGIC32 = 0x11217`，没有显式版本号；改 `MsaPackedUnit`/`MsuPackedUnitAlly`
  尺寸或字段会改变 chunk 偏移与槽尺寸，旧存档会读错。

---

## 3. 方案对比

### 方案 A：S1 中断存档 + 战斗后 party 合并（推荐）

```
触发：WriteSuspendSave(S1)          // 外层完整状态
      EvtNextChapter(战斗章)         // 正常章节流
战斗：普通 player phase，结果自动回写 party
结束：把 party 的运行态抓到 RAM
      ReadSuspendSave(S1)           // 外层章节/单位/traps/action 恢复
      用 RAM 的 party 运行态覆盖回去（保留战斗中的 hp/exp/items/status…）
      ResumeChapterFromSuspend()    // 回到外层 player phase → FreeMove
```

- 优点：外层完整状态复用现成序列化/恢复；不需要新 chunk；战斗结果天然回写。
- 代价：场景期间必须禁用章节存/读档与中断（否则 S1 失效/被覆盖）；
  需要一段“party 运行态合并”代码（hp/status/status_duration/mp/torch/rescue/
  level/exp/items/wexp/skills/debuff/flags(DEAD)）。
- 注意：入场时 `CleanupUnitsBeforeChapter` 会把蓝方满血/清状态，所以外层的
  HP/MP/中毒在**进入战斗章前**就已经丢了；要保留，必须在战斗章开场事件里用
  S1 的 party 状态写回战斗章队伍（`unpack` 会连 x/y 一起写，需要先记下战斗章的
  部署坐标，unpack 后再写回）。

### 方案 B：全 RAM 快照

- 触发时把外层单位/`traps`/`PlaySt`/`Action`/章旗标/相机拷进 EWRAM；
- 战斗章正常打；回程 `InitUnits` 后恢复快照，再用 party 运行态覆盖结果，
  用 `ResumeChapterFromSuspend` 式流程重启外层会话。
- 优点：不碰 SRAM、不占 suspend 槽、不怕玩家在战斗章存/读档；
  快照天然包含 status（直接拷 `struct Unit`）。
- 代价：要自己维护快照（全量 115×0x48≈8.2KB，或 party-only 50×0x48≈3.6KB，
  或紧凑字段 ~1KB），以及 `map_sprite` 指针要置空后 `RefreshUnitSprites` 重建。

### 方案 C：扩展章节存档（Msa）+ FreeMove chunk

- 给 `MsaPackedUnit` 加 hp/mp（可复用 `_pad_[2]`，size 不变）；
- 给 `gMsaChunk`/`gMsuChunk` 加 `EMS_CHUNK_FREEMU`。
- 问题：章节存档的读档路径是 `StartChapter`（turn 清零、开场事件重跑、prep），
  **不是**“中途状态恢复”。要让它支持自由移动中途，必须改造读档路径 + 存档点/UI
  语义，等于把 suspend 能力搬进 GameSave；工作量远大于 A/B，且会影响普通存档行为
  （读档不再满血）。
- 结论：暂不做；除非明确要做“普通存档记录自由移动中途状态”这个功能。

---

## 4. 推荐的落地顺序

### L1（先做 PoC，不碰存档格式）

1. 做一个「战斗测试章」`ChapterInfo`（可复用现有地图），`has_prep = false`，
   有 opening/victory 事件和测试单位；
2. 在自由移动交互里触发：`WriteSuspendSave(SAVE_SUSPEND)` → `EvtNextChapter(战斗章)`；
3. 战斗章开场事件：用 S1 的 ally 数据把 party 的 hp/mp/status 写回（可选：
   如果接受“开战满血”，这一步可省）；
4. 胜利后钩 `GC_InitNextChapter`：写入 `gSceneReturnPending` 分支，捕获 party
   运行态 → `ReadSuspendSave(S1)` → 合并 → `ResumeChapterFromSuspend(parent)`；
5. 场景期间禁用中断/章节存读档（至少文档标明）。
6. 验证：掉血/耗耐久/升级/中毒在回程后保留；外层敌人/陷阱/开箱状态恢复；
   FreeMove 面板/精灵/相机正常。

### L2（可选，独立立项）

- 修 `MsuPackedUnitAlly` 的 `status/status_duration`（+可选 `barrier`）序列化；
- 若需要跨重启恢复场景：加 `EMS_CHUNK_FREEMU`（仅 feature 开启时写入），
  字段最小集：`state`、`scene_chapter`、`controlled_unit_id`、`camera/cursor`、
  `return_pending`；
- 若需要普通存档记 HP/MP：用 `_pad_` 存 hp/mp，必须加版本/兼容处理，
  并接受“读档不再满血”的语义变化；
- 更新 `savelayout.h` 两套布局尺寸，按 `src/Core/SaveData/README.md` §8 checklist
  检查 4K 装箱、`_Static_assert`、SRAM 剩余容量（当前 25202/32768，余 7566）。

---

## 5. 待决问题

1. **死亡语义**：战斗里死掉的 party 单位，回程保留死亡（`DEAD`）还是复活？
   若操控单位死亡，FreeMove 是换人还是退出？
2. **status 范围**：只保留中毒/睡眠等 `status`，还是连 `barrier` 一起？
3. **场景中断**：场景中是否允许玩家中断/存档？允许则要把场景状态也写进存档（L2）。
4. **外层敌人**：回程要精确恢复（需快照红/绿单位）还是按章节数据重置？
5. **地图变化/陷阱**：S1 的 traps 已覆盖；若走 RAM 快照，需要一并快照。

---

## 6. 相关代码位置

| 内容 | 位置 |
|---|---|
| 场景往返触发/回程钩子 | 待实现（`src/Core/FreeMu/` + `src/Common/gameflow/gamecontroller.c`） |
| `CleanupUnitsBeforeChapter` | `src/Core/UnitHooks/CleanupUnits.c` |
| `EvtNextChapter` | `src/Common/event/event.c`（`EvtCmd_NextChapter`） |
| `ResumeChapterFromSuspend` | `src/Common/chapter/chapter.c` |
| 存档 chunk 表与 pack/unpack | `src/Core/SaveData/modular-save/EmsFuncs.c` |
| 存档布局/槽尺寸 | `include/savelayout.h`、`src/Core/SaveData/README.md` |
| Suspend 读写入口 | `src/Core/SaveData/source/save_game.c` |
| FreeMove 恢复路径 | `src/Core/FreeMu/freemove.c`（`FreeMove_Init`）、`freemove-unit.c`（`SyncFromWorld`） |

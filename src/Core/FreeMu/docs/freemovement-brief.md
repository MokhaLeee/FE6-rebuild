# FreeMovement 简明方案（一页纸）

> 完整设计：[freemovement.md](freemovement.md)；分步施工：[freemovement-plan.md](freemovement-plan.md)。
> 本文只留结论、结构、关键坑与压缩版步骤，供快速决策和交接。
> 代码：`src/Core/FreeMu/`（`freemove.c` / `freemove-unit.c` / `freemove-ui.c`
> + `freemove-internal.h`）。

## 结论

1. **不新增阵营、不新增回合阶段。** FE6 的阵营是单位 id 的高位掩码，回合循环是硬编码的
   `BLUE → RED → GREEN → BLUE`，加一个值会同时破坏 id 掩码、回合事件、AI 和存档。
2. **不把自由移动塞进 `PlayerPhase_IdleLoop`。** 光标、移动力预算、`ACTION_*`、自动结束、
   `TURN_ENDED` 都是「每回合一次行动」的契约，硬塞会让 player phase 变成两台状态机。
3. **新增一个与 `ProcScr_PlayerPhase` 平级的 `ProcScr_FreeMove`**，在
   `BmMain_StartPhase` 的蓝方分支按 `PLAY_FLAG_FREEMOVE` 二选一。
   对 BmMain 它是「蓝方阶段的另一种实现」，对代码它是独立、可测的 proc。
4. **交互全部交给事件层。** C 侧只决定「跑哪个脚本」和前置条件；奖励、对话、地图变化、
   切章都是现有事件命令。
5. **开关放 `gPlaySt.flags` 的 bit7**（`PLAY_FLAG_7` 改名），随两种存档落盘，
   **不改存档布局、不加 `SUSPEND_POINT_*`**。
6. **不自动存档。** 只保留菜单「中断」。

一句话：**自由移动 = 蓝方回合的另一种 phase body + 事件驱动的交互层。**

## 结构

```
BmMain_StartPhase（蓝方）
  ├─ flag 关：ProcScr_PlayerPhase（现有）
  └─ flag 开：ProcScr_FreeMove
       INIT   选人、清 gAction、光标/相机、刷地图、建 Mu、开地图 UI
       IDLE   方向→WALK；A→INTERACT；R→STATUS；L→MENU；START→MINIMAP；B→EXIT
       WALK   一格：CanStep → Mu 一步脚本 → 等走完 → 提交坐标/gMapUnit
       STEP_EVENT  落地事件（event_list_move）
       INTERACT    查脚下/四邻 → StartAvailableTileEvent / StartEvent
       STATUS      状态画面 → 返回后 InitBmDisplay + 重建 Mu
       MENU        MenuInfo_FreeMove（状态/设置/中断/探索终了）
       MINIMAP     小地图
       EXIT        清 flag、收 UI/Mu、显示精灵
```

事件/商店/菜单/状态画面在 tree 3；它们自己 `LockGame`，tree 2（含自由移动）自动冻结，
解锁后脚本继续下一条 `PROC_CALL`。**不要在 tree 2 里轮询 `IsEventRunning()`。**

## 逐格移动

- `CanStep`：目标格在界内、`gMapUnit == 0`、`gMapHidden == 0`、
  `CanUnitCrossTerrain` 为真。**不看移动力、不看 `gMapMovement`。**
- **待机用普通地图精灵，只有走路时显示 Mu**；`BeginStep` 才 `ShowMu` +
  `HideUnitSprite`，一格的 `SetMuMoveScript({SET_SPEED,0x18, FACE_dir, MOVE_dir,
  HALT, …})`（尾部填 `MOVE_CMD_END`，`SetMuMoveScript` 固定拷 0x40 字节），
  等 `IsMuActive` 变假。
- 提交：`unit->x/y`、`gMapUnit`（旧格清 0、新格写 id）、`gBmSt.cursor`、
  `gPlaySt.x_cursor`；然后 `RefreshUnitSprites()` 让地图精灵落到新格。连续走时
  （`FREEMOVE_FLAG_WALKING`）再 `HideUnitSprite` 保持 Mu；停步/松手时
  `FreeMove_EndWalk` 才 `HideMu` + `ShowUnitSprite`。雾章再额外
  `RefreshEntityMaps + RenderMap`。
- **不碰 `UNIT_FLAG_HIDDEN`**；只 `HideUnitSprite` / `ShowUnitSprite` 切换。
- `RefreshUnitSprites` 会重建 `map_sprite->config`，把隐藏位冲掉——走路中刷新要
  重新隐藏，落地时正好利用这一点恢复精灵。

## 交互

按 A 的优先级：

| 顺序 | 位置 | 内容 | 前置 |
|---|---|---|---|
| 1 | 脚下 | 访问/制压/宝箱/商店 | 制压要领主；宝箱/门要钥匙；秘店要会员卡 |
| 2 | 四邻 | 门/吊桥（不看朝向，固定上/下/左/右顺序） | 钥匙 |
| 3 | 相邻单位 | 对话 | `event_list_talk`（两种 pid 顺序都试） |
| 4 | 落地格 | 移动事件 | 每步自动扫 `event_list_move` |

- 一次性靠 `EventListScr` 高位旗标；旗标 0 = 可重复。
- 新地面道具用 `TILE_COMMAND_INTERACT`（`0x1E`），不消耗钥匙。
- 商店是菜单 proc：自己 `EndMapUi + LockGame`，返回后要 `RestoreMapUi`。
- 状态画面会 `EndAllMus + ShowUnitSprite`，返回后要 `InitBmDisplay + SetBlendNone + 重建隐藏 Mu、显示精灵`。
- 钥匙：`GetUnitKeyItemSlotForTerrain` 判定，`UnitUpdateUsedItem` 消耗；先判定后消耗。

## 压缩版步骤（每步一个 commit）

| 步 | 做什么 | 怎么确认 |
|---|---|---|
| 1 | flag 改名 + 头文件 + 空 proc | 普通章节零差异 |
| 2 | 接 `BmMain_StartPhase` + `StartChapter` 清 flag | flag 仍关，行为不变 |
| 3 | testmenu case + 最小进/出 | 测试章能进能退 |
| 4 | Init：选人/相机/光标/`gAction` | 相机对准 Roy |
| 5 | 隐藏 Mu + 地图 UI | 待机是普通精灵、面板显示 Roy |
| 6 | 状态画面 / 菜单 / 小地图 | 进得去、回得来 |
| 7 | ~~只转向~~ 并入 C2 | — |
| 8 | 按一次走一格 | 走一格停住，松手再按 |
| 9 | 按住连续走 | 连续走，松手停 |
| 10 | 雾/陷阱/落地事件/换人 | 雾章、火桩、move 事件、SELECT |
| 11 | A 提示 + 访问 + 宝箱 | 村庄/宝箱；无钥匙不消耗 |
| 12 | 门/商店/对话 + 失败音 | 各类交互与一次性 |
| 13 | 菜单定稿 + 中断读档 + 手感 | 离开确认、读档回探索 |
| 14 | 全矩阵回归 + 文档回填 | 普通章节与测试章都过 |

更细的 diff 预算、文件清单、门禁见 [freemovement-plan.md](freemovement-plan.md)。

## 主要坑

1. 用 `held` 判 A/B/L → 一帧触发一次；动作键一律 `pressed`。
2. 交互起完事件不 `return`、去轮询 → tree 2 已冻结，死等。
3. 走路中调 `RefreshUnitSprites` 没重隐藏 → Mu 与地图精灵叠影；落地刷新是故意的，
   停步要 `EndWalk` 收 Mu。
4. `StartModernStatScreen` 会 `EndAllMus` + `ShowUnitSprite`，返回不重建隐藏 Mu
   → 之后走不了（Mu 槽位/状态不对）。
5. 商店关掉不 `RestoreMapUi` → 地图面板消失。
6. 菜单「終了」用 `MenuInfo_Map` → 杀的是 `ProcScr_PlayerPhase`，不是自由移动。
7. 新增 `SUSPEND_POINT_*` 忘了改 `WriteSuspandPlaterIdle` / `ResumeChapterFromSuspend`
   → 读档重跑章节标题卡。
8. 事件队列 `gEventScriptQueue[8]` 入队没有上界检查，一次别连起多个事件。
9. 停步后不 `EndWalk` → 一直显示 Mu，不回普通精灵（或反过来精灵/ Mu 叠影）。
10. 事件/陷阱前不 `EndMapUi` → 地图面板边框（`BGCHR_MAPUI_100`）和道具弹窗文字
    （`BGCHR_0_TEXT_POPUP`）都在 0x06002000，互相覆盖成乱码；事件后用
    `SyncFromWorld` 恢复地图 UI。
11. A 提示的调色板：图形来自 `Img_SystemObjects`，但颜色要用 `Pal_PlayRankTimeOBJ`
    （`config.c` 的做法），别直接用 `OBPAL_SYSTEM_OBJECTS`。
12. 交互/落地事件入口用 `PROC_CALL_2`，别用 `PROC_CALL` + `GOTO`：`RunCore` 会在
    本帧继续跑新状态的 repeat，导致 `NEEDS_SYNC` 在事件开始前恢复地图 UI，面板又
    铺回 0x2000。另外 `EndMapUi` 不会取消 pending 的 `ProcScr_StartMapUi`，要用
    `FreeMove_EndMapUi`。

## 验证

- 普通章节（flag 关）：光标、移动、动作、回合结束、状态、中断全部不变。
- 测试章（flag 开）：本步新增的那一个功能，加上进/退。
- 存档：菜单中断 → 重启 → 读档仍在探索、位置正确。
- 每步 `make all`；模拟器测试先获授权。

# FreeMovement 分步开发计划

> 配套设计稿：[freemovement.md](freemovement.md)。设计稿回答「怎么做」；这份计划回答
> 「先做哪一小块、怎么肉眼确认、怎么回退」。
>
> **实现位置**：`src/Core/FreeMu/`（`freemove.c` 生命周期、`freemove-unit.c`
> 操控单位/相机/隐藏 Mu、`freemove-ui.c` 菜单/状态画面/小地图、
> `freemove-internal.h` 模块内契约）。A/B 阶段的步骤表写的是
> `src/Common/gameflow/freemove.c`，现在都对应这个目录；后续新增的
> `freemove-move.c` / `freemove-interact.c` 也放这里。
>
> 总原则：**每一步只做一件小事，单独一个 commit，单独一次 `make all`，单独一次肉眼
> 检查与功能验证。** 任何一步出问题，只回退那一个 commit。

---

## 0. 十条施工规则

1. **一步一提交。** 不把「接分支」和「能走路」混在一个 commit 里。
2. **一步一构建。** 每步结束 `make all` 必须通过；失败就地修，不把坏状态留给下一步。
3. **flag 关闭时行为必须不变。** 前 5 步（A 阶段）在普通章节里应当零行为差异；
   `PLAY_FLAG_FREEMOVE` 只在测试 case 里打开。
4. **只碰计划内的文件。** 每步开头写明文件清单；临时想改别的，先拆成下一步。
5. **逻辑与数据分开。** 加交互类型时，先加 C 侧判定（空实现），下一个 commit 再加
   `EvtList*` 数据；反之亦然。
6. **不改既有阶段。** 不碰 `ProcScr_PlayerPhase` 的标签号、不碰 prep phase 共用号、
   不改 `ACTION_*`、不新增 `SUSPEND_POINT_*`。
7. **不引入自动存档。** 只走菜单「中断」。
8. **不用 `held` 判动作键。** 动作键一律 `pressed`；方向才用 `held`。
9. **每步留证据。** commit 正文写：改了什么、`make all` 结果、普通章节回归结论、
   测试章观察到的 3–5 条现象。
10. **测试要授权。** 模拟器/GDB 测试必须先得到用户明确指令；本计划里的「功能验证」
    默认指**用户手动试玩**或已获授权的测试。

---

## 1. 验证基线

### 1.1 三条验证线

| 验证线 | 怎么跑 | 看什么 |
|---|---|---|
| 普通章节回归 | 不开 flag，正常进第 1/2 章 | 光标、移动、范围、动作菜单、回合结束、状态画面全部和改动前一致 |
| 测试章功能 | testmenu → `FreeMove` case → `CHAPTER_TEST` | 本步新增的那一个功能 |
| 存档 | 菜单「中断」→ 重启 → 继续 | flag、位置、UI |

### 1.2 每步固定动作

```sh
git status --short                  # 只应有本步文件
git diff --stat                     # 对照「diff 预算」
make all                            # 必须通过
git diff                            # 逐 hunk 看，确认没有顺手改
```

### 1.3 肉眼确认的四个问题

1. diff 是否只落在本步声明的文件与符号上？
2. 有没有碰到 `ProcScr_PlayerPhase` / `prepphase.c` / `action.h` / 存档 chunk？
3. 新增的全局/字段是否有初始值？有没有未初始化路径？
4. flag 关闭时，普通章节的代码路径是否完全没变？

### 1.4 无行为步骤的 ROM 比对（可选）

A 阶段的多数步骤应当「flag 关闭时二进制行为不变」。需要更硬的证据时：

1. 在改动前 `make all`，保存 `fe6re.gba` 的副本；
2. 改动后再 `make all`；
3. 用现有 `bindiff.sh` / 手工 `cmp` 比较，屏蔽 `build_time`（`crt0` 里的
   `__DATE__`/`__TIME__` 字符串）后应逐字节相同；
4. 有差异就停下来，看是不是 linker 布局变化（新增未引用代码也会改布局，这种
   差异是预期的；行为差异才是问题）。

> A4 之后 ROM 布局会因为新增 proc/字符串而变化，所以「逐字节相同」只对 A1–A4 有意义；
> A5 起改用「普通章节行为回归」而不是字节比对。

---

## 2. 阶段总览

| 阶段 | 目标 | 步数 | 门禁 |
|---|---|---|---|
| A 脚手架 | 开关、头文件、空 proc、接分支、测试入口 | 5 | 普通章节零行为差异；测试 case 能进能出 |
| B 进入/退出/显示 | 选人、相机、Mu、地图 UI、状态画面、菜单、中断 | 5 | 不走路也能稳定停留与退出 |
| C 移动 | 转向、单步、连续、视野、陷阱、换人 | 6 | 能自由走，不穿墙/不叠人/不卡死 |
| D 交互 | 提示、访问、宝箱、门、商店、对话、失败处理 | 7 | 所有交互类型可用，一次性语义正确 |
| E 打磨 | 菜单、雾性能、地面道具、手感、存档全链路 | 5 | 手感/性能/存档通过 |
| F 验收 | 全矩阵回归、文档与清理 | 2 | 可交付 |

### 步数一览

| 步 | 目标 | 主要文件 | diff 预算 |
|---|---|---|---|
| A1 | `PLAY_FLAG_7` 改名 | `include/bm.h` | ≤ 5 行 |
| A2 | 最小头文件（ProcScr + 开关） | `include/freemove.h`（新） | ≤ 40 行 |
| A3 | 空 proc + API 桩 | `src/Common/gameflow/freemove.c`（新） | ≤ 80 行 |
| A4 | 接 `BmMain_StartPhase` + 章节清 flag | `bm.c`、`chapter.c` | ≤ 20 行 |
| A5 | 测试 case + 最小进/出 | `test-chapter.c`、`test_cases.h`、`freemove.c` | ≤ 120 行 |
| B1 | `Init`：选人/光标/相机/`gAction` | `freemove.c` | ≤ 80 行 |
| B2 | 隐藏 Mu + 地图 UI | `freemove.c` | ≤ 60 行 |
| B3 | 状态画面 R + 返回复原 | `freemove.c` | ≤ 80 行 |
| B4 | 菜单 L + 小地图 START | `freemove.c` | ≤ 120 行 |
| B5 | 菜单「中断」+ 读档回自由移动 | 测试/无代码或 ≤ 40 行 | ≤ 40 行 |
| C1 | ~~转向~~ 并入 C2 | — | — |
| C2 | 按一次走一格 | `freemove-move.c`（新）、`freemove.c` | ≤ 120 行 |
| C3 | 按住连续走（保持 Mu 不断档） | `freemove.c`、`freemove-move.c`、`freemove-internal.h` | ≤ 70 行 |
| C4 | 雾/视野逐格刷新（验证） | 无代码 | 0 |
| C5 | 踩踏陷阱 + 落地事件 | `freemove.c` | ≤ 60 行 |
| C6 | SELECT 换人 | `freemove.c`、`freemove-unit.c` | ≤ 100 行 |
| D0 | 可交互格的 A 提示 | `freemove.c` | ≤ 60 行 |
| D1 | 脚下 `VISIT` | `freemove.c` + 测试数据 | ≤ 100 行 |
| D2 | 宝箱 + 钥匙 | `freemove.c` | ≤ 100 行 |
| D3 | 门/吊桥（四邻，不看朝向） | `freemove-unit.c` / `freemove-ui.c` | ≤ 80 行 |
| D4 | 商店 + UI 恢复 | `freemove.c` | ≤ 40 行 |
| D5 | 对话 | `freemove.c` | ≤ 100 行 |
| D6 | 失败 SE、一次性核对 | `freemove.c` + 数据 | ≤ 40 行 |
| E1 | 完整菜单（离开确认/中断） | `freemove.c` | ≤ 100 行 |
| E2 | 雾刷新优化 | `freemove.c` | ≤ 60 行 |
| E3 | `TILE_COMMAND_INTERACT` + 地面道具 | `eventinfo.*` + `freemove.c` | ≤ 80 行 |
| E4 | 跑步动画 / 速度（不做 BUMP） | `freemove-move.c` | ≤ 100 行 |
| E5 | 存档全链路 + 跨章泄漏 | 测试/无代码 | ≤ 40 行 |
| F1 | 全矩阵回归 | 无代码 | 0 |
| F2 | 文档回填、清理死代码 | docs / 小清理 | ≤ 100 行 |

---

## 3. 逐步规格

### A 阶段：脚手架（不改变普通章节行为）

#### A1 把 `PLAY_FLAG_7` 改名为 `PLAY_FLAG_FREEMOVE`

- **目标**：先有一个语义明确的开关位，不接任何逻辑。
- **改动**：`include/bm.h` 的 enum 里一个标识符。
- **文件**：`include/bm.h`。
- **构建/静态**：
  ```sh
  grep -rn "PLAY_FLAG_7" src include    # 必须为空
  make all
  ```
- **肉眼**：diff 只有一行；值是 `(1 << 7)` 没变。
- **功能**：普通章节进入，光标/移动/动作/回合结束正常（应与改动前完全一致）。
- **回滚**：`git revert <A1>`。

#### A2 新增 `include/freemove.h`：只暴露跨 TU 契约

- **目标**：只把别的编译单元真正需要的两个东西放出去：`ProcScr_FreeMove`
  和开关 API；其余内部符号先留在 A3 的 `freemove.c` 里。
- **改动**：
  - `extern struct ProcScr CONST_DATA ProcScr_FreeMove[];`
  - `void FreeMove_Enable(void);`（A5 的测试章直接调；其余开关函数先 static）
- **文件**：`include/freemove.h`（新）。
- **构建**：
  ```sh
  arm-none-eabi-gcc ... -fsyntax-only .check_freemove.c   # 临时 TU，验证后删
  make all
  ```
- **肉眼**：头文件里没有 `struct FreeMoveProc`、没有 `L_FREEMOVE_*`、没有菜单表；
  这些都在 A3 的 .c 里，落地时一律 `static`。
- **功能**：无行为变化。
- **回滚**：删除文件即可。

> 头文件是契约，不是代码地图。把内部状态机暴露出去，只会让「改内部」变成「改公共
> 接口」；`static` 还能让编译器对未使用函数报错、允许内联。

#### A3 新增 `freemove.c`：空 proc + API 桩

- **目标**：让 `ProcScr_FreeMove` 可被链接，但没人调用；所有 API 先返回空/默认值。
- **改动**：
  - `#include "freemove.h"`；
  - `ProcScr_FreeMove = { PROC_19, PROC_MARK(PROC_MARK_2), PROC_ONEND(FreeMove_OnEnd), PROC_YIELD, PROC_END }`；
  - `FreeMove_OnEnd` 空实现；
  - `FreeMove_Enable/Disable/IsEnabled/RequestExit` 实现（只改 `gPlaySt.flags` / 找 proc）；
  - 其余函数先 `return FALSE/NULL` 或空。
- **文件**：`src/Common/gameflow/freemove.c`（新）。
- **构建**：`make all`；`arm-none-eabi-nm fe6re.elf | grep FreeMove` 能看到符号。
- **肉眼**：没有 `SpawnProc`、没有 `StartMapUi`、没有 `gMapUnit` 写入；proc 立即
  `PROC_END`。
- **功能**：无行为变化（还没接分支）。

#### A4 接分支：`BmMain_StartPhase` + `StartChapter` 清 flag

- **目标**：让 flag 有作用点，但**没有任何地方置位**，所以普通章节仍走 player phase。
- **改动**：
  - `bm.c` 的 `FACTION_BLUE` 分支加 `if (gPlaySt.flags & PLAY_FLAG_FREEMOVE)`；
  - `chapter.c` 的 `StartChapter` 加防御性清零；
  - `#include "freemove.h"`。
- **文件**：`src/Common/map/bm.c`、`src/Common/chapter/chapter.c`。
- **构建**：`make all`。
- **肉眼**：diff 只有 `if/else` 和三行 include/清零；没有动 `ProcScr_BmMain`。
- **功能**：普通章节完整走一遍（进章、移动、攻击、结束回合、下回合）；行为应与
  改动前一致。
- **回滚**：revert A4；A1–A3 可保留（无用代码）。

#### A5 测试入口：testmenu case + 最小「进/出」

- **目标**：能在一个受控场景里让 flag 打开、进入空 proc、按 B 退出；普通章节不受影响。
- **改动**：
  - `include/hacks/test_cases.h`：加 `TEST_CATEGORY_FREE_MOVE`、`TEST_CASE_FREE_MOVE`；
  - `src/Test/cases/...`：加一个菜单项，`test_probe_set_case(...)` +
    `test_scene_start_chapter(CHAPTER_TEST)`；
  - `src/Test/fixtures/test-chapter.c`：开场事件加
    `EvtFunc(TestFreeMove_Setup)`，里面按 `gTestMenuProbe.case_id` 调 `FreeMove_Enable()`；
  - `freemove.c`：最小 `FreeMove_Init`（`fm->unit = gActiveUnit`、cursor、相机）+
    `FreeMove_IdleLoop`（只处理 B → `Goto(EXIT)`）+ `FreeMove_Exit`（清 flag）。
- **文件**：4 个（2 个测试、1 个头、1 个 freemove）。
- **构建**：`make all`。
- **肉眼**：普通章节路径没有新分支（flag 仍为 0）；测试 case 只多了一个菜单项。
- **功能**：
  1. testmenu → `FreeMove` → 进入 `CHAPTER_TEST`；
  2. 画面停在地图（没有 player phase 光标），按 B；
  3. 进入敌方阶段（或章节流程继续）；
  4. 不进测试 case 时，普通章节行为不变。
- **回滚**：revert A5；flag 永远为 0，回到 A4 状态。

---

### B 阶段：进入、退出、显示（不走路）

#### B1 `Init` 做对：选人 / 光标 / 相机 / `gAction`

- **目标**：进入后稳定地「站在 Roy 身上」，相机居中，存档锚点正确。
- **改动**：`FreeMove_UnitIsControllable`、`FreeMove_SelectDefaultUnit`、
  `FreeMove_Init` 的完整版本（`gActiveUnit`/`gActiveUnitId`/`gAction.instigator`/
  cursor/`x_cursor`/camera）。
- **文件**：`freemove.c`。
- **构建**：`make all`。
- **肉眼**：没有 `StartMu`、没有 `StartMapUi`、没有 `RefreshUnitSprites` 以外的刷新；
  `gMapUnit` 只被 `RefreshEntityMaps` 写。
- **功能**：
  1. 进入探索：相机居中在 Roy；
  2. 按 B 退出：回到敌方阶段；
  3. 进入前把 Roy 换到地图另一侧（测试事件 `EvtMoveUnit`），进入后相机/光标应跟着他。
- **回滚**：revert B1。

#### B2 隐藏 Mu + 地图 UI

> 2026-12-12 修订（用户决定）：待机时显示普通 unit sprite，**只有走路时**才显示
> Mu。实现上 Mu 仍然只 `StartMu` 一次，但建好就 `HideMu(mu)`；走路 `ShowMu` +
> `HideUnitSprite`，停步反向切回。B2 因此只落「隐藏 Mu + 地图 UI」，可见的站立
> Mu 不再需要。

- **目标**：待机时保持普通地图精灵，开地图面板；为 C 阶段准备好隐藏的 Mu。
- **改动**：脚本加 `RefreshUnitSprites` → `StartMapUi`；`FreeMove_EnsureMu`
  （`StartMu` 后 `HideMu` + `ShowUnitSprite`）。
- **文件**：`freemove.c`。
- **构建**：`make all`。
- **肉眼**：待机路径没有 `HideUnitSprite`/`ShowMu`；Mu 只 `StartMu` 一次且立刻
  `HideMu`。
- **功能**：
  1. 进入后单位显示为普通地图精灵，地图面板显示 Roy；
  2. 面板跟随（先不动，只确认显示对）；
  3. 按 B 退出后没有残留 Mu、面板关闭。
- **回滚**：revert B2。

#### B3 状态画面：R 进入 / 返回复原

- **目标**：R 能看状态，关掉后地图/精灵/UI 正常。
- **改动**：`L_FREEMOVE_STATUS` + `FreeMove_OpenStatus` / `FreeMove_AfterStatus`
  （`InitBmDisplay` + `SetBlendNone` + `SyncFromWorld`）；`OpenStatus` 之后必须先
  `PROC_YIELD` 一帧——`SpawnProcLocking` 的锁从下一帧才挡住 proc，否则
  `AfterStatus` 会赶在状态画面初始化前跑。
- **文件**：`freemove.c`。
- **构建**：`make all`。
- **肉眼**：`AfterStatus` 里先 `InitBmDisplay` 再同步；没有重复 `StartModernStatScreen`。
- **功能**：
  1. R 开状态画面；翻页/关闭；
  2. 关闭后地图重画、地图精灵/面板回来（隐藏 Mu 重建）；
  3. 再按 B 仍能退出。
- **回滚**：revert B3（状态画面入口消失，其余不受影响）。

#### B4 菜单 L + 小地图 START

- **目标**：L 能开一个最小菜单，START 能开小地图；两者关闭后恢复。
- **改动**：`MenuInfo_FreeMove`（先只放 Status / Options / Leave）、
  `FreeMove_OpenMenu`、`FreeMove_OpenMinimap`、`L_FREEMOVE_MENU/MINIMAP` 标签。
  两处 `Open*` 之后都要 `PROC_YIELD` 一帧：菜单和小地图都自己 `LockGame`，锁只从
  下一帧开始挡住本 proc（同 B3）。
- **文件**：`freemove.c`。
- **构建**：`make all`。
- **肉眼**：菜单项的顺序/文本/宽高；`StartAdjustedMenu` 的参数（按单位屏幕位置
  决定放左/放右）；没有用 `MenuInfo_Map`（它的「終了」会杀 player phase）。
- **功能**：
  1. L 开菜单；B 关；Status 进状态画面；Options 进设置；Leave 结束探索；
  2. START 开小地图；关闭后地图/面板正常，相机和光标回到操控单位；
  3. 所有路径都能回到 idle，再按 B 退出。
- **回滚**：revert B4。

#### B5 菜单「中断」+ 读档回自由移动

- **目标**：尽早验证「flag 随存档落盘 + 读档重新选中 FreeMove」。
- **改动**：菜单加 Suspend（复用 `MapMenu_Suspend_Available/Select`）；
  如果读档异常，先只修 `StartChapter`/flag 的问题，不加新 suspend point。
- **文件**：`freemove.c`（菜单项）；必要时 `chapter.c` 一行。
- **构建**：`make all`。
- **肉眼**：没有新增 `SUSPEND_POINT_*`；没有改 `suspend_ui.c`。
- **功能**：
  1. 进入探索 → L → 中断 → 重启 → 继续中断存档；
  2. 读档后仍在探索模式（Mu/面板/相机），单位位置正确；
  3. 按 B 能退出；
  4. 普通章节中断/读档不受影响。
- **回滚**：revert B5。

> **门禁 B**：普通章节完整回归；测试章能进、能开菜单/状态/小地图、能中断读档、能退出。
> 此时**还不能走**，这是预期。

---

### C 阶段：移动（一次只加一种行为）

#### C1 转向（不移动）——已并入 C2，跳过

> 2026-12-12 决定：待机显示普通 unit sprite 后，地图精灵没有 4 向朝向，
> 「只转身」没有可验证的视觉。`facing` 改为内部状态（最后一次移动方向），
> 撞墙的转向/反馈不做：2026-12-12 决定 E4 也不做 BUMP。因此 C1 不单独落 commit，
> 直接做 C2。

#### C2 按一次走一格

- **目标**：把「一格」的完整链路（判定 → Mu → 提交）跑通，但**不做连续移动**。
- **改动**：新增 `freemove-move.c`（`CanStep`/`GetPressedDirection`/`TryStep`/
  `StartStep`/`BeginStep`/`WaitStep`/`CommitStep`）；`freemove.c` 的 IDLE 末尾调
  `FreeMove_TryStep` + `Proc_Break`，脚本加 `L_FREEMOVE_WALK`；内部头加移动字段与
  原型。方向用 `pressed` 边沿，天然满足「按住只走一格」，不需要 `wait_release`。
- **文件**：`freemove-move.c`（新）、`freemove.c`、`freemove-internal.h`。
- **构建**：`make all`。
- **肉眼**：`CommitStep` 里坐标与 `gMapUnit` 成对更新；没有 `func_fe6_08017EDC`；
  没有 `TURN_ENDED/HAD_ACTION`；`BeginStep` 才 `ShowMu` + `HideUnitSprite`，
  `CommitStep` 末尾 `RefreshUnitSprites` 后 `HideMu`（待机精灵策略要求每步恢复）。
- **功能**：
  1. 按右 → 走一格并停住（Mu 走路，落地变回地图精灵）；
  2. 按住右不放 → 仍只走一格；
  3. 松手再按 → 再走一格；
  4. 撞墙/地图边缘 → 不动，无卡死；
  5. 走上已占领格/雾中敌人格 → 不动。
- **回滚**：revert C2（回到 B 阶段，无移动输入）。

#### C3 按住连续走

- **目标**：把「按一次一格」改成「按住连续走」；连续走期间保持 Mu 可见，停步才切回
  普通地图精灵（避免每格闪一帧精灵）。
- **改动**：方向从 `pressed` 改 `held`；新增 `FREEMOVE_FLAG_WALKING` 与
  `FreeMove_EndWalk`：`BeginStep` 置位，`CommitStep` 落地后若还在走就
  `RefreshUnitSprites` + `HideUnitSprite` 保持 Mu，IDLE 里 `TryStep` 失败
  （松手/撞墙）或按动作键时 `EndWalk` 收起 Mu、`ShowUnitSprite`。
- **文件**：`freemove.c`、`freemove-move.c`、`freemove-internal.h`。
- **构建**：`make all`。
- **肉眼**：输入只改 `GetHeldDirection`；`CanStep`/`StartStep` 不变；`CommitStep`
  不再直接 `HideMu`，改由 `EndWalk` 统一收尾。
- **功能**：
  1. 按住方向连续走；松手停在格上，走路期间不闪精灵；
  2. 走一步的中途换方向 → 走完当前格再响应（下一次 IDLE 才读 held）；
  3. 连续走 10+ 格不卡、不跳格、相机跟随；
  4. 按住撞墙 → 停在墙前，精灵立即恢复，不卡死。
- **回滚**：revert C3。

#### C4 雾/视野（验证）逐格刷新 —— 验证步

- **目标**：雾章每走一格正确揭示/遮挡，且不出现「人不见了」。
- **现状**：`CommitStep` 的 `gPlaySt.vision != 0` 分支（`RefreshEntityMaps` +
  `RenderMap`）在 C2 就已落地，C3 又补了「刷新后按 `WALKING` 决定是否重隐藏精灵」。
  本步**只加测试入口、不加移动代码**：testmenu 的 `Free Move → Fog Walk`
  （`TEST_CASE_FREE_MOVE_FOG`）在 turn-1 事件里把 `gPlaySt.vision = 4`，不改章节数据。
- **文件**：`test_cases.h`、`cases/freemove/freemove_cases.c`、`test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：雾章刷新只发生在 `vision != 0`；无雾章节不进这个分支；连续走时 Mu
  不断档。
- **功能**：
  1. `Test → Free Move → Fog Walk` 进入后地图是雾的（视野半径 4）；
  2. 走一格：新格视野出现、离开的格重新变暗；面板/精灵不闪丢；
  3. `Walk Test`（无雾）行为不变（不进刷新）。
- **回滚**：无代码；有问题回 C2/C3 修，或转 E2 优化。

#### C5 踩踏陷阱 + 落地事件

- **目标**：火/桩触发；`event_list_move` 在落地时触发一次。
- **改动**：`FreeMove_CommitStep` 改为返回 `bool`，末尾设好 `gActiveUnit` /
  `gAction.instigator` 后 `return DoHandleStepTraps(proc)`；脚本 `WALK` 用
  `PROC_CALL_2` 并在后面 fallthrough 到 `STEP_EVENT`（`CALL_2(RunStepEvents)`，
  `RunStepEvents` 直接转 `StartAvailableMoveEvents`）。
- **测试数据**：`ChapterEventInfo_Test.event_list_move` 加 `EvtListTile(0x50,
  ..., 6, 6, TILE_COMMAND_NONE)`（章节旗标，给一瓶伤药、一次性；**别用 `FLAG_101`**，
  那是 Roy 阵亡的 Game Over 旗标）；自由移动 case 在 turn-1 事件里 `AddStepFireTrap(7, 5)`
  （从 Roy 出发点往上一格踩火）。
- **文件**：`freemove.c`、`freemove-move.c`、`freemove-internal.h`、`test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：调用前 `gAction.instigator == mover id`；`PROC_CALL_2` 而不是 `PROC_CALL`；
  陷阱演出期间 proc 被锁是预期的。事件/陷阱前必须 `EndMapUi()`——地图面板的
  `Img_MapUiElements`（`BGCHR_MAPUI_100` = 0x2000）和道具弹窗字形
  （`BGCHR_0_TEXT_POPUP` = 0x2000）共用同一段 VRAM，结束由 `NEEDS_SYNC` 的
  `SyncFromWorld` 恢复 UI。
- **功能**：
  1. 往上走一格踩火：掉 10 HP / 演出，之后仍能继续走（Mu 会重建）；
  2. 往左走到 (6,6)：触发 move 事件给伤药，章节旗标 `0x50` 只触发一次；
  3. 无事件/无陷阱的格子不影响移动。
- **回滚**：revert C5。

#### C6 SELECT 换人

- **目标**：在多个蓝方单位之间切换操控，相机与精灵跟随。
- **改动**：`FreeMove_UnitIsControllable`、`FreeMove_SelectDefaultUnit`、
  `FreeMove_SwitchUnit`（先 `EndWalk` + `EndAllMus`，再重设
  `gActiveUnit`/`gAction.instigator` + camera + `EnsureMu`，新单位的地图精灵可见）。
- **文件**：`freemove.c`、`freemove-unit.c`。
- **构建**：`make all`。
- **肉眼**：只遍历 `1 .. UNIT_AMOUNT_BLUE`；跳过死亡/未部署/被救/睡眠/狂暴/HIDDEN；
  换人后相机跳过去要 `RenderMap`；只有一个可控单位时播失败音。
- **功能**：
  1. SELECT 依次切换；相机跳过去，待机显示新单位的地图精灵；
  2. 切换后能走、能交互；
  3. 切到只剩一人时 SE，不崩。
- **回滚**：revert C6。

> **门禁 C**：能自由走；撞墙/边缘/雾/陷阱/落地事件/换人都正常；普通章节不受影响。

---

### D 阶段：交互（一次只加一种）

#### D0 可交互格的 A 提示

- **目标**：站在可交互格（脚下）时画 A 按钮，并且按 A 能触发事件。
- **改动**：新增 `freemove-interact.c`：`FreeMove_PutInteractHint`（只读脚下判定）+
  `FreeMove_TryInteract` + `FreeMove_StartInteract`（`EndMapUi` →
  `StartAvailableTileEvent` → `NEEDS_SYNC` 同步恢复）。`IdleLoop` 每帧画提示；按 A
  时切 `L_FREEMOVE_INTERACT`。**本步同时落了 D1 的最小版：只认 `TILE_COMMAND_VISIT`。**
- **调色板**：A 按钮图形用 `Pal_PlayRankTimeOBJ`（和 `config.c` 一致），加载到空闲的
  `OBPAL_MOVEPATH` 后 `PutSysAButton(..., FREEMOVE_A_PAL)`；每帧画提示时重设。
- **脚本**：`L_FREEMOVE_INTERACT` 必须用 `PROC_CALL_2`（`StartInteract` 返回
  FALSE）。用普通 `PROC_CALL` 时同帧的 IDLE repeat 会先跑 `NEEDS_SYNC` 的
  `RestoreMapUi`，在事件开始前把面板重新铺到 0x2000。`EndMapUi` 也要用
  `FreeMove_EndMapUi`，连 pending 的 `ProcScr_StartMapUi` 一起结束。
- **测试数据**：(6,6) 放 `TILE_COMMAND_VISIT` 的 tile 事件（章节旗标 `0x51`，按 A
  给伤药、只触发一次；触发后 A 提示消失）；自动落地 move 事件挪到 (5,6)，避免
  「自动触发完再显示 A」的混淆。
- **文件**：`freemove-interact.c`（新）、`freemove.c`、`freemove-internal.h`、
  `test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：每帧只画不写；`OnMain` 会 `ClearSprites`，不需要手动擦；没有开 proc。
- **功能**：站到 (6,6) → 出现 A；按 A → 触发 VISIT（给伤药）、弹窗正常、面板恢复；
  走开 → A 消失。连续走时提示按「本步目标格」画，一路过可交互格会稳定显示一整步
  （约 8 帧），不会只闪 1 帧。
- **回滚**：revert D0。

#### D1 脚下 `VISIT`（村庄/房屋）

> 2026-12-12：A 触发 VISIT 的核心已随 D0 落地；本步剩余的是 VISIT 的完整数据形态
> （`EvtListTileMapChange`、一次性旗标、对话/地图变化），不再单独新增 C 侧入口。

- **目标**：按 A 触发脚下 `TILE_COMMAND_VISIT` 事件。
- **改动**：`Interact`/`TryTileEvent`（只允许 `VISIT`）；`AfterEvent` 同步。
  测试章加一条 `EvtListTileMapChange`。
- **文件**：`freemove.c` + `test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：交互前 `EndMapUi`；事件起完直接 return；`AfterEvent` 在锁释放后跑。
- **功能**：
  1. 站村庄按 A：台词 + 道具 + 地图变化；
  2. 再按 A：不重复（旗标）；
  3. 事件后地图 UI 回来，能继续走。
- **回滚**：revert D1。

#### D2 宝箱 + 钥匙

- **目标**：脚下 `TILE_COMMAND_CHEST`，检查/消耗钥匙，给道具/钱。
- **改动**：`FreeMove_IsFootTileInteractable` 加 `TILE_COMMAND_CHEST`；
  `FreeMove_StartInteract` 先 `GetUnitKeyItemSlotForTerrain(unit, TERRAIN_CHEST)`
  （盗贼自动走 `IID_LOCKPICK`），没有就 `PlaySe(SONG_6C)` 返回；有则设
  `gAction.id = ACTION_CHEST` / `item_slot` 后**直接复用原版 `DoItemKeyAction()`**
  （消耗钥匙 + `StartAvailableChestTileEvent` + 邻接门 + `SONG_B1`）。VISIT
  本来就等价于原版 `DoVisitAction`（`StartAvailableTileEvent`），没有手搓逻辑。
- **测试数据**：测试章改用自己的地图变化资产（`PLIST_TEST_MAPCHG` →
  `MapChange_Test`）：`(5,5)` 开箱后换成 `CHEST_OPENED` 图块；
  `EvtListChest(TEST_FLAG_FREE_MOVE_CHEST, IID_VULNERARY, 0, 5, 5,
  TILE_COMMAND_CHEST)`；`(6,6)` 的 VISIT 改成给 `IID_CHESTKEY`。
- **文件**：`freemove-interact.c`、`test-chapter.c`、`include/hacks/test_chapter.h`、
  `include/constants/chapterassets.h`、`gameinfo/chapterinfo/chapterinfo_{assets,data}.c`。
- **构建**：`make all`。
- **肉眼**：先判定「脚下有宝箱事件」再消耗；没有钥匙时不消耗；宝箱打开后旗标置位，
  A 提示消失。
- **功能**：
  1. 没钥匙按 A（先在 (5,5) 试）：失败音，箱子不开、钥匙不变；
  2. 到 (6,6) 按 A 拿到宝箱钥匙，再回 (5,5) 按 A：开箱、地图变化、钥匙消耗、
     道具入包；
  3. 再按不重复。
- **回滚**：revert D2。

#### D3 门 / 吊桥

- **目标**：相邻四格 → 开 `TILE_COMMAND_DOOR/BRIDGE`。
- **改动**：`FreeMove_FindInteractTarget`：脚下优先（VISIT/CHEST），否则按
  **上、下、左、右** 固定顺序扫四邻找 `DOOR/BRIDGE`；A 提示画在目标格上。
  `FreeMove_StartInteract`：
  - DOOR：`GetUnitKeyItemSlotForTerrain(TERRAIN_DOOR)`，有钥匙则设
    `gAction(ACTION_DOOR, item_slot)` 后复用 `DoItemKeyAction()`；
  - BRIDGE：`GetUnitKeyItemSlotForTerrain(TERRAIN_DRAWBRIDGE)`，有钥匙则
    `UnitUpdateUsedItem` + `StartAvailableBridgeTileEvent`（FE6 没有桥的
    `DoItemKeyAction` 支路，只能按同样步骤补）+ `SONG_B1`；
  - 无钥匙：失败音，不消耗。
- **测试数据**：(3,5) 门（`EvtListDoor`，地图变化 id 1 → 草地）、(1,5) 吊桥
  （`EvtListDrawbridge`，id 2 → 桥地形）；Roy 在 turn-1 事件里直接带门钥匙/吊桥钥匙；
  宝箱改成给 4000G、落地 move 事件改成给 100G（避免背包满触发弃置菜单）。
- **文件**：`freemove-interact.c`、`test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：只对 `DOOR/BRIDGE` 做四邻扫描，不对宝箱做（宝箱仍只认脚下）；钥匙
  消耗只在成功时发生；代码里不读 `fm->facing`。
- **功能**：
  1. 站在门旁边按 A：门开、门钥匙 -1（四个方向都行）；
  2. 站在两个门中间：按固定顺序开第一个；
  3. 无钥匙失败；吊桥同理。
- **回滚**：revert D3。

> 2026-12-12 决定：待机显示普通 sprite 后没有可见朝向，也没有「原地转身」操作，
> 所以门/吊桥不按 facing 判定（四邻优先）。`fm->facing` 只作为内部状态保留。

#### D4 商店 + UI 恢复

- **目标**：`ARMORY/VENDOR/SECRET` 能开，关店后地图 UI 回来。
- **改动**：`FreeMove_IsFootCommandInteractable` 加 `ARMORY/VENDOR`；`SECRET`
  用 `FindUnitItemSlot(unit, IID_MEMBERCARD)` 判定（和 `CheckAvailableShopTileEvent`
  一致）。A 仍走原版 `StartAvailableTileEvent`：商店的
  `ARMORY/VENDOR/SECRET` 分支会 `Start*ScreenOrphaned`，内部 `EndMapUi` +
  `ProcScr_Shop`；关店时 `InitBmDisplay` + `UnlockGame`，之后自由移动的
  `NEEDS_SYNC → SyncFromWorld` 把地图 UI/Mu/精灵恢复回来。没有在 C 侧写买卖逻辑。
- **测试数据**：`(4,4)` 放一个可重复的军具店（`EvtListShop(0, ShopItems_Test,
  4, 4, TILE_COMMAND_ARMORY)`，商品铁剑/伤药）。
- **文件**：`freemove-interact.c`、`test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：没有在 C 侧写买卖逻辑；关店后的恢复只走 `RestoreMapUi`；`SECRET`
  无会员卡时连 A 提示都不出现。
- **功能**：
  1. 站到 (4,4) 按 A：军具店打开；
  2. 关店后地图面板、Mu、精灵都回来，能继续走；
  3. 再按 A 能重新进店（商店是可重复事件）；
  4. 商店里钱/买卖正常。
- **回滚**：revert D4（商店入口消失，其余交互不受影响）。

#### D5 对话

- **目标**：相邻 NPC 按 A 触发 `event_list_talk`。
- **改动**：`FreeMove_FindInteractTarget` 在「脚下 → 门/吊桥」之后加相邻单位：
  四邻里有 `event_list_talk` 的 unit 就是目标（`CheckAvailableTalkEvent` 两种 pid
  顺序都查），A 提示画在 NPC 格上。`FreeMove_StartInteract` 命中对话时设
  `gAction.target`（同 `DoTalkAction`）后按命中的顺序 `StartAvailableTalkEvent`；
  仍走 `NEEDS_SYNC → SyncFromWorld` 恢复 UI。
- **测试数据**：`event_list_talk` 加 Roy ↔ `PID_CHAPTER1_BANDIT`（旗标 0x56，
  一次性）；山贼在 Roy 出生点右边 (8,6)，开局就能测。台词用 `EvtTalk(MSG_655)`：
  这个重构版的文本表里 `MSG_008` 解出来是空串，对话框会立刻关掉（不是交互失败）。
- **文件**：`freemove-interact.c`、`test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：只查相邻 4 格；跳过死亡/HIDDEN/未部署；不查自己；门/吊桥优先于对话。
- **功能**：
  1. 站 NPC 旁按 A：对话；
  2. 数据只写一个方向时，两个方向都能触发；
  3. 对话完能继续走。
- **回滚**：revert D5。

#### D6 失败 SE、一次性核对

- **目标**：把「没交互」「没钥匙」「没会员卡」等失败路径统一成可感知反馈。
- **改动**：`IdleLoop` 按 A 且 `FreeMove_TryInteract` 为假时 `PlaySe(SONG_6C)`；
  宝箱/门/桥的无钥匙分支已在 `StartInteract` 里播失败音且不消耗；`SECRET`
  没会员卡时目标扫描直接不认，A 落到「无目标 → 失败音」。测试章加一条旗标 0 的
  可重复告示牌 `(5,4)`，以及 `(6,4)` 一条秘密店事件（没有会员卡，验证 gate）。
- **文件**：`freemove.c`、`test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：失败路径没有 `StartEvent`、没有 `UnitUpdateUsedItem`。
- **功能**：
  1. 空格按 A：失败音，不弹事件；
  2. 无钥匙/无卡：失败音，物品/旗标不变；
  3. 可重复告示牌每次都能看；一次性事件只触发一次。
- **回滚**：revert D6。

> **门禁 D**：所有交互类型可用；失败路径不消耗；一次性语义正确；每位交互后 UI 恢复。

---

### E 阶段：打磨与存档

#### E1 完整菜单：离开确认、Suspend

- **目标**：菜单最终形态；「探索終了」带确认；「中断」可用。
- **改动**：`MenuInfo_FreeMove` 四项（已有）；「探索終了」不再直接置
  `PENDING_END`，而是置 `FREEMOVE_FLAG_LEAVE_CONFIRM` 并关菜单：
  - `FreeMove_AfterMenu` 看到后置 `FREEMOVE_FLAG_CONFIRMING`，用
    `StartMenu(&MenuInfo_FreeMoveConfirm)` 弹「はい/いいえ」（`JTEXT`，LockGame 型）；
  - `IdleLoop` 在 `CONFIRMING` 时等 `ProcScr_Menu` 消失：`はい` 已置
    `PENDING_END` 走 EXIT，`いいえ` 则 `RestoreMapUi` 继续探索。
- **文件**：`freemove-ui.c`、`freemove.c`、`freemove-internal.h`。
- **构建**：`make all`。
- **肉眼**：没有直接用 `MenuInfo_Map`；没有 `Proc_End` 自由移动 proc 的菜单 handler；
  确认菜单是独立的 LockGame 菜单，不复用主菜单的 DOOM 子菜单路径。
- **功能**：
  1. 探索終了 → 确认 → はい回敌方阶段；いいえ回到探索、面板恢复；
  2. 中断 → 读档 → 回探索；
  3. Options/Status 正常。
- **回滚**：revert E1。

#### E2 雾刷新优化（可选）

- **目标**：减少雾章逐格的整屏重绘。
- **改动**：`CommitStep` 调 `FreeMove_RefreshFogAround`：只有操控中的单位在动，
  视野变化一定落在他旧/新位置的视野菱形并集里——把并集借 `gMapOther` 临时算出来
  （**不新增 RAM**，`MapFill` + 两次 `MapAddInRange`），`RefreshEntityMaps` 后只对
  并集里且在屏幕窗口内的格子 `PutMapMetatile` + `EnableBgSync(BG3_SYNC_BIT)`。
  视野大于 5 时并集可能比整屏大，退回 `RenderMap`。`RefreshEntityMaps` 仍每格调用
  （还要更新 `gMapUnit`/hidden/精灵）。
  **开关**：`include/configs/configs.h` 的 `CONFIG_FREEMOVE_FOG_FAST_REFRESH`
  （默认 1）；置 0 时整段优化不参与编译，回到逐格 `RefreshEntityMaps + RenderMap`。
- **文件**：`freemove-move.c`。
- **构建**：`make all`。
- **肉眼**：TM 用 `(x - anchor) & 0xF` 的环形映射，和 map task 的列/行补画一致；
  没有新增静态/EWRAM 变量（`gMapOther` 是已有的临时刻度图，AI/事件用前都会 `MapFill`）；
  无雾章仍不刷新；地图变化（宝箱/门/桥）仍走整屏 `RenderMap`。
- **功能**：雾章连续走 20+ 格，视野每格正确变化、无整屏闪烁/掉帧。
- **回滚**：revert E2（回到逐格 `RefreshEntityMaps + RenderMap`）。

#### E3 `TILE_COMMAND_INTERACT` + 地面道具

- **目标**：新增交互命令，支持「地上的东西/告示牌」，不消耗钥匙。
- **改动**：`TILE_COMMAND_INTERACT = 0x1E`（`include/eventinfo.h`）；
  `StartAvailableTileEvent` 加 case：`StartEventFromInfo(&info); return;`
  （`src/Common/event/eventinfo.c`）；`FreeMove_IsFootCommandInteractable`
  把它算进脚下可交互（复用通用 `StartAvailableTileEvent` 分支，不走钥匙）。
- **测试数据**：`(4,6)` 地面道具，`EvtListTile(TEST_FLAG_FREE_MOVE_GROUND(0x57),
  ..., 4, 6, TILE_COMMAND_INTERACT)`；脚本 `EvtGiveItemTo(IID_VULNERARY,
  PID_ALEN)`（给 Alen，避免 Roy 背包满触发弃置菜单）。
- **文件**：`include/eventinfo.h`、`src/Common/event/eventinfo.c`、
  `freemove-interact.c`、`test-chapter.c`。
- **构建**：`make all`。
- **肉眼**：数值 `0x1E`（0x17–0x1C 原本空着）；只影响新数据；普通章节 tile 事件
  不受影响；`INTERACT` 不检查/不消耗钥匙。
- **功能**：站到 (4,6) 按 A：给 Alen 一瓶伤药（道具弹窗），一次性；再按无效。
- **回滚**：revert E3。

#### E4 手感（无 BUMP）：跑步动画 / 速度（不做 BUMP）

> 2026-12-12 决定：**不做撞墙 BUMP**。待机显示普通精灵的策略下，BUMP 需要临时显示
> Mu，收益低、还会和走/停切换打架；撞墙就是「不动」。

- **目标**：连续走动画顺；速度可调。
- **改动**：去掉 `FREEMOVE_STEP_SPEED` 常量，改用 `include/configs/configs.h` 的
  `CONFIG_FREEMOVE_WALK_SPEED_Q4`（默认 `0x20` = 2 px/帧 = 8 帧/格，和普通步兵
  步行一致；旧值 `0x18` 约 11 帧/格）。动画仍是「每格 `SET_SPEED/FACE/MOVE/HALT`」，
  连续走复用同一个隐藏 Mu；不带 HALT 的跑步脚本先不做（需要自己数 `move_clock_q4`）。
  **关键修复**：`FreeMove_ShowWalkMu` 只在 Mu 丢失时重建，不再每格调
  `FreeMove_EnsureMu`——`EnsureMu → SetMuDefaultFacing → SetMuFacing →
  SetSpriteAnimId → AnimRunFirstFrame` 会把走路动画重置回第一帧，导致看起来
  永远停在第一帧。
- **文件**：`freemove-move.c`、`include/configs/configs.h`。
- **构建**：`make all`。
- **肉眼**：速度只影响 `move_config`，不改 `config_walk_speed`；没有 `MOVE_CMD_BUMP`。
- **功能**：连续走脚步/动画连贯；改宏即可调速度档位。
- **回滚**：revert E4。

#### E5 存档全链路 + 跨章泄漏

- **目标**：确认「中断/普通存档/章节切换」都不会丢/漏 flag。
- **改动**：预期无代码；如果发现泄漏，只在 `StartChapter` / `FreeMove_Exit` 修。
- **文件**：无（或 1 行）。
- **构建**：`make all`。
- **肉眼**：没有新增存档字段；没有改 chunk。
- **2026-12-12 静态核对结论（无代码改动）**：
  - 普通存档：`struct GameSaveBlock` 直接内嵌 `struct PlaySt`，bit7 随档保存；
    读普通档走 `GC` 的 `StartChapter`，而 `StartChapter` 里有
    `gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE`，所以下一章从「清掉」开始，由开场/
    回合事件重新决定。
  - 中断：`struct SuspendSaveBlock` 内嵌 `struct PlaySt` + `struct Action`
    （`gAction.instigator` 也在），读档走 `ResumeChapterFromSuspend`（不清 bit7）
    → `ResumeMapMainDuringPhase` → `BmMain_StartPhase` 看到 bit7 →
    `ProcScr_FreeMove`，并在 `Init` 里按 `gAction.instigator` 认人。
  - 章节结束/切章：`StartChapter` 清 bit7；`FreeMove_Exit` / `FreeMove_OnEnd`
    也会清（含外部 `Proc_End` 的兜底）。
  - 中途 `EvtSetMap`：`JumpToChapterDirectly` 不清 bit7；事件结束后 free move
    的 `SyncFromWorld` 会发现操控单位已不可控 → 选默认单位，失败则 `EXIT`，
    `OnEnd` 清 flag。属于「由事件显式决定」的边界，不加代码。
  - `PLAY_FLAG_FREEMOVE` 是 bit7，查过其他模块没有占用。
- **功能**：
  1. 中断 → 重启 → 读档：探索模式、位置正确；
  2. 普通存档 → 读档 → 重开章节：开场事件重新决定是否探索；
  3. 探索章结束 → 下一章：flag 已清，下一章正常 player phase；
  4. 中途 `EvtSetMap`：按事件显式决定。
- **回滚**：无代码则无。

> **门禁 E**：手感可接受；雾章不卡；地面道具可用；三种存档路径正确。

---

### F 阶段：验收

> 延伸阅读：战斗场景往返（可操作战斗 + 返回原状态）与存档扩展的讨论记录见
> [freemovement-scene-return.md](freemovement-scene-return.md)。

#### F1 全矩阵回归

- **目标**：一次完整的手动验收。
- **内容**：
  1. 普通章节（flag 关）：第 1、2 章各跑 3 回合，光标/移动/攻击/杖/商店/状态/
     回合结束/中断；
  2. 测试章（flag 开）：进入/走路/撞墙/雾/陷阱/访问/宝箱/门/商店/对话/换人/
     状态/菜单/小地图/离开/中断读档；
  3. 边界：地图四角、只有一人、无钥匙、无会员卡、事件切章。
- **产物**：在 commit 正文或 `docs/reports` 里记录结论（是否写报告按 AGENTS）。
- **回滚**：不需要；有问题回到对应阶段修。

**验收单（可照着点，逐项打勾/记问题）**

A. 普通章节（flag 关，`StartChapter` 会清 bit7）
- [ ] 第 1 章跑 3 回合：光标、单位移动、攻击、杖、商店、状态、回合结束正常；
- [ ] 中断存档 → 返回标题 → 读中断：位置/回合/单位正确；
- [ ] 普通存档 → 读档 → 重开本章：回到正常 player phase（不是自由移动）。

B. 测试章 `Test → Free Move → Walk Test`
- [ ] 进入：相机居中、面板出现、Roy 为普通精灵；
- [ ] 单步/按住走：8 帧/格，Mu 走路帧连续；转向从新方向第一帧；
- [ ] 撞墙/敌人：只停住，不抖动、不穿墙、不叠人；
- [ ] 空地按 A：失败音，无事件；
- [ ] `(6,6)` A：一次性给宝箱钥匙（A 提示随后消失）；
- [ ] `(5,6)` 落地：一次性给 100G；
- [ ] `(5,5)` 宝箱：无钥匙时失败音不消耗；拿钥匙后开箱 → 4000G + 地图变化 + 钥匙消耗；
- [ ] `(3,5)` 门 / `(1,5)` 吊桥：A 提示在目标格，打开后提示消失、钥匙消耗；
- [ ] `(4,4)` 军具店：开/关店后地图面板、精灵、光标恢复；可重复进；
- [ ] `(5,4)` 告示牌：每次按 A 都能看（flag 0）；
- [ ] `(6,4)` 秘密店：无会员卡时连 A 提示都不出现，按 A 失败音；
- [ ] `(8,6)` 山贼对话：对话框出现（MSG_655），一次性；结束后能继续走；
- [ ] `(7,5)` 火陷阱：掉 10 HP + 演出，之后仍能走；
- [ ] SELECT 换人：相机/光标/面板跟随，新单位能走；
- [ ] R 状态画面：返回后整屏重建、面板恢复；
- [ ] L 菜单：状況/設定/中断可用；探索終了弹「はい/いいえ」，いいえ恢复面板，はい退出；
- [ ] START 小地图：浏览后返回，相机/光标回到操控单位；
- [ ] 中断读档：回探索模式、人/位置正确、能继续走。

C. 雾（`Fog Walk`）
- [ ] 进入后视野半径 4；连续走 20+ 格，亮/暗逐格正确、无整屏闪烁；
- [ ] 陷阱/交互/面板在雾章正常；
- [ ] `CONFIG_FREEMOVE_FOG_FAST_REFRESH=0` 对照构建：视野同样正确（性能不同）。

D. 边界
- [ ] 地图四角：相机 clamp，走不出去；
- [ ] 只有一人可控：SELECT 播失败音，不崩；
- [ ] 无钥匙/无会员卡：不消耗、不置旗标；
- [ ] `EvtSetMap` 事件（如有）：按事件显式决定，不卡死。
- [ ] 跳图 demo：走到 `(4,7)` 按 A → 淡出后切到第 7 章地图（`(8,13)` 附近
      Roy + 一个山贼），FreeMove 面板/精灵在新区恢复、能继续走；`gPlaySt.chapter`
      变成 7（这是只跳不回的演示）。

#### F2 文档回填与清理

- **目标**：把实现中偏离设计稿的地方回填到 `freemovement.md` /
  `phase-internals.md`；删掉临时调试代码/未用函数。
- **改动**：文档 + 小清理。
- **构建**：`make all`。
- **肉眼**：`git diff` 只有文档/删除；没有行为变化。
- **功能**：无行为变化。
- **回滚**：revert F2。
- **已完成（2026-12-12）**：
  - 进度表 A1–E5 的 hash 全部回填，E3 标注「按决定跳过」；
  - `include/freemove.h` 的过期注释改成现状（测试章 turn-1 事件直接调
    `FreeMove_Enable`）；
  - FreeMu 模块的 `FreeMove_*` 符号逐个 grep，均有调用点；无 `TODO/FIXME/printf`
    调试残留；公共头只剩 `ProcScr_FreeMove` / `FreeMove_Enable`；
  - `PLAY_FLAG_7` 无引用、`make all` 通过（Gate A 的两条静态项）。

---

## 4. 每步提交模板

```
freemove: <step id> <一句话>

- 本步只做：...
- 关键符号：...

Verified:
- make all
- 普通章节（flag off）：...
- 测试章（flag on）：...

Co-Authored-By: DeepSeek-V4.1-Flash <noreply@deepseek.com>
```

规则：

- 标题以 `freemove:` 开头，方便 `git log --grep` 找整条线；
- 正文写「本步只做」；如果发现顺手改了别的，拆出去；
- `Verified` 只写真的做过的（手动试玩/已授权测试）；
- 不写「应该可以」这种没验证的结论。

---

## 5. 阶段门禁（Gate）

每阶段结束，逐条打勾才进下一阶段：

### Gate A

- [x] `grep -rn "PLAY_FLAG_7"` 为空；（F2 核对：无结果）
- [ ] 普通章节完整回归（与改动前一致）；
- [ ] 测试 case 能进入/退出，flag 打开时走 `ProcScr_FreeMove`；
- [x] `make all` 通过。

### Gate B

- [ ] 进入后相机/光标/单位正确；
- [ ] Mu 站立、地图面板显示；
- [ ] R/L/START/中断均可用且能恢复；
- [ ] 按 B 退出后无残留（Mu/UI/flag）。

### Gate C

- [ ] 连续走、撞墙、边缘、雾、陷阱、落地事件、换人；
- [ ] 不穿墙、不叠人、不卡死、不丢人；
- [ ] 普通章节不受影响。

### Gate D

- [ ] 访问/宝箱/门/商店/对话/地面道具；
- [ ] 无钥匙/无卡不消耗；
- [ ] 一次性旗标正确；
- [ ] 每类交互后 UI 恢复。

### Gate E

- [ ] 离开确认；
- [ ] 雾性能可接受；
- [ ] 三种存档路径正确；
- [ ] 跨章不泄漏 flag。

### Gate F

- [ ] 全矩阵回归；
- [ ] 文档回填；
- [ ] 无死代码/调试残留。

---

## 6. 进度跟踪表

> 每完成一步，把 commit 短 hash 填进来；不要改设计稿的结论，只在备注里写偏差。

| 步 | 状态 | commit | 备注 |
|---|---|---|---|
| A1 | [x] | b0e8dd7f | |
| A2 | [x] | 8f8062a1 | 与 A3/A4 同一个 commit |
| A3 | [x] | 8f8062a1 | |
| A4 | [x] | 8f8062a1 | |
| A5 | [x] | 8f7ca73b | |
| B1 | [x] | e89cc7f1 | |
| B2 | [x] | c1c1890f | 改为「待机显示地图精灵、隐藏 Mu」 |
| B3 | [x] | 4905b5cc | |
| B4 | [x] | c1e7c8a6 | |
| B5 | [x] | 52b87fe2 | |
| C1 | [x] | — | 并入 C2，不单独提交 |
| C2 | [x] | 1d8ba120 | 新增 `freemove-move.c` |
| C3 | [x] | 96f16281 | `WALKING` + `EndWalk`，连续走不闪精灵 |
| C4 | [x] | db5770e0 | 验证步：新增 Fog Walk case |
| C5 | [x] | d29fd9aa | 火陷阱 (7,5) + move 事件 (6,6) |
| C6 | [x] | e0c0263b | 换人后 RenderMap |
| D0 | [x] | ea0c35f5 | A 提示 + VISIT（最小 D1 一起落地） |
| D1 | [x] | ea0c35f5 | VISIT；一次性旗标由 8823add0 收尾 |
| D2 | [x] | 5d728b40 | 宝箱复用 `DoItemKeyAction`；测试章 `MapChange_Test` |
| D3 | [x] | 56ee0df5 | 四邻门/吊桥；门复用 `DoItemKeyAction` |
| D4 | [x] | c8b8a33c | 商店；关店后 `SyncFromWorld` 恢复 |
| D5 | [x] | 67be4938 | 对话；两种 pid 顺序都查 |
| D6 | [x] | d1b7a701 | 失败音 + 一次性/可重复测试点 |
| E1 | [x] | d9789c2b | 探索終了确认菜单（はい/いいえ） |
| E2 | [x] | d37bf46f | 雾章只重画旧/新视野并集；`CONFIG_FREEMOVE_FOG_FAST_REFRESH` |
| E3 | [x] | —（待提交） | `TILE_COMMAND_INTERACT` + 地面道具 |
| E4 | [x] | 00a9f144 | `CONFIG_FREEMOVE_WALK_SPEED_Q4`；修走路动画每格重置 |
| E5 | [x] | 7452a89a | 静态核对存档/中断/切章，无代码 |
| F1 | [ ] | | 全矩阵回归（待手测/授权模拟器） |
| F2 | [ ] | | 文档回填 + 死代码检查（进行中） |

---

## 7. 依赖、风险与回退

### 7.1 依赖关系

- A1–A4 是线性依赖；A5 依赖 A4。
- B1–B5 依赖 A5；B3 依赖 B2（Mu/UI），B4 依赖 B2，B5 依赖 B4。
- C2 依赖 B2；C3 依赖 C2；C4/C5/C6 依赖 C2（C1 已并入 C2）。
- D0 依赖 B2；D1 依赖 D0；D2/D3 依赖 D1；D4 依赖 D1（商店也走 `AfterEvent`）；
  D5 依赖 D1（复用 `AfterEvent`）；D6 依赖 D1–D5。
- E1 依赖 B5/D1；E3 依赖 D1；E4 依赖 C3；E5 依赖 B5/E1。

### 7.2 主要风险

| 风险 | 触发步 | 表现 | 处置 |
|---|---|---|---|
| Mu 与地图精灵叠影 | B2/C2/C3 | 两个人 | 走路中刷新后重新 `HideUnitSprite`；停步 `EndWalk` 收 Mu |
| 事件后不能走 | D1 | 卡在 idle | `AfterEvent` 的 `SyncFromWorld` |
| 商店后 UI 没了 | D4 | 面板消失 | `RestoreMapUi` |
| 读档回普通阶段 | B5/E5 | 玩家阶段 | 查 flag 是否落盘 |
| 雾章掉帧 | C4 | 卡顿 | E2 优化 |
| 交互重复 | D1/D2 | 反复触发 | 用 `pressed` + 旗标 |
| 撞墙卡死 | C2 | 无法继续 | `WaitStep` 必须能在 Mu 无效时 `Break` |
| 换人后旧 Mu 残留 | C6 | 两个单位 | `EndAllMus` + `EnsureMu` |
| 事件队列溢出 | D1 | 内存异常 | 一次只起一个事件；独立修上界 |

### 7.3 回退策略

- 每一步一个 commit；回退只 revert 该步。
- 如果后面的步骤依赖它，按「从后往前」revert 到目标步。
- A 阶段的代码可以长期保留（flag 关闭时是死代码）；不需要为了回退删头文件。
- 如果某步改动超过预算，说明拆得不够细：**先 revert，再拆成两步**，不要硬塞。

---

## 8. 一页纸总结

```
A1 flag 改名
A2 头文件
A3 空 proc
A4 接分支（flag 仍关）
A5 测试 case（进/出）
--------------------------------  Gate A：普通章节零差异
B1 Init（人/相机/锚点）
B2 隐藏 Mu + 地图 UI
B3 状态画面
B4 菜单 + 小地图
B5 中断读档
--------------------------------  Gate B：能停、能退、能读档
C1 转向（并入 C2）
C2 一次一格
C3 按住连续
C4 雾/视野（验证）
C5 陷阱 + 落地事件
C6 换人
--------------------------------  Gate C：能走
D0 A 提示
D1 访问
D2 宝箱
D3 门/吊桥（四邻）
D4 商店
D5 对话
D6 失败/一次性
--------------------------------  Gate D：能交互
E1 菜单定稿
E2 雾性能
E3 地面道具
E4 手感（无 BUMP）
E5 存档全链路
--------------------------------  Gate E：可打磨完
F1 全矩阵回归
F2 文档/清理
--------------------------------  Gate F：可交付
```

每一步都小到可以**十分钟内看完 diff、五分钟内试出来**；任何一步不对劲，revert
那一个 commit 就回到上一步。

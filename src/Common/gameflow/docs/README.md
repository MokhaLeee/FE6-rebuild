# gameflow 模块文档

这个目录覆盖 `src/Common/gameflow/` 的两条主流程，外加一篇自由移动的**设计稿**
和一篇跨模块**调研笔记**；目标是**改代码时的参考手册**，不是源码导读。

| 文档 | 覆盖对象 | 什么时候看 |
|---|---|---|
| [gamecontroller.md](gamecontroller.md) | 游戏主状态机：开机 → 序章 → 标题 → 主菜单 → 章节 → 结局 / 擦档 | 要改「游戏去哪」「章节前后流程」「GAME_ACTION 语义」 |
| [playerphase.md](playerphase.md) | 玩家阶段：光标 → 移动 → 范围 → 动作 → 收尾 → 再移动 | 要改按键、移动选择、动作、范围显示、状态画面往返 |
| [freemovement-brief.md](freemovement-brief.md) | 自由移动**简明版**：结论、结构、逐格走法、交互表、压缩版 14 步、主要坑（一页纸） | 想快速了解方案，或给别人讲清楚时 |
| [freemovement-plan.md](freemovement-plan.md) | 分步开发计划：A–F 六阶段、30 个小步；每步的改动范围/diff 预算/肉眼确认/功能验证/回退，附阶段门禁与进度表 | 要开始实现自由移动时先看这里 |
| [freemovement.md](freemovement.md) | 地图自由移动（**设计稿，未实现**）：方案对比、phase body、逐格移动、事件驱动交互；附完整头文件/实现草案/逐文件改动/状态机/交互矩阵/存档/测试/既有函数解剖 | 要做「操控角色自由走动 + 按 A 与地图对象交互」 |
| [phase-internals.md](phase-internals.md) | 交叉调研笔记：BmMain 调度、PlayerPhase 输入/落地、Event 锁与队列、Chapter 开始/恢复/结束/存档，以及跨模块隐性契约 | 要改 `bm.c` / `playerphase.c` / `event.c` / `chapter.c` 之前先看 |

> 约定：本文档用**函数 / 结构 / 宏的名字**定位，不写「文件:行号」——代码一改行号就漂，
> 找符号比找行可靠。文件名只用来指目录归属。

---

## 1. 先建立三个前提

### 1.1 proc 引擎

本仓库的流程几乎全写在 proc 脚本里，「函数」只是脚本调用的手。读文档前先记住：

| 命令 | 语义 | 备注 |
|---|---|---|
| `PROC_CALL(f)` | 调 `f(proc)`，忽略返回值，本帧继续 | 普通动作 |
| `PROC_CALL_2(f)` | 调 `f(proc)`，返回 `FALSE` 则本帧停止（pc 已前进） | 「先跑一帧再说」 |
| `PROC_REPEAT(f)` | 设 `proc_repeat_func = f` 并停；之后每帧只跑 `f`，直到 `Proc_Break` | 等输入/等条件 |
| `PROC_YIELD` / `PROC_SLEEP(n)` | 让出 1 / n 帧 | |
| `PROC_WHILE(f)` | `f(proc) == TRUE` 原地重试 | 等淡入淡出 |
| `PROC_WHILE_EXISTS(scr)` | 场景里有 `scr` 的 proc 就等 | 等相机 |
| `PROC_START_CHILD(scr)` / `..._LOCKING(scr)` | 起子 proc；`LOCKING` 会给父 proc 加锁 | 同步等待 |
| `PROC_LABEL(n)` / `PROC_GOTO(n)` | 标签 / 跳转 | |
| `PROC_MARK(n)` | 打 mark，供 `*Marked` 批量操作 | |
| `PROC_ONEND(f)` | proc 结束时调用 | |
| `PROC_19` | 空命令占位 | 原 ROM 残留 |

### 1.2 主循环与 proc 树

`OnMain()` 每帧跑五棵树：

```
tree 1  总是跑
tree 2  仅 GetGameLock() == 0 时跑     ← 地图 / 章节 / 玩家阶段，以及它们的子 proc
tree 3  总是跑                        ← 菜单、UI、事件、GameController
tree 5  总是跑
tree 4  总是跑（OAM 高优先级层）
```

于是本模块最重要的等待方式是**两种锁**：

1. `gBmSt.lock`（`LockGame()`）：菜单「打开时锁、关闭时解」，整棵 tree 2 冻结；
2. proc 引用计数（`SpawnProcLocking()`）：子 proc 结束才释放父 proc。

代码里看不到「等待菜单」的命令，等的就是这把锁；`PROC_CALL_2` 的 `FALSE` 只停一帧。

### 1.3 三个全局

| 全局 | 类型 | 谁写 | 用途 |
|---|---|---|---|
| `gPlaySt` | `struct PlaySt`（`include/bm.h`） | 章节/菜单/事件 | 章号、回合、阵营、视野、玩家设置、`PLAY_FLAG_*` |
| `gBmSt` | `struct BmSt`（`include/bm.h`） | 地图/玩家阶段 | 相机、光标、`flags`、`lock`、`just_resumed`、`partial_actions_taken` |
| `gAction` | `struct Action`（`include/action.h`） | 玩家阶段/菜单/战斗 | 当前行动的类型、发起者、目标、移动终点、中断点 |

`gActiveUnit` = 当前被操作单位，由 `UnitBeginAction()` / `DoAction()` 等维护。

---

## 2. 一次完整运转的骨架

```
开机
  └─ StartGame()                          GameController proc（tree 3）
       └─ 主状态机，见 gamecontroller.md
            └─ StartChapter()              起 ProcScr_BmMain（tree 2），锁住 GameController
                 └─ 每个阶段 BmMain_StartPhase()
                      ├─ 蓝色阵营 → ProcScr_PlayerPhase（tree 2，锁住 BmMain）
                      └─ 红/绿阵营 → ProcScr_AiPhase
                 └─ 章节结束 EndMapMain() → 解锁 GameController
       └─ 按 next_action 决定：回标题 / 主菜单 / 下一章 / 结局
```

- **阶段 proc 结束**（自然 `PROC_END` 或被 `Proc_EndEach`）→ BmMain 解锁 → 切阵营/下一阶段。
- **章节结束**只认 `EndMapMain()`：由事件命令置 `EVENT_FLAG_ENDMAPMAIN` 后在事件尾部调用。

---

## 3. 文件地图

| 文件 | 角色 |
|---|---|
| `gamecontroller.c` / `include/gamecontroller.h` | 主状态机 |
| `playerphase.c` / `include/playerphase.h` | 玩家阶段 |
| `opanim.c` / `include/opanim.h` | 序章动画（含「从动画里长出标题」） |
| `titlescreen.c` / `include/titlescreen.h` | 标题画面 |
| `gold.c` / `include/gold.h` | 金币（与流程无关，同目录小模块） |
| `playrank.c` / `include/playrank.h` | 战斗评价（试炼结算会调 `NewPlayRankTrail`） |
| `src/Common/map/bm.c` | `ProcScr_BmMain`、阶段调度、相机 |
| `src/Common/chapter/chapter.c` | `StartChapter` / `EndMapMain` / `ResumeChapterFromSuspend` / `GC_SaveDataPostChapter` |
| `src/Common/menu/savemenu.c` | 主菜单/存档菜单，写 `next_action` |
| `src/Common/menu/mapmenu.c` | 地图菜单（回合结束、单位一览） |
| `src/Common/menu/unitmenu.c` | 单位动作菜单（写 `gAction.id`） |
| `src/Common/limit-view/limit-view.c` | 范围显示的调色板动画 |
| `src/Common/mapwork/`、`src/Common/mu/` | 地图绘制、走路动画 |

---

## 4. 术语表

| 术语 | 含义 |
|---|---|
| proc | 协作式「协程」：脚本 + 每帧回调；`ProcScr_*` 是脚本，`Proc_*()` 是操作 |
| tree | proc 的根树编号（`PROC_TREE_1..5`），决定每帧执行顺序与是否受游戏锁影响 |
| lock | 两种：`gBmSt.lock`（游戏锁，菜单用）与 `proc_lock_cnt`（父子等待） |
| mark | proc 的分类标签（`PROC_MARK_*`），用于批量加锁/结束/查找 |
| 阶段 proc | `ProcScr_PlayerPhase` / `ProcScr_AiPhase`，一个阵营回合的执行体 |
| 行动 | 单位一次完整操作：移动 + 动作（由 `gAction` 描述） |
| 部分行动 | 交易/供应/交人这类「不结束行动、可以继续选动作」的操作 |
| 再移动 / canto | 行动后还能走剩余移动力（`UNIT_ATTR_RE_MOVE`） |
| LimitView | 移动/攻击范围显示子系统（格子图 + 调色板动画） |
| `GAME_ACTION_*` | 主状态机里「下一步去哪」的字段，语义随所在标签变化 |

---

## 5. 常见问题（按症状找文档）

| 问题 | 去看 |
|---|---|
| 开机/标题/菜单/章节之间的跳转不对 | `gamecontroller.md` §3–§5 |
| 某个 `GAME_ACTION_*` 值想改含义 | `gamecontroller.md` §4 |
| 章节结束后流程不对 | `gamecontroller.md` §5.6 + §6（`ProcScr_BmMain`） |
| 地图上按键没反应 / 光标半格 | `playerphase.md` §4（`HandlePlayerMapCursor`） |
| 移动选择/范围显示不对 | `playerphase.md` §5、§8 |
| 动作菜单/动作执行不对 | `playerphase.md` §6–§7 |
| 再移动（canto）不触发 | `playerphase.md` §6.6 |
| 状态画面回来位置/显示不对 | `playerphase.md` §9 |
| 教程钩子在哪里接 | `playerphase.md` §4.4 |
| 想加「地图上自由走动 + 按 A 交互」 | `freemovement.md`（设计稿） |
| 自由移动该建新 phase 还是复用 player phase | `freemovement.md` §0、§2–§4 |
| 改 `bm.c` / `playerphase.c` / `event.c` / `chapter.c` 前想先搞清耦合 | `phase-internals.md` §0（八条不变量）、§6（隐性契约） |

---

## 6. 改动纪律（本仓库约定）

1. 改流程前先读对应文档 + 代码，不要凭标签名猜语义。
2. 加状态/动作/按键时，确认**没有别的地方依赖编号**（尤其 prep phase 共用标签号）。
3. 只做被要求的事；批量格式化/重排走 `docs/skills/style/convert.py`。
4. 提交前至少 `make all`；要跑测试先确认（本仓库禁止擅自跑模拟器测试）。

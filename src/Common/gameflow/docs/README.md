# gameflow 模块文档

这份目录记录 `src/Common/gameflow/` 里两条主流程的实现细节：

| 文档 | 覆盖对象 | 入口 |
|---|---|---|
| [gamecontroller.md](gamecontroller.md) | 游戏主状态机（标题 / 主菜单 / 章节 / 结局 / 存档重置） | `StartGame()` |
| [playerphase.md](playerphase.md) | 玩家阶段（地图光标 → 移动 → 动作 → 收尾） | `ProcScr_BmMain` 的 `BmMain_StartPhase()` |

两份文档都按「proc 脚本 + 每帧回调」两层来写，因为本仓库的流程控制几乎全在
proc 脚本里，函数只是脚本调用的手。

> 约定：本文档用**函数 / 结构 / 宏的名字**定位，不写「文件:行号」——代码一改行号就漂，
> 找符号比找行可靠。文件名只用来指目录归属。

---

## 1. proc 引擎的语义

流程文档里会大量出现脚本命令，先统一口径（实现见 `src/Common/sys/proc.c`，
宏定义见 `include/proc.h`）：

| 命令 | 语义 | 备注 |
|---|---|---|
| `PROC_CALL(f)` | 调用 `f(proc)`，无论返回什么，本帧继续执行下一条 | 返回值被忽略 |
| `PROC_CALL_2(f)` | 调用 `f(proc)`，返回 `FALSE` 时**本帧到此为止**，下一条命令留到下一帧 | 用来「先跑一帧再说」，常用于启动相机/事件之后 |
| `PROC_REPEAT(f)` | 设置 `proc_repeat_func = f` 并停在这里；此后每帧只跑 `f`，直到 `f` 里 `Proc_Break(proc)` | 阶段机的主体 |
| `PROC_YIELD` | `PROC_SLEEP(0)`，本帧结束 | |
| `PROC_SLEEP(n)` | 停 n 帧 | |
| `PROC_WHILE(f)` | `f(proc) == TRUE` 时原地重试 | 例如等地图淡入淡出 |
| `PROC_WHILE_EXISTS(scr)` | 场景里还有 `scr` 的 proc 就原地等 | 例如等相机 |
| `PROC_LABEL(n)` | 标记位置，运行期是 nop | `PROC_GOTO` 的目标 |
| `PROC_GOTO(n)` | 跳到标签 n | |
| `PROC_START_CHILD(scr)` | 起一个子 proc，父子各跑各的 | |
| `PROC_START_CHILD_LOCKING(scr)` | 起一个子 proc，并给父 proc 加锁，子 proc 结束才解锁 | 相当于「同步等待」 |
| `PROC_MARK(n)` | 给 proc 打 mark，供 `*Marked` API 批量操作 | `PROC_MARK_1` 被 `LockBmDisplay()` 用来冻结地图层 |
| `PROC_ONEND(f)` | proc 结束时调用 `f` | |
| `PROC_19` | 空命令，只占位 | 从原 ROM 反编译时保留 |

关键实现细节：`RunProcCore()` 是个 `while (funcLut[pc->cmd](proc)) {}` 循环
（`src/Common/sys/proc.c`）。所以：

- 一条命令返回 `FALSE` → 本帧脚本停止；**pc 已经前进**，下一帧从下一条命令继续。
- `proc_lock_cnt > 0` 或 `proc_repeat_func != NULL` 时整个脚本都不跑。

## 2. 主循环、proc 树与游戏锁

`OnMain()`（`src/Common/map/bm.c`）每帧按固定顺序跑五棵 proc 树：

```
tree 1  →  总是跑
tree 2  →  只有 GetGameLock() == 0 才跑      ← 地图 / 章节 / 玩家阶段在这棵树里
tree 3  →  总是跑                          ← 菜单、UI、事件、相机
tree 5  →  总是跑
tree 4  →  总是跑（OAM 高优先级层）
```

于是形成了本模块里最重要的等待方式：

- `LockGame()` / `UnlockGame()`（`bm.c`）增减 `gBmSt.lock`。菜单
  （`StartLockingMenuExt()` 在 `parent == NULL` 时会 `LockGame()`，见
  `src/Common/menu/menu.c`）一开就锁，tree 2 整棵树冻结，玩家阶段停在原地等
  玩家选；菜单关掉解锁，脚本继续。**代码里看不到「等待菜单」的命令，等的就是这把锁。**
- `SpawnProcLocking(scr, parent)`（`proc.c`）给父 proc 的 `proc_lock_cnt` 加一，
  子 proc 结束时减一。章节 proc、相机 proc、状态画面、菜单都用它做同步等待。

所以读流程时要分清两种「等待」：

1. 脚本层的 `PROC_WHILE*` / `PROC_REPEAT`（每帧检查一次）；
2. 引擎层的锁（`gBmSt.lock`、`proc_lock_cnt`），表现为「这一帧这个 proc 根本没跑」。

## 3. 三个全局状态

| 全局 | 类型 | 谁写 | 用途 |
|---|---|---|---|
| `gPlaySt` | `struct PlaySt`（`include/bm.h`） | 章节/菜单/事件 | 章节号、回合、阵营 `faction`、视野 `vision`、玩家设置、`PLAY_FLAG_COMPLETE` 等 |
| `gBmSt` | `struct BmSt`（`include/bm.h`） | 地图/玩家阶段 | 相机、光标（`cursor` 逻辑格 / `cursor_sprite` 像素）、`flags`（`BM_FLAG_*`）、`lock`、`just_resumed`、`partial_actions_taken` |
| `gAction` | `struct Action`（`include/action.h`） | 玩家阶段/菜单/战斗 | 当前行动的 `id`（`ACTION_*`）、`instigator`、`target`、`x_move/y_move`、`move_count`、`suspend_point` |

`gActiveUnit` 是「当前被操作的单位」，由 `UnitBeginAction()` / `DoAction()` 等设置。

## 4. 一次完整运转的骨架

```
Reset/开机
  └─ StartGame()                     GameController proc（tree 3）
       └─ 主状态机，见 gamecontroller.md
            └─ StartChapter()        起 ProcScr_BmMain（tree 2），并锁住 GameController
                 └─ 每个阶段 BmMain_StartPhase() 起一个阶段 proc
                      ├─ 蓝色阵营 → ProcScr_PlayerPhase（tree 2，锁住 BmMain）
                      └─ 红/绿阵营 → ProcScr_AI
                 └─ 章节结束 EndMapMain() → 解锁 GameController
       └─ 主状态机按 next_action 决定回到标题 / 主菜单 / 下一章
```

阶段 proc 结束（自然 `PROC_END`，或被 `Proc_EndEach()` 砍掉）→ 解锁 BmMain →
BmMain 切阵营、跑回合事件 → 下一阶段。这条链在 [playerphase.md](playerphase.md)
§1 里画了图。

# 由开章事件控制出击准备

**P0–P2 已接入，运行期待验证。** 进入 `L_BMMAIN_INIT` 后，BmMain 先播放一次章节标题卡，再依次处理三个独立的选择。

1. 配置了 `event_script_beginning` 就执行，准备存档重新开章时也执行。
2. 只看 `prep_requested` 决定是否启动准备阶段。章节的 `has_prep` 提供默认值，脚本可以覆盖。
3. 有准备时先恢复地图，再执行已配置的 `event_script_after_prep`。无准备时直接执行该脚本。

第二章只配置 after_prep。连续脚本指令 `EvtPrep` 属于 P3，尚未实现。
另见 [phase-internals.md §2](phase-internals.md) 和 [gamecontroller.md §5–6](gamecontroller.md)。

## 1. 为什么要拆出开章事件

对照基线为 `fe6-rebuild@78989173`、`FireEmblem7J@a5bb6f4`、`fireemblem8u@3b89a088`。
以下按符号定位，参考仓库的路径均相对各自仓库根目录。

| 版本 | 首次切换阵营之前的顺序 | 谁启动准备 |
|---|---|---|
| FE6-rebuild（迁移前） | `ProcScr_PrepPhase` → `ProcScr_ChapterIntro` | `src/Common/map/bm.c` 的 `ProcScr_BmMain` 固定启动，`PrepPhase_Init` 判断是否退出 |
| FE7J | `CallChapterStartEventMaybe` → `ProcScr_SALLYCURSOR` → `ProcScr_ChapterIntroFadeToMap`（省略中间处理） | `src/bm.c` 的 BmMain 仍用 `PROC_START_CHILD_BLOCKING`。开章事件读取 `beginningSceneEvents`，`EvtCmd_ClearSkipFadeToPrep` 处理画面交接 |
| FE8U | `CallBeginningEvents` → 脚本可调用 `PREP` 并继续 → `UndeployEveryone` | `src/eventscr.c` 的 `Event3E_PrepScreenCall`（`0x3E`）调用 `Proc_StartBlocking(gProcScr_SALLYCURSOR, proc)` 后让出解释器 |

FE6 的 `StartChapter` 先建地图、陷阱和初始红军，设置 `turn = 0`、`faction = FACTION_GREEN`。
第一次 `BmMain_ChangePhase` 才切到蓝方第 1 回合，扫描 `event_list_turn`。
迁移前第二章的 `EventScr_Chapter2_Opening` 挂在这里，此时玩家已经完成准备。
把同一列表项提前执行，会改变它看到的阵营、回合数，还可能再次触发。

新入口只读专用脚本。保持 `HandleChangePhase`、回合事件扫描、阶段横幅和玩家阶段的顺序；
开章和准备后的两段事件都运行在 **GREEN / 0**。依赖蓝方或回合数的逻辑留在 Turn 1。

## 2. 两把锁决定了交接方式

见 [README §1](README.md)、[事件解释器](../../event/docs/event-engine.md) 和
[准备菜单](../../prepscreen/SKILL.md)。

```text
tree 2  GetGameLock() == 0 才运行          tree 3  每帧调度
  BmMain                                   EventProc（StartEvent）
    └─ PrepPhase（阻塞父 proc）             AtMenu（StartPrepAtMenu 独立启动）
```

- `Event_OnInit` 调 `LockGame()`，`Event_OnEnd` 调 `UnlockGame()`。如果事件持锁等待
  tree 2 里的 PrepPhase，后者永远得不到执行机会。
- 直接照搬 FE8，把 PrepPhase 挂到 tree 3 的 EventProc 下，也会改变行为。
  `StartPrepAtMenu` 通过 `SpawnProc(..., PROC_TREE_3)` 启动独立菜单。
  `ProcScr_AtMenu` 靠 `LockGame()` 暂停 tree 2 中的地图操作。若 PrepPhase 也在 tree 3，
  菜单打开时地图逻辑仍可向前运行，`PROC_YIELD` 只能暂停一帧。
- `StartEventLocking(script, bm_main)` 会把新建的事件挂到 tree 2，事件自身又会锁游戏。
  这里应使用 `StartEvent(script)`。在 `PROC_CALL_2` 回调启动事件后返回 `FALSE`，
  只让出当前帧，后续等待靠游戏锁。没有脚本时返回 `TRUE`。
- 在 tree 2 内，BmMain 等待 PrepPhase 靠 `SpawnProcLocking` 的父子锁。
  `EndPrepPhase` 结束 PrepPhase 后，AtMenu 还要完成显示清理和解锁。
  BmMain 自然恢复后再启动 `ProcScr_ChapterIntroFadeToMap`，不要在 `EndPrepPhase` 内直接启动下一段事件。

因此首版让事件正常收尾，统一由 BmMain 接手。保留 `Event_RestartFromQueued` 的既有顺序，
排队事件处理完、EventProc 释放游戏锁后才能进入准备。不要为切换界面手动增减游戏锁。

## 3. 首版接口与流程（P0–P2）

### 3.1 章节数据

在 `include/chapterinfo.h` 的 `struct ChapterEventInfo` 末尾追加两个可空指针。

```c
/* 18 */ EventScr const *event_script_victory;
/* 1C */ EventScr const *event_script_beginning;
/* 20 */ EventScr const *event_script_after_prep;
```

已有字段偏移不变。`GetChapterEventInfo` 通过 `gpChapterAssets` 按指针取回各章记录。
现有 C 静态初始化器省略新字段时自动置零。结构大小已从 0x1C 改为 0x24 字节，
引入旧版二进制记录时要先转换，不能直接读取尾部。

### 3.2 脚本写法

两个脚本指针可分别省略。只想在准备步骤之后、第一回合之前播放剧情时，参考第二章，填写
`event_script_after_prep` 即可。需要在准备前加载单位或修改当次准备选择时才写 beginning。

```c
static CONTENT_DATA const EventScr example_beginning[] = {
	EvtGotoIfPrepSave(1)
	/* 只在新开章时执行的入队、奖励和对白 */
EvtLabel(1)
	/* 两条路径都要执行的地图重建 */
	EvtRequestPrep
	EvtEnd
};
```

| 事件宏 | 作用 |
|---|---|
| `EvtRequestPrep` | 将 `prep_requested` 置为 1，即使 `has_prep == 0` 也可启用 |
| `EvtCancelPrep` | 将其置为 0，即使 `has_prep != 0` 也可跳过 |
| `EvtGotoIfPrepSave(id)` | 在 beginning 内检测 `PLAY_FLAG_PREP`，若从准备存档进入则跳到指定标签 |

前两个宏使用 `EvtFunc`，只写状态，不阻塞解释器。没有写入就保留默认值，多次写入以最后一次为准。
`EvtEnd` 让事件正常收尾。只要 BmMain 存在，`EvtJump` 跳到的公共脚本和排队事件也能修改请求。
请在 `bm_main_select_prep` 前完成设置。此后再写不会重新进入准备，但会影响后续
`EvtLoadUnitsParty` 读取的部署状态。

### 3.3 BmMain 调度

```text
bm_main_init_opening     prep_requested = has_prep 非零 或 从准备存档进入
L_BMMAIN_INIT
  ProcScr_ChapterIntro          → 标题卡、地图淡入、开场音乐
  bm_main_start_beginning       → beginning 非空时 StartEvent，可改写 prep_requested
  bm_main_select_prep           → 不准备时直接跳到 L_BMMAIN_AFTER_PREP
  ProcScr_PrepPhase             → 淡出、巡览、准备菜单
  ProcScr_ChapterIntroFadeToMap → 恢复地图并快速淡入
L_BMMAIN_AFTER_PREP
  bm_main_after_prep            → after_prep 非空时 StartEvent
L_BMMAIN_CHANGEPHASE       → BLUE / 1 → Turn 1 事件 → 阶段横幅
```

三个调度回调使用 `PROC_CALL_2`。启动事件后返回 `FALSE`，没有相应脚本时返回 `TRUE`。
准备分支使用两个连续的 `PROC_START_CHILD_LOCKING`。跳过准备时，`Proc_Goto` 同时跳过地图恢复，
让出一帧后继续执行 after_prep。新增标签追加到原枚举末尾，保留各中断恢复标签的值。
`gTestSkipPrep` 或部署表为空（含首项为结束项）时，调度器在启动前清除请求。
部署数据缺失还会调用 `Errorf`。这些情况都不影响后续脚本。

| 普通开章示例 | beginning | 准备 | after_prep |
|---|---|---|---|
| `has_prep = 1`，只配后段（第二章） | 无 | 进入 | 执行 |
| `has_prep = 0`，只配后段 | 无 | 跳过 | 执行 |
| `has_prep = 1`，只配前段，未改开关 | 执行 | 进入 | 无 |
| `has_prep = 1`，两段齐全，前段取消 | 执行 | 跳过 | 执行 |
| `has_prep = 0`，两段齐全，前段请求且有部署点 | 执行 | 进入 | 执行 |

`struct bm_main_proc` 在首次 yield 前初始化，状态随 BmMain 结束释放，不占存档位。
若事件以 `EVENT_FLAG_ENDMAPMAIN` 结束章节，则当前 BmMain 一并结束，后续步骤不再运行。

## 4. 画面、跳过与单位部署

### 4.1 交接前后

1. `StartChapter` 压黑后，由 `ProcScr_ChapterIntro` 播放标题卡。正常播放和 START 跳过
   都会定位章节镜头、淡入地图并启动 `song_opening_bgm`。beginning 从可见地图开始。
2. beginning 结束前应等待移动、清理对话和临时背景，配平地图显示锁。进入准备时
   `prep_phase_fade_out` 等待地图淡出。事件已经完全压黑时直接继续，避免闪回。
   `PrepPhase_Init` 将镜头移回巡览起点，刷新实体图并调用 `InitBmDisplay`，随后淡入。
3. 确认出击后 `AtMenu_ResetBmUiEffect` 整理单位并压黑。菜单解锁后，
   `ProcScr_ChapterIntroFadeToMap` 恢复章节镜头、地图和精灵，解除菜单的全屏压暗，
   复用标题卡跳过路径的快速调色板淡入，并重新启动 `song_opening_bgm`。标题文字不会重播。
4. 无准备时保留 beginning 留下的镜头、音乐和显示状态。若脚本主动压黑，需自行安排淡入。
   两条路径均在 `L_BMMAIN_AFTER_PREP` 汇合。后续剧情按 PID 重新查找单位，避免跨重排缓存指针。

### 4.2 保留现有部署语义

| 数据或标志 | 当前含义与迁移要求 |
|---|---|
| `ChapterInfo.has_prep` | 提供准备请求的初值，按非零判断，部分章节的值大于 1 |
| `ChapterEventInfo.units_blue` | `GetDeployUnitInfoList` 返回的部署表。`InitPlayerDeployUnits` 按条目顺序使用 `x_move/y_move`，核对容量、结束项和强制出击单位 |
| `PLAY_FLAG_PREP` | 已进行准备初始化。首次进入才执行 `RearrangeMandatoryDeployUnits` 和 `InitPlayerDeployUnits`，准备读档要保留已选配置 |
| `BM_FLAG_PREP` | 当前地图处于准备模式，影响选人、换位等行为。保留与 PlayerPhase 共用的标签号，见 [playerphase.md §2](playerphase.md) |

`EventLoadUnitsAsParty` 通过 `bm_prep_requested()` 读取本次选择。有存活蓝军且请求为真时，
保留玩家的部署。若取消准备，需要在 `EvtLoadUnitsParty` 之前取消，确保按无准备路径安排蓝军。
`CleanupUnitsBeforeChapter` 会将常规章节的蓝军隐藏并标记未部署，脚本仍需提供有效的坐标。
战场中断恢复不重进开章流程，运行期的临时覆盖值也不会写入中断存档。

## 5. 存档与恢复

| 入口 | 行为 |
|---|---|
| 正常开章或读取章间存档 | 按 §3 初始化，执行一次 beginning |
| 读取准备菜单写出的普通存档 | 以 `PLAY_FLAG_PREP` 将请求初始化为真。照常执行 beginning，由脚本用 `EvtGotoIfPrepSave` 跳过一次性操作。若取消准备，清除旧的 `PLAY_FLAG_PREP` |
| 战场中断恢复 | 保留 `ResumeChapterFromSuspend` 按 `gAction.suspend_point` 跳转的路径，已有恢复点均不应重进 INIT、准备或标题卡 |

`src/Core/SaveData/source/save_game.c` 的 `WriteGameSave` / `ReadGameSave` 使用
`src/Core/SaveData/modular-save/EmsFuncs.c` 的 `gMsaChunk`。它保存完整 `PlaySt`、
蓝军、输送队、永久标志等，未保存战场全体红绿军和章节临时标志。
`StartChapter` 还会调用 `ResetChapterFlags`、`InitMapTraps` 和 `CreateInitialRedUnits`。
因此准备读档既要避免重复发物品、加入角色，也要补回开章脚本创建的敌军、地图变化和必要的章节标志。

**beginning 会再次执行。** 发奖、入队等一次性操作需要显式分支，地图重建放在公共路径。 优先把准备时必须存在的固定敌军放进 `units_red`，确保新开章和普通读档都能创建。
无法静态表达的部分要提供可重复执行的地图重建步骤，明确由哪个入口调用；
若某章仍依赖复杂的动态演出才能还原战场，先保留在出击后执行。
需要区分多个后续分支时使用能持久化的剧情状态，禁止把 EventProc 指针或脚本地址写入存档。

迁移已有章节还要核对旧版准备存档。旧档同样可能带 `PLAY_FLAG_PREP`，却没有新增的
准备前入队或奖励。若无法依据已有数据安全区分，先保持该章的一次性变更在出击后，
或另行设计版本迁移。不要仅凭该标志断言新增剧情已经执行。

## 6. 第二章试点

样板为 `gameinfo/chapterinfo/events/ch2.c`。当前 `units_red` 指向空的
`UnitInfo_Chapter2_RedDummy`，`UnitInfo_Chapter2_Blue` 有六个有效条目。
若把整个 Opening 前移，准备读档时仍需重建剧情加载的敌军。

### 第一步：切换调度，保持原有出击名单（已接入）

- 第二章 `has_prep = true`，无需配置 beginning 或额外请求。

- `EventScr_Chapter2_Opening` 未直接判断回合或阵营，完整挂到 after_prep。
  Merlinus、Elen 入队、红军加载和困难加成仍在出击后完成。准备读档也走同一后半段。
- 删除原 Turn 1 开场注册，保留第 2 回合的 `EventScr_Chapter2_DieckComes`。
  `DoTurnSupportExp` 在第 1 回合直接返回，不会因开场位置改变而新增支援经验。

### 第二步：逐段前移剧情（后续章节设计）

- 将 Boss、Melady 演出与正式驻军分开。保留 Melady 离场和移除操作，
  不让临时角色进入正式部署表。演出结束时的 Boss 位置要能在准备读档时重建。
- 逐组核对 `RedA` 至 `RedD` 的最终站位和加载时机。移入 `units_red` 的单位要移除
  对应的脚本加载，避免重复生成。`ApplyAllHardModeBonusLevels` 会遍历当时的红军，
  在每次重建时核对敌军范围，确保每名目标只获得一次加成。
- Merlinus、Elen 是否在准备前加入属于章节设计决策。若允许准备时选用，先确定出击上限、
  强制出击规则与部署点，再改入队时机。原剧情末尾对两人的固定移动不能覆盖玩家换位，
  也不能假定未出击角色在地图上。
- 出击后镜头可回到 Roy，保留确需在实际站位上演出的剧情。正常播放、跳过、
  准备读档三条路径最终应得到一致的队伍和战场。

## 7. 后续扩展与实施顺序

| 阶段 | 落点 | 完成条件 |
|---|---|---|
| P0 独立开章 | `include/chapterinfo.h`、`src/Common/map/bm.c` | 在原准备入口前可选执行 beginning，旧章顺序不变 |
| P1 条件准备 | `include/eventscript.h`、回调声明与实现、BmMain | 章节给出默认值，脚本可请求或取消，准备只看最终开关 |
| P2 出击后事件 | BmMain、第二章数据及恢复路径 | 接通 after_prep，完成 §6 第一步 |
| P3 连续脚本（可选） | `src/Common/event/event.c`、`eventcmds.c`、事件头文件 | 提供 `EvtPrep`，实现跨准备的脚本接续 |
| P4 部署解耦 | `EventLoadUnitsAsParty`、`PrepPhase_Init`、各章数据 | 分开准备入口与蓝军加载策略，逐章撤除兼容逻辑 |

### P3 的边界

目标写法是 `剧情 → EvtPrep → 出击剧情 → EvtEnd`。先限定为开章顶层的单一切分点。
指令记录按命令长度计算的下一条地址，走正常事件收尾，BmMain 在准备和地图恢复结束后
启动后半段。运行期的续执行地址只对本次运行有效，准备读档必须能从章节数据定位同一入口。

实现前要约定 `script_start` 与标签搜索范围、事件参数、调用栈、跳过状态、排队脚本顺序
以及显式 after_prep 与续执行入口的互斥规则。若只支持两个独立脚本片段，应拒绝跨段跳转
和子脚本中调用。不要复制整个 EventProc，也不要在当前事件尚存活时用 `StartEvent`
排入后半段，否则它会在准备前由 `Event_RestartFromQueued` 取出。

## 8. 实现后的验收清单（待验证）

| 场景 | 观察结果 |
|---|---|
| 有准备 / 无准备 | 标题卡都只在最前面播放一次。仅准备分支重置镜头并快速淡回地图 |
| §3.3 各组合及重复覆盖 | 以最后一次写入为准，已配脚本各一次，标题卡、首次 BLUE / 1 各一次 |
| 正常观看 / START 跳过 / 有排队事件 | 标题卡结束后才跑 beginning，准备前无闪屏，出击后地图与开场音乐恢复，无漏入队或重复奖励 |
| 主菜单 → 地图换位 → 返回 → 出击 | 菜单与地图不同时响应输入，出击后锁计数回到进入前基线，两个 PREP 标志清除 |
| 准备中保存并重读 | 保留部署和物品，红军、地图状态和困难加成正确，出击后事件执行一次 |
| 战场中断恢复 / 开章事件直接结束章节 | 中断恢复不重播开场，直接结束不遗留下一章的准备请求 |
| 第二章进入第 2 回合 | Dieck 等增援按原条件出现一次 |

实现改动后按仓库约定运行 `make all`。运行期检查需另行授权。

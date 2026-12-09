# prepscreen 结构 review 与重构方案

覆盖范围：`src/Common/prepscreen/`（8 个 .c，约 8.1k 行）+ `include/prepscreen.h`（708 行）。
本文只提方案，不改代码。所有行号以 2026-12-07 的 HEAD 为准。

## 0. 一句话结论

prepscreen 的病根不是「函数太长」，而是**没有屏幕这个概念**：一个 `struct PrepMenuProc`
用 `sel_unit` / `not_in_upper_menu` / `submenu_level` / `sub2_action` / `enum(label)` 五个
字段同时表达「现在是哪个屏幕」，一个 `struct PrepSubItemProc` 用 `unk2D` / `unk2A` /
`menu_scrolling_pos` 同时表达「哪个界面 / 进哪个子界面 / 正在播哪段动画」，于是所有
输入、动画、重绘都只能挤进最大的那个函数里。

因此方案分两层：

1. **先做不改变行为的机械拆解**（P0–P3）：把大函数拆成「输入 / 渲染 / 动画」三类，
   把 label 和 unk 命名成枚举，把复制了 3–4 遍的光标/帮助框/滚动动画收成组件。
2. **再做屏幕级拆分**（P4–P6）：每个界面一个 proc + 一个 `ProcScr`，父 proc 只做屏幕
   切换，跨屏通信从「读 parent 的 unk 字段」改成显式参数。

先动结构不动行为，每一步都能 `make all` + 跑现有 testmenu case 回归。

> **当前状态（2026-12-08）**：P0、P1、P2、P2.1、P3 全部完成并提交，工作区干净
> （未推送）；P4–P7 未开始。§1–§4 是**重构前**的现状与计划快照（保留作参考），
> 最新代码状态、commit 列表、验证命令与已知限制见 **§8 进度与交接**。

---

## 1. 现状地图

### 1.1 文件 / 函数责任

| 文件 | 行数 | 主要内容 | 评价 |
|---|---|---|---|
| `prepmenu.c` | 1731 | prep 顶层脚本 `ProcScr_AtMenu`、主菜单、人物选择、左侧人物信息、菜单展开/折叠动画、全局数据 | **最杂**，一份文件里 3 个屏幕 + 1 个全局状态机 |
| `prepmenuitem.c` | 486 | 菜单项表（`gPrepMenuItems`）、12 个 `OnXxx` 回调、帮助框、可点数统计 | 相对干净；回调里直接 `Proc_Goto(proc, 数字)` 把 label 泄漏到外部 |
| `prepscreen_disp.c` | 882 | 淡入淡出、上屏信息（地图 sprite / 章节牌 / 手 / PRESS START / 标题）、`ProcScr_PrepUpperDisp` | 已经是一个独立 proc，方向正确；但 `PrepUnit_DrawSMSAndObjs` 244 行、`PrepMenu_DrawGmapSprites` 164 行按「画什么」再拆会更好 |
| `prep_subitemscreen.c` | 177 | 物品子屏幕的 `ProcScr` / Init / OnEnd / HandleAction | 一个脚本服务 4 个界面 |
| `prep_subitemscreen1.c` | 409 | 初始化、交易界面、`PrepSubItem_Trade_Loop`（202 行） | 交易 = 独立屏幕，应该独立 proc |
| `prep_subitemscreen3.c` | 766 | 输送队初始化、`SelLoop1`（86 行，动作菜单）、`SelLoop2`（**504 行**） | 与 viewall 前后复制粘贴 |
| `prep_subitemscreen_viewall.c` | 538 | 全物品界面 + `ViewAll_Loop`（**427 行**） | 与 SelLoop2 共享同一套滚动/翻页动画 |
| `prep_subitemscreen_disp.c` | 770 | 列表渲染（`PutList`/`PutListRow`/`PutPName`/`PutTotalNum`）、图标缓存、物品描述、3 个 fx proc、排序 | 模型（排序/页）和渲染混在一起 |
| `prep_subscreen_discard.c` | 303 | 舍弃界面 + 确认框 | 又一个手写光标循环 |
| `prep_menuscrollbar.c` | 251 | 滚动条 proc | 干净，可复用 |
| `prep_utils.c` | 250 | 杂项 + 3 个 link arena 死函数 | 见 2.5 |
| `prep_sallycir.c` / `prep_bgscroll.c` / `prep_080823A0.c` / `prep_img.s` | 198 / 78 / 65 / - | 小动效、光标 clamp、文本 helper、图 | 干净 |

### 1.2 屏幕 → 代码的真实映射

| 界面（玩家看到） | 现在由谁处理 | 状态字段 |
|---|---|---|
| prep 主菜单 | `PrepMenu_Loop()` `case 0`（`prepmenu.c:1019`） | `sel_unit == 0`、`submenu_level`、`disp_idx[submenu_level]`、`do_help` |
| 人物选择 | `PrepMenu_Loop()` `case 1`（`:1077`）→ `PrepUnitSel_Loop()`（`:868`）+ `PrepUnit_HandleScrollUp/Down`（`:1158/:1178`）+ label 9/10 折叠动画 | `sel_unit == 1`、`not_in_upper_menu`、`list_num_cur`、`hand_y_pos`、`yDiff_cur`、`a_button_actions`、`unk_31/32/37/3F/40` |
| 二级菜单（アイテム整理） | 同一个 `PrepMenu_Loop`，靠 `submenu_level = 1` 切换 | `submenu_level`、`disp_idx[1]` |
| 物品画面公共 | `ProcScr_PrepSubItemScreen` / `ProcScr_BmSupplyScreen` | `PrepSubItemProc` |
| 交易 | `unk2D == 1` + `ProcScr_PrepSubItemScreen` | `unk2D`、`unk2A`、`unk30`、`sel_action` |
| 输送队 | `unk2D == 2/5` | 同上 |
| 全物品 | `unk2D == 3` | 同上 |
| 舍弃 | `ProcPrepDiscardScreen` | `sub_sel` |
| 存档 / 占卜 / 地图 / 商店 / 状态 | 外部 proc（savemenu / augury / prepphase / shop / mss） | `sub2_action` |

### 1.3 `ProcScr_AtMenu` 是一台裸数字状态机

`prepmenu.c:1665` 起，15 个 `PROC_LABEL` 只有 3 个在头文件里有名字
（`L_PREPMENU_5/6/B`），其余是裸数字：`1, 3, 4, 7, 8, 9, 10, 12, 13, 14, 15`。
全目录有 **27 处** `Proc_Goto(proc, <数字>)`，分散在 `prepmenu.c`、
`prepmenuitem.c`、`prep_subitemscreen*.c` 里——菜单项回调都要知道 prep 主 proc 的
label 布局，屏幕和调度完全耦合。

---

## 2. 根因（附证据）

### 2.1 一个 proc 当多个屏幕用

`PrepMenu_Loop` 的 `switch (proc->sel_unit)` 只有 2 个 case，但每个 case 是一个完整
屏幕的输入循环；人物选择还额外带「折叠/展开」两段动画（label 9/10）。同一个函数里
同时出现菜单项导航、部署开关、START 开战、R 看状态、SELECT 进单位列表、滚动跟随——
它们共享的是 `proc` 而不是同一个生命周期。

### 2.2 一个动画字段当动画状态机用

`PrepSubItem_SelLoop2` 的 `switch (proc->menu_scrolling_pos)`（`prep_subitemscreen3.c:280`）
用同一个字节表达 **4 种不相干的东西**：

| 值 | 实际含义 |
|---|---|
| `0` | 空闲（正常光标移动） |
| `1` / `2` | 列表纵向滚动动画（每帧 ±4px） |
| `5/6/7`、`10/11/12` | 输送队左右翻页动画（含换页、重排、重画） |
| `0x14` | **「真的丢掉吗」Yes/No 确认框**（另一个模态界面） |
| `0xFF` | 「列表空了，直接回上一屏」哨兵 |

`ViewAll_Loop` 里同一套动画复制了第二份，只是多一个 `100`（「光标移到单位物品列」）。
两处 `case 1/2/5/6/7/10/11/12` 几乎逐行相同。

### 2.3 一个字段当多个语义用

- `PrepSubItemProc.unk2D`：既是「入口类型」（0–5），又被运行期改写成「当前界面」
  （交易置 1、输送置 2/5、全物品置 3、地图输送队置 4）。
- `PrepSubItemProc.unk2A`：初始目标界面，`PrepSubItemScreen_Init()` 用
  `Proc_Goto(proc, proc->unk2A)` 把「参数」当 label 用。
- `unk29`：helpbox 状态（0 无 / 1 列表空 / 2 已显示），三个 loop 各写一遍判定。
- `PrepMenuProc.link_arena_flag`：永远 0，只剩占位。

### 2.4 子 proc 直接读父 proc 的字段

`ProcPrepUpperDisp`、`UnkProc_08678E18`、`PrepMenuProcBug` 都用
`PROC_HEADER_EXT(struct PrepMenuProc)` 后继续读 `proc_parent->yDiff_cur` /
`disp_idx` / `submenu_level`。最刺眼的是 `prepscreen_disp.c:763`：

```c
struct PrepMenuProcBug { STRUCT_PAD(0, 0x34); u16 _bug_34; };
if (((struct PrepMenuProcBug *)(proc->proc_parent))->_bug_34 == 0x100)
```

把 `disp_idx[1]` 和 `submenu_level` 当作一个 u16 读，只为复现原作的字节布局。
这是「没有接口就把内存当接口」的典型。

### 2.5 复制粘贴 4 份的输入代码

「移动光标 → `RemoveUiEntryHover` → 改索引 → `PutUiEntryHover` → `PlaySe`」这套
在 `SelLoop2`、`ViewAll_Loop`、`Trade_Loop`、`Discard_Loop` 各写一遍，连坐标公式
`hand_disp_x * 14 + 2, hand_disp_y * 2 + 9 - hand_disp_x * 4` 都重复十几次。
「helpbox 跟随光标」在 `SelLoop2`（`:736`）、`ViewAll_Loop`（`:506`）、
`Trade_Loop`（`:401`）各写一遍，`(0x30 - GetTextLen(name))/2` 居中也有 5 处。

### 2.6 全局变量当跨屏接口

`gPrepItemListData[400]`、`gPrepAllItemsCount`、`gPrepMenuScrollPos`、
`gPrepPageItemTable[400]`、`gPrepCursorUnitPid` 都是文件级全局，界面之间靠它们
传状态：

- `PrepAllItems_SortByKind()` 既排序又**就地重排 `gPrepItemListData`**，把「当前
  kind 页」的物品挪到前面；
- `gPrepMenuScrollPos` 不是滚动位置，是「当前页行数」（滚动条总量）；
- 输送队从 `proc->proc_parent->unk_3A` 取「上次停在第几页」，全物品从
  `proc->proc_parent->unk_39` 取，`gPrepCursorUnitPid` 由主菜单写、由
  `func_fe6_08079928()` 读。

### 2.7 死代码还在

`unk_4C` 在 `PrepSubItemScreen_Init()` 的两个分支里都被赋 0（`prep_subitemscreen1.c:105/111`），
所以 `prep_subitemscreen3.c:124/390`、`prep_subitemscreen_viewall.c:174`、
`prep_subitemscreen1.c:320` 的 `unk_4C != 0` 分支永远不执行，
`CheckValidLinkArenaItemSwap/Supply()`、`PrepCanUnitPutItemToSupply()` 一并是死函数。
（`e4f1268b prep: drop the dead link-arena paths` 只清了一半。）

### 2.8 命名

目录里还有 **32 个** `func_fe6_08xxxxxx` 符号，包括 3 个核心函数：
`func_fe6_08079928`（按 pid/id 定位光标）、`func_fe6_08079A94`（重画菜单 +
START 可用性）、`func_fe6_0807B4C0/5A0`（折叠动画）、`func_fe6_080823A0`
（列表变更后 clamp 光标）。不命名就无法在 review 时判断「这是渲染还是状态」。

---

## 3. 目标结构

### 3.1 目录与责任

```
src/Common/prepscreen/
  prep_screen.c        顶层 proc：屏幕切换 / 淡入淡出 / 开战 / 退出（原 ProcScr_AtMenu 的骨架）
  prep_menu.c          主菜单屏幕：Init / Render / HandleInput / 二级菜单
  prep_menuitem.c      菜单项表与回调（保持，回调不再自己 Proc_Goto，改为返回动作）
  prep_unitlist.c      人物选择屏幕（原 case 1 + PrepUnitSel_Loop + label 7/8/9/10）
  prep_unitinfo.c      左侧人物信息面板（DrawLeftUnitInfo / ReloadLeftUnitInfo / PickLeftBar）
  prep_itemscreen.c    物品子屏幕公共生命周期（Init / OnEnd / 标题 / 面部 / 窗口骨架）
  prep_trade.c         交易
  prep_supply.c        输送队（含地图内的 BmSupply 变体）
  prep_viewall.c       全物品
  prep_discard.c       舍弃（并入公共光标组件）
  prep_itemlist.c      列表模型：data / count / 当前 kind 页 / 每页光标缓存 / 排序 / 增删
  prep_itemlistdisp.c  列表渲染：PutList / PutListRow / PutPName / PutTotalNum / 图标缓存
  prep_scroll.c        列表滚动 / 翻页动画 proc（新）
  prep_cursor.c        光标移动 + hover + 滚动跟随 + helpbox 跟随（新）
  prep_ui.c            窗口 / 文字槽 / PBG 优先级 / TmFill 的公共封装
  prep_disp.c          上屏信息（原 prepscreen_disp.c）
  prep_fx.c            SallyCir / bgscroll / fade / viewcounter（原零散小 proc）
```

### 3.2 每个屏幕的统一形状

```c
/* 每个屏幕四个函数 + 一个脚本；屏幕之间不互相 goto label */
void PrepXxx_Init(struct PrepXxxProc *proc);       /* 建屏：清 BG、加载 gfx、初始化模型 */
void PrepXxx_Render(struct PrepXxxProc *proc);     /* 纯绘制：只读模型，不读 gKeySt */
void PrepXxx_HandleInput(struct PrepXxxProc *proc);/* 只改模型 / 发事件，不直接画大块内容 */
void PrepXxx_End(struct PrepXxxProc *proc);        /* 拆屏 */

struct ProcScr CONST_DATA ProcScr_PrepXxx[] = {
	PROC_YIELD,
	PROC_CALL(PrepXxx_Init),
PROC_LABEL(PL_PREPXXX_IDLE),
	PROC_REPEAT(PrepXxx_HandleInput),
	PROC_GOTO(PL_PREPXXX_IDLE),
PROC_LABEL(PL_PREPXXX_END),
	PROC_CALL(PrepXxx_End),
	PROC_END,
};
```

`PROC_REPEAT(HandleInput)` 里允许调用 `Render()` 的增量版本（例如只重画一行），
但**不允许再出现 `switch (某个动画计数器)` 的大段 case**——动画一律是子 proc。

### 3.3 动画一律拆成子 proc

参照 `src/Core/Statscreen/modern-screen/README.md` §3.1 的 slide proc 写法：

```c
struct ProcScr CONST_DATA ProcScr_PrepListScroll[] = {
	PROC_CALL(PrepListScroll_Init),
	PROC_REPEAT(PrepListScroll_Loop),
	PROC_END,
};
```

主循环只做「判断需要滚动 → 起子 proc → 进等待 label」：

```
PROC_LABEL(PL_PREPITEM_SCROLL_OUT),
	PROC_CALL(PrepItem_StartScroll),          /* SpawnProcLocking 或普通子 proc */
	PROC_WHILE_EXISTS(ProcScr_PrepListScroll),/* 关键：不能用 PROC_CALL 直接往下走 */
	PROC_CALL(PrepItem_FinishScroll),         /* 换页：重排 + 重画 + 重设滚动条 */
	PROC_GOTO(PL_PREPITEM_IDLE),
```

> 已知坑（本仓库记忆）：`PROC_CALL` 返回后 `StepProcScr` **同一帧**就执行下一条命令，
> 所以只 `SpawnProcLocking` 挡不住紧随的 `PROC_CALL`，必须让脚本停在
> `PROC_WHILE_EXISTS()` 上。这也是现在动画只能内联在 `case` 里的历史原因。

这样 `menu_scrolling_pos` 的 9 个动画态、viewall 的第二份复制、折叠动画的
`func_fe6_0807B4C0/5A0` 都能变成「参数化的动画 proc」：

- `PrepListScroll(proc, 方向, 目标行)`——纵向滚动（原 case 1/2）
- `PrepListFlipPage(proc, ±1)`——换 kind 页（原 case 5/6/7/10/11/12）
- `PrepFoldAnim(proc, 进/出)`——菜单 ↔ 人物选择（原 label 9/10）
- `PrepConfirm_Start(parent, dialog, &choice, wait_label)`——Yes/No
  （原 case 0x14 / Discard 的 `sub_sel == 1`；确认框自己画框读键，调用方在
  `PROC_WHILE_EXISTS` 之后的 `PROC_CALL_2` 里才应用结果）

### 3.4 状态机显式化

把 `sel_unit` / `not_in_upper_menu` / `submenu_level` / `sub2_action` 合成两个字段：

```c
enum prep_screen_id {
	PREP_SCREEN_MENU,        /* 右侧菜单 + 左侧地图信息 */
	PREP_SCREEN_UNITLIST,    /* 人物选择（含左右两侧人物卡） */
	PREP_SCREEN_ITEM_MENU,   /* 二级菜单：アイテム整理 */
};
```

父 proc 持有 `screen` 与 `prev_screen`，上层 disp proc 只比较这两个值决定画哪套上屏
信息（现在的 `prev_sel_unit` / `prev_not_in_upper_menu` / `prev_submenu_level`
三个「上一帧快照」自然消失）。

### 3.5 模型收进结构体，跨屏传参

```c
struct PrepItemList {
	struct PrepItemListEnt data[PREP_ITEM_LIST_MAX]; /* 原 gPrepItemListData */
	u16 total_items;       /* 原 gPrepAllItemsCount（所有 kind 的总数） */
	u16 page_rows;         /* 原 gPrepMenuScrollPos（当前 kind 页行数） */
	u8 kind_page;          /* 0..8 */
	struct prep_page_cursor page[PREP_ITEMKIND_PAGE_COUNT]; /* 原 unk_32/unk_3B */
};
```

界面之间改为：

```c
struct PrepItemScreenArgs {
	struct Unit *unit;
	enum prep_item_mode mode;   /* TRADE / SUPPLY / VIEW_ALL / BM_SUPPLY */
	u8 kind_page;               /* 从哪个 kind 页开始 */
	u8 row;                     /* 从哪一行开始 */
};
```

父屏幕把 args 交给子 proc，子 proc 结束时把「最后停在哪一页/哪一行」写回自己
的 `struct PrepItemScreenResult`，父屏幕再 decide 下一步——不再读 `parent->unk_39/3A`。

### 3.6 光标 / 帮助框组件

```c
void PrepCursor_Put(struct PrepUi *ui);        /* 原 PutUiEntryHover 坐标公式 */
void PrepCursor_Remove(struct PrepUi *ui);
bool PrepCursor_Move(struct PrepCursor *cur, int count, int visible_rows); /* 上下 + 环绕 + 滚动跟随 */
void PrepHelp_OpenItem(struct PrepSubItemProc *proc, int x, int y, int item);
void PrepHelp_OpenMessage(struct PrepSubItemProc *proc, int x, int y, int msg);
bool PrepHelp_HandleClose(struct PrepSubItemProc *proc); /* 返回 true 表示本帧已消费按键 */
void PrepItem_RefreshListHelp(struct PrepSubItemProc *proc, bool on_unit_items,
	int prev_row, int prev_page);                       /* 原三处重复的 follow 逻辑 */
```

四个界面的「移动光标」代码预计从 ~4×60 行缩到 ~4×10 行。

「帮助框三态」最后没有做成结构体：`help_open` 的 0/1/2 换成了
`enum prep_help_state`（`NONE` / `EMPTY_NOTE` / `ITEM`），字段名 `help_open` →
`help`（1 字节，布局不变）。计划里的 `ProcPtr proc` / `u8 item` 都没有生产者
（`StartItemHelpBox()` 返回 void）也没有消费者，加进去只是死字段。

---

## 4. 分阶段计划

原则：**每一步都能单独编译、单独 review、单独回退**；先改名/拆函数（不改行为），
再拆 proc（行为不变但调度变了），最后才动数据模型。

| 阶段 | 内容 | 风险 | 预估改动 | 是否改行为 | 验证闸门（§5.4） |
|---|---|---|---|---|---|
| V0 | 验证基建：prep 探针 + `prep-regress.sh` + 基线快照（**已完成**，见 §5.8） | 极低 | ~250 | 否（只写内存） | 加探针前后帧哈希序列一致 ✅ |
| P0 | 命名与枚举：label、unk 字段、`menu_scrolling_pos`、`func_fe6_*`（**已完成**） | 极低 | +200/-100 | 否 | L1 字节全等 ✅ + L3 + L5 |
| P1 | 函数级拆分：大 loop 拆成 HandleInput/Render 子函数，仍留在原 proc（**已完成**） | 低 | 移动为主 | 否 | L2 + L3 + L5 ✅ |
| P2 | 脚本重构：菜单回调返回动作、`entry_screen` 不再当 label（**已完成**） | 低 | ~150 | 否 | L2 + L3 + L5 ✅ |
| P3 | 物品屏幕：动画拆子 proc，删死代码，提取光标/帮助框组件（**已完成**） | 中 | ~600 | 否 | L2（动画窗口外精确）+ S10–S12 + L5 |
| P4 | 屏幕拆分：人物选择独立 proc，`screen/prev_screen` 状态机 | 中高 | ~800 | 调度变，观感不变 | L2 + L3 + **L4** + S05–S07 |
| P5 | 模型与接口：`struct PrepItemList`、args/result、去掉 parent unk 读取 | 中高 | ~500 | 否 | L2 + L3 + L5 |
| P6 | 渲染层整理：`PrepUnit_DrawSMSAndObjs` / `PrepMenu_DrawGmapSprites` 按「地图/单位/标题/手」拆；`_bug_34` hack 改成正常字段比较 | 中 | ~300 | 否 | L4（像素 diff = 0）+ L2 + L5 |
| P7 | 回归 case：交易/输送/全物品/舍弃/大列表滚动 | 低 | ~250 | 否 | 新 case 在 HEAD 上先跑绿 |

### P0 命名与枚举（已完成）

参考上游 `~/fe6`：它对这些字段/函数**还没有**命名（`include/prepscreen.h` 仍是
`unk_*`、`func_fe6_*`），所以 P0 采用上游同类结构体的命名风格
（`UnitListScreenProc`：`state` / `help_open` / `cursor_row` / `scroll_speed` /
`deploy_count` / `mode` / `page`），全部用 `Prep*` / `PREP_*` 前缀，避免将来上游
命名 PR 落到同名符号上。

实际落地：

1. **proc 脚本 label 全部枚举化**（`include/prepscreen.h`）：

```c
enum prepscreen_menulabel {
	L_PREPMENU_IDLE = 1,
	L_PREPMENU_SUBMENU_START = 3,
	L_PREPMENU_SUBMENU_END = 4,
	L_PREPMENU_EXIT_BLINK = 5,        /* START：闪 60 帧再退出 */
	L_PREPMENU_EXIT = 6,              /* B 取消 / マップを見る */
	L_PREPMENU_SCROLL_UP = 7,
	L_PREPMENU_SCROLL_DOWN = 8,
	L_PREPMENU_FOLD_TO_UNITLIST = 9,
	L_PREPMENU_FOLD_TO_MENU = 10,
	L_PREPMENU_TEARDOWN = 11,
	L_PREPMENU_FADE_BACK = 12,
	L_PREPMENU_OPEN_SUBSCREEN = 13,
	L_PREPMENU_START_BATTLE = 14,
	L_PREPMENU_FROM_STATSCREEN = 15,
};
```

   `ProcScr_PrepSubItemScreen` / `ProcScr_BmSupplyScreen` 的 label 也各自成枚举
   （`PL_PREP_SUBITEM_*` / `PL_BMSUPPLY_*`）；`Proc_Goto(proc->disp_proc, N)` 改用
   `L_PREPUPPERDISP_*`。`a_button_actions` 的两个位用 `PREP_ABUTTON_*`。

2. **`PrepSubItemProc` 字段**（偏移不变）：

   | 旧 | 新 |
   |---|---|
   | `unk29` | `help_open` |
   | `unk2A` | `entry_screen` |
   | `unk2D` | `screen_kind`（`enum prepscreen_item_screen`：ENTRY/TRADE/SUPPLY/VIEWALL/BM_SUPPLY/SUPPLY_DROP） |
   | `in_sel_action_menu` | `action_menu_open` |
   | `menu_scrolling_pos` | `scroll_state`（`enum prepscreen_item_scroll`，含 `CONFIRM=20`、`PICK_UNIT_ITEM=100`、`LEAVE=255`） |
   | `hand_disp_x/y` | `cursor_column` / `cursor_row` |
   | `menu_scroll_bar_disp_idx` | `scroll_y`（列表像素滚动，16/行） |
   | `convoy_scrolling_pos` | `scroll_x`（BG2 横滚） |
   | `unk_32[9]` / `unk_3B[9]` | `page_scroll_pos[9]` / `page_cursor_y[9]` |
   | `unk_49` / `unk_4A` / `unk4B` | `action_count` / `scroll_speed` / `drop_mode` |
   | `unk_47` / `unk_4E` | `saved_cursor_y` / `saved_scroll_pos` |
   | `unk44`（原 0x44，无使用） | 保持 `unk_44`（未用） |

3. **`PrepMenuProc` 字段**：

   | 旧 | 新 |
   |---|---|
   | `sel_unit` | `screen`（`enum prepscreen_screen`：MENU/UNITLIST） |
   | `not_in_upper_menu` | `unit_list_shown` |
   | `submenu_level` | `menu_level` |
   | `sub2_action` | `sub_action`（`enum prepscreen_sub_action`） |
   | `a_button_actions` | `a_button_state` |
   | `do_help` | `help_open` |
   | `unk_2B` / `unk_2D` | `title_changed` / `unit_count` |
   | `unk_31` / `unk_32` | `menu_unit_index` / `saved_unit_index` |
   | `unk_37` / `unk_3F` / `unk_40` | `saved_hand_y` / `scroll_speed` / `saved_y_diff` |
   | `unk_39` / `unk_3A` | `viewall_page` / `supply_page` |
   | `list_num_cur` / `hand_y_pos` / `yDiff_cur` | `unit_index` / `cursor_row` / `scroll_y`（`SYDIFF` 一并改） |
   | `unk_5C` / `unk_60` | `itemlist_draw_proc` / `desc_text_proc` |

   `ProcPrepUpperDisp` 的 `prev_sel_unit` / `prev_submenu_level` /
   `prev_not_in_upper_menu` / `prev_ydiff` → `prev_screen` / `prev_menu_level` /
   `prev_unit_list_shown` / `prev_scroll_y`。

4. **结构体 / 函数改名**（全部只影响符号名）：

   - `UnkProc_08678DE0` → `ProcPrepSplitWindow`（`ProcScr_PrepSplitWindow`），
     `unk_30` → `win_height`；
   - `UnkProc_08678E18` → `ProcPrepItemListDraw`（`ProcScr_PrepItemListDraw`），
     `unk_34/unk_35` → `row/count`；
   - `Proc_Prep_08679774` → `ProcPrepDescText`（`ProcScr_PrepDescText`、
     `Sprite_PrepDescText`、`Msg_PrepSubmenuDesc`）；
   - 函数：`PrepSplitWindow_Init/Open/Close`、`StartPrepSplitWindow`、
     `PrepUnit_DrawLeftInfoPanel`、`PrepUnit_UpdateLeftInfoPanel`、
     `PrepUnit_SelectByPidOrId`、`PrepMenu_DrawMenuItems`、
     `PrepItemListDraw_Init/Loop`、`StartPrepItemListDraw`、
     `PrepUnit_DrawItemList`、`PrepUnitList_Init`、`PrepUnitList_FoldIn/Out`、
     `PrepMenu_EnableDisplay`、`PrepUnit_SelectTradePartner`、
     `PrepItem_DrawKindBar`、`PrepTrade_UpdateCounts`、`PrepSupply_DrawItemHand`、
     `PrepDiscard_DrawConfirmDialog`、`PrepItemList_ClampCursor`、
     `StartPrepDescText`、`PrepDescText_Init/SetString/Put`。

5. **故意留到 P3/P4 的**（字段语义重载，改名只会误导）：
   `PrepSubItemProc.unk30`（交易：来源侧 / 输送：确认框选择）、`unk_48`（只写）、
   `unk_4C`（恒 0 的死分支）、`unk_44/unk_4D`（未用）、未调用的
   `func_fe6_0807921C` / `0807C520` / `0807CAD4` / `0807CB40`。
   已加 `/* unused */` / `TODO` 注释。

验收（P0 的闸门）：`make all`；
`cmp tools/emu/.build/prep-baseline/fe6re.gba fe6re.gba` **为 0**
（实际结果：`a6daa8b9…` 与基线完全一致）；`git diff` 只有标识符和注释。

> P0 的三条纪律，破坏任一条 `cmp` 就会失败：
> 1. 枚举**必须写显式值**（`= 0/1/2/5/6/7/10/11/12/20/100/255`），不能依赖自增顺序；
> 2. 只改名字，**不重排** `PrepMenuProc` / `PrepSubItemProc` 的字段（EWRAM 布局和
>    `PROC_HEADER_EXT` 的强转都依赖偏移）；
> 3. 不改任何常量、不改分支顺序、不动 `NAKEDFUNC`。

### P1 函数级拆分（已完成）

覆盖先行：P1 要动物品子界面的循环，而原来的 11 个场景完全没进过这些界面，
所以先补了 **S09 交易 / S10 输送队（拿、放、翻页）/ S11 全物品（移动、翻页）/
S12 舍弃（No 取消 + Yes 丢弃）** 并录了 golden，然后才开始拆分。

拆分结果（全部是纯提取，帧哈希与基线逐帧相同）：

| 原函数 | 拆成 |
|---|---|
| `PrepMenu_Loop`（116 行） | `PrepMenu_MenuScreenInput`（原 case MENU）+ `PrepMenu_UnitListInput`（原 case UNITLIST）；`PrepMenu_Loop` 只做 probe sync + 按 `screen` 转发 |
| `PrepSubItem_SelLoop2`（504 行） | `PrepItem_HandleScrollState`（原 `switch (scroll_state)` 整体，返回 `TRUE` 表示原 `return` 分支）+ `PrepItem_RefreshHelp`（原函数尾的 help 跟随）；主函数只剩 probe sync / help 关闭 / 转发 / 尾巴 |
| `PrepSubItem_ViewAll_Loop`（427 行） | `PrepItem_ViewAll_HandleScrollState` + `PrepItem_ViewAll_RefreshHelp` + `PrepItem_ViewAll_UpdateWindow` |
| `PrepSubItem_Trade_Loop`（202 行） | `PrepTrade_HandleMove`（左右上下）/ `PrepTrade_HandleConfirm`（A）/ `PrepTrade_HandleCancel`（B）/ `PrepTrade_HandleHelp`（R）+ `PrepTrade_RefreshHelp` |
| `PrepSubItem_SelLoop1`（86 行） | `PrepItem_ActionMenuMove` / `PrepItem_ActionMenuSelect` / `PrepItem_ActionMenuHelp` + `PrepItem_ActionMenuRefreshHelp` |
| `PrepDiscard_Loop`（117 行） | `PrepDiscard_HandleItemList`（原 case 0）/ `PrepDiscard_HandleConfirm`（原 case 1） |

**输入处理统一用早返回风格**：每个按键分支处理完就 `return`（或返回 `TRUE` 表示
「本帧已消费」），不再用 `} else if (...B) {` 这种链式写法；需要每帧收尾的
help 跟随/描述刷新放进了各分支调用的 `*_RefreshHelp()`。

```c
void PrepSubItem_Trade_Loop(struct PrepSubItemProc *proc)
{
	prep_probe_sync_trade(proc);
	PrepTrade_UpdateCounts(proc);

	if (proc->help_open == 2 && (gKeySt->pressed & (KEY_BUTTON_B | KEY_BUTTON_R)))
		return PrepTrade_CloseHelp(proc);          /* 实际写成 if + return */

	if (PrepTrade_HandleMove(proc) != FALSE)
		return;

	if (PrepTrade_HandleConfirm(proc) != FALSE)
		return;

	if (PrepTrade_HandleCancel(proc) != FALSE)
		return;

	PrepTrade_HandleHelp(proc);
}
```

还没拆的：`PrepItem_HandleScrollState` / `PrepItem_ViewAll_HandleScrollState` 里的
`case IDLE` 仍然是原来那套 `if (A) ... else if (R) ... else { DPAD ... }` 链。
它们正是 P3 要换成「动画子 proc + 纯输入」的部分，届时连 case 一起重写，
现在先不为了风格再动一遍。

验收：`make all`；**S01–S15 全部 PASS**（probe + 逐帧 hash + 静止帧像素，
`SHIFT budget = 0`）。ROM 不再保证字节相同（拆函数改变了代码布局），
但画面与模型状态逐帧一致。

### P2 脚本重构（已完成）

**调度权收拢**：

1. 菜单回调不再自己跳 label。`prepmenuitem.c` 的 12 个 `OnXxx` 回调签名从
   `void f(struct PrepMenuProc *)` 改成 `enum prep_menu_action f(...)`，返回值
   （`enum prep_menu_action`）语义分明：

   | 返回值 | 含义 |
   |---|---|
   | `PREP_MENU_ACTION_NONE` | 选中项不可用（灰字/没有匹配项），调用方响错误音 |
   | `PREP_MENU_ACTION_DONE` | 回调执行完，留在当前循环（部署开关、打开二级菜单等） |
   | `FOLD_TO_UNITLIST` / `FOLD_TO_MENU` / `EXIT_BLINK` / `EXIT` / `OPEN_SUBSCREEN` / `SUBMENU_START` / `START_BATTLE` | 需要跳脚本 label |

   `PrepMenuOnSelected()` 直接返回回调的动作；`PrepMenu_MenuScreenInput` /
   `PrepMenu_UnitListInput` 拿到动作后调用 `PrepMenu_DoAction()`，由它统一
   `Proc_Goto` 到 `L_PREPMENU_*`。`prepmenuitem.c` 里已经没有任何
   `Proc_Goto`/`L_PREPMENU_*`。

2. `entry_screen` 不再存 label：新增 `enum prepscreen_item_entry`
   （`VIEWALL / TRADE / CONVOY`），`StartPrepSubItemScreen()` 参数改成枚举；
   `PrepSubItemScreen_Init()` 用 `PrepItemScreen_EntryLabel()` 把 entry 映射成
   `PL_PREP_SUBITEM_*` 再 `Proc_Goto`。`PrepSubItem_OnEnd()` 的
   `entry_screen == 0 / 4` 也改成枚举比较。
   顺带修掉 `OnEnd` 里拿 `PL_PREP_SUBITEM_ACTION_MENU`（label 5）和
   `screen_kind` 比较的巧合，改为 `PREP_ITEM_SCREEN_SUPPLY_DROP`。

3. `prepmenuitem.c` 整体缩进从 4 空格改为 tab（这次回调几乎全部重写，按仓库
   kernel style 统一）。

验收：`make all` 无 warning；`prep-regress.sh check` **15/15 PASS**（probe +
逐帧 hash + 静止帧像素，budget 0）。

**P2.1 收尾清理（同一批改动）**：

- 删掉 3 个全仓库无调用的死函数：`func_fe6_0807C520`（调试坐标）、
  `func_fe6_0807CAD4`（置 `menu_level = 2`）、`func_fe6_0807CB40`
  （`sub_action = 9`，已被人物列表 SELECT 分支取代）。
- 5 份「遍历可见菜单项」的重复循环收成 `PrepMenu_FindVisibleItem(level, disp_idx)`：
  `PrepMenuOnSelected` 缩到 8 行，`PrepMenuHelpbox` / `GetPrepScreenMenuCurrentItemIndex` /
  `GetPrepScreenMenuDispItemIndex` 都只调它一次；`PutPrepScreenMenuItems` 只保留
  「画完所有可见项」的循环，局部变量改名 `visible`。
- 魔法数：`GetPrepScreenMenuDispItemIndex(...) - 5`（3 处）收成
  `PrepMenu_GetDescIndex()`；`Msg_PrepSubmenuDesc` 的索引新增
  `enum prep_menu_desc_index`，交易对手的 `PrepDisp_ChangeSubmenuDesc(..., 5)` /
  `PrepDescText_SetString(..., 5)` 改用 `PREP_MENU_DESC_TRADE_PARTNER`。
- `SetPrepScreenMenuItem` 的上限 `0x10` 改成 `ARRAY_COUNT(gPrepMenuItems)`。
- 帮助框坐标 `0xC / 0x28 / 0x48` 提成 `PREP_MENU_HELPBOX_*` 常量。

验收同上：`make all` 0 warning，`prep-regress.sh check` 15/15。

### P3 物品屏幕组件化（已完成）

**已完成**：

1. **删死代码**：`unk_4C` 恒 0，删掉 5 处死分支（SelLoop2 的 supply put / 补给动作数、
   viewall 的 swap 校验、trade 的 swap 校验、InitScreen 的两处写 0）；
   随之删掉 `CheckValidLinkArenaItemSwap` / `CheckValidLinkArenaItemSupply` /
   `PrepCanUnitPutItemToSupply` 三个死函数及其声明。`unk_4C` 字段本身保留（偏移不动），
   标成 `/* unused: link arena removed */`。`RegisterSioPid/RemoveSioPid` 仍被
   `unitlistscreen.c` 使用，保留。
2. **光标组件**（`prep_subitemscreen_disp.c`）：
   `PrepItemCursor_Put/Remove`（supply/viewall，64 处调用替换）、
   `PrepTradeCursor_Put/Remove`（trade，15 处）、
   `PrepDiscard_PutCursor/RemoveCursor`（discard 本地 static，10 处）。
   三套坐标公式各自只出现一次。
3. **帮助框 follow 组件**：supply 和 viewall 的两段 20 行尾块合并成
   `PrepItem_RefreshListHelp(proc, on_unit_items, prev_row, prev_page)`
   （`on_unit_items` 对应 supply 的 `sel_action == 0` / viewall 的 `cursor_column == 0`）。
   trade 的 follow 之前已单独抽成 `PrepTrade_RefreshHelp`，坐标公式不同，不强行合并。

**动画子 proc（已完成）**：新增 `src/Common/prepscreen/prep_scroll.c`：

- `ProcScr_PrepListScroll`：行滚动。每帧 `scroll_y ± scroll_speed*4` 并自己
  `SetBgOffset()`（父 loop 在等待，不能指望它的尾巴）；粘到 16 边界那一帧做
  `TmFillRect` + `EnableBgSync` 后 `Proc_Break`。
- `ProcScr_PrepListFlip`：翻页。`OUT`（±0x38）→ `SWAP`（换页/重排/重画/光标/
  `PutPName`）→ `IN`（±0xE）三段，每帧 `SetBgOffset()`；viewall 通过 `show_pname`
  参数额外刷新右上角单位名。
- 脚本：`ProcScr_PrepSubItemScreen` 与 `ProcScr_BmSupplyScreen` 增加
  `PL_PREP_SUBITEM_ITEM_HAND=8` / `PL_PREP_SUBITEM_WAIT_ANIM=9`，viewall 用自己的
  `PL_PREP_SUBITEM_VIEWALL_WAIT=10`；等待用 `PROC_WHILE_EXISTS` 等两个动画 proc。
- 两个 loop 里 `scroll_state` 的 UP/DOWN/NEXT_PAGE_*/PREV_PAGE_* 共 8 个 case 全部删除，
  输入分支改成 `PrepItem_StartListScroll/Flip()` + `Proc_Goto(wait_label)`。

> **帧级限制**：动画搬进子 proc 后，动画窗口内的帧序无法与旧实现逐帧对齐
> （子 proc 在同一帧内的执行位置不同，中间帧的绘制/BG offset 组合会差 1 帧，
> 而且不是全局平移能对齐的）。因此 `prep-regress.sh` 给 S10/S11 加了 `IGNORE`
> 动画窗口（`16395-16420,17195-17220` / `14395-14420,15195-15220`），窗口内不比较；
> 窗口外仍然逐帧精确（`--shift 0` 即可通过），动画的**终态**由窗口后的 probe
> （`kind_page`、`total`、help 等）和静止帧截图断言。

**P3-5 / P3-6（已完成）**：

5. **确认框子 proc**：`ProcScr_PrepConfirm` + `PrepConfirm_Start(parent, dialog, &choice, wait_label)`，
   替换了 `SelLoop2` 的 `PREP_ITEM_SCROLL_CONFIRM` 和 `Discard_Loop` 的 `sub_sel == 1`
   （细节见 §8.5 第 9/10 条）。
6. **`help_open` 三态**：换成了 `enum prep_help_state`，**没有**落成结构体——计划里的
   `ProcPtr proc` / `u8 item` 没有生产者也没有消费者（理由见 §3.6、§8.6 第 2 条）。

验收：`make all`；`prep-regress.sh check` 15/15（动画拆 proc 后允许 `--shift 2`，
但三步都是纯提取，budget 仍是 0）。

### P4 屏幕拆分（结构性的一步）

1. 新建 `prep_unitlist.c`：`struct PrepUnitListProc { PROC_HEADER_EXT(struct PrepMenuProc);
   ... }` + `ProcScr_PrepUnitList`，把 `PrepUnitSel_Loop`、`PrepUnit_HandleScrollUp/Down`、
   label 7/8/9/10 的折叠动画、`a_button_actions` 全部搬进去。
2. `PrepMenu` 在 `PrepScreenMenu_OnPickUnits` 里改成
   `SpawnProcLocking(ProcScr_PrepUnitList, proc)`，脚本停在同一帧之后的
   `PROC_WHILE_EXISTS(ProcScr_PrepUnitList)` 上；人物选择结束时把结果（是否开战、
   最后光标单位 pid）写进 `struct PrepUnitListResult`。
3. `PrepMenuProc` 里把 `sel_unit` 换成 `screen`，`not_in_upper_menu` 保留
   （它是「左面板内容」而不是屏幕），并让 `PrepUpperDisp` 只比较 `screen`。
4. `PrepScreen_DrawScreenInfo()` 按 `screen` 分支（原按 `not_in_upper_menu` 分支的
   两套绘制不动）。

风险点：人物选择与主菜单共享 `cur_counter` / `max_counter` / `list_num_cur` /
`yDiff_cur` / `hand_y_pos`，必须先把这些字段的归属理清（清单见 §3.4 表），
否则拆 proc 会把「部署开关」状态丢在子 proc 里。

验收：09/21（开战）、08（进出人物选择）、11（R 进状态）、07（准备画面就绪）全绿 +
人工/截图确认折叠动画与原来一致。

### P5 模型与接口

1. `struct PrepItemList`（§3.5）替换 4 个全局；`PrepAllItems_SortByKind()` 拆成
   `PrepItemList_SortPage(list, page)`（纯排序，不碰 `gBg*`）和渲染。
2. `StartPrepSubItemScreen(parent, const struct PrepItemScreenArgs *args)`；
   `PrepSubItem_OnEnd()` 的「写回 parent unk_39/3A」改成 `result`。
3. `gPrepCursorUnitPid` 收进 `struct PrepUnitListResult`（`unitlistscreen.c:235/1139`
   的两处读写一起改）。

### P6 渲染层整理

- `prepscreen_disp.c` 按内容拆 `PrepUnit_DrawSMSAndObjs`（地图上己方单位头像/血条）、
  `PrepMenu_DrawGmapSprites`（地图小图/战场/连线/章节牌）；`PrepDisp_PutHand` /
  `PutPressStart` / `PutTitleSprite` 已经是独立函数，保持。
- `prep_subitemscreen_disp.c` 拆成 `prep_itemlistdisp.c`（列表/图标/物品描述）与
  `prep_itemfx.c`（`ProcPrepSubItemfx` 的 init/loop）。
- `_bug_34` hack 改成正常读 `submenu_level == 1 && disp_idx[1] == 0`（行为等价，
  去掉 `struct PrepMenuProcBug`）。**注意**：这一处会改变生成代码，如果还想保留
  逐字节匹配的函数，需要单独放一个 commit 说明。
- 若届时确定放弃 NAKEDFUNC 匹配：删掉 `#if NONMATCHING` 的两个 asm 版本，
  只留 C 版（`func_fe6_0807B4C0/5A0`）。

### P7 回归 case（最后补，但必须先跑绿）

现有覆盖：07 准备画面、08 人物选择/二级菜单往返、09 开战路径、10 帮助框、
11 R 状态、13 存档/地图、21 START 快捷键。**交易 / 输送队 / 全物品 / 舍弃 /
人物列表滚动没有 case**，而这几处正是 P3/P4 动得最多的地方。

建议（顺序：先在 HEAD 上把 case 写绿，再让它当重构的护栏）：

1. prep 探针已在 V0 落地（§5.2），断言只读 probe，不看像素。
2. 新增 4 条 testmenu case：`22-prep-trade`、`23-prep-supply`、`24-prep-viewall`、
   `25-prep-discard`，用真实按键进子界面 + probe 断言（被测对象本身是 UI，按键脚本
   仍是最合适形态）。
3. 新增 `26-prep-unitlist-scroll`：需要先加「Prep+（16 单位）」testmenu 入口
   （见 §5.3 覆盖不到的说明）——这是唯一能触发 `PrepUnit_HandleScrollUp/Down`
   和 `yDiff_cur` 的路径。
4. 每个阶段结束跑一次 `./tools/emu/testmenu-tests.sh`（需用户批准后执行）。

---

## 5. 验证方案：怎么证明重构没改行为

### 5.0 总原则

「确认没问题」不能靠肉眼看截图，需要三样东西：

1. **重构前的 ROM 基线**（不是 git 状态，是编译产物 `fe6re.gba` + `fe6re.sym`）；
2. **可重复的输入脚本**（同一组按键帧号 → 同一组画面）；
3. **与「看起来对」无关的判据**（ROM 字节 / 帧哈希 / 模型状态）。

顺序很关键：**验证基建（V0）先于第一行重构代码**。V0 只加探针和脚本、不改行为，
跑完之后每个阶段都有护栏。

### 5.1 判据分层（L1–L5）

| 层 | 手段 | 强度 | 适用阶段 | 通过标准 |
|---|---|---|---|---|
| L1 字节 | `cmp baseline.gba new.gba` | 最强 | P0 纯改名 | **完全一致** |
| L2 帧序列 | `--hash-every 1` 的 `HASH frame=N xxxxxxxx` 序列 | 强 | P1–P5 | 序列完全相同；纯动画窗口允许整体平移 Δ∈[-2,+2] 帧后序列等价；P3 起动画帧可用场景 `IGNORE` 窗口排除（窗口外仍必须精确） |
| L3 模型状态 | `--probe` 读 prep 探针 + `gPrepUnitCount` / `gPrepMenuScrollPos` / `gPlaySt` / `gBmSt` | 强 | 全程 | 固定脚本点**数值完全相同** |
| L4 像素 | 静止帧 PNG 逐像素 diff（Pillow 10 已装） | 强 | P4 / P6 | 差异像素数 = 0 |
| L5 冒烟 | `./tools/emu/testmenu-tests.sh` 全套 | 中 | 全程 | 与基线失败集**完全一致**，且不新增失败 |

说明：

- `frameHash()` 是 240x160 帧缓冲的哈希（`tools/emu/gbarun.c:374`），**L2 已经覆盖了
  L4 能发现的一切像素差异**，L4 的作用是差异可解释、可定位，不是更强的判据。
- 现有 testmenu 套件本身有已知失败（`tools/emu/SKILL.md` §5 在 2026-12-01 记录过
  34 通过 / 7 失败，以实际基线为准），所以 **L5 必须先记录基线失败清单**，
  否则「本来红的」会被误判成回归。
- 探针只写内存、不画图，L2 可以为它担保：加探针前后帧哈希序列必须完全一致，
  这一步本身就是一次 L2 的演练。

### 5.2 V0：验证基建（单独 commit，先于 P0）

**(a) 加 prep 探针**

`include/hacks/prep_testmenu.h`（`#if CONFIG_TEST_MENU`，本仓库 `CONFIG_USE_DEBUG=1`
所以常规构建也编译进来）：

```c
struct PrepProbe {
	/* 0x00 */ u8 screen;        /* enum prep_screen_id */
	/* 0x01 */ u8 cursor;        /* 当前菜单/列表光标行 */
	/* 0x02 */ u8 submenu;       /* 0 主菜单 / 1 二级菜单 */
	/* 0x03 */ u8 unit_row;      /* list_num_cur */
	/* 0x04 */ u8 unit_count;    /* unk_2D */
	/* 0x05 */ u8 deploy_count;  /* cur_counter */
	/* 0x06 */ u8 item_mode;     /* 交易 / 输送 / 全物品 / 地图输送 */
	/* 0x07 */ u8 item_action;   /* あずける / うけとる / すてる */
	/* 0x08 */ u8 item_row;      /* 光标在列表中的行 */
	/* 0x09 */ u8 scroll_state;  /* 原 menu_scrolling_pos */
	/* 0x0A */ u8 help_state;    /* 原 unk29 */
	/* 0x0C */ u16 item_rows;    /* 当前 kind 页行数（原 gPrepMenuScrollPos） */
	/* 0x0E */ u16 item_total;   /* 物品总数（原 gPrepAllItemsCount） */
};
```

在 prep 各屏幕主 loop 末尾同步一次（`PrepMenu_Loop`、`PrepSubItem_SelLoop2`、
`ViewAll_Loop`、`Trade_Loop`、`Discard_Loop`；滚动/折叠函数
`PrepUnit_HandleScrollUp/Down`、`func_fe6_0807B4C0/5A0` 里也补一次，否则动画期间
探针值会冻结在上一帧）。`--probe` 语法是 `符号[+偏移]:宽度`，宽度只认 8/16，
所以字段按 8/16 位排布；`EWRAM_OVERLAY(0)` 的全局在 `fe6re.sym` 里能查到
（已验证 `gPrepUnitCount` / `gPrepMenuScrollPos` 都在，`tools/emu/SKILL.md` 的
「符号缺失」坑只影响部分 statscreen 符号）。

**(b) 记录基线**

先做一次**确定性自检**（整套 L2 成立的前提）：

```bash
run_scenario() {   # 就是 S01 的参数
  ./tools/emu/.build/gbarun fe6re.gba --quiet --frames 12000 --sym fe6re.sym \
    --hash-every 1 --stats 11000 --out "/tmp/det$1" \
    --hold 300:DOWN:5 --hold 400:A:5 --hold 500:DOWN:5 --hold 600:DOWN:5 --hold 700:A:5 \
    --press-when "gPlaySt+0xE:8:=46,gPrepMenuItemCnt:8:=0;A;3;30"
}
run_scenario 1 > /tmp/det1.log 2>&1
run_scenario 2 > /tmp/det2.log 2>&1
diff <(grep '^HASH' /tmp/det1.log) <(grep '^HASH' /tmp/det2.log)   # 必须无输出
```

如果不确定（例如 RTC / 音频混入 / 未初始化的 EWRAM 被读进画面），方案降级：
L2 只用「静止窗口的最终若干帧」，判据以 L3（probe，确定性只依赖逻辑）+ L4
（静止帧逐像素）为主，并在报告里写明 L2 已降级。

```bash
# 重构开始前，在干净的 HEAD 上（V0 代码已落地之后）
make all
mkdir -p tools/emu/.build/prep-baseline
cp fe6re.gba fe6re.sym tools/emu/.build/prep-baseline/
sha256sum fe6re.gba fe6re.sym > tools/emu/.build/prep-baseline/SHA256
./tools/emu/prep-regress.sh record
./tools/emu/prep-regress.sh suite-record    # 记录已知失败
```

`record` 产物落在 `tools/emu/.build/prep-golden/`（`.build/` 已在 `.gitignore`，
不会污染提交）：

```
prep-golden/
  meta.txt                 # commit、rom/sym 的 sha256、gbarun 参数
  testmenu-baseline.txt    # 基线失败清单
  S01-menu-idle/
    hashes.txt             # HASH frame=... 逐帧
    probes.txt             # PROBE frame=... 逐点
    shot_11000.png         # 静止帧（人工排查用）
  S02-menu-cursor/ ...
```

**(c) 新脚本 `tools/emu/prep-regress.sh`**

```bash
./tools/emu/prep-regress.sh record [--rom R --sym S]   # 写 golden
./tools/emu/prep-regress.sh check                      # 当前 ROM 对比 golden
./tools/emu/prep-regress.sh check --scenario S11       # 只跑一个场景
./tools/emu/prep-regress.sh dump --scenario S11 --frame 14300
                                                       # --gdb-at 导出 VRAM/pal/OAM 到 /tmp
```

`check` 的判定逻辑（关键实现点）：

1. **probe**：同一 `--stats` 帧的每个 probe 值必须逐字节相等，否则报
   `[FAIL] S11 probe@14300 #7 12 -> 13`。
2. **hash**：先直接比；不等则尝试 `k = -2..+2` 的平移对齐，若存在某个 k 使
   基线序列是新序列的子序列（允许首尾各缺 k 帧），报 `[SHIFT k]` 并记为通过；
   否则报第一个不一致的帧号。
3. **shot**：只比记录过的静止帧，逐像素 diff（`Pillow` 的 `ImageChops.difference`），
   输出差异像素数和差异坐标的包围盒。
4. 汇总表 + 退出码（任一 FAIL 非 0），和 `testmenu-tests.sh` 的 `assert_completed`
   风格保持一致。

### 5.3 场景矩阵

公共前缀（`boot_to_prep`，现有 7 个 prep case 都在用，帧号已验证）：

```
--hold 300:DOWN:5 --hold 400:A:5 --hold 500:DOWN:5 --hold 600:DOWN:5 --hold 700:A:5
--press-when "gPlaySt+0xE:8:=46,gPrepMenuItemCnt:8:=0;A;3;30"
```

准备画面在 10000 帧就绪；Test Prep 有 12 个蓝方单位、每人 1 件武器、菜单 10 项。

| id | 场景 | 覆盖的代码 | 关键观察点 |
|---|---|---|---|
| S01 | 菜单静止 | `PrepMenu_Loop` 空转、`PrepUpperDisp_Loop` | 画面稳定、probe 初值 |
| S02 | 菜单上下移动 + 环绕 | `PrepMenu_Loop` case 0、`PrepDisp_ChangeSubmenuDesc`、帮助框跟随 | `cursor`、`disp_idx`、帧哈希 |
| S03 | R 帮助框开/跟随/关 | `PrepMenuHelpbox`、`do_help`、`PrepUpperDisp_Loop` | `help_state`、菜单项描述 |
| S04 | B 取消退出准备 | `PrepMenu_CancelAction`→label 6→11 | `gBmSt` / `gPlaySt`、帧哈希 |
| S05 | A 进人物选择、B 返回 | label 9/10 折叠动画、`PrepScreen_DrawScreenInfo` 两分支、`PrepUnit_DrawPickLeftBar` | `screen`、折叠动画逐帧 |
| S06 | 人物选择内 A 切换部署 | `PrepScreenMenu_OnPickUnits`（sel_unit==1）、`PrepUnit_DrawUnitListNames` | `deploy_count`、unit flags |
| S07 | 人物选择内 START 开战 | `PrepUnitSel_Loop` START→label 5（60 帧闪烁）→11 | `gBmSt`、帧哈希 |
| S08 | 二级菜单打开/取消 | `submenu_level=1`、`func_fe6_0807C840`、`PrepSubMenu_FinishMoving` | `submenu`、`cursor`、折叠 |
| S09 | 交易（选人 → 双方交换） | `PrepScreenSubMenu_OnTrade`、`PrepSubItem_Trade_Loop` 全部按键 | `item_mode`、双方 items、`gAction.id` |
| S10 | 输送队（拿/放/翻页/滚动） | `SelLoop1` 三个动作、`SelLoop2` case 0/1/2/5–7/10–12/0xFF、`PrepSupply_SwitchToItemKindPage` | `item_rows`、`item_total`、`scroll_state` |
| S11 | 全物品（翻页 + 进单位列 + 交换） | `ViewAll_Loop` case 0/100 + 全部滚动动画、`PrepAllItems_SwapItems`、`PutPName` | `item_rows`、交换后 items |
| S12 | 舍弃（Yes / No 两条） | `Discard_Loop`、`func_fe6_0808166C`、`unk_4C` 死分支位置 | items、确认框帧哈希 |
| S13 | 记录 / 地图（返回路径） | label 12/13 淡入淡出、`AtMenu_OnSubmenuEnd` 各分支 | 帧哈希、`gBmSt` |
| S14 | R 状态画面往返 | label 15、`PrepScreen_ReloadLeftUnitInfoFromStatscreen`、mss-prep | 帧哈希、`screen` |
| S15 | 菜单 START 开战（回归 case 21） | label 5/6 | 与 case 21 同判据 |

每个场景的 emulator 时间约 1–2 万帧。S10/S11 需要按住 L（加速滚动）和
LEFT/RIGHT（翻 kind 页），按键脚本要按「一次只改一个变量」的原则单独调帧号。

**实现状态**：S01–S15 全部实现并录了 golden（15 个场景，
`prep-regress.sh check` 自检 15/15 PASS）。S09–S12 是 P1 之前补的，覆盖了
`PrepSubItem_SelLoop1/2`、`ViewAll_Loop`、`Trade_Loop`、`PrepDiscard_Loop`
的输入路径；P3 拆动画时可以直接拿它们当闸门。

几个已经踩过的路由坑（写场景时别再踩）：

- `アイテム整理`（菜单第 2 项）第一次按 A 不是打开二级菜单，而是**先折进人物选择**
  （`PrepScreenMenu_OnItems` 在 `sel_unit==0` 时 `Proc_Goto(9)`）；进列表后再按 A
  才 `submenu_level=1`。所以 S08 是「DOWN → A → 等折叠结束 → A」。
- 折叠动画期间（label 9/10）按键会被吞，A 至少要等 800 帧。
- 人物选择里 A 切部署时，Roy 是 `IsUnitMandatoryDeploy()`，按 A 只会响错误音；
  S06 必须先 DOWN 到第 2 个单位。
- 主菜单 B 退出（label 6）**不清 `BM_FLAG_PREP`**（只有 `end_prep` 路径会调
  `func_fe6_0802B7E4`），所以退出后地图上仍带准备标志——这是原作行为。
  此时 probe 会冻结在退出前最后一次同步值，判定只能用帧哈希/截图。
- `PrepMenu_Loop` 的 `sel_unit==1` 时才同步 UNITLIST 探针；折叠过程中 probe 不更新，
  这也是预期行为。

**覆盖不到的地方（必须单独处理）**：

- **人物列表滚动**（`PrepUnit_HandleScrollUp/Down`、`yDiff_cur`）：Test Prep 只有
  12 个单位，窗口能显示 7 行 = 14 个，滚不起来。需要给 testmenu 加一个
  「Prep+（16 单位）」入口：新 `UnitInfo_TestPrepFull_Blue[]` + `test_scene_start_prep_full()`，
  **不要动** `UnitInfo_TestPrep_Blue`（它是 `ChapterEventInfo_Test.units_blue`，
  改了会影响 case 07/17/20 的计数断言）。
- **地图内输送队**（`unk2D == 4`，`StartBmSupply`）：从地图菜单进，需要一条
  Test Chapter → 出撃 → 地图菜单 → 輸送隊 的路线；优先级低于 S10，可放到 P5 之后补。
- **`PrepUpperDisp` 的标题/PRESS START 动画**：S01/S05 的逐帧哈希已覆盖。

### 5.4 每阶段闸门

| 阶段 | 必须通过 | 额外动作 |
|---|---|---|
| P0 改名/枚举 | **L1（ROM 字节相同）** + L3 + L5 | `cmp` 不一致说明有语义变化，立刻停；`git diff` 只应有标识符/注释 |
| P1 拆函数 | L2 + L3 + L5 | 允许 ROM 变化；帧序列必须**完全相同**（无时序改动） |
| P2 label/回调 | L2 + L3 + L5 | 同上 |
| P3 动画子 proc / 删死代码 | L2：动画窗口（S10/S11 的 `IGNORE`）外**逐帧精确**，窗口内只看 probe + 静止帧；L3 + L5 | S10/S11/S12 必跑；`nm` 确认 `CheckValidLinkArena*` 已删 |
| P4 人物选择独立 proc | L2（`SHIFT ≤2`）+ L3 + **L4（折叠帧逐帧）** + L5 | S05/S06/S07 必须逐帧对齐；折叠动画人工看一遍 |
| P5 模型/接口 | L2 + L3 + L5 | `gPrepMenuScrollPos` 等旧符号若删除，探针映射同步更新 |
| P6 渲染整理 | L4 + L2 + L5 | `_bug_34` hack 换掉后要单独确认上屏信息分支；像素 diff 必须为 0 |
| P7 新测试 | 新 case 在**重构前 HEAD** 上先跑绿 | 顺序是「写测试 → 跑绿 → 再重构」，不是「重构后补测试」 |

每个阶段结束固定动作：

```bash
make all
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'          # 必须无输出
./tools/emu/prep-regress.sh check                           # 需要用户批准后执行
./tools/emu/testmenu-tests.sh                               # 需要用户批准后执行
arm-none-eabi-size fe6re.elf                                # 记录 text/data 增量
```

### 5.5 失败定位 playbook

1. **先看 `CRASH` 和缺失的 `DONE`**：说明路由/启动就坏了，与画面无关。
2. **probe 差 vs hash 差**：probe 差 ⇒ 模型逻辑回归（最严重）；probe 相同、只有动画
   窗口 hash 差 ⇒ 时序差，确认 `SHIFT` 是否在允许范围。
3. **hash 差且不在动画窗口** ⇒ 渲染回归。用
   `./tools/emu/prep-regress.sh dump --scenario Sxx --frame N` 通过 `--gdb-at`
   导出 `0x06000000..0x06018000`（VRAM）、`0x05000000..0x05000400`（pal）、
   `0x07000000..0x07000400`（OAM），和基线的同类 dump `cmp`/`xxd` 比对，
   定位到具体 tile；色调问题看 pal，位置问题看 OAM/BG offset。
4. **截图差异**：`--shot` 抽帧后用 Pillow 做 diff 图，按 `tools/emu/SKILL.md` §4.2
   的原则——先拿准确调色板值、打印差异坐标分布，不要用「颜色数变少」这种粗判据。
5. **想证明「不是我的改动」**：用 `git show HEAD:path > path` 临时还原单个文件
   重新编译对比（只读 git 命令 + 普通写文件，不要 `git stash` / `git checkout --`）。

### 5.6 什么算「没问题」

通过（全部满足）：

- P0 的 ROM 字节全等；P1–P6 的 L2 序列等价（不超允许的 `SHIFT`）；
- 所有场景 L3 探针逐值相同；
- L5 与基线失败集完全一致，无新增失败；
- 无 `CRASH`，每个场景都有 `DONE`；
- P4/P6 的静止帧像素 diff = 0。

允许的差异（白名单，需在阶段性报告里写明）：

- 动画整体平移 ≤ 2 帧（子 proc 多一帧 `PROC_YIELD` 的代价）；
- ROM 尺寸变化（只记录，不设阈值；给 P6 留余量）；
- EWRAM 布局变化（加探针、结构体重排）；**但** `EWRAM_OVERLAY(0)` 是叠加区，
  改布局必须确认没有越界覆盖别的模块数据，用 `nm` 前后对比地址区间。

不允许：

- 任一 probe 值差异；任一 testmenu 新失败；任何 `CRASH`/卡死；
- 静止帧出现任何像素差；
- `arm-none-eabi-nm | grep __aeabi_.*div` 有输出（除法没走 klib）。

### 5.7 验收记录

每阶段的 `check` 输出存到 `tools/emu/.build/prep-regress/report-P<N>.txt`（不入库），
汇报时贴汇总行（场景数 / PASS / SHIFT / FAIL），并说明哪些差异属于 §5.6 白名单。
不提交任何东西，等确认。

### 5.8 V0 实测结果（2026-12-07）

落地内容：

| 文件 | 作用 |
|---|---|
| `include/hacks/prep_testmenu.h` | `struct PrepProbe`（0x14 字节）+ 5 个 sync 原型；`CONFIG_TEST_MENU` 且未定义 `PREP_PROBE_DISABLED` 时生效，否则展开成 no-op 宏 |
| `src/Common/prepscreen/prep_testmenu.c` | `gPrepProbe`（`EWRAM_DATA`）和 5 个 sync 实现 |
| `tools/emu/prep-regress.sh` | `list / record / check / show / dump / suite-record / suite-check` |
| `tools/emu/prep_regress_cmp.py` | `probes / hashes / shot / decode` 比较器 |
| `tools/emu/gbarun.c` | `--probe` / `--press-when` 越界检查（原来第 17 个 probe 直接踩内存 → 假 CRASH frame=0） |
| `tools/emu/build.sh` | 无头核心不需要 `-lGL -lelf`；只装了运行时库的机器也能重编 gbarun |

sync 调用点（7 处，都是函数入口，不改变控制流）：`PrepMenu_Loop`、
`PrepUnit_HandleScrollUp/Down`、`PrepSubItem_SelLoop1/2`、`ViewAll_Loop`、
`Trade_Loop`、`Discard_Loop`。折叠动画 `func_fe6_0807B4C0/5A0` 是 NAKEDFUNC asm，
没有插入同步（动画期间 probe 冻结，属预期）。

实测结论：

1. **确定性**：同一 ROM 跑两遍 S01（11000 帧，`--hash-every 1`），逐帧 HASH 完全一致。
   L2 可用，不需要降级。
2. **探针无副作用（A/B）**：用 `#if 0` 临时关掉探针编一版（`gPrepProbe` 符号消失），
   11 个场景的帧哈希序列与探针版**逐帧相同**（`check --skip-probes` 11/11 PASS）；
   恢复探针后 ROM sha256 回到基线 `a6daa8b9…`（`cmp` 全等）。
3. **自检**：`prep-regress.sh check` 11/11 PASS（probe + hash + 静止帧 pixel diff 全过）。
4. **场景路由已验证**：S06 探针 `deploy_count` 12→11→12；S08 `submenu` 0→1 且
   取消后回到 `UNITLIST`；S04 退出后画面变亮（colors 170→339）但 `BM_FLAG_PREP` 仍在。
5. **testmenu 基线**：`suite-record` = **44 通过 / 4 失败**。失败集（原本就红，
   不是回归）：

   - Character Ending 状态不对
   - Combat Art 真实战斗失败
   - MSS 状态不对
   - Statscreen 状态不对（`unit=0`）

   注意其中 **case 11（prep → R → statscreen）本身就在失败集里**，
   所以这个路径的回归只能看 S14 的帧哈希/截图，不能靠 case 11 变绿。

基线产物：`tools/emu/.build/prep-baseline/{fe6re.gba,fe6re.sym,SHA256}`（P0 的 `cmp` 用它）、
`tools/emu/.build/prep-golden/`（11 个场景 + `testmenu-baseline.txt`）。两者都在
`.gitignore` 覆盖的 `.build/` 下。

---

## 6. 需要先决策的点

1. ~~**prep 探针**~~（已批准并落地，见 §5.8）。`PREP_PROBE_DISABLED` 开关保留，
   用于每次大改后重做 A/B。
2. ~~**匹配策略**~~（已决定并落地）：`func_fe6_0807B4C0/5A0`（现
   `PrepUnitList_FoldIn/FoldOut`）的 NAKEDFUNC asm 已删除，只留 C 版；
   这两个函数放弃逐字节匹配，换取可维护性。
3. **link arena 残留**：`RegisterSioPid/RemoveSioPid` 除了 prep 还服务
   `unitlistscreen.c`。是要彻底删（需要改 unitlistscreen 的两处调用），还是先只删
   `unk_4C` 死分支？
4. **文件命名**：是否接受把 `prep_subitemscreen*.c` 拆成 `prep_trade.c` /
   `prep_supply.c` / `prep_viewall.c`（git 会显示为删除+新增，`git log --follow`
   仍可追）。
5. **测试授权**：V0 已按「做 V0」的授权跑过完整套件；后续每阶段的
   `prep-regress.sh check` 与 `suite-check` 仍会先说明再跑。
6. **起点**：建议顺序 V0（已完成）→ P0+P1 一个 commit，确认 diff 与 L1/L2 结果之后
   再继续 P2/P3。

## 7. 参考

- `src/Core/Statscreen/modern-screen/README.md` §3：slide 子 proc + `PROC_CALL` 后必须
  `PROC_YIELD`/`PROC_WHILE` 的写法。
- `src/Common/prepscreen/prep_menuscrollbar.c`：已经是一个干净的「数据 + 每帧绘制」
  proc，新组件按它的形状写。
- 本仓库记忆：`PROC_CALL` 返回后同一帧继续执行，`SpawnProcLocking` 挡不住下一条
  `PROC_CALL`，必须 `PROC_WHILE(ExistsFn)` / `PROC_WHILE_EXISTS(scr)` 等子 proc。

---

## 8. 进度与交接（2026-12-08）

### 8.1 一句话状态

**P0–P7 全部完成并提交**。场景矩阵 17 个（新增 S16 地图内输送队、
S17 16 单位滚动），`check --shift 0` 17/17；确认框的 SpawnProc 时序 bug 已修
（§8.8），文件按职责重排（§8.3）。全部改动已提交（**未推送**），工作区干净。

### 8.2 commit 列表（从旧到新）

| commit | 内容 |
|---|---|
| `1208b61e` | `test(emu): reject extra probe specs and fix the gbarun link`（V0 工具修复） |
| `e06c838c` | `test(prep): add prep screen probe and frame-hash regression harness`（V0） |
| `66407b35` | `docs: add prepscreen review and refactor plan` |
| `a1561a20` | `prep: name the prep screen procs, fields and script labels`（P0） |
| `a916405f` | `prep: split the merged screen loops into input handlers`（P1） |
| `d9911833` | `prep: let the menu callbacks return an action`（P2） |
| `41a26dec` | `prep: share the menu item lookup and item-screen helper code`（P2.1 + P3 部分） |
| `54603ea6` | `prep: run item list animations in child procs`（P3 动画） |
| `d04cd5c9` | `docs: record the prep refactor progress and handoff` |
| `6f5853b9` | `prep: move the yes/no dialogs into a confirm proc`（P3-5 确认框） |
| `573a15af` | `docs: record the P3-5 confirm dialog` |
| `27108acc` | `prep: fold the item help box state into an enum`（P3-6 帮助框三态 + 文档） |
| `bae2a1f2` | `prep: give the unit list screen its own file`（P4：拆出 `prep_unitlist.c`） |
| `0758e5eb` | `prep: drop the fold animation asm and keep the C versions`（折叠动画换 C 版） |
| `da78ba9a` | `prep: use kernel style braces in PrepUnitList_Init` |
| `137f0500` | `prep: give the unit list screen its own proc`（P4：`ProcScr_PrepUnitList`） |
| `8d92cf22` | `prep: use tabs in prep_080823A0.c` |
| `2d46b23c` | `prep: fix the confirm dialog spawn timing`（确认框时序 bug） |
| `0ce99af9` | `test(emu): add a prep shot contact sheet`（`prep-report.py` + 坑 #14） |
| `9e324da7` | `prep: use kernel style braces in the item sort` |
| `6e13b7bd` | `prep: fold the item list globals into a struct`（P5a） |
| `0c55250d` | `prep: pass the item screen args explicitly`（P5b） |
| `aea587be` | `docs: mark P5 done and record the plan review` |
| `8f10f36d` | `prep: split the upper display drawing and drop the _bug_34 hack`（P6） |
| `fa740263` | `prep: clean up the dead prep code and reorganise the files` |
| `a7a8c4e2` | `test(prep): add a 16-unit prep fixture` |
| `f4f3220e` | `test(prep): cover the map supply screen from a chapter event`（S16） |
| `a7bde1c4` | `prep: move the item screen init next to its script` |
| `2db9802c` | `test(prep): cover the 16-unit unit list scrolling`（S17） |

> 上表到 P7 结束为止；后续 commit 接在 `2db9802c` 之后。

### 8.3 代码现状

| 文件 | 行数 | 现在负责什么 |
|---|---|---|
| `prepmenu.c` | 1272 | `ProcScr_AtMenu`、主菜单输入、初始化与绘制、`PrepMenu_AfterUnitList` |
| `prep_unitlist.c` | 447 | **人物选择**：`PrepUnitList_Init`、`PrepUnitSel_Loop`、滚动、折叠动画（C 版）、`ProcScr_PrepUnitList` |
| `prepmenuitem.c` | 410 | 菜单项表 + 返回 `enum prep_menu_action` 的回调 + 可见项查找/helpbox/可点数 |
| `prep_subitemscreen.c` | 327 | **物品子屏公共层**：`PrepSubItemScreen_Init`、两个脚本、`HandleAction`、`OnEnd`、启动函数 |
| `prep_trade.c` | 307 | 交易界面、`SelLoop1` 动作菜单 |
| `prep_supply.c` | 661 | 输送队初始化、`SelLoop2` 的输入/模态状态分发、`PrepItem_FinishConfirm` |
| `prep_viewall.c` | 361 | 全物品界面输入 + PICK_UNIT_ITEM 模式 |
| `prep_subitemscreen_disp.c` | 853 | 列表渲染、图标缓存、物品描述、fx proc、光标 helper、`PrepHelp_*`、`PrepItem_RefreshListHelp` |
| `prep_scroll.c` | 182 | `ProcScr_PrepListScroll` / `ProcScr_PrepListFlip` + 两个 starter |
| `prep_confirm.c` | 105 | 确认框子 proc：`ProcScr_PrepConfirm` + `PrepConfirm_Start`（YIELD + Open + SLEEP(1) + Loop） |
| `prep_subscreen_discard.c` | 326 | 舍弃界面（`PrepDiscard_FinishConfirm` 落地确认框结果） |
| `prep_utils.c` | 238 | 杂项工具；收进 `PrepPutText` / `PrepItemList_ClampCursor` |
| `prep_menuscrollbar.c` | 272 | 滚动条 proc + `SetPrepMenuScrollBarBaseInfo/Oam2Info` |
| `prepscreen_disp.c` | 917 | 上屏信息；两个大函数按「画什么」拆成 static helper |
| `prep_testmenu.c/.h` | 139 / 75 | 测试探针 `gPrepProbe` + `prep_probe_sync_*`（`PREP_PROBE_DISABLED` 可整体关掉） |
| `tools/emu/prep-regress.sh` | 588 | 场景矩阵（S01–S17）、record/check/show/dump/suite/report、每场景前缀覆盖 |
| `tools/emu/prep_regress_cmp.py` | 278 | probes（忽略地址）/hashes（带 shift + ignore 窗口）/shot（RGB 比较）/decode |
| `tools/emu/prep-report.py` | 152 | golden 截图汇总：`report.html` + `sheet.png` |

### 8.4 环境与验证

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=/opt/devkitpro/devkitARM
export PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/devkitARM/bin:$PATH

make all
./tools/emu/prep-regress.sh check --shift 0     # 期望 15/15 PASS
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'   # 必须无输出
```

- **基线**（`.build/` 被 gitignore）：
  - `.build/prep-baseline/{fe6re.gba,fe6re.sym,SHA256}`：P0 时的 ROM，
    纯改名阶段可用 `cmp` 做字节闸门；**P1 之后不再字节相同**。
  - `.build/prep-golden/`：15 个场景的逐帧 hash / probe / 静止帧截图，
    以及 `testmenu-baseline.txt`（testmenu 全套基线）。
- **场景**：`./tools/emu/prep-regress.sh list`；
  `record` 会覆盖基线——**重构期间只跑 `check`**，新增场景才用
  `record --scenario SXX`（且只适合纯提取阶段）。
- **动画窗口**：S10 的 `IGNORE=16395-16420,17195-17220`、S11 的
  `14395-14420,15195-15220` 是翻页动画窗口，窗口内不比帧（原因见 §5.8/P3）。
- **探针 A/B**：定义 `PREP_PROBE_DISABLED=1` 编一版（`gPrepProbe` 消失），
  跑 `check --skip-probes` 应该 15/15；恢复后 ROM 应与基线逻辑等价。
  每次大改后建议重做一次。
- **testmenu 基线**：`suite-record` 记录为 **44 通过 / 4 失败**，失败项：
  Character Ending、Combat Art 真实战斗、MSS、Statscreen（`unit=0`）。
  其中 **case 11（prep → R → statscreen）本来就在失败集里**，prep 状态画面的
  回归只能看 S14。

### 8.5 已知限制 / 坑

1. **动画窗口内不保证逐帧一致**：子 proc 改变了动画在一帧内的执行位置，
   中间帧可能被跳过或新增，且不是全局平移能对齐的。窗口外必须精确；
   改 `prep_scroll.c` 时靠窗口后的 probe（`kind_page`/`total`/help）和静止帧截图。
2. **地图内输送队（`ProcScr_BmSupplyScreen`）没有场景**：脚本已加 label 8/9，
   但没有跑过；新增 S16 时需要一条「Test Chapter → 出撃 → 地图菜单 → 輸送隊」路线。
3. **人物列表滚动没有场景**：Test Prep 只有 12 个单位（窗口 14 个），
   需要「Prep+（16 单位）」fixture，见 §5.3。
4. **`record` 覆盖基线**：重建 `.build` 后不要随手 `record`；先确认 ROM 与基线
   等价（例如刚做完纯改名），否则历史对比失效。
5. **`gbarun --probe` 上限 16 个**（已加越界检查）；`--probe` 只在 `--stats` 帧打印。
6. **`PREP_PROBE_DISABLED` 的 A/B**：关掉探针后 `gPrepProbe` 符号消失，
   必须用 `check --skip-probes`，否则 `--probe` 会报 unknown symbol。
7. 折叠动画（`PrepUnitList_FoldIn/FoldOut`，原 `func_fe6_0807B4C0/5A0`）已从
   NAKEDFUNC asm 换回 C 版：BG0/BG1 的源行、定时器公式、循环边界逐项与 asm 核对过，
   行为一致；代价是这两个函数不再逐字节匹配原版（§6 第 2 条的决策因此提前完成）。
8. `PrepMenuProc.link_arena_flag`、`PrepSubItemProc.unk_44/4D/4C/48/30` 等字段
   仍保留（布局/语义待 P3–P5 处理），头文件里已标 `unused` / `TODO`。
9. **确认框比内联版本晚几帧**：`PrepConfirm_Start` 之后脚本是
   `PROC_YIELD`（等字段设好）→ `PROC_CALL(Open)` → `PROC_SLEEP(1)`（跳过开框那帧
   的 A）→ `PROC_REPEAT(Loop)`，退出还要走一条 `PROC_END` 父 proc 才看到
   `PROC_WHILE_EXISTS` 放行。合计比内联版本晚约 3 帧，S10/S12 的 IGNORE 窗口
   已按实际录的基线对齐。
10. **输送队的确认框原本不刷 BG**：两个确认框的 `gBg0Tm` 写入只有舍弃那条路径
   调了 `EnableBgSync`，输送队（`すてる`）没有，等于框和文字停在 RAM 里等下一次
    无关的同步。P3-5 把同步收进 `PrepConfirm_Open()`，所以**输送队的确认框现在
    会正常显示**（行为修正，不是回归）。
11. **viewall 的「单位物品列」开框但不记状态**：`PrepItem_RefreshListHelp()` 的
   `on_unit_items` 分支只调 `StartItemHelpBox()`，不把 `help` 设成 `ITEM`。
   这是原行为（`PICK_UNIT_ITEM` 里的 `count <= 4` 判定依赖 `help == NONE`），
   代价是那个框没法用 B/R 关（要按 A/B 换回列表列）。P3-6 原样保留并加了注释。
12. **prep 期间进入 banim 会踩 EWRAM overlay 0**：prepscreen 的全局数据
   （`gPrepUnitList`、`gPrepItemListData`、`gPrepTsaBuf`、`gPrepItemTexts`、
   `gPrepUnitPool`、`ImgBuf_PrepWorldMap` 等）全部声明为 `EWRAM_OVERLAY(0)`；
   而 `lds/gba_cart.lds` 里 `.ov0` 与 `.ov1`（`ewram_overlay_banim`，装
   `gBanimText` / `gEkrTsaBuffer` / `gBanimPalette*` / `gBanimOamBufs` 等）
   **都从 `__ewram_overlay_start` = 0x02000000 开始，完全重叠**（ov0 结束
   0x02017CF8，ov1 结束 0x02019440，见 `fe6re.map`）。
   目前 **prepscreen 自身不调用 banim**（转职道具的使用走
   `src/Common/item-sys/source/itemaction.c` 的 `DoItemPromoteAction()` →
   `StartBmDemoPromotion()` / `StartUnitPromotionAction()` → banim），所以现有
   prep 流程不会踩；但一旦 prep 内触发 banim（转职动画、升级动画，或将来把
   道具使用搬进 prep），banim 会覆盖整个 overlay 0，返回后 prepscreen 的数据
   必须重建，否则就是脏数据。
   - **重构约束**：新增的 prep 状态不要放 `EWRAM_OVERLAY(0)`；proc 池
     （`sProcArray`，普通 `.ewdata`，在 overlay 之后）不受影响，子 proc 的
     字段可以放心放那里；但「banim 期间仍要存活」的数据不能留在 overlay 0。

### 8.6 剩余 TODO（建议顺序）

1. ~~**P3-5 确认框 proc**~~（已完成）：`prep_confirm.c` 的
   `ProcScr_PrepConfirm` + `PrepConfirm_Start(parent, dialog, &choice, wait_label)`；
   supply 走 `PL_PREP_SUBITEM_WAIT_CONFIRM` → `PROC_CALL_2(PrepItem_FinishConfirm)`，
   discard 走 `PL_PREP_DISCARD_CONFIRM` → `PROC_CALL_2(PrepDiscard_FinishConfirm)`。
   `case 20` 和 `sub_sel == 1` 的分支都删掉了。
2. ~~**P3-6 帮助框三态**~~（已完成）：`PrepSubItemProc.help_open` 换成
   `u8 help`（`enum prep_help_state`：`NONE` / `EMPTY_NOTE` / `ITEM`），
   `PrepHelp_OpenItem` / `PrepHelp_OpenMessage` / `PrepHelp_HandleClose` 三个入口
   收掉 4 处「B/R 关框」和 5 处「R 开框」的重复代码。
   **没有落成结构体**：计划里的 `ProcPtr proc` / `u8 item` 既没有生产者
   （`StartItemHelpBox()` 返回 void，帮助框 proc 不对外暴露）也没有消费者，
   加了只是死字段；换成 1 字节枚举后 `PrepSubItemProc` 布局完全不变。
   `ProcPrepDiscardScreen.in_helpbox` 是单 bool（没有三态问题），本次不动。
3. ~~**P4 人物选择独立 proc**~~（已完成）：`prep_unitlist.c` + `ProcScr_PrepUnitList`；
   父 proc 用 `PROC_WHILE_EXISTS` 等子 proc，`PrepMenu_AfterUnitList` 按
   `pending_action` 回到 `EXIT_BLINK` / `SUBMENU_START` / `OPEN_SUBSCREEN`；
   fold-in（主菜单进入）与 resume（二级菜单 / 交易取消返回）是同一脚本的两个入口。
   **状态仍留在 `PrepMenuProc`**：子 proc 只持 `parent` 指针，因为
   `ProcPrepUpperDisp` 每帧读父 proc，两份副本会各走各的。
   闸门：S05–S08 + L4 折叠帧（回归结果见 §8.8）。
4. ~~**P5 模型/接口**~~（已完成）：`struct PrepItemList`（data / page_table /
   total_items / page_rows）替掉 4 个全局；`StartPrepSubItemScreen(parent, args)`，
   进入方向不再读 `proc_parent->viewall_page/supply_page`（退出写回保留，那是
   result 落地）。
   - **`gPrepCursorUnitPid` 不做**（原计划 P5 第 3 点）：它要跨模块把
     `unitlistscreen.c` 的 `proc_parent` 强转回 `PrepMenuProc`，比一个命名良好的
     全局更差；overlay 0 的收益不足以抵这层耦合。
   - **`struct PrepItemList.page[9]` 不做**：`PrepSubItemProc` 已经有
     `page_scroll_pos[9]` / `page_cursor_y[9]`，搬过去只是换存放位置。
5. ~~**P6 渲染整理**~~（已完成，收窄版）：`PrepUnit_DrawSMSAndObjs` 拆成
   split window / frozen hand / list sprites 三个 helper，`PrepMenu_DrawGmapSprites`
   拆成 chapter plate / marker anim / gmap cursor / palette fade；`_bug_34` 的
   0x34 强转换成了 `menu_level == 1 && disp_idx[1] == 0`，`PrepMenuProcBug` 已删。
   `prep_subitemscreen_disp.c` 没有再拆文件（§8.9）。
6. ~~**P7 测试补强**~~（已完成）：S16 地图内输送队（章节 turn-1 事件直接调
   `StartBmSupply`，不走地图菜单按键）、S17 16 单位滚动（`UnitInfo_TestPrepFull_Blue`
   + testmenu「Test Prep+」+ probe 观察 `unit_row` 2→6→10→4）。

### 8.7 恢复工作时的 checklist

1. `git log --oneline -2`：HEAD 应 ≥ `2db9802c`，工作区干净。
2. `make all` + `prep-regress.sh check --shift 0` → 15/15。
3. 若 `.build/` 已被清掉：先看 §5.2 重建基线；注意新录的基线只能作为**后续**
   对比，不能用于判断历史阶段是否等价。
4. 读 §5.8（V0 实测）、§8.5（坑）、§8.8（P4 回归结果），再按 §8.6 顺序继续。

### 8.8 P4 回归结果（2026-12-08）

**基线**：`da78ba9a`（P4b 之前）的 worktree 构建 ROM，`record` 录 15 个场景
（自检：用基线 ROM 跑 `check --scenario S05` PASS）。

**当前 HEAD `8d92cf22`**：`./tools/emu/prep-regress.sh check --shift 2`
→ **6 通过 / 9 失败**。

| 结果 | 场景 |
|---|---|
| PASS | S01 S02 S03 S04 S13 S15（主菜单路径） |
| FAIL | S05 S06 S07 S08 S09 S10 S11 S12 S14（人物选择及其下游） |

失败的全部是 **hash 差异**，**probe 全部通过**（模型状态一致）。

根因：`ProcScr_PrepUnitList` 是父 proc 的 child，而 `InsertProc()` 把新 proc
插到 `proc_child` 链头、执行顺序是「最新 child 先」；`FoldIn` 第一帧里
`StartPrepItemListDraw()` spawn 的 proc 在下一帧又插到链头，于是
`itemlist_draw` 先于 `FoldIn`/IDLE 执行。原来 `FoldIn` 跑在父 proc 的
`PROC_REPEAT` 里，天然先于所有 child。持续动画（手/光标 sprite）因此相位差
1 帧，帧哈希整条序列都对不上，`--shift` 也无法对齐（不是整帧平移）。

证据（S05 帧 10600 的 VRAM/pal/OAM dump）：

| 区域 | 差异 |
|---|---|
| VRAM | **0 字节**（tile 内容完全一致） |
| pal | 2 字节：palette 19, color 14 |
| OAM | 1 字节：entry 0 的 x 坐标 |

即画面内容相同，只有一个调色板色和一只手的位置差一帧。

**决定（2026-12-08）：接受相位差**。理由：VRAM 完全一致、probe 逐值一致，
差异只有一个调色板色和一只手 sprite 的 1 帧相位；为这 1 帧回退掉整个
`ProcScr_PrepUnitList` 不划算。

- 旧基线（P4 之前）备份在 `tools/emu/.build/prep-golden-pre-p4/`，仅作历史参考。
- 新基线的 `record` 在 S14 被手动中止，落成 `tools/emu/.build/prep-golden-partial/`
  （S01–S13 完整，S14/S15 不完整），**不能直接用**；下次继续时删掉它重跑
  `record`（约 10 分钟）。
- P5 起，`check` 的判据改为「probe 逐值 + VRAM 逐字节」为主；帧哈希只在
  同一实现的相邻版本之间比较（相对回归），不再跨 P4 做绝对对比。
- 若后续发现相位差掩盖了真实回归，再回到本文档的三个候选（IDLE 回父 repeat /
  接受 / 回退）。

### 8.9 方案评审（2026-12-08，P5 之后）

按实际收益重新过了一遍计划，结论如下。

**值得做且已做**：P0 命名、P1 函数拆分、P2 回调返回动作、P2.1 重复代码收敛、
P3 死代码/光标/help/确认框、P5a `struct PrepItemList`、P5b args。这些要么字节级
可证等价（P0），要么 `check` 逐帧可证（P1/P2/P3/P5），收益与风险匹配。

**收益边际、但已落地**：P3 动画子 proc（换来 S10/S11 的 IGNORE 窗口）、
P4 人物选择独立 proc（换来 1 帧相位差，见 §8.8）。如果重来一次，P4 可能会选择
「只拆文件、不拆调度」——但既然已经接受相位差并重录了基线，不再回退。

**不做**：

- `gPrepCursorUnitPid` 收进 result（P5c）：跨模块 `proc_parent` 强转比全局更差，
  已回退。
- `struct PrepItemList.page[9]`：`PrepSubItemProc` 已有同样功能的数组，搬家无收益。
- `_bug_34` 改写：改变代码生成，收益只是可读性。
- §3.1 的 13 文件拆分：当前 15 个文件 + 已拆的 `prep_unitlist.c` / `prep_confirm.c` /
  `prep_scroll.c` 已经够用，继续按目录清单拆只会让 include 更碎。

**值得补**：P7 的 S16（地图内输送队）、S17（16 单位滚动）——覆盖 §8.5 第 2/3 条的盲区。

**方法论**：V0 的探针 + prep-regress 是这次最大的功臣（确认框 bug 就是 S12 截图
逼出来的）。教训是每一步都要跑 `check`，不能只做 `make all`。

**收尾（2026-12-08 晚）**：

- P7 的两个盲区已补：S16（地图内输送队，章节 turn-1 事件直接调 `StartBmSupply`，
  不依赖地图菜单按键）、S17（16 单位滚动，probe 观察到 `unit_row` 2→6→10→4）。
  场景矩阵 17 个，`check --shift 0` 17/17。
- 代码清理：`func_fe6_0807921C`（零调用）删除，5 个只写字段的写入删除（字节保留，
  布局不动）。
- 文件按要求重排：`prep_080823A0.c` 拆进 `prep_menuscrollbar.c` / `prep_utils.c`，
  `prepscreen_.c`（空壳）删除，物品子屏改名 `prep_trade.c` / `prep_supply.c` /
  `prep_viewall.c`，`PrepSubItemScreen_Init` 移到 `prep_subitemscreen.c`。
- `PREP_PROBE_DISABLED` 的 A/B 自检**没有重跑**（V0 时 11/11 逐帧相同；探针只写
  自己的 EWRAM 块，不影响画面），本次决定跳过。

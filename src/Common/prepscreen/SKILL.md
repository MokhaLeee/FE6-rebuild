---
name: fe6-prepscreen
description: 在 FE6-rebuild 的 src/Common/prepscreen 里读代码、定位 bug、加菜单项/页面/子屏时用。包含 helper 结构（proc 树、菜单页面表、子屏、物品模型）、5 步追流程法、任务 recipe、症状→原因→查法的坑清单，以及验证命令。目标是让改这块的人少读 7.9k 行源码。
---

# prepscreen：怎么读、怎么改

> 结论先说：
>
> 1. **屏幕 = proc**。`ProcScr_AtMenu`（顶层）→ 两个屏幕（菜单 / 人物选择）→ 子屏（交易/输送队/全物品/舍弃/存档/占卜/状态/地图）。不要按文件找逻辑，按 **proc → label → repeat 函数** 找。
> 2. **一个字节都不能瞎动**：`PrepMenuProc` 有 `STATIC_ASSERT(sizeof == 0x68)` 和 `/* xx */` 偏移注释；`EWRAM_OVERLAY(0)` 的数据会被 banim 覆盖；除法必须走 klib。
> 3. **改完先 `make all` + `nm | grep __aeabi_.*div`**；模拟器测试（`testmenu-tests.sh` / `prep-regress.sh`）**必须先问用户**（`AGENTS.md` §4）。

---

## 0. 30 秒心智模型

```
地图（bm）
 └─ ProcScr_AtMenu            ← 本目录的主角，PROC_TREE_3
     ├─ ProcScr_PrepUpperDisp    上屏信息：标题条 / 手 / PRESS START / 地图小图 / 章节牌
     ├─ ProcScr_PrepDescText     标题栏里的描述文字（OBJ sprite text）
     ├─ ProcScr_PrepUnitList     人物选择屏幕（A 进入，B 折叠回菜单）
     │   └─ ProcScr_PrepItemListDraw   右侧物品列逐帧画
     ├─ ProcScr_PrepSubItemScreen 物品界面（交易 / 输送队 / 全物品 共用）
     │   ├─ ProcScr_PrepListScroll / PrepListFlip   滚动 / 翻页动画
     │   ├─ ProcScr_PrepConfirm                     是/否 对话框
     │   └─ ProcScr_MenuScrollBar                   滚动条
     ├─ ProcScr_PrepDiscardItemScreen  舍弃
     └─ 外部 proc：存档 / 占卜 / 商店 / 状态画面 / 地图

ProcScr_PrepBgScrolling      ← 背景流动画，挂在 PROC_TREE_VSYNC（不是 AtMenu 的 child）
```

**一帧内的执行顺序**（`src/Common/sys/proc.c` 的 `RunProcCore`）：父 proc 先跑，然后子 proc
按**创建顺序**跑（老的先、新的后）。所以子 proc 改父 proc 的字段，父 proc **下一帧**才看见。
`SpawnProc` 当帧只走脚本第一条命令，`PROC_REPEAT` 从下一帧才开始调。

两个坐标系别混：
- **tile**：窗口/文字/`PutUiEntryHover` 的坐标、`gBg*Tm` 的 `TM_OFFSET`。
- **像素**：`PutUiHand` / `StartHelpBox` / sprite 的 x、y；`scroll_y` 是像素（每行 16）。

---

## 1. 文件地图（挑着读，别整目录读）

| 文件 | 行 | 负责 | 什么时候才需要读 |
|---|---|---|---|
| `prepmenu.c` | 1295 | `ProcScr_AtMenu`、主菜单页面表、Init/绘制、`PrepMenu_Loop`、`AtMenu_OnSubmenuEnd` | 几乎总是第一站 |
| `prepmenuitem.c` | 420 | 菜单项表 + `PrepScreenMenu_On*` 回调 + 可见项查找 + 帮助框 + desc slot | 加菜单项 / 改选项行为 |
| `prep_unitlist.c` | 451 | 人物选择屏幕 proc（部署开关、滚动、折叠动画、START） | 人物选择相关 bug |
| `prepscreen_disp.c` | 842 | 上屏信息 proc：标题条、手、PRESS START、地图、章节牌、淡入淡出 | 标题/提示/显示异常 |
| `prep_subitemscreen.c` | 323 | 物品界面公共层 + 两条脚本（prep / 地图内输送队） | 物品界面生命周期 |
| `prep_trade.c` / `prep_supply.c` / `prep_viewall.c` / `prep_subscreen_discard.c` | 304 / 646 / 353 / 339 | 四个具体物品界面 | 只读你要改的那个 |
| `prep_subitemscreen_disp.c` | 851 | 列表渲染、图标缓存、物品描述、3 个 fx proc、光标 helper | 物品列表画错时 |
| `prep_scroll.c` | 181 | 列表滚动 / 翻页动画子 proc | 动画时序 |
| `prep_confirm.c` | 102 | 是/否 对话框子 proc（比内联版晚约 3 帧） | 对话框 |
| `prep_skill.c` | 123 | 技能页左面板：技能图标（`Copy2dChr` 进 OBJ VRAM + 每帧 `PutSprite`），物品面板的绘制一点不碰 | 改技能页左面板 |
| `prep_menuscrollbar.c` | 262 | 滚动条 proc（实际只有物品界面用；头文件注释说「菜单和人物列表共用」已过时） | 滚动条 |
| `prep_utils.c` | 183 | `gPrepUiPal`、`ProcScr_PrepDescText`（含 `Msg_PrepMenuDesc[]`）、帮助框错误框、光标 clamp | 描述文字 / 调色板 |
| `prepphase.c` | 503 | **地图侧的出击阶段**（部署位置、地图换位），不是 prep 菜单 | 改地图阶段时 |
| `prep_bgscroll.c` | 73 | BG3 流动背景（vsync 树） | 背景 |
| `prep_testmenu.c` | 135 | 探针 `gPrepProbe` + `prep_probe_sync_*` | 加探针字段 |
| `prep_img.s` | - | 图形数据 | 不用读 |

`include/prepscreen.h`（819 行）分两段：**上面是跨模块公开接口**（videolloc 常量、`gPrepUiPal`、
滚动条、`StartBmSupply*`），**`Module internals` 以下是本目录内部**。新加跨模块入口放上半段。

历史/设计：`docs/develop-notes/prepscreen-refactor-plan.md`。**只信 §8**（当前状态 + commit 列表 + 坑）；
§1–§4 是重构前快照，行号和结构都已过时。§5 是验证方案。

**第一次接手的最短路径**：读本文 §0 + §2 → `grep -n "PROC_LABEL" src/Common/prepscreen/prepmenu.c`
看脚本骨架 → 只打开你要改的那一个 proc 的文件。不要从 `prepmenu.c` 第 1 行开始读。

---

## 2. 状态模型（改代码前必须认这几张表）

### 2.1 `PrepMenuProc`：一个结构体装整块 prep 状态

都在 `include/prepscreen.h`。真正天天用的：

| 字段 | 含义 |
|---|---|
| `screen` | `PREP_SCREEN_MENU` / `PREP_SCREEN_UNITLIST` —— **谁有输入权** |
| `menu_page` | `enum prep_menu_page_id`：当前显示哪个菜单页（MAIN / ITEM / SKILL） |
| `page_cursor[]` | 每页一个光标，页关掉再开还在 |
| `unit_index` / `cursor_row` / `scroll_y` | 人物选择的光标（`scroll_y` 是像素）、手上行号 |
| `menu_unit_index` / `saved_unit_index` / `saved_y_diff` / `saved_hand_y` | 进物品子菜单/交易时保存人物列表状态 |
| `cur_counter` / `max_counter` / `unit_count` | 已部署 / 上限 / 列表长度 |
| `a_button_state` | 位：`PREP_ABUTTON_UNIT_SELECTED`（列表里按过一次 A）、`PREP_ABUTTON_START_BATTLE`（列表顶部再按 UP） |
| `sub_action` | 要打开哪个子屏（`enum prepscreen_sub_action`），`AtMenu_StartSubmenu` 按它分支 |
| `pending_action` | 人物选择 proc 退出时交给父 proc 的动作（`PrepMenu_AfterUnitList` 消费） |
| `title_changed` | 标题条处于「人物选择」状态（折叠时置 / 清，见 §5-1） |
| `scroll_timer` | **折叠动画共享计时器**（不是滚动位置！折叠前必须是 0） |
| `unit_list_shown` | 左面板显示人物列表（`title_changed` 基本与它同步，但代码只认自己的 flag） |
| `unk_39` `unk_48` `link_arena_flag` | 纯占位，别用 |

子结构（`ProcPrepUpperDisp` / `PrepSubItemProc` / `ProcPrepItemListDraw` / `ProcPrepDiscardScreen`）
用 `PROC_HEADER_EXT(struct PrepMenuProc)`：**只借 proc header，不复制父字段**，父字段一律
`proc->proc_parent->xxx` 读。

### 2.2 菜单页面表（`prepmenu.c` 的 `s_prep_menu_pages[]`）

一个页面 = 一段 `gPrepMenuItems` + 一个光标 + 窗口几何 + 行为钩子。字段：
`clear_{x,y,w,h}`、`frame_{x,y,w}`、`text_{x,y}`、`hover_{x,y}`（**tile**）、
`hand_{x,y}`、`help_{x,y}`（**像素**）、
`back`（B 回到哪页；只有人物选择 proc 读它）、`shows_prompt`（是否显示 PRESS START）、
`desc_base`、`init_desc_item` / `init_desc_slot`、`update_items`、`cancel`。

**加一个页面的三步**（页面 id → 表项 → 注册 items）写在头文件那段注释里，`PREP_MENU_PAGE_SKILL`
就是最小样例（`a227b1d3` 起，后来改成物品式两步流程）：主菜单项先把人物列表（这里标题条显示
`SKILL EDIT`）折进来，人物列表按 A 打开该页，页压在原来的物品面板那一块、B 回人物列表，
页里是「特技１／特技２」两个占位项。主菜单图 `Img_PrepMenuObjects` 现在由
`contents/prepscreen/Img_PrepMenuObjects.png` 生成，`SKILL EDIT` 直接画在它的空闲 tile
（`0x8E..0x97` / `+0x20`，PNG 的 (112,32) 起 80×16，就在 `ITEM EDIT` 下面一格）里，
用 `Sprite_PrepTitleSkillEdit` 引用。

技能页也带标题描述：`desc_base = PREPMENUITEM_SKILL1 - PREP_MENU_DESC_SKILL1`
（`desc_base` 是“映射到 slot 0 的 item index”，所以新页要把自己的 index 减到槽位号上），两个选项分别落到
`PREP_MENU_DESC_SKILL1/2`（`Msg_PrepMenuDesc[]` 里的 `MSG_PREP_MENU_SKILL1/2_NOTE`），
所以光标停在技能页上时上边栏显示的是描述，不再是 `SKILL EDIT` 图块——和物品子菜单一致。
`prep_menu_open_page()` 会自己调 `prep_menu_refresh_desc()`，打开页面即刷新第一项的说明
（见 §5-14）。

**左面板两个平级的列表**（`prepmenu.c` + `prep_skill.c`）：面板只有一个入口
`PrepUnit_DrawLeftPanel()`——清屏、画框、`ClearIcons()` 之后二选一填内容：

| 实现 | 内容 | 判据 |
|---|---|---|
| `PrepUnit_DrawItemList()`（`prepmenu.c`，static） | 物品图标 + 名字 + 耐久（BG tilemap） | 默认 |
| `PrepSkill_DrawLeftPanel()`（`prep_skill.c`） | 把 16×16 技能图标 `Copy2dChr()` 进 OBJ VRAM（`OBCHR_PREPMENU_SKILL` 0x180 起）；2D 映射下图标 n 落在 tile `0x180+2n`/`0x181+2n` 与 `0x1A0+2n`/`0x1A1+2n`，所以一块覆盖 16 个，第 17 个会绕回来压到第 1 个（`sid[]` 是 31 项，`setup_skill_list()` 的来源扩展时要留意这里）。画多少个只看 `SkillList::amt`，网格 `5×4` 只是布局、不参与截断。没技能时写 `MSG_PREP_MENU_NO_SKILL`（「特技なし」）。`PrepSkill_PutIconSprites()` 每帧 `PutSprite()`（`PrepUpperDisp_Loop` 里调） | `PrepSkill_ShowsLeftPanel()`：`proc->unit_list_shown != FALSE && GetPrepScreenMenuCurrentItemIndex(proc) == PREPMENUITEM_SKILL`（主菜单没收起时不会提交，避免图标压在菜单项上） |

**为什么走 OAM 而不是 BG**：BG tile 是 8×8 像素，tilemap 没有半 tile 位置，像素级微调只能靠 OAM。
**OBJ VRAM 0x180 和帮助框共用**：`LoadHelpBoxGfx()` 也解压到 `OBCHR_HELPBOX_180`，所以
`PrepMenuHelpbox()` 打开时重载帮助框图形、`PrepMenu_MenuScreenInput()` 关闭时调
`PrepSkill_DrawLeftPanel()` 恢复图标，`PrepSkill_PutIconSprites()` 在 `help_open` 期间不提交 sprite。

两个实现都**只填内容**，谁也不认识对方——物品页（`PREP_MENU_PAGE_ITEM`）的绘制因此完全不受影响。
判据只看**主菜单光标**，所以 `prep_menu_unitlist_page_cancel()` 必须先把
`proc->menu_page` 设回 `PREP_MENU_PAGE_MAIN` 再重画面板，否则从技能页按 B 回来会画成物品列表。
换人走的 `StartPrepItemListDraw()` 也分派：技能图标一次画完（数量取自 `SkillList::amt`），直接调 `PrepUnit_DrawLeftPanel()`
画完返回 `NULL`（不启逐帧 proc）；物品才 `SpawnProc(ProcScr_PrepItemListDraw)` 每帧画 5 行。
`ProcPrepItemListDraw` 只服务物品列表，内部没有技能分支。
按 A 进技能页后这一块被 `PrepMenu_DrawMenuItems()` 清掉重画成「特技１／特技２」窗口，
`PrepSkill_ShowsLeftPanel()` 变假，sprite 不再提交。

### 2.3 菜单项与回调协议

```c
struct PrepMenuItem {                         /* gPrepMenuItems[16]，按注册顺序存 */
	enum prep_menu_action (*func)(struct PrepMenuProc *);
	int desc;      /* R 帮助框的 msg id */
	u8 color;      /* TEXT_COLOR_SYSTEM_GRAY = 不可选（PrepMenuOnSelected 返回 NONE） */
	u8 page;       /* 属于哪个页面 */
	int name;      /* msg id */
	u8 index;      /* enum PrepMenuItemIndex，跨页唯一 */
};
SetPrepScreenMenuItem(func, page, name_msg, color, desc_msg, index);
```

- 回调**返回动作**，不自己 `Proc_Goto`；`PrepMenu_DoAction()` 把动作映射成
  `L_PREPMENU_*` label。`PREP_MENU_ACTION_NONE` = 拒绝（输入循环放 0x6C 失败音），`DONE` = 留在原地。
- `desc_base`：标题描述 slot = `index - desc_base`，索引 `Msg_PrepMenuDesc[]`（`prep_utils.c`）。
  所以 `desc_base` 必须 = **该页首项的 index**；没有标题描述的页用 `PREP_MENU_DESC_NONE`。
- 页面 id 顺序只影响 `page_cursor[]` 的大小，不影响行为。

### 2.4 子屏（物品界面）

`PREP_SUB_ACTION_*`（`sub_action`）+ `AtMenu_StartSubmenu` 决定开哪个：

| sub_action | 打开的东西 | 返回分支 |
|---|---|---|
| `TRADE` / `CONVOY` / `DISCARD` / `VIEW_ALL` | 本目录的 proc（`StartPrepSubItemScreen` / `StartPrepDiscardItemScreen`） | `PrepMenu_InitScreenExt` + `L_PREPUPPERDISP_INIT` + `StartWindowBox` |
| `SAVE_MENU` / `ARMORY` | `StartSaveMenu` / `StartDefaultArmoryScreen` | `PrepMenu_InitScreen`（**全量重建**） |
| `STATSCREEN` | `StartModernPrepStatScreen` | `PrepMenu_InitScreen` + `L_PREPMENU_FROM_STATSCREEN` |
| `8`（占卜） | `ProcScr_Augury` | `PrepMenu_InitScreen` |
| `> STATSCREEN` 的值 | — | 额外走 `L_PREPMENU_FADE_BACK`（淡入；实现函数叫 `StartPrepMenuFadeOut`，名字与方向相反） |

新增 sub_action 一定要去 `AtMenu_OnSubmenuEnd` 加分支，否则返回后不重画（黑屏/残影）。

`PrepSubItemProc` 靠 `screen_kind`（`PREP_ITEM_SCREEN_*`：ENTRY / TRADE / SUPPLY / VIEWALL /
BM_SUPPLY / SUPPLY_DROP）区分界面，靠 `entry_screen`（`PREP_ITEM_ENTRY_*`）决定从哪条 label 进来；入口参数是
`struct PrepItemScreenArgs { entry, kind_page }`。退出时 `PrepSubItem_OnEnd()` 把
`convoy_page` 写回 `parent->viewall_page / supply_page`。

### 2.5 物品模型与绘制缓冲

- `gPrepItemList`（`struct PrepItemList`）：`data[400]` 全量、`page_table[400]` 当前 kind 页排序后的副本、
  `total_items`、`page_rows`（= 滚动条总量）。`PrepAllItems_SortByKind(page)` 同时做「拷页 + 排序」。
- `gPrepTsaBuf[0x400]`：左面板 29×29 的 TSA 快照，**折叠动画就是从这里搬**（所以折叠前必须重新生成）。
- `gPrepTexts1[2][10]` / `gPrepTexts3[2]` / `prepmenu.c` 的 `gPrepMenuTexts[6]` /
  `prep_skill.c` 的 `sPrepSkillText`：物品界面/菜单项/技能页的 Text 池，全部 `EWRAM_OVERLAY(0)`。
  **每个界面自己 reset + 注册自己的句柄**（`PrepMenu_InitTexts()` / `PrepUnitList_InitTexts()` /
  `PrepSubItemScreen_InitTexts()` / `PrepDiscard_InitTexts()`）：BG 字库是一个全局递增池，
  `InitText*` 从 `gActiveFont->chr_counter` 往后切槽，先 `ResetText()` 再注册才不会叠加到上一个界面。
  主菜单/人物选择/物品界面各自只占自己那份（人物选择约 203 槽 + 数字特殊字符 ~28 槽，到 0x24E；
  菜单约 102 槽），池的上限是 `BGCHR_PREPMENU_CHIBI`（0x2C0）。
  `gPrepMenuTexts` 同时当「菜单页条目」和「左面板物品名」用（页压在物品列表上，两者不会同屏）。
- `gPrepSubMenuIcons[20]`：物品界面图标缓存（0xFF = 空）。
- 左面板（`TM_OFFSET(0, 8)` 12×11 那一块）平时画物品列表；主菜单光标停在「特技」上
  （`PREPMENUITEM_SKILL`）时改用 OAM 画 5×4 技能图标（见 §2.2 与 `prep_skill.c`），
  图形常驻 `OBCHR_PREPMENU_SKILL`（0x180），每帧 `PrepSkill_PutIconSprites()` 提交。
- 全局数据全部 `EWRAM_OVERLAY(0)`（见 §5-4）。

---

## 3. 怎么追一条流程（5 步法）

1. **按键从哪进**：菜单是 `PrepMenu_MenuScreenInput()`，人物选择是 `PrepUnitList_Idle()`，
   物品界面是 `PrepSubItem_SelLoop1/2`、`PrepItem_Trade_Loop`、`PrepSubItem_ViewAll_Loop`。
   `gKeySt` 语义见 §5-11。
2. **回调返回什么动作**：`PrepMenuOnSelected` → `item->func()` → `enum prep_menu_action`。
3. **动作 → 脚本**：`PrepMenu_DoAction()` 映射 label；`ProcScr_AtMenu` 的 label 名在
   `enum prepscreen_menulabel`。物品界面看 `enum proclabel_prep_subitem_screen`。
4. **谁画**：BG 的 `gBg0Tm/gBg1Tm/gBg2Tm` 在 `PrepMenu_DrawMenuItems` / `PrepScreen_DrawScreenInfo`
   / `PrepUnit_DrawLeftPanel`（左面板统一入口，见 §2.2）；sprite 在 `ProcScr_PrepUpperDisp` 的 loop。
   改绘制基本只碰这两处。
5. **状态落到哪**：`PrepMenuProc` 字段、`gPrepItemList`、父 proc 的 `viewall_page/supply_page`。

**例 1：站在主菜单按 A 点「記録する」**
`PrepMenu_MenuScreenInput` → `PrepMenuOnSelected` → `PrepScreenMenu_OnSave`（置 `sub_action = 7`，
返回 `OPEN_SUBSCREEN`）→ `L_PREPMENU_OPEN_SUBSCREEN`（淡到黑）→ `L_PREPMENU_SUBMENU_START`
→ `AtMenu_StartSubmenu`（`StartSaveMenu(proc)` + `PrepItem_BlockUpperfxDisp`）→ 存档 proc 结束
→ `L_PREPMENU_SUBMENU_END` → `AtMenu_OnSubmenuEnd`（`PrepMenu_InitScreen` 全量重建 +
`L_PREPUPPERDISP_INIT` → `7 > 6` 所以再走 `L_PREPMENU_FADE_BACK`）→ `L_PREPMENU_IDLE`。

**例 2：主菜单 → 人物选择 →「アイテム整理」→ 交易**
主菜单 A（光标在「ユニット選択」）→ `PrepScreenMenu_OnPickUnits` → `FOLD_TO_UNITLIST` →
`L_PREPMENU_FOLD_TO_UNITLIST`（reload 计时器 → spawn `ProcScr_PrepUnitList`，播折叠）→
列表里移到「アイテム整理」再 A → `PrepScreenMenu_OnItems`（screen == UNITLIST 分支：存
`menu_unit_index`/`saved_y_diff`/`saved_hand_y`，`screen = MENU`，`prep_menu_open_page(ITEM)`）→
人物选择 proc 下一帧看到 `screen == MENU` 自己退出 → 父 proc 回到 `L_PREPMENU_IDLE` 接管输入 →
A 落 `PrepScreenSubMenu_OnTrade` → `PREP_SUB_ACTION_TRADE` → `AtMenu_StartSubmenu` →
`StartPrepSubItemScreen(proc, {ENTRY_TRADE, 0})`。

---

## 4. 任务 recipe

**加主菜单项**：`InitPrepScreenMainMenu()` 里 `SetPrepScreenMenuItem(...)`；回调写在
`prepmenuitem.c`（返回动作，不 `Proc_Goto`）；需要标题描述就加 `PREP_MENU_DESC_*` slot +
`Msg_PrepMenuDesc[]` 一项，并把该页 `desc_base` 设成它的 index；名字/帮助文本走下面「加文本」。

**加二级菜单页**：头文件加 `PREP_MENU_PAGE_*`（`PREP_MENU_PAGE_COUNT` 之前）→
`s_prep_menu_pages[]` 加表项（copy `PREP_MENU_PAGE_SKILL` 改几何）→ 注册 items →
某个主菜单回调里 `prep_menu_open_page(proc, 页)` → `cancel` 钩子里 `prep_menu_open_page(MAIN)`。
**注意 `page_cursor[]` 会随页数变长，`PrepMenuProc` 的所有偏移和 `STATIC_ASSERT` 都要重算（§5-3）。**

**加子屏**：`enum prepscreen_sub_action` 加值 → 回调里置 `proc->sub_action` 并返回
`OPEN_SUBSCREEN`（`StartWindowBox(proc, 1)` + 淡入）→ `AtMenu_StartSubmenu` 加 case（spawn 子 proc +
`PrepItem_BlockUpperfxDisp`）→ `AtMenu_OnSubmenuEnd` 加 case（重画 + 回哪个 label）。
子 proc 用 `PROC_HEADER_EXT(struct PrepMenuProc)`，状态尽量留在父 proc（上屏显示每帧读父）。

`PrepItem_BlockUpperfxDisp(proc)` 必带：它把 `ProcScr_PrepUpperDisp` 停到
`L_PREPUPPERDISP_BLOCK`（不再每帧 PutSprite，否则手/标题/地图会画在你的子屏上）；
返回时 `AtMenu_OnSubmenuEnd` 里的 `Proc_Goto(disp_proc, L_PREPUPPERDISP_INIT)` 负责重启它。

**改窗口/布局**：只改 `s_prep_menu_pages[]` 的几何 + 对应的 `TmFillRect` 清除区；
tile 与像素别混（§0）。改完 `prep-regress.sh check --scenario S01`（probe + 画面），
或 `dump --scenario S01 --frame <N>` 导 VRAM/pal/OAM 看实际写进去的东西。

**加文本**：新 `## MSG_<NAME>` 放进 `texts/misc/*.txt`，**include 加在 `texts/texts.txt` 末尾**
（id 按 include 顺序分配，插中间会让后面全部错位）；`make all` 会重生成
`include/constants/msg.h`（tracked，要一起提交）和 `texts/msg_generated.c`（ignored）。

**改地图侧（出击地点、换位）**：`prepphase.c` 的 `ProcScr_PrepPhase`，与菜单无关。

---

## 5. 坑清单（症状 → 原因 → 查法）

1. **标题条顶右出现「アイテム整理」/「ユニット選択」不见了**
   → `title_changed` 卡在 1。`PrepDisp_PutTitleSprite()` 里 `title_changed != 0` 时
   `x = -title_slide_x`（≈ -160），`Sprite_PrepTitleMenuSelect` 被推出屏外、
   `Sprite_PrepTitleItemEdit` 落到 160px。它由 `PrepUnitList_FoldIn/FoldOut` 维护，
   而 fold-out 只有在 `scroll_timer == 0` 时才清它 —— 折叠前必须先把 `scroll_timer` 归零
   （历史上靠脚本 label `L_PREPMENU_FOLD_TO_MENU` 里的 `PrepScreen_ReloadLeftUnitInfoFromStatscreen()`，
   `92b760dd` 找回）。同因还会让折叠动画一帧塌掉。
   **查法**：`grep -n "title_changed\|scroll_timer" src/Common/prepscreen/*.c`。
2. **返回子屏后黑屏 / 残影 / 标题不动** → `AtMenu_OnSubmenuEnd` 少了分支；只有 `STATSCREEN`
   走 `FROM_STATSCREEN`，`> STATSCREEN` 走 `FADE_BACK`，其余 `Proc_Break`。
3. **改了 `PrepMenuProc` 后到处行为漂移** → 字段偏移变了但注释/依赖没更新。
   `STATIC_ASSERT(sizeof(struct PrepMenuProc) == 0x68)` 只是最后一道闸；`page_cursor[]` 在
   0x33，页数一变，它之后的所有字段整体平移（第 3 页那次是 `0x64 → 0x68`，多了 4 字节对齐填充）。
   **自检**：临时写一个 `.c`，对每个 `/* xx */` 做 `STATIC_ASSERT((u32)&((struct PrepMenuProc *)0)->field == 0xXX);`
   用同样 CFLAGS 编一次再删。
4. **`EWRAM_OVERLAY(0)` 的数据被踩** → `lds/gba_cart.lds` 里 `.ov0` 与 banim 的 `.ov1`
   都从 0x02000000 开始，重叠。**prep 期间不要进 banim**（转职/升级动画），新建的 prep 状态
   也不要放 `EWRAM_OVERLAY(0)`（放普通 `.ewdata` 或 proc 字段）。详见 plan §8.5-12。
5. **主菜单第 6 项文字/状态诡异** → `gPrepMenuTexts[PREP_MENU_TEXT_MAX]` 只有 6 个槽（主菜单上限）：
   `PrepMenu_DrawMenuItems()` 会把超出 6 的条目 clamp 掉，加第 7 项要先扩数组并重新算字库预算。
   字库整体预算见 §2.5；池的硬上限是 `BGCHR_PREPMENU_CHIBI`（0x2C0），越界会踩脸和滚动箭头
   （箭头已挪到 `BGCHR_PREPMENU_ARROW` = 0x2D0）。
6. **新页面标题描述串到别的页** → `desc_base` 没设成该页首项 index，slot 撞到交易/舍弃的描述。
7. **除法**：`/2 /4 /8` 可直接写，其余 `k_udiv/k_umod`，除 10 用 `k_udiv10/k_umod10`；
   链接不带 libgcc/newlib，漏了直接**链接失败**。自查 `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'`。
8. **探针契约**：`gPrepProbe` 是 0x14 字节固定布局（`include/hacks/prep_testmenu.h`），
   回归脚本按 `+0x00/0x04/0x08/0x0C/0x10` 读 5 个 u32；**只能往后追加**，改顺序就废掉所有 golden。
   `prep_probe_sync_*` 在每个 idle loop 开头调一次。A/B 验证用 `PREP_PROBE_DISABLED=1` 编译，
   然后 `check --skip-probes`。
9. **改文本 id** → 见 §4「加文本」；`MSG_COUNT` 只是总数，表长上限 `MSG_LENGTH = 0x1400`。
10. **帮助框状态**：`PrepSubItemProc.help` 是 `enum prep_help_state`（NONE/EMPTY_NOTE/ITEM）；
    viewall 的「单位物品列」框有个已知怪癖（只开框不记 ITEM 态，`count <= 4` 判定依赖它）。
11. **按键时序**（写测试或查输入不生效）：`gKeySt->pressed` 是当帧按下边沿；`repeated` 要
    `repeat_delay = 12` 帧后才开始（`repeat_interval = 4`）；`pressed2` 是「本次 held 组合变化」
    的 1 帧脉冲（L+方向快滚就是靠它立刻响应）。所以脚本里 `--hold N:DOWN` 的 N=5 只产生一次
    `pressed`，不会 `repeated`。
12. **子结构被当成父结构**：`PROC_HEADER_EXT(struct PrepMenuProc)` 只借 header（0x00–0x28），
    子结构与 `PrepMenuProc` 的 0x29 之后只是**地址重叠**，不是继承；读父字段必须走 `proc_parent`。
13. **切页后旧窗口残留 / 新框位置错** → `s_prep_menu_pages[]` 的 `clear_{x,y,w,h}` 必须盖住
    **上一页**画在同一区域的内容（`PrepMenu_DrawMenuItems` 只清自己的 clear 区，BG0/BG1 都清）。
    `PREP_MENU_PAGE_SKILL` 和物品页共用物品面板那一块，所以它的 clear 区从 y=8 开始、13×12
    （把物品面板的边框也盖掉；窗口本身按 item 数自动缩短）。
14. **新页面有 `desc_base` 但标题栏文字不对** → `prep_menu_open_page()` 现在会调
    `prep_menu_refresh_desc()`，按当前光标把 slot 换过来（描述文字是全局共享的一份 sprite
    text，不刷新会停在别的页留下的文字上）。注意 `desc_base` 不是“首项 index”，而是
    `item index - slot 号` 的基数：物品页是 `PREPMENUITEM_TRADE`（slot 0），技能页要落到表尾
    的新槽位，所以写成 `PREPMENUITEM_SKILL1 - PREP_MENU_DESC_SKILL1`。
15. **技能模式的标题条**：`SKILL EDIT` 和 `ITEM EDIT` 一样是预渲染图块，只是它不在
    `roms/fe6.gba` 里：源图是 `contents/prepscreen/Img_PrepMenuObjects.png`，画在 `ITEM EDIT`
    正下方那格（`0x8E..0x97` 顶行 / `0xAE..0xB7` 底行，PNG 的 (112,32) 起 80×16 区域），由
    `prep_img.s` 的 `.incbin "contents/prepscreen/Img_PrepMenuObjects.4bpp.lz"` 进 ROM（调色板
    用同一 PNG 生成的 `.gbapal` 两个 bank）。图块在表里按一列排：`MENU SELECT` (112,0)、
    `ITEM EDIT` (112,16)、`SKILL EDIT` (112,32)，三个字的左边缘对齐、词间距都是 8px。
    `Sprite_PrepTitleSkillEdit` 三块 32/32/16 像素（tile base `0x8E/0x92/0x96`），
    在 `PrepDisp_PutTitleSprite()` 里按 `menu_item` 选图。注意这张图**不能加长**：
    `0x240 + 0xC0` tile 已经到 `0x6000`（描述文字 sprite text 区），新字母只能塞空 tile。
    字形来源：`I/T/E/D` 直接从 ITEM EDIT 的 8px cell 抠出来（`EDIT` 整段原样复制），`L` 由
    `E` 去掉上横和中横得到，`S/K` 是手绘的——ROM 没有这套斜体字库，`MENU SELECT` 是大字号，
    不能混用。`Img_PrepMenuObjects_pal2.png` 是同一份 tile 用第二个调色板 bank 渲染的检查副本，
    改图时要一起挪，别只改一张。
16. **proc 结构体别超过 0x6C 字节**：`SpawnProc()` 从 `sProcArray[]` 里切 `sizeof(struct
    ProcDummy)`（0x6C）一块给 proc 用；结构体再大就会写到下一个 proc 的 header 上，症状是
    黑屏 / 花屏 / 卡死。`PrepMenuProc` 已经是 0x68，接近上限；`ProcPrepDescText` 只有 0x54，
    想加东西先算清楚（本项目的 `STATIC_ASSERT` 在非 MODERN 构建里是空的）。

---

## 6. 验证 checklist（每次改完）

```bash
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
export PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/devkitARM/bin:$PATH

make all                                              # 必须 -Werror 无 warning
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'     # 必须无输出
```

模拟器回归（**先问用户**，`AGENTS.md` §4）：

```bash
./tools/emu/prep-regress.sh list                       # S01–S17 场景
./tools/emu/prep-regress.sh show --scenario S08        # 把 golden 的 probe 拆成字段
./tools/emu/prep-regress.sh check --scenario S08       # 逐帧哈希 + probe 比对
./tools/emu/prep-regress.sh record --scenario S08      # 改了预期行为才重录
./tools/emu/testmenu-tests.sh                          # case 07–13/21 是 prep 相关
```

- 判据：**probe 逐值**最重要，其次静止帧 `--shot`；帧哈希只在同一实现相邻版本间比。
  S10/S11 有翻页动画窗口（`IGNORE=`），窗口内不比帧。
- `.build/` 被 gitignore；没有 golden 时 `check` 会失败，需要先 `record`（会覆盖基线，慎用）。
- 纯逻辑/数据改动可以只 `make all`；只改文档/脚本可以说明未跑构建。

风格：kernel style，批量迁移用 `agent-guides/style/convert.py`（**不要裸跑 clang-format**，
坑见 `agent-guides/style/SKILL.md`），改完 `git diff` 逐 hunk 复核。

---

## 7. 省 token 的读法

- **先 grep 符号再读文件**：
  `grep -rn "PROC_LABEL" src/Common/prepscreen/prepmenu.c`（看脚本骨架）、
  `grep -n "enum prep_menu_action" -A20 include/prepscreen.h`、
  `grep -rn "SetPrepScreenMenuItem" src/Common/prepscreen/prepmenu.c`。
- **别读的东西**：`prepscreen_disp.c` 里 250–550 行的 sprite/OAM 表、`prep_subitemscreen_disp.c`
  的图标/字库表、`prep_img.s`、`Img_*`/`Pal_*` 的 extern 列表。它们是数据，改绘制不需要看。
- **`unk_XX` 一律当填充**，只有当某个 `unk` 被真代码引用时才去查它。
- **看历史用 `git log -S<符号> --oneline -- <file>`**：这个目录的很多行为是「照原版还原」，
  commit message 里写着原因（例：`92b760dd` 折叠计时器、`a227b1d3` 二级菜单页）。
- 找某个屏幕的完整流程时，**从 `ProcScr_*` 数组读起**（label 名就是流程），比顺着函数调用读快得多。

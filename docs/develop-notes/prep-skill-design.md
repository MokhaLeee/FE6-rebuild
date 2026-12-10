# Prep Skill 技能遴选子界面设计

> 设计稿，不是实现记录。参考 FE6 的 `prep_subitemscreen.c`（物品子界面全屏重建）
> + FE8 cskillsys kernel 的 `PrepSkill2`（技能装备屏）的交互。

---

## 1. 目标

现在的 `PREP_MENU_PAGE_SKILL` 还是占位：左面板画一版 5×4 的技能图标网格
（`prep_skill.c`，画多少个由 `SkillList::amt` 决定，一块 OBJ VRAM 最多 16 个），
页里是「特技１／特技２」两个空槽。要把它变成**能真正挑技能**的子界面：

1. 左边看**已装备**的技能（进场生效的），右边看**已学会**的技能池；
2. 手光标在两边移动，A 装备 / 卸下，B 返回人物列表；
3. 顶部栏仍是 `SKILL EDIT` 标题，底部显示当前光标的技能名 + 描述。

---

## 2. 为什么不叠加在 prep 菜单上

上一版设计是「复用左/右面板，右面板临时顶掉单位列表」。问题：

- 右面板的单位列表走 **BG2 + `-16 tile` 的 x 偏移**（`SetBgOffset(2, -0x80, ...)`），
  要在同一块画学习池得反复算偏移，还容易和滚动条打架；
- 两列表加起来 5x3 + 7x4 塞进 12 + 17 tile 的面板，右边只剩 1 列余量；
- 清屏/重画要同时照顾 `PrepMenu_DrawMenuItems()` 的窗口、手光标、帮助框，
  状态散在 `prepmenu.c` / `prepscreen_disp.c` / `prepmenuitem.c` 三处。

**改成和 `prep_subitemscreen.c` 一样的全屏子屏**：

- 进来先 `ResetText()` + `TmFill(gBg*Tm)` + 重载图形，屏幕完全归自己；
- 自己的 `ProcScr` 跑输入，B 退出时清屏；`AtMenu_OnSubmenuEnd` 负责把 prep 菜单
  整个重建回来（`PrepMenu_InitScreenExt` + `L_PREPUPPERDISP_INIT` + `StartWindowBox(-1)`）；
- prep 菜单的 `sub_action` 机制已经处理好了「淡入 → 子屏 → 淡出 → 重建」，
  不需要新写生命周期。

> 参考实现：`StartPrepSubItemScreen()` / `ProcScr_PrepSubItemScreen` /
> `PrepSubItemScreen_Init()` / `PrepSubItem_OnEnd()`（`prep_subitemscreen.c`）。
> 技能屏没有「交易 / 输送队 / 全物品」几个变体，只要一条脚本。

---

## 3. 布局

坐标单位是 **tile**（8x8）。图里 **2 个字符 = 1 个 tile**，横轴数字是 tile 的 x
（0..29），和 `gBg0Tm` / `gBg1Tm` / `gBg2Tm` 一一对应。

图例：

- `+ - |`：`PutUiWindowFrame()` 面板边框
- `[  ]`：16x16 技能图标（占 2x2 tile，画成 4 个字符宽）
- `>`：手光标（`PutUiHand`，16x16 OAM，压在图标左上角）
- `####`：分隔线
- **文字是 8x16，占上下两行 tile**，图里只画在上面那一行；隔行空白是文字的下半截

### 3.1 总览

```
    001122334455667788990011223344556677889900112233445566778899
 0  +----------------------------------------------------------+
 1  | SKILL EDIT                                    残り 3       |
 2  +----------------------------------------------------------+
 3  +--------------------------++------------------------------+
 4  | EQUIPPED          4 / 4  || LEARNED                      |
 5  |                          ||                              |
 6  |   [  ][  ][  ][  ][  ]   ||  [  ][  ][  ][  ][  ][  ][  ]|
 7  |                          ||                              |
 8  |   [  ][  ][  ][  ][  ]   ||  [  ][  ][  ][  ][  ][  ][  ]|
 9  |                          ||                              |
10  |   [  ][  ][  ][  ][  ]   ||  [  ][  ][  ][  ][  ][  ][  ]|
11  |                          ||                              |
12  |   [  ][  ][  ][  ][  ]   ||                              |
13  |                          ||                              |
14  |                          ||                              |
15  +--------------------------++------------------------------+
16  +----------------------------------------------------------+
17  | 剣術の極意                                               |
18  | 剣装備時、必殺 +10                                       |
19  +----------------------------------------------------------+
```

- 标题条（y 0..2）：`SKILL EDIT` 图块 + 右侧「残り n」（还能装备几个）。
- 左面板（x 0..13, y 3..15）：`EQUIPPED n / 4`，下面 5 列 × 4 行图标，
  图标起点 `(2, 6)`、步进 2 tile（上下相邻，所以隔行就是图标的下半截）；
  实际能画多少由 `SkillList::amt` 决定，一块 OBJ VRAM 最多 16 个，第 17 个
  会绕回来压掉第 1 个。
- 右面板（x 14..29, y 3..15）：`LEARNED`，下面 7 列 × 3 行图标，
  图标起点 `(16, 6)`、步进 2 tile，一页 21 个；超过一页用右面板滚动条。
- 底部描述条（y 16..19）：光标所指技能的名字 + 一行描述
  （`GetSkillNameStr()` / `GetSkillDescStr()`，和状态画面同源）。
- 手光标：左列表 `(1, 6 + row*2)`，右列表 `(15, 6 + row*2)`，两边各记一个
  `cursor`（`page_cursor[]` 那种 u8 数组）。

> 为什么左边 5 列 × 4 行、右边 7 列 × 3 行：列数沿用 cskillsys 的
> `PREP_SLLIST_LENGTH`（5，已装备）与 `PREP_SRLIST_LENGTH`（7，可学）。
> 行数两边各自来的——左边 4 行是现在左面板已经在用的网格
> （`PREP_SKILL_ICON_ROWS`），保持预览和子屏一致；右边 3 行是从 cskillsys 的
> 4 行压下来的，给滚动条和「一页 21 个」留位。两栏因此不等高，右侧底下空两行。

### 3.2 空状态

```
    001122334455667788990011223344556677889900112233445566778899
 4  | EQUIPPED          0 / 4  || LEARNED                      |
 5  |                          ||                              |
 6  |   なし                    ||  [  ][  ][  ][  ][  ][  ][  ]|
```

- 一个技能都没有时左面板只显示灰色「なし」（`MSG_PREP_MENU_NO_SKILL`），
  右列表照常可挑（挑中就直接进第一个槽）。
- 学习池为空时右面板显示灰色「なし」，手光标只能停在左列表。

### 3.3 满槽

```
    001122334455667788990011223344556677889900112233445566778899
 4  | EQUIPPED          4 / 4  || LEARNED                      |
 6  |   [  ][  ][  ][  ][  ]   ||  [  ][  ][  ][  ][  ][  ][  ]|
```

槽满时按 A：**替换光标所在的槽**（不是拒绝）——先在左列表按 A 选中一个槽，
再切到右列表按 A 覆盖。第一次按 A 时左列表该槽闪一下（`gPrepProbe` 记
`slot_armed`），第二次按 A 才写入，避免误触。

---

## 4. 数据模型

两个列表都是「有序的技能 id 数组 + 数量」，和 cskillsys 的
`struct SkillList` / `struct PrepEquipSkillList` 对应：

```c
/* 左列表：进场生效的技能 = P 表 + J 表 + Unit.skills[] 动态槽
 *        + SkillDynStat.skills[] 额外装备槽（只读视图） */
struct SkillList *GetSkillList(struct Unit *unit);      /* 已有 */

/* 右列表：这个单位学过、但没进场的技能池 */
struct PrepEquipSkillList {
	u8 amt;
	u16 sid[32];
};
struct PrepEquipSkillList *GetPrepEquipSkillList(struct Unit *unit);  /* 新增 */
```

- **左列表**直接复用 `GetSkillList()`，和战斗里判定用同一份快照，不会出现
  「画面显示有、实际不生效」。
- **右列表**是新数据：FE6 目前没有「学习池」，先按 `unit->id` 建一张全局表
  （`EWRAM_OVERLAY(0)`，和 prep 其它状态同段），测试阶段用
  `src/Test/fixtures/test-chapter.c` 的 `TestChapter_GiveRoySkills()` 填。
- 装备 = 把技能写进 `unit->skills[]` 的第一个空槽；卸下 = 该槽清 0。
  动态槽只有 **4** 个（`UNIT_DYNAMIC_SKILLS_COUNT`），要扩到 6 得同时改
  `Unit.skills[]` 和存档打包（`EmsFuncs.c`），**不在这次范围内**。

---

## 5. 交互

| 键 | 左列表（EQUIPPED） | 右列表（LEARNED） |
|---|---|---|
| 方向键 | 移动光标（5x4 网格） | 移动光标（7x3 网格，越界滚页） |
| 左右 | 切到右列表（保持行号） | 切到左列表（保持行号） |
| A | 卸下该技能（固定技能拒绝，SE 6C） | 装备到第一个空槽；满槽则覆盖「已选中」的槽 |
| B | 退出子屏回人物列表（`PREP_MENU_ACTION_DONE`） | 同左 |
| R | 帮助框：技能描述 | 同左 |
| START | 开始战斗（和现有技能页一致） | 同左 |

- 左列表里 **P 表 / J 表的固定技能不能卸**（灰字 + SE 6C），只有
  `unit->skills[]` 里的能卸。
- 装备/卸下后左列表立刻重画（`PrepSkillScreen_DrawLeftList()` 重载 OBJ VRAM），
  右列表只改文字颜色（已装备的变绿）。

---

## 6. 接入（和 `prep_subitemscreen.c` 同构）

### 6.1 新增 sub_action

```c
/* include/prepscreen.h */
enum prepscreen_sub_action {
	...
	PREP_SUB_ACTION_ARMORY = 10,
	PREP_SUB_ACTION_SKILL = 11,   /* 技能遴选子屏 */
};
```

### 6.2 入口（`prepmenuitem.c`）

```c
enum prep_menu_action PrepScreenMenu_OnSkillSlot(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	proc->sub_action = PREP_SUB_ACTION_SKILL;

	return PREP_MENU_ACTION_OPEN_SUBSCREEN;
}
```

### 6.3 起/收（`prepmenu.c`）

```c
static void AtMenu_StartSubmenu(struct PrepMenuProc *proc)
{
	switch (proc->sub_action) {
	...
	case PREP_SUB_ACTION_SKILL:
		StartPrepSkillScreen(proc);
		PrepItem_BlockUpperfxDisp(proc);
		break;
	}
	Proc_Break(proc);
}

static void AtMenu_OnSubmenuEnd(struct PrepMenuProc *proc)
{
	switch (proc->sub_action) {
	...
	case PREP_SUB_ACTION_SKILL:
		PrepMenu_InitScreenExt(proc);
		Proc_Goto(proc->disp_proc, L_PREPUPPERDISP_INIT);
		StartWindowBox(proc, -1);
		break;
	}

	/* 11 > PREP_SUB_ACTION_STATSCREEN，走 L_PREPMENU_FADE_BACK */
}
```

### 6.4 子屏 proc（`prep_skillscreen.c`）

```c
static void PrepSkillScreen_Init(struct ProcPrepSkillProc *proc)
{
	ResetText();
	ResetTextFont();
	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	InitText(&sTitleText, 7);
	InitText(&sNameText, 15);
	InitText(&sDescText[0], 20);
	InitText(&sDescText[1], 20);

	PutUiWindowFrame(0, 3, 14, 13, UI_WINDOW_REGULAR);   /* 左面板 */
	PutUiWindowFrame(14, 3, 16, 13, UI_WINDOW_REGULAR);  /* 右面板 */
	PutUiWindowFrame(0, 16, 30, 4, UI_WINDOW_REGULAR);   /* 描述条 */

	PrepSkillScreen_LoadIconGfx(proc);   /* Copy2dChr → OBJ VRAM 0x180 */
	PrepSkillScreen_DrawLists(proc);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);
}

static struct ProcScr CONST_DATA ProcScr_PrepSkillScreen[] = {
	PROC_19,
	PROC_YIELD,
	PROC_CALL(PrepSkillScreen_Init),
	PROC_REPEAT(PrepSkillScreen_Loop),
	PROC_CALL(PrepSkillScreen_OnEnd),
	PROC_END,
};

void StartPrepSkillScreen(struct PrepMenuProc *parent)
{
	struct ProcPrepSkillProc *proc = SpawnProcLocking(ProcScr_PrepSkillScreen, parent);

	proc->unit = GetUnitFromPrepList(parent->menu_unit_index);
}
```

- `ProcPrepSkillProc` 用 `PROC_HEADER_EXT(struct PrepMenuProc)`，父字段走
  `proc->proc_parent->xxx`（和 `PrepSubItemProc` 一样）。
- `PrepSkillScreen_OnEnd()` 清 BG0/1/2 + `EndFaceById`，和
  `PrepSubItem_OnEnd()` 对应。
- 每帧 `PrepSkillScreen_PutIconSprites()` 提交两栏可见的图标（左 5×4 最多 20 格、
  右 7×3 一页 21 个），和 `prep_skill.c` 一样一帧提交完，不做逐帧分批。

### 6.5 和现有 `prep_skill.c` 的关系

`prep_skill.c` 现在的 `PrepSkill_DrawLeftPanel()` / `PrepSkill_PutIconSprites()`
是给**人物列表技能模式**画的（`PREP_MENU_PAGE_SKILL` 那一页）。改全屏子屏后：

- `PREP_MENU_PAGE_SKILL` 页本身可以删掉，`PrepScreenMenu_OnSkill()` 直接从
  人物列表打开子屏；
- 或者保留那一页当「预览」，A 才进子屏——但两套绘制要共用
  `PrepSkillScreen_LoadIconGfx()`，别复制。

**建议**：保留 `PREP_MENU_PAGE_SKILL` 当预览（左面板 5×4 图标），A 进全屏子屏
做遴选。这样「特技１／特技２」两个占位项可以删掉，页里只留提示文字。

---

## 7. 待办 / 风险

1. **学习池数据源**：已学技能存在 `PidStats::learned_skills`（每 pid 8 字节 / 64 位位图），
   数据模型、对应表与置位时机见 `docs/develop-notes/learned-skills-design.md`；
   这里只剩 UI 接线没做。
2. **动态槽 4 个**：设计文档说「进场带 4~6 个」，现在只能 4 个，扩到 6 要动
   `Unit.skills[]`，影响所有存档。
3. **帮助框和技能图标共用 OBJ VRAM 0x180**（见 SKILL.md §2.2），子屏打开
   帮助框时也要走「重载帮助框图形 → 关闭后恢复图标」那套。
4. **手光标两份**：`ProcPrepUpperDisp` 每帧只 PutSprite 一个手，子屏里自己
   管两份，别和 prep 菜单的混。
5. **`PrepMenu_InitScreenExt()` 会重置 `gPrepMenuItemCnt`**（`ResetPrepMenuItem()`），
   子屏退出后 `AtMenu_OnSubmenuEnd` 重建时菜单项要重新注册——
   `PrepMenu_InitScreenExt` 里已经调了 `InitPrepScreenMainMenu()`，确认走的是
   同一条路。

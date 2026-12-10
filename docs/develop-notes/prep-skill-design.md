# Prep Skill 技能遴选子界面设计

> 设计稿 + 实现进展。参考 FE6 的 `prep_subitemscreen.c`（物品子界面全屏重建）
> + FE8 cskillsys kernel 的 `PrepSkill2`（技能装备屏）的交互。
>
> 2026-12-10：基础子屏已落地（静态 UI + B 退出），见 §0；§2 的四框布局草图已被
> §0.2 的 supply 式左右栏取代。

---

## 0. 实现进展（2026-12-10）

基础子屏已经落地：**静态 UI + B 退出**，还没有光标、滚动和装备逻辑。

| 项 | 状态 | 位置 |
|---|---|---|
| SKILL1/SKILL2 → 子屏 | ✅ | `PrepScreenMenu_OnSkillSlot()`（`prepmenuitem.c`） |
| `PREP_SUB_ACTION_SKILL` + 起/收 | ✅ | `include/prepscreen.h`、`AtMenu_StartSubmenu()` / `AtMenu_OnSubmenuEnd()`（`prepmenu.c`） |
| 子屏 proc + 静态布局 | ✅ | `src/Common/prepscreen/prep_skillscreen.c` |
| 右侧技能列表 | ✅ 前 7 项，不滚动 | `GetSkillList(unit)` + `GetSkillNameStr()` |
| 光标 / 上下移动 / 滚动条 | ❌ | — |
| A 装备 / 卸下 | ❌ | — |
| 帮助框、标题条 `SKILL EDIT`、「残り n」 | ❌ | — |

提交：`230727f3`（入口）、`e0837052`（修 `WindowIris`）、`28613619`（子屏走 iris）、
`fbe0b79b`（iris 提速到 20 帧）、`1046a337`（supply 式布局）、`120a1b8f`（去掉角色名）。

### 0.1 和这份设计稿的差异

1. **转场用 `StartWindowIris()`，不是最初草案里的 `OPEN_SUBSCREEN` 淡入淡出。**
   淡变（`StartPrepMenuFadeIn`）会把 `gPal` 全部 0x200 项压黑、把 display 关掉，
   子屏只会在黑屏里画完，等 `FADE_BACK` 才拉回来；改用 20 帧圆形 iris 后，进入、
   B 退出、父 rebuilt 三处都是同一个转场。`window-iris.c` 为此外补了三件事：
   自己 `SetDispEnable(1,...)`、收拢结束时关显示、结束时把终态 `SetWin1Box` 停进
   影子寄存器（HBlank 一停，`UpdateDispIo()` 每帧会用影子值覆盖 `REG_WIN1H`）。
   方向约定和 `WindowBox` **相反**：`> 0` 打开、`< 0` 收拢。
2. **`AtMenu_OnSubmenuEnd()` 的 SKILL 分支不进 `L_PREPMENU_FADE_BACK`。**
   `sub_action` 11 落在「`> PREP_SUB_ACTION_STATSCREEN`」那一侧，但那条路会再叠
   一次淡变（调色板又黑一次）。分支里自己 `PrepMenu_InitScreenExt()` + iris(+1) +
   `Proc_Break()` 回 idle。
3. **左栏不是 EQUIPPED 图标网格**，改成 supply 式：头像 + 下方一个空框（留给已
   装备技能）。**角色名已删除**（2026-12-10），§2 的四框草图不再适用。
4. **数据源只有 `GetSkillList()`**：§3 的学习池 `PrepEquipSkillList` 还没接，
   `learned_skills` 也只做到数据层。
5. **图标不再借用 `OBCHR_PREPMENU_SKILL`（0x180）**：子屏用自己的 OBJ chr
   `0x1C0` + OBJ pal `0x0A`，理由见 §5。

### 0.2 当前实际布局

画法和 `src/Core/Statscreen/modern-screen/README.md` 一样：横轴 30 tile、每个 tile
两个字符，左边是行号。`[  ]` 是 16x16 技能图标（占 2x2 tile），`SKILL` 是技能名。

```
 0
 1
 2      PORTRAIT
 3      96x80
 4                                +----------------------------+
 5                                | [  ]SKILL                  |
 6                                |                            |
 7                                | [  ]SKILL                  |
 8    +--------------------------+|                            |
 9    |                          || [  ]SKILL                  |
10    |                          ||                            |
11    |                          || [  ]SKILL                  |
12    |                          ||                            |
13    |                          || [  ]SKILL                  |
14    |                          ||                            |
15    |                          || [  ]SKILL                  |
16    |                          ||                            |
17    |                          || [  ]SKILL                  |
18    |                          ||                            |
19    +--------------------------++----------------------------+
```

`PORTRAIT` 是 96x80 的 OBJ，压在左框顶边上（y -4..76）；左框（tile 1..14, y 8..19）
现在空着，留给已装备技能；右框（tile 15..29, y 4..19）里是 7 行「图标 + 技能名」。

| 元素 | 实现 |
|---|---|
| 左框 | `PutUiWindowFrame(1, 8, 14, 12)`，x 8..120、y 64..160 |
| 头像 | `StartFace(0, fid, 0x40, -4, FACE_DISP_KIND(FACE_96x80_FLIPPED))`，x 16..112、y -4..76 |
| 右框 | `PutUiWindowFrame(15, 4, 15, 16)`，x 120..240、y 32..160 |
| 列表行 | 首行 `y = 40`（tile 5）、步进 16px、7 行；图标 tile 16..17（x 128），文字 tile 18（x 144） |
| 空池 | 第 0 行画灰色 `MSG_PREP_MENU_NO_SKILL`（特技なし） |

---

## 1. 目标

现在的 `PREP_MENU_PAGE_SKILL` 还是占位：左面板画一版 5×4 的技能图标网格
（`prep_skill.c`，画多少个由 `SkillList::amt` 决定，一块 OBJ VRAM 最多 16 个），
页里是「特技１／特技２」两个空槽。要把它变成**能真正挑技能**的子界面：

1. 左边看**已装备**的技能（进场生效的），右边看**已学会**的技能池；
2. 手光标在两边移动，A 装备 / 卸下，B 返回人物列表；
3. 顶部栏仍是 `SKILL EDIT` 标题，底部显示当前光标的技能名 + 描述。

---

## 2. 最初的四框布局（已废弃）

> 立项时的草图，只留一张总览作对照；当前实现见 §0.2。图里 2 个字符 = 1 tile，
> 左侧行号是 tile 的 y。`[  ]` 是 16x16 技能图标（占 2x2 tile）。

```
    001122334455667788990011223344556677889900112233445566778899
 0  +----------------------------------------------------------+
 1  | SKILL EDIT                                     LEFT 3      |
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
17  | SKILL NAME                                               |
18  | description                                              |
19  +----------------------------------------------------------+
```

---

## 3. 数据模型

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

## 4. 交互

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

## 5. 实际实现（2026-12-10）

`src/Common/prepscreen/prep_skillscreen.c`：

```c
struct ProcPrepSkillProc {
	/* 00 */ PROC_HEADER_EXT(struct PrepMenuProc);
	/* 2C */ struct Unit *unit;
};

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
	struct ProcPrepSkillProc *proc;
	u8 index = parent->menu_unit_index;

	/* menu_unit_index is 0xFF until the unit list has picked someone; fall back
	 * to the cursor so a stray call cannot index past gPrepUnitList */
	if (index >= parent->unit_count)
		index = parent->unit_index;

	proc = SpawnProcLocking(ProcScr_PrepSkillScreen, parent);
	proc->unit = GetUnitFromPrepList(index);
}
```

- `PrepSkillScreen_Init()`：BG 优先级、清 BG0/1/2、`UnpackUiWindowFrameGraphics()`、
  画左/右框、`ResetText()` 后注册 7 个 12-tile 句柄、`Copy2dChr()` 载入前 7 个图标、
  写技能名，最后 `StartWindowIris(proc, 1)`。
- `PrepSkillScreen_Loop()`：每帧 `PutSprite()` 提交 7 个图标；`B` → `StartWindowIris(proc, -1)`
  + `Proc_Break()`。
- `PrepSkillScreen_OnEnd()`：`EndFaceById(0)` + 清三层 tilemap。

**VRAM 分配**（本文件自己的 enum，不再引用 `prepscreen.h` 的图标块）：

| 资源 | 地址 | 说明 |
|---|---|---|
| OBJ chr | `0x1C0`（`OBCHR_MANIM_EFFECT`） | prep 不跑 banim/manim，无人加载；`savemenu.c` 也借这块 |
| OBJ pal | `0x0A` | prep 期间未使用（地图上归天气，天气和 prep 不同屏） |

> 2D OBJ 映射下行宽 0x20 tile，所以图标 n 落在 `0x1C0+2n` 和 `0x1E0+2n`；`0x1E0`
> 是 face slot 2 的起点，而 prep **只用 face slot 0**（`OBCHR_FACE_DEFAULT0`，0x2F0）。
> 以后 prep 若要第二张脸，先给图标换块。

---

## 6. 待办 / 风险

1. **学习池数据源**（未做）：已学技能存在 `PidStats::learned_skills`（每 pid 8 字节 /
   64 位位图），数据模型、对应表与置位时机见
   `docs/develop-notes/learned-skills-design.md`；这里只剩 UI 接线没做，当前子屏
   只列 `GetSkillList()`。
2. **动态槽 4 个**（未做）：设计文档说「进场带 4~6 个」，现在只能 4 个，扩到 6 要动
   `Unit.skills[]`，影响所有存档。
3. **帮助框的 VRAM 冲突已经解决一半**：子屏图标改用 `0x1C0` 后不再和帮助框
   （`OBCHR_HELPBOX_180`）共用，子屏以后开帮助框不用重载图标；但 `PREP_MENU_PAGE_SKILL`
   的预览网格仍用 `0x180`，菜单里开关帮助框还是要 `PrepSkill_DrawLeftPanel()` 恢复。
4. **手光标**（未做）：子屏还没有光标。`ProcPrepUpperDisp` 每帧只 PutSprite 一个手，
   子屏要自己管，别和 prep 菜单的混。
5. **`PrepMenu_InitScreenExt()` 会重置 `gPrepMenuItemCnt`**：已按物品屏的路径处理 ——
   `AtMenu_OnSubmenuEnd` 的 SKILL 分支调 `PrepMenu_InitScreenExt()`，里面会
   `ResetPrepMenuItem()` + `InitPrepScreenMainMenu(proc)`，页面（`page_cursor`）不变。
6. **还没做的交互**：上下移动、7 行窗口滚动 + 滚动条（`StartMenuScrollBar` +
   `SetPrepMenuScrollBarBaseInfo`）、A 键装备/卸下、SKILL1/SKILL2 区分
   （现在两个槽共用 `PrepScreenMenu_OnSkillSlot()`，没区分按的是哪个）、
   标题条 `SKILL EDIT` sprite 与「残り n」。

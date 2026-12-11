# Prep Skill 技能遴选子界面设计

> 设计稿 + 实现进展。参考 FE6 的 `prep_subitemscreen.c`（物品子界面全屏重建）
> + FE8 cskillsys kernel 的 `PrepSkill2`（技能装备屏）的交互。
>
> 2026-12-10：基础子屏已落地（静态 UI + B 退出），见 §0；§2 的四框布局草图已被
> §0.2 的 supply 式左右栏取代。
> 2026-12-11：左右两栏的滑窗方案见 §7（右栏 BG2 行窗口、左栏 OBJ 图标网格）。
> 已落地左栏 5x4 图标网格和两条滚动条的**显示**；滚动、光标与装备逻辑未实现。

---

## 0. 实现进展（2026-12-11）

子屏的可导航骨架已经落地：左右两栏各自的图标/列表、光标与滚动、R 帮助框、
「残り n」都能用，A 键装备 / 卸下也已接上（右栏 A 对已装备项是卸下）。

| 项 | 状态 | 位置 |
|---|---|---|
| SKILL1 → 子屏 | ✅ | `PrepScreenMenu_OnSkillSlot()`（`prepmenuitem.c`） |
| SKILL2 占位 | ✅ 只响 SE，不进子屏；**预留以后做别的功能** | `PrepScreenMenu_OnSkillSlot2()` |
| `PREP_SUB_ACTION_SKILL` + 起/收 | ✅ | `include/prepscreen.h`、`AtMenu_StartSubmenu()` / `AtMenu_OnSubmenuEnd()`（`prepmenu.c`） |
| 子屏 proc + 静态布局 | ✅ | `src/Common/prepscreen/prep_skillscreen.c` |
| 右侧技能列表 | ✅ 学过的技能（`UnitGetLearnedSkillList`），7 行窗口 + 滚动；图标和名字同在 BG2；已装备项绿字 | `PrepSkillScreen_DrawSkillList()` / `PutListRow()` |
| 左侧技能图标网格 | ✅ 已装备（`GetSkillList`），5x4 窗口按整行吸附滚动 | `PrepSkillScreen_PutLeftIconSprites()` |
| 左右两栏滚动条 | ✅ 分别跟随 `scroll_y` / `left_first_row` | `PrepSkillScreen_PutScrollBar()` / `PrepSkillScreen_PutLeftScrollBar()` |
| 右栏光标 / 上下移动 / 滚动触发 | ✅ 0..6 行光标（1/5 处滚动）+ 4px/帧滚动 | `PrepSkillScreen_HandleInput()`、`ProcScr_PrepSkillScroll` |
| 左栏光标 / 滚动触发 | ✅ 2D 光标 + 整行吸附（4 行窗口） | `PrepSkillScreen_HandleLeftInput()`、`PrepSkillScreen_SnapLeftScroll()` |
| A 装备 / 卸下 | ✅ 右栏 A 是切换：已装备（绿字）则卸下，否则装进第一个空槽；左栏卸下；满槽 / 固定技能拒绝 | `PrepSkillScreen_ToggleCurrent()` / `PrepSkillScreen_UnequipCurrent()`、`EquipSkill.c` |
| R 帮助框（技能描述） | ✅ 跟随光标，B/R 关闭 | `PrepSkillScreen_HandleHelp()` |
| 「残り n」 | ✅ 右上角，= 12 个装备槽里还空着的数量 | `PrepSkillScreen_PutRemain()` |
| 标题条 `SKILL EDIT` | ❌ | — |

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
3. **左栏是 supply 式的头像 + 5x4 技能图标网格**（2026-12-11 补上图标与滚动条），
   不是最初草案的「EQUIPPED 5x4 + 标题 + 计数」。**角色名已删除**（2026-12-10），
   §2 的四框草图不再适用。
4. **数据源已分开**：左栏 `GetSkillList()`（进场生效的技能），右栏
   `UnitGetLearnedSkillList()`（学过的全部技能，含已装备）。
5. **图标不再借用 `OBCHR_PREPMENU_SKILL`（0x180）**：右栏图形改走 BG2 tilemap
   （`PutIcon()`，BG 图标池从 `BGCHR_ICON_END` 往下分），左栏 sprite 用自己的
   OBJ chr `0x1C0` + OBJ pal `0x0A`，理由见 §5。

### 0.2 当前实际布局

画法和 `src/Core/Statscreen/modern-screen/README.md` 一样：横轴 30 tile、每个 tile
两个字符，左边是行号。`[  ]` 是 16x16 技能图标（占 2x2 tile），`SKILL` 是技能名。

```
 0
 1                         PORTRAIT          REMAIN 3
 2                         96x80
 3
 4                                 +----------------------------+
 5                                 | [  ]SKILL                  |
 6                                 |                            |
 7                                 | [  ]SKILL                  |
 8     +--------------------------+|                            |
 9     |                          || [  ]SKILL                  |
10     |   [  ][  ][  ][  ][  ]|  ||                            |
11     |                       |  || [  ]SKILL                  |
12     |   [  ][  ][  ][  ][  ]|  ||                            |
13     |                       |  || [  ]SKILL                  |
14     |   [  ][  ][  ][  ][  ]|  ||                            |
15     |                       |  || [  ]SKILL                  |
16     |   [  ][  ][  ][  ][  ]|  ||                            |
17     |                       |  || [  ]SKILL                  |
18     |                          ||                            |
19     +--------------------------++----------------------------+
```

`PORTRAIT` 是 96x80 的 OBJ，压在左框顶边上（y -4..76）；左框（tile 1..14, y 8..19）
里是 **5x4 技能图标网格**（2026-12-11 加），右边缘一条滚动条；右框（tile 15..29,
y 4..19）里是 7 行「图标 + 技能名」。两栏各自的滑窗方案见 §7。

| 元素 | 实现 |
|---|---|
| 左框 | `PutUiWindowFrame(1, 8, 14, 12)`，x 8..120、y 64..160 |
| 左栏图标 | 5 列 x 4 行，笔直居中于左框内区：起点 (24, 80)，步进 16px（80x64 px），OBJ slot 8..27；滚动条 x=104、y=80、8 段 |
| 头像 | `StartFace(0, fid, 0x40, -4, FACE_DISP_KIND(FACE_96x80_FLIPPED))`，x 16..112、y -4..76 |
| 右框 | `PutUiWindowFrame(15, 4, 15, 16)`，x 120..240、y 32..160 |
| 列表行 | 图标与名字同在 **BG2**：VOFS = `(scroll_y - 0x28)`，map 行 0 → 屏幕 `y = 40`；16 行环形（`row & 0xF`）、可见 7 行 + 1 缓冲；图标列 16（x 128），文字列 18（x 144）；win0 裁到 x 128..231、y 40..151 |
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
- **右列表**直接用 `UnitGetLearnedSkillList()`（`struct LearnedSkillList`）：
  按 `learned_mapping` 列出学过的全部技能（含已装备），右栏读它的
  `amt` / `sid[]`，不做差集过滤。
- 装备槽有两个来源、语义完全等效（`docs/develop-notes/learned-skills-design.md`
  §2.3）：`Unit::skills[]` 4 个 + `SkillDynStat::skills[]` 8 个，合计 **12** 个。
  装/卸按 sid 找到它在哪个来源、清掉对应项；「残り n」数的是这 12 个里还空着几个。

---

## 4. 交互

| 键 | 左列表（EQUIPPED） | 右列表（LEARNED） |
|---|---|---|
| 方向键 | 移动光标（5x4 网格） | 移动光标（7x3 网格，越界滚页） |
| 左右 | 切到右列表（保持行号） | 切到左列表（保持行号） |
| A | 卸下该技能（固定技能拒绝，SE 6C） | 切换：已装备（绿字）则卸下（固定技能拒绝，SE 6C）；未装备则装进第一个空槽，12 槽已满则拒绝（SE 6C） |
| B | 退出子屏回人物列表（`PREP_MENU_ACTION_DONE`） | 同左 |
| R | 帮助框：技能描述 | 同左 |
| START | 开始战斗（和现有技能页一致） | 同左 |

- 左列表里 **P 表 / J 表的固定技能不能卸**：左栏图标用一套调暗的 OBJ 调色板
  （`SKILLSCREEN_FIXED_PAL`）标记，A 键只响 SE 6C；只有 `Unit::skills[]` /
  `SkillDynStat::skills[]` 里的能卸。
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
	PROC_CALL(PrepSkillScreen_Init),     /* draws the BG layers, opens the iris */
	PROC_YIELD,
	PROC_CALL(PrepSkillScreen_InitClip), /* runs once the iris is done */
	PROC_REPEAT(PrepSkillScreen_Loop),   /* input only; a child submits sprites */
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
  写技能名、起滚动条 proc 和提交精灵的子 proc，最后 `StartWindowIris(proc, 1)`。
- `PrepSkillScreen_Loop()`：只处理输入（`PrepSkillScreen_HandleInput()` / 帮助框）和
  `B` → `StartWindowIris(proc, -1)` + `Proc_Break()`。
- `PrepSkillScreen_OnEnd()`：`EndFaceById(0)` + 清三层 tilemap。

**精灵刷新子 proc**（2026-12-11 补）：`StartWindowIris()` 用 `SpawnProcLocking()`，
iris 的 20 帧里 `PrepSkillScreen_Loop()` 不会执行；而 sprite（左栏图标、手、「残り」
数字）必须每帧 `PutSprite()`。所以 init 时用
`StartInfinityLoop(PrepSkillScreen_PutSpritesLoop, 0, proc)`（`sys-util/parallel.c` 的
通用 API；第 2 个参数是首次调用前要跳过的帧数，同文件里还有照 FE8U `StartParallelWorker`
做的按回调去重版）起一个**不锁父进程**的子 proc，它每帧
调 `PrepSkillScreen_PutSpritesLoop()` → `PrepSkillScreen_PutSprites()`：左栏图标、两栏
滚动条的几何信息、手、计数。否则进入转场时只看到 BG 层的框/右栏列表和头像，左栏图标要等
wipe 结束才突然冒出来。子 proc 随技能屏 proc 结束一起回收（`Proc_End` 递归释放子进程）。

**VRAM 分配**（本文件自己的 enum，不再引用 `prepscreen.h` 的图标块）：

| 资源 | 地址 | 说明 |
|---|---|---|
| OBJ chr | `0x1C0`（`OBCHR_MANIM_EFFECT`） | 只给左栏图标网格；prep 不跑 banim/manim，无人加载；`savemenu.c` 也借这块 |
| OBJ pal | `0x0A` | prep 期间未使用（地图上归天气，天气和 prep 不同屏） |

> 2D OBJ 映射下行宽 0x20 tile，所以图标 n 落在 `0x1C0+2n` 和 `0x1E0+2n`；`0x1E0`
> 是 face slot 2 的起点，而 prep **只用 face slot 0**（`OBCHR_FACE_DEFAULT0`，0x2F0）。
> 以后 prep 若要第二张脸，先给图标换块。

---

## 6. 待办 / 风险

1. **学习池数据源**（UI 已接）：右栏直接读 `UnitGetLearnedSkillList()`；位图与对应表
   在 `SkillDynStat.learned_skills_*` + `gameinfo/skillsys/skill-learn-table.c`，详见
   `docs/develop-notes/learned-skills-design.md`。数据内容本身还等技能分配表定稿
   （common 表目前为空，只有 Roy 有个人表）。
2. **动态槽 12 个**（已按 `learned-skills-design.md` §2.3 落）：`Unit::skills[4]` +
   `SkillDynStat::skills[8]`，语义等效、都可装可卸；`Unit.skills[]` 仍是 4 个，扩它
   要动单位打包格式和旧档，暂时不动。
3. **帮助框的 VRAM 冲突（已解决，2026-12-11）**：默认帮助框在
   `OBCHR_HELPBOX_180`，但 `LoadHelpBoxGfx()` 会给三个 sprite text 字体区各留
   `0x40` tile，字形实际排到 `0x180..0x23F` —— 正好压住左栏图标的
   `0x1C0..0x22F`。所以子屏改用 `LoadHelpBoxGfx(OBJ_VRAM0 + 0x100 * CHR_SIZE, -1)`，
   把帮助框挪到 `0x100..0x1BF`（`SKILLSCREEN_HELPBOX_CHR`，地图 sprite 区，prep 期间不画），
   左栏图标就不再被覆盖；
   退出时 prep 菜单的 `LoadHelpBoxGfx(NULL, BGPAL_PREPMENU_E)` 会把它装回 `0x180`。
   `PREP_MENU_PAGE_SKILL` 的预览网格仍用 `0x180`，菜单里开关帮助框还是要
   `PrepSkill_DrawLeftPanel()` 恢复。
4. **手光标**（已做）：子屏自己 `PutUiHand()`，按 `cursor_col` 在左网格/右列表之间切换，
   不复用 `ProcPrepUpperDisp` 的手。
5. **`PrepMenu_InitScreenExt()` 会重置 `gPrepMenuItemCnt`**：已按物品屏的路径处理 ——
   `AtMenu_OnSubmenuEnd` 的 SKILL 分支调 `PrepMenu_InitScreenExt()`，里面会
   `ResetPrepMenuItem()` + `InitPrepScreenMainMenu(proc)`，页面（`page_cursor`）不变。
6. **A 键装备/卸下已落地**（§8 的 P1/P2，右栏后来改成切换）：右栏按 A 时已装备
   项卸下、未装备项装进 12 个通用槽的第一个空槽，左栏按 A 卸下，满槽拒绝。SKILL2
   按需求保持占位（`PrepScreenMenu_OnSkillSlot2()` 只响 SE），**预留以后做别的功能**，
   不与技能槽绑定——所以没有「槽号传递」这回事；12 个槽语义等效，子屏编辑的就是全部槽。
   标题条 `SKILL EDIT` 已按需求取消。
7. **`DecodeMsg()` 共享一个 buffer**（`sMsgString`，带 `sActiveMsg` 缓存）：
   帮助框的打字机 proc 在 `HelpBoxPrint_StartText()` 里保存返回的**指针**，一直用到
   打印结束。任何每帧调用 `DecodeMsg()` 的代码都会把那个指针的内容冲掉——「残り」标签
   曾经每帧重解码，导致所有技能帮助框都显示「残り」。现在标签只在 init 解码一次，
   每帧只 `PutNumber()` 更新数字。以后在技能屏加动态 MSG 文本时注意同样的坑。

### 6.1 剩余工作（2026-12-11 现状）

子屏本身已经完整：布局、双栏滚动、光标、R 帮助框、「残り n」、A 装备/卸下、光标
clamp 都在。下面这些还挂着，按性质分开：

| 项 | 性质 | 说明 |
|---|---|---|
| testmenu 自检 case | 测试，跑之前要授权（`AGENTS.md` §4） | 装备/卸下往返、满槽拒绝、固定技能拒绝、「残り n」；断言写进 `gTestMenuProbe`，写法见 `tools/emu/SKILL.md` §2.4 |
| 技能分配数据 | 设计层，不是代码 | `gPidLearnCommonSkillList` 仍为空，只有 Roy 有个人表；等 `docs/game-design/技能分配.md` 定稿后再填，填完右栏内容才会变多 |
| 习得调用点 | 另一个系统 | `learned-skills-design.md` §5：升级、武器等级、道具、对话/事件里调 `UnitLearnSkill()`；目前只有 `TestChapter_GiveRoySkills()` 会调 |
| SKILL2 功能 | 以后 | 预留做别的功能，不与技能槽绑定 |
| 标题条 `SKILL EDIT` | 已取消 | 按需求不做 |

装备/卸下这条线（§8 的 P0–P4）已经收尾，P5 定稿为「满槽拒绝」、P6 取消（没有固定
槽位可传）。

---

## 7. 滑窗方案（2026-12-11）

左栏放技能图标网格、右栏放「图标 + 名字」的行列表，两栏都要能上下滚。下面是
按当前代码和硬件限制定下来的方案。

### 7.1 先看约束：只有 BG2 一层是空的

| 层 | 技能子屏期间的状态 |
|---|---|
| BG0 | 文字：技能名、标题、底部描述；`PutUiWindowFrame()` 还会把框内位置的 BG0 tile 清 0 |
| BG1 | 窗口框边框（左右两个框都在这一层） |
| BG2 | 空（`TmFill(gBg2Tm, 0)`），整个屏幕没人用 |
| BG3 | **被 prep 的独白背景占着**，见下 |

`AtMenu_StartSubmenu()` 的 `PREP_SUB_ACTION_SKILL` 分支**没有**
`Proc_End(proc->procbg)`——和 `ARMORY` / `SAVEMENU` / `STATSCREEN` 那几条不一样，
`ProcScr_PrepBgScrolling` 在子屏期间仍然活着，每 3 帧改一次 `REG_BG3VOFS`，
每滚 8 像素重铺一行 `gBg3Tm`。所以：

- 子屏**不能**拿 BG3 当第二个滚动层，除非在 SKILL 分支补 `Proc_End(procbg)`，
  并且让 `PrepMenu_InitScreenExt()` 退出时重启它（现在只有 `PrepMenu_InitScreen()`
  会 `StartPrepBgScrolling()`，走 SKILL 返回路径会永久停掉独白背景）。
- 也就是说，可自由支配的**像素级可平移层只有 BG2**。

一个 BG 只有一个 offset，左右两栏滚动量不同，共用 BG2 做不到。于是分工是：

| 栏 | 层 | 滚动方式 |
|---|---|---|
| 右：图标 + 名字 | **BG2** tilemap | 像素级（4px/帧），和物品屏同一套 |
| 左：图标网格 | **OBJ** | 整行吸附（一次 20px），不做补间 |

> FE8U cskillsys 的 `PrepSkill2` 用的是相反的分工（左 BG / 右 OBJ），原因和
> 本次取舍的对照见 §7.7。

### 7.2 右栏：BG2 行窗口

几何沿用现在的右框（`PutUiWindowFrame(15, 4, 15, 16)`）：x 120..239、y 32..159，
框内可视区 x 128..231、y 40..151，**7 行**，行高 16px。

> 2026-12-11：已全部实现。图标和名字同在 BG2（`PutIcon()` 写 `gBg2Tm`），
> VOFS = `(scroll_y - 0x28)`，16 行环形 tilemap（`PutListRow()` 用 `row & 0xF`），
> 可见 7 行 + 1 行缓冲；`SetWin0Box(128, 40, 232, 152)` 把 BG2 裁在右框里；
> 光标 0..5，到边界时 `ProcScr_PrepSkillScroll` 以 4px/帧滚一格。

```
tile 15  16 17  18 ........................ 29
     +--------------------------------------+
 4   |                                      |
 5   | [  ] SKILL NAME                      |  <- first row, y = 40 (0x28)
 6   |                                      |
 7   | [  ] SKILL NAME                      |
 ... |                                      |
19   +--------------------------------------+
```

要点：

1. **图标从 OBJ 改成 BG tile**。`PutIcon(gBg2Tm + TM_OFFSET(16, (row*2) & 0x1F),
   SKILL_ICON(sid), OAM2_PAL(BGPAL_PREPMENU_ICON))`，写法和物品屏的
   `PrepAllItems_PutList()` 完全一样（技能图标本来就通过 `GetIconGfx()` 取，
   `icon.c` 的 `ICON_SHEET_SKILL0..3` 已经支持）。
2. **名字用同一层的 `Text` 句柄**，`PutText(&texts[row & 7], gBg2Tm +
   TM_OFFSET(18, (row*2) & 0x1F))`。句柄从 7 个加到 8 个（`row & 7` 折回）。
3. **16 行环形 tilemap**，行号 `& 0xF` / `& 0x1F` 折回，和物品屏一致；窗口画 8 行
   （7 可见 + 1 缓冲）。
4. **offset** `SetBgOffset(BG_2, 0, (scroll_y - 0x28) & 0xFF)`——右框顶是
   `y = 40 = 0x28`，和物品屏的窗口顶一致，可以直接照抄。
5. **win0 裁到右框**：
   ```c
   SetWinEnable(1, 0, 0);
   SetWin0Box(128, 40, 232, 152);
   SetWin0Layers(1, 1, 1, 1, 1);
   SetWOutLayers(1, 1, 0, 1, 1);   /* 窗外关 BG2，OBJ 保持 */
   ```
   这样图标/名字滚到框外的部分被裁掉，头像、手、滚动条这些 OBJ 不受影响。
   **win1 不要碰**——它归 `StartWindowIris()`。
6. **滚动触发**和物品屏一样：光标到 `row == 1` 才向上滚、`row == 5` 才向下滚，
   滚动前先 `PutListRow(row ± 7)` 预画新行，再回收不用的图标（§7.5）。
7. **滚动条**：现有 `StartMenuScrollBar()` + `SetPrepMenuScrollBarBaseInfo(proc,
   0xE0, 0x30, 0xC, scroll_y, list->amt, 7)` 原样保留，`total` 用
   `list->amt`（最多 31，`struct SkillList.sid[31]`）。

### 7.3 左栏：OBJ 图标网格 + 整行吸附

左框 `PutUiWindowFrame(1, 8, 14, 12)`：x 8..119、y 64..159，框内可视区
x 16..111、y 72..151（96 x 80 像素）。

默认 **5 列 x 4 行 = 20 格**，格 16x16、步进 16px（无间距），网格 80x64 px。
左框内区是 x 16..112、y 72..152，所以居中后起点是 **(24, 80)**，网格占
x 24..104、y 80..144；滚动条取右侧 8 px 条带（x 104..111），和图标右边缘紧邻。

```
x=24                            x=104
 +--------------------------------------------+
 |[][][][][]                                  |  y=80
 |[][][][][]                                  |  y=96
 |[][][][][]                                  |  y=112
 |[][][][][]                                  |  y=128
 +--------------------------------------------+
```

为什么左侧不跟右栏一样用 BG：

- 左框里只有图标、没有文字，**不需要**「图标和文字同层同步」这个理由；
- 图标用 OBJ 时滚动就是改 `PutSprite()` 的 y，不需要 tilemap 环形缓冲；
- 但 **OBJ 无法被窗口裁剪**。用 win0 裁左框会把窗外所有 OBJ 一起关掉，头像
  （y -4..76，大部分在左框上方）和滚动条（x 224）都会被裁掉；所以左侧只能在
  软件里裁剪，而软件裁剪只能整格——半截图标会压在框线上。

因此左栏的滚动做成**整行吸附**：一次滚动就是 `first_row += 1` / `-= 1`，位移
16px，没有中间帧。图标表本身是离散的格子，整格跳的观感是可接受的（原版 FE 的
图标网格翻页也是整格）。如果以后一定要求像素级，唯一干净的做法是先在 SKILL
分支腾出 BG3（见 §7.1），让左栏也变成一个 BG 行窗口，那时两栏就是同一套代码。

绘制要点：

1. 每帧按 `(row - first_row)` 计算 y，只提交落在 `[80, 144)` 里的格子：
   ```c
   y = 80 + (row - first_row) * 16;
   if (y >= 80 && y + 16 <= 144)
       PutSprite(0xD, 24 + col * 16, y, Sprite_SkillIcon, oam2);
   ```
   整格滚动时这个条件恒成立；留 `y >= 80` 的下界判断是为了防止以后补间时
   溢到框上。
2. **OBJ chr 分配**：20 个图标 x 4 tile = 80 tile。沿用 `SKILLSCREEN_OBJ_CHR`
   （0x1C0）。2D 映射下每个 16x16 图标占 2x2 tile：上半在 `base + 2k`，下半自动
   落在下一 2D 行的同一列（`+0x400` 字节）。所以 **16 个图标正好占两行**
   （0x1C0 / 0x1E0），第 17 个要跳到 `0x1C0 + 0x40`（0x200 / 0x220）。块内序号
   `i` 的 tile 是 `0x1C0 + (i / 16) * 0x40 + (i % 16) * 2`，和网格的行列无关；
   20 个图标占 `0x1C0..0x22F`（slot 0..19）。其中 0x200..0x23F 是
   `OBCHR_MANIM_LEVELUP_STATGAIN`（prep 不跑 banim，子屏期间没人加载），
   0x1E0 是 `OBCHR_FACE_DEFAULT2`（prep 只用 face slot 0 = 0x2F0）。这两处
   借用要在文件头注释里写明。
3. 图标 VRAM **只重拷变了的行**：`Copy2dChr(GetIconGfx(SKILL_ICON(sid)), dst,
   2, 2)` 是 `RegisterDataMove()` 队列，整块重拷 20 个会增加 VBlank 负担；
   滚一行就只拷新进入的那一行（5 个图标）。

### 7.4 两栏的状态

实际字段（2026-12-11 落地）：

```c
struct ProcPrepSkillProc {
	/* 00 */ PROC_HEADER_EXT(struct PrepMenuProc);
	/* 2C */ struct Unit *unit;
	/* 30 */ ProcPtr proc_menuscroll;       /* 右栏滚动条 */
	/* 34 */ u16 scroll_y;                  /* 右栏像素偏移，16/行 */
	/* 38 */ ProcPtr proc_menuscroll_left;   /* 左栏滚动条 */
	/* 3C */ u8 cursor_row;                 /* 右栏行光标 0..6 */
	/* 3D */ u8 scroll_state;               /* 空闲 / 等滚动子 proc */
	/* 3E */ u8 cursor_col;                 /* 0 = 左网格，1 = 右列表 */
	/* 3F */ u8 left_cursor;                /* 左网格绝对序号 */
	/* 40 */ u8 left_first_row;             /* 左网格首行 */
};
```

- 左栏光标存**绝对序号** `left_cursor`，显示位置由 `left_cursor / 5` 与
  `left_cursor % 5` 推出；这样最后一行不齐（`amt` 不是 5 的倍数）也不用特判。
- 左右切列时两边的光标/滚动位置各自保留（右栏回 `cursor_row + scroll_y/16`）。
- 左栏没有像素补间：光标行移出 4 行窗口时 `left_first_row` 直接 ±1，
  `PrepSkillScreen_SnapLeftScroll()` 顺带把新的 4 x 5 窗口重拷进 OBJ slot
  （slot 是窗口相对位置，不是绝对序号）。
- 左栏条目 ≤ 20 时 `left_first_row` 永远是 0，滑窗不触发；现在实际内容是
  §4 的「已装备技能」，最多 4~6 个。以后换成 `GetPrepEquipSkillList()` 只是
  `amt` 变大，逻辑不变。

### 7.5 与物品屏的复用

右栏的滚动和物品屏是同一套，但 `ProcScr_PrepListScroll` 直接绑定
`struct PrepSubItemProc`（`main->scroll_y`），技能屏的 proc 布局不同，不能直接
`SpawnProc`。两条路：

1. **先各写一份**（推荐）：技能屏自己写 `ProcScr_PrepSkillScroll`，结构照抄
   `prep_scroll.c` 的 30 行——`scroll_y += step`、写 offset、`% 16 == 0` 时清行、
   `Proc_Break`。第二处出现同样需求时再抽公共组件。
2. **抽通用组件**：把 `prep_scroll.c` 的滚动 proc 参数化成
   `PrepListScroll_Start(parent, u16 *scroll_y, int bg, u8 top, u8 rows,
   void (*erase_row)(int))`。会动到物品屏的现有代码，收益在第二个使用者出现
   之后才成立。

图标回收必须一起搬过来，否则右栏滚几屏后 `icon.c` 的 32 个图标槽会耗尽：

- 预画新行时 `PrepSubItem_InsertIcon()` 登记；
- 用「单位侧 0 + 当前选中项 + `scroll_y/16 - 1 .. +7`」重建保留集，多余的
  `ClearIcon()`；
- 物品屏的 `PrepSubItem_ClearUnusedIcons()` 是按 `PrepSubItemProc` 写的，技能
  屏要一个只认 `(scroll_y, amt, sid[])` 的版本，或者把保留集算法抽出来共用。
- `gPrepSubMenuIcons[]` 这个全局数组可以共用（物品屏离开时 `PrepSubItem_ResetIcon()`
  清空），技能屏 Init 里调 `ClearIcons()` + 全部置 `PREP_ICON_SLOT_EMPTY`。

### 7.6 实现时容易踩的点

1. **`SKILL_ICON(sid)` 靠加法进位覆盖整个 `0x000..0x3FF`**，不是只支持低 8 位。
   宏是 `(ICON_SHEET_SKILL0 << 8) + sid`：把 `sid = 0x100 * h + l` 代进去得到
   `0x100 * (5 + h) + l`，低字节的进位会把 sheet 推到 `SKILL0 + h`，
   `ICON_INDEX()` 取到的低字节正好是 sheet 内索引。所以 `0x100` 是 sheet 6
   index 0、`0x3FF` 是 sheet 8 index 0xFF，和 `gpSkillInfo[0x000..0x3FF]` 一一对应。
   读这段代码时不要按「`+` 只在低 8 位有效」去理解它，会误判成 bug。
   注意 `sid >= 0x400` 没有定义：sheet 9..15 的 getter 是 NULL（`GetIconGfx()`
   会调用空指针），sheet 16 以上才返回 NULL，所以数据层必须保证 `sid` 落在
   `MAX_SKILL_NUM` 以内。
2. **图标池是全局的**：`GetIconChr()` 的 32 槽从 `BGCHR_ICON_END` 往下分，
   prep 菜单、物品屏和技能屏右栏共用。技能屏退出时 `ClearIcons()`（已经加在
   `PrepSkillScreen_OnEnd()`），否则回到 prep 菜单后图标槽还是被子屏占着，
   菜单再画图标会分配失败（`GetIconNewSlot()` 返回 0）。
3. **BG2 与 win0 的相互作用**：win0 一旦打开，窗外 BG2 就不可见；退出子屏要
   `SetWinEnable(0, 0, 0)` 恢复，否则 prep 菜单的 BG2 也被裁掉（菜单用 win0 裁
   列表时才需要，不能留）。
4. **`scroll_y` 是 u16、行号是 `scroll_y / 16`**：滚动动画期间主循环停在
   `PROC_WHILE_EXISTS(ProcScr_PrepSkillScroll)` 上，别在动画中读行号（和物品屏
   同一个坑）。
5. **技能名长度**：`InitText(..., 12)` 只够 12 tile，长技能名会被截断；右框
   tile 18..28 有 11 tile 可用，名字超过 11 tile 时要决定是加宽还是留空。
6. **`sSkillTexts` 的句柄数**：环形窗口要 8 个（`row & 7`），现在只有 7 个
   （`SKILLSCREEN_ROW_COUNT`），加 1 个就够，不要按 16 行开 16 个。
7. **左栏 OBJ 与帮助框**：帮助框在 OBJ 14（主菜单）或 OBJ 5（物品屏），技能屏
   后续要开帮助框时，图标 OBJ chr 块（0x1C0）与 `OBCHR_HELPBOX_180` 不冲突，
   但 OBJ 数量要算上 20 个图标 + 1 张脸 + 手 + 滚条 + 帮助框，仍远低于 128。

### 7.7 参考实现：fe8u-cskillsys-kernel 的 `PrepSkill2`

`~/fe8u-cskillsys-kernel/Kernel/Wizardry/Core/SkillSys/PrepSkill/` 是 FE8U 的
cskillsys 内核，有一版成熟的「技能装备子屏」。它**不是**左右都拿 OBJ 做平滑
滑动，真实分工是：

| | kernel 的做法 | 滚动 |
|---|---|---|
| 左栏（已装备） | **BG2 tilemap**：`PrepSkill2_DrawLeftSkillIcon()` 用 `DrawIcon(TILEMAP_LOCATED(gBG2TilemapBuffer, 2 + x*2, 6 + y*2), ...)`，5 列 x 3 行 | **不滚**：`hand_y` 只在自己 3 行内走，`left_line` 恒 0 |
| 右栏（可装备池） | **OBJ sprite**：`ReloadPrepSkill2IconGfx()` 把可见格子 `Copy2dChr` 到 `VOBJ_SKILL_ICONS`，`PutPrepSkill2IconSprits()` 每帧 `PutSprite`，7 列 x 4 行 | **整行跳**：`right_line++` + `RegisterPrepSkillObjReload()` 重载 28 个图标，没有像素补间 |
| 右栏文字 | 没有技能名，只有 `PutPrepSkill2Suffix()` 的 8x16「可移除 / 固定」标记 | — |

它这么分的原因，正好是 §7.1 的两条约束：

1. **一个 BG 只有一个 offset**。左栏在 BG2 上，右栏若也用 BG2，右栏一滚左栏
   就跟着动。把会滚的那一栏挪到 OBJ，两栏才互不干扰。
2. **右栏没有文字**，图标不必和名字同步，也就不需要 `win0` 裁剪——整行跳、
   格子固定，永远不会出现半截图标越界。

和我们的需求正好相反：

- 我们的右栏是「图标 + 名字」，名字必须在 BG 上，图标也只有同层才能共享
  `SetBgOffset()`；再加上要 4px/帧的连续滑动和 `win0` 裁剪，**右栏只能走 BG2**。
- 我们的左栏是纯图标网格、条目少（`GetSkillList()` 实际 4~6 个），BG2 的
  offset 又被右栏占了、BG3 被独白背景占着，所以**左栏只能走 OBJ**（整行跳）。

值得借的两点：

1. **整行重载**：kernel 滚动时只重拷可见格子（28 个 `Copy2dChr` 进 data move
   队列），而不是每帧重拷。左栏整行跳时照做，只拷新进入的那一行。
2. **2D 映射接行**：`ReloadPrepSkill2IconGfx()` 用
   `off < 0x10 ? base + 0x40 * off : base + 0x40 * (off + 0x10)` 把图标排成
   「每 16 个一组」：每个 16x16 图标占 2x2 tile，上半在 `base + 2k`、下半自动
   落到下一 2D 行，所以 16 个图标正好占满两行；第二组整体往后挪 0x400 字节
   （一个 2D 行），把第一组图标的下半行让出来。我们的 0x1C0 块用同一套公式
   （见 §7.3 第 2 条）。

**结论**：本方案保持「右栏 BG2 + 左栏 OBJ」，不照搬 kernel 的「左 BG / 右 OBJ」——
那是被「右栏没有文字 + 右栏要滚」逼出来的另一种取舍，需求一变结论就反过来。

---

## 8. A 键装备 / 卸下的分阶段计划（2026-12-11）

控制流程比"加一个按键分支"复杂：左栏 `GetSkillList()` 是 P/J 固定技能和 12 个装备槽的
**并集**（`setup_skill_list()` 里 P→J→`Unit::skills[]`→`SkillDynStat::skills[]` 的顺序去重），
右栏是 `UnitGetLearnedSkillList()` 的学习池，装/卸一次要同时改两个缓存、两栏内容和
「残り n」。所以拆成下面几个批次，每批单独编译、单独提交，行为只前进一小步，出问题
能直接定位到哪一批。

### 8.1 先看清数据通路

底层的槽操作**不要写在 prep 里**：`src/Core/SkillSys/EquipSkill.c` 提供
`CanUnitEquipSkill()` / `CanUnitUnequipSkill()` / `UnitEquipSkill()` /
`UnitUnequipSkill()` / `CountEquippedSkills()` / `CountFreeSkillSlots()` /
`IsUnitSkillFixed()`（声明在 `include/hacks/skill-equip.h`），prep 只调这些，
不直接碰 `Unit::skills[]` / `SkillDynStat::skills[]`。

| 操作 | 改什么 | 之后必须做什么 |
|---|---|---|
| 装备 | 往 12 个槽里第一个空位写 sid：先 `Unit::skills[4]`，再 `SkillDynStat::skills[8]` | `ResetSkillList()`（`SkillList` 签名不含装备状态）+ `ResetLearnedSkillList()`（`equipped_mapping` 滞后） |
| 卸下 | 按 sid 扫 12 个槽，清掉命中的那项 | 同上 |
| 两者都**不要** | 调 `UnitForgetSkill()`——那会清学习位，把技能从学习池里也删掉 | — |

装/卸之后要重画的东西：左栏图标（`PrepSkillScreen_LoadLeftIcons()` + 每帧 `PutLeftIconSprites()`）、
左栏滚动/光标 clamp、右栏绿字（`PutListRow()` 重画）、「残り n」（`PutRemain()` 每帧自动）。
「已装备」判定统一走 `LearnedSkillList.equipped_mapping`，它由 `build_equipped_skill_mapping()`
从两个槽数组重建。

固定技能（P/J 表）不在槽里，所以「左栏按 A 卸下」要先判断这个 sid 是不是 P/J 给的：
查 `gpSkillPTable[pid].sid[0/1]` 和 `gpSkillJTable[jid].sid[0/1]`（`struct SkillTable` 每项
两个 sid）。

### 8.2 批次表

| 批次 | 内容 | 单独可验证的点 |
|---|---|---|
| **P0 准备** ✅ | 槽读写与判定收进 `src/Core/SkillSys/EquipSkill.c`（`skill-equip.h`）：`UnitEquipSkill`、`UnitUnequipSkill`、`CanUnitEquipSkill`、`CanUnitUnequipSkill`、`CountEquippedSkills`、`CountFreeSkillSlots`、`IsUnitSkillFixed`。prep 不再直接操作两个槽数组。 | `make all`；画面/行为零变化 |
| **P1 右栏装备（满槽拒绝）** ✅ | 右栏按 A 走 `PrepSkillScreen_EquipCurrent()` → `UnitEquipSkill()`；失败（满槽 / 已在槽里 / 非固定表技能）→ `PlaySe(SONG_6C)`；成功 → `SONG_6A` + `PrepSkillScreen_RefreshAfterSlotChange()`（两个 reset、左栏图标重载、右栏重画）。装备只增不减，光标不需要 clamp（留给 P4 的卸下路径）。**后来「已在槽里」改成卸下，见 §8.5。** | 右栏对应项变绿、`残り` 减一、左栏多一个图标 |
| **P2 左栏卸下（只处理槽）** ✅ | 左栏按 A 走 `PrepSkillScreen_UnequipCurrent()` → `UnitUnequipSkill()`；固定 P/J 技能不在槽里，函数直接拒绝 → `SONG_6C`；成功 → `SONG_6A` + 同样的刷新，另加 `PrepSkillScreen_ClampLeftCursor()`（条目变少后压光标、收回 4 行窗口）。 | 左栏少一个图标、`残り` 加一、右栏变白 |
| **P3 固定技能标记 + 拒绝** ✅ | 左栏图标按 `IsUnitSkillFixed()` 换 `SKILLSCREEN_FIXED_PAL`（调暗的 OBJ 调色板，图标没有文字，所以用「暗色」代替「灰字」）。A 键拒绝已在 P2 生效（`UnitUnequipSkill()` 内部返回 false）。 | 固定技能图标变暗、按 A 只响 |
| **P4 光标/滚动 clamp** ✅ | 左栏：`PrepSkillScreen_ClampLeftCursor()`（P2 已落，卸下后压光标、收回 4 行窗口）。右栏：`PrepSkillScreen_ClampRightScroll()`（防御性，学习池变小/为 0 时压 `scroll_y` 和 `cursor_row`；装/卸不改学习池，现在通常 no-op）。 | 在最后一格反复装/卸不越界；学习池为空时进屏不越界 |
| **P5 满槽拒绝（已定稿）** | 12 个槽全满时右栏 A 只响 `SONG_6C`、不写入、不覆盖；玩家先卸下任意一个已装备项（左栏，或右栏对绿字项再按一次 A，见 §8.5）才能继续装。**不做覆盖逻辑**。 | 满槽时右栏按 A 无变化，卸下一个后能装进去 |
| **P6 取消** | **不把 SKILL1/SKILL2 绑定到固定槽位**：SKILL1 进子屏编辑全部 12 个通用槽（第一个空槽），SKILL2 保持占位、预留以后做别的功能。12 个槽语义等效（`learned-skills-design.md` §2.3），没有槽号要传，所以这一步不需要。 | — |

每批都是"加一个分支 + 一次刷新"，不重写现有循环；P0 纯加函数，可以用
`git diff` 确认没有调用点。

进度（2026-12-11）：P0 ✅（API 在 `EquipSkill.c`）、P1 ✅、P2 ✅、P3 ✅、P4 ✅
（`PrepSkillScreen_InitFixedPal()` 在 init 时把 `gpPal_Icons` 每通道减半写进 OBJ 11），
A 键拒绝已经随 P2 生效（`UnitUnequipSkill()` 内部调 `IsUnitSkillFixed()` 拒绝），
按 A 只响 `SONG_6C`。右栏 A 后来改成「已装备则卸下」的切换，见 §8.5。

### 8.3 每批的收尾

1. `make all`，`arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 必须为空。
2. 行为验证需要模拟器 / 实机，按 `AGENTS.md` §4 **先问过用户**再跑；能写成 testmenu
   同步自检的（装/卸后 12 槽内容、`残り`、`GetSkillList()` 顺序）优先写成 case。
3. 一批一个 commit，提交信息写清楚"这批只做了什么、没做什么"。

### 8.4 坑

1. **两个 reset 都要调**：`ResetSkillList()` 管战斗快照（签名不含装备状态），
   `ResetLearnedSkillList()` 管 `equipped_mapping`（绿字和「已装」判断都读它）。
   漏一个就是"颜色/残り对不上"。
2. **不要走 `UnitForgetSkill()`**：装备/卸下是配置，学习/忘记是知识；混用会把技能
   从学习池里删掉。
3. **`setup_skill_list()` 用的是 `gBuf`** 当去重 buf（`MAX_SKILL_NUM` 字节）。prep 里
   调 `GetSkillList()` 前后别把 `gBuf` 当草稿用。
4. **左栏条目数会变**：`GetSkillList()` 是并集，卸下后 `amt` 减一、装备后加一；
   `left_cursor` / `left_first_row` / 左栏滚动条都要跟着 clamp，否则光标会指到空行。
5. **右栏不受条目数影响**（学习池不变），但绿字会变，所以 `PutListRow()` 要重画。
6. **装备顺序固定**：先 `Unit::skills[]` 再 `SkillDynStat::skills[]`，和
   `try_equip_learned_skill()` 一致，不然同一种操作会出现两种槽位分配。

### 8.5 右栏 A 改成切换（2026-12-11）

原先右栏对已装备项按 A 会走 `UnitEquipSkill()` → `CanUnitEquipSkill()` 发现 sid 已在
12 个槽里 → `SONG_6C`，也就是只提示无效、不做事。现在改为切换：

- 判定读 `LearnedSkillList::equipped_mapping`：它只汇总 12 个槽（`Unit::skills[]` +
  `SkillDynStat::skills[]`），不含 P/J 固定技能，和右栏绿字是同一个位图；
- 命中 → `UnitUnequipSkill()`；否则 → `UnitEquipSkill()`；
- 两个方向成功后都 `SONG_6A` + `PrepSkillScreen_RefreshAfterSlotChange()`；
  失败（固定技能、满槽）仍是 `SONG_6C`。

固定技能不在槽里、也不是绿字，所以按 A 还是走装备分支并被 `CanUnitEquipSkill()`
拒绝——「已激活的固定技能按 A 只响 SE 6C」的行为不变。

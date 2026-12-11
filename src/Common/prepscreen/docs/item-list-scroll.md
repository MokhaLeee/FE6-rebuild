# 物品列表的上下滚动流程

> 状态：一份现状记录，2026-12-11 按当前工作区代码整理。
> 范围：`src/Common/prepscreen/prep_supply.c`（输送队右侧列表）、
> `prep_scroll.c`（滚动/翻页子 proc）、`prep_subitemscreen_disp.c`（列表与图标绘制）、
> 以及它们借用的 `icon/icon.c`、`sys/hardware.c`、`sys/sys.c`、`sys/input.c`、
> `map/bm.c`。
> 不包含：左右翻页的完整流程（§7 只做对比）、交易屏、舍弃屏、地图内输送队的
> 调用方差异。调色板见 `docs/palettes.md`。

---

## 0. 结论摘要

1. **图标不是 OAM，是 BG2 tilemap 里的 tile 引用**。`PutIcon()` 往 `gBg2Tm`
   写 2x2 个 tile 号，真正移动的是 BG2 这一整层的滚动寄存器。所以"图标逐个
   平滑移动"这个说法不成立：整层（图标 + 名字 + 数量）作为一个平面一起平移，
   天然不会错位，也不占 OAM 槽。

2. **两个 proc 分工**：`PrepSubItem_SelLoop2()` 只做输入和"要不要滚"的判断，
   滚动动画由子 proc `ProcScr_PrepListScroll` 独立跑；主 proc 用
   `Proc_Goto(PL_PREP_SUBITEM_WAIT_ANIM)` + `PROC_WHILE_EXISTS` 停住，
   所以动画期间不会有第二处代码改 `scroll_y`。

3. **每帧只加 4 像素**：`scroll_y += step`（`step = ±4`，按住 L 时 `±8`），
   然后把 `(scroll_y - 0x28) & 0xFF` 写进 BG2 的 VOFS。4 是 16 的约数，
   4 帧走完一行；16 像素一行正好是一次 tilemap 行，所以每行走满才回收 1 行。

4. **16 行环形 tilemap**：逻辑行号用 `& 0xF` / `& 0x1F` 折回 256x256 的 map，
   窗口里同时画 8 行（7 行可见 + 1 行缓冲）。滚出视野的那一行在"跨行那一帧"
   被 `TmFillRect` 清掉，供 16 行之后再次复用。

5. **光标钉住不动**：光标画在 BG1（`PutUiEntryHover()` 写 `gBg1Tm`），
   BG1 的 offset 恒为 0；列表在 BG2 上滑动。滚动时 `cursor_row` 不变、屏幕位置
   不变，只是它下面那一行内容换了 —— 这就是"边界处按住方向键，光标不动、列表
   滚一格"的手感来源。

6. **图标槽池必须回收**：`icon.c` 只有 `MAX_SIMULTANEOUS_ICONS = 32` 个图标槽，
   `GetIconChr()` 首次遇到某图标时分配 4 个 BG tile。滚动一次最多带进 1 个新图标，
   同时有 1 个旧图标离开视野；不回收的话连续滚几屏池子就耗尽、图标变空白。
   所以每次滚动前都 `PrepAllItems_PutListRow()` 预画新行 + `PrepSubItem_ClearUnusedIcons()`
   释放旧图标。

7. **`step` 必须整除 16**：子 proc 的结束条件是 `scroll_y % 16 == 0`。写成 6 之类的
   步长，这个条件永远不成立，主 proc 会永远卡在 `PL_PREP_SUBITEM_WAIT_ANIM`。

8. **上下滚是"滑动 + 行回收"，左右翻是"飞出—换页—飞入"**：两者都在
   `prep_scroll.c`，但翻转还要在 `PREP_FLIP_SWAP` 里整表 `TmFill` + `PutList`，
   所以连续感不如上下滑。这是两种交互各自的选择，不是实现退化。

---

## 1. 屏幕与坐标系

### 1.1 三个 BG 的分工

| BG | 内容 | offset | 谁在动 |
|---|---|---|---|
| BG0 | 左面板的物品名/剩余次数、物品描述框文字；`PutUiWindowFrame()` 会把对应位置的 BG0 tile 清 0，让 BG1 的边框露出来 | `(0, 0)` | 不随列表滚动 |
| BG1 | 窗口框（`PutUiWindowFrame()` 写 `gBg1Tm`）、光标横条（`PutUiEntryHover`）、标题底图 | `(0, 0)` | 滚动时不动 |
| BG2 | **右侧列表**：图标 + 物品名 + 使用次数；动作菜单的 あずける/うけとる/すてる 文字也在这里（`gBg2Tm + TM_OFFSET(0x15, ...)`） | `(scroll_x, scroll_y - 0x28)` | 上下滚/左右翻都改它 |
| BG3 | 滚动独白背景（`prep_bgscroll.c`） | 自己维护 | 与列表无关 |
| OBJ | 手、物品名框、种类光标、滚动条 | - | 不属于列表内容 |
| OBJ 条 | `MenuScrollBar` 的滚动条 | - | 用像素级 `scroll_y` 算位置 |

BG2 的优先级 `gDispIo.bg2_ct.priority = 0`，和 BG0 同级；BG1=1、BG3=2。

### 1.2 可视窗口

`PrepSupply_DrawItemHand()`（`prep_supply.c`）把 BG2 裁进一个窗口：

```c
SetWinEnable(1, 0, 0);
SetWin0Box(0x80, 0x28, 0xE0, 0x98);   /* x 128..223, y 40..151 */
SetWin0Layers(1, 1, 1, 1, 1);          /* 窗口内所有层可见 */
SetWOutLayers(1, 1, 0, 1, 1);          /* 窗口外 BG2 关掉 */
```

窗口高 `0x98 - 0x28 = 0x70 = 112` 像素 = **7 行**（每行 16 像素）。
`PrepAllItems_PutList()` 实际画 `off .. off+7` 共 **8 行**：第 8 行在窗口下沿
之外，是滚入用的缓冲。

### 1.3 行 ↔ 像素换算

- `scroll_y` 的单位是**像素**，一行 16 像素：`row = scroll_y / 16`。
- 列表第 n 行（n 是逻辑行号，`scroll_y/16` 起算）在屏幕上的 y：
  `0x28 + n*16 - scroll_y`。`scroll_y = 0` 时首行正好贴窗口顶 0x28。
- 所以 BG2 的垂直 offset 是 `(scroll_y - 0x28) & 0xFF`：
  map 的像素 0 要显示在屏幕 y=40 处，需要 `y_screen = y_map - OFFSET` ⇒
  `OFFSET = -0x28`。
- `& 0xFF` 是因为 BG2 是 `BG_SIZE_256x256`，VOFS 只有 8 位有效；超过 256
  的回绕由 §1.4 的环形 map 接住。
- 初始化时直接写 `SetBgOffset(BG_2, 0, 0xD8)`（`PrepSubItem_StartSupplyScreen()`，`prep_supply.c`），
  `0xD8 = (0 - 0x28) & 0xFF`，和上面的公式一致。

`/16` 和 `%16` 都是 2 的幂，编译器出 `lsr` / `and`，不会触发 `__aeabi_uidiv`
（见 `AGENTS.md` §0）。

### 1.4 环形 tilemap

BG2 的 map 是 256x256 像素 = 32x32 tile。列表占右侧第 `x = 14..29` 列
（`x*14`，`x = 1`），行方向用 16 个逻辑行循环覆盖 32 个 tile 行：

| 逻辑行 | 写入的 tile 行 | 代码 |
|---|---|---|
| `i` | `(i * 2) & 0x1F` | `PrepAllItems_PutList()` |
| `y` | `(y & 0xF) * 2` | `PrepAllItems_PutListRow()` |

两种写法等价（`y & 0xF` 后乘 2 等于 `(y*2) & 0x1F`）。所以逻辑行 `n` 和 `n+16`
落在同一个物理行上，只有 16 行的距离才不会互相覆盖 —— 而滚动缓冲只有 8 行，
安全。

名字用 8 个 `Text` 槽轮流：`texts[i & 0x7]`。

```
screen y=0x28  ┌──────────────────────────────┐
               │ row 0  (scroll_y/16 + 0)     │  cursor can reach
               │ row 1                        │  cursor can reach; UP scrolls from here
               │ row 2                        │
               │ row 3                        │
               │ row 4                        │
               │ row 5                        │  cursor can reach; DOWN scrolls from here
               │ row 6                        │  preview row only; the cursor never lands here
screen y=0x98  └──────────────────────────────┘
               │ row 7  (buffer, off-window)  │
               └──────────────────────────────┘
```

---

## 2. 触发：`PrepItem_HandleScrollState()`

滚动逻辑在 `PrepItem_HandleScrollState()`（`prep_supply.c`）里，只有 `cursor_column == 1`
（右侧列表）且 `scroll_state` 是 `PREP_ITEM_SCROLL_IDLE` 的分支会处理：

```c
if (proc->cursor_column == 1) {
    if (gKeySt->held & KEY_BUTTON_L)
        proc->scroll_speed = 2;
    else
        proc->scroll_speed = 1;

    if ((gKeySt->repeated & KEY_DPAD_UP)
     || ((gKeySt->pressed2 & KEY_DPAD_UP) && proc->scroll_speed == 2)) {
        if (proc->cursor_row == 1 && proc->scroll_y != 0) {
            PlaySe(SONG_66);
            PrepAllItems_PutListRow(&gPrepTexts1[1][0], 1,
                                    proc->scroll_y / 16 - 1, proc->units[0], 0);
            PrepSubItem_ClearUnusedIcons(proc);
            PrepItem_StartListScroll(proc, -proc->scroll_speed * 4,
                                     PL_PREP_SUBITEM_WAIT_ANIM);
            break;
        }
        ...
    }
    ...
}
```

### 2.1 两个边界条件与一条不变式

- **上边界**：`cursor_row == 1 && scroll_y != 0` 才滚。
- **下边界**：`cursor_row == 5 && scroll_y/16 + 7 < page_rows` 才滚。
- `cursor_row == 0` 时按↑ 直接 `break`（吞掉按键）。

这条看似奇怪的规则背后有一条不变式：**`cursor_row == 0` 只可能出现在
`scroll_y == 0`（已经在最顶端）的时候**。因为从 row 1 再往上时走的是"滚动"分支而不是
"移动光标"分支，光标永远不会在 `scroll_y != 0` 的情况下停在 row 0。于是
"row 0 按↑ 无反应"不会让玩家卡住。

同理光标最大只到 row 5：第 6 行永远只是"下一项预览"，所以下边界是
`cursor_row == 5`。

`cursor_row <= 5` 这个判断在 `if` 里也出现（`PrepItem_HandleScrollState()` 的 ↓ 分支），是为了让
row 6 的越界移动直接被挡住。

### 2.2 三条语句的先后顺序是有意的

1. `PrepAllItems_PutListRow(..., scroll_y/16 ± 1, ...)`：把**即将进入窗口的那一行**
   画进 tilemap（向下滚是 `+7`，向上滚是 `-1`）。这一步会调用 `PutIcon()` 和
   `PrepSubItem_InsertIcon()`，把新图标登记进 `gPrepSubMenuIcons`。
2. `PrepSubItem_ClearUnusedIcons(proc)`：重建"仍然要用"的图标集，把不在集合里的
   `ClearIcon()` 掉、槽位置 `PREP_ICON_SLOT_EMPTY`。
3. `PrepItem_StartListScroll(proc, step, wait_label)`：spawn 子 proc，并让主 proc
   跳到 `WAIT_ANIM`。

**顺序不能换**：如果先清后画，`ClearUnusedIcons` 的保留集里还没有新行图标，
它会把刚离开视野的图标清掉没问题，但随后 `PutListRow` 又要重新 `GetIconChr`
分配；虽然结果也对，但会多一次 VRAM 拷贝和槽位抖动。更关键的是保留集本身
（§4.3）是按 `scroll_y` **滚动前**的值算的，它已经覆盖了"滚动后进入视野的 9 行"，
所以先画再清能保证新图标一定在集合里。

### 2.3 为什么动画放子 proc

- 主 proc 跳到 `PL_PREP_SUBITEM_WAIT_ANIM`（`ProcScr_PrepSubItemScreen`，`prep_subitemscreen.c`）：

  ```c
  PROC_LABEL(PL_PREP_SUBITEM_WAIT_ANIM),
      PROC_WHILE_EXISTS(ProcScr_PrepListScroll),
      PROC_WHILE_EXISTS(ProcScr_PrepListFlip),
      PROC_GOTO(PL_PREP_SUBITEM_ITEM_HAND),
  ```

  `PrepSubItem_SelLoop2()` 在动画期间**完全不执行**，所以不会和滚动抢
  `scroll_y` / offset，也不会重复消费按键。
- 子 proc 脚本以 `PROC_YIELD` 开头（`ProcScr_PrepListScroll`，`prep_scroll.c`），第一帧只是让出，
  让主 proc 的 `Proc_Goto` 先生效，第二帧才开始动 offset。

### 2.4 L 键加速

`scroll_speed` 每帧按 `held & KEY_BUTTON_L` 取 1 或 2，步长 `4 * speed`。
`pressed2` 分支（`(gKeySt->pressed2 & KEY_DPAD_UP) && scroll_speed == 2`）的作用是
"按住 L 之后**刚按下**方向键时立刻响应一次"，不必等 `repeat_delay = 12` 帧。

反过来，如果先按住方向键再补按 L，`held` 变化会让 `RefreshKeyStFromKeys()`
把 `repeat_clock` 重置成 `repeat_delay`（`RefreshKeyStFromKeys()`，`input.c`），滚动会短暂停顿。
这是按键状态机的现状，不是滚动逻辑的问题。

---

## 3. 动画：`ProcPrepListScroll`

`ProcPrepListScroll` 与 `ProcScr_PrepListScroll`，`prep_scroll.c`。

```c
struct ProcPrepListScroll
{
    PROC_HEADER;
    /* 29 */ i8 step;                    /* scroll_y delta per frame */
    /* 2A */ u8 pad_2A;
    /* 2C */ struct PrepSubItemProc *main_proc;
};

static void PrepListScroll_Loop(struct ProcPrepListScroll *proc)
{
    struct PrepSubItemProc *main = proc->main_proc;

    main->scroll_y += proc->step;

    SetBgOffset(BG_2, main->scroll_x, (main->scroll_y - 0x28) & 0xFF);

    if (main->scroll_y % 16 != 0)
        return;

    if (proc->step > 0) {
        TmFillRect(gBg2Tm + TM_OFFSET(0xF, ((main->scroll_y / 16 - 1) * 2) & 0x1F),
                   0xF, 1, 0);
    } else {
        TmFillRect(gBg2Tm + TM_OFFSET(0xF, ((main->scroll_y / 16 + 7) * 2) & 0x1F),
                   0xF, 1, 0);
    }

    EnableBgSync(BG2_SYNC_BIT);
    Proc_Break(proc);
}
```

### 3.1 每帧做两件事

1. `scroll_y += step`：把逻辑滚动位置推进 4 或 8 像素。
2. `SetBgOffset(BG_2, scroll_x, (scroll_y - 0x28) & 0xFF)`：只写 `gDispIo`
   里的软件镜像，真正进硬件是在 VBlank 的 `SyncDispIo()`（`sys.c`，
   `BG2HOFS/BG2VOFS` 用一个 32 位写一起更新）。

**不动 tilemap**，所以 4 像素一步是逐帧连续的，不存在"先移动再重画"的撕裂。

### 3.2 走满一行才回收

`scroll_y % 16 == 0` 时说明正好走满一行：

- `step > 0`（往下看）：窗口顶行变成 `scroll_y/16`，刚离开的是
  `scroll_y/16 - 1`，清它。
- `step < 0`（往上看）：窗口底行是 `scroll_y/16 + 6`，刚离开的是
  `scroll_y/16 + 7`，清它。

清理只清 `x = 0xF` 起 15 列（`TM_OFFSET(0xF, ...)`），而 `PutListRow` 清的是
`TM_OFFSET(x*14, ...)` 起 16 列（`x = 1` ⇒ 第 14 列起）。第 14 列是列表左边的
留白，本来就没内容，所以少清一列无害。

清完 `EnableBgSync(BG2_SYNC_BIT)` 再 `Proc_Break`。注意这里 `EnableBgSync` 是
必须的：`SyncBgsAndPal()` 只在 `sBgSyncBits` 有对应位时才把 `gBg2Tm` 拷进 VRAM
（`SyncBgsAndPal()`，`hardware.c`）。滚动中间帧不动 tilemap，所以不设同步位是对的。

### 3.3 为什么必须"先在 VBlank 里跑"

`Proc_Run` 跑在 `OnVBlank()` 里（`bm.c`），之后统一
`SyncDispIo()` / `SyncBgsAndPal()`。所以：

- 一帧内 `scroll_y` 只推进一次，offset 只写一次 → 不会一帧内跨两行；
- tilemap 的改动（清行）和 offset 在同一 VBlank 内一起落地 → 不会出现
  "行清了但 offset 还没变"或反过来的一帧闪烁。

### 3.4 步长与节奏

| 状态 | step | 一次滚动 | 一行需要 |
|---|---|---|---|
| 普通 | `±4` | 4 帧 | 4 帧 |
| 按住 L | `±8` | 2 帧 | 2 帧 |

（帧数不含子 proc 启动时那一次 `PROC_YIELD`，见 §6 的 n+1。）

16 / 4 = 4 帧一行，而按键重复间隔 `repeat_interval = 4`
（`InitKeySt()` 里的默认值，`input.c`）。两者同量级，所以按住方向键时接近连续滚动；实际是否有
1 帧空隙取决于 `PROC_YIELD` 与 `repeated` 的相位，未实机确认。

`step` 是 `i8`，`scroll_speed * 4` 最大 8，不会溢出。

---

## 4. 图标生命周期

### 4.1 图标是 BG tile

`PutIcon()`（`icon.c`）往 tilemap 写 4 个 tile 引用：

```c
u16 tile = GetIconChr(icon) + tileref;

tm[0x00] = tile++;
tm[0x01] = tile++;
tm[0x20] = tile++;   /* 下一 tile 行 */
tm[0x21] = tile;
```

`GetIconChr()` 第一次遇到某图标时从 `BGCHR_ICON_END` 往下分配 4 个 tile，
并把图形 `RegisterDataMove()` 到 VRAM（data move 队列，在 VBlank 应用）；
之后再遇到同一个图标直接复用槽位。

### 4.2 32 个图标槽的池子

`icon.c` 里：

```c
#define MAX_SIMULTANEOUS_ICONS 32
static EWRAM_DATA u16 IconReSts[MAX_SIMULTANEOUS_ICONS];

static u16 IconSlot2Chr(int num)
{
    return BGCHR_ICON_END - num * 4;   /* num 从 1 开始 */
}
```

`ClearIcon(icon)` 把槽位标成 `-1`（空闲），但**不清 VRAM 数据**；下一次分配会
覆盖。所以"释放"只是让池子能再分配，视觉上那一行的 tilemap 已经被 `TmFillRect`
清掉了。

prep 物品屏在 `PrepSubItemScreen_Init()` 里 `ClearIcons()` 把 32 个槽全标空闲，
并用 `gPrepSubMenuIcons[20]` 记录"这个屏幕认为自己在用哪些图标"
（`PREP_ICON_SLOT_COUNT` / `PREP_ICON_SLOT_EMPTY`，`prepscreen.h`）。

### 4.3 保留集怎么算

`PrepSubItem_ClearUnusedIcons()`（`prep_subitemscreen_disp.c`）：

1. 单位身上的物品（最多 4 个，左侧面板）；
2. 当前光标项的**种类图标**（`ICON_ITEM_KIND_BASE + GetItemKind(...)`，
   给种类条用）；
3. 列表 `bar_disp .. bar_disp+8` 共 9 行（`bar_disp = scroll_y/16`，
   非 0 时减 1）。

第 3 条是关键：`scroll_y/16 - 1` 到 `scroll_y/16 + 7` 正好覆盖
"向下滚时预画的 `+7` 行"和"向上滚时预画的 `-1` 行"，所以**滚动触发瞬间**调用
它也不会把刚画进来的新图标清掉。

然后遍历 `gPrepSubMenuIcons[20]`，不在保留集里的 `ClearIcon()` 并置空。

注意 `bar_disp != 0` 时才减 1：`scroll_y == 0` 时 `scroll_y/16 - 1` 会是
`0xFFFF`（u16 下溢），所以顶部特殊处理。

### 4.4 为什么每次都要清

一次滚动最多带进 1 个新图标、带出 1 个旧图标。如果只 `PutIcon` 不回收：

- 32 个槽 / 每个新图标 4 个 tile，连续滚 3 屏左右就会把池子填满；
- `GetIconNewSlot()` 返回 0 时 `IconSlot2Chr(0) = BGCHR_ICON_END`，
  `PutIcon` 会写到池子外面，图标显示成别的图块或空白。

所以 `PutListRow` 之后的 `ClearUnusedIcons()` 不是可选优化。

---

## 5. 跟随滚动更新的东西

| 对象 | 什么时候更新 | 代码 |
|---|---|---|
| 滚动条 knob | 每帧，用像素级 `scroll_y` 算 | `PrepSupplyFx_Loop()` 里的 `SetPrepMenuScrollBarBaseInfo(..., scroll_y, page_rows, 7)`（`PrepSupplyFx_Loop()`，`prep_subitemscreen_disp.c`） |
| 物品描述框 | **滚动结束后**才更新 | 主循环回到 `SelLoop2` 第一帧，`PrepItem_RefreshHelp()` 比较 `prev_sel != scroll_y/16 + cursor_row` 后 `PrepItem_PutItemDesc()`（`PrepItem_RefreshHelp()`，`prep_supply.c`） |
| 帮助框 | 同上 | `PrepItem_RefreshListHelp()`（`prep_subitemscreen_disp.c`） |
| 单位面板 | 不随滚动更新 | 只在换 item / 换人时重画 |
| 光标 | 不更新 | `cursor_row` 不变，BG1 不动 |

滚动期间描述框显示的是**滚动前**那一项，滚完立刻切到新项。这是原版行为：
动画只有 4 帧，延迟不可感知。

`PrepSubItem_SelLoop2()` 末尾还有一行无条件维护 offset
（`PrepSubItem_SelLoop2()` 末尾，`prep_supply.c`），保证非滚动帧离开子 proc 后 offset 仍然正确：

```c
SetBgOffset(BG_2, proc->scroll_x, (proc->scroll_y - 0x28) & 0xFF);
```

滚动条用 `current_segment = scroll_y`（像素），`MenuScroll_Loop()` 里
`(current_segment >> 4)` 才是行号，`unit * cur >> 20` 把像素位置线性映射到
12 段 x 8 像素的槽位里。所以滚动条也是逐像素滑，不是整格跳
（`MenuScroll_Loop()`，`prep_menuscrollbar.c`）。

---

## 6. 一次"按↓滚一行"的帧序

以 `scroll_y` 是 16 的倍数、光标在 row 5、`page_rows` 还够为例：

| 帧 | 谁 | 动作 |
|---|---|---|
| n | `PrepSubItem_SelLoop2` | 读到 `repeated & KEY_DPAD_DOWN`；`cursor_row == 5` 且 `scroll_y/16 + 7 < page_rows` |
| n | 同上 | `PutListRow(off + 7)`：画下一行、`InsertIcon` |
| n | 同上 | `ClearUnusedIcons`：保留集为 `off-1 .. off+7`，多余图标 `ClearIcon` |
| n | 同上 | `StartListScroll(+4, WAIT_ANIM)`；主 proc 跳 `WAIT_ANIM` |
| n | `ProcScr_PrepListScroll` | `PROC_YIELD`（第一帧不动） |
| n+1 | `PrepListScroll_Loop` | `scroll_y += 4`；VOFS 更新；`4 % 16 != 0` → 返回 |
| n+2 | 同上 | `scroll_y += 4` → 8 |
| n+3 | 同上 | `scroll_y += 4` → 12 |
| n+4 | 同上 | `scroll_y += 4` → 16；`% 16 == 0` → 清旧顶行、`EnableBgSync`、`Proc_Break` |
| n+5 | 主 proc | `WHILE_EXISTS` 看到子 proc 已结束 → `GOTO ITEM_HAND` |
| n+5 | `PrepSubItem_SelLoop2` | `prev_sel` 变了 → `PrepItem_PutItemDesc()` 换描述 |

`cursor_row` 全程是 5，`scroll_y/16 + cursor_row` 从 `off+5` 变成 `off+6`，
所以"光标不动、指向下一项"。

---

## 7. 复用与差异

| 屏幕 | 滚动实现 | 差异 |
|---|---|---|
| 输送队（`prep_supply.c`） | 同上 | 列表在右，光标列 1；左列是单位物品，走光标移动不走滚动 |
| 全物品（`PrepSubItem_ViewAll_Loop()`，`prep_viewall.c`） | 同一个 `PrepItem_StartListScroll` | 等待标签是 `PL_PREP_SUBITEM_VIEWALL_WAIT`；滚动前还要按新行刷新右上角的拥有者名（`PrepAllItems_PutPName()`） |
| 交易（`prep_trade.c`） | 不滚 | 两侧各 4/5 行，直接移动光标 |
| 左右翻页（`PrepItem_StartListFlip`） | 同一文件、另一个子 proc | `scroll_x` 飞出（±0x38/帧）→ `PREP_FLIP_SWAP` 整表重画 → 飞入（±0xE/帧）；`x` 用 u8 溢出回绕到 0 |
| 地图内输送队（`ProcScr_BmSupplyScreen`） | 同上 | 同一套 `PrepSubItem_SelLoop2`，只是 proc 脚本不同 |

翻页里也调了 `PrepSubItem_ClearUnusedIcons()`（`PrepListFlip_LoadPage()`，`prep_scroll.c`），因为
换页后整表图标都变了。

---

## 8. 约束与坑

### 8.1 `step` 必须是 16 的约数

结束条件是 `scroll_y % 16 == 0`。合法值：1、2、4、8、16。`scroll_speed` 只取
1 或 2，换来 4 / 8。

### 8.2 `scroll_y` 是 u16，读它之前先想清楚相位

`scroll_y` 只在 `SelLoop2` 的 IDLE 状态下被读（`scroll_y / 16` 当行号）。
滚动期间主 proc 是停的，所以不存在"读到半行位置当成行号"的问题；但**子 proc
运行期间任何别处代码读 `scroll_y / 16` 都会得到错的行号**。加新逻辑时如果要读
列表行号，确认自己不在 `WAIT_ANIM` 里跑。

### 8.3 光标只到 row 5，row 6 永远是预览

`PrepItemList_ClampCursor()`（`prep_utils.c`）里也有对应的约束：
`page_rows >= 8` 时如果光标是 6 就压回 5；`page_rows < 8` 时 `scroll_y = 0`
并压光标到 `page_rows - 1`。滚动结束、列表变短（取走/舍弃物品）后靠它收尾。

### 8.4 滚动中不要改数据

`PutListRow` 画的是 `gPrepItemList.data[y]`。滚动进行中主 proc 停着，但如果有
别的 proc（比如 fx proc）在改 `data` / `page_rows`，会出现"画了的行和实际数据
不一致"。现有代码没有这种路径，新增时要避开。

### 8.5 offset 的三处写法要一致

- `PrepSubItemScreen_Init()`：`SetBgOffset(BG_2, scroll_x, (scroll_y - 0x28) & 0xFF)`
- `PrepSubItem_StartSupplyScreen()`：`SetBgOffset(BG_2, 0, 0xD8)`
- `PrepItem_HandleScrollState()` 末尾：`SetBgOffset(BG_2, scroll_x, (scroll_y - 0x28) & 0xFF)`

三处必须是同一个公式，否则列表会整体上下错一段。改窗口 `win0` 的 top 时
（`SetWin0Box(0x80, 0x28, ...)`）要同步改 `0x28` 和 `0xD8`。

### 8.6 清行只清 15 列

`TmFillRect(gBg2Tm + TM_OFFSET(0xF, ...), 0xF, 1, 0)` 覆盖第 15..29 列；
`PutListRow` 从第 14 列开始清 16 列。第 14 列是留白，两边不一致无害，但如果
以后把列表左移一列，要一起改。

### 8.7 `EnableBgSync` 不能省

滚动中间帧不动 tilemap，所以只有跨行那帧需要 `BG2_SYNC_BIT`。省掉它，清过的
行不会进 VRAM，回收的行会在 16 行之后"复活"。

---

## 9. 代码索引

全部用符号定位，不写行号 —— 行号会随改动漂移，符号名可以一直 grep 到。

| 内容 | 符号 | 文件 |
|---|---|---|
| 窗口/光标/动作菜单绘制 | `PrepSupply_DrawItemHand()` | `prep_supply.c` |
| 进入列表时初始化 offset 与光标 | `PrepSubItem_StartSupplyScreen()` | `prep_supply.c` |
| 动作菜单（あずける 等）循环 | `PrepSubItem_SelLoop1()` | `prep_supply.c` |
| 滚动触发（↑/↓） | `PrepItem_HandleScrollState()` | `prep_supply.c` |
| 每帧维护 offset、刷新描述 | `PrepSubItem_SelLoop2()` | `prep_supply.c` |
| 滚动后刷新描述框 | `PrepItem_RefreshHelp()` | `prep_supply.c` |
| 滚动子 proc | `ProcPrepListScroll`、`ProcScr_PrepListScroll`、`PrepListScroll_Loop()` | `prep_scroll.c` |
| 翻页子 proc（对比） | `ProcPrepListFlip`、`ProcScr_PrepListFlip`、`PrepListFlip_Loop()`、`PrepListFlip_LoadPage()` | `prep_scroll.c` |
| 启动滚动 / 翻页 | `PrepItem_StartListScroll()`、`PrepItem_StartListFlip()` | `prep_scroll.c` |
| `WAIT_ANIM` 等待 | `ProcScr_PrepSubItemScreen`、`ProcScr_BmSupplyScreen` | `prep_subitemscreen.c` |
| 整表绘制 | `PrepAllItems_PutList()` | `prep_subitemscreen_disp.c` |
| 单行绘制 | `PrepAllItems_PutListRow()` | `prep_subitemscreen_disp.c` |
| 图标登记 / 释放 / 重置 | `PrepSubItem_InsertIcon()`、`PrepSubItem_ClearUnusedIcons()`、`PrepSubItem_ResetIcon()` | `prep_subitemscreen_disp.c` |
| 图标槽池 | `GetIconChr()`、`GetIconNewSlot()`、`PutIcon()`、`ClearIcon()` | `icon.c` |
| 光标横条（BG1） | `PutUiEntryHover()`、`RemoveUiEntryHover()` | `ui.c` |
| 窗口框（BG1） | `PutUiWindowFrame()` | `ui.c` |
| 滚动条 | `MenuScroll_Loop()`、`SetPrepMenuScrollBarBaseInfo()` | `prep_menuscrollbar.c` |
| VBlank 同步 | `OnVBlank()` / `SyncDispIo()` / `SyncBgsAndPal()` | `bm.c` / `sys.c` / `hardware.c` |
| 按键重复 | `RefreshKeyStFromKeys()`、`InitKeySt()` | `input.c` |
| 状态字段 | `struct PrepSubItemProc`、`enum prepscreen_item_scroll`、`enum proclabel_prep_subitem_screen` | `prepscreen.h` |
| 光标钳制 | `PrepItemList_ClampCursor()` | `prep_utils.c` |
| 全物品列表的滚动 | `PrepSubItem_ViewAll_Loop()` | `prep_viewall.c` |

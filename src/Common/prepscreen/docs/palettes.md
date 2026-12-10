# prepscreen 调色板使用情况

> 状态：一份现状记录，2026-12-09 按当前工作区代码整理。
> 范围：`src/Common/prepscreen/` 下的所有 `.c`（含 `prep_bgscroll.c`、`prepphase.c`
> 的 OBJ 用法），以及这些代码调用的通用调色板入口（`text` / `ui` / `icon` /
> `face` / `helpbox` / `unitsprite` / `bm`）。
> 不包含：地图场景自身的 BG 6..15 地形调色板、banim、worldmap。地图场景的完整
> OBJ 表见 `docs/map-obj-palettes.md`；banim 见 `docs/banim-palettes.md`。

---

## 0. 结论摘要

1. **prep 没有自己的私有调色板区**：它直接往全局 `gPal` 的 BG 0..15 / OBJ 0..15
   里写。写入入口集中在四个初始化函数：
   `PrepMenu_InitScreenExt()`（`prepmenu.c:614`，主菜单和大部分子屏返回时都走）、
   `PrepMenu_InitScreen()`（`prepmenu.c:715`，全量重建）、
   `PrepSubItemScreen_Init()`（`prep_subitemscreen.c:34`，交易/输送队/全物品/地图内
   输送队）、`PrepDiscard_Init()`（`prep_subscreen_discard.c:67`）。
   其余写入都是这几个入口调用的通用 helper（脸、图标、帮助框、系统物件、单位
   sprite、窗口框）。

2. **BG 这边 0..5 与 10..15 有主**：
   0 = 文字、1 = 窗口框、2 = 人物 chibi 脸、3 = 武器种类条、4..5 = 图标、
   10..13 = 滚动独白背景（四组，prep 的 tile 只引用第 10 组）、14 = 世界地图、
   15 = 上下滚动箭头。BG 6..9 在 prep 里没有写入者，保留着从地图带进来的地形
   调色板，可视为空闲。

3. **OBJ 这边是分时复用，不是固定分配**：
   OBJ 0/1 = 系统物件（手、状态图标等）；OBJ 2/3 = 菜单物件两套（标题条、MENU
   SELECT / ITEM EDIT / SKILL EDIT 图块、PRESS START、单位高亮）；OBJ 4 = 主菜单
   空着（不再加载 `Pal_PrepItemScreenTitles`），物品子屏里给旋转箭头第 3 组当物品名框；
   OBJ 6..9 = 世界地图物件四组；OBJ 11 = skill 图标色；OBJ 13 = 标题描述 sprite
   text，OBJ 14 = 帮助框；OBJ 12..15 又是单位 sprite 的蓝/红/绿/灰四个槽。

4. **两个共享点**：
   - OBJ 6..9 是地图物件，物品屏会被脸（6/7）临时覆盖，返回时 `InitScreenExt()`
     重装。
   - OBJ 13/14 写的是描述文字和帮助框的调色板，正好占用单位 sprite 的红/绿槽；
     prep 列表目前只出现蓝方单位（OBJ 12），所以没有炸，属于隐含前提。
   skill 图标曾经和地图物件抢 OBJ 7/8，现在单独放在 OBJ 11，并且只在人物列表
   （`unit_list_shown`）里提交，理由见 §8.1。
   物品屏/舍弃屏里没有读取者的那几组加载已经删掉，删除记录和排查方法见 §8.6。

5. **每帧改颜色的只有几处**：地图光标线（OBJ 6 色 5..14）、PRESS START（OBJ 3
   色 13）、单位高亮（OBJ 3 色 14）、物品种类光标（OBJ 2 色 13）、独白背景滚动
   （只改 tilemap，不改色）、BG 0 色 14 的绿字脉冲，以及整屏淡入淡出（整个
   `gPal` 512 项一起缩放）。

6. **常量和名字有误导性**：`BGPAL_PREPMENU_E` 被当作 OBJ pal 传给
   `LoadHelpBoxGfx()`，`OBPAL_PREPMENU_D` 被 `PrepDescText_Init()` 又加了一次
   `0x10`；`BGPAL_PREPMENU_A` 与 `BGPAL_PREP_BGSCROLL` 同值且前者没人用。详见
   §1.3。

---

## 1. 坐标、宏与命名

### 1.1 硬件布局

GBA 调色板一共 512 个 `u16`（`gPal[0x200]`，见 `include/hardware.h`）：

```
gPal[0x000..0x0FF]   BG  0..15，每组 16 色
gPal[0x100..0x1FF]   OBJ 0..15，每组 16 色
```

常用写法（`include/hardware.h:274-296`）：

| 写法 | 实际写入 |
|---|---|
| `ApplyPalette(src, n)` | BG `n` / 绝对组号 `n` |
| `ApplyBgPalette(src, n)` | 同 `ApplyPalette` |
| `ApplyPalettes(src, n, count)` | 从绝对组号 `n` 起连续 `count` 组 |
| `ApplyObPalette(src, n)` | 绝对组号 `0x10 + n`，即 OBJ `n` |
| `ApplyObPalettes(src, n, count)` | OBJ `n` 起连续 `count` 组 |
| `ApplyPalettes(src, 0x10 + n, count)` | 与 `ApplyObPalettes(src, n, count)` 等价，源码里混用 |
| `OAM2_PAL(n)` | 只取低 4 位，`OAM2_PAL(0x12)` 等于 OBJ 2，不是 OBJ 18 |

直接写 `gPal[...]` 时需要自己调 `EnablePalSync()`，VBlank 里的
`SyncBgsAndPal()` 才会把 RAM 里的 `gPal` 送进硬件（`src/Common/sys/hardware.c:11-121`）。

### 1.2 调色板数据

prep 用到的资产分三类：仓库里 `contents/prepscreen/` 生成的 gbapal、从
`fe6-base.gba` 按地址切出来的原始数据（`prep_img.s`）、以及通用资产
（`Pal_Text` / `Pal_SystemObjects` / `Pal_UnitSprites` / `gpPal_Icons`）。

| 资产 | 大小 | 组数 | 内容 | 装到哪 |
|---|---|---|---|---|
| `Pal_PrepMenuObjects` | 0x40 | 2 | `Img_PrepMenuObjects` 的两套色 | OBJ 2..3（`prepmenu.c:663`） |
| `Pal_PrepGmapObjects` | 0x80 | 4 | 世界地图物件四套色 | OBJ 6..9（`prepmenu.c:665`） |
| `Pal_PrepItemScreenTitles` | 0x40 | 2 | 与武器种类图标色很接近的一套 UI 色（第 1 组像 KindSword 的变体） | 当前不再加载（`prep_img.s` 里保留数据） |
| `Pal_SpinningArrow` | 0x60 | 3 | 旋转箭头/种类图标/名框三套色 | BG 15 只装第 1 组（`prepmenu.c:696`）；子屏只装第 1 组到 OBJ 2、第 3 组到 OBJ 4 |
| `Pal_PrepItemScreenKindBar` | 0x20 | 1 | 武器种类条底色；与 `Pal_SpinningArrow` 第 2 组只差颜色 0/13 | BG 3（仅物品子屏，`prep_subitemscreen.c:75`） |
| `Pal_MonologueBG` | 0x80 | 4 | 独白背景四组 | BG 10..13（`prepmenu.c:724`） |
| `Pal_PrepWorldMap` | 0x20 | 1 | 世界地图 | BG 14（`prepmenu.c:725`） |
| `Pal_PrepGoldPulse` | 0x20 | - | 16 级金色脉冲色，**不是**调色板 | 只按单个颜色取用（`prepscreen_disp.c:620`） |
| `Pal_PrepItemScreenKindCursorPulse` | 0x40 | - | 16 级灰白渐变，**不是**调色板；后 16 项没用 | 只按单个颜色取用（`prep_subitemscreen_disp.c:843-845`） |
| `gUiWindowThemePals` | 0x80 | 4 | 四套窗口主题色，顺序对应 `config_window_theme` | `SetupPrepUiPalette()` 只拷其中一套到 `gPrepUiPal`，不直接进硬件 |
| `gpPal_Icons` | 0x40 | 2 | 物品/技能图标 pal0、属性/武器种类 pal1 | BG 4..5；skill 页只装第 1 组到 OBJ 11 |
| `Pal_Text` | 0x40 | 2 | 系统字体 / 对话字体 | `ResetText()` 装第 1 组到 BG 0；描述 sprite text 装第 2 组到 OBJ 13 |
| `Pal_SystemObjects` | 0x40 | 2 | 系统物件色 | OBJ 0..1 |
| `Pal_UnitSprites` | 0x80 | 4 | 蓝/红/绿/灰单位 sprite 色 | OBJ 12..15 |

图像/TSA 侧的名字也一起改了（原 ROM 地址仍留在 `prep_img.s` 的 `@ 083...`
注释里）：

| 资产 | 长度 | 内容/用途 |
|---|---|---|
| `Img_PrepItemScreenObjects` | 0x5BC | 物品屏 OBJ 物件表：滚动条、物品名框、种类图标/光标 |
| `Img_PrepItemScreenTitles` | 0x54C | 物品屏标题图：ITEM/TRADE/DISCARD/SUPPLY/VIEW ALL 等（OBJ chr 0x80..0xCF） |
| `Tsa_PrepItemScreenBg0` | 0x1A0 | 解压到 `gBg0Tm + BGCHR_PREPMENU_280` 的 8 行 tilemap |
| `Tsa_PrepItemScreenBg1` | 0x1C0 | 解压到 `gBg1Tm + BGCHR_PREPMENU_280` 的 8 行 tilemap |
| `Tsa_UnitListPanel` | 0x518 | soloanim 铺到 BG1 的人物列表面板 TSA |
| `gUiWindowThemePals` | 0x80 | 四套窗口主题色（原 `gUnk_Ui_Pal_08321F24`） |

`Pal_PrepItemScreenTitles` 原先是物品屏标题图的预装调色板（OBJ 4）；当前标题
sprite 没有使用它，所以加载已经删掉（§8.6）。

> 数据关系的小观察：`Pal_SpinningArrow` 第 1 组与 `gpPal_Icons` 第 2 组（KindSword）
> 的 15 个颜色几乎相同，`Pal_PrepItemScreenTitles` 第 1 组又是它的近似变体。改其中一套
> 时不要假设另一套会自动跟着变，它们各自 `.incbin` 自不同文件。

### 1.3 命名陷阱

1. `LoadHelpBoxGfx(NULL, pal)` 的参数是 **OBJ 组号**，函数内部会做
   `pal = (pal & 15) + 0x10`（`src/Common/ui/helpbox_display.c:14-22`）。
   所以主菜单的 `LoadHelpBoxGfx(NULL, BGPAL_PREPMENU_E)`（`prepmenu.c:625`、
   `prepmenuitem.c:370`）实际写的是 **OBJ 14**，不是 BG 14。物品子屏用
   `LoadHelpBoxGfx(NULL, -1)`，默认值是 `OBPAL_HELPBOX_5`，写的是 **OBJ 5**。
2. `PrepDescText_Init(proc, ..., OBPAL_PREPMENU_D)`（`prepmenu.c:712`）内部同样
   再做一次 `(obpal & 0xF) + 0x10`（`prep_utils.c:71-82`），`0x0D` 最终变成
   **OBJ 13**。
3. `BGPAL_PREPMENU_A` 等于 `BGPAL_PREP_BGSCROLL`（都是 0x0A），但代码里没有任何
   地方用前者；BG 10..13 的写入都走 `BGPAL_PREP_BGSCROLL`。
4. `OBPAL_PREPMENU_0`、`OBPAL_PREPMENU_5` 定义了但没有引用；OBJ 0/1 的写入实际
   走 `ApplySystemObjectsGraphics()`，OBJ 5 的写入实际走 `OBPAL_HELPBOX_5`。
5. `Pal_PrepGoldPulse` / `Pal_PrepItemScreenKindCursorPulse` 文件名带 `Pal_`，但当前用法是
   “16 级颜色查找表”，不是整组调色板。

---

## 2. 初始化时序（谁在什么时候写什么）

### 2.1 主菜单首次进入：`PrepMenu_InitScreen()`

顺序（`prepmenu.c:715-741` 调 `PrepMenu_InitScreenExt()`，然后补背景）：

| 顺序 | 调用 | 写入 |
|---|---|---|
| 1 | `ApplyUnitSpritePalettes()`（`unitsprite.c:114-117`） | OBJ 12..15 = `Pal_UnitSprites` 四组 |
| 2 | `ResetText()`（`text.c:92-99`） | BG 0 = `Pal_Text` 系统字体，并清 color 0 |
| 3 | `ApplyIconPalettes(BGPAL_ICONS)`（`icon.c:177-180`） | BG 4..5 = `gpPal_Icons` 两组 |
| 4 | `UnpackUiWindowFrameGraphics()`（`ui.c:325-329`） | BG 1 = 当前窗口主题 |
| 5 | `LoadHelpBoxGfx(NULL, BGPAL_PREPMENU_E)` | OBJ 14 = `Pal_HelpBox` |
| 6 | `ApplySystemObjectsGraphics()`（`bm.c:499-505`） | OBJ 0..1 = `Pal_SystemObjects` 两组 |
| 7 | `StartGreenText(proc)` | 之后每 4 帧写 BG 0 色 14（见 §5） |
| 8 | `SetupPrepUiPalette()` | 只填 `gPrepUiPal[0..15]`，不写硬件 |
| 9 | `ApplyObPalettes(Pal_PrepMenuObjects, OBPAL_PREPMENU_2, 2)` | OBJ 2..3 |
| 10 | `ApplyObPalettes(Pal_PrepGmapObjects, OBPAL_PREPMENU_6, 4)` | OBJ 6..9 |
| 11 | `ApplyObPalette(gpPal_Icons, OBPAL_PREPMENU_SKILL)` | OBJ 11（skill 图标；不碰 6..9） |
| 12 | 手写循环 `gPal[OBJ6 + 5 + i] = gPal[OBJ9 + ...]` | OBJ 6 色 5..14 的初始状态 |
| 13 | `ApplyBgPalette(Pal_SpinningArrow, BGPAL_PREPMENU_F)` | BG 15 |
| 14 | `PrepDescText_Init(..., OBPAL_PREPMENU_D)` | OBJ 13 = `Pal_Text + 0x10` |
| 15 | `ApplyBgPalettes(Pal_MonologueBG, BGPAL_PREP_BGSCROLL, 4)` | BG 10..13（只在 `InitScreen` 里，不在 `InitScreenExt` 里） |
| 16 | `ApplyPalette(Pal_PrepWorldMap, BGPAL_PREPMENU_E)` | BG 14（只在 `InitScreen` 里） |

### 2.2 子屏返回：`PrepMenu_InitScreenExt()`

`AtMenu_OnSubmenuEnd()`（`prepmenu.c:1142-1184`）的分支决定恢复程度：

- `TRADE` / `CONVOY` / `DISCARD` / `VIEW_ALL`：只调 `PrepMenu_InitScreenExt()`，
  不重装 BG 10..14，也不重装 BG 3。重装的是 OBJ 0..3、6..9、11、13、14，
  BG 0/1/4/5、15，以及绿字动画；BG 2 由 `PutFaceChibi()` 按需重写。
- `SAVE_MENU` / `ARMORY` / `STATSCREEN` / 占卜：调 `PrepMenu_InitScreen()`，等于
  全量重来一遍，连带 BG 10..14。
- 子屏期间被改掉的 BG 3（种类条）、OBJ 4（物品名框）和 OBJ 5（帮助框）在返回后
  **不会恢复**，只是 prep 主菜单不再引用它们，所以继续留旧值也无害。

### 2.3 物品子屏：`PrepSubItemScreen_Init()`

交易、输送队、全物品、地图内输送队共用（`prep_subitemscreen.c:34-138`）：

| 顺序 | 调用 | 写入 |
|---|---|---|
| 1 | `ResetText()` | BG 0 = `Pal_Text` |
| 2 | `ApplyIconPalettes(BGPAL_ICONS)` | BG 4..5 |
| 3 | `UnpackUiWindowFrameGraphics()` | BG 1 |
| 4 | `ApplyObPalette(Pal_SpinningArrow, OBPAL_PREPMENU_2)` | OBJ 2（种类光标/滚动条） |
| 5 | `ApplyObPalette(Pal_SpinningArrow + 0x10 * 2, OBPAL_PREPMENU_4)` | OBJ 4（物品名框） |
| 6 | `ApplyPalette(Pal_PrepItemScreenKindBar, BGPAL_PREPMENU_3)` | BG 3（种类条） |
| 7 | `LoadHelpBoxGfx(NULL, -1)` | OBJ 5 |

注意它**不重装** OBJ 0..1（系统物件）和 OBJ 12..15（单位 sprite）：从 prep 菜单
进来时沿用 `InitScreenExt` 的结果；从地图菜单直接开输送队时沿用地图的
`ApplySystemObjectsGraphics()`（同一份 `Pal_SystemObjects`，所以颜色一致）。脸由
`StartFace()` 在子屏里临时写 OBJ 6/7（slot 0/1）。

### 2.4 舍弃子屏：`PrepDiscard_Init()`

`prep_subscreen_discard.c:67-136`：

| 顺序 | 调用 | 写入 |
|---|---|---|
| 1 | `ApplySystemObjectsGraphics()` | OBJ 0..1 |
| 2 | `ApplyIconPalettes(BGPAL_ICONS)` | BG 4..5 |
| 3 | `UnpackUiWindowFrameGraphics()` | BG 1 |
| 4 | `ApplyObPalette(Pal_SpinningArrow, OBPAL_PREPMENU_2)` | OBJ 2 |
| 5 | `ApplyObPalette(Pal_SpinningArrow + 0x10 * 2, OBPAL_PREPMENU_4)` | OBJ 4（物品名框） |
| 6 | `LoadHelpBoxGfx(NULL, -1)` | OBJ 5 |

这里没有 `ResetText()`，BG 0 沿用进入前的字体调色板；也没有装 BG 3（舍弃屏不画
武器种类条）。脸同样由 `StartFace()` 写 OBJ 6。

---

## 3. BG 槽位总表

| 槽 | 常量 | 用途 | 写入者 | 读取者 | 生命周期 |
|---|---|---|---|---|---|
| 0 | `BGPAL_TEXT_DEFAULT` | 系统字体 16 色 | `ResetText()` → `Pal_Text`；BG0 色 14 另由 `StartGreenText()` 每 4 帧改 | 所有 `gBg0Tm` 文字、`PrepPutText()` | 每次进 prep / 物品屏重装；离开 prep 时由地图/其它界面重装 |
| 1 | `BGPAL_WINDOWFRAME` | UI 窗口框（按存档窗口主题） | `UnpackUiWindowFrameGraphics()` → `ApplyUiWindowFramePal(-1)` | `PutUiWindowFrame()`；`TILEREF(0, 1)` / `TILE_PAL_SAFE(1)` 的 tilemap、`Tsa_PrepWorldMapPanel` 面板 | 每个 prep 屏 init 一次 |
| 2 | `BGPAL_PREPMENU_2` | 选中人物的 chibi 脸 | `PutFaceChibi(..., BGPAL_PREPMENU_2)`（`prepmenu.c:252/298/307`）→ `UnpackFaceChibiGraphics()` → `ApplyPalette(info->pal, 2)` | 左面板 chibi 脸的 BG tile | 每次换人/重画左面板时重写 |
| 3 | `BGPAL_PREPMENU_3` | 武器种类条底色 | `prep_subitemscreen.c:75` `ApplyPalette(Pal_PrepItemScreenKindBar, 3)` | `prep_trade.c:26-27` 的 `BGPAL_PREPMENU_3` 种类条 | 仅物品子屏；prep 主菜单不引用 BG 3 |
| 4 | `BGPAL_PREPMENU_ICON`（= `BGPAL_ICONS`） | 物品/技能图标 pal0 | `ApplyIconPalettes(4)` | `GetItemIcon()` 的 `TILEREF(0, BGPAL_ICONS)`；`PutIcon(..., OAM2_PAL(BGPAL_PREPMENU_ICON))` | prep / 物品屏 / 舍弃屏 init |
| 5 | `BGPAL_PREPMENU_AFFIN_ICON`（= 4 + 1） | 属性图标 / 图标 pal1 | 同上，`ApplyIconPalettes(4)` 写 4..5 | `prep_subitemscreen_disp.c:542` | 同上 |
| 6..9 | - | prep 不写、不读；保留从地图带进来的地形调色板 | 无 | 无 prep BG tile 引用 | 进 prep 后一直留到地图重新加载 |
| 10 | `BGPAL_PREP_BGSCROLL`（= `BGPAL_PREPMENU_A`） | 滚动独白背景第 1 组 | `PrepMenu_InitScreen()` 一次装 4 组 `Pal_MonologueBG`；`prep_bgscroll.c` 只染 tilemap | BG3 的滚动背景 tile | 只在全量 `InitScreen` 时重装；跨模块共享（见 §7） |
| 11..13 | 同上组内 | 独白背景后 3 组 | 同上 | 当前 prep 代码没有 tile 引用；`Tsa_MonologueScrollingBG` 的 palette 位全是 0，tile 统一被加 `BGPAL_PREP_BGSCROLL` | 同上 |
| 14 | `BGPAL_PREPMENU_E` | 世界地图 | `PrepMenu_InitScreen()` `ApplyPalette(Pal_PrepWorldMap, 14)` | `PrepScreen_DrawScreenInfo()` 的 BG2 世界地图 tile（`prepmenu.c:750/755`） | 只在 `InitScreen` 时重装 |
| 15 | `BGPAL_PREPMENU_F` | 上下滚动箭头 | `ApplyBgPalette(Pal_SpinningArrow, 15)` | `PrepDisp_PutScrollArrow()` 的 `TILEREF(BGCHR_PREPMENU_ARROW, 15)`（`prepscreen_disp.c:137-148`） | 每次 `InitScreenExt` 重装 |

补充：BG 10..13 虽然装了 4 组，但 `Tsa_MonologueScrollingBG` 的 1200 个 tile
attrib 的 palette 位全是 0，代码再统一加 `BGPAL_PREP_BGSCROLL`，所以 prep 实际只
用到第 10 组；11..13 是给同一块共享区（独白/统计/现代状态屏）留的。

---

## 4. OBJ 槽位总表

`OBJ` 列是硬件组号；“主菜单”指 `unit_list_shown == FALSE` 的 prep 屏幕，
“物品屏”指交易/输送队/全物品/舍弃。

| 槽 | 常量 | 主菜单 | 物品屏 | 写入者 | 读取者 |
|---|---|---|---|---|---|
| 0 | `OBPAL_PREPMENU_0`（未引用） | 系统物件 pal0 | 沿用（或地图的） | `ApplySystemObjectsGraphics()`（prep 主菜单、舍弃屏；物品屏不重装） | `PutUiHand()` / `PutFrozenUiHand()`（`ui.c:229/234`）；`prepphase.c:383/410` 的系统箭头；单位脚底 HP 条等通用系统物件用户 |
| 1 | `OBPAL_PREPMENU_1` | 系统物件 pal1 | 沿用 | 同上 | 主菜单里基本空着；`MenuScroll_Init()` 的默认值，子屏随后会被 `SetPrepMenuScrollBarOam2Info()` 改成 OBJ 2；`soloanim.c` 的滚动条真正用 OBJ 1 |
| 2 | `OBPAL_PREPMENU_2` | `Pal_PrepMenuObjects` 第 1 组：标题条、`MENU SELECT`、`ITEM EDIT` / `SKILL EDIT` 图块 | `Pal_SpinningArrow` 第 1 组：种类光标、种类图标、滚动条 | 主菜单 `prepmenu.c:663`；子屏 `prep_subitemscreen.c:73` | `prepscreen_disp.c:654/688/698`；`prep_subitemscreen_disp.c:849/850`；`prep_menuscrollbar.c:162`（经 `SetPrepMenuScrollBarOam2Info`） |
| 3 | `OBPAL_PREPMENU_3` | `Pal_PrepMenuObjects` 第 2 组：PRESS START、单位高亮 | 空着（不再装第 2 组） | 主菜单 `prepmenu.c:663` | `prepscreen_disp.c:586/637`；颜色 13/14 每帧被改（§5） |
| 4 | `OBPAL_PREPMENU_4` | 空着（不再加载 `Pal_PrepItemScreenTitles`） | `Pal_SpinningArrow` 第 3 组：物品名框 | 子屏 `prep_subitemscreen.c:74`；舍弃屏 `prep_subscreen_discard.c:128` | 子屏 `Sprite_PrepItemNamePlate*`（`OAM2_PAL(4)`，`prep_subitemscreen_disp.c:125-143`；舍弃屏 `prep_subscreen_discard.c:314`） |
| 5 | `OBPAL_PREPMENU_5`（未引用） | 空着 | 帮助框 | 子屏 / 舍弃屏 `LoadHelpBoxGfx(NULL, -1)` → `OBPAL_HELPBOX_5` | `StartHelpBox()` / `StartItemHelpBox()` |
| 6 | `OBPAL_PREPMENU_6` | `Pal_PrepGmapObjects` 第 1 组：地图光标线、路径线 | 被 `StartFace()` 的 slot 0 覆盖成脸调色板 | 主菜单 `prepmenu.c:665`；脸 `face.c:300-314` | `Sprite_PrepGmapLine*`（`prepscreen_disp.c:258-278`）；色 5..14 每帧改（§5） |
| 7 | 6 + 1 | `Pal_PrepGmapObjects` 第 2 组：地图光标菱形、战斗地点框 | 被 `StartFace()` 的 slot 1 覆盖成脸调色板 | 主菜单 `prepmenu.c:665`；脸 `face.c:300-314` | `Sprite_PrepGmapMarker` / `Sprite_PrepGmapBattleground`（`prepscreen_disp.c:247-256`）；不再被 skill 图标覆盖 |
| 8 | 6 + 2 | `Pal_PrepGmapObjects` 第 3 组：章节牌、章节名、数字 | 空着 | 主菜单 `prepmenu.c:665` | `Sprite_PrepChapterPlate*` / `Sprite_PrepChapterLabel` / `Sprite_PrepChapterDigit*`（`prepscreen_disp.c:280-365`） |
| 9 | 6 + 3 | `Pal_PrepGmapObjects` 第 4 组：**只作为 OBJ 6 色 5..14 的来源** | 空着 | 主菜单 `prepmenu.c:665` | 没有 sprite 直接引用 OBJ 9；`PrepMenu_FadeMarkerPal()` 从它拷色 |
| 10 | - | 空闲 | 空闲 | 无 | 无 |
| 11 | `OBPAL_PREPMENU_SKILL` | skill 图标（`PrepSkill_PutIconSprites()` 的 5×4 图标，仅人物列表折进来时提交）；其余时间空闲（link arena 的紫色单位 sprite 槽，prep 不用） | 空闲 | `ApplyObPalette(gpPal_Icons, OBPAL_PREPMENU_SKILL)`（`prepmenu.c:671`） | `prep_skill.c:113-120` 的 `OAM2_PAL(OBPAL_PREPMENU_SKILL)` |
| 12 | `OBPAL_MAPSPRITES + 0` | 单位 sprite 蓝 | 沿用 | `ApplyUnitSpritePalettes()` | 人物列表上方/下方冒出的单位 sprite（`prepscreen_disp.c:211/229` → `PutUnitSprite()`） |
| 13 | `OBPAL_PREPMENU_D` / 单位 sprite 红 | 标题描述 sprite text | 沿用 | `PrepDescText_Init()`（`prepmenu.c:712`） | `PrepDescText_Put()`；**覆盖单位 sprite 红槽**（§8.2） |
| 14 | `BGPAL_PREPMENU_E` 作 OBJ 参数 / 单位 sprite 绿 | 帮助框 | 帮助框在 OBJ 5，这里空着 | `LoadHelpBoxGfx(NULL, BGPAL_PREPMENU_E)`（`prepmenu.c:625`、`prepmenuitem.c:370`） | `StartHelpBox()`；**覆盖单位 sprite 绿槽**（§8.2） |
| 15 | 单位 sprite 灰 | 空闲 | 空闲 | `ApplyUnitSpritePalettes()` | prep 不画灰方单位，所以没有读取者 |

---

## 5. 每帧 / 周期性写颜色

| 触发 | 代码 | 目标 | 数据源 | 说明 |
|---|---|---|---|---|
| 世界地图显示期间，每帧 | `PrepMenu_FadeMarkerPal()`（`prepscreen_disp.c:445-453`） | OBJ 6 色 5..14 | OBJ 9 的 16 色，按 `(clock / 2 + i) & 0xF` 轮转 | 地图光标线/路径线的金色流光；`EnablePalSync()` |
| `InitScreenExt` 时一次 | `prepmenu.c:673-676` | OBJ 6 色 5..14 | OBJ 9，按 `(scroll_timer / 4 + i) & 0xF` | 折叠动画开始时的初始相位 |
| 人物列表显示手/高亮时，每帧 | `PrepDisp_PutHand()`（`prepscreen_disp.c:581-589`） | OBJ 3 色 14 | `gPrepUiPal[(clock / 4) & 0xF]` | 单位高亮的主题色循环；`Sprite_PrepUnitHighlight` 用 OBJ 3 |
| PRESS START 展开且可见时，每帧 | `PrepDisp_PutPressStart()`（`prepscreen_disp.c:617-637`） | OBJ 3 色 13 | `Pal_PrepGoldPulse[(clock / 8) % 0x10]` | 金色呼吸；`Sprite_PrepPressStart` 用 OBJ 3 |
| 物品屏种类光标，每帧 | `PrepAllItems_PutKindCursor()`（`prep_subitemscreen_disp.c:840-851`） | OBJ 2 色 13 | `Pal_PrepItemScreenKindCursorPulse[(timer / 4) & 0xF]` | 种类条上的高亮扫光 |
| 主菜单/人物列表期间，每 4 帧 | `GreenText_OnLoop()`（`text.c:647-653`） | BG 0 色 14 | `Pal_GreenTextColors[GetGameTime()/4 & 0xF]` | `StartGreenText()` 在 `InitScreenExt` 启动，进入子屏的 `PrepItem_BlockUpperfxDisp()` 和退出 prep 时 `EndGreenText()` 停掉 |
| 打开/关闭子屏、退出 prep | `PrepMenuFade_Init/Out_Loop/In_Loop`（`prepscreen_disp.c:11-108`） | 整个 `gPal[0x200]` | 开始时的 `gPrepFadePal` 快照 | 对 512 项做 `coef/16` 缩放；`/16` 是 2 的幂，直接移位 |
| 换人 / 重画左面板 | `PutFaceChibi()`（`face.c:491-505`） | BG 2 | 该人物脸的 `info->pal` | 覆盖前一次的脸 |
| 打开帮助框 | `LoadHelpBoxGfx()`（`helpbox_display.c:14-42`） | OBJ 14（主菜单）或 OBJ 5（物品屏） | `Pal_HelpBox` | 同时把帮助框字形放进 OBJ VRAM，和 skill 图标共用 `OBCHR_HELPBOX_180` |

### 5.1 全屏淡入淡出

`PrepMenuFade_Init()`（`prepscreen_disp.c:11-26`）先把当前 `gPal[0x200]` 整个拷到
`gPrepFadePal[0x200]`（`prepmenu.c:48`，`EWRAM_OVERLAY(0)`）。之后：

- `StartPrepMenuFadeOut()` 启动 `PrepMenuFadeOut_Loop()`：`coef` 从 0 到 0x10，
  颜色从黑到亮。
- `StartPrepMenuFadeIn()` 启动 `PrepMenuFadeIn_Loop()`：`coef` 从 0x10 到 0，
  颜色从亮到黑，最后 `SetDispEnable(0,0,0,0,0)`。

名字和方向是反的（`SKILL.md` §0 也提过）。淡入淡出期间它每帧重写整个 `gPal`，
所以这期间别依赖别的 proc 同时写调色板的结果（绿字 proc 在打开子屏的淡出阶段
仍可能活着，顺序由 proc 执行顺序决定）。

### 5.2 `gPrepUiPal`

`gPrepUiPal[0x3E]`（`prep_utils.c:53`）只由 `SetupPrepUiPalette()`
（`prep_utils.c:55-62`）写入：

- 只填 `[0..15]`，来源是 `gUiWindowThemePals[config_window_theme * 0x10 + i]`
  （4 套主题 × 16 色）；`[16..0x3D]` 一直是 0。
- 实际读取只有两处：prep 单位高亮（`prepscreen_disp.c:588`）和 soloanim 列表
  光标（`soloanim.c:432/434` 的 `gPal[0x19E]`，即 OBJ 9 色 14）。
- `SetupPrepUiPalette()` 在 `prepmenu.c:630` 和 `soloanim.c:349` 各调一次。

---

## 6. 跨模块共享 / 借用

| 模块 | 位置 | 共享内容 | 注意 |
|---|---|---|---|
| 现代状态屏（MSS） | `src/Core/Statscreen/modern-screen/mss-prep.c:37` | `Pal_MonologueBG` 装到 BG 10..13 | 与 prep 的滚动独白背景同一块；两边都假设 4 组齐全 |
| soloanim（全員リスト） | `src/Common/unit/soloanim.c:336-349/378/389/422-434` | `Pal_SpinningArrow` 装 OBJ 1..3；`Pal_UnitList_Title` 装 OBJ 9；`gPrepUiPal` 写 `gPal[0x19E]`；复用 `StartMenuScrollBar()` | 它自己调 `SetupPrepUiPalette()` 和 `ApplyUnitSpritePalettes()`，不依赖 prep 先跑 |
| 地图 | `src/Common/map/bm.c:499-505` | `ApplySystemObjectsGraphics()` 的 OBJ 0..1 | prep 物品屏从地图菜单直接打开时沿用地图这份，颜色相同 |
| 通用文字 | `text.c:92-99`、`647-653` | BG 0 | prep 只额外启动了绿字 proc |
| 通用帮助框 | `helpbox_display.c:14-42` | OBJ 14（prep 主菜单）/ OBJ 5（物品屏） | 同一份 `Pal_HelpBox`，只是槽位不同 |
| 通用脸 | `face.c:300-314`、`491-505` | OBJ 6/7（`StartFace` slot 0/1）、BG 2（chibi） | 子屏打开脸时会盖掉 OBJ 6/7 的 gmap/残留色 |
| 通用图标 | `icon.c:177-180` | BG 4..5，skill 页另写 OBJ 11 | 见 §8.1 |
| 通用单位 sprite | `unitsprite.c:114-117` | OBJ 12..15 | prep 的 OBJ 13/14 会覆盖红/绿槽 |

---

## 7. BG / OBJ 的总览图

```
BG（绝对组号 0..15）
  0  文字（Pal_Text，色 14 = 绿字脉冲）
  1  窗口框（按存档主题）
  2  chibi 脸（每换人重写）
  3  武器种类条（仅物品屏）
  4  物品/技能图标 pal0
  5  属性图标 pal1
  6..9   空闲（地图残留）
  10..13 滚动独白背景（4 组，prep 只用 10）
  14 世界地图
  15 上下滚动箭头

OBJ（硬件组号 0..15）
  0  系统物件 pal0（手、系统箭头）
  1  系统物件 pal1（prep 基本不用）
  2  主菜单：标题条/图块；物品屏：种类光标/滚动条
  3  主菜单：PRESS START/高亮；物品屏：空
  4  主菜单：空；物品屏：物品名框
  5  主菜单空；物品屏：帮助框
  6  主菜单：地图光标线（色 5..14 每帧流光）；物品屏：脸 slot 0
  7  主菜单：地图光标菱形；物品屏：脸 slot 1
  8  主菜单：章节牌；物品屏：空
  9  主菜单：仅作 OBJ 6 的取色源；物品屏：空
  10 空闲（地图天气槽，prep 不画天气）
  11 skill 图标（只在人物列表里提交；主菜单空）
  12 单位 sprite 蓝（列表冒出的单位）
  13 标题描述 sprite text（= 单位 sprite 红槽）
  14 帮助框（= 单位 sprite 绿槽）
  15 单位 sprite 灰（prep 不用）
```

---

## 8. 已知冲突与风险

### 8.1 OBJ 7/8 与 skill 图标（历史冲突，已修复）

`PrepMenu_InitScreenExt()` 现在只把 `Pal_PrepGmapObjects` 装到 OBJ 6..9；skill
图标色用 `ApplyObPalette(gpPal_Icons, OBPAL_PREPMENU_SKILL)` 单独放 OBJ 11
（`prepmenu.c:665/671`）。这是有意的：

- `Sprite_PrepGmapMarker` 的 tile 用到 palette 索引 0/1/4，原档
  `Img_PrepGmapObjects_pal2.gbapal` 的索引 4 是 `0x2F5F`（金色）；如果换成
  `gpPal_Icons[0]` 的索引 4（`0x10E5`，近黑），主菜单里地图光标的颜色会变。
- 章节牌/章节数字用 `Img_PrepGmapObjects_pal3.gbapal`，和 `gpPal_Icons[1]` 的
  色系完全不同。
- skill 图标只读 icon palette 0（`OAM2_PAL(OBPAL_PREPMENU_SKILL)`），所以只装
  1 组就够；OBJ 11 在 prep 里平时空着（10 是地图天气槽，12..15 是单位 sprite）。

历史：`88a0cab9` 曾经把 `gpPal_Icons` 的 2 组装到 OBJ 7..8，覆盖了地图物件的
调色板；而 `PrepSkill_ShowsLeftPanel()` 只看主菜单光标，不看 `unit_list_shown`，
主菜单状态下图标和地图光标/章节牌会同时出现。现在图标移到 OBJ 11，并且
`PrepSkill_ShowsLeftPanel()` 加了 `unit_list_shown` 条件（`prep_skill.c:45-54`），
只有人物列表折进来时才提交图标；调色板冲突和图标压在菜单项上的问题一起消失。

另外，`PrepSkill_PutIconSprites()` 在 `help_open` 时跳过提交，是因为帮助框和
skill 图标共用 OBJ VRAM（`OBCHR_HELPBOX_180`），不是调色板冲突。

### 8.2 OBJ 13/14：描述文字/帮助框覆盖单位 sprite 红/绿槽

`ApplyUnitSpritePalettes()` 把 `Pal_UnitSprites` 四组装到 OBJ 12..15。紧接着：

- `PrepDescText_Init()` 把描述 sprite text 写到 OBJ 13（= 红方单位 sprite 槽）；
- `LoadHelpBoxGfx(NULL, BGPAL_PREPMENU_E)` 把帮助框写到 OBJ 14（= 绿方槽）。

prep 人物列表只列蓝方单位（`gPrepUnitList`，OBJ 12），所以红/绿被占用没有造成
可见问题。**如果以后在 prep 里画红/绿阵营的单位 sprite（例如敌对单位预览），
颜色会直接错**，要么换槽，要么在画单位前重装 `Pal_UnitSprites`。

### 8.3 OBJ 2/3 的分时复用与 OBJ 4 的物品名框

- 主菜单：OBJ 2/3 = `Pal_PrepMenuObjects`，OBJ 4 空（不再加载）。
- 物品屏：OBJ 2 = `Pal_SpinningArrow` 第 1 组（种类光标/滚动条），OBJ 4 =
  第 3 组（物品名框）；OBJ 3 不再写。
- 返回时 `TRADE/CONVOY/DISCARD/VIEW_ALL` 只走 `InitScreenExt`，会重装 OBJ 2/3、
  6..9、11 和 13/14，所以主菜单的标题条/PRESS START/skill 图标/地图物件颜色恢复；
  OBJ 4 的旧值留在那里，但主菜单没有读取者。`SAVE_MENU` 等走全量 `InitScreen`，
  更彻底。

风险不在恢复，而在**新代码如果假设某个槽在主菜单和物品屏含义相同**：同一个
OBJ 2 在两边是完全不同的两套颜色。加 sprite 时先看自己在哪个 screen kind。

### 8.4 淡入淡出期间的颜色竞争

`PrepMenuFade_*_Loop()` 每帧重写全部 512 项。`StartGreenText()` 起的绿字 proc
在打开子屏的淡出阶段还没被 `EndGreenText()` 停掉（停的位置是
`PrepItem_BlockUpperfxDisp()`，`prepmenu.c:863-867`），两边都会写 BG 0 色 14。
最终值取决于 proc 执行顺序，不要把“淡入淡出期间某个颜色”当成稳定契约。

### 8.5 `gPrepUiPal` 只初始化前 16 项

数组声明是 `[0x3E]`，`SetupPrepUiPalette()` 只写 `[0..15]`。当前读取都落在
`[0..15]`（高亮用 `& 0xF`，soloanim 用 `[8]`），所以没事；以后如果按主题索引
别的下标，先确认它真的被填过。

### 8.6 删除记录：没有读取者的调色板预装

这次删掉了下面几处预装。判定依据是 **prepscreen 内** 找不到对应槽的 sprite
读取者；外部屏幕也逐一核对过，它们在用到这些槽前都会自己重装（见下表“现在谁
来填这个槽”）。以后如果遇到“某个界面颜色不对”，先查这张表：

| 删除的加载 | 原位置 | 现在谁来填这个槽 |
|---|---|---|
| `ApplyObPalette(Pal_PrepItemScreenTitles, OBPAL_PREPMENU_4)` | `prepmenu.c` 主菜单初始化 | 主菜单 OBJ 4 没有读取者；物品屏由 `Pal_SpinningArrow` 第 3 组填 |
| `ApplyPalettes(Pal_PrepMenuObjects, 0x10 + OBPAL_PREPMENU_8, 2)` | `prep_subitemscreen.c` 子屏初始化 | 物品屏 OBJ 8/9 没有读取者；map 的 OBJ 8 由 `mapui.c` / `trademenu.c` 自己装 |
| `ApplyPalette(Pal_PrepMenuObjects, 0x10 + OBPAL_PREPMENU_8)` | `prep_subscreen_discard.c` 舍弃屏初始化 | 同上 |
| `Pal_SpinningArrow` 第 2 组 → OBJ 3 | 两处 `ApplyPalettes(..., 3)` | 物品屏 OBJ 3 没有读取者；map 的 OBJ 3 由 `movepath.c` / manim 自己装 |

保留、没有删的两处“看起来多余”的写入：

- `Pal_MonologueBG` 第 2..4 组 → BG 11..13：prep 的 tile 只用 BG 10，但这块是
  与独白/MSS 共享的四组区，保持整组装载。
- `Pal_PrepItemScreenKindCursorPulse` 的后 16 项：数据是 2 组，代码只把它当 16 项颜色表用。

### 8.6.1 颜色不对时怎么定位

1. 先找坏掉的 sprite 用哪个 palette：grep 它的 `OAM2_PAL(...)` / `TILEREF(...)`，
   记住槽号（OBJ 0..15 / BG 0..15）。
2. 如果它在 prep 内，先查 §5 的每帧写入者；如果它跨界面出现，查 §8.6 上表对应的槽。
3. 需要看实际调色板值时，用模拟器导出那一帧：
   ```bash
   ./tools/emu/prep-regress.sh dump --scenario S08 --frame <N>
   # 输出 pal.bin，范围 0x05000000..0x05000400
   ```
   槽 `n` 在 `pal.bin` 里的偏移是：BG 用 `n * 0x20`，OBJ 用 `(0x10 + n) * 0x20`。
4. 如果槽里是“上一个界面留下的颜色”，说明有屏幕依赖最后写入者；把上表对应的
   prep 加载加回去，并更新本节。
5. 优先怀疑这些会重装槽的相邻界面：save menu（OBJ 0..9）、map（OBJ 3/4/8/9）、
   shop（OBJ 3/4）、statusscreen（OBJ 4）。它们目前都在使用前自己装调色板。

### 8.7 帮助框调色板随屏幕变

主菜单帮助框在 OBJ 14，物品屏/舍弃屏帮助框在 OBJ 5。两者都是 `Pal_HelpBox`，
颜色相同，但如果以后有人改 `Pal_HelpBox` 的槽位或给 OBJ 5/14 其中一边塞别的
东西，要同时改两边的 `LoadHelpBoxGfx()` 调用。

---

## 9. 加新 UI / 改调色板前的检查清单

1. **先确定 screen kind**：主菜单（`unit_list_shown == FALSE`）、人物列表
   （`TRUE`）、物品屏、舍弃屏，可用的槽不一样（§3/§4）。
2. **别和每帧写入者抢颜色**：OBJ 6 色 5..14、OBJ 3 色 13/14、OBJ 2 色 13、
   BG 0 色 14 都有人每帧写（§5）。
3. **跨模块槽先查根文档**：BG 10..13 和 OBJ 12..15 是共享的；地图 OBJ 0..1
   别当成 prep 私有。
4. **新槽优先选**：
   - 主菜单：BG 6..9、OBJ 10（地图天气槽，prep 不画天气）、OBJ 15；OBJ 5 只在
     主菜单空着（物品屏是帮助框）；
   - 物品屏：OBJ 3/8/9（现在都空出来了）、BG 6..9；
   - 但都要先 grep 一遍 `OAM2_PAL` / `TILE_PAL_SAFE` / `TILEREF` 确认没有别人
     在读。
5. **改完要重装的地方**：如果是主菜单用，确认 `InitScreenExt()` 会写；
   如果只在某个子屏用，确认该子屏自己的 Init 会写，并且返回路径不会把它当
   必需槽。`InitScreenExt()` 与 `InitScreen()` 的差别见 §2.2。
6. **命名**：跨模块入口放 `include/prepscreen.h` 上半段；内部槽位加进
   `enum prepscreen_videoalloc`，并在本文档里补一行。
7. **验证**：
   ```bash
   export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
   export PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/devkitARM/bin:$PATH
   make all
   arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'   # 必须无输出
   ```
   画面/调色板需要实机或模拟器时，先按 `AGENTS.md` §4 问用户；可用
   `./tools/emu/prep-regress.sh dump --scenario S08 --frame <N>` 导出那帧的
   `pal.bin` 对值（导出的是 `0x05000000..0x05000400`）。

---

## 10. 代码索引

| 内容 | 位置 |
|---|---|
| 槽位常量 | `include/prepscreen.h:24-62` |
| `gPrepUiPal` / `SetupPrepUiPalette()` | `prep_utils.c:53-62` |
| 主菜单全量初始化 | `PrepMenu_InitScreen()` `prepmenu.c:715-741` |
| 主菜单公共初始化 | `PrepMenu_InitScreenExt()` `prepmenu.c:614-713` |
| 子屏返回分支 | `AtMenu_OnSubmenuEnd()` `prepmenu.c:1142-1184` |
| 物品子屏初始化 | `PrepSubItemScreen_Init()` `prep_subitemscreen.c:34-138` |
| 舍弃子屏初始化 | `PrepDiscard_Init()` `prep_subscreen_discard.c:67-136` |
| skill 面板提交条件 | `PrepSkill_ShowsLeftPanel()` `prep_skill.c:45-54` |
| 淡入淡出 | `prepscreen_disp.c:11-108` |
| 世界地图 sprite / 取色 | `prepscreen_disp.c:247-467` |
| 手 / PRESS START / 标题 | `prepscreen_disp.c:561-708` |
| 物品列表绘制（图标调色板） | `prep_subitemscreen_disp.c:125-143/542/580/678/709/840-851` |
| 滚动条 | `prep_menuscrollbar.c:151-165/255-262` |
| 独白背景 | `prep_bgscroll.c` |
| 绿字/文字调色板 | `src/Common/ui/text.c:92-99/647-653` |
| 帮助框调色板 | `src/Common/ui/helpbox_display.c:14-42` |
| 脸调色板 | `src/Common/talk/face.c:300-314/491-505` |
| 图标调色板 | `src/Common/icon/icon.c:177-184` |
| 系统物件 | `src/Common/map/bm.c:499-505` |
| 单位 sprite | `src/Common/unit/unitsprite.c:114-117` |
| soloanim 的复用 | `src/Common/unit/soloanim.c:336-349/378/389/422-434` |
| MSS 的 BG 10..13 | `src/Core/Statscreen/modern-screen/mss-prep.c:37` |

# Map 场景 OBJ 调色板布局

> 状态：一份现状记录，2026-12-04 根据当前代码整理。
> 范围：地图场景（地图操作，以及叠在地图上的覆盖层：光标、单位 sprite、脚底
> HP 条、状态图标、天气、陷阱、移动路线、战斗预测、帮助框、战技名块，还有从
> 地图菜单打开的全屏界面）。
> 不包含：全屏战斗动画（banim，见 `docs/banim-palettes.md`）、worldmap 和
> prep 专用界面（只在 §5 里列与地图共用的槽）。
>
> 相关文档：`docs/banim-palettes.md`（banim 侧同样格式的文档）、
> `src/Common/map-task/README.md`（HP 条/状态图标的 chr 与调色板）、
> `agent-guides/map-design/references/map-rendering.md`（BG 侧的地图渲染管线）、
> `docs/game-design/combat-art.md`（战技名块，本仓库新加的 OBJ 槽）。

---

## 0. 结论摘要

1. **OBJ 0 / 1 是一对**：`ApplySystemObjectsGraphics()` 一次把 `Pal_SystemObjects`
   的 **2 组**写进 OBJ 0 和 OBJ 1。OBJ 0 给光标、箭头、单位脚底 HP 条、UI 手指、
   帮助框小尾巴、小地图视口；OBJ 1 给状态图标、天气粒子（雪/雨/沙/雪暴）和 Mu
   的雾撞。两者都随地图加载一次，之后不还原。

2. **2 / 3 / 4 / 5 是分时复用的四个槽**，各自不止一个使用者：
   - 2 = 陷阱 fx ／ 回复杖的单位色 ／ 战斗预测的倍率箭头 ／ 教程高亮（金）；
   - 3 = 移动路线 ／ manim 命中 fx ／ 旋转箭头（config、unit list）／ manim 升级 3..5；
   - 4 = 字幕帮助 ／ manim 特效 ／ config 的数字 ／ manim 升级 3..5；
   - 5 = 帮助框（框 + 文字）／ Mu 淡入淡出 ／ unit list 名字框 ／ manim 升级 3..5。

3. **6..9 默认是四个脸槽**（`OBPAL_FACE_DEFAULT0..3`），但地图上还分时塞了别的：
   - 6 = 脸 0；本仓库战技名块的 A 提示也借它（icon palette 1，Hide 时还原）；
   - 7 = 脸 1；地图上没别的写入者，章开场淡出会顺手淡它；
   - 8 = 脸 2 ／ 地图 HP 数字 ／ 交易菜单名字框 ／ manim 特殊 Mu 8..9；
   - 9 = 脸 3 ／ 调试文字 ／ unit list 标题/光标/排序箭头 ／ manim 特殊 Mu ／
     战技名块的 SELECT 键帽。

4. **10 是天气专用**（云、火焰粒子），章开场/地图淡入淡出也会淡它。
   **11..15 是单位 sprite 调色板**（11 紫，只有 link arena 写；12 蓝 / 13 红 /
   14 绿 / 15 灰 由 `ApplyUnitSpritePalettes()` 一次写 4 组）。

5. **给地图上的新 OBJ UI 选槽**：目标选择期间 6..9 空闲（没有脸、没有 unit list、
   没有 manim、没有交易菜单），本仓库的战技名块用了 9（SELECT 键帽）和 6（config 那颗 A 提示）。
   **2 不能碰**（战斗预测的倍率箭头每帧在用），10 / 12..15 也不能碰。其余时段
   优先走 BG 图层，或按 §6 的时序表挑一个不冲突的槽。

6. **很多 sprite 只“读”不“写”调色板**：它们的颜色完全取决于当时槽里是哪组数据。
   本文的“写入者”列才是真正决定颜色的地方，改槽位前先把写入者找全。

---

## 1. 总布局

GBA 硬件调色板 512 字节：

```
0x000..0x1FF  BG  0..15   （每组 16 色，32 字节）
0x200..0x3FF  OBJ 0..15
```

本仓库用 `gPal[0x200]`（512 个 u16）同时覆盖两块（`include/hardware.h`）：

- `PAL_BG(n)`  = `gPal[n * 16]`
- `PAL_OBJ(n)` = `gPal[(n + 16) * 16]`
- `OBPAL_OFFSET(n)` = `PAL_OFFSET(0x10 + n)`，写 `gPal` 时用；
- `PAL_OBJ_COLOR(n, i)`、`ApplyObPalette(pal, n)`、`ApplyPalettes(pal, 0x10 + n, count)`
  是三种常见写法，效果都是往 OBJ 区写。
- `OAM2_PAL(n)` 只取低 4 位，所以 `OAM2_PAL(0x12)` 就是 OBJ pal 2；源码里
  混用 `OAM2_PAL(0x12)` 与 `OAM2_PAL(2)` 时不要被数字骗了。

语义常量都在 `include/constants/videoalloc_global.h`（OBJ 从 `OBPAL_SYSTEM_OBJECTS`
开始），status screen、unit list、worldmap、banim 另有自己的枚举，不要跨场景套用。

---

## 2. 地图场景槽位总表

| 槽 | 语义常量 | 地图上的用途 | 写入者 | 读取者（OAM2_PAL） | 生命周期 |
|---|---|---|---|---|---|
| 0 | `OBPAL_SYSTEM_OBJECTS` | 系统物件图第 1 组：光标、上/下箭头、UI 手指、帮助框小尾巴、单位脚底 HP 条、小地图视口 | `ApplySystemObjectsGraphics()`（`bm.c:503`，`Pal_SystemObjects` 共 2 组） | 光标 `bm.c:746/758/768/774`；`PutSysArrow` `bm.c:805`；帮助框 `helpbox.c:54`；HP 条 `map-task.c:266`；小地图视口 `minimap.c:752` | 进图加载一次；章开场/地图淡入淡出会淡 2 组 |
| 1 | `OBPAL_1` | 系统物件图第 2 组：状态图标（毒/睡/狂暴/沉默）、天气粒子（雪/雨/沙/雪暴）、Mu 雾撞 | 同上，`Pal_SystemObjects` 的第 2 组 | `map-task.c` 的状态图标 sprite 表；`bmio.c:352/435/494`（天气）；`mu.c:523`（雾撞） | 进图加载一次；和天气共用同一组颜色 |
| 2 | `OBPAL_TRAPFX` / `OBPAL_STATUSHEAL_UNITSPRITE` / `OBPAL_BATTLEPREVIEW_MULTIPLIERS` | 陷阱 fx；回复杖动画的单位色；战斗预测的倍率箭头；教程高亮 | `bmfx.c:1509/1535/1560/1633` 四种陷阱；`masseffect.c:244`；`battlepreview.c:331`；`eventfunctions.c:994`（`Pal_GoldHighlight`） | 陷阱 chr `OBCHR_TRAPFX`；回复杖单位 sprite；预测箭头 `battlepreview.c:412/419`；教程高亮 `eventfunctions.c:1011` | 按事件/动画临时写；教程和预测互不重叠 |
| 3 | `OBPAL_MOVEPATH` / `OBPAL_MANIM_HITFX` | 移动路线箭头；manim 命中 fx（`Pal_ManimRubble`）；旋转箭头（config、unit list）；manim 升级 3..5 | `movepath.c:208`；`manim.c:1316`；`config.c:394`（`UnpackUiVArrowGfx(0x80, 3)`）；`unitlistscreen.c:629`；`manim.c:3048` | 移动路线方块；manim；旋转箭头；升级数字 | 进入移动/攻击确认时写；离开后不还原 |
| 4 | `OBPAL_SUBTITLEHELP_TEXT` / `OBPAL_MANIM_EFFECT` | 事件字幕/帮助文字；manim 特效图标（毒/火把/狂暴/睡眠/沉默/解锁/星光）；config 的数字；manim 升级 3..5 | `subtitlehelp.c:48`；`manim.c` 各特效；`config.c:487`（`Pal_PlayRankTimeOBJ`）；`manim.c:3048` | 字幕精灵文字；manim；config 数字；升级数字 | 事件里写；config 打开时写；manim 每次写 |
| 5 | `OBPAL_HELPBOX_5` / `OBPAL_MU_FADE` | 帮助框（框 + 精灵文字）；Mu 淡入淡出；unit list 名字框；manim 升级 3..5 | `helpbox_display.c:39/41`（`LoadHelpBoxGfx`，默认 5）；`mu.c:957/1020/1068`；unit list 的名字框沿用打开它之前加载的 `Pal_HelpBox`；`manim.c:3048` | 帮助框 sprite；Mu；unit list 框；升级数字 | 打开帮助框/地图菜单时写；Mu 每个动作 |
| 6 | `OBPAL_FACE_DEFAULT0` | 脸槽 0；战技名块的 A 提示（本仓库） | `face.c:314`（`ApplyPalette(info->pal, 0x10 + 6)`）；`combat-art-box.c`（`ApplyIconPalette(1, 0x10 + 6)`） | 96x80 脸；战技 A 提示（`PutSysAButton(..., 6)`） | 显示脸时写；战技名块显示时写、Hide 时还原 |
| 7 | `OBPAL_FACE_DEFAULT1` / `OBPAL_7` | 脸槽 1；地图上没有别的常规写入者 | `face.c`；`bmfx.c:2052/2158` 的淡入淡出会淡它 | 96x80 脸 | 显示脸时写 |
| 8 | `OBPAL_FACE_DEFAULT2` / `OBPAL_MAPUI_8` / `OBPAL_TRADEMENU_8` / `OBPAL_MANIM_SPECIALMU` | 脸槽 2；地图 HP 数字；交易菜单名字框；manim 特殊 Mu 8..9 | `face.c`；`mapui.c:914`（把 `BGPAL_MAPUI_0` 复制到 OBJ 8）；`trademenu.c:186`；`manim.c` 的特殊 Mu | 96x80 脸；`OBCHR_MAPUI_NUMBERS` 数字；交易名字框；特殊 Mu | 进图时写 8；交易菜单/脸各自覆盖 |
| 9 | `OBPAL_FACE_DEFAULT3` / `OBPAL_DEBUGTEXT` / `OBPAL_MANIM_SPECIALMU` | 脸槽 3；调试文字；unit list 标题/光标/排序箭头；manim 特殊 Mu；战技名块的 SELECT 键帽 | `face.c`；`debugtext.c`（debug 构建）；`unitlistscreen.c:639`；`manim.c`；`combat-art-box.c`（`ApplyObPalette(Pal_CombatArtSelectButton, 9)`） | 96x80 脸；调试字；unit list 标题；战技 SELECT 键帽 | 脸/列表/战技名块互斥（不同时出现）；战技名块 Hide 时还原 |
| 10 | `OBPAL_10` | 天气：云、火焰粒子；章开场/地图淡入淡出 | `bmio.c:622`（`Pal_FlamesParticles`）、`bmio.c:752`（`Pal_CloudWeather`）；`bmfx.c:2050/2156` | 云 chr `0x12..`、火焰 chr `0x18..` | 天气章节初始化时写 |
| 11 | `OBPAL_UNITSPRITE_PURPLE` | link arena 的紫色单位 sprite | `unitsprite.c:119`（`BM_FLAG_LINKARENA`） | 紫色单位 sprite；sprite talk 的按键箭头也读 11（`talk.c:1177`，TODO 常量） | 章节切换/进图时写 |
| 12 | `OBPAL_UNITSPRITE_BLUE` | 蓝方单位 sprite | `ApplyUnitSpritePalettes()`（`unitsprite.c:116`，`Pal_UnitSprites` 4 组） | 地图单位 sprite、unit panel 里的小人、救出图标 | 章节切换、unit list、prep 等处重写 |
| 13 | `OBPAL_UNITSPRITE_RED` | 红方单位 | 同上 | 同上 | 同上 |
| 14 | `OBPAL_UNITSPRITE_GREEN` | 绿方单位 | 同上 | 同上 | 同上 |
| 15 | `OBPAL_UNITSPRITE_GRAY` | 灰方（其他 NPC） | 同上 | 同上 | 同上 |

`Pal_SystemObjects` 是「2 组」，`Pal_UnitSprites` 是「4 组」；见
`gamedata/ui/bmio/` 下的 `Img_SystemObjects*.gbapal` 与 `Img_UnitSprites*.gbapal`。

---

## 3. 重点槽位拆解

### 3.1 OBJ 0 / 1：系统物件是一对

`ApplySystemGraphics()`（地图初始化）：

```c
ResetText();
UnpackUiWindowFrameGraphics();
InitFaces();
InitIcons();
ApplyIconPalettes(BGPAL_ICONS);
ApplySystemObjectsGraphics();
```

最后一句：

```c
Decompress(Img_SystemObjects, gBuf);
Copy2dChr(gBuf, OBJ_VRAM0 + CHR_SIZE * OBCHR_SYSTEM_OBJECTS, 24, 4);
ApplyPalettes(Pal_SystemObjects, 0x10 + OBPAL_SYSTEM_OBJECTS, 2);
```

- OBJ 0 = `Pal_SystemObjects` 第 1 组：系统物件（光标、箭头）、HP 条、UI 手指、
  帮助框尾巴、小地图视口。注意 `PutUiHand` 里的手是 `Sprite_UiHand` + `oam2 = 0`，
  颜色直接来自这一组。
- OBJ 1 = 第 2 组：状态图标、天气粒子、Mu 雾撞。地图上这两组颜色都随地图加载，
  没有别的地方按需重写；天气和状态图标是**共用同一组颜色**，不是互相覆盖。
- 小地图的视口 sprite 用 pal 0、chr `0x28`；`minimap.c:731` 直接把 pal 0 的
  color `0x0E` 改成灰阶闪烁色，所以小地图会临时改这一组的一个颜色。
- 章开场淡入/淡出会 `ColFadeDirect` 这 2 组（`bmfx.c:2051/2157`）。

### 3.2 OBJ 2：地图上最“抢手”的槽

四个使用者，全靠时序错开：

| 使用者 | 写入 | sprite |
|---|---|---|
| 陷阱 | `bmfx.c:1509`（气）、`1535`（火）、`1560`（箭）、`1633`（枪） | `OBCHR_TRAPFX` 的动画帧 |
| 回复杖单位色 | `masseffect.c:244`（`OBPAL_STATUSHEAL_UNITSPRITE`） | 杖动画里被回复单位的 sprite |
| 战斗预测倍率箭头 | `battlepreview.c:331`（`Pal_BattlePreviewMultipliers`） | `OBCHR_BATTLEPREVIEW_MULTIPLIERS`（`0x2E8`） |
| 教程高亮 | `eventfunctions.c:994`（`Pal_GoldHighlight`）；闪烁在 `TutorialHighlight_SetFade()` 里直接改 `gPal + 0x12 * 0x10` | 系统物件 chr `0x22`，pal 2 |

**这是战技名块不能碰 2 的原因**：目标选择期间战斗预测面板一直开着，倍率箭头
每帧都在用 pal 2。战技名块最后选了 9（键帽）和 6（A 提示）。

### 3.3 OBJ 3 / 4 / 5：确认之后、banim 之前的动作层

- 3：`InitMovePath()` 写 `Pal_MovePath`（移动路线方块），manim 命中特效写
  `Pal_ManimRubble`；config 和 unit list 的旋转箭头也复用 `Pal_SpinningArrow`
  （`UnpackUiVArrowGfx(0x80, 3)`、`ApplyPalettes(Pal_SpinningArrow, 0x10 + 1, 3)`）。
- 4：事件字幕的精灵文字（`subtitlehelp.c`，`Pal_Text + 0x10`）、manim 的各种
  特效图标、config 的 OBJ 数字（`Pal_PlayRankTimeOBJ`）。
- 5：帮助框（`LoadHelpBoxGfx(NULL, -1)` → `OBPAL_HELPBOX_5`，框和文字都用这组）、
  Mu 的淡入淡出（`OBPAL_MU_FADE`）、unit list 的名字框（沿用打开它之前加载的
  `Pal_HelpBox`）。
- manim 升级的 3 组（`OBPAL_MANIM_LEVELUP = 3 .. 5`）会一次性把 3、4、5 都拿去做
  升级数字的循环色，所以 manim 升级期间不要假设这三个槽还是原来的内容。

### 3.4 OBJ 6..9：脸槽与分时复用

默认脸配置（`face.c:17`）是 4 个槽：

```c
struct FaceVramEnt CONST_DATA DefaultFaceConfig[FACE_SLOT_COUNT] =
{
    [0] = { OBCHR_FACE_DEFAULT0 * CHR_SIZE, OBPAL_FACE_DEFAULT0 },  /* 6 */
    [1] = { OBCHR_FACE_DEFAULT1 * CHR_SIZE, OBPAL_FACE_DEFAULT1 },  /* 7 */
    [2] = { OBCHR_FACE_DEFAULT2 * CHR_SIZE, OBPAL_FACE_DEFAULT2 },  /* 8 */
    [3] = { OBCHR_FACE_DEFAULT3 * CHR_SIZE, OBPAL_FACE_DEFAULT3 },  /* 9 */
};
```

地图对话里的 96x80 脸都用这套；`StartFace`/`PutFace` 会
`ApplyPalette(info->pal, 0x10 + palid)`。banim 的 fight event 会用另一套
（`OBCHR_BANIM_FACE` + `OBPAL_EFX_FACE`），不在地图字段里。

地图上 6..9 的其它占用：

- 6：本仓库战技名块的 A 提示（`ApplyIconPalette(1, 0x10 + 6)` + `PutSysAButton(..., 6)`）。
- 7：除了脸槽 1，地图上没有别的写入者；`bmfx.c` 的章开场淡出会淡 1 组。
- 8：地图 UI 的 HP 数字（`mapui.c:914` 把 `BGPAL_MAPUI_0` 复制到 OBJ 8）、交易
  菜单的名字框（`trademenu.c`）、manim 特殊 Mu 的 8..9。
- 9：unit list 的标题/光标/排序箭头（`unitlistscreen.c`）、调试文字
  （`debugtext.c`，debug 构建）、manim 特殊 Mu、战技名块的 SELECT 键帽
  （`combat-art-box.c`）。

**为什么战技名块可以安全用 9 / 6**：它只在目标选择里显示，那时没有脸、没有
unit list、没有交易菜单、没有 manim；8 则还被地图 UI 的数字读，所以没选 8。
7 虽然空着，但章开场淡出会碰它；名块最终用 9（`OBPAL_FACE_DEFAULT3`，SELECT
键帽）和 6（`OBPAL_FACE_DEFAULT0`，A 提示），和 `docs/game-design/combat-art.md` 的
记录一致。名块自己还会在第一次 `Show()` 前备份这两个槽、`Hide()` 时还原
（`box_save_pals()` / `box_restore_pals()`），所以连显示之后的残留污染也没有。

### 3.5 OBJ 10：天气

`bmio.c` 的天气初始化按 `gPlaySt.weather` 分支：

| 天气 | 粒子 chr | 调色板 |
|---|---|---|
| 雪 | 系统物件 chr 段 | `OBPAL_1`（`bmio.c:352`） |
| 雨 | 系统物件 chr `0x0A` | `OBPAL_1`（`Sprite_085C7C34` 里的 `OAM2_PAL(OBPAL_1)`） |
| 沙暴 | `OBCHR_SANDSTORM_PARTICLE` | `OBPAL_1`（`bmio.c:435`） |
| 雪暴 | `OBCHR_SNOWSTORM_PARTICLE` | `OBPAL_1`（`bmio.c:494`） |
| 火焰 | `OBCHR_SNOWSTORM_PARTICLE` | `OBPAL_10`（`bmio.c:622`） |
| 云 | `OBCHR_CLOUDS` | `OBPAL_10`（`bmio.c:752`） |
| 蓝（雾） | 无粒子，HBlank 渐变 | BG |

所以“天气”其实横跨两个槽：粒子用 1（和状态图标共用），云/火焰用 10。
天气章节里 1 和 10 都在用，**不要往这两个槽塞别的东西**。

### 3.6 OBJ 11..15：单位 sprite

`ApplyUnitSpritePalettes()`（`unitsprite.c:116`）：

```c
ApplyPalettes(Pal_UnitSprites, 0x10 + OBPAL_MAPSPRITES, 4);   /* 12..15 */
if ((gBmSt.flags & BM_FLAG_LINKARENA) != 0)
    ApplyPalette(Pal_UnitSpritesPurple, 0x10 + OBPAL_UNITSPRITE_PURPLE);  /* 11 */
```

- 12 蓝 / 13 红 / 14 绿 / 15 灰：地图单位 sprite、unit panel 的小人（BG 侧另有
  `BGPAL_MAPUI_CHIBI`，面板里的 HP 数字才是 OBJ 8）、救出图标。
- 11 紫：只有 link arena 会写；`talk.c:1177` 的 sprite talk 按键箭头也读
  `OAM2_PAL(11)`（TODO 常量），正常地图对话不会走到。
- Mu（地图上的魔法/杖演出）会把单位自己的调色板复制到 5 做淡入淡出
  （`mu.c:957` 起），所以 Mu 期间 5 里是“被复制过来的单位色”。

---

## 4. 地图上的覆盖层

| 覆盖层 | 主要文件 | 用到的 OBJ 调色板 | 说明 |
|---|---|---|---|
| 地图光标/箭头/手指 | `bm.c`、`ui.c` | 0 | 光标 4 种、上/下箭头、`PutUiHand`；都是系统物件 chr + pal 0 |
| 单位脚底 HP 条 / 状态图标 | `map-task.c` | 0（HP 条）、1（状态图标） | 见 `src/Common/map-task/README.md`；hp 条与天气的 chr 冲突是既有问题 |
| 天气 | `bmio.c` | 1、10 | 雪/雨/沙/雪暴 = 1；云/火焰 = 10 |
| 陷阱 | `bmfx.c` | 2 | 四种陷阱；与战斗预测/回复/教程共槽 |
| 移动路线 | `movepath.c` | 3 | 进移动确认时写 |
| 战斗预测 | `battlepreview.c` | 2 | 倍率箭头；每帧画，槽被占就会变色 |
| 帮助框 | `helpbox*.c` | 5（框 + 文字）、0（小尾巴） | 地图菜单、单位行动、R 描述都用它 |
| 战技名块 | `combat-art-box.c` | 9（SELECT 键帽）、6（A 提示） | 名字块本身是 BG；见 `docs/game-design/combat-art.md` |
| 字幕帮助 | `subtitlehelp.c` | 4 | 事件字幕/帮助文字 |
| 地图菜单（Select） | `mapmenu.c` | 0（手指）、5（帮助框） | 菜单框本身是 BG |
| unit list | `unitlistscreen.c` | 1..3（旋转箭头）、5（名字框）、9（标题/光标/排序箭头） | 全屏 BG + 少量 OBJ |
| 交易菜单 | `trademenu.c` | 8（名字框）、5（帮助框） | 全屏；8 与地图 HP 数字共槽 |
| config 画面 | `config.c` | 2（标题/A 提示/图标 palette 1）、3（旋转箭头）、4（`Pal_PlayRankTimeOBJ`） | 全屏；`CfObj_DrawAButton` 用 pal 2 画 A 提示 |
| 状态画面 | `statusscreen.c` | 3、4（OBJ sprite）、6（载入 icon palette 1） | 全屏；小脸是 BG 8/9；`OBPAL_STATSCREEN_*` 常量在 OBJ 代码里基本没被用 |

> 地图菜单和这些全屏界面打开时，地图本身被 BG 盖住（或锁住），所以它们覆盖
> 2/3/4/5/8/9 是安全的；真正要小心的是**在地图字段上同时出现的覆盖层**。

---

## 5. 冲突与共享规律

### 5.1 绝对不能动的槽（地图字段上每帧/常用）

| 槽 | 谁在用 | 后果 |
|---|---|---|
| 0 / 1 | 光标、HP 条、状态图标、天气、UI 手指 | 光标/血条/图标变色或花掉 |
| 2 | 战斗预测倍率箭头（目标选择时每帧） | 预测面板的 `+/-` 箭头变色 |
| 10 | 云/火焰天气 | 天气变色 |
| 12..15 | 所有单位 sprite | 整张地图的单位变色 |

### 5.2 分时复用的槽

| 槽 | 使用者 | 时序 |
|---|---|---|
| 2 | 陷阱 / 回复杖 / 战斗预测 / 教程高亮 | 陷阱在敌方/事件阶段；预测在玩家目标选择；回复在杖动画；教程在教程章节 |
| 3 | 移动路线 / manim 命中 / 旋转箭头 / manim 升级 | 移动确认 / 战斗演出 / 菜单 / 升级 |
| 4 | 字幕帮助 / manim 特效 / config 数字 | 事件 / 战斗演出 / config |
| 5 | 帮助框 / Mu / unit list 名字框 / manim 升级 | 随便开一个就会覆盖 |
| 6..9 | 脸 / 地图数字 / 交易 / unit list / manim / 调试 / 战技名块 | 见 §3.4 |

### 5.3 选槽口诀

1. 新 UI 在地图字段上**一直显示**？优先走 BG（地图 BG 的配色见
   `agent-guides/map-design/references/map-rendering.md`），不要占 OBJ 槽。
2. 只在**目标选择**期间显示？6..9 里挑（目标选择时没有脸/列表/交易/manim；
   9 已被战技名块用掉，6 也被 A 提示用掉，还可以选 7，但注意章开场淡出会碰它，
   见 §3.4）。
3. 只在**某个动作动画**里显示？跟着动作的时序表挑：移动确认用 3，manim 用
   3/4/5，杖/陷阱用 2。
4. 只在**全屏菜单**里显示？看菜单自己的枚举（status screen / unit list /
   trade 都有自己的常量），不要直接借用地图字段的槽号。

---

## 6. 相关文件与 grep 入口

| 内容 | 位置 |
|---|---|
| 系统物件加载（pal 0/1） | `src/Common/map/bm.c` 的 `ApplySystemObjectsGraphics()` |
| 光标/箭头/A 键 | `src/Common/map/bm.c` 的 `PutMapCursor()`、`PutSysArrow()`、`PutSysAButton()` |
| UI 手指 | `src/Common/ui/ui.c` 的 `PutUiHand()` / `PutFrozenUiHand()` |
| HP 条与状态图标 | `src/Common/map-task/map-task.c`、`src/Common/map-task/README.md` |
| 天气 | `src/Common/map/bmio.c` 的 `WeatherInit_*()` / `WeatherVBlank_*()` |
| 陷阱 | `src/Common/map/bmfx.c` 的 `StartGasTrapFx()` 等 |
| 移动路线 | `src/Common/map/movepath.c` 的 `InitMovePath()` |
| 战斗预测 | `src/Core/BattleSys/Source/battlepreview.c` 的 `BattlePreview_Init()` |
| 帮助框 | `src/Common/ui/helpbox_display.c` 的 `LoadHelpBoxGfx()` |
| 脸 | `src/Common/talk/face.c` 的 `DefaultFaceConfig` / `StartFace()` |
| 单位 sprite 调色板 | `src/Common/unit/unitsprite.c` 的 `ApplyUnitSpritePalettes()` |
| 战技名块（9 / 6） | `src/Core/CombatArt/combat-art-box.c`、`docs/game-design/combat-art.md` |
| 地图 UI 数字（8） | `src/Common/mapwork/mapui.c` 的 `DoStartMapUi()`（拷贝调色板）与 `UnitMapUiUpdate()`（画数字） |
| 交易名字框（8） | `src/Common/menu/trademenu.c` |
| unit list（1..3、5、9） | `src/Common/unit/unitlistscreen.c`、`include/unitlistscreen.h` |
| 状态画面（2/3/4） | `src/Common/menu/statusscreen.c`、`OBPAL_STATSCREEN_*` |
| config（2/3/4） | `src/Common/menu/config.c` 的 `Config_Init()` / `CfObj_Init()` |
| 教程高亮（2） | `src/Common/event/eventfunctions.c` 的 `TutorialHighlight_*()` |

常用 grep：

```sh
# 谁在读某个槽
grep -rn "OAM2_PAL(OBPAL_9)\|OAM2_PAL(9)" src --include=*.c
# 谁在写某个槽（三种写法）
grep -rn "ApplyPalette(.*0x10 *+ *9\|ApplyPalettes(.*0x10 *+ *9\|ApplyObPalette(.*, *9\|OBPAL_OFFSET(9)" src --include=*.c
# 全部 OBJ 常量
grep -n "OBPAL_" include/constants/videoalloc_global.h
```

> 注意 `.o` 文件也在 `src/` 里，grep 时加 `--include=*.c`，否则二进制会刷屏。

---

## 7. 已知问题 / 备注

- **HP 条与天气的 chr 冲突**（不是调色板问题）：血条 chr 落在天气会重写的
  `0x12..0x77` 段，有天气的章节血条会花；见 `src/Common/map-task/README.md` §5。
- **pal 7 的淡出**：`bmfx.c` 的章开场淡入淡出会淡 pal 7，但地图上正常没有别的
  写入者；如果以后要给 7 加东西，先确认这条淡出路径不会把它抹掉。
- **pal 2 的教程高亮**：`TutorialHighlight_Init()` 会写 `Pal_GoldHighlight`，
  并在 `TutorialHighlight_SetFade()` 里直接改 `gPal + 0x12 * 0x10`，所以教程
  章节里 2 的颜色是“金 + 白闪”，战斗预测/陷阱在这时不会同时跑。
- **debug 文字用 9**：debug 构建下 `DebugInitObj(..., OBPAL_DEBUGTEXT)` 会改
  pal 9 的前 3 个颜色；release 构建不受影响。
- 新增 OBJ 槽时，记得 `ApplyPalette` 的目标组号写 `0x10 + n` 或直接
  `ApplyObPalette(pal, n)`；写 `gPal` 时用 `OBPAL_OFFSET(n)`，不要手写
  `0x100 + n * 0x10`（两者等价但容易算错）。

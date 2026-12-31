# Modern Statscreen (mss) 工作笔记

本目录是 statscreen 的唯一实现：vanilla 版（`vanilla-screen/page*.c`、`misc.c`、
`source/pagetitle.c`、`statscreenfx.c` 及其 TSA）已经整个删除。地图菜单里的「状态」画面
（`statusscreen.c`）本来就不是 statscreen，已移到 `src/Common/menu/statusscreen.c`。
这份文档记录当前实现、测试方法、用户需求、已完成与待办，方便后续 agent 接手。

---

## 1. 文件结构

```
src/Core/Statscreen/modern-screen/
├── mss-core.c      入口 proc、初始化、每页独立的滑动 proc、sprites（页码/箭头/标题）
├── mss-prep.c      prep / unit list 变体：重建屏幕（InitBgs/窗口/OAM）、BG3 滚动背景、退场关屏
├── draw-pages.c    四页内容绘制（DUAL / PERSONAL / ITEMS / WEXP）+ 每页边框
├── mssfx.S         图形资源 incbin（TSA、UI 图、标题图、sprites 图）
└── README.md       本文件

contents/statscreen/Modern/
├── ModernStatScreen_UI.png       面板边框/填充 tile 图集（256x32；tile 13–20 为头像相框，21–24 为相框内卡纸，25/26 为装备行下划线（主体/收尾））
├── ModernStatScreen_UI2.png      statbar 图集
├── ModernStatScreen_Spirtes.png  页码/箭头/小图标（256x32）
├── ModernStatScreen_Titles.png   整词艺术字（16x384，SKILLS/ITEMS/SUPPORT/STATS/COMBAT/WEAPON）
├── ModernStatScreen_TitleLetters.png  旧版 8x16 字符集（A-Z + space），config=0 时使用
├── Tsa_Mss_Upper.c               Upper 面板 TSA（20x6）
├── Tsa_Mss_Left.c                Left 面板 TSA（20x14）
├── Tsa_Mss_Right.c               Right 面板 TSA（10x19）
├── Tsa_Mss_Dual.c                DUAL 页左面板 TSA（20x20）
└── Tsa_Mss_FaceFrame.c           头像相框 TSA（12x11，框体 8px 金色带）
```

`Tsa_Mss_*.c` 是数据源，`make` 会把它们编成 `.dmp` 再压成 `.dmp.lz`，由 `mssfx.S`
`.incbin` 进来。`.dmp*` 被 `contents/.gitignore` 忽略，Makefile 里给 `mssfx.o` 加了
对 `Tsa_Mss_*.c` 的生成依赖，clean 后能自动重建。

关键头文件：`include/statscreen.h`（`ProcMss`、`MssSlideState`、`TmBuff_Mss*`、videoalloc 常量、文本索引）。

---

## 2. 布局与渲染层

坐标单位是 tile（8x8）。有**两种布局**，每个页面选一种：

### 2.1 三面板布局（page 1..3）

| 面板 | 尺寸 | 位置 | 内容 |
|---|---|---|---|
| Upper | 20 x 6 | (0,0) | chibi、LV/HP、名字/职业 |
| Left | 20 x 14 | (0,6) | 技能、魔法、物品、支援（按页变化） |
| Right | 10 x 20 | (20,0) | Str/Mag/... 或战斗数值、武器经验 |

### 2.2 双面板布局（page 0）

没有 Upper，Left 拉满整个画面高度。左面板目前只放一张 80x72 的立绘，外面套一圈
相框，框下面再排角色描述：

| 面板 | 尺寸 | 位置 | 内容 |
|---|---|---|---|
| Left (Dual) | 20 x 20 | (0,0) | 80x72 立绘 + 12x11 相框 + 描述 |
| Right | 10 x 20 | (20,0) | Str/Mag/... |

`put_dual_page()` 用 `PutFace80x72_Core()` 把立绘画到 `TmBuff_MssD1` 的 `(2,2)`，占 10x9 tile。
滑入完成后，`mss_slide_idle()` 调用 `StartBgFaceEyeBlink()`，将眨眼绑定到 BG1 的实际显示位置。
切页、换人或退出时先调用 `EndBgFaceEyeBlink()`。离屏缓冲始终保留睁眼图，滑动时无需重新解压。
直接画到 BG 的界面可用 `PutFace80x72(parent, tm, fid, chr, pal)`，传 `NULL` 保持静态。

相框用 `Tsa_Mss_FaceFrame`，12x11，画在 `(1,1)`，**框在 BG0、立绘在 BG1**：BG0 优先级
更高，框带盖住立绘边界外侧的像素，不会压到人物。

> `TmApplyTsa()` 是**从最后一行往上画**的（见 `armfunc-asm.iwram.S`），所以 TSA 数组必须
> 倒序存放——第 0 行对应画面最底部。写正序数组会让整个框上下颠倒、四个角错位。

相框是 8px 金色带，正好占满整圈 tile：内缘落在立绘边界上，**贴着立绘的下、左、右**，
不留缝。框带从外到内（`d` 是到框外沿的距离）：

| 位置 | 索引 | 说明 |
|---|---|---|
| `d0` 外描边 | `8` | 深橄榄 |
| `d1` 亮金线 | `15` | 米白高光 |
| `d2` 暗缝 | `8` | 把外框线和编织带分开 |
| `d3..d5` 编织带 | `13` / `10` | 45° 斜纹，2px 一节，做金属拉丝质感 |
| `d6` 暗金 | `10` | 收边 |
| `d7` 内描边 | `8` | 贴着立绘 |

四角各一颗 5x5 菱形角花（`15` 芯、`13` 面、`8` 边）。8px 的带宽做不出参考图里那种
浮雕龙，现在用"斜纹 + 角花"顶替；要真龙得走 OAM sprite，或者把框加宽。

立绘是透明的 80x72 图，人物之外的像素会透出下面的卡纸。卡纸在 `put_dual_backdrop()`
里铺 tile 21–24（16x16 周期的浅色菱格），**只铺立绘那 10x9 tile**，
框外的面板保持 `Tsa_Mss_Dual` 的深蓝填充。

> 框带宽度是被 tile 网格锁死的：立绘 80x72 必须落在 8px 网格上、框是 12x11，
> 所以框带只能是 8px（贴住立绘）。想让框和立绘之间再留一圈卡纸，就得把框放大到
> 14x13，但垂直方向放不下（描述行会顶到面板底边框）。

> 金色和面板边框的蓝紫 `6/7/15/8` 是同一套 UI 调色板，但相框整体换成金色系，
> 让它从蓝色面板里跳出来，和标题的金色渐变呼应。

卡纸是**浅色菱格**（照 vanilla 面板底纹的做法）：底色 `1`（`#D5DEFF`），网格线 `2`（`#A4A4FF`），16x16 一个周期
（tile 21–24 拼 2x2）。卡纸铺在 D2，相框、立绘、描述分别压在 D0/D1 上。

### 2.3 TM buffer

每块面板三层 TM buffer：

- `TmBuff_MssU0/L0/R0` → BG0（文字）
- `TmBuff_MssU1/L1/R1` → BG1（statbar / gauge；ITEMS 页的装备行深红条也画在这里）
- `TmBuff_MssU2/L2/R2` → BG2（UI 边框、填充）
- `TmBuff_MssD0/D1/D2` → 双面板页的 Left；20 行，比三面板的 Left 高。D0 放相框和描述文字，
  D1 放立绘，D2 只在立绘下面铺卡纸（透过立绘透明区显示）

双面板页的 BG VRAM：立绘占 `BGCHR_MSS_FACE_BIG` 那块 90 tile（`0x4C00`），相框的 8 个 tile
画在 UI 图集的空闲位（tile 13–20），卡纸的 4 个 tile 用 tile 21–24。

滑动时 `slide_up/left/right`（三面板）或 `slide_dual_left` + `slide_right`（双面板）
把 buffer 的内容按列/行复制到 `gBg0Tm`/`gBg1Tm`/`gBg2Tm`。

OBJ 资源加载到 `OBJ_VRAM0`：

- `OBCHR_MSS_SPRITES = 0x5800 / 0x20`，palette `OBPAL_MSS_SPRITES = 2`（页码、箭头）
- `OBCHR_MSS_TITLES = 0x6800 / 0x20`，palette `OBPAL_MSS_TITLES = 3`（标题）

---

## 3. 滑动动画

### 3.1 slide proc

slide 流程不在主 proc 里内联，而是**每个布局各自一个 proc**（进入、换人、退出走这套）：

```c
static const struct ProcScr ProcScr_mss_slide_in[] = {
	PROC_CALL(mss_init_slide_unit_in),
	PROC_REPEAT(mss_loop_unit_slidein),
	PROC_END,
};
```

**翻页**用的是另一对 proc（`ProcScr_mss_slide_page_in/out`），因为翻页不换布局、
只换内容，四页可以共用同一套流程（见 3.3）。

主 proc 只做「按当前 page 选 proc → 起进程 → 等它结束」：

```c
PROC_LABEL(PL_MSS_SLIDE_PAGE),
	PROC_CALL(mss_begin_page_slide),      /* 决定哪些面板参与 */
	PROC_CALL(mss_spawn_page_slide_out),
	PROC_YIELD,          /* SpawnProcLocking 下一帧才生效，这里必须停一帧 */
	PROC_CALL(mss_apply_page),
	PROC_CALL(Mss_PreparePage),
	PROC_CALL(mss_spawn_page_slide_in),
	PROC_YIELD,
	PROC_GOTO(PL_MSS_IDLE),
```

`mss_spawn_slide_*()` 用 `SpawnProcLocking()`：它给子 proc 打 blocking 标记、给父 proc
`proc_lock_cnt++`，子 proc `Proc_End` 时自动 `--`，父 proc 的脚本在这期间完全停摆。

> `PROC_CALL(spawn)` 之后**必须**跟一个 `PROC_YIELD`。`StepProcScr` 在 `PROC_CALL`
> 之后不会停，会在同一帧继续执行下一条命令；少了 YIELD 就会在滑出刚开始时把
> `mss_end()` / `mss_slide_idle()` 提前跑掉，表现为换人时面板丢失混合、背景变成一块纯色。

进入 / 换人 / 退出时按 `proc->page` 选 proc：

```c
if (proc->page == 0)
	return ProcScr_mss_slide_dual_in;   /* 双面板：只驱动左右两块 */

return ProcScr_mss_slide_in;            /* 三面板 */
```

加新布局时：写自己的 ProcScr + init/loop，在这几个函数里按 page 返回即可，
不用动主流程。

### 3.2 时序

`struct MssSlideState`（`include/statscreen.h`）保存每块面板自己的状态：

```c
i16 step;    // current slide step in tiles
i16 delay;   // frames to wait before sliding (stagger)
i16 clock;   // frames elapsed since the slide started
i16 length;  // total slide duration in frames
```

`mss_slide_tick()` 用 16 段 ease-out 表推进（`s_mss_ease_out`），每块独立计时。
`mss_init_slide_*` 设置每块的 delay / length：

| 场景 | Upper | Right | Left |
|---|---|---|---|
| unit / entry out | 0 / 8 | 2 / 10 | 4 / 12 |
| unit / entry in | 4 / 8 | 8 / 10 | 0 / 12 |
| page out | 0 / 8 | 2 / 10 | 4 / 12 |
| page in | 4 / 8 | 6 / 10 | 0 / 12 |

（翻页时 Upper 只在换页涉及 page 0 时参与，见 3.3。）

双面板（page 0）只列左右两块：

| 场景 | Right | Left (Dual) |
|---|---|---|
| out | 2 / 10 | 0 / 12 |
| in | 6 / 10 | 0 / 12 |

方向：Upper 从上、Left 从左、Right 从右；OUT 时反向飞出。

翻页时 Upper 只在换页涉及 page 0 时参与：page 1..3 之间它是同一个东西，直接原地重画；
page 0 没有 Upper。涉及 page 0 时 Upper 单独垂直滑（`0 -> 1` 从上落下、`1 -> 0` 向上飞出），
Left 仍水平滑，两者各飞各的，不合成整块（见 3.3）。

滑出结束后才调用 `Mss_PreparePage()` 生成新页，再滑入。

### 3.3 翻页只动「内容真的变了」的面板

四页的面板结构其实只有两处差异：

| | 左半屏（x 0..159） | 右栏（x 160..239） |
|---|---|---|
| page 0 | 一块 20x20（立绘） | Str/Mag/... |
| page 1 | Upper 20x6 + Left 20x14 | Str/Mag/... |
| page 2 | Upper 20x6 + Left 20x14 | 战斗数值 |
| page 3 | Upper 20x6 + Left 20x14 | 武器经验 |

所以翻页时：

- **右栏**只有内容变了才滑：page 0 和 page 1 都是 `put_rpage1()`，`0 <-> 1` 时右栏原地不动
  （页码/箭头/STATS 标题也跟着不动，页码在换页那一帧直接跳）。
  `mss_right_panel_kind()` 给每页一个「右栏内容种类」，两边种类相同就不滑。
- **Upper** 只出现在 page 1..3，且三页完全一样，所以 `1 <-> 2 <-> 3` 之间 Upper 原地重画。
  换页涉及 page 0 时必须滑：`0 -> 1` 从上往下落入，`1 -> 0` 向上飞出（`slide_up()`）。
- **左半屏**每页都不同，永远滑。page 0 用 `slide_dual_left()` 把 20x20 立绘块水平滑；
  page 1..3 用 `slide_left()` 滑 20x14 左栏。Upper 不参与，两块各自独立飞。
- 不滑的面板每帧照常 `TmFill` + 按 `MSS_SLIDE_NONE` 原地重画（`mss_page_slide_frame()`）。

`mss_begin_page_slide()` 在起滑出 proc 之前根据 `page` / `page_to_change` 设置
`s_mss_left_block` 和 `s_mss_right_slides`；`mss_page_slide_frame()` 再按
`s_mss_left_block && page != 0` 决定 Upper 是否参与。OBJ 里只有右标题还读
`s_mss_right_slides`：右栏不动时标题的 `rx` 不加偏移；页码和箭头不读偏移，
永远留在原地（见「页码与箭头」）。

> 右栏不再滑出以后，准备新页那一帧（`Mss_PreparePage()` 里的 `ResetTextFont()` +
> `InitTextList()`）会清掉字形槽，所以做了三件事：
>
> - **每页 text 列表总格数固定**（`MSS_TEXT_PAGE_SLOTS = 90`，加上上栏共用的 14 格 = 104）。
>   特殊字符（数字、LV/HP 图标等）是「首次用到时才编号」，编号从最后一个预留槽开始，
>   所以只要总格数一致，上栏和右栏的标签/数字在每一页都落在相同的字形槽里。各页末尾用
>   `MSS_TEXT_PAD` 补齐到 90 格；page 0 和 page 1 还要求 8 个属性标签排在最前面、顺序和
>   宽度完全一致（page 0 的 3 行描述放在标签后面）。
> - page 0 虽然不画上栏，仍在 `put_dual_page()` 里调一次 `put_upage()`（画进不用的 U
>   buffer），让特殊字符的「首次使用」顺序和 page 1 一致。
> - `Mss_PreparePage()` 在 `Mss_InitPageText()` 之后立刻重画共用面板（右栏标签、上栏
>   文字），并且 `put_upage()` 把最慢的 chibi 解压放到最后，把「清空 → 重画」的窗口压到
>   最小。
>
> 即使这样，GBA 的扫描线仍可能在极端情况下撞进这个窗口：换页那一帧偶发一个 8x16 的
> 字形没来及重画（例如职业名 `Lord` 少两个字）。这是同帧内改字形 VRAM 的固有限制，
> 只有把准备过程挪进 VBlank 才能彻底消掉（代价是整帧停顿）。

### 页码与箭头

页码（`1/4` 那三格，x=185/193/202, y=150）和左右箭头（x=175/212, y=147）都是**固定读位**：
翻页时原地不动，不跟 Right 面板飞出/飞入；只有 `mss_apply_page()` 那一帧把页码数字换成新页。
这样 page 1↔2/3 切页时右下角不会闪一下，箭头也不再瞬移。

原来这两块跟着 `slide_r.step` 位移（`mss_page_slide_offset()`），现在该函数已删除；
右栏的滑动只影响面板内容和右标题。

`ProcMss.page_to_change` 记录目标页，滑出结束、重画之前由 `mss_apply_page()` 才真正写回 `page`，
所以右下角看到的页码在面板滑出时还是旧页，滑入时已经是新页。

---

## 4. 标题 sprite

标题不再用 BG 文字，而是图片 + OAM。两套方案由 `include/configs/configs.h` 里的宏切换：

```c
/* 1 = 整词艺术字；0 = 旧版 8x16 字符集逐字母 */
#define CONFIG_MSS_TITLE_WHOLE_WORD 1
```

### 4.1 整词艺术字（默认）

- `ModernStatScreen_Titles.png`：16x384，六行整词图，顺序 `SKILLS / ITEMS / SUPPORT / STATS / COMBAT / WEAPON`。
- 每个词是 64x16 的艺术字，拆成 4x2 个 **16x8** chunk；每个 chunk = 2 个 tile，所以每个词 16 tile，六词共 96 tile。
- 字形使用 DejaVu Serif Condensed Bold Italic，1px 深棕描边，主体按 y 映射到调色板 `2..12` 的 11 级渐变。
- `mss_put_title_word()` 用 8 个 `Sprite_16x8` 拼出整词：

```c
for (row = 0; row < 2; row++)
    for (col = 0; col < 4; col++)
        PutSprite(1, x + col * 16, y + row * 8, Sprite_16x8,
            base + (row * 4 + col) * 2);
```

> 不要改用 32x16、64x32 这类大 OAM。这个 OBJ tile 布局下它们的跨行 tile 顺序和 64x16 图不一致，会把相邻词也读进来。16x8 条带最稳，同时仍然是一整词的图，不是逐字母画。

### 4.2 旧版字符集（`CONFIG_MSS_TITLE_WHOLE_WORD = 0`）

- `ModernStatScreen_TitleLetters.png`：8x432，顺序 A-Z + 空格，每个字母 8x16。
- 每字符画两个 8x8 sprite：

```c
PutSprite(1, x + i * 8, y,     Sprite_8x8, oam2 + idx * 2);
PutSprite(1, x + i * 8, y + 8, Sprite_8x8, oam2 + idx * 2 + 1);
```

- 词表：Left `SKILLS / ITEMS / SUPPORT`，Right `STATS / COMBAT / WEAPON`。

两套图都在 `mssfx.S` 里各有一份 `Img_*` / `Pal_*`，`mss_sprites_init()` 按宏选择加载；OAM 绘制也按宏选择 `mss_put_title_word()` 的实现。

标题 x 跟随 `slide_l.step` / `slide_r.step`，翻页时跟面板一起飞。

> 注意：`slide_left()` 内部的 step 是**半宽（0~10）**，换算成像素要用 `step * 16`。
> 这里之前写成 `(MSS_L_WIDTH - step) * 8`，step 走到 10 时标题还在 `x = -72`，
> 看起来就是“切换完成后才突然出现”。正确写法：
>
> ```c
> lx -= mss->slide_l.step * 16;                        // OUT
> lx -= (MSS_L_WIDTH - mss->slide_l.step * 2) * 8;     // IN
> ```

标题位置：Left `(8, 44)`，Right `(168, 4)`。标题高 16px，会轻微压到 `Skills:` / `Str` 顶部约 4px（用户确认可以接受）。

### 4.1 调色板渐变

标题使用专用 OBJ pal bank `OBPAL_MSS_TITLES = 3`。字符图主体使用索引 `2..12`，每个字符按 y 映射成完整的 11 级纵向渐变。

`mss_update_title_palette` 直接复用 vanilla statscreen 页面标题的 11 色滑动窗口：

```c
int color_num = (GetGameTime() / 4) & 0x3F;

CpuCopy16(
    gpPal_StatscreenPageNameFlashing + color_num,
    gPal + (0x10 + OBPAL_MSS_TITLES) * 0x10 + 2,
    sizeof(u16) * 11);
```

标题主体索引 `2..12` 对应窗口里的 11 个颜色，颜色依次经过白、金、粉、青，和 vanilla 页面标题的金属高光一致。

---

## 5. 当前内容布局

标题是 OAM，不占 BG 内容行；每页下面按**实机画面**画一张 60 列 x 20 行的图，
**2 个字符宽 = 1 个 tile（8x8 px），1 行 = 1 个 tile 高**，所以整体是接近实机的 3:2，不会显瘦。
横轴那行数字是 tile 的 x（0..29），和 `gBg0Tm` / `gBg1Tm` / `gBg2Tm` 的坐标一一对应，
左右面板分别从 `x=0` 和 `x=20` 起。图里出现的每一行都是真的会画出来的内容，不用省略号。

图例：

- `+ - |`：面板边框；Page 0 的内框是 80x72 立绘 + 12x11 相框，Page 1..3 左上角的内框是 chibi（32x32）
- `[  ]`：16x16 图标（占 2x2 tile，画成 4 个字符宽）
- `######`：statbar / 武器经验条（画在 BG1，占 statbar 那一行）
- `NAME` / `CLASS` / `STATUS` / `ITEM` / `ALLY`：文本占位符，实际内容随单位变化
- **文字是 8x16，占上下两行 tile**，图里只画在上面那一行；所以隔行看起来是空白，实际是那一行文字的下半截
- 图里的文字一律用英文：中日文是双宽字符，在等宽字体下会把对齐撑坏

### 5.1 Page 0（DUAL，双面板）

```
    001122334455667788990011223344556677889900112233445566778899
 0  +--------------------------------------++------------------+
 1  | +----------------------+Cond         ||                  |
 2  | |                      |             || Str     12       |
 3  | |                      |STATUS       ||     ############ |
 4  | |                      |             || Mag     12       |
 5  | |   PORTRAIT           |Affin        ||     ############ |
 6  | |                      |             || Skl     12       |
 7  | |                      |[  ]ICE      ||     ############ |
 8  | |                      |             || Spd     12       |
 9  | |                      |Sup     B    ||     ############ |
10  | |                      |             || Def     12       |
11  | +----------------------+             ||     ############ |
12  |   LV  12  E 45         NAME          || Res     12       |
13  |                                      ||     ############ |
14  |   HP  32  / 40         CLASS         || Lck     12       |
15  |                                      ||     ############ |
16  |   MP  --  / --                       || Mov     12       |
17  |                                      ||     ############ |
18  |                                      ||                  |
19  +--------------------------------------++------------------+
```

- Left（20x20）：80x72 立绘在 `(2,2)`，外面 12x11 相框在 `(1,1)`；相框与立绘之间是
  浅色菱格卡纸（16x16 周期，tile 21–24，只铺在立绘那 10x9 tile 下面；人物之外的透明像素
  会透出卡纸）。框带 8px，内缘正好贴在立绘边界上，框外面板保持深蓝。
- 相框右侧竖条 `x=13..18` 放 page 1 没有的字段，**标签和值要隔 2 个 tile**（8x16 文字占两行，
  只隔 1 格会上下重叠成一团）：`Cond` + 状态名（y=1/3）、`Affin` + 属性图标/名字（y=5/7）、
  `Sup` + 已达成的最高支援等级（y=9，用 `GetSupportLevelSpecialChar()`）。
  属性图标属于 icon palette 1（`gpPal_Icons[1]`）。mss 的图标只占 `BGPAL_MSS_ICON` 一个 bank，
  里面装哪套 palette 由 `mss_page_uses_icon_pal1()` 按页决定（page 0/3 装 1，page 1/2 装 0），
  画图标时统一用 `BGPAL_MSS_ICON`。
  `PutIcon()` 画的是 **16x16（2x2 格）**，不是 8x8，所以图标在 x=13..14，属性名必须从 x=15 起
  （slot 4 格），否则字会压到图标右半边。
- 相框下方分左/右两块：
  - 左栏：`Lv n` + `E n`（y=12）、`HP a/b`（y=14）、`MP a/b`（y=16）。
    三行的标签占 `x=2..3`（`TEXT_SPECIAL_LV_A/B`、`HP_A/B` 这两个 8x16 图形，MP 是普通文字
    "MP"，槽位 2 格），数值的**个位在 x=5**、斜杠在 x=6、右边的值个位在 x=8；
    `PutNumberOrBlank()` 从个位往左写，最多两位数，HP（≤80）和 MP（≤99）都不会溢出。
  - 右栏 `x=9..18`：名字（y=12）、职业（y=14），各占 **10 格 slot**，用
    `GetStringTextCenteredPos(8 * 10, str)` 在 80px 区域内**水平居中**；
    `PutText()` 会把整个 slot 的格子都写一遍，所以 slot 的左边缘固定在 x=9，居中只改像素偏移。
  - `Con` / `Aid` 已从这一页移除。
- **MP 已接上**：`GetUnitCurrentMp()` / `GetUnitMaxMp()`，上限来自
  `gClassMaxMpConfigTable[jid].mp` + 角色修正 `gUnitMaxStatusConfigTable[pid].mp`，
  夹在 `0..UNIT_MP_MAX`（99；SUS 已改成整字节存 MP，99 是状态栏两位数字的上限）；
  MP 只是法力池上限，不参与成长/升级。槽位 `MSS_TEXT_DUAL_MP_LBL` 宽度 2。
- **帮助框（R）**：`mss-help.c` 里按页各排了一张 `HelpBoxInfo` 表（page 0 / 2 / 3，page 1 还没做），
  R 打开、方向键在各字段间移动、B/R 关闭；打开时 `StartMovingHelpBox()` 会锁住 mss 主 proc，
  所以框没收起之前不会翻页/换人。手型光标和框都是 OAM：进 R 时先 `ApplySystemObjectsGraphics()`
  （OBJ chr 0 / palette 0..1，手）再 `LoadHelpBoxGfx()`（OBJ chr 0x180 / palette 5，框 + 文字），
  和 mss 的 0x2C0 / 0x340 精灵图不冲突。名字和职业各占 10 格 slot、文字居中，所以两者的帮助项
  都把光标点放在槽位中心 `x=112`，而不是槽位左边缘。`Name` 的帮助内容是角色描述
  （`pinfo->msg_desc`），`character_desc.txt` 写实之前会是占位文本；立绘单独没有项。
  `Sup` 和 `MP` 的说明是新加的消息（`MSG_MSS_HELP_SUPPORT` / `MSG_MSS_HELP_MP`，
  见 `texts/misc/mss_helpbox.txt`）。其他页的帮助项见 5.3 / 5.4。
- 这些内容全部画进 `TmBuff_MssD0`，翻页/换人时跟 `slide_dual_left()` 整块滑，不单独动。
- 角色描述（`pinfo->msg_desc`）**暂时不显示**：`texts/gamedata/character_desc.txt` 还是占位符，
  代码里留了 `MSS_TEXT_DUAL_*` 的槽位，等文本写好再决定往哪儿塞。
- Right：`Str/Mag/Skl/Spd/Def/Res/Lck/Mov`，y=2,4,...,16（与 PERSONAL 页共用同一段绘制）。
  标签颜色跟随角色成长率：`GetGrowthTextColor()` 把成长率分成 5 段
  （<10 红、10..19 橙、20..29 黄、30..44 浅绿、45+ 绿；阈值按 `gameinfo/pinfo.c`
  的成长率分布取的，中位数只有 25，等分 20 一档会让绝大多数标签都是红/橙），
  画在 `BGPAL_MSS_GROWTH_TEXT`（bank 5）里的专用 5 档调色板 `s_mss_growth_text_pal[]` 上；
  `Mov` 没有成长率，保持金色。绘制走 `PutDrawTextInBank()`，它只把 `gActiveFont->tileref`
  的 bank 位换成目标 bank（`PutText()` / `PutSpecialChar()` 都从这个 tilerref 组 tilemap 条目），
  所以画完成长标签必须紧跟一句 `ResetActiveFontPal()` 把字体还原到普通文字 bank，
  否则同一页随后画的数值（`put_rpage1_stats()`）会跟着染成成长色。
  `Mss_PreparePage()` 开头也会重置一次，保证每页都从普通 bank 开始。
- 这一页**不放左侧标题**：左面板顶到画面最上沿，标题会压内容；只有右侧 `STATS`。

### 5.2 Page 1（PERSONAL，三面板）

```
    001122334455667788990011223344556677889900112233445566778899
 0  +--------------------------------------++------------------+
 1  | +------+Lv  12  E 45  NAME           ||                  |
 2  | | CH   |                             || Str     12       |
 3  | | IB   |HP  32  / 40  CLASS          ||     ############ |
 4  | +------+                             || Mag     12       |
 5  +--------------------------------------+|     ############ |
 6  +--------------------------------------+| Skl     12       |
 7  | Skills:                              ||     ############ |
 8  |                                      || Spd     12       |
 9  | [  ]SKILL A                          ||     ############ |
10  |                                      || Def     12       |
11  | [  ]SKILL B                          ||     ############ |
12  |                                      || Res     12       |
13  | [  ]SKILL C                          ||     ############ |
14  |                                      || Lck     12       |
15  |                                      ||     ############ |
16  |                                      || Mov     12       |
17  |                                      ||     ############ |
18  |                                      ||                  |
19  +--------------------------------------++------------------+
```

- Upper（20x6）：chibi 32x32（4x4 tile）在 `(1,1)`；`Lv n` + `Exp n` 在 y=1、`HP a/b` 在 y=3
  （图标从 x=5 起，数字按个位往左画）；名字/职业在 x=12 起的两行（`(12,1)` / `(12,3)`）。
- Left（20x14，绝对 y=6..19）：`Skills:` 在 y=7，下面按技能数量自适应：
  - 0 个：灰色 `No skills`（y=9），不再留一整块空白；
  - 1..3 个：每行一个 `[icon] 技能名`（y=9/11/13，图标 16x16 在 x=1..2，名字从 x=3 起，slot 16 格）；
  - 4 个以上：只画图标，每行 9 个（x=1,3,...,17）、共 5 行（y=9..17），最多 45 个。
  技能名 width 超过 slot（128px）时不画名字、只留图标，避免 `PutText()` 写进相邻 slot 的字形。
  代码里的 `MSS_LPAGE1_NAME_ROWS` / `MSS_LPAGE1_ICON_COLS` / `MSS_LPAGE1_ICON_ROWS` 控制这三个阈值。
- **`B.Magic` 这栏暂时不显示**：它的语义属于 cskillsys 移植（还没做），没有数据源，
  画出来只会是一个永远空的标签。等移植落地后，在 `put_lpage1()` 里加列表并重新分配
  `y` 区间（面板共 6 个文字行位）即可。
- Right：`Str/Mag/Skl/Spd/Def/Res/Lck/Mov`，y=2,4,...,16；标签按成长率着色，见 page 0 的说明。

### 5.3 Page 2（ITEMS）

```
    001122334455667788990011223344556677889900112233445566778899
 0  +--------------------------------------++------------------+
 1  | +------+Lv  12  E 45  NAME           ||                  |
 2  | | CH   |                             || Attack      12   |
 3  | | IB   |HP  32  / 40  CLASS          ||                  |
 4  | +------+                             || Hit         12   |
 5  +--------------------------------------+|                  |
 6  +--------------------------------------+| Crit        12   |
 7  |                                      ||                  |
 8  |   [  ]ITEM            12/20     E    || Avoid       12   |
 9  |                                      ||                  |
10  |   [  ]ITEM            12/20     E    || Dodge       12   |
11  |                                      ||                  |
12  |   [  ]ITEM            12/20     E    || Silenc      12   |
13  |                                      ||                  |
14  |   [  ]ITEM            12/20     E    || Range       12   |
15  |                                      ||                  |
16  | Rk B Wgt8 Rng1-2                     || AS          12   |
17  |                                      ||                  |
18  |                                      ||                  |
19  +--------------------------------------++------------------+
```

- Left：物品行从 y=8 起、步进 2，每行 16x16 图标在 x=2、名字在 x=4、耐久 `12/20` 从 x=12 起；
  装备中的物品在 x=17 显示白色 `E`，该行文字底部有一条金色下划线（末端收细）。
- 物品少于 5 件时只画 4 行，最后一行（y=16）让给装备武器摘要 `Rank / Wgt / Rng`；
  满 5 件时 5 行全画，不显示摘要（上图是"4 件 + 摘要"的情况）。
- 空槽显示灰色 `---` 和 `--/--`。
- Right：`Attack/Hit/Crit/Avoid/Dodge/Silenc/Range/AS`，y=2,4,...,16，数值右对齐到 x=28。
  > 数值个位落在 x=8、十位在 x=7，标签最多只能占到 x=6，所以 `Silencer` 缩成 6 格的
  > `Silenc`。slot 宽度仍是 5 格，多出的 1 个字形会落进后面 `Range` 槽、被它的绘制覆盖
  > （和 `Attack` 6 字符 / 4 格、`Crit` 4 字符 / 3 格的现状一致）。
- 帮助框（R）：物品行按槽位索引取物品说明；光标带 `redirect`，会跳过空槽——沿移动方向
  找下一个有物品的槽，找不到再往回找，整包空物品就跳到战斗列（`Attack`），所以光标不会停在
  空白行或装备摘要行上（`populate` 里仍有 `MSG_66D` 兜底）。左右跨列按屏幕高度对齐：
  物品行 ↔ 同一高度的战斗数值（`ITEM0↔Avoid`、`ITEM1↔Dodge`、`ITEM2↔Silenc`、
  `ITEM3↔Range`、`ITEM4↔AS`），战斗列上方三行（Attack/Hit/Crit）向左落到 `ITEM0`，
  所以从任意一侧按左右都能换列。右栏战斗数值用
  `MSG_597/598/59A/59B/599`，`Dodge`、`Silencer`、`AS` 三条是新加的
  （`MSG_MSS_HELP_DODGE` / `_SILENCER` / `_AS`，见 `texts/misc/mss_helpbox.txt`）。
  上方共用的 Lv/Exp/HP/名字/职业也在表里；装备摘要行（`Rank / Wgt / Rng`）暂时没有帮助项。

### 5.4 Page 3（WEXP）

```
    001122334455667788990011223344556677889900112233445566778899
 0  +--------------------------------------++------------------+
 1  | +------+Lv  12  E 45  NAME           ||                  |
 2  | | CH   |                             || [  ]      B      |
 3  | | IB   |HP  32  / 40  CLASS          ||       ########## |
 4  | +------+                             || [  ]      B      |
 5  +--------------------------------------+|       ########## |
 6  +--------------------------------------+| [  ]      B      |
 7  |                                      ||       ########## |
 8  | [  ]  ALLY                B          || [  ]      B      |
 9  |                                      ||       ########## |
10  | [  ]  ALLY                B          || [  ]      B      |
11  |                                      ||       ########## |
12  | [  ]  ALLY                B          || [  ]      B      |
13  |                                      ||       ########## |
14  | [  ]  ALLY                B          || [  ]      B      |
15  |                                      ||       ########## |
16  | [  ]  ALLY                B          || [  ]      B      |
17  |                                      ||       ########## |
18  |                                      ||                  |
19  +--------------------------------------++------------------+
```

- Left：支援候选列表，行从 y=8 起、步进 2，最多 5 行；属性图标 16x16 在 x=1，名字在 x=4，
  等级字母（`C/B/A`，未建立显示 `-`）在 x=14。已建立支援按等级排在前面；
  没有支援信息时显示 `No supports`。
- Right：8 个武器经验条，行从 y=2 起、步进 2；武器图标 16x16 在 x=21，等级字母在 x=26，
  经验条在 x=24 起、宽 5 格、画在下一行（y+1）。
- 帮助框（R）：5 个支援行共用支援等级说明（`MSG_MSS_HELP_SUPPORT`）；光标带 `redirect`，
  按实际画出的行数（有对象的候选数，上限 5）跳过不存在的行，落在最后一个有效行上；一个支援
  都没有时跳到武器列（`剑`）。左右跨列同样按屏幕高度对齐：支援行 ↔ 同高度的武器行
  （`SUP0↔弓`、`SUP1↔理`、`SUP2↔光`、`SUP3↔闇`、`SUP4↔杖`），武器列上方三行
  （剑/枪/斧）向左落到 `SUP0`。右栏 8 个武器行用 vanilla 的熟练度文本 `MSG_62D..634`
  （`ITEM_KIND_STAFF` ↔ `MSG_631`、`ITEM_KIND_ELDER` ↔ `MSG_634`，按 FE6 文本内容映射，
  不要抄 vanilla 那张 FE8 的表）；上方共用的 Lv/Exp/HP/名字/职业同样在表里。

标题 sprite 的 y 比内容高（Left 44、Right 4），只压面板顶部边框/接缝，不占内容行。

---

## 6. 构建

环境（远程 Linux）：

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=/opt/devkitpro/devkitARM
export PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/devkitARM/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin

cd /home/mokha/fe6-rebuild
make -j16 fe6re.elf
arm-none-eabi-objcopy --strip-debug -O binary fe6re.elf fe6re.gba
gbafix fe6re.gba -tfe6re -c0000 -m00
python3 tools/scripts/elf2sym.py fe6re.elf | python3 tools/scripts/sym_modify.py > fe6re.sym
```

`gbafix` 需要显式在 PATH 里，否则 Makefile 的 `.gba` 规则会报 `gbafix: Not a directory`。
PNG → `.4bpp` / `.gbapal` / `.lz` 由 Makefile 自动生成，不要提交这些生成物，只提交 PNG。

快速回归：

```bash
./tools/emu/testmenu-tests.sh
# 旧套件（迁移中）：
# ./tools/emu/legacy/run-tests.sh --quick
```

---

## 7. 测试方法（进 modern statscreen）

### 7.1 关键点

- 有两个顶层脚本，区别只在「谁拥有这块屏幕」：
  - **`ProcScr_modern_statscreen`**（`StartModernStatScreen`）：playerphase / prep map 按 R。
    地图已经提供显示状态和背景；换人时滑出后跟随地图相机和光标，再重新进 `PL_MSS_START`；
    退场由调用方重建地图。
  - **`ProcScr_modern_prep_statscreen`**（`StartModernPrepStatScreen`）：prep 菜单的 STATUS /
    单位列表按 R。屏幕由 `mss-prep.c` 整个重建（`InitBgs(NULL)` + 窗口/OAM/display + BG3
    滚动背景）；换人不碰相机、不重建 gfx，走「全部面板滑出 → 准备 → 滑入」；退场关显示等
    调用方自己重画。
- 两个脚本定义**同名 label**，`Proc_Goto()` 只在当前 proc 自己的脚本里找 label，所以共享的
  `mss_main()` / slide / 绘制代码不需要知道当前是哪个变体。改共享段时两个脚本要一起改。
- 两种模式都会在退场时写 `SetStatScreenLastUnitId()`，调用方靠它把光标放回最后查看的单位
  （prep 菜单的 `GetLastStatScreenUnitId()`、unit list 的 `UnitList_MoveCursorToLastUnit()`、
  `ProcScr_ReturnFromStatScreen`）。
- PREP 模式不要把 `UNIT_FLAG_HIDDEN` 清掉：prep 菜单可以查看未出击单位，清了会把它显示到地图上。
- 进 modern statscreen 不需要再为了截图去改 `playerphase.c` / `prepphase.c`；两个入口都已经接好。

### 7.2 状态判据

`gbarun` 支持 `--probe` / `--press-when`（格式 `<addr>:<width>:<op><value>`）：

- `gPlaySt+0xE:8` = chapter
- `gBmSt+0x4:8` = flags（`BM_FLAG_PREP = 0x10`）
- `gBmSt+0x1:8` = lock

准备画面：`gBmSt+0x4 & 0x10 != 0`。
战斗地图 idle：`chapter == 2` 且 `flags == 0`。

### 7.3 一条可用的输入脚本

从开机到打开 modern statscreen（帧号固定，已验证）：

```bash
./tools/emu/.build/gbarun fe6re.gba --quiet --frames 31200 --sym fe6re.sym \
  --hold-every 720:9000:50:A:3 \
  --hold-every 9500:10500:40:B:4 \
  --press-when "gBmSt+0x4:8:&16;START;5;0" \
  --hold 10650:A:5 --hold 10900:B:5 --hold 11100:DOWN:5 --hold 11200:A:5 \
  --hold 11500:B:5 --hold 11700:DOWN:5 --hold 11800:A:5 --hold 12100:B:5 \
  --hold 12300:DOWN:5 --hold 12400:A:5 --hold 12700:B:5 --hold 12900:DOWN:5 --hold 13000:A:5 \
  --hold 15700:A:5 \
  --hold 16100:DOWN:5 --hold 16200:DOWN:5 --hold 16300:DOWN:5 --hold 16400:DOWN:5 \
  --hold 16600:A:5 --hold 16900:A:5 \
  --hold-every 17500:23000:40:A:3 \
  --hold 24000:A:5 --hold 24200:A:5 \
  --hold 24400:DOWN:5 --hold 24550:DOWN:5 --hold 24700:DOWN:5 --hold 24850:DOWN:5 \
  --hold 25100:A:5 --hold 25400:A:5 \
  --hold 26200:B:5 \
  --hold 26400:DOWN:5 --hold 26500:DOWN:5 --hold 26600:DOWN:5 --hold 26700:DOWN:5 \
  --hold 26900:A:5 --hold 27200:A:5 --hold 27600:R:5 \
  --hold 28200:B:5 --hold 28600:B:5 \
  --hold 29200:L:5 \
  --hold 29700:R:5 \
  --hold 30100:RIGHT:6 --hold 30500:RIGHT:6 \
  --stats 29900 --stats 30300 --stats 30700 \
  --shot 29900 --shot 30300 --shot 30700 \
  --out /tmp/deco
```

说明：

- `29200:L` 把光标切到蓝方单位（`TrySwitchViewedUnit`），否则光标在空地时按 R 不响应。
- `29700:R` 打开 modern statscreen。
- `30100/30500:RIGHT` 翻到第 2/3 页。
- `29900/30300/30700` 是稳定后的截图帧。

### 7.4 翻页动画逐帧抓取

```bash
SHOTS=()
for f in $(seq 30000 2 30060); do SHOTS+=(--shot "$f"); done
# 在 7.3 的脚本基础上，把 30000 的 RIGHT 加上，并追加 "${SHOTS[@]}"
```

拿到 PNG 后可以用远程 Python + Pillow 合成 GIF：

```python
frames = [Image.open(f) for f in sorted(glob.glob('/tmp/anim2/frame_*.png'))]
frames[0].save('/tmp/slide.gif', save_all=True, append_images=frames[1:], duration=60, loop=0)
```

---

## 8. 用户需求汇总

按对话里明确提到的：

1. **保留三块面板**（上、左、右），不要合并成一整块。
2. 三块 **各自 slide in/out**，有先后错峰，比同步滑动“丝滑”。
3. 滑动再加 **ease-out**，起步快、落位慢。
4. **页码/箭头跟 Right 面板一起飞**，不要瞬切：
   - 滑出显示旧页码；
   - 滑入显示新页码。
   > 后来改成反过来的：页码和箭头固定不动，只有页码数字跳变（见「页码与箭头」）。
5. 每页内容太少、空白多 → **填充有效信息**（技能名、支援、状态、Con/Aid/Talk、武器摘要等）。
6. 装饰太少、缺旧版华丽感 → 加装饰（标题、分隔线、图标、边框、高光/阴影、底栏、背景）。
7. **标题不要用 BG 文字**：
   - 做成图片；
   - 加载到 `OBJ_VRAM0`；
   - 用 sprite 展示。
8. 注释一律 **英文**。
9. 不要为了截图“魔改”代码，走正常流程进 playerphase 按 R。
10. 交流用中文；代码、路径、日志保持原文。

---

## 9. 已完成

提交记录（从旧到新）：

| commit | 内容 |
|---|---|
| `bb5eb12` | 三块面板独立滑动：`MssSlideState`，各自 delay/length |
| `b941960` | ease-out + 页码跟随 Right 面板 + 延迟切页 |
| `d76140c` | 标题图片 + OBJ_VRAM0 + 8x8 sprite 字符 |
| `c90bd8c` | Page 2 左面板填充支援候选（已建立优先，未建立显示 `-`） |
| `82f3dc3` | 标题改用 vanilla page-name 的 11 色循环窗口 |
| `e3c2e02` | 标题改为正弦波驱动的暖金色循环渐变，去除白闪和循环停顿 |
| `9c14d82` | 延迟 MSS 调色板/OAM，修复 playerphase 单位信息框退出残帧 |
| `9187f10` | 标题改为整词艺术字，并保留 `CONFIG_MSS_TITLE_WHOLE_WORD` 逐字母回退 |
| `86fd8c9` | Page 1 物品槽、装备条、Rank/Wgt/Rng 摘要与 COMBAT `AS` |
| `06a4e21` | 双面板 page 0、四页重排、每布局独立 slide proc |
| `def581b` | page 0 换成 80x72 立绘 + 12x11 相框 + 角色描述 |
| `9f9583c` | 相框改成 6px 金色装饰框：外圈暗金细线 + 四角菱形角花 |
| `fd14dd6` | 翻页只滑「内容真的变了」的面板：`0<->1` 右栏不动、`1/2/3` 上栏不动 |
| （本次） | 翻页涉及 page 0 时 Upper 改回单独垂直滑：`0 -> 1` 从上落下、`1 -> 0` 向上飞出，不再和 Left 合成整块水平滑 |
| （本次） | prep 适配：新增平行顶层 proc `ProcScr_modern_prep_statscreen` + `StartModernPrepStatScreen()`，prep 菜单 / unit list / prep map R 全部接 modern；prep 脚本自己重建屏幕、在 BG3 跑 prep 滚动背景、换人不碰相机、退场关屏 |
| （本次） | 右下角页码和左右箭头改成固定读位：切页时不再跟 Right 面板飞出/飞入，只在 `mss_apply_page()` 那一帧换页码数字；`mss_page_slide_offset()` 删除 |
| （本次） | Page 0 左面板从「立绘 + 三行占位描述」改成人物卡：相框右侧竖条 `Cond/Affin/Sup`，下方左栏名字/职业、右栏 `Lv+Exp`/`HP`、底行 `Con/Aid`；`put_multi_line_text()` 随描述一起删除 |
| （本次） | 修 Page 0 人物卡的两处排版错误：竖条标签/值只隔 1 tile 导致重叠；名字和职业共用 tilemap 基址 + 居中偏移超出 slot，导致整行空白并把 `Cond` 的字形槽画花 |

具体：

- `fd14dd6` 翻页改成**只滑内容变化的面板**：右栏在 page 0/1 是同一段 `put_rpage1()`，
  `0 <-> 1` 原地不动；上栏只存在于 page 1..3 且三页相同，`1 <-> 2 <-> 3` 原地重画。
  不滑的面板每帧照常 `TmFill` + `MSS_SLIDE_NONE` 原地重画，页码/箭头/右标题的偏移
  在 `s_mss_right_slides == 0` 时归零（页码在换页那一帧直接跳）。
- （本次）翻页涉及 page 0 时 Upper 改回**单独垂直滑**：`0 -> 1` 上栏从上往下落入，
  `1 -> 0` 向上飞出；Left 仍水平滑，两块不再合成 20x20 整块。`slide_upper_left()` 删除，
  `mss_init_page_slide_in/out()` 重新初始化 `s_mss_slide_u`，`mss_page_slide_frame()` 里
  Upper 的 tick / 结束条件按 `upper_slides` 开关。
- `fd14dd6` 翻页改用一对共用 proc（`ProcScr_mss_slide_page_in/out` + `mss_page_slide_frame()`），
  不再按布局选 proc；进入 / 换人 / 退出仍然走每布局自己的 proc。
- `fd14dd6` 对齐 page 0 与 page 1 的文字字形槽：8 个属性标签挪到两个列表最前面且顺序一致，
  page 1 末尾用 `MSS_TEXT_PAD`（47 格）补齐总格数；page 0 额外调一次 `put_upage()` 画进
  不用的 U buffer，让特殊字符（数字、LV/HP）的首次使用顺序一致；`Mss_PreparePage()` 在
  `Mss_InitPageText()` 之后立刻重画右栏标签。否则右栏静止时翻页那一帧字母/数字会闪。
- `c76effa` 修复翻页/换人时标题和页码不跟面板滑动：slide 子进程是 `SpawnProcLocking()`
  出来的，`PROC_CALL` 里拿到的是**子进程自己**，原来的 `proc->slide_*` 全写进了子进程的
  越界内存，父进程（sprite proc 读的地方）一直读到 0。现在 slide 状态改成文件级静态变量
  （`s_mss_slide_u/l/r/mode`），sprite proc 和 slide proc 共用同一份。

- （本次）page 0 的相框内铺 **浅色菱格卡纸**（底 `1`/`#D5DEFF`，网格 `2`/`#A4A4FF`，
  16x16 周期，tile 21–24）。`put_dual_backdrop()` 只铺立绘那 10x9 tile，
  人物之外的透明像素透出卡纸；框外面板保持 `Tsa_Mss_Dual` 的深蓝填充。
- （本次）框带加宽到 **8px**，填满整圈 tile，内缘正好落在立绘边界上，下/左/右都贴住；
  外框线 + 亮金线 + 暗缝 + 4px 编织斜纹 + 内描边，四角一颗 5x5 菱形角花。
- （本次）装备行不再铺整条底色，改成文字底部的**金色下划线**（tile 25 主体、
  tile 26 收尾），末端 2px 收细，白色 `E` 刚好压在线尾。
- （本次）描述文字恢复白色——卡纸只在框内，描述仍压在深蓝面板上。
- 相框从面板边框的蓝紫 4px 渐变改成**金色带**。
- 相框仍然只用 `Tsa_Mss_FaceFrame` 的 8 个 tile（13–20），TSA 不用改：
  边长 12 格，每个 tile 都是 8px 周期的重复图案。
- page 0 的左面板改为一张 80x72 立绘（`PutFace80x72()`，与 vanilla statscreen 同源），
  外面套 12x11 相框，框下排三行角色描述；名字/职业/等级/HP/Con/Aid/技能列表暂时清空。
- 新增 `contents/statscreen/Modern/Tsa_Mss_FaceFrame.c`（12x11，倒序存放）。
- 立绘占 `BGCHR_MSS_FACE_BIG`（`0x4C00`，90 tile）。
- 新增双面板布局 page 0（左 20x20 全高 + 右 10x20），原 PERSONAL / ITEMS / WEXP 后移为
  page 1 / 2 / 3，`page_count = 4`。
- slide 流程从主 proc 内联改为**每个布局一个 `ProcScr`**，主 proc 用 `SpawnProcLocking()`
  起子进程并等它 `Proc_End`；`mss_spawn_slide_*()` 里按 `page` 选 proc。
- 新增 `TmBuff_MssD0/D1/D2`（20 行）与 `slide_dual_left()`，右面板继续复用 `slide_right()`。
- 新增 `contents/statscreen/Modern/Tsa_Mss_Dual.c`（20x20 边框），由 `mssfx.S` `.incbin`。
- `Mss_PreparePage()` 统一成一个 `switch`，每页一个 case；三面板边框抽成 `put_default_frames()`。
- Makefile 给 `mssfx.o` 补了对 `Tsa_Mss_*.dmp.lz` 的生成依赖（`.incbin` 对 make 不可见，
  而这些 blob 被 gitignore），clean 后能重建。
- 三块面板独立 tick，`MssSlideState` 每块一份。
- 16 段 ease-out 表（`s_mss_ease_out`）。
- 页码和左右箭头 OAM 是固定读位，不再按 `slide_r.step` 跟随 Right 面板（见「页码与箭头」）。
- `page_to_change` + `mss_apply_page`，滑出旧页、滑入新页。
- 标题图 `ModernStatScreen_Titles.png`（16x384，六整词艺术字，11 级渐变主体 + 深棕描边）；`CONFIG_MSS_TITLE_WHOLE_WORD = 0` 时改用 `ModernStatScreen_TitleLetters.png` 的旧版逐字母方案，两套资源都保留。
- `Img_MssTitles` / `Pal_MssTitles`，加载到 `OBCHR_MSS_TITLES` / `OBPAL_MSS_TITLES`。
- 每词用 8 个 `16x8` OAM sprite 拼成整词，跟随左右面板滑动（`step * 16` 修正）。
- 标题使用专用 pal bank，直接复制 `gpPal_StatscreenPageNameFlashing` 的 11 色滑动窗口，颜色与 vanilla 页面标题一致（白/金/粉/青）。
- `mss_load_gfx` 在进入 MSS 后延迟两帧加载调色板/UI，再启动 OAM 标题；这样 playerphase 单位面板的 OAM HP 数字会先随面板一起消失，不会在面板 BG 尚未清掉时被 MSS 的 OAM 覆盖成米黄色方块。
- `mss_load_gfx` 显式把 `Pal_Text` 应用到 `BGPAL_MSS_TEXT`，避免地图调色板残留把蓝色 HP 数字染成与 HP 条相同的颜色。
- 面板内容恢复原坐标（不再为标题让位）；标题在 Left (8,44) / Right (168,4)。
- 文本槽位改为按页重建：`Mss_InitPageText()` 在 `Mss_PreparePage()` 开头 `ResetTextFont()` 后初始化上栏 + 当前页的 text，三页不再同时占 VRAM。
- Page 1 左面板最多 5 个物品槽；空槽灰色占位。装备物品有白色 `E`，行底在 BG1 铺金色下划线（tile 25 主体 + tile 26 收尾）。物品不足 5 件时最后一行显示 `Rank / Wgt / Rng`，满 5 件时五格全显示。
- Page 1 右面板补 `AS`，整体从 y=2 开始，结束于 y=16，避免压到页码。

---

## 10. 计划/待办

### P0 内容填充（纯代码，优先）

- **Page 1（PERSONAL）左面板**：
  - 技能列表加名称（图标 + 名字），最多 6 个；空时显示 `None`。
  - B.Magic 列表——等 cskillsys 移植后接数据源，现在整栏不显示。
  - 底部小表：`Cond / Affin / Con / Aid / Talk / 移动类型`。
- **Page 2（ITEMS）左面板**：已完成。
  - 物品行图标 + 名字 + 耐久；空槽灰色占位，装备中 `E` 标记。
  - 装备行文字底部加金色下划线（tile 25/26），末端收细，白色 `E` 压在线尾。
  - 底部加武器摘要：`Rank / Wgt / Rng`；满 5 件物品时用五格全显示，摘要让位。
- **Page 2（ITEMS）右面板**：已补 `AS`（攻击速度）到 y=16。
- **Page 3（WEXP）左面板**：支援候选列表（已建立优先，未建立显示 `-`）已完成。
- **Page 0（DUAL）**：左面板目前只有立绘 + 相框 + 三行描述，其余内容待定。候选：名字/职业、
  `LV/HP`、`Con/Aid`、技能列表、支援摘要。描述数据源 `texts/gamedata/character_desc.txt`
  现在 527 行全是占位符 `YOU KNOW WHO`，要真正显示角色介绍得先写文本。
- **右面板**：保持 8 项；如果空间允许，补 `Con/Aid/Talk` 到左面板而不是右面板。

### P1 装饰

- 标题字体可继续微调（当前整词艺术字是 DejaVu Serif Condensed Bold Italic 二值化；逐字母回退仍保留）。
- 标题缩放动画：vanilla 用 `SetObjAffineAuto` 在 Y 方向压扁/展开，需要把标题改成整块图 + affine OAM。
- 面板顶部高光 / 底部阴影（新增纯色 tile，覆盖 U2/L2/R2 首尾行）。
- 属性行图标（8x8，Str/Mag/... 各一个）。
- 底栏操作提示（`←→ 翻页  ↑↓ 换人  R 帮助`）。
- 面板边框角花/内金线（改 TSA + UI 图集）。

### P2 功能/氛围

- 背景壁纸（复用 `StartMuralBackground` 或静态纹理）。
- 大立绘（现在只有 chibi）。
- 物品页装备框、支援页完整布局。
- 帮助框（page 0 已接，见 5.1；page 1..3 待接）。

### 已知问题

- 整词艺术字使用 DejaVu Serif Condensed Bold Italic 二值化生成，不是 FE 原生美术字；`CONFIG_MSS_TITLE_WHOLE_WORD = 0` 可切回旧字符集。
- 标题会压 `Skills:` / `Str` 顶部约 4px（用户确认可接受）。
- 没有做 vanilla 那种 Y 轴压扁/展开；当前是跟随面板水平滑入 + vanilla 11 色循环渐变。
- Page 2 在物品满 5 件时不显示 `Rank / Wgt / Rng` 摘要，因为 5 行物品已经占满内容区。
- 帮助框接了 page 0 / 2 / 3，page 1（PERSONAL）的 R 仍然没有绑定；`Name` 的帮助内容（角色描述）
  目前还是 `character_desc.txt` 里的占位文本，立绘本身没有独立的帮助项。
- 快速连按翻页时，标题/页码的视觉同步还没有专门测过（单次翻页已修好）。
- 双面板页（page 0）没有左侧标题，左右两侧的视觉重量略不对称。
- 相框外框是直角，不是圆角；8px 带填满整圈 tile，塞不进角花，四角是干净直角。
- 卡纸只从立绘的透明像素透出来，人物轮廓因角色而异；想要"框和卡纸之间再留一圈"得把框
  放大到 14x13，垂直方向放不下（描述行会顶到面板底边框）。
- 卡纸花纹是 16px 周期的固定菱格，调色板只有 `#D5DEFF` / `#A4A4FF` 两级浅色可挑，
  线条浓淡调不了。

---

## 11. 代码约定

- 注释用英文；用户明确要求过。
- 缩进用 tab（与目录内现有文件一致）。
- C 代码按 Linux kernel style：控制语句的左大括号跟语句同行（`for (...) {`），
  单条语句不加大括号；函数定义的大括号独占一行。
- 新增页面时：
  - 在 `draw-pages.c` 写 `put_<name>_page()`，在 `Mss_PreparePage()` 的 `switch` 里加 case；
  - 加对应的 `mss_text_init_info_*` 表，按 page 号放进 `mss_text_init_info_pages[]`；
  - 面板数量/尺寸跟三面板不同时，写自己的 `ProcScr` + init/loop，并在
    `mss_slide_in_proc()` / `mss_spawn_slide_out()` 里按 page 返回（翻页共用
    `ProcScr_mss_slide_page_in/out`，新布局若也要参与翻页，在 `mss_begin_page_slide()`
    / `mss_page_slide_frame()` 里加分支）；
  - 新增 TSA 放 `contents/statscreen/Modern/Tsa_Mss_*.c`，再在 `mssfx.S` 里 `.incbin` 它的
    `.dmp.lz`（Makefile 已按 `Tsa_Mss_*.c` 自动补生成依赖）。
- 新增文本索引加到 `enum mss_text_index`，并在 `mss_text_init_info_upper`（上栏共用）或对应页的 `mss_text_init_info_pageN` 里注册。
- `Mss_InitPageText()` 在每次 `Mss_PreparePage()` 开头按当前页重建文本槽位（`ResetTextFont()` + 逐页 `InitTextList()`），所以每页只占用该页实际需要的 VRAM。新增文本时不要改回启动时一次性 `InitTextList()`。
- 翻页时「不滑」的面板要靠文字字形槽对齐：如果两页共用一个面板，把它们的 text 放在列表同一位置、总格数保持一致（见 page 0/1 的 `MSS_TEXT_PAD`），否则换页那一帧字形会闪。
- 新增 OBJ 资源：
  - 在 `mssfx.S` 加 `Img_*` / `Pal_*`；
  - 在 `include/statscreen.h` 加 `OBCHR_*` / `OBPAL_*` 和 `extern`；
  - 在 `mss_sprites_init` 里 `Decompress` + `ApplyPalette`。
- 提交信息用英文，结尾加 `Co-Authored-By: DeepSeek <noreply@deepseek.com>`。
- 只提交源文件（PNG、`.c`、`.S`、`.h`），不要提交 `.4bpp` / `.gbapal` / `.lz` / `.o`。

---
name: fe6-chapter-title-assets
description: 改章节标题画面的图（`Img_ChapterTitle_*` 44 张标题字、BG1/BG2、标题与章节 intro 的调色板、intro 雾）在 fe6-rebuild 里的流程：PNG 是唯一源，`.4bpp` / `.4bpp.lz` / `.gbapal` 是 `make` 生成的 gitignore 产物。讲 44 张 256x16 标题图怎么改、BG1 的 136 tile 非矩形坑（只能看 `Img_ChapterTitleBG1.png`、构建用 `_crop.png`）、调色板 PNG 是「16 色窗口载体」而不是画面、加/换章节时 `.S` 与 `gChapterTitleData[]` 要一起改，以及用 `tools/scripts/dump_lz_img.py` 补 dump 和「改完只有预期符号的字节变化」的校验。改章节标题字/配色、或改完图发现花屏/错位时使用。
---

# 章节标题画面资源

> 三条结论：
>
> 1. **只改 `gamedata/chapter/assets/*.png`。** `.4bpp` / `.4bpp.lz` / `.gbapal` 全是
>    gitignore 的产物，`make all` 从 PNG 重新生成，再重汇编 `chapter-title-img.S`。
> 2. **PNG 的尺寸就是 tile 数 = 数据长度。** 大一点的图会改变 ROM 里该符号的长度，
>    布局跟着漂；想换更大的图请按 §4 一起改表。
> 3. **验证只看一件事**：`make all` 之后，该符号的字节与 `fe6-base.gba` 原区间一致
>    （只改图的场合），或与预期的新内容一致。

## 0. 文件构成

`gamedata/chapter/assets/` 里 54 个 PNG，分三类：

| PNG | 作用 | 构建时被谁 incbin |
|---|---|---|
| `Img_ChapterTitle_Ch*.png` 等 44 张，256x16 | 章节标题字，索引 0 = 透明 | `gChapterTitleData[]` 指向的每个 `Img_ChapterTitle_*` |
| `Img_ChapterTitleBG1_crop.png`，136x64 | BG1 的 136 个 tile 载体 | `Img_ChapterTitleBG1` |
| `Img_ChapterTitleBG1.png`，256x64 | 同一份数据的**可读**预览（24 tile 宽 + 32 tile 步长） | 不参与构建 |
| `Img_ChapterTitleBG1{,_unselected,_hard,_unused}.png` | `Pal_ChapterTitleBG1` 的 4 个 16 色窗口 | 每个切 `0, 0x20` 一行 |
| `Pal_ChapterTitleText{1,2,3,4}.png` | `Pal_ChapterTitleText` 的 4 个窗口 | 同上 |
| `Img_ChapterIntroFog.png`，256x64 | 章节 intro 的雾图 | `gamedata/misc/rodata_307544.s` 的 `Img_ChapterIntroFog` |

`.S` 侧只有两种写法，调色板按 **窗口** 切：

```asm
.global Img_ChapterTitle_Ch3
Img_ChapterTitle_Ch3:	@ 0x30E1DC
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch3.4bpp.lz"

.global Pal_ChapterTitleText
Pal_ChapterTitleText: @ 083094F4
	.incbin "gamedata/chapter/assets/Pal_ChapterTitleText1.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Pal_ChapterTitleText2.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Pal_ChapterTitleText3.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Pal_ChapterTitleText4.gbapal", 0, 0x20
```

`.gbapal` 固定 512 字节（gbagfx 永远写 256 色），`0, 0x20` 那一刀把多余部分丢掉。

## 1. 改章节标题字

`Img_ChapterTitle_Ch3.png` 就是画面：256x16，P 模式，像素值 = 调色板索引，0 是透明。
画完直接 `make all`。`PutChapterTitleTextTSA` 连续发 0x40 个 tile 引用，所以
**图宽必须还是 32 tile（256px）**，否则 TSA 的 tile 数对不上，画面会错位。

`gChapterTitleData[]` 的槽位顺序 = `include/chapter_title.h` 的 `CHAPTER_TITLE_*` 枚举，
改名字不改顺序；换图只换 PNG 内容。

## 2. BG1 不是矩形图

`Img_ChapterTitleBG1` 解压出 **0x1100 = 136 个 tile**，但布局是「24 tile 宽、32 tile 步长」：

| tile | 内容 |
|---|---|
| 0..23 / 32..55 / 64..87 / 96..119 | 4 行 × 24 个有效 tile |
| 24..31 / 56..63 / 88..95 / 120..127 | 每行尾部 8 个空 tile |
| 128..135 | 再 8 个空 tile |

（tile 池按屏幕 x 直接索引，屏幕宽 32 tile；`CHAPTER_TITLE_BG_TILES = 0x80` 表示代码只引用前
128 个，但流里 136 个都在，LZ 长度也取决于它们。）

136 只能被 `1x136 / 2x68 / 4x34 / 8x17 / 17x8 / 34x4 / 68x2 / 136x1` 整除，哪一个都不是
32 tile 步长，所以**没有任何 PNG 能既当可读图又当字节载体**：

- `Img_ChapterTitleBG1_crop.png`（17x8）是构建用的载体，尺寸对、字节可逆，但画面是错乱的；
- `Img_ChapterTitleBG1.png`（32x8 画布，前 136 个 tile）只用来肉眼确认内容。

要改这张图：改 `Img_ChapterTitleBG1.png` 看效果，再按 tile 顺序（行优先，32 步长）把数据
搬进 `_crop.png`，或者干脆重新 dump（§5）。改错一处就花屏，验证靠 §6。

## 3. 调色板 PNG 是载体

`Pal_ChapterTitleText` 是 0x80 字节 = 4 个 16 色窗口，`PutChapterTitlePalette` 里
`pal_src + 0x10` 走一个窗口（`u16 *`，0x10 个 u16 = 0x20 字节），`+ 0x20` 走两个：

| `flags` | 窗口 | PNG |
|---|---|---|
| — | 0 | `Pal_ChapterTitleText1.png` |
| `CHAPTER_TITLE_PAL_UNSELECTED` | 1 | `Pal_ChapterTitleText2.png` |
| `CHAPTER_TITLE_PAL_HARD` | 2 | `Pal_ChapterTitleText3.png` |
| 两者都有 | 3 | `Pal_ChapterTitleText4.png` |

`Pal_ChapterTitleBG1` 同理有 normal / unselected / hard / unused 四个窗口。这些 PNG 的
**像素没用**，只有 PLTE 的前 16 色会被 gbagfx 写成 `.gbapal`；想要多少色就改调色板，
别改尺寸。

## 4. 加一张新的章节标题图

1. 放 PNG：`gamedata/chapter/assets/Img_ChapterTitle_<Name>.png`，256x16、16 色、索引 0 透明；
2. `gamedata/chapter/chapter-title-img.S` 末尾追加 `.global` + `.incbin`（只追加，符号顺序
   跟着枚举走，不要插在中间）；
3. `include/chapter_title.h` 加枚举值（放在 `CHAPTER_TITLE_TRIAL_MAP` 之后、`CHAPTER_TITLE_COUNT` 之前）；
4. `gamedata/chapter/chapter-title.c` 的 `gChapterTitleData[]` 在同一位置加一项；
5. `make all`。表在 user data、经 `gpChapterTitleData` 访问，改表不需要动单元格。

## 5. 补 dump 一张还没 dump 的图

`tools/scripts/dump_lz_img.py`（LZ77 + 4bpp、无 TSA）从 `fe6-base.gba` 直接出 PNG：

```sh
# 标题字（默认 32x2 tile = 256x16），调色板用 Pal_ChapterTitleText 的窗口 0
python3 tools/scripts/dump_lz_img.py gamedata/chapter/assets/Img_ChapterTitle_Ch3 0x30E1DC 0x3094F4

# 顺带把调色板的 4 个窗口各写一张 PNG
python3 tools/scripts/dump_lz_img.py gamedata/chapter/assets/Img_ChapterTitle_Ch1 0x30D9C0 0x3094F4 \
    --pal-out gamedata/chapter/assets/Pal_ChapterTitleText --pal-entries 4
```

- `.4bpp` / `.4bpp.lz` 是 gitignore 产物，只提交 PNG；
- 几何必须覆盖全部 tile，否则脚本会列出整除的候选（`--allow-partial` 只该用于预览）；
- 调色板用 `v << 3` 写值，`gbagfx -palette` 用的是 `v * 255 / 31`，别拿它反推 PNG。

## 6. 验证

```sh
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
make all
```

然后按符号比对字节（改图时用的是源码里的原地址注释）：

```python
from elftools.elf.elffile import ELFFile
rom = open('fe6re.gba', 'rb').read(); base = open('fe6-base.gba', 'rb').read()
syms = {s.name: s['st_value'] for s in ELFFile(open('fe6re.elf', 'rb')).get_section_by_name('.symtab').iter_symbols() if s.name}
off = lambda a: a - 0x08000000
addr, old, size = 0x30E1DC, 0x30E1DC, 0x464          # Img_ChapterTitle_Ch3
print(base[old:old+size] == rom[off(syms['Img_ChapterTitle_Ch3']):off(syms['Img_ChapterTitle_Ch3'])+size])
```

没改的符号必须还是 `True`；改过的那张应当只在预期范围内变化。`git status` 里应该只有 PNG
和（加图时）`.S` / 表项，没有 `.4bpp` / `.lz` / `.gbapal`。

## 7. 坑

| 症状 | 原因 | 修法 |
|---|---|---|
| 画面整体错位 / 右半截花 | PNG 宽度不是 32 tile | 标题字固定 256x16 |
| BG1 花屏 | 用了 `Img_ChapterTitleBG1.png` 当构建源 | 构建必须用 `_crop.png`（§2） |
| 改了配色没变化 | 动的是 PNG 像素而不是 PLTE | 调色板只看前 16 色 |
| `make` 不重建 | PNG 时间戳没更新，产物还在 | `touch <png> && make` |
| 改了图以后别的表也错位 | 新 PNG 的 tile 数变了，符号长度变了 | 换尺寸要按 §4 同步改表/枚举 |
| `libpng error: Invalid palette length` | 拿 512 字节 `.gbapal` 喂 `gbagfx -palette` | 先 `head -c 32` 取一个窗口 |

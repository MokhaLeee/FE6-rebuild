---
name: fe6-graphics-asset-workflow
description: 改 FE6 的图块资源（`contents/**/*.png`，预渲染标题字、图标、UI 图块、CG 都算）并接回 ROM 的流程：从 `.s` 的 `.incbin` 反查图和调色板、从 `roms/fe6.gba` dump 成 PNG、没有图像视图时用字节网格读图、按 2D OBJ mapping 算 tile 号、改完验证"只有预期 tile 变了"。当要挪/改预渲染图里的几个字、加图标、换 UI 图块，或排查"改了 PNG 画面不变 / 位置不对 / 花屏"时使用。
---

# 改 ROM 里的图块资源

> 结论先说，三条：
>
> 1. **只改 `contents/**.png`。** `.4bpp` / `.gbapal` / `.lz` 全是 gitignore 的构建产物，
>    `make all` 会自动重生成、再重汇编 `.incbin` 它们的 `.s`（走
>    `tools/asmtools/incbin_assets.py` 和 asmdep 记录的 `.incbin` 依赖）。手改中间产物
>    只会被下一次构建覆盖。
> 2. **tile 号不等于"图里第几块"。** OBJ 默认走 2D mapping：一个 32x16 的 OAM 取
>    `n..n+3` 加上 `n+0x20..n+0x23`，中间跳 0x1C 块。改图之前先把 tile 网格算清楚，
>    否则"改对了图、显示错位"。
> 3. **验证只做三件事**：PNG→4bpp 逐 tile 与 `roms/fe6.gba` 比、确认新 LZ 流进了
>    `fe6re.gba`、按 OAM 重拼 sprite 掩码比对。不要顺手跑模拟器（除非用户要求）。

---

本文件只讲"图怎么改、怎么验"；prep 菜单的逻辑、页面表和 proc 结构见
`src/Common/prepscreen/SKILL.md`，地图走 `agent-guides/map-design/SKILL.md`。

相关专题（选调色板 / 改地图前先读）：

| 文档 | 内容 |
|---|---|
| `docs/map-obj-palettes.md` | 地图场景 OBJ 0..15 的调色板槽位与写入者，改图选 bank 必看 |
| `agent-guides/map-design/references/map-rendering.md` | BG 侧地图渲染管线（ConfImg / TSA / metatile） |
| `docs/banim-palettes.md` | banim 侧调色板布局 |

## 0. 心智模型

| 概念 | 含义 |
|---|---|
| OBJ VRAM | `OBJ_VRAM0 = VRAM + 0x10000`，见 `include/defines.h` |
| `OBCHR_XXX` | "从 OBJ VRAM 起第几个 8x8 tile"，`OBCHR_PREPMENU_240 = 0x240` 这类枚举在各个 `include/*.h` 里 |
| `OAM2_CHR(t)` | OAM 里存的 tile 号，**9 位**（宏就是 `& 0x3FF`），超过 0x3FF 会被截断 |
| 一个 4bpp tile | 32 字节 = 8x8 像素，每字节两个像素，**低 nibble 是左像素** |
| sheet 落点 | `Decompress(Img_X, OBJ_VRAM0 + OBCHR_Y * 32)`，整张图从 `OBCHR_Y` 起连续排 |
| 图里 tile 顺序 | 左→右、上→下（gbagfx 按行切图） |
| OAM 取 tile | 见 §0.1，取决于 `gDispIo.disp_ct.obj_mapping` |
| 调色板 | `Pal_X` 里每个 0x20 字节是一个 bank；`_palN.png` 是同一份 tile 用第 N 个 bank 渲染的检查副本 |

### 0.1 2D / 1D OBJ mapping

本仓库用的是 **2D**（`banim_ekrmisc.c` 是全仓唯一显式写 `obj_mapping = 0` 的地方，
别处保持复位值 0 = 2D）。两种映射的区别：

```
2D（默认）：tile(tx, ty) = base + ty * 0x20 + tx
1D        ：tile(tx, ty) = base + ty * (w / 8) + tx
```

于是同一个 `OAM2_CHR(base)`，在 2D 下每个 OAM 形状取的 tile 是：

| OAM 尺寸 | 2D 取的 tile |
|---|---|
| 8x8 | `n` |
| 16x16 | `n n+1` / `n+0x20 n+0x21` |
| 32x8 | `n n+1 n+2 n+3` |
| **32x16** | `n n+1 n+2 n+3` / `n+0x20 n+0x21 n+0x22 n+0x23` |
| 32x32 | 4 列 x 4 行，每行 `+0x20` |
| 64x64 | 8 列 x 8 行，每行 `+0x20` |

**这就是最容易踩的一脚**：`Sprite_PrepTitleSkillEdit` 的三块 32x16 在 tile 空间里是
`0x8E..0x91` 加上 `0xAE..0xB1` 这种"上下两段"的排布，图上看却是一个连续的 32x16 矩形。
反过来，一张 256x48 的 sheet 里第 k 行 tile（`y = k*8..k*8+7`）是 `base + k*0x20` 起。

### 0.2 4bpp 与调色板

- `tools/gbagfx/gbagfx` 只吃**调色板索引 PNG（P 模式）**。存成 RGB / RGBA 会直接报
  `has an unsupported color type`，连 `.gbapal` 都生成不了（`does not contain a palette`）。
- 用 PIL 读回来的 PNG，像素值就是调色板索引：`0` 是透明，`1..15` 是本 bank 的颜色。
- `.gbapal` 会写满 512 字节（256 色），`.s` 里只 `incbin ..., 0, 0x20` 取第 0 个 bank，
  所以改图时留下来的 240 个空色不会进 ROM。

---

## 1. 定位：这张 PNG 是 ROM 里哪块内存？

```bash
grep -rn "Img_PrepMenuObjects" src gamedata include
```

在 `src/**/*_img.s` 里会看到两种形态：

```asm
@ 形态 A：图还只在 ROM 里（尚未落地成 PNG）
.global Img_PrepMenuObjects
Img_PrepMenuObjects: @ 0831A268
	.incbin "roms/fe6.gba", 0x31A268, (0x31AABC - 0x31A268) @ length: 0854

@ 形态 B：已经拆成 PNG 产物（本例）
.global Img_PrepMenuObjects
Img_PrepMenuObjects: @ 0831A268
	.incbin "contents/prepscreen/Img_PrepMenuObjects.4bpp.lz"
```

- `@ 0831A268` 是 ROM 地址，`0x31A268` 是**文件偏移**（去掉 0x08000000）。
- 形态 A：先按 §2 dump 成 PNG，再按 §5.3 换掉 `.incbin`（参考 commit `02b56a33`、`f52f96de`）。
- 形态 B：直接改 PNG。

调色板在同一个 `.s` 里紧跟其后：

```asm
.global Pal_PrepMenuObjects
Pal_PrepMenuObjects: @ 0831AABC
	.incbin "contents/prepscreen/Img_PrepMenuObjects.gbapal", 0, 0x20
	.incbin "contents/prepscreen/Img_PrepMenuObjects_pal2.gbapal", 0, 0x20
```

`_pal2` 是**第二份**调色板渲染的检查副本（不是"bank 号 2"，只是第 2 份），
`_pal3` / `_pal4` 同理。它们和主图是**同一份 tile 数据、不同调色板**，所以像素索引
应当逐字节相同（见 §7-2）。

---

## 2. 把图从 ROM dump 成 PNG

**BG + TSA 的图**（带 tilemap 的、地图/背景类）用现成工具：

```bash
python3 tools/scripts/dump_img.py <前缀> <img地址> <tsa地址> <pal地址> <宽tile数> <高tile数>
# 地址直接抄 .s 里的 @ 08xxxxxx：<img> 是 Img_X 那行，<tsa> 是紧跟的 Tsa_X，
# <pal> 是 Pal_X，宽高按 TSA 的 tile 数给。本仓库多数 4bpp 图已是形态 B，
# 这个工具主要给还没落地成 PNG 的 BG / 地图用。
```

**OBJ sheet（没有 TSA）** 用下面这段（原样可跑，`lzss_lib` 固定读仓库根的
`roms/fe6.gba`，所以要在仓库根执行）：

```python
import struct, sys
from PIL import Image
sys.path.insert(0, 'tools/scripts')
import lzss_lib


def read_pal(pal):
    """GBA 的 5-5-5 调色板字节 -> PIL 的 8-8-8 列表，补满 768"""
    out = []
    for i in range(0, len(pal), 2):
        c = struct.unpack('<H', pal[i:i+2])[0]
        out += [(c & 0x1F) << 3, ((c >> 5) & 0x1F) << 3, ((c >> 10) & 0x1F) << 3]
    return out + [0] * (768 - len(out))


def dump_obj_sheet(img_addr, pal_bytes, out_png, tiles_per_row=32):
    data = lzss_lib.lz77_decomp_data(img_addr)     # 吃 ROM 文件偏移
    n = len(data) // 0x20
    im = Image.new('P', (tiles_per_row * 8, (n // tiles_per_row) * 8))
    px = im.load()
    for t in range(n):
        bx, by = (t % tiles_per_row) * 8, (t // tiles_per_row) * 8
        for y in range(8):
            for x in range(0, 8, 2):
                b = data[t * 0x20 + y * 4 + x // 2]
                px[bx + x, by + y] = b & 0xF
                px[bx + x + 1, by + y] = b >> 4
    im.putpalette(read_pal(pal_bytes))
    im.save(out_png)


# bank 0：Pal_PrepMenuObjects 本体；bank 1 在 +0x20
pal = lzss_lib.copy_direct(0x31AABC, 0x20)
dump_obj_sheet(0x31A268, pal, '/tmp/Img_PrepMenuObjects.png')
```

`tiles_per_row` 按原图宽度给（256px = 32，128px = 16）：dump 出来的图要和原来一样宽，
否则 §6.1 的逐 tile 对比对不上。

验证 dump 对不对：如果仓库里已有同一张图的 `_palN.png`，逐像素比应当 0 差异；
第一次落地成 PNG 的话没有对照，就用 §6.1 反过来验——把 dump 出来的图重新做成 4bpp，
应当与原 ROM 逐 tile 完全相同。另外 `tools/scripts/dump_sprites.py START [END] [PRENAME]`
能把 ROM 里的 `Sprite_*` OAM 表打印成 C 定义，脚本里 ROM 名写死成 `fe6.gba`，
先 `cp roms/fe6.gba fe6.gba`。

---

## 3. 读图：没有图像视图时怎么看

写代码的 agent 经常拿不到图像输入，这时把区域打成十六进制网格看：

```python
from PIL import Image

px = Image.open('contents/prepscreen/Img_PrepMenuObjects.png').convert('P').load()
x0, y0, w, h = 112, 16, 72, 16
print('     ' + ''.join(str((x0 + i) // 10 % 10) for i in range(w)))
print('     ' + ''.join(str((x0 + i) % 10) for i in range(w)))
for y in range(y0, y0 + h):
    print('%3d  ' % y + ''.join('0123456789ABCDEF'[px[x, y]] if px[x, y] else '.' for x in range(x0, x0 + w)))
```

- `.` 是透明（索引 0），其余是调色板索引；描边/阴影常是 `F`，字身是 `1`。
- 竖着看列、横着看行就能认出字形，也能量出词距（本例所有标题都是 8px 一个字、
  16px 行高、词间 8px）。
- 找空闲 tile：按 8x8 切格看某块是否全 0。整行全空的 tile 行才是安全的落点。

---

## 4. 找到画它的 OAM 定义

```bash
grep -rn "Sprite_PrepTitleSkillEdit" src include
```

读出来的三件套：

```c
static u16 CONST_DATA Sprite_PrepTitleSkillEdit[] = {
	3,                                              /* OAM 个数 */
	OAM0_SHAPE_32x16 + OAM0_BLEND, OAM1_SIZE_32x16,  OAM2_CHR(OBCHR_PREPMENU_240 + 0x8E) + OAM2_LAYER(3),
	OAM0_SHAPE_32x16 + OAM0_BLEND, OAM1_SIZE_32x16 + OAM1_X(32), OAM2_CHR(OBCHR_PREPMENU_240 + 0x92) + OAM2_LAYER(3),
	OAM0_SHAPE_16x16 + OAM0_BLEND, OAM1_SIZE_16x16 + OAM1_X(64), OAM2_CHR(OBCHR_PREPMENU_240 + 0x96) + OAM2_LAYER(3),
};
```

- `OAM1_X(k)` 是**屏幕**横向偏移，跟 tile 排布无关；三块依次 0/32/64 就拼成一条 80px 的字。
- `OAM2_CHR(OBCHR_X + k)` 才是 tile base，改图落点就是改这里。
- `OAM2_PAL(OBPAL_X)` 选调色板 bank（`Pal_*` 里的第几个 0x20）。
- 想知道"屏幕上的字"是怎么排成 32/32/16 三块的，就用 §0.1 的公式把每块的 tile 还原成矩形，
  再按 `OAM1_X` 拼起来（脚本见 §6.3）。

---

## 5. 改图并接回

### 5.1 改图

1. 用脚本改 PNG 的像素（`Image.open(...).convert('P')` 后直接写索引），不要用画图软件
   随手调色板——索引变了颜色就变了。
2. **保持尺寸**。起始 `OBCHR` 不变，图变长就会溢出到后面那块 VRAM，把别人的图覆盖掉。
3. 同步所有 `_palN.png` 副本（它们和主图共用索引）。

### 5.2 选落点：算清楚 VRAM 边界

本例 sheet 是 256x48 = `0xC0` 个 tile，落在 `OBCHR 0x240`，占 `0x240..0x2FF`，
下一块是 `0x300`（= 0x6000 字节处的描述文字 sprite text 区）。**所以这张图不能加长**，
新内容只能塞进已有的空 tile。选落点前先 `grep OBCHR_` 看目标区间有没有别人用。

### 5.3 落地成 PNG（形态 A → 形态 B）

```asm
Img_PrepMenuObjects: @ 0831A268
	.incbin "contents/prepscreen/Img_PrepMenuObjects.4bpp.lz"

Pal_PrepMenuObjects: @ 0831AABC
	.incbin "contents/prepscreen/Img_PrepMenuObjects.gbapal", 0, 0x20
	.incbin "contents/prepscreen/Img_PrepMenuObjects_pal2.gbapal", 0, 0x20
```

注意调色板也要一起换（原来是一个 `.incbin "roms/fe6.gba", 0x31AABC, 0x40`，拆成两个 bank 文件）。
换完 `make all`，再按 §6.1 确认"只有目标 tile 变了、其余与 base ROM 逐字节相同"。

### 5.4 改 OAM

落点挪了就要改 `OAM2_CHR`；只是把一个 32px 的字块拆成 32+32+16 之类才动 `OAM1_X`。
改完 `make all`。

---

## 6. 验证

### 6.1 逐 tile 对比：只有该动的 tile 变了

```bash
tools/gbagfx/gbagfx contents/prepscreen/Img_PrepMenuObjects.png /tmp/chk.4bpp
python3 - <<'PY'
import sys
sys.path.insert(0, 'tools/scripts')
import lzss_lib
from PIL import Image

base = bytes(lzss_lib.lz77_decomp_data(0x31A268))    # roms/fe6.gba 里的原图
im = Image.open('contents/prepscreen/Img_PrepMenuObjects.png').convert('P')
px, cols = im.load(), im.width // 8

def tile(t):
    bx, by = (t % cols) * 8, (t // cols) * 8
    out = bytearray()
    for y in range(8):
        for x in range(0, 8, 2):
            out.append((px[bx + x + 1, by + y] << 4) | px[bx + x, by + y])
    return bytes(out)

diff = [t for t in range((im.width // 8) * (im.height // 8)) if tile(t) != base[t*32:(t+1)*32]]
print(len(diff), 'tiles differ:', [hex(t) for t in diff])
PY
```

期望：数量等于你改动涉及的 tile 数，**其余全部与 base ROM 逐字节相同**（本例 18 块变、
174 块不变）。数量不对说明改到了别的地方，或者 PNG 被重新编码污染了空 tile。

### 6.2 确认新图真的进了 ROM

```bash
tools/gbagfx/gbagfx contents/prepscreen/Img_PrepMenuObjects.png /tmp/chk.4bpp
tools/gbagfx/gbagfx /tmp/chk.4bpp /tmp/chk.4bpp.lz
python3 -c "
d = open('fe6re.gba', 'rb').read(); p = open('/tmp/chk.4bpp.lz', 'rb').read()
print('new sheet lz in fe6re.gba:', p in d)"
```

`make all` 产出的 `fe6re.gba` 里必须能搜到这条 LZ 流（gbagfx 的压缩是确定性的）。

### 6.3 按 OAM 重拼 sprite 掩码

只挪位置、不改字形时，这一条能证明"屏幕上一个像素都没变"：

```python
from PIL import Image


def render(png, pieces):
    px = Image.open(png).convert('P').load()

    def obj(base, w, h):
        out = [[0] * w for _ in range(h)]
        for ty in range(h // 8):
            for tx in range(w // 8):
                n = base + ty * 0x20 + tx          # 2D mapping
                bx, by = (n % 32) * 8, (n // 32) * 8
                for y in range(8):
                    for x in range(8):
                        out[ty * 8 + y][tx * 8 + x] = px[bx + x, by + y]
        return out

    canvas = [[0] * 80 for _ in range(16)]
    for base, w, h, ox in pieces:
        o = obj(base, w, h)
        for y in range(h):
            for x in range(w):
                if o[y][x]:
                    canvas[y][ox + x] = o[y][x]
    return canvas


old = render('/tmp/old.png', [(0x86, 32, 16, 0), (0x8A, 32, 16, 32), (0x8E, 16, 16, 64)])
new = render('contents/prepscreen/Img_PrepMenuObjects.png', [(0x8E, 32, 16, 0), (0x92, 32, 16, 32), (0x96, 16, 16, 64)])
print('sprite identical:', old == new)
```

`/tmp/old.png` 取改动前的版本：
`git show <改动前的 commit>:contents/prepscreen/Img_PrepMenuObjects.png > /tmp/old.png`
（本仓库 `HEAD` 已经是改后版本时，别用 `HEAD`）。

### 6.4 构建与常规检查

```bash
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
export PATH=$PATH:/opt/devkitpro/tools/bin      # gbafix 在这里，缺了会在链接后报
                                               # "gbafix: Not a directory"
make all
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'   # 必须无输出
```

---

## 7. 坑

1. **图不能加长**。sheet 尺寸受 VRAM 里下一块区域的约束（本例 `0x240 + 0xC0 = 0x300`，
   即 0x6000 起的描述文字区）。要更多 tile 只能换更大的落点或挪走后面的东西。
2. **`_palN` 副本漏改**。`f52f96de` 就只改了主图、把 `_pal2` 留成旧内容。改完用
   §3 的网格比一遍两张图的索引是否一致。
3. **gbagfx 只吃 P 模式 PNG**。RGB / RGBA 直接 `has an unsupported color type`，
   `.gbapal` 更是 `does not contain a palette`。用 PIL 存回去时保持 `convert('P')`。
4. **中间产物别手改，也别依赖它们还在**。`.4bpp` / `.gbapal` / `.lz` 在 `.gitignore` 里，
   是每次构建现生成的，工作树里不一定留得住；验证要用的 `.4bpp` 自己用 gbagfx 生成到 `/tmp`。
5. **4bpp 的低 nibble 是左像素**，反过来写整张图会左右错一格（看起来像"字糊了"）。
6. **`OAM2_CHR` 只有 9 位**（`& 0x3FF`）。`OBCHR 0x240 + 0x96 = 0x2D6` 没问题，再大就会绕回。
7. **2D / 1D mapping 结论相反就会错位**。本仓库是 2D；如果哪天有人设了
   `obj_mapping = 1`，同一个 tile base 出来的图会完全不同。
8. **`OAM1_X` 改的是屏幕位置，不是图块内容**。挪图块内容必须同时改 `OAM2_CHR`，
   只改一个就会"字跑了、图没动"（或反之）。
9. **PNG 提交是二进制**。commit message 写清：动了哪些 tile、其余 tile 与 `roms/fe6.gba`
   逐字节相同、验证命令与结果。
10. **`make clean` 会删掉所有产物**，之后第一次 `make all` 会先跑 `assets`
    （`incbin_assets.py` 收集所有 `.incbin` 路径再逐个构建），所以缺资源时不要去手动
    拼 `.lz`，直接 `make all`。
11. **别用取色工具改图**。调色板是从 PNG 的调色板生成的（`.gbapal`），换一个颜色会连带
    改 ROM 里的调色板，影响所有共用该 bank 的图。
12. **`src/**` 下的 PNG 同样适用**（`PNG_FILES` 扫 `src` + `contents`），流程不变。

---

## 8. 案例：把 SKILL EDIT 标题挪到 ITEM EDIT 下面（`28b646fb`）

1. 目标：图里三个标题按一列排（`MENU SELECT` (112,0)、`ITEM EDIT` (112,16)、
   `SKILL EDIT` 原本在 (48,32) 漂着）。
2. 先用 §3 的网格确认：第三行 tile 里 `48..127` 是旧字，`112..191` 全空。
3. 把 80x16 的块整体平移 +64px 到 (112,32)，同步 `_pal2`（用主图的索引）。
4. tile 落点从 `0x86/0x8A/0x8E` 变成 `0x8E/0x92/0x96`（每行 tile 平移 8 格：
   `0x86+8=0x8E`，第二行 `0xA6+8=0xAE` 等）。
5. 验证：18 块 tile 变、174 块与 base ROM 一致；新 LZ 流进 `fe6re.gba`；按 OAM 重拼的
   掩码与改动前逐像素相同；`make all` 通过、无 `__aeabi_*div`。

---

## 9. 检查清单

- [ ] 图尺寸没变，落点 tile 区间没人抢（`grep OBCHR_`）
- [ ] 主图 + 所有 `_palN` 副本都改了，索引一致
- [ ] `OAM2_CHR` 跟着落点改，`OAM1_X` 只表示屏幕偏移
- [ ] PNG→4bpp 逐 tile 对比：只有预期 tile 变，其余与 `roms/fe6.gba` 相同
- [ ] `fe6re.gba` 里能搜到新 LZ 流
- [ ] `make all` 通过、无 `__aeabi_*div`
- [ ] commit message 写清 tile 范围与验证结论（PNG 是二进制 diff）

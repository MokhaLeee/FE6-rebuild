# Banim 调色板布局

> 状态：一份现状记录，2026-12-02 根据当前代码整理。
> 范围：全屏战斗动画（banim，含 C07 handler）。地图快速战斗（manim）的
> info window 不在这里；manim 的 HP/MP 条见 `src/Common/manim/MpAnim.c`。
>
> 相关文档：`docs/banim-hpcost.md`、`docs/banim-triangle-attack-trim.md`
> （OBJ 8 / 10 为何空闲）、`src/Common/banim/C07/README.md`。

---

## 0. 结论摘要

1. **调色板布局是写死在 enum 里的**：`include/banim.h` 的
   `enum video_banim` 给出 BG 0..4、6..7 与 OBJ 0..14 的语义名字，
   BG 5、BG 8..15 与 OBJ 15 没有正式名字，靠使用处约定。

2. **BG 0..5 是 UI / 特效 / 文字，BG 6..15 是战斗背景**。背景是整块 10 组：
   `PutBanimBgPAL()` 把压缩背景调色板解压到 `PAL_BG(6)`，`gPal_Banim[0xA0]`
   一次备份/恢复 10 组。

3. **OBJ 8 / 10 自 2026-12-02 起空闲**。它们原本是三角攻击同伴调色板
   （`OBPAL_EFX_UNIT_BAK_L/R`），banim 侧三角攻击裁剪后已无写入者。
   其余 OBJ 0..7、9、11..14 仍然固定占用。OBJ 15 是唯一的"hack 共享槽"：
   `EfxAnimNumber`（HP cost 飘字）和 C07 技能框文字都写 15，两者同时出现
   会互相覆盖调色板。

4. **BG 0 是唯一看起来可用的空槽**：没有整组写入，只有
   `PAL_BG_COLOR(0, 0) = RGB(0, 0, 0)`（背景黑边/透明色）会碰它的
   color 0。用之前要确认 HP 条框架的 TSA 没有引用 palette 0。

5. **给战斗里加新的条/图标时**：OBJ 8 / 10 现在可自由使用；其它糟位已满，
   抢 15 会和飘字、技能框冲突。走 BG 图层是零 OBJ 压力的方案。

---

## 1. 总布局

GBA 硬件调色板是 512 字节：

```
0x000..0x1FF  BG  0..15   （每组 16 色，32 字节）
0x200..0x3FF  OBJ 0..15
```

本仓库用 `gPal[0x200]`（512 个 u16）同时覆盖两块：

- `PAL_BG(n)` = `gPal[n * 16]`，BG 0..15；
- `PAL_OBJ(n)` = `gPal[(n + 16) * 16]`，OBJ 0..15。

定义见 `include/hardware.h` 的 `PAL_BG()` / `PAL_OBJ()`。注意
`PAL_OFFSET(n)` 是"u16 下标偏移"，不是字节偏移；`0x100` 正好是
BG 区结束、OBJ 区开始。

---

## 2. BG 调色板（0..15）

| 槽 | 常量 | 用途 | 写入者 | 生命周期 |
|---|---|---|---|---|
| 0 | `BGPAL_EFX_0` | 基本空闲（推断）；仅 color 0 被设为黑（背景透明色/黑边） | `banim_bg.c` 的 `PutBanimBG()` 写 `PAL_BG_COLOR(0, 0)` | 每场战斗 |
| 1 | `BGPAL_EFX_SPELL_BG` | 魔法背景 BG1 + 升级框（levelup frame） | `SpellFx_RegisterBgPal()` 写 BG 1；`banim_ekrlvup.c` 写 `Pal_LevelUpFrame` | 每招/升级 |
| 2 | `BGPAL_EFX_2` | 左侧名字框文字色 | `banim_ekrmisc.c` 的 `EfxPrepareScreenFx()`：`ApplyPalette(Pal_Text, 2)` + `Pal_08112CD4[阵营]` | 开场一次 |
| 3 | `BGPAL_EFX_3` | 右侧名字框文字色 | 同上（`Pal_Text, 3` + `Pal_08112CD4[阵营]`） | 开场一次 |
| 4 | `BGPAL_EFX_4` | 左侧地形特效（terrain fx）；升级地形 fx 左 | `EkrDispUp_PutTerrainfx()` 的 `desc->pal_l = 4`；`NewEkrTerrainfx()` 写 `gPal + PAL_OFFSET(4)`；`banim_ekrlvup.c` 的 `buf->pal_l = OBPAL_EFX_4`（`bg_index = BG_2` 分支） | 开场/升级 |
| 5 | （未命名） | 右侧地形特效；升级地形 fx 右 | `desc->pal_r = 5`；`banim_ekrlvup.c` 的 `buf->pal_r = OBPAL_EFX_5`（`bg_index = BG_2` 分支） | 开场/升级 |
| 6..15 | `BGPAL_EFXDRAGON_L/R = 6/7` | 整块战斗背景（10 组） | `PutBanimBgPAL()` → `PAL_BG(6)`；龙战/竞技场覆盖 6/7 | 每场战斗 |

补充：

- `gPal_Banim[0xA0]` 是 BG 6..15 的备份区，`banim_efxflashing.c` 用
  `CpuFastCopy(gPal + BGPAL_OFFSET(6), gPal_Banim, 0x140)` 备份、再写回。
  `EfxPalBlackInOut(gPal, 6, 10, ...)` 会让整块背景闪黑。
- 名字文字（BG 2/3）也被 HP 条框架使用：`EkrGauge_Loop()` 里
  `FillBGSafelyRect(..., 2, 0x80)` / `(..., 3, 128)` 把框架 tile 的
  调色板设成 2/3。
- BG 4/5 被 Idunn 的变身/黑化效果临时压暗：
  `EfxPalBlackInOut(PAL_BG(BGPAL_EFX_0), 4, 2, ...)` 实际作用在 4/5。

---

## 3. OBJ 调色板（0..15）

| 槽 | 常量 | 用途 | 写入者 | 生命周期 |
|---|---|---|---|---|
| 0 | `OBPAL_EFX_SYSTEM_OBJ` | 系统物件（光标/箭头/系统图标） | `NewEkrGauge()` 写 `Pal_SystemObjects` | 每场战斗 |
| 1 | `OBPAL_EFX_SPELL_BG` | 升级特效 OAM（`Pal_LvupApfx`） | `banim_ekrlvup.c` | 升级 |
| 2 | `OBPAL_EFX_SPELL_OBJ` | 魔法前景 OAM | `SpellFx_RegisterObjPal()` | 每招 |
| 3 | `OBPAL_EFX_FACE` | 必杀 cutin 脸 / 升级左地形 fx | `banim_ekrlvup.c` 的 `desc->pal_l`；C07 cutin 备份恢复 | 必杀/升级 |
| 4 | `OBPAL_EFX_4` | 升级右地形 fx（`bg_index = -1` 的 OAM 版） | `banim_ekrlvup.c` 的 `desc->pal_r` | 升级 |
| 5 | `OBPAL_EFX_5` | 左侧 HP 条填充 | `NewEkrGauge()` 写 `Pal_EkrGauge_081131A4 + 左阵营` | 每场战斗 |
| 6 | `OBPAL_EFX_BG` | 右侧 HP 条填充 | `NewEkrGauge()` 写 `Pal_EkrGauge_081131A4 + 右阵营` | 每场战斗 |
| 7 | `OBPAL_EFX_UNIT_L` | 左侧单位本体 | `AutoLeftOam.c` 写 `gBanimPaletteLeft + PAL_OFFSET(阵营)` | 每场战斗 |
| 8 | `OBPAL_EFX_UNIT_BAK_L` | **空闲**（原左侧三角攻击同伴调色板） | 无（`AutoLeftOam.c` 的写入已随 banim 三角攻击删除） | — |
| 9 | `OBPAL_EFX_UNIT_R` | 右侧单位本体 | `AutoLeftOam.c` 写 `gBanimPaletteRight + PAL_OFFSET(阵营)` | 每场战斗 |
| 10 | `OBPAL_EFX_UNIT_BAK_R` | **空闲**（原右侧三角攻击同伴调色板） | 无（同上） | — |
| 11 | `OBPAL_EFXHPBAR_L` | 左 HP 条颜色变化（紫 → 绿闪烁/回血） | `NewEkrGauge()` 写紫色；`banim_efxflashing.c` 换绿/紫 | 每场战斗/动态 |
| 12 | `OBPAL_EFXHPBAR_R` | 右 HP 条颜色变化 | 同上 | 每场战斗/动态 |
| 13 | `OBPAL_EFX_ITEM_L` | 左侧武器图标 | `NewEkrGauge()` 的 `ApplyIconPalette` | 每场战斗 |
| 14 | `OBPAL_EFX_ITEM_R` | 右侧武器图标 | 同上 | 每场战斗 |
| 15 | （无正式名字） | `EfxAnimNumber` 飘字 + C07 技能框文字 | `EfxAnimNumber.c` 的 `OBPAL_EFX_ANIMNUM = 15`；`efxskillbox.c` 的 `TEXT_OBJ_PAL = 0xF` | 攻击轮/技能框 |

---

## 4. 几个容易看错的点

### 4.1 名字叫 `OBPAL_EFX_BG`，实际是 OBJ 6

`OBPAL_EFX_BG = 6` 在 OBJ 区是"右侧 HP 条填充色"
（`Pal_EkrGauge_081131A4 + 右阵营`），不是背景。背景用的是 BG 6..15。

`PutBanimBgTSA()` 里把 `OBPAL_EFX_BG` 传给 `EfxTmCpyBG()` 的 palette
参数，那是指 BG 6；两个 6 只是数值相同，别混。

同样有一层歧义：`OBPAL_EFX_4` / `OBPAL_EFX_5` 的值是 4/5。在
`NewEkrTerrainfx()` 的 `bg_index >= 0` 分支里它们会被当成 **BG** 4/5
（`gPal + PAL_OFFSET(4)`），只有 `bg_index == -1` 分支才当 OBJ
（`gPal + 0x100 + PAL_OFFSET(4)`）。同一个常量名，落在哪个区取决于调用点
的 `bg_index`，看代码时要顺着参数查。

`OBPAL_EFX_SPELL_BG`（值 1）也是两边都用：BG 1 是魔法背景/升级框，
OBJ 1 是升级特效 OAM。`EfxTmCpyBG(..., OBPAL_EFX_SPELL_BG, ...)` 里的
参数是 BG 1；`PAL_OBJ(OBPAL_EFX_SPELL_BG)` 才是 OBJ 1。见到这个常量先看
调用者传的是 BG 还是 OBJ 编号。

### 4.2 `PAL_BG(0)` + 绝对组号会跨到 OBJ

`EfxPalBlackInOut(pal_buf, line, length, ref)` 的 `line` 是**绝对调色板
组号**，不是区内的 slot：

- `EfxPalBlackInOut(PAL_BG(0), 2, 4, ...)` → BG 2..5（名字文字 + 地形）；
- `EfxPalBlackInOut(PAL_BG(0), 0x13, 0xC, ...)` → 从第 0x13 组（19）
  开始 12 组，即 OBJ 3..14（升级时压暗所有脸/单位/图标）；
- `EfxPalBlackInOut(gPal + 0x100 + PAL_OFFSET(n), ...)` 才是显式写 OBJ n。

### 4.3 `gEkrGaugeBuf` 不是调色板

`gEkrGaugeBuf[0x800]` 是 HP 条**填充图块的数据缓冲**，由
`EkrGauge_BuildFillTiles()` 用 `Pal_08113224` 的颜色池拼出来，最后
`RegisterDataMove(..., OBJ_VRAM0 + 0x3000, 0x800)` 送进 OBJ VRAM。
它和调色板槽是两回事，别把它当 palette。

### 4.4 HP 条是"BG0 框架 + OAM 填充"两层

- 框架：`EkrGauge_Loop()` 写 `gBg0Tm`，用 BG 调色板 2/3；
- 填充：OAM 图块，用 OBJ 调色板 5/6；
- 颜色闪烁：OBJ 11/12。

所以给战斗加一条新条，如果走 BG0，可以完全避开 OBJ 调色板。

---

## 5. 共享与冲突

| 资源 | 共享方 | 是否冲突 | 说明 |
|---|---|---|---|
| OBJ 15 | `EfxAnimNumber` / C07 技能框文字 | **会冲突** | 两者都 `ApplyObPalette` 到 15；同时出现时后写的覆盖先写的 |
| OBJ 3 | cutin 脸 / 升级左地形 fx | 不同阶段 | 必杀 vs 升级 |
| BG 1 | 魔法背景 / 升级框 | 不同阶段 | 攻击 vs 战后升级 |
| BG 4/5 | 地形 / 升级地形 fx / Idunn 黑化 | 不同阶段或可恢复 | Idunn 效果结束时写回；升级时按 `buf->pal_l/pal_r` 重新写 |
| BG 6..15 | 背景 / 龙战 / 竞技场 | 整块覆盖 | 背景本身是 10 组，不是单组 |

---

## 6. 对"战斗动画里画 MP 条"的结论

1. **优先用 OBJ 8 / 10**：这两槽随 banim 三角攻击裁剪而空闲，没有其它写入者。
   次选 BG 图层（见下一条）。不要抢 OBJ 15：它与 HP cost 飘字、技能框文字共享，
   硬抢会让文字串色。

2. **走 BG 图层（如 BG0）**：
   - 用 BG 调色板 0（基本空闲）或复用 2/3（文字色）；
   - 位置排在 HP 条框架下方，直接写 `gBg0Tm`；
   - 需要确认 BG chr 空间有空的 tile 区（`BGCHR_BANIM_080/0xA0/0xAC/`
     `0xBA/0xC6/0x100/0x106` 已占，需查尾部）。
   - 这条路线不碰 OBJ 调色板，也不影响现有的 HP 条/单位/图标。

3. 如果只想要"看得见 MP 在动"而不坚持条：
   - 复用 `EfxAnimNumber` 飘 `+N` / `-N`，代价是 OBJ 15 的共享；
   - 或者只在 manim 的 info window 里加 MP 条（BG，零 OBJ 压力）。

---

## 7. 文件索引

| 内容 | 位置 |
|---|---|
| 调色板语义 enum | `include/banim.h` 的 `enum video_banim` |
| `PAL_BG` / `PAL_OBJ` | `include/hardware.h` |
| 背景调色板加载 | `src/Common/banim/source/banim_bg.c` 的 `PutBanimBgPAL()` |
| 名字文字/地形 fx | `src/Common/banim/source/banim_ekrmisc.c` 的 `EfxPrepareScreenFx()` / `EkrDispUp_PutTerrainfx()` |
| 地形调色板写入 | `src/Common/banim/source/banim_ekrterrainfx.c` 的 `NewEkrTerrainfx()` |
| HP 条/图标初始化 | `src/Common/banim/source/banim_ekrgauge.c` 的 `NewEkrGauge()` |
| HP 条每帧绘制 | `src/Common/banim/source/banim_ekrgauge.c` 的 `EkrGauge_Loop()` |
| 升级特效调色板 | `src/Common/banim/source/banim_ekrlvup.c` |
| 背景闪黑/恢复 | `src/Common/banim/source/banim_efxflashing.c` |
| 调色板变黑/变白 | `src/Common/banim/source/banim_efxutils.c` 的 `EfxPalBlackInOut()` |
| 单位调色板加载 | `src/Common/banim/hacks/AutoLeftOam.c` |
| HP cost 飘字 | `src/Common/banim/hacks/EfxAnimNumber.c` |
| C07 技能框文字 | `src/Common/banim/C07/efxskillbox.c` |

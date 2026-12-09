# Banim 调色板布局

> 状态：一份现状记录，2026-12-02 根据当前代码整理。
> 范围：全屏战斗动画（banim，含 C07 handler）。地图快速战斗（manim）的
> info window 不在这里；manim 的 HP/MP 条见 `src/Common/manim/MpAnim.c`。
>
> 相关文档：`docs/develop-notes/banim-hpbar.md`（HP 条的四层颜色与实现）、
> `docs/develop-notes/banim-hpcost.md`、`docs/develop-notes/banim-triangle-attack-trim.md`
> （OBJ 8 / 10 为何空闲）、`src/Common/banim/C07/README.md`。

---

## 0. 结论摘要

1. **调色板布局写在 `include/banim.h` 的 `enum video_banim` 里**：
   BG 0..15 与 OBJ 0..15 都有语义名字（BG 6..15 只给块首和龙战两个别名）。
   代码里用这些常量；需要绝对组号时用 `OBPAL_GROUP(n)`，不要手写
   `0x10 + n`。

2. **BG 0..5 是 UI / 特效 / 文字，BG 6..15 是战斗背景**。背景是整块 10 组：
   `PutBanimBgPAL()` 把压缩背景调色板解压到 `PAL_BG(BGPAL_EFX_BG)`，
   `gPal_Banim[0xA0]` 一次备份/恢复 10 组。

3. **OBJ 6 / 8 / 10 空闲**。OBJ 6 原是右侧仪表读数，左右两侧并成一套
   灰色 palette 后合并进 OBJ 5（`OBPAL_EFX_GAUGE_NUM`）；它后来一度给 MP 条
   单独占用，现在 MP 条改为复用 HP 条填充 bank（`OBPAL_EFX_HPBAR_FILL_L/R`），
   OBJ 6 又空了出来。原先左侧的 MISS / NO DAMAGE 字样借的就是 6，现在两侧都
   改读 5。
   OBJ 8 / 10（`OBPAL_EFX_SPARE_L/R`）原本是三角攻击同伴调色板，banim 侧
   三角攻击裁剪后无资产引用（OAM 资产里没有 palette 8/10）。剩下的唯一
   写入者是 `banim_dragonfx_fae.c` 的 `EkrFae_StartTransfer()`：神龙变身
   时把龙形调色板写进本侧 SPARE 槽，写进去没人读，属遗留代码。其余
   OBJ 1..5、7、9、11..14 仍然固定占用。
   OBJ 15（`OBPAL_EFX_TEXT`）是共享槽：`EfxAnimNumber`（HP cost 飘字）、
   C07 技能框文字、升级立绘的脸图都写 15，同时出现会互相覆盖调色板。

4. **OBJ 1 / 2 是一对相邻组**，不是两个独立槽：升级画面里能力涨点的
   数字要“两套循环色”，`StartManimLevelUpStatGainLabels()` 会同时写
   `pal` 和 `pal+1` 两组，而传入的 `pal` 就是 `OBPAL_EFX_LVUP`（1）。
   所以 `OBPAL_EFX_SPELL_OBJ`（2）本来就是那第二组色，OBJ 2 另外还被
   升级弹窗的武器图标分时占用。三者靠时间互斥共用 1/2 两组，
   **不要把它们“合并”成一个槽**，理由见 §3.1。

5. **BG 0（`BGPAL_EFX_CLEAR`）是唯一看起来可用的空槽**：没有整组写入，
   只有 `PAL_BG_COLOR(BGPAL_EFX_CLEAR, 0) = RGB(0, 0, 0)`（背景黑边/
   透明色）会碰它的 color 0。用之前要确认 HP 条框架的 TSA 没有引用
   palette 0。

6. **给战斗里加新的条/图标时**：OBJ 6 / 8 / 10 现在可自由使用（8 / 10 顺手
   删掉 `EkrFae_StartTransfer()` 里那两行更干净）；其它槽位已满，抢 15 会和
   飘字、技能框冲突。走 BG 图层是零 OBJ 压力的方案。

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
| 0 | `BGPAL_EFX_CLEAR` | 基本空闲（推断）；仅 color 0 被设为黑（背景透明色/黑边） | `banim_bg.c` 的 `PutBanimBG()` 写 `PAL_BG_COLOR(BGPAL_EFX_CLEAR, 0)` | 每场战斗 |
| 1 | `BGPAL_EFX_SPELL_BG` | 魔法背景 BG1 + 升级框（levelup frame） | `SpellFx_RegisterBgPal()` 写 BG 1；`banim_ekrlvup.c` 写 `Pal_LevelUpFrame` | 每招/升级 |
| 2 | `BGPAL_EFX_NAME_L` | 左侧名字框文字色 | `banim_ekrmisc.c` 的 `EfxPrepareScreenFx()`：`ApplyPalette(Pal_Text, BGPAL_EFX_NAME_L)` + `Pal_08112CD4[阵营]` | 开场一次 |
| 3 | `BGPAL_EFX_NAME_R` | 右侧名字框文字色 | 同上（`Pal_Text, BGPAL_EFX_NAME_R` + `Pal_08112CD4[阵营]`） | 开场一次 |
| 4 | `BGPAL_EFX_TERRAIN_L` | 左侧地形特效（terrain fx）；升级地形 fx 左 | `EkrDispUp_PutTerrainfx()` 的 `desc->pal_l`；`NewEkrTerrainfx()` 写 `gPal + PAL_OFFSET(BGPAL_EFX_TERRAIN_L)`；`banim_ekrlvup.c` 的 `buf->pal_l`（`bg_index = BG_2` 分支） | 开场/升级 |
| 5 | `BGPAL_EFX_TERRAIN_R` | 右侧地形特效；升级地形 fx 右 | `desc->pal_r`；`banim_ekrlvup.c` 的 `buf->pal_r`（`bg_index = BG_2` 分支） | 开场/升级 |
| 6..15 | `BGPAL_EFX_BG`（10 组） | 整块战斗背景 | `PutBanimBgPAL()` → `PAL_BG(BGPAL_EFX_BG)`；龙战/竞技场的单位本体占首/次组（`BGPAL_EFX_DRAGON_L/R`） | 每场战斗 |

补充：

- `gPal_Banim[0xA0]` 是 BG 6..15 的备份区，`banim_efxflashing.c` 用
  `CpuFastCopy(gPal + BGPAL_OFFSET(BGPAL_EFX_BG), gPal_Banim, 0x140)` 备份、
  再写回。`EfxPalBlackInOut(gPal, BGPAL_EFX_BG, 10, ...)` 会让整块背景闪黑。
- 名字文字（BG 2/3）也被 HP 条框架使用：`EkrGauge_Loop()` 里
  `FillBGSafelyRect(..., BGPAL_EFX_NAME_L, 0x80)` /
  `(..., BGPAL_EFX_NAME_R, 128)` 把框架 tile 的调色板设成 2/3。
- BG 4/5 被 Idunn 的变身/黑化效果临时压暗：
  `EfxPalBlackInOut(gPal, BGPAL_EFX_TERRAIN_L, 2, ...)` 实际作用在 4/5。

### 2.1 背景块的 10 组里，最后 1 组是富裕的

`BGPAL_EFX_BG` 名义上覆盖 BG 6..15 共 **10 组**，但实际不会用满：

- **原版 27 张背景最多只占 9 组**，没有一张用到 10 组。逐张实测（哪些组、
  多少种颜色、chr/tsa 共用情况）见 `gamedata/banim-data/bg/palette-usage.md`。
  用到 9 组的是 1/17 号（跳过组 2）和 4/19 号（跳过组 4），其余 2..8 组。
- 也就是说 `BGPAL_EFX_BG + 9`（即 **BG 15**）在"背景只用 9 组"的前提下是
  **空出来的整组**：`PutBanimBgPAL()` 解压的是背景自己的 pal 块，只要那份
  数据只定义 9 组，第 10 组就没人写、没人读。

**约定（此后提交的背景素材都按这条走）**：

1. 新背景的调色板**最多 9 组**（`BGPAL_EFX_BG + 0 .. + 8`），把
   `BGPAL_EFX_BG + 9`（BG 15）留空，保持"最后 1 组富裕"这个特性
   （demo 背景同样遵守）。
2. 将来确实需要引入新的调色板数据时，**优先裁剪背景的调色板**来腾空间
   —— 把某张背景从 9 组降到 8 组、或按需再降，而不是去动 OBJ 区或改
   `BGPAL_EFX_BG` 的起始位置。
3. 如果某天要更激进地回收，可以只在配置上允许展示**满足"≤9 组"特性**的
   背景（把用满 10 组的背景挡掉），这样 BG 15 始终可用。

> 注意：`EfxPalBlackInOut(gPal, BGPAL_EFX_BG, 10, ...)` 这类"整块压黑"
> 仍按 10 组处理，BG 15 即便没有背景数据也只是被涂黑，没有副作用。

---

## 3. OBJ 调色板（0..15）

| 槽 | 常量 | 用途 | 写入者 | 生命周期 |
|---|---|---|---|---|
| — | **（已裁掉）** | 原本只有 WTA 箭头用 | 箭头改用 5 后该槽不再写入 | — |
| 1 | `OBPAL_EFX_LVUP` | 升级特效 OAM（`Pal_LvupApfx`）；同一组随后被升级数字的第一套循环色占用 | `banim_ekrlvup.c` 的 `EkrLvup_InitLevelUpBox()`；`StartManimLevelUpStatGainLabels()` | 升级 |
| 2 | `OBPAL_EFX_SPELL_OBJ` | 魔法前景 OAM（含转职 `NewEkrClassChg`、人龙变身 `StartManaketeTransferAnim`）；**同时**是升级数字的第二套循环色（`pal+1`） | `SpellFx_RegisterObjPal()`；`StartManimLevelUpStatGainLabels()` | 每招 / 升级 |
| 2 | `OBPAL_EFX_POPUP_ICON` | 升级弹窗的武器图标（同一组，别名） | `ekrpopup.c` 的 `ApplyIconPalette(..., OBPAL_GROUP(...))` | 弹窗 |
| 3 | `OBPAL_EFX_TERRAIN_L` | 地形 fx 的 OAM 版（左）：升级左地形 / 震屏地形 | `banim_ekrlvup.c` 的 `desc->pal_l`；`banim_efxquake.c` | 升级/震屏 |
| 3 | `OBPAL_EFX_FACE` | 战斗事件里说话的立绘（同一组，别名） | `event.c` 的 `gFightEventFaceConfig[]` | 战斗事件 |
| 4 | `OBPAL_EFX_TERRAIN_R` / `OBPAL_EFX_KAITEN` | 地形 fx 的 OAM 版（右）：升级右地形；**同一组**还给战斗开场"旋转基底"精灵用（`Pal_EkrBaseKaiten`，只有 2 色），Refresh 时那笔染色（`EfxPalModifyPetrifyEffect()`）也写这里 | `banim_ekrlvup.c` 的 `desc->pal_r`；`banim_ekrbattleintrofx.c` 的 `CpuFastSet(Pal_EkrBaseKaiten, gPal + OBPAL_OFFSET(OBPAL_EFX_KAITEN), 1)` / `EfxPalModifyPetrifyEffect()` | 升级 / 开场 / Refresh |
| 5 | `OBPAL_EFX_GAUGE_NUM` | **左右共用**的仪表读数：HP 数字、HIT / DMG / CRT 三行、两侧小框；**另外 WTA 箭头也读这一组**（索引 12 / 14 / 15）；banim 的 MISS / NO DAMAGE 字样（`banim_efxhit.c` 的 `EfxDamageMojiEffectOBJ()`）两侧也都用 5 | `NewEkrGauge()` 写一次 `Pal_EkrGaugeChar`（不再 `+ 阵营`） | 每场战斗 |
| 6 | （无名字） | **空闲**：曾是右侧仪表读数（左侧 MISS / NO DAMAGE 字样也借它），后短暂给 MP 条做专用 bank | 无（MP 条改用 11 / 12，见 §6；文字也改读 5） | — |
| 7 | `OBPAL_EFX_UNIT_L` | 左侧单位本体 | `AutoLeftOam.c` 写 `gBanimPaletteLeft + PAL_OFFSET(阵营)`；`banim_ekrmain.c` 用它设 `gAnims` 的 palette | 每场战斗 |
| 8 | `OBPAL_EFX_SPARE_L` | **空闲**（原左侧三角攻击同伴调色板） | 仅 `banim_dragonfx_fae.c` 的神龙变身写一份没人读的副本 | — |
| 9 | `OBPAL_EFX_UNIT_R` | 右侧单位本体 | `AutoLeftOam.c` 写 `gBanimPaletteRight + PAL_OFFSET(阵营)`；`banim_ekrmain.c` 同上 | 每场战斗 |
| 10 | `OBPAL_EFX_SPARE_R` | **空闲**（原右侧三角攻击同伴调色板） | 同上 | — |
| 11 | `OBPAL_EFX_HPBAR_FILL_L` | 左 HP 条**填充本体**，也是变色目标 | `NewEkrGauge()` 写 `Pal_EkrGaugeHpBar1 + 左阵营`；`banim_efxflashing.c` 改写 | 每场战斗/动态 |
| 12 | `OBPAL_EFX_HPBAR_FILL_R` | 右 HP 条填充本体 | 同上 | 每场战斗/动态 |
| 13 | `OBPAL_EFX_ITEM_L` | 左侧武器图标 | `NewEkrGauge()` 的 `ApplyIconPalette` | 每场战斗 |
| 14 | `OBPAL_EFX_ITEM_R` | 右侧武器图标 | 同上 | 每场战斗 |
| 15 | `OBPAL_EFX_TEXT` | `EfxAnimNumber` 飘字 + C07 技能框文字 + 升级立绘的脸图 | `EfxAnimNumber.c`；`efxskillbox.c` 的 `TEXT_OBJ_PAL`；`banim_ekrlvup.c` 的 `FaceConfig_EkrLevelup[0].palid` | 攻击轮/技能框/升级 |

---

### 3.1 OBJ 1 / 2 是一对：升级数字的双色块

升级画面的能力涨点数字不是单一调色板，而是一对：

- `StartManimLevelUpStatGainLabels(chr, pal, ...)`（`manim.c`）除了写
  `0x10 + pal`，还会写 `0x10 + pal + 1`；
- `ManimLevelUpLabelColor_Loop()` 每 4 帧同时给这两组改色（涨点 / 掉点
  两套循环色），`StartManimLevelUpStatGainLabelAnim()` 里
  `OAM2_PAL(proc->pal + stat_loss)` 就是靠 `+1` 取掉点色。

banim 侧调用时 `pal = OBPAL_EFX_LVUP`（1），所以 **OBJ 1 和 OBJ 2 在升级
画面里是一个整体**，而 OBJ 2 同时也是魔法前景（`OBPAL_EFX_SPELL_OBJ`）。
两者从不重叠（升级画面在回合结束、经验条之后才进），但 **不能合并成一个槽**：

- 若把 `OBPAL_EFX_LVUP` 改成 2：`pal+1` 变成 3 = `OBPAL_EFX_TERRAIN_L`，
  升级数字的颜色循环会覆盖升级地形 fx 的调色板（升级画面正在显示地形，
  `banim_ekrlvup.c` 的 `desc->pal_l = OBPAL_EFX_TERRAIN_L`），同时
  `Pal_LvupApfx` 的火花也被 `Pal_ManimLevelUp` 冲掉。
- 若把 `OBPAL_EFX_SPELL_OBJ` 改成 1：能跑，但 OBJ 2 仍被 `pal+1` 和弹窗
  图标占着，**一个槽都腾不出来**，只是白白增加耦合。

结论：保持 `OBPAL_EFX_LVUP = 1`、`OBPAL_EFX_SPELL_OBJ = 2` 不动；
`include/banim.h` 里的 `OBPAL_EFX_POPUP_ICON`（= 2）和 `OBPAL_EFX_FACE`
（= 3）是刻意写的别名，说明这两个槽被哪些用途分时共用。

---

## 4. 几个容易看错的点

### 4.1 同名不同区：BG 7 是背景，OBJ 7 是单位本体

`BGPAL_EFX_BG + 1`（BG 7）是背景块里的第二组；`PutBanimBgTSA()` /
`PutBanimBgPAL()` 一次处理的是从 BG 6 起的整块。`OBPAL_EFX_UNIT_L`（OBJ 7）
是左侧单位本体的调色板（`AutoLeftOam.c` 写
`gBanimPaletteLeft + PAL_OFFSET(阵营)`，`banim_ekrmain.c` 用它设 `gAnims`
的 palette）。两个 7 只是数值相同，名字已经分开。OBJ 6 曾是右侧仪表
读数，5/6 合并后一度空闲；MP 条曾经占用它，现在 MP 条复用 HP 条填充 bank
（11 / 12），OBJ 6 再次空闲，见 §3 与 §6。

`NewEkrTerrainfx()` 的 `desc->pal_l` / `desc->pal_r` 存的是**槽号**，落在
哪个区由 `desc->bg_index` 决定：`bg_index >= 0` 时按 BG 处理
（`gPal + PAL_OFFSET(desc->pal_l)`，调用点传 `BGPAL_EFX_TERRAIN_L/R`），
`bg_index == -1` 时按 OBJ 处理（`gPal + 0x100 + PAL_OFFSET(desc->pal_l)`，
调用点传 `OBPAL_EFX_TERRAIN_L/R`）。看代码时顺着 `bg_index` 查。

同理 BG 1（`BGPAL_EFX_SPELL_BG`，魔法背景/升级框）和 OBJ 1
（`OBPAL_EFX_LVUP`，升级特效 OAM）是两个槽；`EfxTmCpyBG()` 的 palette
参数永远读 **BG** 区，`OAM2_PAL()` / `ApplyObPalette()` 才是 OBJ 区。

### 4.2 `EfxPalBlackInOut()` 的 `line` 是绝对组号

`EfxPalBlackInOut(pal_buf, line, length, ref)` 的 `line` 是**绝对调色板
组号**，不是区内的 slot，所以传基址统一用 `gPal`、槽号用 `OBPAL_GROUP()`：

- `EfxPalBlackInOut(gPal, BGPAL_EFX_NAME_L, 4, ...)` → BG 2..5（名字文字 + 地形）；
- `EfxPalBlackInOut(gPal, OBPAL_GROUP(OBPAL_EFX_TERRAIN_L), 0xC, ...)` →
  从第 0x13 组（19）开始 12 组，即 OBJ 3..14（升级时压暗所有单位/图标的调色板）。

`OBPAL_GROUP(n)` = `0x10 + (n)`，定义在 `include/hardware.h`；
写单个 OBJ 组用 `gPal + OBPAL_OFFSET(n)`。

### 4.3 `gEkrGaugeBuf` 不是调色板

`gEkrGaugeBuf[0x400]` 是 HP 条**填充图块的数据缓冲**，左右各一块 0x200，
由 `EkrGauge_BuildFillTiles()` 逐格拼出来，最后
`RegisterDataMove(..., OBJ_VRAM0 + 0x3000, 0x400)` 送进 OBJ VRAM。
它和调色板槽是两回事，别把它当 palette。

`Img_EkrGaugeHpBar` 只有 7 个 tile：5 个色层的满格、1 个灰空槽、1 个收尾格。
4bpp 的一个字节正好是两个像素 = **一条血条的一格**，所以拼色是按字节做的：
一格是满格还是空槽由 `c < fill` 决定，取对应 tile 的同一个字节即可，不需要
再做 16 档"部分填充"tile。那张表原名 `Pal_08113224`，名字是错的，它一个
颜色都没有，装的是图块像素；真正的颜色来自 OBJ 11/12（`Pal_EkrGaugeHpBar1`）。

### 4.4 HP 条是"BG0 框架 + OAM 填充"两层

- 框架：`EkrGauge_Loop()` 写 `gBg0Tm`，用 BG 调色板 2/3；
- 填充：OAM 图块，用 OBJ 调色板 **11/12**（`Pal_EkrGaugeHpBar1`）；
- 数字与三行读数：OAM，左右共用 OBJ 调色板 **5**（`Pal_EkrGaugeChar`）；
- 颜色闪烁：改的也是 11/12。

5/6 一度被记成“HP 条填充”，是错的：填充 OAM 的 `oam2` 直接写
`OAM2_PAL(OBPAL_EFX_HPBAR_FILL_L/R)`（= 11/12，见 `EkrGauge_PutHpBar()` 调用点），
仪表读数只出现在 `EKRGAUGE_HIT_OAM2` / `_FRAME_OAM2` / `_ICON_OAM2` 上
（合并后固定用 OBJ 5），画的是 HP 数字、`AnimSprite_EkrGauge_3` 那三行读数
和两侧小框。

所以给战斗加一条新条，如果走 BG0，可以完全避开 OBJ 调色板。

### 4.5 HP 条的四层颜色

一条血条 = 一层 = 40 点，格子恒等于 HP：

| HP | 层 | 颜色 |
|---|---|---|
| 1..40 | 0 | 绿 |
| 41..80 | 1 | 黄 |
| 81..120 | 2 | 红 |
| 121..160 | 3 | 紫 |

蓝（`11/12`）预留给其它用途，没有进这条链。

`fill = hp - 40 * tier`，条宽 `min(40, max_hp)`：

- `fill` 格是当前层颜色；
- 后面的格子是**下一层**的颜色（`tier == 0` 时才是灰空槽），所以紫条掉下去
  会露红、红掉下去露黄、黄掉下去露绿，最后一层见底才见灰；
- 超过 `max_hp` 的格子不画，30 上限的单位满血就是 30 格满条。

四层的颜色都在同一个 16 色 bank 里：`2/5` 绿、`13/14` 黄、`7/8` 红、`9/10` 紫，
灰框 `1/3/4/6` 四层共用，`15` 空着。`Img_EkrGaugeHpBarFlashing.png` 与主图
**像素完全相同**，只是把填充色按 `c + 0.7 * (255 - c)` 提亮、灰框不动，给
`EfxFlashHpBar` / `EfxHpBarColorChange` 用。

绘制细节（逐字节拼格、条宽规则、`EkrGauge_BuildHpBarTm` 的移除）见
`docs/develop-notes/banim-hpbar.md`。

### 4.6 调色板常量全是“槽号”，别名是故意的

`enum video_banim` 里现在有重复数值的条目：

| 常量 | 值 | 说明 |
|---|---|---|
| `OBPAL_EFX_SPELL_OBJ` / `OBPAL_EFX_POPUP_ICON` | 2 | 魔法前景（含转职/人龙）与升级弹窗武器图标分时共用 |
| `OBPAL_EFX_TERRAIN_L` / `OBPAL_EFX_FACE` | 3 | 地形 fx（OAM 版）与战斗事件立绘分时共用 |

它们不是笔误，也不要为了“消除重复”改数值（见 §3.1 的反例）。旧代码里
把弹窗图标写成 `BGPAL_POPUPICON`、把 Forblaze 的 BG 图写成
`BGPAL_EFXMAGIC_1`，前缀 / 语义都不对，已统一到本文件的槽位命名。

---

## 5. 共享与冲突

| 资源 | 共享方 | 是否冲突 | 说明 |
|---|---|---|---|
| OBJ 15 | `EfxAnimNumber` / C07 技能框文字 / 升级脸图 | **会冲突** | 都写 15；同时出现时后写的覆盖先写的 |
| OBJ 1 / 2 | 升级数字双色（`pal` / `pal+1`） | 两槽是一对 | `ManimLevelUpLabelColor_Loop` 同时改这两组，缺一不可 |
| OBJ 2 | 魔法前景 / 升级数字 `+1` / 弹窗图标 | 不同阶段 | 攻击（含转职、人龙变身）vs 升级 vs 弹窗，各自先写后画 |
| OBJ 3 | 地形 fx（OAM 版）/ 战斗事件立绘 | 不同阶段 | 升级、震屏 vs 战斗事件对话 |
| OBJ 5 | 仪表数字、三行读数、两侧小框、WTA 箭头、MISS / NO DAMAGE 字样 | 左右共用同一组 | 两侧不再分阵营色（有意的灰色），与条填充（11/12）是两套颜料 |
| OBJ 11 / 12 | HP 条填充 + MP 条填充 | **同一 bank** | MP 条复用 HP 条的填充 bank；`EfxHpBarColorChange_Loop()` 按索引各自的目标亮度重写这个 bank——四层填充（2/5、7/8、9/10、13/14）和 MP 条的蓝 11/12 各跑各的周期（56~88 帧互不相同），所以谁也不会跟谁同步 |
| OBJ 3 / 4 | 升级地形 fx / 震屏地形 fx | 不同阶段 | 升级 vs 攻击 |
| OBJ 4 | 地形 fx 右 / 开场旋转基底 / Refresh 染色 | 不同阶段 | 升级画面 vs 战斗开场 vs Refresh，不会同时出现；但槽位只有一组，改任何一方都要看另外两方 |
| BG 1 | 魔法背景 / 升级框 | 不同阶段 | 攻击 vs 战后升级 |
| BG 4/5 | 地形 / 升级地形 fx / Idunn 黑化 | 不同阶段或可恢复 | Idunn 效果结束时写回；升级时按 `buf->pal_l/pal_r` 重新写 |
| BG 6..15 | 背景 / 龙战 / 竞技场 | 整块覆盖 | 背景本身是 10 组，不是单组 |

---

## 6. 战斗动画里的 MP 条（现状）

> HP 条改成单行后，`gEkrGaugeBuf` 从 0x800 缩到 0x400，
> `OBJ_VRAM0 + 0x3400` 起的空闲区先被三位 HP 数字拿走 0x3400..0x3500。

1. **已用 0x3500..0x3780 实现绘制层，调色板复用 HP 条填充 bank**：
   - HP 条在 `y+0x8E`、MP 条在 `y+0x95`，即原版 over / main 两条的上下位置，
     内容行间隔 1px；
   - 条宽 `min(40, max_mp)`，一格 = 1 MP；
   - 图块直接复用 `Img_EkrGaugeHpBar` 的 BLUE / EMPTY / END tile；
   - 每侧 10 tile（0x140 B），左右各一块，DMA 到 `0x3500`；
   - 调色板直接用 `OBPAL_EFX_HPBAR_FILL_L/R`（OBJ 11 / 12）：BLUE tile
     用的索引 11 / 12 本来就在这个 bank 里，不再需要自己的一份 ramp；
   - 闪动会重写这个 bank：四层填充与 MP 条的蓝 11/12 各按自己的周期闪
     （56~88 帧互不相同，见 §5）；
   - OBJ 6 因此重新空闲。

2. **还没接战斗数据**：`gEkrGaugeMp` 现在只在 `_SetupBanim()` 里取一次
   `bu->unit.mp`（战斗结束值），条是静止的。逐击扣 MP 需要
   `gBattleHits` 记录每轮 MP delta、`gEfxMpLut`，以及在 C07 里驱动，
   见 `docs/develop-notes/banim-hpbar.md` §6。

3. **后续如果还要加条/图标**：OBJ 6 与 OBJ 8 / 10（`OBPAL_EFX_SPARE_L/R`）
   空闲，用 8 / 10 时顺手删掉 `EkrFae_StartTransfer()` 里那两行没人读的副本。
   不要抢 OBJ 15：它与 HP cost 飘字、技能框文字共享，硬抢会让文字串色。
   BG 图层仍是零 OBJ 压力的备选（BG 0 基本空闲，复用 2/3 文字色）。

---

## 7. 文件索引

| 内容 | 位置 |
|---|---|
| 调色板语义 enum | `include/banim.h` 的 `enum video_banim` |
| banim CHR 分配（只放 CHR，不放调色板） | `include/constants/videoalloc_banim.h` |
| `PAL_BG` / `PAL_OBJ` / `OBPAL_GROUP` | `include/hardware.h` |
| 背景调色板加载 | `src/Common/banim/source/banim_bg.c` 的 `PutBanimBgPAL()` |
| 名字文字/地形 fx | `src/Common/banim/source/banim_ekrmisc.c` 的 `EfxPrepareScreenFx()` / `EkrDispUp_PutTerrainfx()` |
| 地形调色板写入 | `src/Common/banim/source/banim_ekrterrainfx.c` 的 `NewEkrTerrainfx()` |
| HP 条/图标初始化 | `src/Common/banim/source/banim_ekrgauge.c` 的 `NewEkrGauge()` |
| HP 条每帧绘制 | `src/Common/banim/source/banim_ekrgauge.c` 的 `EkrGauge_Loop()` |
| 升级特效调色板 | `src/Common/banim/source/banim_ekrlvup.c` |
| 背景闪黑/恢复 | `src/Common/banim/source/banim_efxflashing.c` |
| 调色板变黑/变白 | `src/Common/banim/source/banim_efxutils.c` 的 `EfxPalBlackInOut()` |
| 单位调色板加载 | `src/Common/banim/hacks/AutoLeftOam.c` |
| 单位精灵的 palette 位 | `src/Common/banim/source/banim_ekrmain.c` 的 `InitLeftAnim()` / `InitRightAnim()` |
| 神龙变身写 SPARE 槽 | `src/Common/banim/efxdragon/banim_dragonfx_fae.c` |
| HP 条四层色与逐字节拼格 | `docs/develop-notes/banim-hpbar.md` |
| HP cost 飘字 | `src/Common/banim/hacks/EfxAnimNumber.c` |
| C07 技能框文字 | `src/Common/banim/C07/efxskillbox.c` |

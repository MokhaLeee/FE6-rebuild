# Banim HP 条：一行四层色

> 状态：已实施，`make all` 通过（未做模拟器验证）。
> 范围：全屏战斗动画的 HP 条（`src/Common/banim/source/banim_ekrgauge.c`）。
> 地图快速战斗的 manim 血条不在这里，见 `src/Common/manim/MpAnim.c`。
>
> 相关文档：`docs/banim-palettes.md`（调色板槽位）、`docs/banim-hpcost.md`
> （HP cost 动画，复用同一条血条）。

---

## 0. 结论摘要

1. **一条血条 = 一层 = 40 点**，最多四层：

   | HP | 层 | 颜色 |
   |---|---|---|
   | 1..40 | 0 | 绿 |
   | 41..80 | 1 | 黄 |
   | 81..120 | 2 | 红 |
   | 121..160 | 3 | 紫 |

   蓝色预留给其它用途，没有接进这条链。

2. **条宽 `min(40, max_hp)`，一格恒等于 1 HP**。上限低于 40 的单位，满血就是
   `max_hp` 格长，后面不画任何格子，所以不会出现"满血却有空位"的误读。

3. **前半段画当前层，后半段画下一层**。紫条掉下去露红、红露黄、黄露绿，只有
   绿层见底才露灰色空槽。掉血是"颜色条从右往左缩、底色从左边涌上来"，不是
   整条换色。

4. **不需要两层 OAM**。4bpp tile 的一个字节 = 两个像素 = 正好一格，所以颜色
   分层是在 RAM 里按字节拼出来的，一个 sprite 就够。

5. 美术从 16 个 tile 缩到 **7 个**（512 → 224 B），`gEkrGaugeBuf` 从 0x800 缩到
   0x400。腾出来的 VRAM 一部分给了 HP 数字（三位数，§3.6），剩下的
   `0x3500..0x3800`（24 个 tile）留给后续的 MP 条。

6. **HP 读数改成了三位**，需要第四位时显示 `??`（§3.6）。

---

## 1. 关键约束：一字节 = 一格

GBA 的 4bpp tile 是 32 字节 = 8 行 × 4 字节，所以**一字节 = 2 像素 = 一行的
一个格子**（分隔线 1px + 填充 1px）。一个 tile 横向正好 4 格。

这条约束决定了整个实现方式：

- 想要"一格用什么颜色"，只是"这个字节从哪个模板来"，不需要为"1 格满 / 2 格满 /
  3 格满"各做一套 tile；
- 颜色分界可以精确到 1 HP，不受 4 格一 tile 的粒度限制；
- 同一条血条里左右两段可以是不同颜色，而不需要两个 sprite 或两张调色板。

旧实现是反过来的：`Img_EkrGaugeHpBar` 存了 16 个"填充档位"tile（0 格到 4 格
满各有若干档），`EkrGauge_BuildHpBarTm()` 按 `hp / max_hp` 选档位，只能整条
一种颜色，而且满 40 点以上要靠上层的小 over 条。

![一格一字节](images/banim-hpbar-cell.png)

10 倍放大：`1/40`、`2/40`、`1/3`、`1/1`、`3/3`、`5/5`。模板里的 4 格只是取字节
的容器，实际只写目标格的那一个字节，同 tile 的另外 3 格保持全 0（透明）。

---

## 2. 显示规则

```
tier  = (hp - 1) / 40     → 0..3（用比较链，见 §3.2）
fill  = hp - 40 * tier    → 1..40
width = min(40, max_hp)   → 条长

格 c：
    c <  fill          → 当前层颜色
    fill <= c < width  → 下一层颜色（tier == 0 时是灰空槽）
    c >= width         → 不画（透明）
```

几个必须解释清楚的边界：

| 输入 | tier | fill | width | 结果 |
|---|---|---|---|---|
| 160/160 | 3 | 40 | 40 | 40 紫 |
| 121/160 | 3 | 1 | 40 | 1 紫 + 39 红 |
| 120/160 | 2 | 40 | 40 | 40 红 |
| 100/100 | 2 | 20 | 40 | 20 红 + 20 黄 |
| 81/100 | 2 | 1 | 40 | 1 红 + 39 黄 |
| 45/45 | 1 | 5 | 40 | 5 黄 + 35 绿 |
| 41/45 | 1 | 1 | 40 | 1 黄 + 39 绿 |
| 40/45 | 0 | 40 | 40 | 40 绿 |
| 30/45 | 0 | 30 | 40 | 30 绿 + 10 灰 |
| 30/30 | 0 | 30 | 30 | 30 绿，后面 10 格不画 |
| 20/30 | 0 | 20 | 30 | 20 绿 + 10 灰，31~40 格不画 |
| 0/30 | 0 | 0 | 30 | 30 灰 |

![各上限的实际条型](images/banim-hpbar-tiers.png)

从上到下：160/160、121/160、80/160、45/45、43/45、41/45、40/45、30/45、
100/100、81/100、80/100、41/160、30/30、20/30、0/30。

注意 `tier` 用的是 `(hp - 1)` 语义而不是 `hp / 40`：

- `hp = 40` 必须落在 tier 0、fill 40（满绿）；写成 `hp / 40` 会得到 tier 1、
  fill 0，画出"黄 0 格 + 绿 40 格"的错帧；
- `hp = 41` 落在 tier 1、fill 1，正好是"刚进第二层"。

### 2.1 为什么条宽不是"当前层容量"

早期方案用 `cap = max_hp - 40 * tier` 当条宽，好处是"满血一定看起来是满条"，
但 41 上限的单位满血只有 1 格（41 - 40 = 1），看起来像快死了。

现在的折中是：**条长只由 `max_hp` 决定，和层无关**。45 上限的单位满血是
40 格（5 黄 + 35 绿），既没有虚报的空位，也不会缩成一条小短条；代价是顶层
容量不满 40 时，底层会被压短（上面例子里的绿只有 35 格，而不是 40 格）。
1 格 = 1 HP 的对应关系始终成立。

### 2.2 短条收尾

`width < 40` 时，在第 `width` 格盖一个"收尾格"（只画 1px 分隔线，右边透明），
和原来端点 tile 的观感一致。满 40 格的条不加收尾线——原版满条也是直接以
填充像素结束。

---

## 3. 实现

### 3.1 美术：7 个 tile

`contents/banim-data/ekrgauge/Img_EkrGaugeHpBar.png`，8×56，每个 tile 是
四个**完全相同**的 2×8 格：

| tile | 内容 | 用到的色索引 |
|---|---|---|
| 0 | 绿满格 | 1 / 2 / 5 / 4 / 6 |
| 1 | 黄满格 | 1 / 13 / 14 / 4 / 6 |
| 2 | 红满格 | 1 / 7 / 8 / 4 / 6 |
| 3 | 紫满格 | 1 / 9 / 10 / 4 / 6 |
| 4 | 蓝满格（预留） | 1 / 11 / 12 / 4 / 6 |
| 5 | 灰空槽 | 1 / 3 / 4 / 6 |
| 6 | 收尾格 | 4 / 6 |

格子内部结构（以绿满格为例）：

```
row0  00000000
row1  44444444    上下横边
row2  61616161    分隔 6 + 高光 1
row3  65656565    分隔 6 + 亮面 5
row4  42424242    分隔 4 + 正面 2
row5  42424242
row6  44444444
row7  00000000
```

模板内部 4 格做成一致的，取字节时可以固定用 `src[y * 4]`（第 0 格），不必算
"这一格在模板里排第几"。如果以后想让某格的图案不同，把取址改成
`src[y * 4 + (c & 3)]` 即可，代码其余部分不用动。

### 3.2 生成函数

```c
void EkrGauge_BuildFillTiles(u8 *dst, int hp, int max_hp)
```

- 只用比较链和减法求 `tier` / `fill`。`/40` 不是 2 的幂，写在 `arm7tdmi` +
  Thumb 下会引 `__aeabi_uidiv`，本仓库 lds 没有该例程（见 AGENTS.md 宪法）；
- 先把整块 `0x200` 清零（`CpuFastFill`），再逐字节写有内容的格子，所以没
  写到的格子天然是透明的，不需要额外的"超出宽度"分支；
- 短条收尾格用 `width` 作为索引写一次。

调用点在 `EkrGauge_Loop()`，只在 `hp_changed` 那一帧重建两侧（缓存条件见 §5）：

```c
if (hp_changed) {
	EkrGauge_BuildFillTiles(gEkrGaugeBuf + EKRGAUGE_BUF_L, hp_l, max_hp_l);
	EkrGauge_BuildFillTiles(gEkrGaugeBuf + EKRGAUGE_BUF_R, hp_r, max_hp_r);

	RegisterDataMove(gEkrGaugeBuf, OBJ_VRAM0 + EKRGAUGE_FILL_VRAM,
			 2 * EKRGAUGE_BUF_SIZE);
}
```

重建一次的代价：2 × (0x200 清零 + 最多 320 字节写) + 一次 0x400 DMA，只在
血条需要变化的那一帧发生，其余帧这条路径完全跳过。

### 3.3 绘制

`EkrGauge_PutHpBar()` 从 14 个参数降到 6 个，只负责发 sprite：

```c
static void EkrGauge_PutHpBar(struct ProcEkrGauge *proc, struct Anim *sprite,
			      int x, int y, bool hidden, u16 oam2_base)
```

- y 固定 `+0x91`（原来 ≤40 上限单条的位置），不再有 over 行的 `+0x8E`；
- `oam2_base` 里带调色板槽（左 11 / 右 12）和 chr 偏移（右侧 +0x10）。
  `BasPutOam()` 会把 OAM2 的 chr 位**加到** sprite 数据自带的 chr（0x180）上，
  所以右侧只要加一个 block 的偏移。

### 3.4 内存与 VRAM

| 项 | 改前 | 改后 |
|---|---|---|
| `Img_EkrGaugeHpBar.4bpp` | 512 B（16 tile） | 224 B（7 tile） |
| `gEkrGaugeBuf` | 0x800 | 0x400 |
| DMA 到 `OBJ_VRAM0 + 0x3000` | 0x800 | 0x400 |
| 每侧 OAM | 2 个 `AnimSprite_EkrGauge_1` | 1 个 |

腾出来的 `0x3400..0x3800` 后来一半给了 HP 数字（`0x3400` / `0x3480`，§3.6），
剩下 `0x3500..0x3800`（24 个 tile）留给以后的 MP 条，`docs/banim-palettes.md`
§6 里记的方案可以直接用这块。

### 3.5 调色板

四层颜色共用一个 16 色 bank（左右仍然是 11 / 12 两个 bank，闪白按侧改）：

| 索引 | RGB | 用途 | L\* |
|---|---|---|---|
| 0 | (168,208,160) | 透明占位 | — |
| 1 | (232,232,232) | 高光，四层共用 | 92 |
| 2 / 5 | (0,144,0) / (32,192,32) | 绿 正面 / 亮面 | 52 / 68 |
| 3 | (120,120,120) | 灰空槽填充 | 51 |
| 4 / 6 | (48,48,48) / (72,72,72) | 分隔与边框，四层共用 | 20 / 29 |
| 7 / 8 | (216,24,40) / (255,104,96) | 红 正面 / 亮面 | 46 / 62 |
| 9 / 10 | (208,104,248) / (232,168,252) | 紫 正面 / 亮面 | 62 / 77 |
| 11 / 12 | (0,112,248) / (88,160,248) | 蓝（预留） | 45 / 65 |
| 13 / 14 | (255,216,0) / (255,240,160) | 黄 正面 / 亮面 | 87 / 94 |
| 15 | — | 空 | — |

四层是**一条亮度之字形**，不是一条单调坡：绿暗（L\*52）→ 黄亮（87）→ 红暗（46）
→ 紫中（62）。每跨一层，相邻两段在亮度上差 15~40，靠这个让人一眼看出分层。

这一点很关键：一格的填充只有 **1px 宽**，色相在小尺度上读不出来，能读的是亮度。
最早四层的亮度是 86 / 82 / 50 / 54——绿和黄只差 3，所以 41..80 那段"黄压绿"的边界
糊成一条。

![分层亮度](images/banim-hpbar-ramp.png)

相邻层的实测（正面占 2/6 行、亮面占 1/6 行，两者都要算）：

| 边界 | ΔE 正面 | ΔE 亮面 | ΔL\* 正面 | ΔL\* 亮面 |
|---|---|---|---|---|
| 绿 × 黄 | 87.2 → 69.6 | 71.7 → 67.2 | **−3.1 → 34.8** | **5.0 → 25.7** |
| 黄 × 红 | 83.8 → 94.5 | 67.5 → 71.1 | −32.6 → −40.4 | −27.7 → −31.5 |
| 红 × 紫 | 116.9 → 100.4 | 78.5 → 67.4 | 3.7 → 15.5 | 5.1 → 15.0 |

ΔE 在绿/黄、红/紫两处略降（因为亮度拉开后色相距离被压缩），但三个边界的
**ΔL\*** 都从 3~5 提到 15 以上，最弱的边界也不再靠色相硬撑。灰空槽（L\*51）
和绿只差 1 点亮度，但两者一个中性一个高饱和，ΔE 78，低血的空槽仍然分得开。

![各层边界](images/banim-hpbar-boundaries.png)

70、100、130 三个 hp 下"上层压下层"的实际边界，左改前、右改后。

共用档必须是**中性灰**，否则四层都会夹带第一层的色相（绿底色时每 2 像素一条
绿分隔线）。这也是 `Img_EkrGaugeHpBarFlashing.png` 只改 pal、不改像素的原因。

`Img_EkrGaugeHpBarFlashing.png` 现在与主图**像素完全相同**（8×56，同一份
索引数据），只有调色板不同：

- 填充色（1 / 2 / 5 / 7 / 8 / 9 / 10 / 11 / 12 / 13 / 14）按
  `c + 0.7 * (255 - c)` 向白色提亮；
- 灰色框（3 / 4 / 6）与索引 0 不动，闪起来是"格子发亮"而不是"整条发白"。

`Pal_EkrGaugeHpBar3`（`EfxHpBarColorChange` 的渐变端）`.incbin` 的就是这张图
的 gbapal，所以四层颜色的渐变两端自动对齐。

![normal 与 flashing](images/banim-hpbar-flashing.png)

同一份图块数据，左 normal、右 flashing。`3/4/6` 三个灰框索引两边完全一样，
闪的只有填充色。

---

### 3.6 HP 数字

数字原来是两位，放在 `0x39C0` / `0x3DC0`，各占 2 个 tile——正好卡在
`Img_EkrGaugeChar1` 尾巴和 NUM 区前面，没有余量再加一位。改成三位时一起搬到
血条腾出来的空区：

| 项 | 改前 | 改后 |
|---|---|---|
| `EKRGAUGE_HPNUM_VRAM_L` | 0x39C0（2 tile） | **0x3400**（4 tile） |
| `EKRGAUGE_HPNUM_VRAM_R` | 0x3DC0（2 tile） | **0x3480**（4 tile） |
| `gEkrGaugeHpNumImgBuf` | 0x80 B | **0x100 B** |
| 数字 sprite | `AnimSprite_EkrGauge_2` 16×8 | **32×8**（`ATTR1_SIZE_16`） |

每侧四块 tile 依次是"百位、十位、个位、空白"，sprite 起点因此左移 8px
（左 `x+0x09` → `x+0x01`，右 `x+0x81` → `x+0x79`），第四个空白 tile 落在
数字原位右侧、透明，不挡血条：

```c
hundreds = k_udiv(hp, 100);
tens     = k_udiv10(hp - hundreds * 100);
ones     = k_umod10(hp - hundreds * 100);

hundreds > 9  →  [空白]['?']['?'][空白]      /* 需要第四位 */
否则          →  [h 或空白][t 或空白][o][空白]
```

前导零用空白字形（`0xB`），所以数字右对齐、不会被补零：

| hp | 显示 |
|---|---|
| 160 | `160` |
| 99 | ` 99` |
| 7 | `  7` |
| 1234 | ` ??` |

`?` 是 `Img_EkrGaugeNum` 新加的第 13 个 tile（12 → 13，96 → 104 B），笔触和
数字一致。三处除法都走 klib（`k_udiv` / `k_udiv10` / `k_umod10`），不引
`__aeabi_uidiv`；`Div()` 是 BIOS 的 SWI，这里不再用。

![三位数字](images/banim-hpnum.png)

---

## 4. 删掉的东西

| 内容 | 原因 |
|---|---|
| `EkrGauge_BuildHpBarTm()`（`banim_efxutils.c`，71 行） | 它只负责"从 16 个填充档位 tile 里挑索引"，新模型不需要索引表 |
| `Img_EkrGaugeHpBar` 的 16 档部分填充 tile | 逐格拼色后不再需要 |
| HP 条的 over 行（`EKRGAUGE_BUF_OVER_L/R`、`over_chr`/`main_chr`） | 一条血条只有一行，超过 40 点靠换色而不是换行 |
| `EkrGauge_BuildFillTiles(void *src, void *dst)` 旧签名 | 改成吃 `hp / max_hp`，由函数内部算图案 |

---

## 5. 重建条件与 max HP

格子数据是 `(hp, max_hp)` 的函数，但重建只看 `gEkrGaugeHpBak`。运行期改变
`gBanimMaxHP` 的地方只有 `banim_ekrlvup.c:469`（升级预览加 HP），它在下一行
就把缓存投毒了：

```c
gBanimMaxHP[1] = gEkrLvupBaseStatus[proc->index];
gEkrGaugeHpBak[1] = -1;        /* 强制下一帧重建 */
```

所以**不需要单独的 max HP 缓存**。这条约定写在 `EkrGauge_Loop()` 的重建点
注释里：以后任何在血条显示期间改 `gBanimMaxHP` 的代码，都必须同样投毒
`gEkrGaugeHpBak`，否则会沿用旧宽度。

`NewEkrGauge()` 里两个 `gEkrGaugeHpBak` 也是置 -1，等价于"初始化后第一帧重建"。

---

## 6. 未做与后续

1. **MP 条**：用 `0x3500..0x3800` 的空闲 VRAM + `docs/banim-palettes.md` §6 的
   槽位结论（OBJ 6 / 8 / 10 空闲）。
2. `max_hp` 的上限（`UNIT_HP_CAP` / 职业上限）没有动，这次只改 banim 的绘制。
3. 测试用的 125 HP 靶子在 `src/Test/fixtures/test-chapter.c`（红方佣兵，`(10,7)`），
   进 Test Chapter 打它能同时看到紫色层（5 格）和三位数字。

---

## 7. 验证

按仓库约定不跑模拟器，验证分两层：

1. **构建**：`make all` 通过（`fe6re.elf` / `.gba` / `.sym` 全部产出，
   `gbafix` 输出 `ROM fixed!`）；
   `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 无输出。
2. **数据**：用 Python 复刻 `EkrGauge_BuildFillTiles()`，直接读 `gbagfx` 导出的
   真实 `.4bpp`（224 B / 7 tile），把结果解回像素后逐格分类，与 §2 的表格
   逐行比对：

   ```
   hp=160 max=160 PPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP
   hp=121 max=160 PRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR
   hp= 45 max= 45 YYYYYGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGG
   hp=100 max=100 RRRRRRRRRRRRRRRRRRRRYYYYYYYYYYYYYYYYYYYY
   hp= 30 max= 30 GGGGGGGGGGGGGGGGGGGGGGGGGGGGGG..........
   ```

   另外确认 `Img_EkrGaugeHpBarFlashing.4bpp` 与主图的 `.4bpp` 逐字节相同。

---

## 8. 文件索引

| 内容 | 位置 |
|---|---|
| 血条生成 / 绘制 | `src/Common/banim/source/banim_ekrgauge.c` |
| 血条图（7 tile） | `contents/banim-data/ekrgauge/Img_EkrGaugeHpBar.png` |
| 闪白调色板（同像素） | `contents/banim-data/ekrgauge/Img_EkrGaugeHpBarFlashing.png` |
| 血条数据 / 调色板符号 | `gamedata/banim-data/ekrgauge/ekrgauge-hpbar.S` |
| 闪白 / 渐变效果 | `src/Common/banim/source/banim_efxflashing.c` |
| 调色板槽位 | `docs/banim-palettes.md` §3、§4.4、§4.5 |
| 效果预览图 | `docs/images/banim-hpbar-*.png` |

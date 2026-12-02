# Banim 背景调色板占用

> 数据来源：`gamedata/banim-data/bg/banim_bg.c` 的背景表，加上 `banim_bg_img.s`
> 从 `fe6-base.gba` 切出的 46 个压缩块；本文由脚本解压统计（2026-12-02）。
> OBJ 侧（单位/HP 条/图标）的槽位见 `docs/banim-palettes.md`，两者互不相干。

## 0. 结论

- 每张背景的 pal 块固定 **320 B = 10 组 × 16 色**（组号 0..9），但 tilemap 的
  palette 位实际只用 **2~9 组**（中位 6 组），没有一张用满 10 组。用到 9 组的有
  4 张：1/17 号跳过组 2，4/19 号跳过组 4。
- 27 张背景一共只有 **3 套 chr**（图块，互相共享）、**16 套 tsa**（tilemap）、
  **27 套 pal**；pal 解压后合计 8640 B，压缩流合计 5836 B。
- 背景自身实际用到的颜色数在 26~86 之间（含跨组重复），所以“单组 16 色”装不下，
  想要 64 色就必须把 tile 的 palette 位重排成 0..3 组 —— 那正是之前 64 色素材
  路线 +55.8 KB 的根源（chr 从 3 套变成 27 套）。

## 1. 每张背景

| Bg | chr | tsa | pal | 引用的 pal 组 | 组数 | 实际颜色 | chr 唯一 tile | tsa 唯一 tile |
|---:|---|---|---|---|---:|---:|---:|---:|
| 1 | `Img_BanimBgTown` | `Tsa_BanimBgVillage` | `Pal_BanimBgVillage` | 0, 1, 3, 4, 5, 6, 7, 8, 9 | 9 | 83 | 767 | 237 |
| 2 | `Img_BanimBgTown` | `Tsa_BanimBgIndoor` | `Pal_BanimBgIndoor` | 0, 1, 2, 3, 4 | 5 | 45 | 767 | 157 |
| 3 | `Img_BanimBgOutdoor` | `Tsa_BanimBgPlains` | `Pal_BanimBgPlains` | 0, 1, 2, 3, 4, 5 | 6 | 52 | 593 | 93 |
| 4 | `Img_BanimBgOutdoor` | `Tsa_BanimBgRiver` | `Pal_BanimBgRiver` | 0, 1, 2, 3, 5, 6, 7, 8, 9 | 9 | 86 | 593 | 224 |
| 5 | `Img_BanimBgOutdoor` | `Tsa_BanimBgLake` | `Pal_BanimBgLake` | 0, 1, 2, 3, 5, 8 | 6 | 46 | 593 | 168 |
| 6 | `Img_BanimBgOutdoor` | `Tsa_BanimBgMountain` | `Pal_BanimBgMountain` | 0, 1, 2, 3, 4, 5, 6 | 7 | 54 | 593 | 115 |
| 7 | `Img_BanimBgDungeon` | `Tsa_BanimBgSand` | `Pal_BanimBgSand` | 0, 2, 3, 4, 5, 6 | 6 | 67 | 704 | 218 |
| 8 | `Img_BanimBgDungeon` | `Tsa_BanimBgDefault` | `Pal_BanimBgDefault` | 0, 1, 2, 3 | 4 | 37 | 704 | 100 |
| 9 | `Img_BanimBgOutdoor` | `Tsa_BanimBgPeak` | `Pal_BanimBgPeak` | 0, 1, 2, 3, 4 | 5 | 47 | 593 | 152 |
| 10 | `Img_BanimBgDungeon` | `Tsa_BanimBgDefault2` | `Pal_BanimBgDefault2` | 0, 1, 2 | 3 | 34 | 704 | 218 |
| 11 | `Img_BanimBgTown` | `Tsa_BanimBgGate` | `Pal_BanimBgGate` | 0, 1, 2, 3, 4, 5, 6 | 7 | 63 | 767 | 125 |
| 12 | `Img_BanimBgTown` | `Tsa_BanimBgForest` | `Pal_BanimBgForest` | 0, 1 | 2 | 28 | 767 | 243 |
| 13 | `Img_BanimBgOutdoor` | `Tsa_BanimBgSea` | `Pal_BanimBgSea` | 0, 1, 2 | 3 | 37 | 593 | 115 |
| 14 | `Img_BanimBgTown` | `Tsa_BanimBgThrone` | `Pal_BanimBgThrone` | 0, 1, 2, 3, 4, 5, 6, 7 | 8 | 66 | 767 | 114 |
| 15 | `Img_BanimBgDungeon` | `Tsa_BanimBgFloor` | `Pal_BanimBgFloor` | 0, 1, 2 | 3 | 39 | 704 | 86 |
| 16 | `Img_BanimBgDungeon` | `Tsa_BanimBgDefault3` | `Pal_BanimBgDefault3` | 0, 1, 2, 3, 4, 5, 6 | 7 | 63 | 704 | 100 |
| 17 | `Img_BanimBgTown` | `Tsa_BanimBgVillage` | `Pal_BanimBgVillage2` | 0, 1, 3, 4, 5, 6, 7, 8, 9 | 9 | 81 | 767 | 237 |
| 18 | `Img_BanimBgOutdoor` | `Tsa_BanimBgPlains` | `Pal_BanimBgPlains2` | 0, 1, 2, 3, 4, 5 | 6 | 47 | 593 | 93 |
| 19 | `Img_BanimBgOutdoor` | `Tsa_BanimBgRiver` | `Pal_BanimBgRiver2` | 0, 1, 2, 3, 5, 6, 7, 8, 9 | 9 | 53 | 593 | 224 |
| 20 | `Img_BanimBgOutdoor` | `Tsa_BanimBgLake` | `Pal_BanimBgGlacier` | 0, 1, 2, 3, 5, 8 | 6 | 35 | 593 | 168 |
| 21 | `Img_BanimBgOutdoor` | `Tsa_BanimBgMountain` | `Pal_BanimBgMountain2` | 0, 1, 2, 3, 4, 5, 6 | 7 | 52 | 593 | 115 |
| 22 | `Img_BanimBgOutdoor` | `Tsa_BanimBgPeak` | `Pal_BanimBgPeak2` | 0, 1, 2, 3, 4 | 5 | 48 | 593 | 152 |
| 23 | `Img_BanimBgTown` | `Tsa_BanimBgGate` | `Pal_BanimBgGate2` | 0, 1, 2, 3, 4, 5, 6 | 7 | 58 | 767 | 125 |
| 24 | `Img_BanimBgTown` | `Tsa_BanimBgForest` | `Pal_BanimBgForest2` | 0, 1 | 2 | 26 | 767 | 243 |
| 25 | `Img_BanimBgTown` | `Tsa_BanimBgIndoor` | `Pal_BanimBgIndoor2` | 0, 1, 2, 3, 4 | 5 | 50 | 767 | 157 |
| 26 | `Img_BanimBgTown` | `Tsa_BanimBgThrone` | `Pal_BanimBgThrone2` | 0, 1, 2, 3, 4, 5, 6, 7 | 8 | 66 | 767 | 114 |
| 27 | `Img_BanimBgTown` | `Tsa_BanimBgForest` | `Pal_BanimBgThicket` | 0, 1 | 2 | 30 | 767 | 243 |

## 2. 组数分布

| 用到组数 | 背景数 | 背景号 |
|---:|---:|---|
| 2 | 3 | 12, 24, 27 |
| 3 | 3 | 10, 13, 15 |
| 4 | 1 | 8 |
| 5 | 4 | 2, 9, 22, 25 |
| 6 | 5 | 3, 5, 7, 18, 20 |
| 7 | 5 | 6, 11, 16, 21, 23 |
| 8 | 2 | 14, 26 |
| 9 | 4 | 1, 4, 17, 19 |

## 3. 空间账

| 项 | 数量 | 压缩流 | 解压后 |
|---|---:|---:|---:|
| chr（`Img_BanimBg*`） | 3 | 50824 B | 67584 B |
| tsa（`Tsa_BanimBg*`） | 16 | 9528 B | 19200 B |
| pal（`Pal_BanimBg*`） | 27 | 5836 B | 8640 B |

- 按实际引用组裁剪 pal（每张从 10 组降到 N 组）理论可省 **3648 B**（未压缩口径），
  但 pal 是整块 LZ 流、且 tilemap 的 palette 位是资产的一部分，收益不值得动。
- 真正的省法只有“共用 chr”这一条：现在 3 套 chr 覆盖 27 张背景，已经是最省的形态。

## 4. 约定：新背景素材最多 9 组

`BGPAL_EFX_BG`（BG 6..15）名义上有 10 组，但上面 27 张原版背景最多只占 9 组，
`BGPAL_EFX_BG + 9`（BG 15）在"背景只用 9 组"时是空着的整组。

- 新提交的背景（含 demo 背景）**最多 9 组**：`BGPAL_EFX_BG + 0 .. + 8`，
  第 10 组留空；
- 将来要引入新的调色板数据时，优先**裁剪背景的调色板**（少用几组）腾空间，
  不要动 OBJ 区，也不要挪 `BGPAL_EFX_BG` 的起点；
- 必要时可以在配置上只允许展示满足"≤9 组"特性的背景，保住 BG 15。

背景块与 OBJ 区的关系、以及整块压黑的行为见 `docs/banim-palettes.md` 第 2.1 节。

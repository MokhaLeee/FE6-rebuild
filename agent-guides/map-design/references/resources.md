# 地图数据组织

按“共享 tileset”和“单章数据”分开。

## 目录

```
contents/
├── tileset/MapAsset01/       # 共享 tileset 的源数据
│   ├── TsaConf.c             # 1024 metatile 定义 + 地形 LUT
│   ├── Img1.png / Img2.png   # tile 图集（各 512 个 8x8）
│   ├── ConfImg.png           # metatile 展开图 / 调色板源
│   └── Pal2_ConfImg.png      # 夜间调色板版本
├── maps/Test/MapTsa_Test.c   # 测试章节保留的旧布局
└── maps/Chapter01/           # 第 1 章专属
    ├── Img1.png、Img2.png    # 两张 256×128 图集
    ├── TsaConf.c             # 本章独立的图块引用与地形
    ├── MapTsa_Ch1.c          # 18x21 地图布局
    └── design/README.md      # 地形、部署与事件

gamedata/
├── tileset/MapAsset01.S      # 共享 tileset 的 5 个符号 + incbin
├── tileset/MapAsset01_Anims.c # tile 动画数组（需链接）
├── maps/Chapter01.S          # 第一章地图、调色板及测试地图
└── maps/Chapter01_MapChange.c # 地图变更（需链接）
```

## 共享 tileset：MapAsset01

被序章、第 1/2/4/5 章等共用。

| 符号 | 来源 | 说明 |
|---|---|---|
| `MapAsset01_TsaConf` | `tileset/MapAsset01/TsaConf.c` | metatile 4 个 tile 引用 + 地形 LUT |
| `MapAsset01_Img1` | `Img1.png` | tile 0..511 |
| `MapAsset01_Img2` | `Img2.png` | tile 512..1023 |
| `MapAsset01_Pal` | `ConfImg.png` 的调色板 | 10 组，取前 0x140 字节 |
| `MapAsset01_NightPal` | `Pal2_ConfImg.png` 的调色板 | 夜间版 |
| `MapAsset01_Anims` | `MapAsset01_Anims.c` | `TsImgAnim` 数组 |

改这里会影响所有使用 MapAsset01 的章节。

## 单章：Chapter01

| 符号 | 来源 | 说明 |
|---|---|---|
| `Img_Ch1_1`、`Img_Ch1_2` | `maps/Chapter01/Img1.png`、`Img2.png` | 各自转换为 4bpp 并压缩 |
| `TsaConf_Ch1` | `maps/Chapter01/TsaConf.c` | 保留地图与事件使用的编号 |
| `MapTsa_Ch1` | `maps/Chapter01/MapTsa_Ch1.c` | 18x21，每格 metatile 号 * 4 |
| `Pal_Ch1` | `gamedata/maps/Chapter01.S` | 前 5 组为初秋配色，后 5 组沿用共享雾色 |
| `MapChange_Ch1` | `maps/Chapter01_MapChange.c` | 4 条变更（村庄关闭、建筑变废墟） |

第一章共用 MapAsset01_Anims，图集 0x100–0x17F 受动画覆盖。第一章通过 `PLIST_CH1_PAL` 选择独立配色。构建读取 C 布局和汇编中的色值。详见[第一章设计](../../../contents/maps/Chapter01/design/README.md)。
测试章节通过 `PLIST_TEST_MAP` 引用 `MapTsa_Test`，仍使用共享调色板。

新章节优先复用已匹配的图集。在章节表和资源表注册布局、配色、事件及变更，详见下方的接入步骤。

## 构建链

```
.c   -> .o -> .dmp（objcopy）-> .dmp.lz（gbagfx）
.png -> .4bpp / .gbapal（gbagfx）-> .lz
.S   -> incbin 上述产物 -> 链接
```

## 从源码追到游戏里的格子

以下路径均相对仓库根目录。示例以第一章为准。排查其他章节先沿符号链找真正的资源，勿假定每章都已有 C 源。

| 要查的内容 | 位置与做法 |
|---|---|
| 哪一关 | [chapterinfo_data.c](../../../gameinfo/chapterinfo/chapterinfo_data.c) 的 ChapterInfoTable。记录 asset_map、asset_tileset、asset_img_a/b、asset_pal、动画、事件和变更索引 |
| 使用哪份资源 | [chapterinfo_assets.c](../../../gameinfo/chapterinfo/chapterinfo_assets.c) 将 PLIST 索引映射到符号。检查 CONFIG 分支和同一符号的全部使用者 |
| 引擎如何取资源 | [chapterinfo.c](../../../src/Common/chapter/chapterinfo.c) 中 GetChapterMap、GetChapterMapChanges、GetChapterEventInfo 从 gpChapterAssets 取指针 |
| 进入章节 | [chapter.c](../../../src/Common/chapter/chapter.c) 调用 InitMapForChapter。布局和图集分别解压，初始化后应用已开启的地图变更，再刷新地形 |
| 变化和移动 | [trap.c](../../../src/Common/map/trap.c) 的 ApplyMapChange 跳过零值。 [mapwork.c](../../../src/Common/mapwork/mapwork.c) 从 unit->jinfo->mov_table 准备移动消耗，另查职业、天气和项目修正 |
| 镜头 | [bmfx.c](../../../src/Common/map/bmfx.c) 的 set_chapter_opening_camera 读取 coord_x/y。它们是镜头目标，布局宽高在地图数据头 |

```bash
git grep -n 'PLIST_CH1_MAP\|PLIST_CH1_PAL' -- include gameinfo
git grep -n 'MapTsa_Ch1\|Pal_Ch1' -- contents/maps gamedata/maps include
git grep -nE 'Evt(Camera|MoveUnit|LoadUnits|ListTile|ListTurn|ListChest)' -- gameinfo/chapterinfo/events/ch1.c
```

## 接入步骤

1. **判别输入格式**。[第一章](../../../gamedata/maps/Chapter01.S) 引用编译后的 C 数据；序章使用 `gamedata/maps/assets/MapTsa_Chapter0.tsa`；[其他章节的汇编](../../../gamedata/maps/rodata_chapterinfo1.s) 中还有直接引用基础 ROM 区间的布局，例如 MapTsa_Ch2。对后者先确认偏移、压缩类型、原章尺寸和共享者。替换定义时只保留一个导出符号，不直接修改基础 ROM。
2. **写布局**。参照 [MapTsa_Ch1.c](../../../contents/maps/Chapter01/MapTsa_Ch1.c)。先写 u8 宽高，再按行写 w×h 个小端 u16。未压缩长度为 `2+2*w*h`，18×21 时为 758 字节。包含 [map.h](../../../include/map.h) 后，编号 916 写成 `METATILE(916)`，编码结果为 `0x0E50`。MapChange 使用同一宏，裸 `0` 表示保留原格。参照[第一章变更表](../../../gamedata/maps/Chapter01_MapChange.c)，两座村庄共用废墟和关门数组，1×1 关门记录排在 3×3 废墟之后。扩图时按[缓冲区约束](map-rendering.md)复核。
3. **登记资源**。已有符号只换布局时沿用索引。确需新增时，在 [chapterassets.h](../../../include/constants/chapterassets.h) 追加索引，在 [chapterinfo.h](../../../include/chapterinfo.h) 声明，再更新资源表与章节表。asset 字段是 u8，避免超过 255，检查不同配置下的编号和条件编译。只需改变日间颜色时参考 Pal_Ch1，完整提供 10 组颜色。仅更换预览 PNG 不会改变章节。
4. **检查事件**。以 [ch1.c](../../../gameinfo/chapterinfo/events/ch1.c) 为例。先从活动事件表追到对应脚本，区分开场、首次敌方行动、增援和胜利。核对 x_load/y_load、x_move/y_move 及后续 EvtMoveUnit。兰斯从 (13,9) 到 (5,17)，再走到 (7,18)。两名第 5 回合增援从 (14,9)、(15,9) 载入，落点分别是 (15,13)、(11,18)。单看初始数组会漏掉脚本移动。
5. **核对交互**。第一章北村从 (6,7) 起占 3×3，访问格 (7,9)，破坏事件 (7,8)。同时检查 [Chapter01_MapChange.c](../../../gamedata/maps/Chapter01_MapChange.c) 的 id、矩形、行序、覆盖范围、数组长度和末尾 id=-1。移除宝箱要同时移除地砖与 EvtListChest，检查对应物品和标志。测试章保留独立布局，避免把正式章节的设计变更带入测试夹具。
6. **构建**。导出本机 DEVKITPRO、DEVKITARM，确保 arm-none-eabi 工具在 PATH。仓库通过 [Makefile](../../../Makefile) 和 [incbin_assets.py](../../../tools/asmtools/incbin_assets.py) 收集汇编输入。构建新资源时检查 .S 是否被纳入、.incbin 是否直接指向可生成的文件、链接是否只定义一次。不要手工编辑 .o、.dmp、.lz 或 .gbapal。

```bash
make -j8 all
git diff --check
arm-none-eabi-nm fe6re.elf | grep -E 'MapTsa_Ch1$|Pal_Ch1$'
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'
```

最后一条预期无输出，grep 未命中返回 1。上面的符号示例按实际章节替换。编译与静态预览不能证明过场可跳过、AI 正常或章节可通关。只有用户明确要求测试时，再按[模拟器指南](../../../tools/emu/SKILL.md)选用章节用例，检查正常开场与跳过、增援占格、村庄状态切换和制压。

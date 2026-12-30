# 按章节拆解、预览和编译地图

命令从仓库根目录运行。使用 Python 3.10+、Pillow、`arm-none-eabi-nm` 和仓库已有的 `tools/gbagfx/gbagfx`。先用 `make all` 准备**同一次构建**的 `fe6re.elf` 与 `fe6re.gba`。提取器读取链接结果，改过源码却没重新构建时看到的仍是旧资源。

以下命令把数据写到新目录，不修改游戏。各输出目录必须尚不存在，失败后换一个目录重试。

```bash
tool=tools/mapasset/mapasset.py
d=$(mktemp -d)
echo "$d"
python3 "$tool" extract 1 "$d/ch1"
python3 "$tool" preview "$d/ch1" "$d/view"
python3 "$tool" preview "$d/ch1" "$d/fog" --fog --changes 0 1 2 3

# 保留原编号，检查未编辑时的原始数据
python3 "$tool" build "$d/ch1" "$d/stable"
python3 "$tool" compare "$d/ch1" "$d/stable" --exact

# 重新分配静态片和 metatile，检查重新编号后的语义
python3 "$tool" build "$d/ch1" "$d/compact" --compact
python3 "$tool" compare "$d/ch1" "$d/compact"
python3 "$tool" preview "$d/compact" "$d/rebuilt"
```

## 读取与预览

- `extract` 接受 [章节枚举](../../include/constants/chapters.h) 的数值，支持十进制和十六进制。例如 18_I 是 `0x12`，22 是 `0x16`，14X 是 `0x22`。用 `--rom path/to/name` 指定其他成对的 .elf 和 .gba。表结构依据 [ChapterInfo、MapChangeInfo](../../include/unknown_types.h) 和 [动画结构体](../../include/bmio.h)。
- `chapter.json` 记录实际符号、动画时长、源偏移和变化矩形。每帧 .bin 保存完整的复制窗口。11、4C 的相邻窗口重叠，不能把这些文件直接串接还原原图。现阶段沿用原游戏的动画表。
- `preview` 读取二进制产物。编辑 PNG 或 CSV 后先 build，再预览输出目录。`--changes` 按输入顺序应用**变化表下标**，从 0 开始，具体事件 ID 见 JSON。跳过格保留之前的结果。`--fog` 全图使用后五组调色板。
- `base.png` 为动画写入前的画面。`animated-slots.png` 用黄框标出每个引用图像动画区的 8×8 片。`img-*.png` 和 `pal-*.png` 分别只改变一条动画轨道。`animation.png` 是两条时钟同时运行的 APNG，截取较长轨道的一个周期，循环播放时两条轨道从头开始。只在有动画时生成。
- `report.json` 汇总所有状态的资源并集。`vram.png` 一行 32 片，灰色为空闲，绿色为静态引用，棕色为未引用但会被写入的动画区，黄色为已引用动画区。`free` 是统一图集可用总量，`free_a`、`free_b` 仅说明切分后各段的空闲量。
- `palette.png` 每行一个色组。白边表示图块在基础图或动画帧中使用该索引，品红边表示 PalAnim 写入范围。正常与迷雾用同一份像素索引。

## 编辑一个章节

保留原提取目录作为基线，复制一份用于编辑。基础图前缀为 `map`，变化矩形为 `change-000` 等。三个文件需要配套修改。

| 文件 | 约定 |
|---|---|
| `*.png` | 原尺寸的基础画面。推荐保留 P 模式和调色板顺序。每个 8×8 片使用同一组 16 色，索引是 `bank * 16 + color`。支持 RGB，优先保留原片，新增颜色须与现有色组精确匹配。 |
| `*.terrain.csv` | 每 16×16 格一个十进制地形编号，见 [terrains.h](../../include/constants/terrains.h)。变化矩形的 -1 表示跳过，初始地图中不允许。 |
| `*.anim.csv` | 每 8×8 片一个十进制数。-1 表示静态，其他值为含色组和翻转位的完整动画引用。基础像素必须与指定槽在第一次写入前的图像一致。 |

例如重画 Ch1 的 (5,11) 上半格时，在 `map.png` 修改 x=80..95、y=176..183，把 `map.anim.csv` 的 (10,22)、(11,22) 设为 -1。保留下排动画引用，地形仍为 38。坐标均从 0 起。详见[岸线实例与资源约束](../../agent-guides/map-design/references/chapter-mapasset.md)。

编译器把静态像素按索引矩阵和水平、垂直翻转去重。四个带属性的引用与地形共同决定 metatile。事件中新定义从非零编号分配。14X 固定保留引擎自动水影用的四个定义。所有静态片在完整容量内统一分配，跳过动画区和保留引用。拆分图集只在写出 4bpp 后按 0x4000 字节切分，单段图集保留原解压长度。

默认模式保留全部原引用和使用中的定义，为编辑分配新位置。`--compact` 清空可分配区并按初始地图和事件顺序重建，不保留不可达定义。使用前要核查本章脚本是否另有硬编码引用。

## 图集输出

Ch1 使用 [Img1.png](../../contents/maps/Chapter01/Img1.png) 和 [Img2.png](../../contents/maps/Chapter01/Img2.png)，每张 256×128，分别对应 0–511、512–1023。PNG 使用色组 0 展示 4bpp 索引，实际颜色由 [TsaConf](../../contents/maps/Chapter01/TsaConf.c) 选择。两张 PNG 直接走已有构建规则。

提取和编译都会输出各段 PNG。只重排已有二进制项目的静态片时，使用 `build "$d/ch1" "$d/repacked" --repack-tiles`。该模式保留布局和事件编号，清空不可达定义，忽略地图层 PNG 和 CSV。修改地图层时用默认模式或 `--compact`。

## 输出与边界

- 编译输出含 Img1、可选 Img2、TsaConf、MapTsa 的原始文件及 .lz，Pal.gbapal、动画窗口、变化矩形 .dmp 和元数据。每个压缩文件都回读核对。布局重新编号后必须同时使用新变化矩形。实际接入请按[资源说明](../../agent-guides/map-design/references/resources.md)新建章节符号和绑定，工具不会写入 ROM 或替换共享资源。
- `compare` 比较两个二进制项目。逐格检查地形和变更跳过掩码，逐帧比较翻转后的索引矩阵、色组、调色板和动画表。由此覆盖不同动画时钟组合。额外渲染基础与图像帧的正常、迷雾画面。最多四个变化时按表顺序枚举全部子集，更多时渲染原图和每个单独变化。`--exact` 还要求未压缩二进制相同。主动修改画面或地形后预期会有差异。
- 工具针对现有章节模板。暂不生成新调色板、独立动画时序、事件脚本或新尺寸布局。预览仅处理地图层，按索引显示颜色 0，不模拟透明背景合成、单位、天气、脚本触发或 14X 自动水影。原版以外的变长复制窗口、跨周期残留及动画暂停需结合引擎单独判断。

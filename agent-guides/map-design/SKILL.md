---
name: map-design
description: 在 fe6-rebuild 设计、绘制、评审和接入章节战术地图。用于反推章节玩法、设计关卡节奏与部署、组织四阶段评审、自绘章节专属 MapAsset、生成 TsaConf、分析 FE-Repo 的 TMX、画白模、铺 metatile、修道路和水岸、调整章节配色、核对单位部署与地图事件、排查地图显示和地形不一致。战斗动画和 UI 图标另走各自流程。
---

# 绘制 FE6 章节地图

从仓库根目录执行命令。先读 [AGENTS.md](../../AGENTS.md)，确认任务是研究、设计评审还是实装。只做研究时不改游戏数据。新方案默认先出图给人评审，定稿后再改 C、汇编和事件。用户已明确选定方案或直接要求实装时，沿用已有决定。

设计新章或反推现有关卡时，先按[章节玩法设计与开发](../../contents/maps/SKILL.md)完成设计稿、人工评审、实现和测试中本次任务涉及的阶段。先说明玩家的选择和敌方压力，再决定如何铺图。现有分析见[各章玩法图](../../docs/game-design/chapters/README.md)。

## 按任务取资料

| 要解决的问题 | 从这里开始 |
|---|---|
| 哪些文件进 ROM，共享资源会影响谁 | [资源与源码接入](references/resources.md) |
| 提取章节资源、预览动画、编译与核对地图 | [MapAsset 工具与命令](../../tools/mapasset/README.md) |
| 自绘章节专属图集、分配动画槽、生成 TsaConf | [章节 MapAsset 设计方案与 Ch1 岸线实例](references/chapter-mapasset.md) |
| 地形、调色板、动画、地图变更或滚屏异常 | [运行时渲染管线](references/map-rendering.md) |
| 看别人如何处理转角、林缘和路口 | [FE-Repo 分析与可复现取样](references/fe-repo.md) |
| 查 MapAsset01 实际拼法和地形编号 | [六页图鉴与 24 个局部样例](references/MapAsset01/README.md) |
| 从白模、试铺到交付 | [绘制与评审](references/drawing.md) · [第一章完整图文案例](../../contents/maps/Chapter01/design/README.md) |

## 1. 读现状，列锚点

1. 从 `ChapterInfoTable[CHAPTER_*]` 查实际的 `asset_*`，再追 `ChapterAssets` 到布局、图集、调色板、动画、事件和变更表。同一个图集可配不同调色板。同一个地图也可能被多章引用。
2. 以当前源码和对应构建产物为准。记录宽高、目标、出生区、必须保留的建筑区域和过场动线。坐标从左上 (0,0) 起，数组取 `rows[y][x]`。把单位载入格、移动落点、后续脚本移动分三列记录。
3. 明确哪些是用户要求，哪些是设计选择。新章的天气、资源和规模按本章取值。第一章的双路、初秋色和无宝箱只属于该案例。

## 2. 研究、白模、试铺

- 从 FE-Repo 选地形、规模、任务目标相近的图。先读整图，再读 TMX 中同一位置的邻接关系，最后用目标项目的图集复现局部。没有参考库时用图鉴和已实现章节，不臆测外部数据。
- 先画可站立区域、阻隔、建筑完整占地和目标，再标部署与威胁。把不同职业的移动表纳入路线判断。室内重点检查门、墙、通道与交互朝向。野外重点检查水岸、山脚和道路。
- 优先在最难的交界处试铺。保留全图坐标，给局部多留一圈上下文。先看无网格图，再对照编号图修接缝。使用同一套颜色比较两种布局，固定布局后再比较配色。

## 3. 出图与评审

输出无标记整图、地形白模、单位与路线图。重绘旧章时附同尺度对比，注明基线。地图放大用整数倍最近邻。箭头表示意图，标注图不能证明通关。说明具体改了哪些格、影响哪些事件、还需要决定什么。阶段成果已有足够证据时沿用原图。

在根目录可运行以下示例。需要 Python 3、Pillow 和对应的未压缩数据。缺构建产物时按资源说明准备，设计期也可直接传临时 CSV。

```bash
skill=agent-guides/map-design
python3 "$skill/scripts/preview.py" contents/maps/Chapter01/MapTsa_Ch1.dmp \
  --ch1-palette --out /tmp/ch1.png --terrain /tmp/ch1-terrain.csv
```

[预览工具](scripts/preview.py) 自动识别 Chapter01 目录的专属图集，其他路径默认用 MapAsset01 的展开图。它不模拟动画、事件和判定。其他图集需显式指定，并先确认编号与 LUT。更多用法见[绘制与评审](references/drawing.md)。

## 4. 接入与收尾

- 编写或生成 `TsaConf.c` 时包含 `#include "constants/terrains.h"`。`.terrain` 用 `[metatile ID] = TERRAIN_*`，例如 `[32] = TERRAIN_VILLAGE_CLOSED`。未指定项默认为零。原始数据缺少对应枚举时用 `TERRAIN(原值)` 并注释来源，不用 `TERRAIN_COUNT` 代替地形。核对地图变更引用的地砖，纯表示变更应保持编译产物逐字节一致。
- C 布局和地图变更包含 `map.h`，用 `METATILE(十进制编号)`，例如 `METATILE(916)`。宏已乘 4，二进制布局仍存编号的 4 倍。地图变更用裸 `0` 表示跳过。相同的替换矩形可共用数组，区域重叠时保留匹配顺序，`GetMapChangeIdAt` 取最后一个匹配项。核对每行格数、总格数、容量、地形、共享者和章节资产索引。只改地形布局时保留共享图集。
- 跟随[接入步骤](references/resources.md)核对建筑入口、破坏点、地图变更、回合增援、移动事件、镜头与胜利条件。尤其核对跳过过场后的最终坐标。
- 影响 ROM 时执行 `make all`、`git diff --check`，按仓库约定查看 `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'`，预期无输出。未获明确要求不运行模拟器、GDB 或测试套件。受托测试时查 [模拟器工作流](../../tools/emu/SKILL.md)，优先使用 testmenu 路径。
- 章节目录保留构建源，设计过程写在 `contents/maps/ChapterNN/design/README.md`，图片统一放 `design/images/`。保留能说明决策的图，临时取样放工作区外。汇报变更范围、实际验证与未验证项。提交遵循仓库约定。

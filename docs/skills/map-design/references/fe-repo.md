# 从 FE-Repo 学习地图设计

参考库是可选的只读素材库。以下记录以远程 `~/FE-Repo/Maps`、提交 `982eebf9fb` 为准。在其他机器上通过参数指定路径。没有该库时，使用[本地图鉴](MapAsset01/README.md)和[第一章过程图](../../../../contents/maps/Chapter01/design/README.md)即可继续。

## 先看构图，再查格子

先读 Maps 下的 README 和作者说明，选尺寸、地貌和任务结构相近的作品。检查 PNG 的实际尺寸是否符合地图格数 × 16。有些同名 PNG 是图集或工程资源，先用 TMX 的宽高和预览核实。静态地图能显示空间关系，敌军触发、胜利条件和作者意图需要另找证据。

| 作品与位置 | 观察到的做法 | 在新图上怎么用 |
|---|---|---|
| Aura Wolf，Overworld 7，18×20 | 城门前的路先细后宽，绕开高差，再向村庄分支 | 从入口反推第一段路，先试 2×3 的转向块 |
| Overworld 8，19×19 | 水面在山崖之间变窄，凹岸和凸岸交替，桥头有落脚空间 | 先圈水面和两岸，再按通行宽度挪桥头 |
| Overworld 9，21×23 | 村口的斜路经过一段平原再接主干，城门外有集结余地 | 在村门正前留站位，避免把墙当入口 |
| Overworld 16，17×23 | 河道、湖面、桥梁的宽度不同 | 路线分岔要让玩家看见各自的目的地 |
| Overworld 3、11 | 浅草成片，林缘有折角，留有空格 | 噪声只用于同类草地内部，明暗交界按形状选砖 |
| Armory，`Map Pack {Armory} (3)/FEFields 1.png` | 林带与开阔地交替 | 先决定哪一侧需要掩护，再画树冠 |
| zmr，`Map Blitz 1 (FEU)/zmr_fe8_01000203_genericprologue.tmx` | 小地图用桥和小径串联村庄、民居与城堡 | 压缩地图时先保留目标、通道和集结空间 |

Aura Wolf 的实例位于 `Crap a Snap Pack v3.1 {Aura Wolf} (76)/Tiled Maps/FE8`，图在同级 Pictures 下。对照时取相同坐标的 PNG 与 TMX。比如 Overworld 8 的 (10,17) 到 (11,18) 为上排 784、882，下排 944、785。树冠从左进入、下转、向右收尾，对应图鉴的森林 C。只取上排会切断向下的树冠。

## 复算邻接关系

```bash
sample=docs/skills/map-design/scripts/sample_tmx.py
maps="$HOME/FE-Repo/Maps"
python3 "$sample" "$maps" --tile 784 --direction right
python3 "$sample" "$maps" --tile 783 --direction down
python3 "$sample" "$maps" --tile 144 --direction right --examples 0
python3 "$sample" "$maps" --pattern 'Overworld 8 (*01 00 02 03*.tmx' --tile 882 --direction down
```

[取样脚本](../scripts/sample_tmx.py) 从给定目录递归选取 `Overworld *01 00 02 03*.tmx`。这次共 18 个文件，FE8 目录内 17 个，另一个是 FE7 目录里的 `Overworld 1R (20x15; FE8 01 00 02 03).tmx`。这是按文件计的样本，近似版本没有去重。只在 FE8 目录统计会少一份。Armory 和 zmr 用于构图对照，未混入统计。

| 中心与方向 | 有效邻接 | 频次 | 如何理解 |
|---|---:|---|---|
| 784 向右 | 34 | 785×26、882×4、913×2、946×2 | 常见横向双格也能延长或下转 |
| 783 向下 | 23 | 815×18、944×4、913×1 | 看下一行决定收根还是转弯 |
| 144 向右 | 24 | 209×7、177×6、199×3、205×2、316×2，其余各 1 | 同一侧边能接不同宽度。不能据此整列重复一对砖 |

工具显示若干命中的文件名、零基坐标和相邻 3×3 窗口，地图边缘会截短。方向从中心指向邻格，不跨边、不把空格计作地砖。频率用于找候选，不能推断唯一合法邻居。改变取样范围时先确认图集、版本和方向，不把不同图集的同号当作同一张图。

## 解读 TMX 和移植边界

1. 读 map 的 orientation、tilewidth、tileheight、tileset 和 layer。这里的 18 个文件均为 16×16 单图集。多层选 Main；Overworld 8 和 17 的唯一层叫 Tile Layer 1。可用 `--layer` 显式选择。Village Saved、Destroyed 和潮汐层是状态差异，不应与初始层叠加统计。
2. CSV 直接读十进制 GID。base64 解码后按 compression 解压，以小端 u32 读满宽×高。0 表示空格，非空且无翻转时取 `GID - firstgid`。用图集列数定位图块，不能先除以 4。脚本遇到多图集、无限地图或翻转标记会停下，避免误统计。若另行分析多图集，要先按所属 firstgid 区间和翻转方向分组。
3. 对照目标图集的颜色、四边纹理、地形 LUT 和动画覆盖范围。举例，外部样本有 316、480、594，在当前 MapAsset01 均为地形 00。用本地有效组合重新表达地貌。最终写 C 才把**本地**编号乘 4。
4. 记录作者、文件、图集、窗口坐标、观察结果和改造原因。外部目录只用来研究，交付物保留本项目重绘图和必要的出处。若要直接分发第三方资源，先核对作者许可和署名要求。

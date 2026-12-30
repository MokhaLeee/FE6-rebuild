# 第 2 章 · 两支队伍夹攻

[章节总览](../README.md) · `CHAPTER_2` · 19×19

**目标**　制压 (16,3)

**去向**　3

**玩法重点**　用第二支可控队伍教玩家从两个方向解围。

![我方推进、敌军部署与关键登场点](../images/ch2-play.png)

[放大玩法图](../images/ch2-play.png) · [地形白模](../images/ch2-grid.png) · [无标记底图](../images/ch2-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 西队护送**　把艾伦和马车留在前排后面。罗伊沿陆路向东北推进，先清掉靠近出发区的枪兵。

**紫红线 · 东南接战**　T2 迪克带队从南面北上，瓦德和洛特守前，夏妮绕开弓手接送伤员。

**夹攻城门**　两队在东侧接上治疗后再攻重甲。想访问西北村庄就提前分出一骑。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset01_Img1` · `MapAsset01_TsaConf` |
| 部署基数 | 蓝方 8 位，红方 20 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西侧 (2,10) 需要保护艾伦和马车，集中走会挤占前排位置。
- 东南 (13,17) 与主队相隔很远，援军要自行选第一批敌人。
- 东北 (16,3) 让两队最终朝同一处收缩。

## 节奏与取舍

T2 蓝方得到四个可行动单位。东队若原地等治疗，西队走完这段距离前就要独自扛住大部分敌人。

开场士兵脚本移动到 (17,11)，Red 组的一名战士也以此为目标。两条记录在图上重合，实际占格需实机确认。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T2 | 我方 | (12,16) (12,18) (13,17) (14,17) |

## 我方出发位置

**出击位**　罗伊 (2,10) (2,8) (3,9) (3,11) (1,11) (0,10) (4,10) (1,9)

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　把迪克一组向北挪一行，比较他们能否第一时间接触东侧敌人，并复核 (17,11) 的占格冲突。
2. **设计取舍**　东队应独立解决南侧战斗，还是刚好能撑到西队赶来？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、准备后 | Chapter2_Blue | 6 |
| U02 | 准备后 | Chapter2_Boss | 1 |
| U03 | 准备后 | Chapter2_CutsceneMelady | 1 |
| U04 | 准备后 | Chapter2_OpeningSoldier | 1 |
| U05 | 准备后 | Chapter2_RedA | 12 |
| U06 | 准备后 | Chapter2_Merlinus | 1 |
| U07 | 准备后 | Chapter2_Elen | 1 |
| U08 | 准备后 | Chapter2_RedB | 1 |
| U09 | 准备后 | Chapter2_RedC | 2 |
| U10 | 准备后 | Chapter2_RedD | 3 |
| U11 | T2 蓝 | Chapter2_WardLot | 2 |
| U12 | T2 蓝 | Chapter2_DieckShanna | 2 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 2 | (2,10) | (2,10) | IRONSWORD, RAPIER | 0 |
| U01-2 | MARCUS | 圣骑士 1 | (2,8) | (2,8) | SILVERLANCE, VULNERARY, VULNERARY | 0 |
| U01-3 | ALEN | 骑士 3 | (3,9) | (3,9) | IRONSWORD, IRONLANCE | 0 |
| U01-4 | LANCE | 骑士 2 | (3,11) | (3,11) | IRONSWORD, JAVELIN, VULNERARY | 0 |
| U01-5 | BORS | 重甲兵 2 | (1,11) | (1,11) | IRONLANCE | 0 |
| U01-6 | WOLT | 弓手 1 | (0,10) | (0,10) | IRONBOW | 0 |
| U06-1 | MERLINUS | 输送队 1 | (2,9) | (1,9) | 0 | 0 |
| U07-1 | ELEN | 修女 2 | (4,14) | (4,14) | HEALSTAFF, VULNERARY | 0 |
| U11-1 | WARD | 战士 2 | (15,18) | (12,16) | IRONAXE, HAMMER, VULNERARY | 0 |
| U11-2 | LOT | 战士 3 | (15,18) | (12,18) | IRONAXE, STEELAXE, HANDAXE | 00, 03 |
| U12-1 | DIECK | 佣兵 5 | (15,18) | (13,17) | IRONBLADE, IRONSWORD | 03, 03 |
| U12-2 | SHANNA | 天马骑士 1 | (16,18) | (14,17) | SLIMLANCE, JAVELIN, VULNERARY | 00, 03 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | CHAPTER2_4B | 重甲兵 5 | (16,3) | (16,4) | JAVELIN | 03, 03, 0x01, 0x20 |
| U03-1 | MELADY | 龙骑士 5 | (16,3) | (16,3) | STEELLANCE, JAVELIN | 03, 03, 0x01, 0x00 |
| U04-1 | CHAPTER2_SOLDIER_JAVELIN | 士兵 3 | (16,3) | (16,3) | IRONLANCE | 00, 00, 0x01, 0x00 |
| U05-1 | CHAPTER2_GENERIC | 战士 2 | (17,13) | (15,6) | IRONAXE | 0C, 11, 0x09, 0x00 |
| U05-2 | CHAPTER2_GENERIC | 弓手 3 | (18,14) | (17,4) | IRONBOW | 0C, 12, 0x29, 0x00 |
| U05-3 | CHAPTER2_SOLDIER_JAVELIN | 士兵 3 | (16,15) | (18,6) | JAVELIN | 00, 00, 0x01, 0x00 |
| U05-4 | CHAPTER2_GENERIC | 战士 1 | (17,12) | (17,11) | IRONAXE | 00, 06, 0x09, 0x00 |
| U05-5 | CHAPTER2_GENERIC | 战士 2 | (18,12) | (18,10) | IRONAXE | 00, 03, 0x09, 0x00 |
| U05-6 | CHAPTER2_SOLDIER_JAVELIN | 士兵 3 | (18,12) | (17,9) | JAVELIN | 00, 03, 0x01, 0x00 |
| U05-7 | CHAPTER2_GENERIC | 士兵 2 | (18,12) | (18,11) | IRONLANCE | 00, 06, 0x01, 0x00 |
| U05-8 | CHAPTER2_GENERIC | 战士 1 | (18,13) | (18,9) | IRONAXE | 00, 00, 0x09, 0x00 |
| U05-9 | CHAPTER2_GENERIC | 士兵 1 | (18,15) | (18,8) | JAVELIN | 00, 00, 0x09, 0x00 |
| U05-10 | CHAPTER2_GENERIC | 弓手 1 | (16,12) | (16,7) | IRONBOW | 00, 06, 0x09, 0x00 |
| U05-11 | CHAPTER2_GENERIC | 战士 3 | (16,12) | (16,10) | STEELAXE | 00, 03, 0x01, 0x00 |
| U05-12 | CHAPTER2_MERCENARY | 佣兵 3 | (17,9) | (17,7) | IRONBLADE | 00, 03, 0x01, 0x00 |
| U08-1 | CHAPTER2_SOLDIER_JAVELIN | 士兵 3 | (7,17) | (3,14) | IRONLANCE | 00, 03, 0x01, 0x00 |
| U09-1 | CHAPTER2_SOLDIER_JAVELIN | 士兵 3 | (8,18) | (5,16) | IRONLANCE | 00, 03, 0x01, 0x00 |
| U09-2 | CHAPTER2_SOLDIER_JAVELIN | 士兵 3 | (8,18) | (1,16) | IRONLANCE | 00, 03, 0x01, 0x00 |
| U10-1 | CHAPTER2_GENERIC | 战士 1 | (11,18) | (8,17) | IRONAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U10-2 | CHAPTER2_GENERIC | 战士 1 | (11,18) | (6,18) | IRONAXE | 00, 00, 0x09, 0x00 |
| U10-3 | CHAPTER2_GENERIC | 战士 2 | (11,18) | (4,18) | HANDAXE | 00, 03, 0x09, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| 准备后 | 移动 | CHAPTER2_4B 17 4 |
| 准备后 | 移动 | MELADY 13 -1 |
| 准备后 | 退场 | MELADY |
| 准备后 | 移动 | CHAPTER2_4B 16 4 |
| 准备后 | 按格移动 | (16,3) → (17,11) |
| 准备后 | 移动 | CHAPTER2_4B 16 3 |
| 准备后 | 移动 | MERLINUS 2 9 |
| 准备后 | 路径 | ELEN MoveScr_Chapter2_ElenA |
| 准备后 | 路径 | ELEN MoveScr_Chapter2_ElenB |
| 准备后 | 移动 | MERLINUS 1 9 |
| 准备后 | 移动 | ELEN 4 10 |
| T2 蓝 | 移动 | SHANNA 0 13 |
| T2 蓝 | 移动 | WARD 13 16 |
| T2 蓝 | 移动 | LOT 13 18 |
| T2 蓝 | 移动 | SHANNA 12 17 |
| T2 蓝 | 移动 | WARD 12 16 |
| T2 蓝 | 移动 | LOT 12 18 |
| T2 蓝 | 移动 | SHANNA 14 17 |

</details>

<details>
<summary>地图变化 · 2 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (2,2) | 3×3 | (3,4) 访问、(3,3) 破坏 |
| 1 | (3,4) | 1×1 | (3,4) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch2-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 190、PEAK × 95、FOREST × 29、CLIFF × 14、TILE_2C × 8、TILE_2E × 8、MOUNTAIN × 7、HOUSE × 3、FORT × 3、ARMORY × 1、GATE_0B × 1、VILLAGE × 1、VENDOR × 1。

**红方 20 人**　士兵×8、战士×8、弓手×2、重甲兵×1、佣兵×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 东北 | 9 | 士兵×3、战士×2、弓手×2、重甲兵×1、佣兵×1 |
| 西南 | 6 | 士兵×3、战士×3 |
| 东南 | 5 | 战士×3、士兵×2 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 准备后 | 红1 重甲兵×1 (16,4) / 红1 龙骑士×1 (16,3) / 移动 CHAPTER2_4B,17,4 / 移动 MELADY,13,-1 / 退场 MELADY / 移动 CHAPTER2_4B,16,4 / 红1 士兵×1 (16,3) / 移动 CHAPTER2_4B,16,3 / 红12 战士×5、士兵×4、弓手×2、佣兵×1 / 部署出击队 / 蓝1 MERLINUS (1,9) / 移动 MERLINUS,2,9 / 蓝1 ELEN (4,14) / 红1 士兵×1 (3,14) / 红2 士兵×2 (5,16) (1,16) / 红3 战士×3 (8,17) (6,18) (4,18) / 移动 MERLINUS,1,9 / 移动 ELEN,4,10 | — |
| T2 蓝 | 蓝2 WARD、LOT (12,16) (12,18) / 蓝2 DIECK、SHANNA (13,17) (14,17) / 移动 SHANNA,0,13 / 移动 WARD,13,16 / 移动 LOT,13,18 / 移动 SHANNA,12,17 / 移动 WARD,12,16 / 移动 LOT,12,18 / 移动 SHANNA,14,17 | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → DIECK | 见关联事件文件 | FLAG_CHAPTER2_ROYDIECKTALK |
| DIECK → ROY | 见关联事件文件 | FLAG_CHAPTER2_ROYDIECKTALK |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (7,9) 道具店 | `ShopItems_Chapter2_Vendor` | — |
| (6,1) 武器店 | `ShopItems_Chapter2_Armory` | — |
| (3,4) 访问 | 获得 ARMORSLAYER | — |
| (3,3) 破坏 | — | — |
| (6,7) 访问 | 见关联事件文件 | — |
| (0,4) 访问 | 见关联事件文件 | — |
| (5,7) 访问 | 见关联事件文件 | — |
| (16,3) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[ch2.c](../../../../gameinfo/chapterinfo/events/ch2.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c)

底图 `MapTsa_Ch2`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch2`。

</details>

# 终章 · 短纵深首领战

[章节总览](../README.md) · `CHAPTER_FINAL` · 17×18

**目标**　击破伊敦

**去向**　结局

**玩法重点**　把整场战斗压缩为准备最后一击所需的几个行动。

![我方推进、敌军部署与关键登场点](../images/chfinal-play.png)

[放大玩法图](../images/chfinal-play.png) · [地形白模](../images/chfinal-grid.png) · [无标记底图](../images/chfinal-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 中轴接近**　罗伊从南侧向伊敦靠近，把治疗者留在能支援最后一击的位置。

**紫红线 · 侧翼清龙**　分人挡住左右两条龙人来路，清出中央的攻击格。两边都安全后再让主力靠近。

**集中击破**　确认站位与伤害足够后集中攻击伊敦。拖得越久，随机增援越可能打乱阵形。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 夜晚，无初始雾 |
| 图集与配置 | `MapAsset12_Img` · `MapAsset12_TsaConf` |
| 部署基数 | 蓝方 10 位，红方 3 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 罗伊演出后在 (8,16)，先离开南侧队列。
- 两名龙人位于 (5,7)、(11,7)，左右可各派一人牵制。
- 伊敦在 (8,2)，周围的攻击格决定能否补刀。

## 节奏与取舍

敌方每回合进入随机增援脚本。拖到下轮能多一次治疗，也可能需要先处理两翼的新敌人。

开场伊敦从萨满变为魔龙。罗伊在演出后移动至 (8,16)。击破判定检查标志 114。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | 敌方阶段 | 敌军 | (2,2) (14,2) (2,7) (14,7) |

## 我方出发位置

**出击位**　罗伊 (8,16) (7,15) (9,15) (10,16) (6,16) (8,14) (8,13) (6,13) (10,13) (8,17)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　对比先清两侧和直接突破中轴，记录第一次能安全攻击伊敦时还剩多少个可行动单位。
2. **设计取舍**　要不要保留用一次额外准备换取特定终结者的空间？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表 | Unk_08681D04 | 10 |
| U02 | 初始表 | Unk_08681DB4 | 3 |
| U03 | T1 蓝 | Unk_08681DF4 | 1 |
| U04 | T1–255 红 | Unk_08681E14 | 1 |
| U05 | T1–255 红 | Unk_08681E34 | 1 |
| U06 | T1–255 红 | Unk_08681E54 | 1 |
| U07 | T1–255 红 | Unk_08681E74 | 1 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 15 | (8,16) | (8,15) | BINDINGBLADE, RAPIER, SILVERSWORD, LIGHTBRAND | 0 |
| U01-2 | FIR | 剑圣 18 | (7,15) | (7,15) | WODAO | 0 |
| U01-3 | NIIME | 德鲁伊 20 | (7,17) | (9,15) | NOSFERATU, ECLIPSE, NOSFERATU, PHYSICSTAFF | 0 |
| U01-4 | YODER | 主教 20 | (9,17) | (10,16) | AUREOLA, PURGE, FORTIFYSTAFF, RECOVERSTAFF | 0 |
| U01-5 | FAE | 龙人 20 | (6,16) | (6,16) | DIVINESTONE | 0 |
| U01-6 | KLEIN | 狙击手 18 | (10,16) | (8,14) | MULAGIR, SILVERBOW, KILLERBOW, BRAVEBOW | 0 |
| U01-7 | DOUGLAS | 将军 18 | (8,13) | (8,13) | ARMADS, SILVERAXE, SILVERLANCE, KILLERAXE | 0 |
| U01-8 | ECHIDNA | 勇者 20 | (6,13) | (6,13) | DURANDAL, BRAVEAXE, SILVERSWORD, SILVERAXE | 0x78, 00 |
| U01-9 | KAREL | 剑圣 20 | (10,13) | (10,13) | WYRMSLAYER, KILLINGEDGE, BRAVESWORD, WODAO | 0 |
| U01-10 | LILINA | 贤者 20 | (8,17) | (8,17) | FORBLAZE, BOLTING, AIRCALIBUR, PHYSICSTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | IDUNN | 萨满 20 | (8,2) | (8,2) | DARKBREATH | 00, 03 |
| U02-2 | UNKNOWN_B2 | 龙人 19 | (5,7) | (5,7) | FIRESTONE, ELIXIR | 00, 00, 0x09, 0x00 |
| U02-3 | UNKNOWN_B2 | 龙人 18 | (11,7) | (11,7) | FIRESTONE, ELIXIR | 00, 00, 0x09, 0x00 |
| U03-1 | IDUNN_DRAGON | 魔龙 20 | (8,2) | (8,2) | DARKBREATH | 00, 03 |
| U04-1 | UNKNOWN_B2 | 龙人 18 | (2,2) | (2,2) | FIRESTONE, ELIXIR | 00, 00, 0x09, 0x00 |
| U05-1 | UNKNOWN_B2 | 龙人 17 | (14,2) | (14,2) | FIRESTONE, ELIXIR | 00, 00, 0x09, 0x00 |
| U06-1 | UNKNOWN_B2 | 龙人 19 | (2,7) | (2,7) | FIRESTONE, ELIXIR | 00, 00, 0x09, 0x00 |
| U07-1 | UNKNOWN_B2 | 龙人 18 | (14,7) | (14,7) | FIRESTONE, ELIXIR | 00, 00, 0x09, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 移动 | ROY 8 9 |
| T1 蓝 | 退场 | IDUNN |
| T1 蓝 | 移动 | ROY 8 16 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/chfinal-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　FLOOR_18 × 119、WALL × 110、TILE_00 × 48、STAIRS × 15、FLOOR_17 × 14。

**红方 3 人**　龙人×2、魔龙×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 2 | 龙人×1、魔龙×1 |
| 东北 | 1 | 龙人×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 调用 InitPlayerDeployUnits / 调用 InitPlayerDeployUnitPositions / 调用 RefreshEntityMaps / 调用 RefreshUnitSprites / 移动 ROY,8,9 / 调用 PlaySe269 / 退场 IDUNN / 红1 魔龙×1 (8,2) / 调用 FinalChapter_InitUnitQuotes / 移动 ROY,8,16 | — |
| T1–255 红 | 含分支 · 检查 IsThreeOrMoreNonBlueAlive / 检查 EventRandOneInFive / 红1 龙人×1 (2,2) / 红1 龙人×1 (14,2) / 红1 龙人×1 (2,7) / 红1 龙人×1 (14,7) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [final.c](../../../../gameinfo/chapterinfo/event_scripts/final.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [final.c](../../../../gameinfo/chapterinfo/events/final.c)

底图 `MapTsa_Ch25`，地形 `MapAsset12_TsaConf`，变化表 `无`。

</details>

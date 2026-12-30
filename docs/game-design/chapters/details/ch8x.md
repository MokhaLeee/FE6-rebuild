# 第 8X 章 · 火焰地板上的接力

[章节总览](../README.md) · `CHAPTER_8X` · 26×26

**目标**　制压 (3,2)

**去向**　9

**玩法重点**　让等待和前进都要付出生命值或行动成本。

![我方推进、敌军部署与关键登场点](../images/ch8x-play.png)

[放大玩法图](../images/ch8x-play.png) · [地形白模](../images/ch8x-grid.png) · [无标记底图](../images/ch8x-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 前排试探**　用持剑前卫接住斧兵，让法师紧跟处理混在前排的佣兵。

**错开火焰**　每次转弯先确定治疗者能停在哪里。受伤者退到队伍内侧，别把所有人停在同片机关上。

**换人攻座**　进入西北前给主力补满生命，换上命中稳定的武器，再给罗伊腾出制压格。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 火焰，无初始雾 |
| 图集与配置 | `MapAsset07_Img` · `MapAsset07_TsaConf` |
| 部署基数 | 蓝方 10 位，红方 31 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 东南 (23,23) 可以调整队序。
- 绕向西北的走廊里，火焰格会打断适合连续站人的队列。
- 西北 (3,2) 需要保留命中和治疗余量。

## 节奏与取舍

没有固定的增援波次。前排一停，后排可能只能停在危险格，机关把最慢一人的移动变成全队问题。

## 我方出发位置

**出击位**　罗伊 (23,23) (24,22) (24,24) (22,22) (22,24) (25,23) (23,21) (23,25) (21,25) (21,23)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　让重甲和剑士分别领队，记录首次需要在火焰附近停两回合的格子与治疗次数。
2. **设计取舍**　安全格之间的间距是否应允许最低移动力的出击者独立通过？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_0868424C | 10 |
| U02 | 初始表 | Unk_086842FC | 31 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 5 | (23,23) | (23,23) | RAPIER, IRONSWORD, DOORKEY, ARMORSLAYER | 0 |
| U01-2 | LANCE | 骑士 10 | (24,22) | (24,22) | IRONSWORD, IRONLANCE, JAVELIN, HORSESLAYER | 0 |
| U01-3 | ALEN | 骑士 10 | (24,24) | (24,24) | IRONSWORD, IRONLANCE, JAVELIN, STEELLANCE | 0 |
| U01-4 | CLARINE | 神官骑士 8 | (22,22) | (22,22) | HEALSTAFF, HEALSTAFF, MENDSTAFF, VULNERARY | 0 |
| U01-5 | RUTGER | 剑士 12 | (22,24) | (22,24) | IRONSWORD, KILLINGEDGE, CHESTKEY | 0 |
| U01-6 | DIECK | 佣兵 11 | (25,23) | (25,23) | IRONSWORD, IRONBLADE | 0 |
| U01-7 | LUGH | 魔法师 11 | (23,21) | (23,21) | FIRE, FIRE, THUNDER | 0 |
| U01-8 | SHANNA | 天马骑士 10 | (23,25) | (23,25) | IRONLANCE, JAVELIN, STEELLANCE, SLIMLANCE | 0 |
| U01-9 | ZELOT | 圣骑士 11 | (21,25) | (21,25) | IRONLANCE, JAVELIN, STEELLANCE, SLIMLANCE | 0 |
| U01-10 | MERLINUS | 输送队 1 | (21,23) | (21,23) | IRONSWORD, IRONLANCE, JAVELIN, FIRE | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_B5 | 勇者 1 | (3,2) | (3,2) | STEELBLADE, HANDAXE | 03, 03, 0x02, 0x20 |
| U02-2 | UNKNOWN_B3 | 战士 10 | (0,2) | (0,2) | STEELAXE | 00, 03, 0x02, 0x00 |
| U02-3 | UNKNOWN_B3 | 战士 10 | (6,2) | (6,2) | STEELAXE | 00, 03, 0x02, 0x00 |
| U02-4 | UNKNOWN_B3 | 魔法师 12 | (3,4) | (3,4) | AIRCALIBUR, VULNERARY | 03, 03, 0x01, 0x20 |
| U02-5 | UNKNOWN_B3 | 战士 7 | (25,13) | (25,13) | STEELAXE, HANDAXE, DOORKEY | 00, 00, 0x2A, 0x00 |
| U02-6 | UNKNOWN_B3 | 弓手 8 | (3,12) | (3,12) | STEELBOW | 00, 00, 0x0A, 0x00 |
| U02-7 | UNKNOWN_B3 | 剑士 8 | (6,12) | (6,12) | ARMORSLAYER | 00, 03, 0x32, 0x00 |
| U02-8 | UNKNOWN_B3 | 魔法师 7 | (8,11) | (8,11) | ELFIRE, VULNERARY | 03, 03, 0x01, 0x20 |
| U02-9 | UNKNOWN_B3 | 弓手 6 | (8,13) | (8,13) | STEELBOW | 03, 03, 0x2A, 0x00 |
| U02-10 | UNKNOWN_B3 | 佣兵 10 | (10,12) | (10,12) | KILLINGEDGE, VULNERARY | 03, 03, 0x01, 0x20 |
| U02-11 | UNKNOWN_B3 | 战士 6 | (13,11) | (13,11) | STEELAXE | 00, 03, 0x02, 0x00 |
| U02-12 | UNKNOWN_B3 | 战士 6 | (15,11) | (15,11) | STEELAXE | 00, 03, 0x02, 0x00 |
| U02-13 | UNKNOWN_B4 | 佣兵 10 | (14,2) | (14,2) | STEELSWORD, VULNERARY | 00, 03, 0x01, 0x20 |
| U02-14 | UNKNOWN_B3 | 战士 6 | (15,1) | (15,1) | STEELAXE | 00, 03, 0x02, 0x00 |
| U02-15 | UNKNOWN_B3 | 战士 6 | (15,3) | (15,3) | STEELAXE | 00, 03, 0x02, 0x00 |
| U02-16 | UNKNOWN_B3 | 魔法师 8 | (14,9) | (14,9) | ELFIRE, VULNERARY | 03, 03, 0x01, 0x20 |
| U02-17 | UNKNOWN_B4 | 佣兵 6 | (24,4) | (24,4) | IRONSWORD, VULNERARY | 00, 03, 0x09, 0x00 |
| U02-18 | UNKNOWN_B3 | 战士 5 | (19,1) | (19,1) | IRONAXE, HANDAXE | 00, 03, 0x0A, 0x00 |
| U02-19 | UNKNOWN_B3 | 战士 5 | (20,3) | (20,3) | IRONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| U02-20 | UNKNOWN_B3 | 战士 6 | (25,3) | (25,3) | IRONAXE, HANDAXE | 00, 03, 0x0A, 0x00 |
| U02-21 | UNKNOWN_B3 | 佣兵 7 | (23,3) | (23,3) | STEELSWORD | 00, 03, 0x02, 0x00 |
| U02-22 | UNKNOWN_B3 | 魔法师 6 | (24,8) | (24,8) | THUNDER, VULNERARY | 03, 03, 0x01, 0x20 |
| U02-23 | UNKNOWN_B3 | 弓手 5 | (24,11) | (24,11) | STEELBOW | 00, 03, 0x2A, 0x00 |
| U02-24 | UNKNOWN_B3 | 剑士 6 | (9,22) | (9,22) | STEELSWORD, VULNERARY | 00, 00, 0x09, 0x00 |
| U02-25 | UNKNOWN_B3 | 战士 6 | (23,13) | (23,13) | STEELAXE | 00, 00, 0x0A, 0x00 |
| U02-26 | UNKNOWN_B3 | 战士 10 | (6,22) | (6,22) | HALBERD | 00, 00, 0x0A, 0x00 |
| U02-27 | UNKNOWN_B3 | 战士 5 | (6,24) | (6,24) | IRONAXE, HANDAXE | 00, 00, 0x02, 0x00 |
| U02-28 | UNKNOWN_B3 | 战士 5 | (3,23) | (3,23) | IRONAXE, HANDAXE | 00, 00, 0x02, 0x00 |
| U02-29 | UNKNOWN_B3 | 魔法师 5 | (12,22) | (12,22) | FIRE | 00, 00, 0x02, 0x00 |
| U02-30 | UNKNOWN_B4 | 佣兵 3 | (16,21) | (16,21) | IRONSWORD | 00, 00, 0x02, 0x00 |
| U02-31 | UNKNOWN_B4 | 佣兵 3 | (16,23) | (16,23) | STEELSWORD | 00, 00, 0x02, 0x00 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch8x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　ROAD × 265、WALL × 125、VALLEY × 105、PLAINS × 99、CLIFF × 50、FLOOR_17 × 28、STAIRS × 3、THRONE × 1。

**红方 31 人**　战士×14、佣兵×6、魔法师×5、弓手×3、剑士×2、勇者×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 8 | 战士×2、魔法师×2、勇者×1、弓手×1、剑士×1、佣兵×1 |
| 东北 | 13 | 战士×7、佣兵×3、魔法师×2、弓手×1 |
| 西南 | 6 | 战士×3、弓手×1、剑士×1、魔法师×1 |
| 东南 | 4 | 战士×2、佣兵×2 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 调用 AddChapter8xFireTraps / 部署出击队 | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (3,2) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter8x.c](../../../../gameinfo/chapterinfo/event_scripts/chapter8x.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch8x.c](../../../../gameinfo/chapterinfo/events/ch8x.c)

底图 `MapTsa_Ch8x`，地形 `MapAsset07_TsaConf`，变化表 `无`。

</details>

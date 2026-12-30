# 第 20XI 章 · 北上突破密集守军

[章节总览](../README.md) · `CHAPTER_20X_I` · 32×32

**目标**　制压 (16,1)

**去向**　21

**玩法重点**　让开局三处孤立的队伍从不同方向拆掉同一片火力。

![我方推进、敌军部署与关键登场点](../images/ch20xi-play.png)

[放大玩法图](../images/ch20xi-play.png) · [地形白模](../images/ch20xi-grid.png) · [无标记底图](../images/ch20xi-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 南队北攻**　罗伊带南队从底边向北。前排先开墙或清门，弓手和法师在后面跟进。

**紫红线 · 两角自救**　西北和东北各有孤立出击位。把能自保的人分到两角，从外向内清掉远程敌人。

**三队夹击**　两侧先分散北厅的火力，待南队靠近再从侧面接应。给罗伊留通往王座的格子。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset10_Img` · `MapAsset10_TsaConf` |
| 部署基数 | 蓝方 13 位，红方 40 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 南端 (13,31) 有罗伊，路程最长。
- 西北 (0,1) 与东北 (30,3) 各有少量出击位，起步就得自保。
- 北厅 (16,1) 两面可接应，墙体破坏顺序决定是否提前接战。

## 节奏与取舍

没有固定后续波次催促。两角若过早向中间打通，可能独自承受弓手和萨满，而南队还在赶路。

## 我方出发位置

**出击位**　罗伊 (13,31) (0,1) (30,3) (15,31) (0,3) (30,5) (12,30) (16,30) (2,1) (11,31) (14,30) (30,1) (17,31)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　交换两角的高魔防单位与破墙单位，比较南队抵达前哪一边先需要治疗。
2. **设计取舍**　侧队应该能独立攻到北厅，还是更适合先自保再合击？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_08685100 | 13 |
| U02 | 初始表 | Unk_086851E0 | 40 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 7 | (13,31) | (13,31) | RAPIER, IRONSWORD, DOORKEY, ARMORSLAYER | 0 |
| U01-2 | MARCUS | 圣骑士 6 | (0,1) | (0,1) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | ALEN | 骑士 8 | (30,3) | (30,3) | IRONSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-4 | LANCE | 骑士 5 | (15,31) | (15,31) | IRONSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-5 | BORS | 重甲兵 10 | (0,3) | (0,3) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-6 | RUTGER | 剑士 6 | (30,5) | (30,5) | KILLINGEDGE | 0 |
| U01-7 | ASTOLFO | 盗贼 10 | (12,30) | (12,30) | LOCKPICK, IRONSWORD | 0 |
| U01-8 | BARTHE | 重甲兵 10 | (16,30) | (16,30) | STEELLANCE | 0 |
| U01-9 | CHAD | 盗贼 10 | (2,1) | (2,1) | LOCKPICK, IRONSWORD | 0 |
| U01-10 | MERLINUS | 输送队 1 | (11,31) | (11,31) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |
| U01-11 | SHANNA | 天马骑士 10 | (14,30) | (14,30) | STEELLANCE, JAVELIN | 0 |
| U01-12 | JUNO | 隼骑士 10 | (30,1) | (30,1) | SILVERLANCE | 0 |
| U01-13 | THEA | 天马骑士 18 | (17,31) | (17,31) | STEELLANCE, JAVELIN | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_BA | 将军 12 | (16,1) | (16,1) | SILVERLANCE, SPEAR | 03, 03, 0x01, 0x20 |
| U02-2 | UNKNOWN_BB | 德鲁伊 5 | (17,13) | (17,13) | SLEEPSTAFF, PHYSICSTAFF, NOSFERATU | 00, 06, 0x01, 0x00 |
| U02-3 | UNKNOWN_BB | 德鲁伊 5 | (15,13) | (15,13) | BERSERKSTAFF, PHYSICSTAFF, FLUX | 00, 06, 0x01, 0x00 |
| U02-4 | UNKNOWN_BB | 狙击手 7 | (11,6) | (11,6) | LONGBOW | 00, 06, 0x29, 0x00 |
| U02-5 | UNKNOWN_BB | 剑士 18 | (11,12) | (11,12) | STEELSWORD | 00, 06, 0x01, 0x00 |
| U02-6 | UNKNOWN_BB | 萨满 18 | (15,9) | (15,9) | FLUX | 00, 03, 0x01, 0x00 |
| U02-7 | UNKNOWN_BB | 萨满 18 | (17,9) | (17,9) | FLUX | 00, 03, 0x01, 0x00 |
| U02-8 | UNKNOWN_BB | 狙击手 7 | (12,17) | (12,17) | LONGBOW | 03, 03, 0x29, 0x00 |
| U02-9 | UNKNOWN_BB | 剑圣 8 | (16,4) | (16,4) | KILLINGEDGE | 00, 06, 0x01, 0x00 |
| U02-10 | UNKNOWN_BB | 狙击手 7 | (21,17) | (21,17) | LONGBOW | 00, 06, 0x29, 0x00 |
| U02-11 | UNKNOWN_BB | 剑士 18 | (21,3) | (21,3) | STEELSWORD | 00, 06, 0x01, 0x00 |
| U02-12 | UNKNOWN_BB | 狙击手 7 | (21,8) | (21,8) | LONGBOW | 00, 06, 0x29, 0x00 |
| U02-13 | UNKNOWN_BB | 弓手 20 | (24,5) | (24,5) | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| U02-14 | UNKNOWN_BB | 萨满 18 | (24,10) | (23,10) | FLUX | 00, 06, 0x01, 0x00 |
| U02-15 | UNKNOWN_BB | 勇士 18 | (23,8) | (23,8) | HAMMER | 00, 06, 0x01, 0x00 |
| U02-16 | UNKNOWN_BB | 弓手 19 | (24,21) | (24,21) | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| U02-17 | UNKNOWN_BB | 萨满 18 | (19,22) | (19,22) | FLUX | 00, 06, 0x01, 0x00 |
| U02-18 | UNKNOWN_BB | 剑圣 7 | (9,17) | (9,17) | BRAVESWORD | 00, 06, 0x29, 0x00 |
| U02-19 | UNKNOWN_BB | 勇士 7 | (17,21) | (17,21) | BRAVEAXE | 00, 06, 0x29, 0x00 |
| U02-20 | UNKNOWN_BB | 弓手 19 | (13,22) | (13,22) | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| U02-21 | UNKNOWN_BB | 萨满 16 | (8,19) | (8,19) | FLUX | 00, 06, 0x01, 0x00 |
| U02-22 | UNKNOWN_BB | 弓手 19 | (9,14) | (9,14) | STEELBOW, VULNERARY | 00, 06, 0x01, 0x00 |
| U02-23 | UNKNOWN_BB | 萨满 16 | (8,4) | (8,4) | FLUX | 00, 06, 0x01, 0x00 |
| U02-24 | UNKNOWN_BB | 勇士 18 | (9,2) | (9,2) | HAMMER | 00, 06, 0x01, 0x00 |
| U02-25 | UNKNOWN_BB | 战士 18 | (5,3) | (5,3) | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| U02-26 | UNKNOWN_BB | 勇士 6 | (5,9) | (5,9) | SILVERAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| U02-27 | UNKNOWN_BB | 弓手 17 | (6,6) | (6,6) | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| U02-28 | UNKNOWN_BB | 战士 18 | (5,17) | (5,17) | STEELAXE | 00, 06, 0x01, 0x00 |
| U02-29 | UNKNOWN_BB | 弓手 17 | (6,21) | (6,21) | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| U02-30 | UNKNOWN_BB | 德鲁伊 7 | (5,24) | (5,24) | NOSFERATU, MENDSTAFF | 00, 06, 0x01, 0x00 |
| U02-31 | UNKNOWN_BB | 战士 18 | (11,26) | (11,26) | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| U02-32 | UNKNOWN_BB | 勇士 18 | (10,25) | (10,25) | HAMMER | 00, 06, 0x01, 0x00 |
| U02-33 | UNKNOWN_BB | 战士 18 | (17,26) | (17,26) | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| U02-34 | UNKNOWN_BB | 勇士 18 | (18,25) | (18,25) | HAMMER | 00, 06, 0x01, 0x00 |
| U02-35 | UNKNOWN_BB | 战士 19 | (26,26) | (26,26) | POISONAXE, HANDAXE | 00, 06, 0x29, 0x00 |
| U02-36 | UNKNOWN_BB | 剑圣 7 | (24,24) | (24,25) | LIGHTBRAND | 00, 06, 0x01, 0x00 |
| U02-37 | UNKNOWN_BB | 弓手 17 | (27,16) | (27,16) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-38 | UNKNOWN_BB | 狙击手 7 | (26,14) | (26,14) | LONGBOW | 00, 06, 0x29, 0x00 |
| U02-39 | UNKNOWN_BB | 战士 18 | (27,12) | (27,12) | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| U02-40 | UNKNOWN_BB | 战士 18 | (27,3) | (27,3) | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |

</details>

<details>
<summary>地图变化 · 28 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (1,20) | 3×3 | — |
| 1 | (4,7) | 2×4 | — |
| 2 | (4,13) | 2×4 | — |
| 3 | (4,23) | 2×4 | — |
| 4 | (7,0) | 2×4 | — |
| 5 | (7,17) | 2×4 | — |
| 6 | (10,4) | 2×4 | — |
| 7 | (10,15) | 2×4 | — |
| 8 | (8,23) | 3×3 | — |
| 9 | (11,19) | 3×3 | — |
| 10 | (11,27) | 3×3 | — |
| 11 | (13,9) | 2×3 | — |
| 12 | (16,15) | 3×3 | — |
| 13 | (15,23) | 3×3 | — |
| 14 | (18,27) | 3×3 | — |
| 15 | (19,8) | 2×4 | — |
| 16 | (19,19) | 3×3 | — |
| 17 | (22,2) | 2×4 | — |
| 18 | (22,13) | 2×4 | — |
| 19 | (22,23) | 3×3 | — |
| 20 | (23,27) | 3×3 | — |
| 21 | (25,0) | 2×4 | — |
| 22 | (25,9) | 2×4 | — |
| 23 | (25,18) | 2×3 | — |
| 24 | (26,28) | 2×4 | — |
| 25 | (28,4) | 2×4 | — |
| 26 | (28,15) | 2×4 | — |
| 27 | (28,23) | 2×4 | — |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch20xi-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　FLOOR_17 × 655、WALL × 327、WALL_BREAKABLE × 38、STAIRS × 3、THRONE × 1。

**红方 40 人**　弓手×7、战士×7、萨满×6、勇士×6、狙击手×5、德鲁伊×3、剑圣×3、剑士×2、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 10 | 萨满×2、弓手×2、勇士×2、德鲁伊×1、狙击手×1、剑士×1、战士×1 |
| 东北 | 12 | 萨满×2、狙击手×2、战士×2、将军×1、德鲁伊×1、剑圣×1、剑士×1、弓手×1、勇士×1 |
| 西南 | 9 | 弓手×2、战士×2、狙击手×1、剑圣×1、萨满×1、德鲁伊×1、勇士×1 |
| 东南 | 9 | 弓手×2、勇士×2、战士×2、狙击手×1、萨满×1、剑圣×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 部署出击队 / 检查 IsZelotBlueDeployed / 检查 IsJunoBlueDeployed | — |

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
| (16,1) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter20ax.c](../../../../gameinfo/chapterinfo/event_scripts/chapter20ax.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch20ax.c](../../../../gameinfo/chapterinfo/events/ch20ax.c)

底图 `MapTsa_Ch20cx`，地形 `MapAsset10_TsaConf`，变化表 `MapChange_Ch20cx`。

</details>

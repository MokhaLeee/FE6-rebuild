# 第 10B 章 · 从南向北的接应战

[章节总览](../README.md) · `CHAPTER_10_B` · 23×32

**目标**　制压 (20,2)

**去向**　11B

**玩法重点**　把 A 线集中在城镇的接应战拉成跨越南北的长途护送。

![我方推进、敌军部署与关键登场点](../images/ch10b-play.png)

[放大玩法图](../images/ch10b-play.png) · [地形白模](../images/ch10b-grid.png) · [无标记底图](../images/ch10b-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 西路迎天马**　带莉莉娜接触冈萨雷斯。夏妮沿西路靠近村庄，在山下迎接 T10 从北面来的缇特。

**紫红线 · 南线接克莱因**　克拉莉奈或罗伊沿南部向东，T8 接应克莱因。随后带他北上接近天马队。

**东北合流**　清掉沿途威胁村庄的山贼，让对话者先行。最后两队在东北据点收口。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset06_Img` · `MapAsset06_TsaConf` |
| 部署基数 | 蓝方 12 位，红方 26 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西南 (2,30) 离西部村群近，离东南说客目标远。
- 克莱因在 (21,30) 一带出现，必须提前向东派人。
- 缇特从北面山地 (12,1) 登场，地面队要在山下接人。

## 节奏与取舍

T6 西北山贼、T8 东南弓兵和 T10 北部天马连成三个方向。不能等看到第三队才从南边出发。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T6 | 敌军 | (0,0) (0,1) |
| B | T6、T9、T11、T13 | 敌军 | (1,1) (1,0) |
| C | T8 | 敌军 | (21,30) (20,29) (22,29) (20,31) (22,31) |
| D | T10 | 敌军 | (12,1) (11,0) (13,0) (12,2) (14,2) (2,30) (1,29) (1,31) (3,29) (3,31) |

## 我方出发位置

**出击位**　罗伊 (2,30) (2,31) (1,28) (1,30) (5,28) (5,30) (6,29) (3,29) (3,28) (4,29) (3,30) (2,29)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　比较夏妮先北上与留在东南协助克莱因，两种走法分别有几次机会避免误伤天马。
2. **设计取舍**　想保全两支小队时，是否应允许不靠飞行救出也能完成？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Chapter10B_Deploy | 12 |
| U02 | 初始表 | Chapter10B_Red | 26 |
| U03 | T1 红 | Chapter10B_CutsceneGalle | 1 |
| U04 | T1 红 | Chapter10B_CutsceneMelady | 1 |
| U05 | T6 红 | Unk_0868220C | 2 |
| U06 | T6 红、T9 红、T11 红、T13 红 | Unk_086821DC | 2 |
| U07 | T8 红 | Chapter10B_KleinSquadA | 3 |
| U08 | T8 红 | Chapter10B_KleinSquadB | 2 |
| U09 | T8 红 | Chapter10B_CutsceneThea | 1 |
| U10 | T10 红 | Chapter10B_TheaSquadA | 3 |
| U11 | T10 红 | Chapter10B_TheaSquadB | 2 |
| U12 | T10 红 | Unk_0868238C | 3 |
| U13 | T10 红 | Unk_086823CC | 2 |
| U14 | 困难 T15 红 | Unk_0868223C | 3 |
| U15 | 困难 T15 红 | Unk_0868227C | 2 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 9 | (2,30) | (2,30) | RAPIER, IRONSWORD, DOORKEY | 0 |
| U01-2 | LILINA | 魔法师 7 | (2,31) | (2,31) | THUNDER, FIRE, VULNERARY | 0 |
| U01-3 | ALEN | 骑士 10 | (1,28) | (1,28) | IRONSWORD, IRONLANCE, JAVELIN, STEELLANCE | 0 |
| U01-4 | LANCE | 骑士 10 | (1,30) | (1,30) | IRONSWORD, IRONLANCE, JAVELIN, STEELLANCE | 0 |
| U01-5 | WARD | 战士 8 | (5,28) | (5,28) | IRONAXE, HAMMER, HANDAXE, STEELAXE | 0 |
| U01-6 | LOT | 战士 9 | (5,30) | (5,30) | IRONAXE, HAMMER, HANDAXE, STEELAXE | 0 |
| U01-7 | OGIER | 佣兵 9 | (6,29) | (6,29) | IRONBLADE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-8 | LUGH | 魔法师 9 | (3,29) | (3,29) | FIRE, THUNDER, VULNERARY | 0 |
| U01-9 | CHAD | 盗贼 9 | (3,28) | (3,28) | IRONSWORD, LOCKPICK | 0 |
| U01-10 | SHANNA | 天马骑士 10 | (4,29) | (4,29) | STEELLANCE, JAVELIN | 0 |
| U01-11 | CLARINE | 神官骑士 11 | (3,30) | (3,30) | HEALSTAFF, UNLOCKSTAFF, RESTORESTAFF, VULNERARY | 0 |
| U01-12 | MERLINUS | 输送队 1 | (2,29) | (2,29) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_68 | 将军 5 | (20,2) | (20,2) | SILVERLANCE, JAVELIN | 03, 03, 0x01, 0x20 |
| U02-2 | UNKNOWN_81 | 佣兵 12 | (19,4) | (19,4) | STEELBLADE | 00, 00, 0x09, 0x00 |
| U02-3 | UNKNOWN_81 | 神官 12 | (21,4) | (21,4) | PHYSICSTAFF | 0E, 03, 0x11, 0x20 |
| U02-4 | UNKNOWN_81 | 战士 10 | (22,9) | (22,9) | STEELAXE | 00, 03, 0x01, 0x00 |
| U02-5 | UNKNOWN_81 | 战士 10 | (22,19) | (22,19) | STEELAXE | 00, 03, 0x01, 0x00 |
| U02-6 | UNKNOWN_81 | 弓手 11 | (18,8) | (18,8) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-7 | UNKNOWN_81 | 战士 12 | (19,13) | (19,13) | KILLERAXE | 00, 03, 0x09, 0x00 |
| U02-8 | UNKNOWN_81 | 萨满 9 | (17,13) | (17,13) | NOSFERATU | 00, 03, 0x01, 0x00 |
| U02-9 | UNKNOWN_81 | 弓手 12 | (18,19) | (18,19) | STEELBOW | 00, 00, 0x29, 0x00 |
| U02-10 | UNKNOWN_81 | 战士 10 | (12,28) | (12,28) | STEELAXE | 00, 00, 0x09, 0x00 |
| U02-11 | UNKNOWN_81 | 战士 10 | (14,28) | (14,28) | HANDAXE | 00, 03, 0x01, 0x00 |
| U02-12 | UNKNOWN_81 | 佣兵 9 | (18,27) | (18,27) | STEELSWORD | 00, 03, 0x01, 0x00 |
| U02-13 | UNKNOWN_81 | 战士 10 | (6,6) | (6,6) | HANDAXE | 00, 03, 0x01, 0x00 |
| U02-14 | UNKNOWN_81 | 弓手 11 | (12,9) | (12,9) | IRONBOW | 00, 06, 0x29, 0x00 |
| U02-15 | UNKNOWN_81 | 弓手 12 | (7,11) | (7,11) | IRONBOW | 00, 00, 0x29, 0x00 |
| U02-16 | UNKNOWN_81 | 战士 10 | (11,11) | (11,11) | STEELAXE | 00, 00, 0x09, 0x00 |
| U02-17 | UNKNOWN_81 | 萨满 10 | (15,17) | (15,17) | FLUX | 00, 06, 0x01, 0x00 |
| U02-18 | UNKNOWN_81 | 萨满 10 | (17,21) | (17,21) | FLUX | 00, 06, 0x01, 0x00 |
| U02-19 | UNKNOWN_81 | 弓手 11 | (16,19) | (16,19) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-20 | UNKNOWN_81 | 弓手 12 | (15,24) | (15,24) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-21 | UNKNOWN_81 | 萨满 12 | (13,15) | (13,15) | FLUX | 00, 03, 0x01, 0x00 |
| U02-22 | UNKNOWN_81 | 战士 10 | (13,19) | (13,19) | STEELAXE | 00, 00, 0x09, 0x00 |
| U02-23 | UNKNOWN_81 | 萨满 9 | (13,23) | (13,23) | FLUX | 00, 03, 0x01, 0x00 |
| U02-24 | UNKNOWN_81 | 神官 11 | (18,4) | (18,4) | PHYSICSTAFF | 00, 03, 0x01, 0x00 |
| U02-25 | UNKNOWN_81 | 弓手 12 | (8,17) | (8,17) | STEELBOW | 00, 03, 0x29, 0x00 |
| U02-26 | UNKNOWN_81 | 战士 10 | (3,16) | (3,16) | STEELAXE | 00, 03, 0x01, 0x00 |
| U03-1 | GALLE | 龙骑将 6 | (6,0) | (6,0) | SILVERBOW, WHITEGEM | 01, 00, 0x29, 0x00 |
| U04-1 | MELADY | 龙骑士 6 | (20,2) | (6,1) | SILVERBOW, WHITEGEM | 01, 00, 0x29, 0x00 |
| U05-1 | UNKNOWN_B6 | 山贼 11 | (2,0) | (0,0) | IRONAXE | 00, 04, 0x09, 0x00 |
| U05-2 | GONZALEZ_ALT | 山贼 11 | (2,0) | (0,1) | DEVILAXE | 00, 04, 0x09, 0x00 |
| U06-1 | UNKNOWN_80 | 山贼 13 | (2,0) | (1,1) | IRONAXE | 00, 04, 0x09, 0x00 |
| U06-2 | UNKNOWN_80 | 山贼 13 | (2,0) | (1,0) | HANDAXE | 00, 04, 0x09, 0x00 |
| U07-1 | KLEIN | 狙击手 1 | (21,31) | (21,30) | SILVERBOW, WHITEGEM | 01, 00, 0x29, 0x00 |
| U07-2 | KLEIN_SQUAD | 弓手 14 | (20,28) | (20,29) | STEELBOW | 00, 00, 0x29, 0x00 |
| U07-3 | KLEIN_SQUAD | 弓手 14 | (22,28) | (22,29) | STEELBOW | 00, 00, 0x29, 0x00 |
| U08-1 | KLEIN_SQUAD | 弓手 15 | (20,30) | (20,31) | STEELBOW | 00, 00, 0x29, 0x00 |
| U08-2 | KLEIN_SQUAD | 弓手 15 | (22,30) | (22,31) | STEELBOW | 00, 00, 0x29, 0x00 |
| U09-1 | THEA | 天马骑士 6 | (17,31) | (20,30) | SILVERBOW, WHITEGEM | 01, 00, 0x29, 0x00 |
| U10-1 | THEA | 天马骑士 8 | (12,0) | (12,1) | SLIMLANCE, JAVELIN | 01, 00, 0x69, 0x00 |
| U10-2 | THEA_SQUAD | 天马骑士 6 | (10,0) | (11,0) | STEELLANCE | 00, 00, 0x69, 0x00 |
| U10-3 | THEA_SQUAD | 天马骑士 6 | (14,0) | (13,0) | STEELLANCE | 00, 00, 0x69, 0x00 |
| U11-1 | THEA_SQUAD | 天马骑士 6 | (11,1) | (12,2) | IRONLANCE, JAVELIN | 00, 00, 0x69, 0x00 |
| U11-2 | THEA_SQUAD | 天马骑士 6 | (15,1) | (14,2) | IRONLANCE, JAVELIN | 00, 00, 0x69, 0x00 |
| U12-1 | UNKNOWN_81 | 骑士 18 | (0,31) | (2,30) | STEELLANCE, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U12-2 | UNKNOWN_81 | 骑士 13 | (2,31) | (1,29) | STEELLANCE | 00, 00, 0x0A, 0x00 |
| U12-3 | UNKNOWN_81 | 骑士 13 | (2,29) | (1,31) | STEELLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U13-1 | UNKNOWN_81 | 骑士 13 | (1,31) | (3,29) | STEELLANCE, IRONSWORD | 00, 00, 0x0A, 0x00 |
| U13-2 | UNKNOWN_81 | 骑士 12 | (1,29) | (3,31) | STEELLANCE | 00, 00, 0x0A, 0x00 |
| U14-1 | UNKNOWN_81 | 圣骑士 5 | (0,31) | (2,30) | SILVERLANCE, HANDAXE | 00, 00, 0x0A, 0x00 |
| U14-2 | UNKNOWN_81 | 骑士 13 | (2,31) | (1,29) | STEELLANCE | 00, 00, 0x0A, 0x00 |
| U14-3 | UNKNOWN_81 | 骑士 13 | (2,29) | (1,31) | STEELLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U15-1 | UNKNOWN_81 | 骑士 13 | (1,31) | (3,29) | STEELLANCE, IRONSWORD | 00, 00, 0x0A, 0x00 |
| U15-2 | UNKNOWN_81 | 骑士 12 | (1,29) | (3,31) | STEELLANCE | 00, 00, 0x0A, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 红 | 移动 | GALLE 7 1 |
| T1 红 | 移动 | GALLE 13 -1 |
| T1 红 | 移动 | MELADY 12 -1 |
| T1 红 | 退场 | GALLE |
| T1 红 | 退场 | MELADY |
| T8 红 | 移动 | THEA 17 32 |
| T8 红 | 退场 | THEA |

</details>

<details>
<summary>地图变化 · 17 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (3,7) | 3×2 | (4,8) 访问、(4,7) 破坏 |
| 1 | (7,7) | 3×2 | (8,8) 访问、(8,7) 破坏 |
| 2 | (4,12) | 3×2 | (5,13) 访问、(5,12) 破坏 |
| 3 | (7,19) | 3×2 | (8,20) 访问、(8,19) 破坏 |
| 4 | (17,10) | 3×2 | (18,11) 访问、(18,10) 破坏 |
| 5 | (17,15) | 3×2 | (18,16) 访问、(18,15) 破坏 |
| 6 | (16,22) | 3×2 | (17,23) 访问、(17,22) 破坏 |
| 7 | (12,10) | 2×1 | — |
| 8 | (18,18) | 2×1 | — |
| 9 | (8,24) | 2×1 | — |
| 10 | (4,8) | 1×1 | (4,8) 访问 |
| 11 | (8,8) | 1×1 | (8,8) 访问 |
| 12 | (5,13) | 1×1 | (5,13) 访问 |
| 13 | (8,20) | 1×1 | (8,20) 访问 |
| 14 | (18,11) | 1×1 | (18,11) 访问 |
| 15 | (18,16) | 1×1 | (18,16) 访问 |
| 16 | (17,23) | 1×1 | (17,23) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch10b-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 456、FENCE_19 × 125、PEAK × 51、TILE_2E × 40、CLIFF × 22、FOREST × 11、WALL × 10、MOUNTAIN × 9、VILLAGE × 7、WALL_BREAKABLE × 3、GATE_0B × 1、ARMORY × 1。

**红方 26 人**　战士×9、弓手×7、萨满×5、佣兵×2、神官×2、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 3 | 战士×2、弓手×1 |
| 东北 | 10 | 神官×2、战士×2、弓手×2、萨满×2、将军×1、佣兵×1 |
| 西南 | 2 | 弓手×1、战士×1 |
| 东南 | 11 | 战士×4、弓手×3、萨满×3、佣兵×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_CHAPTER10B_11 / 部署出击队 | — |
| T1 红 | 红1 龙骑将×1 (6,0) / 红1 龙骑士×1 (6,1) / 移动 GALLE,7,1 / 移动 GALLE,13,-1 / 移动 MELADY,12,-1 / 退场 GALLE / 退场 MELADY | — |
| T1 绿 | 见关联事件文件 | — |
| T4 红 | 见关联事件文件 | — |
| T6 红 | 红2 山贼×2 (0,0) (0,1) / 红2 山贼×2 (1,1) (1,0) | — |
| T8 红 | 红3 弓手×2、狙击手×1 (21,30) (20,29) (22,29) / 红2 弓手×2 (20,31) (22,31) / 红1 天马骑士×1 (20,30) / 移动 THEA,17,32 / 退场 THEA | — |
| T9 红 | 红2 山贼×2 (1,1) (1,0) | — |
| T9 红 | 含分支 | — |
| T10 红 | 红3 天马骑士×3 (12,1) (11,0) (13,0) / 红2 天马骑士×2 (12,2) (14,2) | — |
| T10 红 | 含分支 · 红3 骑士×3 (2,30) (1,29) (1,31) / 红2 骑士×2 (3,29) (3,31) | — |
| T11 红 | 红2 山贼×2 (1,1) (1,0) | — |
| T13 红 | 红2 山贼×2 (1,1) (1,0) | — |
| 困难 T14 红 | 含分支 | — |
| 困难 T15 红 | 含分支 · 红3 骑士×2、圣骑士×1 (2,30) (1,29) (1,31) / 红2 骑士×2 (3,29) (3,31) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| Chapter10B_CheckTalkShannaThea | 见关联事件文件 | FLAG_CHAPTER10B_5 |
| Chapter10B_CheckShannaRecruitsThea | 转阵营 THEA,BLUE / 置位 FLAG_CHAPTER10B_10 / 转阵营 THEA_SQUAD,GREEN / AI THEA_SQUAD,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER10B_8 |
| Chapter10B_CheckTalkShannaTheaAfterKlein | 转阵营 THEA,GREEN / 转阵营 THEA_SQUAD,GREEN | FLAG_CHAPTER10B_10 |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| LILINA → GONZALEZ | 转阵营 GONZALEZ,BLUE | FLAG_CHAPTER10B_4 |
| ROY → KLEIN | 转阵营 KLEIN,BLUE / 转阵营 KLEIN_SQUAD,GREEN / AI KLEIN_SQUAD,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER10B_6 |
| CLARINE → KLEIN | 转阵营 KLEIN,BLUE / 转阵营 KLEIN_SQUAD,GREEN / AI KLEIN_SQUAD,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER10B_6 |
| KLEIN → THEA | 转阵营 THEA,BLUE / 置位 FLAG_CHAPTER10B_10 / 转阵营 THEA_SQUAD,GREEN / AI THEA_SQUAD,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER10B_8 |
| CLARINE → KLEIN | 见关联事件文件 | FLAG_CHAPTER10B_11 |
| KLEIN → CLARINE | 见关联事件文件 | FLAG_CHAPTER10B_11 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (18,11) 访问 | 获得 SLEEPSTAFF | FLAG_CHAPTER10B_12 |
| (18,10) 破坏 | — | FLAG_CHAPTER10B_12 |
| (18,16) 访问 | 获得 ORIONSBOLT | FLAG_CHAPTER10B_13 |
| (18,15) 破坏 | — | FLAG_CHAPTER10B_13 |
| (8,20) 访问 | 获得 BARRIERSTAFF | FLAG_CHAPTER10B_14 |
| (8,19) 破坏 | — | FLAG_CHAPTER10B_14 |
| (8,8) 访问 | 含分支 · 获得 DOORKEY / 获得 SWORDREAVER | FLAG_CHAPTER10B_15 |
| (8,7) 破坏 | — | FLAG_CHAPTER10B_15 |
| (4,8) 访问 | 含分支 · 获得 ELIXIR / 获得 SPEEDWING | FLAG_CHAPTER10B_16 |
| (4,7) 破坏 | — | FLAG_CHAPTER10B_16 |
| (5,13) 访问 | 获得 DRACOSHIELD | — |
| (5,12) 破坏 | — | — |
| (17,23) 访问 | 获得 SWORDREAVER | — |
| (17,22) 破坏 | — | — |
| (4,22) 武器店 | `ShopItems_Chapter10B_Armory` | — |
| (20,2) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter10_b.c](../../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c) · [eventfunctions.c](../../../../src/Common/event/eventfunctions.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch10b.c](../../../../gameinfo/chapterinfo/events/ch10b.c)

底图 `MapTsa_Ch10b`，地形 `MapAsset06_TsaConf`，变化表 `MapChange_Ch10b`。

</details>

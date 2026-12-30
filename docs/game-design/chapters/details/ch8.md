# 第 8 章 · 回折长廊与孤立友军

[章节总览](../README.md) · `CHAPTER_8` · 30×24

**目标**　制压 (6,17)

**去向**　莉莉娜为蓝军 → 8X，否则 9

**玩法重点**　让看起来很近的王座与真正急迫的救援目标错开。

![我方推进、敌军部署与关键登场点](../images/ch8-play.png)

[放大玩法图](../images/ch8-play.png) · [地形白模](../images/ch8-grid.png) · [无标记底图](../images/ch8-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 主队救援**　让能快速走完长廊的单位先开路，注意隔墙射手。莉莉娜在 (18,10) 独自避开火力。

**紫红线 · 盗贼取宝**　阿斯托尔靠近两组宝箱。T6 北面重甲小队接入后，派一人护送开锁者。

**保护莉莉娜**　打通牢房后给莉莉娜留安全位置，罗伊转向西南王座。避免追盗贼拖散队形。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset04_Img` · `MapAsset04_TsaConf` |
| 部署基数 | 蓝方 12 位，红方 29 人，绿方 0 人 |
| 开场另行调用 | 蓝 ASTOLFO (25,18)、蓝 LILINA (18,10)。按脚本分支取用。 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 东南 (26,19) 与西南 (6,17) 基本同高，中间墙体迫使主队北绕。
- 莉莉娜在 (18,10) 单独行动，安全格由隔墙射程决定。
- 西边两组箱子让盗贼在会合后仍有单独任务。

## 节奏与取舍

T6 北部重甲小队能提供屏障。T10 盗贼和 T16–19 后续敌人分别压缩开箱、折返的时间。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T6 | 我方 | (4,0) (4,1) (5,2) |
| B | T10 | 敌军 | (15,18) (20,18) |
| C | T16–17、T18–19 | 敌军 | (15,17) (20,17) (0,23) (0,18) |

## 我方出发位置

**出击位**　罗伊 (26,19) (26,17) (26,18) (27,18) (24,19) (28,19) (24,20) (25,20) (27,20) (28,20) (25,21) (27,21)

**开场另行加载**　ASTOLFO (25,18)、LILINA (18,10)。具体位置还会受演出、剧情条件和队伍状态影响。

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　对比先处理隔墙射手和直奔西面两种顺序，记录莉莉娜需要独自躲避几轮。
2. **设计取舍**　应保留多大的安全区，让玩家第一次见到牢房也能识别正确站位？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_0867BB5C | 12 |
| U02 | 初始表 | Unk_0867BC4C | 29 |
| U03 | T1 蓝 | Unk_0867BC2C | 1 |
| U04 | T1 蓝 | Unk_0867BF7C | 1 |
| U05 | T6 蓝 | Unk_0867BF9C | 3 |
| U06 | T10 红 | Unk_0867BE2C | 2 |
| U07 | T16–17 红 | Unk_0867BE5C | 4 |
| U08 | T18–19 红 | Unk_0867BEAC | 4 |
| U09 | 困难 T15–16 红 | Unk_0867BEFC | 3 |
| U10 | 困难 T17–18 红 | Unk_0867BF3C | 3 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 7 | (26,19) | (26,19) | RAPIER, IRONSWORD, DOORKEY | 0 |
| U01-2 | MARCUS | 圣骑士 4 | (28,19) | (26,17) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | LANCE | 骑士 8 | (24,19) | (26,18) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-4 | BORS | 重甲兵 5 | (26,17) | (27,18) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-5 | WOLT | 弓手 6 | (26,18) | (24,19) | IRONBOW, SILVERBOW, VULNERARY, STEELBOW | 0 |
| U01-6 | DIECK | 佣兵 10 | (27,18) | (28,19) | IRONBLADE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-7 | WARD | 战士 6 | (27,20) | (24,20) | IRONAXE, HAMMER, HANDAXE, STEELAXE | 0 |
| U01-8 | SHANNA | 天马骑士 7 | (28,20) | (25,20) | SLIMLANCE, JAVELIN, VULNERARY | 0 |
| U01-9 | ELEN | 修女 9 | (27,21) | (27,20) | HEALSTAFF, UNLOCKSTAFF, RESTORESTAFF, VULNERARY | 0 |
| U01-10 | CHAD | 盗贼 4 | (24,20) | (28,20) | IRONSWORD, LOCKPICK | 0 |
| U01-11 | LUGH | 魔法师 4 | (25,20) | (25,21) | FIRE, THUNDER, VULNERARY | 0 |
| U01-12 | MERLINUS | 输送队 1 | (27,21) | (27,21) | IRONSWORD, IRONLANCE, JAVELIN, FIRE | 0 |
| U03-1 | ASTOLFO | 盗贼 10 | (25,18) | (25,18) | IRONSWORD, LOCKPICK | 0 |
| U04-1 | LILINA | 魔法师 1 | (18,10) | (18,10) | 0 | 0 |
| U05-1 | GWENDOLYN | 重甲兵 1 | (1,0) | (4,0) | IRONLANCE, JAVELIN, VULNERARY | 0 |
| U05-2 | BARTHE | 重甲兵 9 | (0,1) | (4,1) | STEELLANCE | 0 |
| U05-3 | OGIER | 佣兵 3 | (2,2) | (5,2) | STEELSWORD, ARMORSLAYER, VULNERARY | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_51 | 将军 1 | (6,17) | (6,17) | STEELLANCE, JAVELIN | 03, 03, 0x01, 0x20 |
| U02-2 | UNKNOWN_77 | 士兵 12 | (26,9) | (26,9) | STEELLANCE | 00, 00, 0x01, 0x00 |
| U02-3 | UNKNOWN_77 | 士兵 12 | (28,9) | (28,9) | IRONLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-4 | UNKNOWN_77 | 弓手 8 | (27,7) | (27,7) | STEELBOW, VULNERARY | 00, 00, 0x29, 0x00 |
| U02-5 | UNKNOWN_77 | 重甲兵 7 | (18,5) | (18,5) | STEELLANCE | 00, 00, 0x01, 0x00 |
| U02-6 | UNKNOWN_77 | 士兵 11 | (20,2) | (20,2) | IRONLANCE, JAVELIN, DOORKEY | 00, 00, 0x01, 0x00 |
| U02-7 | UNKNOWN_77 | 士兵 12 | (20,3) | (20,3) | STEELLANCE | 00, 00, 0x01, 0x00 |
| U02-8 | UNKNOWN_77 | 魔法师 7 | (19,5) | (19,5) | FIRE, VULNERARY | 00, 00, 0x01, 0x00 |
| U02-9 | UNKNOWN_77 | 重甲兵 8 | (12,1) | (12,1) | HORSESLAYER, CHESTKEY, VULNERARY | 00, 00, 0x38, 0x00 |
| U02-10 | UNKNOWN_77 | 士兵 12 | (10,3) | (10,3) | STEELLANCE | 00, 00, 0x01, 0x00 |
| U02-11 | UNKNOWN_77 | 士兵 11 | (10,5) | (10,5) | IRONLANCE | 00, 00, 0x01, 0x00 |
| U02-12 | UNKNOWN_77 | 弓手 10 | (10,0) | (10,0) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-13 | UNKNOWN_77 | 士兵 11 | (3,11) | (3,11) | STEELLANCE | 00, 03, 0x01, 0x00 |
| U02-14 | UNKNOWN_77 | 士兵 11 | (5,12) | (5,12) | IRONLANCE | 00, 03, 0x01, 0x00 |
| U02-15 | UNKNOWN_77 | 弓手 10 | (13,14) | (13,14) | STEELBOW, VULNERARY | 00, 00, 0x29, 0x00 |
| U02-16 | UNKNOWN_77 | 士兵 11 | (11,14) | (11,14) | IRONLANCE | 00, 00, 0x01, 0x00 |
| U02-17 | UNKNOWN_77 | 弓手 10 | (3,12) | (3,12) | STEELBOW, VULNERARY | 00, 03, 0x29, 0x00 |
| U02-18 | UNKNOWN_77 | 士兵 11 | (4,8) | (4,8) | IRONLANCE | 00, 00, 0x01, 0x00 |
| U02-19 | UNKNOWN_77 | 弓手 10 | (4,5) | (4,5) | STEELBOW, VULNERARY | 00, 00, 0x29, 0x00 |
| U02-20 | UNKNOWN_77 | 魔法师 8 | (1,7) | (1,7) | ELFIRE, DOORKEY | 00, 06, 0x01, 0x00 |
| U02-21 | UNKNOWN_77 | 魔法师 7 | (7,8) | (7,8) | FIRE | 00, 06, 0x01, 0x00 |
| U02-22 | UNKNOWN_77 | 重甲兵 8 | (4,14) | (4,14) | STEELLANCE | 00, 06, 0x01, 0x00 |
| U02-23 | UNKNOWN_77 | 魔法师 8 | (6,14) | (6,14) | THUNDER | 00, 06, 0x01, 0x00 |
| U02-24 | UNKNOWN_77 | 重甲兵 8 | (5,11) | (5,11) | STEELLANCE | 00, 03, 0x01, 0x00 |
| U02-25 | UNKNOWN_77 | 弓手 9 | (20,11) | (20,11) | IRONBOW | 00, 0F, 0x51, 0x00 |
| U02-26 | UNKNOWN_77 | 重甲兵 8 | (17,22) | (17,22) | KILLERLANCE, CHESTKEY | 00, 03, 0x09, 0x00 |
| U02-27 | UNKNOWN_77 | 重甲兵 8 | (6,19) | (6,19) | STEELLANCE, JAVELIN | 03, 03, 0x02, 0x00 |
| U02-28 | UNKNOWN_77 | 魔法师 7 | (8,18) | (8,18) | AIRCALIBUR | 00, 03, 0x09, 0x00 |
| U02-29 | UNKNOWN_77 | 魔法师 7 | (4,18) | (4,18) | ELFIRE, VULNERARY | 00, 03, 0x09, 0x00 |
| U06-1 | UNKNOWN_79 | 盗贼 6 | (15,17) | (15,18) | IRONSWORD, LOCKPICK | 06, 05, 0x11, 0x00 |
| U06-2 | CATH | 盗贼 5 | (20,17) | (20,18) | IRONSWORD, LOCKPICK, VULNERARY | 06, 05, 0x13, 0x00 |
| U07-1 | UNKNOWN_77 | 弓手 8 | (15,17) | (15,17) | STEELBOW | 00, 00, 0x51, 0x00 |
| U07-2 | UNKNOWN_77 | 佣兵 9 | (20,17) | (20,17) | IRONSWORD | 00, 00, 0x09, 0x00 |
| U07-3 | UNKNOWN_77 | 士兵 11 | (0,23) | (0,23) | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| U07-4 | UNKNOWN_77 | 士兵 10 | (0,18) | (0,18) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U08-1 | UNKNOWN_77 | 弓手 8 | (15,17) | (15,17) | STEELBOW | 00, 00, 0x51, 0x00 |
| U08-2 | UNKNOWN_77 | 佣兵 9 | (20,17) | (20,17) | IRONSWORD | 00, 00, 0x09, 0x00 |
| U08-3 | UNKNOWN_77 | 重甲兵 11 | (0,23) | (0,23) | STEELLANCE, JAVELIN, VULNERARY | 00, 00, 0x09, 0x00 |
| U08-4 | UNKNOWN_77 | 士兵 10 | (0,18) | (0,18) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U09-1 | UNKNOWN_77 | 弓手 8 | (0,0) | (1,1) | STEELBOW | 00, 00, 0x51, 0x00 |
| U09-2 | UNKNOWN_77 | 佣兵 10 | (0,1) | (1,2) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U09-3 | UNKNOWN_77 | 士兵 11 | (0,1) | (0,2) | IRONLANCE | 00, 00, 0x09, 0x00 |
| U10-1 | UNKNOWN_77 | 弓手 8 | (0,0) | (1,1) | STEELBOW | 00, 00, 0x51, 0x00 |
| U10-2 | UNKNOWN_77 | 佣兵 10 | (0,1) | (1,2) | ARMORSLAYER | 00, 00, 0x09, 0x00 |
| U10-3 | UNKNOWN_77 | 士兵 11 | (0,1) | (0,2) | IRONLANCE | 00, 00, 0x09, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 按格移动 | (6,19) → (6,18) |
| T1 蓝 | 按格移动 | (6,18) → (6,19) |

</details>

<details>
<summary>地图变化 · 14 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (0,9) | 1×1 | (0,9) 宝箱 |
| 1 | (1,10) | 1×1 | (1,10) 宝箱 |
| 2 | (0,11) | 1×1 | (0,11) 宝箱 |
| 3 | (1,12) | 1×1 | (1,12) 宝箱 |
| 4 | (8,9) | 1×1 | (8,9) 宝箱 |
| 5 | (9,10) | 1×1 | (9,10) 宝箱 |
| 6 | (10,9) | 1×1 | (10,9) 宝箱 |
| 7 | (11,10) | 1×1 | (11,10) 宝箱 |
| 8 | (0,15) | 3×2 | (1,15) 门 |
| 9 | (6,0) | 2×2 | — |
| 10 | (6,7) | 2×4 | (6,9) 门 |
| 11 | (13,8) | 2×4 | (13,10) 门 |
| 12 | (18,12) | 1×1 | (18,12) 门 |
| 13 | (19,10) | 2×2 | — |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch8-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　FLOOR_17 × 464、WALL × 202、STAIRS × 32、CHEST × 8、PILLAR × 7、DOOR × 4、WALL_BREAKABLE × 2、THRONE × 1。

**红方 29 人**　士兵×10、弓手×6、重甲兵×6、魔法师×6、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 10 | 士兵×4、重甲兵×2、弓手×2、魔法师×2 |
| 东北 | 8 | 士兵×4、弓手×2、重甲兵×1、魔法师×1 |
| 西南 | 10 | 魔法师×3、士兵×2、弓手×2、重甲兵×2、将军×1 |
| 东南 | 1 | 重甲兵×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 调用 Chapter8_WeakenNorthWestWall / 部署出击队 / 蓝1 ASTOLFO (25,18) / 蓝1 LILINA (18,10) | — |
| T1 红 | 见关联事件文件 | — |
| T6 蓝 | 蓝3 GWENDOLYN、BARTHE、OGIER (4,0) (4,1) (5,2) | — |
| T10 红 | 含分支 · 红2 盗贼×2 (15,18) (20,18) | — |
| 困难 T15–16 红 | 红3 弓手×1、佣兵×1、士兵×1 (1,1) (1,2) (0,2) | — |
| T16–17 红 | 红4 士兵×2、弓手×1、佣兵×1 (15,17) (20,17) (0,23) (0,18) | — |
| 困难 T17–18 红 | 红3 弓手×1、佣兵×1、士兵×1 (1,1) (1,2) (0,2) | — |
| T18–19 红 | 红4 弓手×1、佣兵×1、重甲兵×1、士兵×1 (15,17) (20,17) (0,23) (0,18) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |
| 已置位 FLAG_CHAPTER8_14 | AI UNKNOWN_78,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER8_15 |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| LILINA → ROY | 获得 THUNDER | FLAG_CHAPTER8_5 |
| BORS → GWENDOLYN | 见关联事件文件 | FLAG_CHAPTER8_6 |
| GWENDOLYN → BORS | 见关联事件文件 | FLAG_CHAPTER8_6 |
| LILINA → BORS | 见关联事件文件 | FLAG_CHAPTER8_7 |
| LILINA → BARTHE | 见关联事件文件 | FLAG_CHAPTER8_8 |
| ROY → CATH | 含分支 · AI CATH,AI_A_06,AI_B_0C,0 / 置位 FLAG_103 / 置位 FLAG_104 / 转阵营 CATH,BLUE / 置位 FLAG_105 | FLAG_CHAPTER8_9 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (0,9) 宝箱 | ELYSIANWHIP | — |
| (1,10) 宝箱 | SILVERAXE | — |
| (0,11) 宝箱 | SECRETBOOK | — |
| (1,12) 宝箱 | GUIDINGRING | — |
| (8,9) 宝箱 | LIGHTBRAND | — |
| (9,10) 宝箱 | KILLERBOW | — |
| (10,9) 宝箱 | ELFIRE | — |
| (11,10) 宝箱 | KNIGHTCREST | — |
| (1,15) 门 | — | — |
| (6,9) 门 | — | — |
| (13,10) 门 | — | — |
| (18,12) 门 | — | — |
| (6,17) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter8.c](../../../../gameinfo/chapterinfo/event_scripts/chapter8.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch8.c](../../../../gameinfo/chapterinfo/events/ch8.c)

底图 `MapTsa_Ch8`，地形 `MapAsset04_TsaConf`，变化表 `MapChange_Ch8`。

</details>

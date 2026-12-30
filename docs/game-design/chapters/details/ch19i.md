# 第 19I 章 · 低视距下的空袭

[章节总览](../README.md) · `CHAPTER_19_I` · 32×22 · 初始视距 3

**目标**　制压 (28,3)

**去向**　20I

**玩法重点**　让雾中的侦察距离决定全队能拉开多长。

![我方推进、敌军部署与关键登场点](../images/ch19i-play.png)

[放大玩法图](../images/ch19i-play.png) · [地形白模](../images/ch19i-grid.png) · [无标记底图](../images/ch19i-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 探明近村**　先照亮 (10,14) 附近，借村口集结。让能反击的单位站在最前，别把弓手暴露给骑兵。

**紫红线 · 沿南侧接应**　机动队向东侧村庄靠拢，控制和主力的间隔。看不到下一段路就先停下。

**北折攻城**　T11 后保护两队之间的空隙，清掉绕后的天马再从东边北上。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 暴风雪，初始视距 3 |
| 图集与配置 | `MapAsset09_Img` · `MapAsset09_TsaConf` |
| 部署基数 | 蓝方 13 位，红方 37 人，绿方 0 人 |
| 开场另行调用 | 蓝 NIIME (1,20)。按脚本分支取用。 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西南 (2,19) 能先集中探路。
- 两村 (10,14)、(29,14) 同高却相隔十九列。
- 东北 (28,3) 要求东队从横向移动改为北进。

## 节奏与取舍

T11–15 与 T16–20 两段敌军相接。先行者北转后，仍在两村之间的单位会失去前卫掩护。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T11–15 | 敌军 | (13,21) (17,21) |
| B | T16–20 | 敌军 | (1,1) (16,21) (18,1) |

## 我方出发位置

**出击位**　罗伊 (2,19) (1,21) (3,20) (1,18) (0,20) (2,17) (1,16) (0,17) (3,19) (2,21) (3,18) (4,19) (0,19)

**开场另行加载**　NIIME (1,20)。具体位置还会受演出、剧情条件和队伍状态影响。

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　对比探明东村再北上和先派飞兵北探，记录后队首次被视野外敌人攻击的位置。
2. **设计取舍**　西村与东村之间是否需要能让慢速单位等候的防御点？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_0867FA58 | 13 |
| U02 | 初始表 | Unk_0867FB58 | 37 |
| U03 | T1 蓝 | Unk_0867FB38 | 1 |
| U04 | T11–15 红 | Unk_0867FDB8 | 2 |
| U05 | T16–20 红 | Unk_0867FDE8 | 3 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 20 | (2,19) | (2,19) | RAPIER, IRONSWORD, DOORKEY, SILVERSWORD | 0 |
| U01-2 | MARCUS | 圣骑士 15 | (1,21) | (1,21) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | LANCE | 骑士 20 | (3,20) | (3,20) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-4 | BORS | 重甲兵 17 | (1,18) | (1,18) | IRONLANCE, JAVELIN, SILVERLANCE, CHESTKEY | 0 |
| U01-5 | SHANNA | 天马骑士 18 | (0,20) | (0,20) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-6 | ECHIDNA | 勇者 7 | (2,17) | (2,17) | BRAVEAXE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-7 | BARTRE | 勇士 4 | (1,16) | (1,16) | KILLERAXE, IRONAXE, HANDAXE, HALBERD | 0 |
| U01-8 | FIR | 剑士 18 | (0,17) | (0,17) | WODAO, IRONSWORD, HEROCREST, STEELSWORD | 0 |
| U01-9 | LUGH | 魔法师 20 | (3,19) | (3,19) | FIRE, AIRCALIBUR, ELFIRE, THUNDER | 0 |
| U01-10 | SIN | 游牧民 20 | (2,21) | (2,21) | IRONBOW, LONGBOW, BRAVEBOW, STEELBOW | 0 |
| U01-11 | CHAD | 盗贼 20 | (3,18) | (3,18) | KILLINGEDGE, LOCKPICK | 0 |
| U01-12 | RAIGH | 萨满 18 | (4,19) | (4,19) | NOSFERATU, FLUX, ECLIPSE, VULNERARY | 0 |
| U01-13 | MERLINUS | 输送队 1 | (0,19) | (0,19) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |
| U03-1 | NIIME | 德鲁伊 18 | (1,20) | (1,20) | FLUX, ECLIPSE, PHYSICSTAFF, HEALSTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_60 | 隼骑士 9 | (28,3) | (28,3) | SPEAR | 03, 03, 0x02, 0x20 |
| U02-2 | UNKNOWN_99 | 隼骑士 7 | (17,5) | (17,5) | SILVERLANCE, ELIXIR | 00, 06, 0x02, 0x00 |
| U02-3 | UNKNOWN_99 | 天马骑士 18 | (16,6) | (16,6) | STEELLANCE | 00, 06, 0x02, 0x00 |
| U02-4 | UNKNOWN_99 | 天马骑士 18 | (17,6) | (17,6) | STEELLANCE, JAVELIN | 00, 06, 0x02, 0x00 |
| U02-5 | UNKNOWN_99 | 天马骑士 18 | (18,6) | (18,6) | STEELLANCE, VULNERARY | 00, 06, 0x02, 0x00 |
| U02-6 | UNKNOWN_99 | 天马骑士 18 | (19,6) | (19,6) | STEELLANCE | 00, 09, 0x1A, 0x00 |
| U02-7 | UNKNOWN_99 | 隼骑士 6 | (4,5) | (4,5) | SILVERLANCE, ELIXIR | 00, 06, 0x02, 0x00 |
| U02-8 | UNKNOWN_99 | 天马骑士 18 | (2,6) | (2,6) | STEELLANCE, JAVELIN | 00, 09, 0x1A, 0x00 |
| U02-9 | UNKNOWN_99 | 天马骑士 18 | (3,6) | (3,6) | STEELLANCE, JAVELIN | 00, 06, 0x02, 0x00 |
| U02-10 | UNKNOWN_99 | 天马骑士 18 | (4,6) | (4,6) | STEELLANCE, VULNERARY | 00, 03, 0x02, 0x00 |
| U02-11 | UNKNOWN_99 | 天马骑士 18 | (5,6) | (5,6) | STEELLANCE | 00, 03, 0x02, 0x00 |
| U02-12 | UNKNOWN_99 | 隼骑士 8 | (25,18) | (25,18) | SILVERLANCE, ELIXIR | 00, 03, 0x02, 0x00 |
| U02-13 | UNKNOWN_99 | 天马骑士 18 | (24,17) | (24,17) | STEELLANCE | 00, 03, 0x02, 0x00 |
| U02-14 | UNKNOWN_99 | 天马骑士 18 | (24,18) | (24,18) | STEELLANCE, JAVELIN | 00, 03, 0x02, 0x00 |
| U02-15 | UNKNOWN_99 | 天马骑士 16 | (24,19) | (24,19) | STEELLANCE, VULNERARY | 00, 03, 0x02, 0x00 |
| U02-16 | UNKNOWN_99 | 天马骑士 16 | (24,20) | (24,20) | STEELLANCE | 00, 09, 0x1A, 0x00 |
| U02-17 | UNKNOWN_9A | 重甲兵 18 | (27,4) | (27,4) | AXEREAVER, JAVELIN | 00, 03, 0x02, 0x00 |
| U02-18 | UNKNOWN_9A | 重甲兵 18 | (29,4) | (29,4) | STEELLANCE, JAVELIN | 00, 03, 0x02, 0x00 |
| U02-19 | UNKNOWN_9A | 圣骑士 8 | (19,16) | (19,16) | SILVERLANCE, KNIGHTCREST | 00, 00, 0x0A, 0x00 |
| U02-20 | UNKNOWN_9A | 骑士 19 | (18,15) | (18,15) | STEELSWORD, JAVELIN | 00, 00, 0x0A, 0x00 |
| U02-21 | UNKNOWN_9A | 骑士 18 | (19,15) | (19,15) | STEELSWORD, JAVELIN | 00, 09, 0x1A, 0x00 |
| U02-22 | UNKNOWN_9A | 骑士 18 | (18,17) | (18,17) | STEELSWORD, VULNERARY | 00, 00, 0x0A, 0x00 |
| U02-23 | UNKNOWN_9A | 骑士 18 | (19,17) | (19,17) | STEELSWORD | 00, 09, 0x18, 0x00 |
| U02-24 | UNKNOWN_9A | 神官骑士 19 | (20,16) | (20,16) | MENDSTAFF, VULNERARY | 00, 00, 0x08, 0x00 |
| U02-25 | UNKNOWN_9A | 圣骑士 7 | (26,9) | (26,9) | SILVERLANCE, ELIXIR | 00, 06, 0x01, 0x00 |
| U02-26 | UNKNOWN_9A | 骑士 19 | (25,8) | (25,8) | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| U02-27 | UNKNOWN_9A | 骑士 18 | (25,10) | (25,10) | STEELSWORD, JAVELIN | 00, 06, 0x01, 0x00 |
| U02-28 | UNKNOWN_9A | 骑士 18 | (27,8) | (27,8) | STEELLANCE, VULNERARY | 00, 06, 0x01, 0x00 |
| U02-29 | UNKNOWN_9A | 骑士 18 | (27,10) | (27,10) | STEELSWORD | 00, 06, 0x01, 0x00 |
| U02-30 | UNKNOWN_9A | 神官骑士 19 | (26,7) | (26,7) | MENDSTAFF, VULNERARY | 00, 06 |
| U02-31 | UNKNOWN_9A | 弓手 18 | (4,2) | (4,2) | IRONBOW, VULNERARY | 00, 03, 0x28, 0x00 |
| U02-32 | UNKNOWN_9A | 弓手 18 | (13,19) | (13,19) | IRONBOW, VULNERARY | 00, 00, 0x28, 0x00 |
| U02-33 | UNKNOWN_9A | 弓手 18 | (22,13) | (22,13) | IRONBOW, VULNERARY | 00, 03, 0x28, 0x00 |
| U02-34 | UNKNOWN_9A | 弓手 18 | (23,4) | (23,4) | IRONBOW, VULNERARY | 00, 03, 0x28, 0x00 |
| U02-35 | UNKNOWN_9A | 弓手 18 | (29,17) | (29,17) | IRONBOW, VULNERARY | 00, 03, 0x28, 0x00 |
| U02-36 | UNKNOWN_9A | 德鲁伊 6 | (22,15) | (22,15) | PHYSICSTAFF, SILENCESTAFF | 0E, 03, 0x10, 0x20 |
| U02-37 | UNKNOWN_9A | 德鲁伊 6 | (11,9) | (11,9) | PHYSICSTAFF, SLEEPSTAFF | 0E, 03, 0x10, 0x20 |
| U04-1 | UNKNOWN_9B | 山贼 18 | (13,21) | (13,21) | STEELAXE | 00, 04, 0x02, 0x00 |
| U04-2 | UNKNOWN_9B | 山贼 18 | (17,21) | (17,21) | STEELAXE | 00, 04, 0x0A, 0x00 |
| U05-1 | UNKNOWN_99 | 天马骑士 18 | (1,0) | (1,1) | STEELLANCE, JAVELIN | 00, 09, 0x0A, 0x00 |
| U05-2 | UNKNOWN_99 | 天马骑士 18 | (16,20) | (16,21) | STEELLANCE, VULNERARY | 00, 09, 0x0A, 0x00 |
| U05-3 | UNKNOWN_99 | 天马骑士 18 | (18,0) | (18,1) | STEELLANCE | 00, 09, 0x0A, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 移动 | NIIME 2 20 |

</details>

<details>
<summary>地图变化 · 4 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (9,12) | 3×3 | (10,14) 访问、(10,13) 破坏 |
| 1 | (28,12) | 3×3 | (29,14) 访问、(29,13) 破坏 |
| 2 | (10,14) | 1×1 | (10,14) 访问 |
| 3 | (29,14) | 1×1 | (29,14) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch19i-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PEAK × 366、PLAINS × 239、FOREST × 32、TILE_2E × 16、CLIFF × 15、MOUNTAIN × 11、TILE_2C × 8、FORT × 4、HOUSE × 4、BALLISTA × 3、LONGBALLISTA × 2、VILLAGE × 2、GATE_0B × 1、VENDOR × 1。

**红方 37 人**　天马骑士×12、骑士×8、弓手×5、隼骑士×4、重甲兵×2、圣骑士×2、神官骑士×2、德鲁伊×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 7 | 天马骑士×4、隼骑士×1、弓手×1、德鲁伊×1 |
| 东北 | 15 | 天马骑士×4、骑士×4、隼骑士×2、重甲兵×2、圣骑士×1、神官骑士×1、弓手×1 |
| 西南 | 1 | 弓手×1 |
| 东南 | 14 | 天马骑士×4、骑士×4、弓手×2、隼骑士×1、圣骑士×1、神官骑士×1、德鲁伊×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 部署出击队 / 蓝1 NIIME (1,20) / 移动 NIIME,2,20 | — |
| T11–15 红 | 红2 山贼×2 (13,21) (17,21) | — |
| T13 红 | 含分支 | — |
| T16–20 红 | 含分支 · 红3 天马骑士×3 (1,1) (16,21) (18,1) | — |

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
| (10,14) 访问 | 获得 AIRCALIBUR | — |
| (10,13) 破坏 | — | — |
| (29,14) 访问 | 获得 ENERGYRING | — |
| (29,13) 破坏 | — | — |
| (4,18) 道具店 | `ShopItems_Unk_0866A956` | — |
| (1,19) 访问 | 见关联事件文件 | — |
| (3,17) 访问 | 见关联事件文件 | — |
| (1,14) 访问 | 见关联事件文件 | — |
| (3,11) 访问 | 见关联事件文件 | — |
| (28,3) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter19a.c](../../../../gameinfo/chapterinfo/event_scripts/chapter19a.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch19a.c](../../../../gameinfo/chapterinfo/events/ch19a.c)

底图 `MapTsa_Ch19c`，地形 `MapAsset09_TsaConf`，变化表 `MapChange_Ch19c`。

</details>

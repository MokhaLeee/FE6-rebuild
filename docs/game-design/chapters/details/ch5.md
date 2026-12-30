# 第 5 章 · 山道与捷径

[章节总览](../README.md) · `CHAPTER_5` · 20×22

**目标**　制压 (2,14)

**去向**　6

**玩法重点**　让玩家自己决定什么时候缩短敌我距离。

![我方推进、敌军部署与关键登场点](../images/ch5-play.png)

[放大玩法图](../images/ch5-play.png) · [地形白模](../images/ch5-grid.png) · [无标记底图](../images/ch5-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 近路开门**　先让能扛斧兵的前排靠近栅栏，其余人落后一格。触发开门后再穿过去。

**紫红线 · 北路绕山**　带快马北上访村和补给，绕山接近西侧。选择这条路时，暂缓触发近路。

**抢占山口**　先把靠近城门的佣兵引出来。T12 后方堡垒开始出兵，别留下孤立的治疗者。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset01_Img1` · `MapAsset01_TsaConf` |
| 部署基数 | 蓝方 16 位，红方 23 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 东侧 (14,14) 能先摆阵再靠近入口。
- 栅栏 (7,16) 至 (7,17) 同时控制通路和新敌人。
- 北村 (10,2) 与店铺给绕行者补偿，西门 (2,14) 则奖励快攻。

## 节奏与取舍

开门的那次行动决定第一轮近战规模。慢走北路还会遇到 T12–15 的后堡山贼，时间本身也有成本。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T12–15 | 敌军 | (0,4) (0,17) |
| B | 开近路 | 敌军 | (5,16) (5,17) (4,17) (4,16) |

## 我方出发位置

**出击位**　罗伊 (14,14) (14,16) (13,13) (13,15) (12,14) (15,16) (16,11) (15,12) (17,12) (16,15) (14,15) (15,14) (17,14) (14,13) (16,13) (18,15)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　只改变开门前可并排站立的格数，比较开门后一轮能打到治疗者的敌人数。
2. **设计取舍**　近路是否需要让玩家在触发前看清门后威胁？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Chapter5_Blue | 16 |
| U02 | 初始表 | Chapter5_Red | 23 |
| U03 | T12–15 红、困难 T16–18 红 | Chapter5_BackFortBrigands | 2 |
| U04 | T1 绿 | Chapter5_SaulDorothy | 2 |
| U05 | 困难 T15–20 红 | Chapter5_FrontFortBrigands | 2 |
| U06 | (7,16) 至 (7,17) | Chapter5_OpenBarrierReinforcements | 4 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 4 | (14,14) | (14,14) | RAPIER, IRONSWORD, DOORKEY | 0 |
| U01-2 | MARCUS | 圣骑士 2 | (14,16) | (14,16) | SILVERLANCE, IRONSWORD, IRONLANCE | 0 |
| U01-3 | ALEN | 骑士 4 | (13,13) | (13,13) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-4 | LANCE | 骑士 4 | (13,15) | (13,15) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-5 | BORS | 重甲兵 3 | (12,14) | (12,14) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-6 | WOLT | 弓手 3 | (15,16) | (15,16) | IRONBOW, VULNERARY, VULNERARY | 0 |
| U01-7 | DIECK | 佣兵 6 | (16,11) | (16,11) | IRONBLADE, IRONSWORD, ARMORSLAYER | 0 |
| U01-8 | WARD | 战士 4 | (15,12) | (15,12) | IRONAXE, HAMMER, HANDAXE | 0 |
| U01-9 | LOT | 战士 4 | (17,12) | (17,12) | STEELAXE, HANDAXE, IRONAXE | 0 |
| U01-10 | SHANNA | 天马骑士 3 | (16,15) | (16,15) | SLIMLANCE, JAVELIN, VULNERARY | 0 |
| U01-11 | ELEN | 修女 5 | (14,15) | (14,15) | HEALSTAFF, VULNERARY | 0 |
| U01-12 | CHAD | 盗贼 2 | (15,14) | (15,14) | IRONSWORD, LOCKPICK | 0 |
| U01-13 | LUGH | 魔法师 2 | (17,14) | (17,14) | FIRE, VULNERARY | 0 |
| U01-14 | CLARINE | 神官骑士 2 | (14,13) | (14,13) | HEALSTAFF, VULNERARY | 0 |
| U01-15 | RUTGER | 剑士 4 | (16,13) | (16,13) | KILLINGEDGE, IRONSWORD, VULNERARY | 0 |
| U01-16 | MERLINUS | 输送队 1 | (18,15) | (18,15) | 0 | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_4E | 山贼 11 | (2,14) | (2,14) | KILLERAXE, HANDAXE | 03, 03, 0x00, 0x20 |
| U02-2 | CHAPTER5_BANDIT | 战士 4 | (14,7) | (14,7) | IRONAXE | 00, 00, 0x0C, 0x00 |
| U02-3 | CHAPTER5_BANDIT | 战士 4 | (14,5) | (14,5) | HANDAXE | 00, 03, 0x04, 0x00 |
| U02-4 | CHAPTER5_BANDIT | 战士 5 | (11,5) | (11,5) | STEELAXE | 00, 00, 0x0C, 0x00 |
| U02-5 | CHAPTER5_BANDIT | 战士 5 | (9,3) | (9,3) | IRONAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| U02-6 | CHAPTER5_BANDIT | 战士 5 | (7,4) | (7,4) | STEELAXE | 00, 00, 0x0C, 0x00 |
| U02-7 | CHAPTER5_BANDIT | 战士 5 | (5,6) | (5,6) | IRONAXE, HANDAXE | 00, 03, 0x04, 0x00 |
| U02-8 | CHAPTER5_BANDIT | 战士 5 | (4,4) | (4,4) | STEELAXE | 00, 00, 0x0C, 0x00 |
| U02-9 | CHAPTER5_BANDIT | 战士 5 | (3,5) | (3,5) | IRONAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| U02-10 | CHAPTER5_BANDIT | 佣兵 3 | (1,8) | (1,8) | IRONSWORD | 00, 06, 0x02, 0x00 |
| U02-11 | CHAPTER5_BANDIT | 佣兵 3 | (3,9) | (3,9) | IRONSWORD | 00, 06, 0x02, 0x00 |
| U02-12 | CHAPTER5_BANDIT | 山贼 6 | (1,15) | (1,15) | HANDAXE | 00, 03, 0x04, 0x00 |
| U02-13 | CHAPTER5_BANDIT | 山贼 6 | (2,17) | (2,17) | HANDAXE | 00, 00, 0x0C, 0x00 |
| U02-14 | CHAPTER5_BANDIT | 山贼 6 | (2,16) | (2,16) | HANDAXE | 00, 00, 0x0C, 0x00 |
| U02-15 | CHAPTER5_BANDIT | 山贼 6 | (3,15) | (3,15) | HANDAXE | 00, 03, 0x04, 0x00 |
| U02-16 | CHAPTER5_BANDIT | 佣兵 2 | (12,2) | (12,2) | IRONSWORD | 00, 00, 0x0A, 0x00 |
| U02-17 | CHAPTER5_BANDIT | 佣兵 4 | (9,6) | (7,6) | STEELSWORD | 03, 03, 0x02, 0x00 |
| U02-18 | CHAPTER5_BANDIT | 佣兵 4 | (2,10) | (2,10) | STEELSWORD | 00, 06, 0x02, 0x00 |
| U02-19 | CHAPTER5_BANDIT | 佣兵 5 | (3,18) | (3,18) | STEELBLADE | 00, 06, 0x0A, 0x00 |
| U02-20 | CHAPTER5_BANDIT | 游牧民 3 | (4,11) | (4,11) | IRONBOW | 00, 03, 0x2A, 0x00 |
| U02-21 | CHAPTER5_BANDIT | 游牧民 4 | (4,13) | (4,13) | STEELBOW | 00, 00, 0x2A, 0x00 |
| U02-22 | CHAPTER5_BANDIT | 游牧民 3 | (1,11) | (1,11) | IRONBOW | 00, 00, 0x2A, 0x00 |
| U02-23 | CHAPTER5_BANDIT | 魔法师 5 | (1,18) | (1,18) | FIRE | 00, 06, 0x0A, 0x00 |
| U03-1 | CHAPTER5_BANDIT | 山贼 5 | (0,4) | (0,4) | IRONAXE, HANDAXE | 00, 04, 0x21, 0x00 |
| U03-2 | CHAPTER5_BANDIT | 山贼 6 | (0,17) | (0,17) | STEELAXE | 00, 04, 0x21, 0x00 |
| U05-1 | CHAPTER5_BANDIT | 山贼 5 | (18,7) | (18,7) | IRONAXE, HANDAXE | 00, 04, 0x21, 0x00 |
| U05-2 | CHAPTER5_BANDIT | 山贼 6 | (17,8) | (17,8) | STEELAXE | 00, 04, 0x21, 0x00 |
| U06-1 | CHAPTER5_BANDIT | 佣兵 4 | (2,15) | (5,16) | STEELSWORD | 00, 00, 0x02, 0x00 |
| U06-2 | CHAPTER5_BANDIT | 佣兵 4 | (2,15) | (5,17) | STEELSWORD | 00, 00, 0x02, 0x00 |
| U06-3 | CHAPTER5_BANDIT | 游牧民 3 | (2,15) | (4,17) | IRONBOW | 00, 00, 0x2A, 0x00 |
| U06-4 | CHAPTER5_BANDIT | 游牧民 4 | (2,15) | (4,16) | STEELBOW | 00, 00, 0x2A, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U04-1 | SAUL | 神官 5 | (10,3) | (10,4) | 0 | 00, 00, 0x02, 0x00 |
| U04-2 | DOROTHY | 弓手 6 | (10,2) | (10,3) | 0 | 00, 00, 0x02, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 绿 | 移动 | SAUL 20 5 |
| T1 绿 | 移动 | DOROTHY 20 6 |
| T1 绿 | 退场 | SAUL |
| T1 绿 | 退场 | DOROTHY |

</details>

<details>
<summary>地图变化 · 3 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (9,0) | 3×3 | (10,2) 访问、(10,1) 破坏 |
| 1 | (6,16) | 1×2 | — |
| 2 | (10,2) | 1×1 | (10,2) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch5-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 194、PEAK × 159、FOREST × 44、MOUNTAIN × 15、TILE_2E × 8、TILE_2C × 8、FORT × 4、HOUSE × 3、WALL × 2、VENDOR × 1、VILLAGE × 1、GATE_0B × 1。

**红方 23 人**　战士×8、佣兵×6、山贼×5、游牧民×3、魔法师×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 9 | 战士×5、佣兵×4 |
| 东北 | 4 | 战士×3、佣兵×1 |
| 西南 | 10 | 山贼×5、游牧民×3、佣兵×1、魔法师×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 部署出击队 | — |
| T1 绿 | 绿2 SAUL、DOROTHY (10,4) (10,3) / 移动 SAUL,20,5 / 移动 DOROTHY,20,6 / 退场 SAUL / 退场 DOROTHY | FLAG_CHAPTER5_4 |
| T12–15 红 | 红2 山贼×2 (0,4) (0,17) | — |
| 困难 T15–20 红 | 红2 山贼×2 (18,7) (17,8) | — |
| 困难 T15–20 红 | 红2 山贼×2 (18,7) (17,8) | — |
| 困难 T16–18 红 | 红2 山贼×2 (0,4) (0,17) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |
| (7,16) 至 (7,17) | 含分支 · 检查 IsBluePhase / 改格 6,16 / 检查 IsHard / 红4 佣兵×2、游牧民×2 (5,16) (5,17) (4,17) (4,16) | FLAG_CHAPTER5_BARRIER |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (7,2) 道具店 | `ShopItems_Chapter5_Vendor` | — |
| (10,2) 访问 | 获得 GANTSLANCE | FLAG_CHAPTER5_VILLAGE |
| (10,1) 破坏 | — | FLAG_CHAPTER5_VILLAGE |
| (11,20) 访问 | 见关联事件文件 | — |
| (12,20) 访问 | 见关联事件文件 | — |
| (8,19) 访问 | 见关联事件文件 | — |
| (2,14) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter5.c](../../../../gameinfo/chapterinfo/event_scripts/chapter5.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch5.c](../../../../gameinfo/chapterinfo/events/ch5.c)

底图 `MapTsa_Ch5`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch5`。

</details>

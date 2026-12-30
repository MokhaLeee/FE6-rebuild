# 试炼 C · 据点防守

[章节总览](../README.md) · `CHAPTER_TRIAL_C` · 32×32

**目标**　守住 (10,14) 至 T21

**去向**　独立试炼

**玩法重点**　要求玩家区分保护某一格和维持总体兵力。

![我方推进、敌军部署与关键登场点](../images/trial-c-play.png)

[放大玩法图](../images/trial-c-play.png) · [地形白模](../images/trial-c-grid.png) · [无标记底图](../images/trial-c-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 据点留守**　固定一人守在 (10,14)，东侧派能反击的单位向外拦截。每轮都看飞兵能否绕过防线。

**紫红线 · 南侧截骑兵**　另一队从南边挡骑兵，T12 前后提前回撤。留一人能随时替换受伤的守点者。

**守至 T21**　临近结束时收回两侧人员，封住据点周围的落脚格，避免敌方阶段红军占点。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 下雪，无初始雾 |
| 图集与配置 | `MapAsset09_Img` · `MapAsset09_TsaConf` |
| 部署基数 | 蓝方 10 位，红方 25 人，绿方 0 人 |
| 失败条件 | 罗伊战败会触发失败事件，另查红方是否占领 (10,14) |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 据点 (10,14) 是红方阶段的位置检查。
- 东侧 (16,15) 近敌会诱使守军离岗。
- 南侧 (8,22) 的骑兵与越过地形的飞兵需要不同拦截者。

## 节奏与取舍

T4、8 后 T12 同回合有两组，T16、18 再追加。只盯着击杀数可能在换防时把据点让给飞兵。

源码注释对据点失守的含义仍有保留。可以确认的是红方阶段该格有红军时，脚本会执行 NextChapter(0)，结果画面待实机确认。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T4 | 敌军 | (26,26) (24,26) (25,27) (25,28) |
| B | T8 | 敌军 | (15,2) (17,2) (16,1) (16,0) |
| C | T12 | 敌军 | (4,27) (2,28) (24,30) (21,30) (2,3) (4,1) (26,4) (19,8) |
| D | T16 | 敌军 | (27,4) (25,4) (24,3) (24,5) |
| E | T18 | 敌军 | (5,31) (5,30) (4,29) (6,29) |

## 我方出发位置

**出击位**　罗伊 (10,14) (9,15) (11,15) (7,13) (13,13) (12,12) (8,12) (10,11) (11,8) (7,18)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　对比固定一人守点和轮换守点，专门记录 T12 后是否出现红方能直接落到据点的空档。
2. **设计取舍**　据点失守的结果是否需要比普通败北更明确的提示？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表 | Unk_08686A4C | 10 |
| U02 | 初始表 | Unk_08686AFC | 25 |
| U03 | T4 红 | Unk_08686C9C | 4 |
| U04 | T8 红 | Unk_08686CEC | 4 |
| U05 | T12 红 | Unk_08686D3C | 4 |
| U06 | T12 红 | Unk_08686D8C | 4 |
| U07 | T16 红 | Unk_08686DDC | 4 |
| U08 | T18 红 | Unk_08686E2C | 4 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 20 | (10,14) | (10,14) | RAPIER, IRONSWORD, VULNERARY | 0 |
| U01-2 | MARCUS | 圣骑士 20 | (9,15) | (9,15) | IRONLANCE | 0 |
| U01-3 | ALEN | 骑士 20 | (11,15) | (11,15) | IRONSWORD, IRONLANCE, VULNERARY | 0 |
| U01-4 | LANCE | 骑士 20 | (7,13) | (7,13) | IRONSWORD, JAVELIN, VULNERARY, IRONLANCE | 0 |
| U01-5 | BORS | 重甲兵 20 | (13,13) | (13,13) | SILVERLANCE, IRONLANCE, IRONLANCE | 0 |
| U01-6 | WOLT | 弓手 20 | (12,12) | (12,12) | IRONBOW, IRONBOW | 0 |
| U01-7 | DIECK | 佣兵 20 | (8,12) | (8,12) | IRONSWORD, IRONBLADE, ARMORSLAYER | 0 |
| U01-8 | MERLINUS | 输送队 20 | (10,11) | (10,11) | HANDAXE, IRONAXE, HAMMER, VULNERARY | 0 |
| U01-9 | WOLT | 弓手 20 | (11,8) | (11,8) | STEELBOW | 0 |
| U01-10 | IGRENE | 狙击手 20 | (7,18) | (7,18) | SILVERBOW | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_9A | 狙击手 10 | (16,15) | (16,15) | STEELBOW | 00, 03, 0x2C, 0x20 |
| U02-2 | UNKNOWN_9A | 狙击手 10 | (8,22) | (8,22) | STEELBOW | 00, 03, 0x2C, 0x20 |
| U02-3 | UNKNOWN_9A | 狙击手 10 | (3,23) | (3,23) | STEELBOW | 00, 03, 0x2C, 0x20 |
| U02-4 | UNKNOWN_9A | 圣骑士 12 | (2,4) | (2,4) | SILVERLANCE | 00, 00, 0x0C, 0x00 |
| U02-5 | UNKNOWN_9A | 骑士 17 | (1,6) | (1,6) | KILLERLANCE | 00, 00, 0x0C, 0x00 |
| U02-6 | UNKNOWN_9A | 骑士 17 | (3,6) | (3,6) | AXEREAVER | 00, 00, 0x0C, 0x00 |
| U02-7 | UNKNOWN_9A | 骑士 17 | (1,5) | (1,5) | STEELLANCE, JAVELIN | 00, 00, 0x0C, 0x00 |
| U02-8 | UNKNOWN_9A | 骑士 17 | (3,5) | (3,5) | SPEAR | 00, 00, 0x0C, 0x00 |
| U02-9 | UNKNOWN_9A | 神官骑士 17 | (2,3) | (2,3) | RECOVERSTAFF | 0E, 00, 0x0C, 0x00 |
| U02-10 | UNKNOWN_9A | 圣骑士 12 | (25,13) | (25,13) | SILVERLANCE | 00, 00, 0x0C, 0x00 |
| U02-11 | UNKNOWN_9A | 骑士 17 | (23,12) | (23,12) | HORSESLAYER | 00, 00, 0x0C, 0x00 |
| U02-12 | UNKNOWN_9A | 骑士 17 | (23,14) | (23,14) | AXEREAVER | 00, 00, 0x0C, 0x00 |
| U02-13 | UNKNOWN_9A | 骑士 17 | (24,12) | (24,12) | STEELLANCE, JAVELIN | 00, 00, 0x0C, 0x00 |
| U02-14 | UNKNOWN_9A | 骑士 17 | (24,14) | (24,14) | SPEAR | 00, 00, 0x0C, 0x00 |
| U02-15 | UNKNOWN_9A | 神官骑士 17 | (26,13) | (26,13) | RECOVERSTAFF | 0E, 00, 0x0C, 0x00 |
| U02-16 | UNKNOWN_9A | 隼骑士 12 | (15,30) | (15,30) | SILVERLANCE | 00, 00, 0x0C, 0x00 |
| U02-17 | UNKNOWN_9A | 天马骑士 17 | (14,29) | (14,29) | STEELLANCE | 03, 00, 0x0C, 0x00 |
| U02-18 | UNKNOWN_9A | 天马骑士 17 | (16,29) | (16,29) | AXEREAVER | 00, 18, 0x0C, 0x00 |
| U02-19 | UNKNOWN_9A | 天马骑士 17 | (16,31) | (16,31) | STEELLANCE, JAVELIN | 00, 18, 0x0C, 0x00 |
| U02-20 | UNKNOWN_9A | 天马骑士 17 | (14,31) | (14,31) | SPEAR | 00, 18, 0x0C, 0x00 |
| U02-21 | UNKNOWN_9A | 隼骑士 12 | (24,2) | (24,2) | SILVERLANCE | 00, 18, 0x0C, 0x00 |
| U02-22 | UNKNOWN_9A | 天马骑士 17 | (23,1) | (23,1) | KILLERLANCE | 03, 18, 0x0C, 0x00 |
| U02-23 | UNKNOWN_9A | 天马骑士 17 | (23,3) | (23,3) | AXEREAVER | 00, 18, 0x0C, 0x00 |
| U02-24 | UNKNOWN_9A | 天马骑士 17 | (25,1) | (25,1) | STEELLANCE, JAVELIN | 00, 18, 0x0C, 0x00 |
| U02-25 | UNKNOWN_9A | 天马骑士 17 | (25,3) | (25,3) | SPEAR | 00, 18, 0x0C, 0x00 |
| U03-1 | UNKNOWN_9A | 骑士 20 | (28,26) | (26,26) | AXEREAVER | 00, 18, 0x0C, 0x00 |
| U03-2 | UNKNOWN_9A | 骑士 20 | (28,26) | (24,26) | STEELLANCE, JAVELIN | 00, 18, 0x0C, 0x00 |
| U03-3 | UNKNOWN_9A | 骑士 20 | (28,29) | (25,27) | SPEAR | 00, 18, 0x0C, 0x00 |
| U03-4 | UNKNOWN_9A | 圣骑士 15 | (28,29) | (25,28) | SILVERLANCE | 00, 18, 0x0C, 0x00 |
| U04-1 | UNKNOWN_9A | 骑士 20 | (17,0) | (15,2) | AXEREAVER | 00, 18, 0x0C, 0x00 |
| U04-2 | UNKNOWN_9A | 骑士 20 | (17,0) | (17,2) | STEELLANCE, JAVELIN | 00, 18, 0x0C, 0x00 |
| U04-3 | UNKNOWN_9A | 骑士 20 | (15,0) | (16,1) | SPEAR | 00, 18, 0x0C, 0x00 |
| U04-4 | UNKNOWN_9A | 圣骑士 15 | (15,0) | (16,0) | SILVERLANCE | 00, 18, 0x0C, 0x00 |
| U05-1 | UNKNOWN_9A | 战士 20 | (4,27) | (4,27) | STEELAXE | 00, 18, 0x0C, 0x00 |
| U05-2 | UNKNOWN_9A | 战士 20 | (2,28) | (2,28) | STEELAXE, HANDAXE | 00, 18, 0x0C, 0x00 |
| U05-3 | UNKNOWN_9A | 战士 20 | (24,30) | (24,30) | KILLERAXE | 00, 18, 0x0C, 0x00 |
| U05-4 | UNKNOWN_9A | 战士 20 | (21,30) | (21,30) | SILVERAXE | 00, 18, 0x0C, 0x00 |
| U06-1 | UNKNOWN_9A | 战士 20 | (2,3) | (2,3) | STEELAXE | 00, 18, 0x0C, 0x00 |
| U06-2 | UNKNOWN_9A | 战士 20 | (4,1) | (4,1) | STEELAXE, HANDAXE | 00, 18, 0x0C, 0x00 |
| U06-3 | UNKNOWN_9A | 战士 20 | (26,4) | (26,4) | HALBERD | 00, 18, 0x0C, 0x00 |
| U06-4 | UNKNOWN_9A | 战士 20 | (19,8) | (19,8) | SILVERAXE | 00, 18, 0x0C, 0x00 |
| U07-1 | UNKNOWN_9A | 隼骑士 15 | (31,3) | (27,4) | AXEREAVER | 00, 18, 0x0C, 0x00 |
| U07-2 | UNKNOWN_9A | 天马骑士 20 | (31,3) | (25,4) | STEELLANCE, JAVELIN | 00, 18, 0x0C, 0x00 |
| U07-3 | UNKNOWN_9A | 天马骑士 20 | (31,5) | (24,3) | SPEAR | 00, 18, 0x0C, 0x00 |
| U07-4 | UNKNOWN_9A | 天马骑士 20 | (31,5) | (24,5) | SILVERLANCE | 00, 18, 0x0C, 0x00 |
| U08-1 | UNKNOWN_9A | 隼骑士 15 | (4,31) | (5,31) | AXEREAVER | 00, 18, 0x0C, 0x00 |
| U08-2 | UNKNOWN_9A | 天马骑士 20 | (4,31) | (5,30) | STEELLANCE, JAVELIN | 00, 18, 0x0C, 0x00 |
| U08-3 | UNKNOWN_9A | 天马骑士 20 | (6,31) | (4,29) | SPEAR | 00, 18, 0x0C, 0x00 |
| U08-4 | UNKNOWN_9A | 天马骑士 20 | (6,31) | (6,29) | SILVERLANCE | 00, 18, 0x0C, 0x00 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/trial-c-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 521、PEAK × 195、FOREST × 127、RIVER × 85、LAKE × 58、FORT × 12、BRIDGE × 10、TILE_2C × 8、LONGBALLISTA × 3、CLIFF × 2、BALLISTA × 2、GATE_0B × 1。

**红方 25 人**　骑士×8、天马骑士×8、狙击手×3、圣骑士×2、神官骑士×2、隼骑士×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 6 | 骑士×4、圣骑士×1、神官骑士×1 |
| 东北 | 12 | 骑士×4、天马骑士×4、狙击手×1、圣骑士×1、神官骑士×1、隼骑士×1 |
| 西南 | 5 | 狙击手×2、天马骑士×2、隼骑士×1 |
| 东南 | 2 | 天马骑士×2 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 见关联事件文件 | — |
| T4 红 | 红4 骑士×3、圣骑士×1 (26,26) (24,26) (25,27) (25,28) | — |
| T8 红 | 红4 骑士×3、圣骑士×1 (15,2) (17,2) (16,1) (16,0) | — |
| T12 红 | 红4 战士×4 (4,27) (2,28) (24,30) (21,30) | — |
| T12 红 | 红4 战士×4 (2,3) (4,1) (26,4) (19,8) | — |
| T16 红 | 红4 天马骑士×3、隼骑士×1 (27,4) (25,4) (24,3) (24,5) | — |
| T18 红 | 红4 天马骑士×3、隼骑士×1 (5,31) (5,30) (4,29) (6,29) | — |
| T21 蓝 | 转入 CHAPTER_TRIAL_C | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| TrialC_CheckRedOnTile | 含分支 · 检查 IsRedPhase / 转入 0 | FLAG_3 |
| 已置位 FLAG_101 | 含分支 · 检查 IsRedPhase / 转入 0 | FLAG_3 |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>关联文件与地图资源</summary>

[trial_c.c](../../../../gameinfo/chapterinfo/event_scripts/trial_c.c) · [chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [eventfunctions.c](../../../../src/Common/event/eventfunctions.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [trail3.c](../../../../gameinfo/chapterinfo/events/trail3.c)

底图 `MapTsa_Xmap3`，地形 `MapAsset09_TsaConf`，变化表 `无`。

</details>

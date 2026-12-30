# 第 11B 章 · 向西南角收网

[章节总览](../README.md) · `CHAPTER_11_B` · 30×28

**目标**　制压 (2,25)

**去向**　12

**玩法重点**　把两支绿军的接应时间错开，再用西南检查区收束队伍。

![我方推进、敌军部署与关键登场点](../images/ch11b-play.png)

[放大玩法图](../images/ch11b-play.png) · [地形白模](../images/ch11b-grid.png) · [无标记底图](../images/ch11b-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 罗伊接基斯**　先向南靠近东南村庄，T5 留意基斯。接应结束后沿下方向西推进。

**紫红线 · 菲尔接父亲**　菲尔随另一队向西，在 T8 前后接近巴特尔。不要让绿军独自冲入敌群。

**停在青框外**　两队都能互相支援后再进西南触发区。让后排先通过狭路，前卫接下增援。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset05_Img` · `MapAsset05_TsaConf` |
| 部署基数 | 蓝方 13 位，红方 21 人，绿方 0 人 |
| 开场另行调用 | 蓝 ELFFIN (28,4)。按脚本分支取用。 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 东北 (26,2) 可沿边直下。
- 东南 (18,21) 与西侧 (1,11) 让罗伊和菲尔各自有任务。
- 西南城门 (2,25) 位于几块相接的判定区内。

## 节奏与取舍

T5 绿方基斯、T8 绿方巴特尔先后加入。T11 以后西南持续补入近战敌人，先到的一队可能要守到另一队赶来。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T8 | 友军 | (1,11) (0,11) (0,12) |
| B | T5–7 | 敌军 | (28,19) (26,24) |
| C | T4 | 敌军 | (4,26) (4,25) |
| D | T4、T11、T13、T14、T16、T17、T19 | 敌军 | (4,24) |
| E | T5 | 友军 | (18,22) |
| F | T11、T13、T14、T16、T17、T19 | 敌军 | (1,21) |

## 我方出发位置

**出击位**　罗伊 (26,2) (25,3) (27,3) (25,1) (27,1) (24,2) (28,2) (26,5) (25,6) (27,6) (24,4) (26,7) (26,4)

**开场另行加载**　ELFFIN (28,4)。具体位置还会受演出、剧情条件和队伍状态影响。

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　让一队停在 (3,23)，另一队试进 (3,22)，比较红方阶段是否触发西南检查。
2. **设计取舍**　从北路来的队伍应当能直接接近城门，还是要先等南队？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_086825C4 | 13 |
| U02 | 初始表 | Unk_086826C4 | 21 |
| U03 | T1 蓝 | Unk_08682964 | 4 |
| U04 | T1 蓝 | Unk_08682AF4 | 1 |
| U05 | T1 蓝 | Unk_08682824 | 3 |
| U06 | T1 蓝 | Unk_08682AD4 | 1 |
| U07 | T1 蓝 | Unk_086826A4 | 1 |
| U08 | T8 绿 | Unk_086828B4 | 3 |
| U09 | T5–7 红 | Unk_086828F4 | 2 |
| U10 | T4 红 | Unk_08682924 | 3 |
| U11 | T5 绿 | Unk_086829F4 | 1 |
| U12 | T11 红、T14 红、T17 红 | Unk_08682A44 | 2 |
| U13 | T13 红、T16 红、T19 红 | Unk_08682AA4 | 2 |
| U14 | 困难 T12 红、困难 T15 红、困难 T18 红 | Unk_08682A74 | 2 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 6 | (26,2) | (26,2) | IRONSWORD, LIGHTBRAND, RAPIER, RAPIER | 0 |
| U01-2 | LILINA | 魔法师 8 | (25,3) | (25,3) | THUNDER, FIRE, VULNERARY | 0 |
| U01-3 | ALEN | 骑士 13 | (27,3) | (27,3) | IRONSWORD, IRONLANCE, JAVELIN, STEELLANCE | 0 |
| U01-4 | LANCE | 骑士 13 | (25,1) | (25,1) | IRONSWORD, IRONLANCE, JAVELIN, STEELLANCE | 0 |
| U01-5 | WARD | 战士 11 | (27,1) | (27,1) | IRONAXE, HAMMER, HANDAXE, STEELAXE | 0 |
| U01-6 | DIECK | 佣兵 15 | (24,2) | (24,2) | IRONSWORD, STEELSWORD, IRONBLADE | 0 |
| U01-7 | LUGH | 魔法师 12 | (28,2) | (28,2) | FIRE, THUNDER, VULNERARY | 0 |
| U01-8 | CHAD | 盗贼 9 | (26,5) | (26,5) | IRONSWORD, LOCKPICK | 0 |
| U01-9 | RUTGER | 剑士 16 | (25,6) | (25,6) | IRONSWORD, KILLINGEDGE, ARMORSLAYER, STEELSWORD | 0 |
| U01-10 | ELEN | 修女 10 | (27,6) | (27,6) | HEALSTAFF, UNLOCKSTAFF, RESTORESTAFF, VULNERARY | 0 |
| U01-11 | WOLT | 弓手 15 | (24,4) | (24,4) | IRONBOW, KILLERBOW, STEELBOW, VULNERARY | 0 |
| U01-12 | CLARINE | 神官骑士 12 | (26,7) | (26,7) | HEALSTAFF, MENDSTAFF, RESTORESTAFF, VULNERARY | 0 |
| U01-13 | MERLINUS | 输送队 1 | (26,4) | (26,4) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |
| U07-1 | ELFFIN | 吟游诗人 1 | (28,4) | (28,4) | VULNERARY, SERAPHROBE, BLUEGEM | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_C8 | 将军 8 | (2,25) | (2,25) | SILVERAXE, HORSESLAYER, JAVELIN | 03, 03, 0x60, 0x20 |
| U02-2 | UNKNOWN_A3 | 战士 12 | (12,2) | (12,2) | STEELAXE | 00, 03, 0x61, 0x00 |
| U02-3 | UNKNOWN_A3 | 弓手 13 | (9,3) | (9,3) | STEELBOW | 09, 03, 0x61, 0x00 |
| U02-4 | UNKNOWN_A3 | 战士 13 | (12,4) | (12,4) | STEELAXE | 00, 03, 0x61, 0x00 |
| U02-5 | UNKNOWN_A3 | 战士 12 | (21,10) | (21,10) | HANDAXE | 00, 00, 0x61, 0x00 |
| U02-6 | UNKNOWN_A3 | 佣兵 12 | (23,10) | (23,10) | STEELSWORD | 00, 00, 0x61, 0x00 |
| U02-7 | UNKNOWN_A3 | 战士 11 | (22,11) | (22,11) | STEELAXE | 00, 00, 0x61, 0x00 |
| U02-8 | UNKNOWN_A3 | 萨满 13 | (9,11) | (9,11) | FLUX | 00, 00, 0x61, 0x00 |
| U02-9 | UNKNOWN_A3 | 弓手 12 | (10,12) | (10,12) | STEELBOW | 09, 03, 0x61, 0x00 |
| U02-10 | UNKNOWN_A3 | 战士 13 | (16,3) | (16,3) | STEELAXE | 00, 00, 0x61, 0x00 |
| U02-11 | UNKNOWN_A3 | 战士 13 | (16,5) | (16,5) | HANDAXE | 00, 00, 0x61, 0x00 |
| U02-12 | UNKNOWN_A3 | 战士 13 | (16,16) | (16,16) | STEELAXE | 00, 00, 0x61, 0x00 |
| U02-13 | UNKNOWN_A3 | 战士 13 | (18,16) | (18,16) | HANDAXE | 00, 00, 0x61, 0x00 |
| U02-14 | UNKNOWN_A3 | 佣兵 12 | (17,18) | (17,18) | STEELSWORD | 00, 00, 0x61, 0x00 |
| U02-15 | UNKNOWN_A3 | 弓手 12 | (15,20) | (15,20) | IRONBOW | 00, 00, 0x61, 0x00 |
| U02-16 | UNKNOWN_A3 | 弓手 13 | (22,19) | (22,19) | IRONBOW | 09, 03, 0x61, 0x00 |
| U02-17 | UNKNOWN_A3 | 狂战士 3 | (11,4) | (11,4) | STEELAXE | 00, 03, 0x62, 0x00 |
| U02-18 | UNKNOWN_A3 | 战士 15 | (12,25) | (12,25) | STEELAXE | 00, 03, 0x61, 0x00 |
| U02-19 | UNKNOWN_A3 | 战士 15 | (14,25) | (14,25) | HANDAXE | 00, 03, 0x61, 0x00 |
| U02-20 | UNKNOWN_A3 | 佣兵 14 | (13,26) | (13,26) | STEELSWORD | 00, 03, 0x61, 0x00 |
| U02-21 | UNKNOWN_A3 | 弓手 14 | (13,27) | (13,27) | STEELBOW | 00, 03, 0x61, 0x00 |
| U04-1 | UNKNOWN_5E | 圣骑士 6 | (2,25) | (2,25) | SILVERAXE, HORSESLAYER, JAVELIN | 03, 03, 0x60, 0x20 |
| U05-1 | UNKNOWN_D4 | 佣兵 11 | (2,26) | (1,26) | ARMORSLAYER | 03, 03, 0x62, 0x00 |
| U05-2 | UNKNOWN_D4 | 佣兵 14 | (2,26) | (2,27) | STEELSWORD | 03, 03, 0x62, 0x00 |
| U05-3 | UNKNOWN_D4 | 佣兵 11 | (2,26) | (3,26) | LANCEREAVER | 03, 03, 0x62, 0x00 |
| U06-1 | UNKNOWN_C8 | 将军 6 | (2,25) | (2,25) | SILVERAXE, HORSESLAYER, JAVELIN | 03, 03, 0x60, 0x20 |
| U09-1 | UNKNOWN_A5 | 海盗 7 | (28,19) | (28,19) | STEELAXE | 00, 04, 0x0A, 0x00 |
| U09-2 | UNKNOWN_A5 | 海盗 7 | (26,24) | (26,24) | IRONAXE | 00, 04, 0x0A, 0x00 |
| U10-1 | UNKNOWN_A3 | 德鲁伊 1 | (2,26) | (4,26) | FLUX, VULNERARY | 00, 00, 0x42, 0x00 |
| U10-2 | UNKNOWN_A3 | 战士 14 | (2,25) | (4,25) | STEELAXE, HANDAXE | 00, 00, 0x42, 0x00 |
| U10-3 | UNKNOWN_A3 | 萨满 12 | (2,24) | (4,24) | FLUX | 00, 00, 0x42, 0x00 |
| U12-1 | UNKNOWN_A3 | 战士 15 | (2,23) | (4,24) | STEELAXE, HANDAXE | 00, 00, 0x42, 0x00 |
| U12-2 | UNKNOWN_A3 | 战士 14 | (2,23) | (1,21) | STEELAXE, HANDAXE | 00, 00, 0x42, 0x00 |
| U13-1 | UNKNOWN_A3 | 佣兵 15 | (2,23) | (4,24) | STEELSWORD | 00, 00, 0x42, 0x00 |
| U13-2 | UNKNOWN_A3 | 弓手 14 | (2,23) | (1,21) | STEELBOW | 00, 00, 0x42, 0x00 |
| U14-1 | UNKNOWN_A3 | 佣兵 15 | (2,23) | (4,24) | STEELSWORD | 00, 00, 0x42, 0x00 |
| U14-2 | UNKNOWN_A3 | 战士 14 | (2,23) | (1,21) | STEELAXE, HANDAXE | 00, 00, 0x42, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U03-1 | CITIZEN_A4 | 平民 1 | (2,26) | (0,20) | VULNERARY | 06, 0C, 0x13, 0x00 |
| U03-2 | CITIZEN_CD | 平民 1 | (2,26) | (0,19) | VULNERARY | 06, 0C, 0x13, 0x00 |
| U03-3 | CITIZEN_A4 | 平民 1 | (2,26) | (1,19) | VULNERARY | 06, 0C, 0x13, 0x00 |
| U03-4 | CITIZEN_CD | 平民 1 | (2,26) | (1,18) | VULNERARY | 06, 0C, 0x13, 0x00 |
| U08-1 | BARTRE | 勇士 2 | (0,11) | (1,11) | BRAVEAXE | 00, 00, 0x69, 0x00 |
| U08-2 | UNKNOWN_7E | 战士 12 | (0,10) | (0,11) | IRONAXE | 0D, 00, 0x6A, 0x00 |
| U08-3 | UNKNOWN_7E | 战士 12 | (0,13) | (0,12) | HANDAXE | 0D, 00, 0x6A, 0x00 |
| U11-1 | GEESE | 海盗 10 | (18,21) | (18,22) | STEELAXE, HANDAXE | 00, 00, 0x01, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 退场 | UNKNOWN_C8 |
| T1 蓝 | 移动 | UNKNOWN_5E -1 26 |
| T1 蓝 | 退场 | UNKNOWN_5E |

</details>

<details>
<summary>地图变化 · 2 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (17,19) | 3×3 | (18,21) 访问、(18,20) 破坏、(18,21) 访问、(18,20) 破坏 |
| 1 | (18,21) | 1×1 | (18,21) 访问、(18,21) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch11b-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 323、SEA × 217、PEAK × 137、CLIFF × 114、FOREST × 12、TILE_2E × 8、TILE_2C × 8、MOUNTAIN × 7、BRIDGE × 7、FORT × 2、LONGBALLISTA × 1、VENDOR × 1、BALLISTA × 1、VILLAGE × 1、GATE_0B × 1。

**红方 21 人**　战士×10、弓手×5、佣兵×3、将军×1、萨满×1、狂战士×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 6 | 战士×2、弓手×2、萨满×1、狂战士×1 |
| 东北 | 5 | 战士×4、佣兵×1 |
| 西南 | 5 | 战士×2、将军×1、佣兵×1、弓手×1 |
| 东南 | 5 | 战士×2、弓手×2、佣兵×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_CHAPTER11B_12 / 退场 UNKNOWN_C8 / 绿4 平民×4 (0,20) (0,19) (1,19) (1,18) / 红1 圣骑士×1 (2,25) / 移动 UNKNOWN_5E,-1,26 / 退场 UNKNOWN_5E / 红3 佣兵×3 (1,26) (2,27) (3,26) / 红1 将军×1 (2,25) / 部署出击队 / 蓝1 ELFFIN (28,4) | — |
| T4 红 | 红3 德鲁伊×1、战士×1、萨满×1 (4,26) (4,25) (4,24) | — |
| T5–7 红 | 红2 海盗×2 (28,19) (26,24) | — |
| T5 绿 | 绿1 GEESE (18,22) | — |
| T8 绿 | 绿3 BARTRE、UNKNOWN_7E、UNKNOWN_7E (1,11) (0,11) (0,12) | — |
| T10 红 | 含分支 | — |
| T11 红 | 含分支 · 红2 战士×2 (4,24) (1,21) | — |
| 困难 T12 红 | 含分支 · 红2 佣兵×1、战士×1 (4,24) (1,21) | — |
| T13 红 | 含分支 · 红2 佣兵×1、弓手×1 (4,24) (1,21) | — |
| T14 红 | 含分支 · 红2 战士×2 (4,24) (1,21) | — |
| 困难 T15 红 | 含分支 · 红2 佣兵×1、战士×1 (4,24) (1,21) | — |
| T16 红 | 含分支 · 红2 佣兵×1、弓手×1 (4,24) (1,21) | — |
| T17 红 | 含分支 · 红2 战士×2 (4,24) (1,21) | — |
| 困难 T18 红 | 含分支 · 红2 佣兵×1、战士×1 (4,24) (1,21) | — |
| T19 红 | 含分支 · 红2 佣兵×1、弓手×1 (4,24) (1,21) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| Chapter11B_CheckBlueInSouthwest 红方检查蓝军在场 (0,24) 至 (16,27)、(0,21) 至 (2,23)、(3,20) 至 (5,22) | AI UNKNOWN_D4,AI_A_00,AI_B_00,0 | FLAG_CHAPTER11B_5 |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → BARTRE | 转阵营 BARTRE,BLUE | FLAG_CHAPTER11B_6 |
| FIR → BARTRE | 转阵营 BARTRE,BLUE | FLAG_CHAPTER11B_6 |
| ROY → GEESE | 转阵营 GEESE,BLUE | FLAG_CHAPTER11B_11 |
| FIR → BARTRE | 见关联事件文件 | FLAG_CHAPTER11B_12 |
| BARTRE → FIR | 见关联事件文件 | FLAG_CHAPTER11B_12 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (23,17) 道具店 | `ShopItems_Unk_0866AA64` | — |
| (18,21) 访问 | 获得 REDGEM | — |
| (18,20) 破坏 | — | — |
| (18,21) 访问 | 获得 REDGEM | — |
| (18,20) 破坏 | — | — |
| (2,25) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter11_b.c](../../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c) · [eventinfo.c](../../../../src/Common/event/eventinfo.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [chapter10_a.c](../../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c) · [ch11b.c](../../../../gameinfo/chapterinfo/events/ch11b.c)

底图 `MapTsa_Ch11b`，地形 `MapAsset05_TsaConf`，变化表 `MapChange_Ch11b`。

</details>

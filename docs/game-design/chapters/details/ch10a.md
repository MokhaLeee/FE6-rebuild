# 第 10A 章 · 南下穿越斧兵防线

[章节总览](../README.md) · `CHAPTER_10_A` · 21×32

**目标**　制压 (18,29)

**去向**　11A

**玩法重点**　让两名说客以不同速度向南推进。

![我方推进、敌军部署与关键登场点](../images/ch10a-play.png)

[放大玩法图](../images/ch10a-play.png) · [地形白模](../images/ch10a-grid.png) · [无标记底图](../images/ch10a-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 东侧迎基斯**　罗伊从北向东南推进，T4 留意基斯。接应后一起保护中段村庄。

**紫红线 · 护送莉莉娜**　莉莉娜由前排护送向南，准备接触从南端来的冈萨雷斯。别让他先撞上持剑主力。

**守住回程**　西面不断有敌军进入。访村队先向主力收拢，再由罗伊攻东南城门。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset05_Img` · `MapAsset05_TsaConf` |
| 部署基数 | 蓝方 12 位，红方 23 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 北部 (12,4) 提供出发纵深。
- 东侧 (18,12) 的基斯和 (18,17) 的村口形成中途停靠点。
- 南端 (18,31) 靠近终点，莉莉娜不能留到最后才出发。

## 节奏与取舍

T4 绿方接近与西侧增援同回合，T6 冈萨雷斯出现。T13–18 又有连续登场，慢速队要在村口决定追人还是守路。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T4 | 友军 | (18,12) |
| B | T6 | 敌军 | (18,31) |
| C | T4、T6、T7、T9、T10、T12 | 敌军 | (0,16) |
| D | T13–18 | 敌军 | (9,31) (11,31) |

## 我方出发位置

**出击位**　罗伊 (12,4) (9,3) (11,3) (9,4) (10,4) (8,5) (10,5) (11,5) (5,7) (6,5) (6,6) (7,7)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　让莉莉娜分别随前卫和随治疗者出发，记录首次能对话的位置及附近反击风险。
2. **设计取舍**　东村是否应给护送队多留一格不受西面来敌影响的位置？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_0867C898 | 12 |
| U02 | 初始表 | Unk_0867C968 | 23 |
| U03 | T4 绿 | Unk_0867CBD8 | 1 |
| U04 | T6 红 | Unk_0867CBB8 | 1 |
| U05 | T4 红、T7 红、T10 红 | Unk_0867CAE8 | 1 |
| U06 | T6 红、T9 红、T12 红 | Unk_0867CB28 | 1 |
| U07 | T13–18 红 | Unk_0867CB48 | 2 |
| U08 | 困难 T5 红、困难 T8 红、困难 T11 红 | Unk_0867CB08 | 1 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 9 | (12,4) | (12,4) | RAPIER, IRONSWORD, DOORKEY | 0 |
| U01-2 | LANCE | 骑士 10 | (9,3) | (9,3) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-3 | BORS | 重甲兵 6 | (11,3) | (11,3) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-4 | WOLT | 弓手 8 | (9,4) | (9,4) | IRONBOW, SILVERBOW, VULNERARY, STEELBOW | 0 |
| U01-5 | DIECK | 佣兵 12 | (10,4) | (10,4) | IRONBLADE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-6 | WARD | 战士 8 | (8,5) | (8,5) | IRONAXE, HAMMER, HANDAXE, STEELAXE | 0 |
| U01-7 | SHANNA | 天马骑士 9 | (10,5) | (10,5) | SLIMLANCE, JAVELIN, VULNERARY | 0 |
| U01-8 | ELEN | 修女 11 | (11,5) | (11,5) | HEALSTAFF, UNLOCKSTAFF, RESTORESTAFF, VULNERARY | 0 |
| U01-9 | LILINA | 魔法师 7 | (5,7) | (5,7) | FIRE, THUNDER, VULNERARY | 0 |
| U01-10 | SUE | 游牧民 8 | (6,5) | (6,5) | IRONBOW, LONGBOW, ANTITOXIN, PUREWATER | 0 |
| U01-11 | FIR | 剑士 2 | (6,6) | (6,6) | WODAO, IRONSWORD, 0, STEELSWORD | 0 |
| U01-12 | MERLINUS | 输送队 1 | (7,7) | (7,7) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_53 | 德鲁伊 5 | (18,29) | (18,29) | NOSFERATU | 03, 03, 0x00, 0x20 |
| U02-2 | UNKNOWN_7C | 战士 10 | (11,10) | (11,10) | STEELAXE | 00, 00, 0x01, 0x00 |
| U02-3 | UNKNOWN_7C | 战士 10 | (13,10) | (13,10) | HANDAXE | 00, 03, 0x01, 0x00 |
| U02-4 | UNKNOWN_7C | 战士 11 | (11,11) | (11,11) | STEELAXE | 00, 03, 0x01, 0x00 |
| U02-5 | UNKNOWN_7C | 战士 11 | (13,11) | (13,11) | STEELAXE, HANDAXE | 00, 03, 0x01, 0x00 |
| U02-6 | UNKNOWN_7C | 佣兵 11 | (11,12) | (11,12) | STEELSWORD, VULNERARY | 00, 00, 0x01, 0x00 |
| U02-7 | UNKNOWN_7C | 佣兵 12 | (13,12) | (13,12) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U02-8 | UNKNOWN_7C | 佣兵 11 | (10,13) | (10,13) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U02-9 | UNKNOWN_7C | 战士 14 | (12,13) | (12,13) | HALBERD, VULNERARY | 00, 00, 0x09, 0x00 |
| U02-10 | UNKNOWN_7C | 弓手 10 | (14,13) | (14,13) | IRONBOW | 00, 00, 0x29, 0x00 |
| U02-11 | UNKNOWN_7C | 佣兵 10 | (12,18) | (12,18) | KILLINGEDGE | 00, 06, 0x01, 0x00 |
| U02-12 | UNKNOWN_7C | 战士 12 | (11,19) | (11,19) | STEELAXE | 00, 00, 0x09, 0x00 |
| U02-13 | UNKNOWN_7C | 战士 11 | (13,19) | (13,19) | IRONAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U02-14 | UNKNOWN_7C | 战士 11 | (11,20) | (11,20) | IRONAXE, HANDAXE | 00, 03, 0x01, 0x00 |
| U02-15 | UNKNOWN_7C | 战士 11 | (13,20) | (13,20) | STEELAXE | 00, 03, 0x01, 0x00 |
| U02-16 | UNKNOWN_7C | 佣兵 12 | (10,19) | (10,19) | STEELSWORD | 00, 03, 0x01, 0x00 |
| U02-17 | UNKNOWN_7C | 佣兵 11 | (14,19) | (14,19) | STEELSWORD | 00, 03, 0x01, 0x00 |
| U02-18 | UNKNOWN_7C | 佣兵 11 | (14,22) | (14,22) | STEELSWORD | 00, 06, 0x01, 0x00 |
| U02-19 | UNKNOWN_7C | 狂战士 1 | (12,21) | (12,21) | STEELAXE, VULNERARY | 00, 03, 0x02, 0x00 |
| U02-20 | UNKNOWN_7C | 弓手 13 | (10,22) | (10,22) | IRONBOW | 00, 06, 0x2A, 0x00 |
| U02-21 | UNKNOWN_7C | 萨满 12 | (14,30) | (14,30) | FLUX | 00, 00, 0x08, 0x00 |
| U02-22 | UNKNOWN_7C | 萨满 12 | (19,30) | (19,30) | NOSFERATU | 00, 03, 0x01, 0x00 |
| U02-23 | UNKNOWN_7C | 弓手 10 | (6,19) | (6,19) | IRONBOW | 03, 03, 0x29, 0x00 |
| U04-1 | GONZALEZ | 山贼 5 | (18,30) | (18,31) | DEVILAXE, VULNERARY | 00, 04, 0x23, 0x00 |
| U05-1 | UNKNOWN_7D | 海盗 11 | (0,16) | (0,16) | POISONAXE, ANTITOXIN | 00, 04, 0x02, 0x00 |
| U06-1 | UNKNOWN_7D | 海盗 12 | (0,16) | (0,16) | STEELAXE | 00, 04, 0x02, 0x00 |
| U07-1 | UNKNOWN_7C | 战士 12 | (9,31) | (9,31) | STEELAXE | 00, 00, 0x02, 0x00 |
| U07-2 | UNKNOWN_7C | 战士 13 | (11,31) | (11,31) | STEELAXE, HANDAXE | 00, 00, 0x02, 0x00 |
| U08-1 | UNKNOWN_7D | 海盗 13 | (0,16) | (0,16) | HAMMER | 00, 04, 0x02, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U03-1 | GEESE | 海盗 10 | (18,15) | (18,12) | BRAVEAXE | 00, 00, 0x69, 0x00 |

</details>

<details>
<summary>地图变化 · 2 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (17,15) | 3×3 | (18,17) 访问、(18,16) 破坏 |
| 1 | (18,17) | 1×1 | (18,17) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch10a-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 326、SEA × 126、RIVER × 76、CLIFF × 57、PEAK × 45、TILE_2E × 8、FOREST × 8、TILE_2C × 8、BRIDGE × 6、MOUNTAIN × 5、FORT × 3、VILLAGE × 1、BALLISTA × 1、HOUSE × 1、GATE_0B × 1。

**红方 23 人**　战士×9、佣兵×7、弓手×3、萨满×2、德鲁伊×1、狂战士×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 1 | 佣兵×1 |
| 东北 | 8 | 战士×5、佣兵×2、弓手×1 |
| 西南 | 3 | 弓手×2、佣兵×1 |
| 东南 | 11 | 战士×4、佣兵×3、萨满×2、德鲁伊×1、狂战士×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_106 / 部署出击队 | — |
| T4 绿 | 绿1 GEESE (18,12) | — |
| T4 红 | 红1 海盗×1 (0,16) | — |
| 困难 T5 红 | 红1 海盗×1 (0,16) | — |
| T6 红 | 含分支 · 红1 山贼×1 (18,31) | — |
| T6 红 | 红1 海盗×1 (0,16) | — |
| T7 红 | 红1 海盗×1 (0,16) | — |
| 困难 T8 红 | 红1 海盗×1 (0,16) | — |
| T9 红 | 红1 海盗×1 (0,16) | — |
| T10 红 | 红1 海盗×1 (0,16) | — |
| 困难 T11 红 | 红1 海盗×1 (0,16) | — |
| T12 红 | 红1 海盗×1 (0,16) | — |
| T13–18 红 | 红2 战士×2 (9,31) (11,31) | — |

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
| LILINA → GONZALEZ | 转阵营 GONZALEZ,BLUE | FLAG_CHAPTER10A_6 |
| ROY → GEESE | 转阵营 GEESE,BLUE | FLAG_CHAPTER10A_7 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (18,17) 访问 | 获得 SWORDREAVER | FLAG_CHAPTER10A_8 |
| (18,16) 破坏 | — | FLAG_CHAPTER10A_8 |
| (17,19) 访问 | 见关联事件文件 | — |
| (18,29) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter10_a.c](../../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch10a.c](../../../../gameinfo/chapterinfo/events/ch10a.c)

底图 `MapTsa_Ch10a`，地形 `MapAsset05_TsaConf`，变化表 `MapChange_Ch10a`。

</details>

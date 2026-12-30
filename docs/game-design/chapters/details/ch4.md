# 第 4 章 · 沿岸接应

[章节总览](../README.md) · `CHAPTER_4` · 30×17

**目标**　制压 (3,8)

**去向**　5

**玩法重点**　迫使玩家为一名未来的说客保留安全通道。

![我方推进、敌军部署与关键登场点](../images/ch4-play.png)

[放大玩法图](../images/ch4-play.png) · [地形白模](../images/ch4-grid.png) · [无标记底图](../images/ch4-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 北路接人**　让罗伊向西迎接克拉莉奈，别让强力反击者先堵在鲁特加出现的位置。

**紫红线 · 南岸护村**　派一骑带步兵去南面补给和访村。海盗从东南来，回程注意后方。

**转入攻城**　T6 让克拉莉奈接近鲁特加。招募后再把北队推向城门，南队从下方靠拢。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset01_Img1` · `MapAsset01_TsaConf` |
| 部署基数 | 蓝方 14 位，红方 16 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 东北 (23,3) 是骑兵展开区。
- 西侧 (5,5) 至 (6,8) 很快会从交战区变为交谈区。
- 南岸 (8,15) 的村庄与补给吸走能迅速回防的人。

## 节奏与取舍

T3 绿方克拉莉奈出现。T4 海盗先来，T6 又与鲁特加同回合。把全部机动兵送南岸会错过北面的接触机会。

开场纳西恩退场，守将由 (2,9) 移到 (3,8)。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T4、T6、T8 | 敌军 | (29,15) (23,16) |
| B | T3 | 友军 | (5,5) |
| C | T6 | 敌军 | (5,7) (7,7) (6,7) (6,8) |

## 我方出发位置

**出击位**　罗伊 (23,3) (22,3) (21,2) (21,4) (20,3) (23,2) (23,7) (24,6) (24,8) (23,9) (23,4) (24,7) (25,7) (24,3)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　比较前卫停在 (6,8) 外一格与直接占住附近道路，记录克拉莉奈能否安全发起两次对话。
2. **设计取舍**　南岸的收益值得让一名骑兵离开接应队多久？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Chapter4_Blue | 14 |
| U02 | 初始表 | Chapter4_NarcianOnly | 1 |
| U03 | T1 蓝 | Chapter4_Red | 17 |
| U04 | T4 红、T6 红、T8 红、困难 T4 红、困难 T6 红、困难 T8–10 红 | Chapter4_Pirates | 2 |
| U05 | T3 绿 | Chapter4_Clarine | 1 |
| U06 | T6 红 | Chapter4_RutgerSquad | 4 |
| U07 | 困难 T11 红 | Chapter4_CavalierReinforcements | 4 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 3 | (23,3) | (23,3) | RAPIER, IRONSWORD, VULNERARY | 0 |
| U01-2 | MARCUS | 圣骑士 2 | (22,3) | (22,3) | SILVERLANCE, IRONSWORD | 0 |
| U01-3 | ALEN | 骑士 5 | (21,2) | (21,2) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-4 | LANCE | 骑士 3 | (21,4) | (21,4) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-5 | BORS | 重甲兵 4 | (20,3) | (20,3) | IRONLANCE, JAVELIN | 0 |
| U01-6 | WOLT | 弓手 3 | (23,2) | (23,2) | IRONBOW, VULNERARY | 0 |
| U01-7 | DIECK | 佣兵 6 | (23,7) | (23,7) | IRONBLADE, IRONSWORD, ARMORSLAYER | 0 |
| U01-8 | WARD | 战士 5 | (24,6) | (24,6) | IRONAXE, HAMMER | 0 |
| U01-9 | LOT | 战士 3 | (24,8) | (24,8) | STEELAXE, HANDAXE | 0 |
| U01-10 | SHANNA | 天马骑士 2 | (23,9) | (23,9) | SLIMLANCE, VULNERARY | 0 |
| U01-11 | ELEN | 修女 3 | (23,4) | (23,4) | HEALSTAFF, VULNERARY | 0 |
| U01-12 | CHAD | 盗贼 1 | (24,7) | (24,7) | IRONSWORD, LOCKPICK | 0 |
| U01-13 | LUGH | 魔法师 2 | (25,7) | (25,7) | FIRE, VULNERARY | 0 |
| U01-14 | MERLINUS | 输送队 1 | (24,3) | (24,3) | 0 | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | NARCIAN | 龙骑将 1 | (18,10) | (18,10) | SILVERLANCE, JAVELIN | 03, 03 |
| U03-1 | NARCIAN | 龙骑将 1 | (3,8) | (3,8) | SILVERLANCE, JAVELIN | 03, 03 |
| U03-2 | UNKNOWN_4D | 骑士 10 | (2,9) | (2,9) | STEELSWORD, JAVELIN | 03, 03, 0x01, 0x20 |
| U03-3 | CHAPTER4_LAUS | 骑士 4 | (1,5) | (1,5) | IRONSWORD | 07, 07, 0x01, 0x00 |
| U03-4 | CHAPTER4_LAUS | 弓手 5 | (0,6) | (0,6) | IRONBOW | 07, 03, 0x01, 0x00 |
| U03-5 | CHAPTER4_LAUS | 骑士 3 | (5,10) | (3,10) | IRONLANCE | 07, 01, 0x01, 0x00 |
| U03-6 | CHAPTER4_LAUS | 骑士 3 | (5,11) | (3,11) | IRONLANCE | 07, 01, 0x01, 0x00 |
| U03-7 | CHAPTER4_LAUS | 骑士 3 | (1,10) | (0,10) | IRONSWORD | 07, 01, 0x01, 0x00 |
| U03-8 | CHAPTER4_LAUS | 骑士 5 | (1,11) | (0,11) | IRONLANCE | 07, 07, 0x01, 0x00 |
| U03-9 | CHAPTER4_LAUS | 骑士 3 | (6,10) | (6,10) | IRONSWORD | 07, 03, 0x01, 0x00 |
| U03-10 | CHAPTER4_LAUS | 骑士 3 | (6,11) | (6,11) | IRONLANCE | 07, 03, 0x01, 0x00 |
| U03-11 | CHAPTER4_LAUS | 骑士 2 | (15,7) | (12,8) | IRONLANCE | 07, 01, 0x01, 0x00 |
| U03-12 | CHAPTER4_LAUS | 骑士 2 | (17,6) | (14,7) | IRONLANCE | 07, 01, 0x01, 0x00 |
| U03-13 | CHAPTER4_LAUS | 骑士 2 | (15,4) | (13,2) | IRONSWORD | 07, 01, 0x01, 0x00 |
| U03-14 | CHAPTER4_LAUS | 弓手 5 | (8,12) | (1,12) | IRONBOW | 07, 07, 0x01, 0x00 |
| U03-15 | CHAPTER4_LAUS | 弓手 4 | (5,8) | (4,9) | IRONBOW | 07, 07, 0x01, 0x00 |
| U03-16 | CHAPTER4_LAUS | 游牧民 1 | (3,10) | (1,9) | IRONBOW | 07, 01, 0x01, 0x00 |
| U03-17 | CHAPTER4_LAUS | 游牧民 1 | (16,6) | (13,7) | IRONBOW | 07, 03, 0x01, 0x00 |
| U04-1 | CHAPTER4_PIRATE | 海盗 4 | (29,15) | (29,15) | IRONAXE | 07, 04, 0x04, 0x00 |
| U04-2 | CHAPTER4_PIRATE | 海盗 3 | (23,16) | (23,16) | HANDAXE | 07, 04, 0x04, 0x00 |
| U06-1 | CHAPTER4_LAUS | 战士 3 | (3,9) | (5,7) | IRONAXE, VULNERARY | 07, 01, 0x04, 0x00 |
| U06-2 | CHAPTER4_LAUS | 战士 2 | (3,9) | (7,7) | IRONAXE, VULNERARY | 07, 01, 0x04, 0x00 |
| U06-3 | CHAPTER4_LAUS | 弓手 2 | (3,9) | (6,7) | IRONBOW, VULNERARY | 07, 01, 0x04, 0x00 |
| U06-4 | RUTGER | 剑士 4 | (3,9) | (6,8) | KILLINGEDGE | 07, 01, 0x01, 0x00 |
| U07-1 | CHAPTER4_LAUS | 骑士 4 | (29,5) | (28,5) | IRONLANCE | 00, 00, 0x02, 0x00 |
| U07-2 | CHAPTER4_LAUS | 骑士 4 | (29,6) | (28,6) | IRONLANCE, JAVELIN | 00, 00, 0x02, 0x00 |
| U07-3 | CHAPTER4_LAUS | 骑士 4 | (29,7) | (28,7) | IRONLANCE | 00, 00, 0x02, 0x00 |
| U07-4 | CHAPTER4_LAUS | 骑士 4 | (29,8) | (28,8) | IRONLANCE | 00, 00, 0x02, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U05-1 | CLARINE | 神官骑士 1 | (3,6) | (5,5) | HEALSTAFF, VULNERARY | 06, 0B, 0x01, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 移动 | NARCIAN 3 8 |
| T1 蓝 | 退场 | NARCIAN |
| T1 蓝 | 移动 | NARCIAN 13 -1 |
| T1 蓝 | 退场 | NARCIAN |
| T1 蓝 | 移动 | UNKNOWN_4D 3 8 |

</details>

<details>
<summary>地图变化 · 6 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (7,13) | 3×3 | (8,15) 访问、(8,14) 破坏 |
| 1 | (10,2) | 3×3 | (11,4) 访问、(11,3) 破坏 |
| 2 | (26,0) | 3×3 | (27,2) 访问、(27,1) 破坏 |
| 3 | (8,15) | 1×1 | (8,15) 访问 |
| 4 | (11,4) | 1×1 | (11,4) 访问 |
| 5 | (27,2) | 1×1 | (27,2) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch4-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 279、SEA × 61、PEAK × 50、CLIFF × 40、TILE_2E × 24、FOREST × 17、RIVER × 15、TILE_2C × 8、HOUSE × 3、VILLAGE × 3、BRIDGE × 3、MOUNTAIN × 2、FORT × 2、GATE_0B × 1、ARMORY × 1、VENDOR × 1。

**红方 16 人**　骑士×11、弓手×3、游牧民×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 7 | 骑士×5、弓手×1、游牧民×1 |
| 西南 | 9 | 骑士×6、弓手×2、游牧民×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 移动 NARCIAN,3,8 / 退场 NARCIAN / 红17 骑士×11、弓手×3、游牧民×2、龙骑将×1 / 移动 NARCIAN,13,-1 / 移动 UNKNOWN_4D,3,8 / 部署出击队 | — |
| T2 绿 | 见关联事件文件 | — |
| T3 绿 | 绿1 CLARINE (5,5) | — |
| T4 红 | 红2 海盗×2 (29,15) (23,16) | — |
| 困难 T4 红 | 红2 海盗×2 (29,15) (23,16) | — |
| T5 红 | 含分支 | — |
| T6 红 | 红2 海盗×2 (29,15) (23,16) | — |
| T6 红 | 含分支 · 红4 战士×2、弓手×1、剑士×1 (5,7) (7,7) (6,7) (6,8) | — |
| 困难 T6 红 | 红2 海盗×2 (29,15) (23,16) | — |
| T8 红 | 红2 海盗×2 (29,15) (23,16) | — |
| 困难 T8–10 红 | 红2 海盗×2 (29,15) (23,16) | — |
| 困难 T11 红 | 红4 骑士×4 (28,5) (28,6) (28,7) (28,8) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_CHAPTER4_CLARINE | 调用 RefreshClarine | FLAG_CHAPTER4_REFRESHCLARINE |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| CLARINE → ROY | 转阵营 CLARINE,BLUE | FLAG_CHAPTER4_CLARINE |
| CLARINE → RUTGER | 转阵营 RUTGER,BLUE | FLAG_CHAPTER4_RUTGER |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (13,15) 道具店 | `ShopItems_Chapter4_Vendor` | — |
| (11,14) 武器店 | `ShopItems_Chapter4_Armory` | — |
| (27,2) 访问 | 获得 DOORKEY | FLAG_CHAPTER4_VILLAGEC |
| (27,1) 破坏 | — | FLAG_CHAPTER4_VILLAGEC |
| (11,4) 访问 | 获得 STEELBLADE | FLAG_CHAPTER4_VILLAGEB |
| (11,3) 破坏 | — | FLAG_CHAPTER4_VILLAGEB |
| (8,15) 访问 | 获得 SERAPHROBE | FLAG_CHAPTER4_VILLAGEA |
| (8,14) 破坏 | — | FLAG_CHAPTER4_VILLAGEA |
| (24,1) 访问 | 见关联事件文件 | — |
| (13,3) 访问 | 见关联事件文件 | — |
| (9,5) 访问 | 见关联事件文件 | — |
| (3,8) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter4.c](../../../../gameinfo/chapterinfo/event_scripts/chapter4.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch4.c](../../../../gameinfo/chapterinfo/events/ch4.c)

底图 `MapTsa_Ch4`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch4`。

</details>

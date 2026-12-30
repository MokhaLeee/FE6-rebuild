# 第 3 章 · 孤儿院与城内推进

[章节总览](../README.md) · `CHAPTER_3` · 25×22

**目标**　制压 (19,4)

**去向**　4

**玩法重点**　把招募新法师的收益与东面的骑兵压力绑在一起。

![我方推进、敌军部署与关键登场点](../images/ch3-play.png)

[放大玩法图](../images/ch3-play.png) · [地形白模](../images/ch3-grid.png) · [无标记底图](../images/ch3-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 接应卢**　查德随西队向北，访问西北孤儿院。先处理路边士兵再把卢带回前线。

**紫红线 · 东队开箱**　从东面接近两只宝箱前，给开锁者安排护卫。取得卢后东边还会来骑兵。

**破甲进城**　用卢的魔法削弱重甲，给罗伊腾出靠近王座的格子。不要追着过场单位走。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset02_Img` · `MapAsset02_TsaConf` |
| 部署基数 | 蓝方 12 位，红方 18 人，绿方 0 人 |
| 开场另行调用 | 蓝 CHAD (3,17)。按脚本分支取用。 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西南 (3,19) 到西北孤儿院是一条纵向支线。
- 东侧双箱 (20,11)、(22,12) 需要开锁者和护卫。
- 王座 (19,4) 在演出后才适合评估真正的守军。

## 节奏与取舍

访问 (3,3) 改变卢的状态，同时影响骑兵事件。T3 王座过场有退场者，困难 T5、10、15 又检查骑兵。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T3 | 敌军 | (21,5) (16,5) (22,5) |
| B | 孤儿院、T3 | 敌军 | (23,8) (23,9) |

## 我方出发位置

**出击位**　罗伊 (3,19) (1,19) (4,18) (2,18) (5,19) (2,20) (6,20) (4,20) (5,21) (3,21) (1,21) (0,20)

**开场另行加载**　CHAD (3,17)。具体位置还会受演出、剧情条件和队伍状态影响。

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　只改变访问时间，比较东队先开箱与先拦骑兵两条记录，不先移动宝箱。
2. **设计取舍**　是否需要在孤儿院对话中提示东面会有动静？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Chapter3_Blue | 12 |
| U02 | 初始表 | Chapter3_Red | 18 |
| U03 | T1 蓝 | Chapter3_Chad | 1 |
| U04 | T3 红 | Chapter3_ZephielSquad | 6 |
| U05 | T3 红、已置位 FLAG_CHAPTER3_GOTLUGH、困难 T5 红、困难 T10 红、困难 T15 红 | Chapter3_CavalierReinforcements | 2 |
| U06 | T2 蓝 | Chapter3_CutsceneBishop | 1 |
| U07 | T2 蓝 | Chapter3_CutsceneChildren | 3 |
| U08 | (3,3) 访问 | Chapter3_Lugh | 1 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 3 | (3,19) | (3,19) | RAPIER, IRONSWORD, VULNERARY | 0 |
| U01-2 | MARCUS | 圣骑士 1 | (1,19) | (1,19) | IRONLANCE | 0 |
| U01-3 | ALEN | 骑士 3 | (4,18) | (4,18) | IRONSWORD, IRONLANCE, VULNERARY | 0 |
| U01-4 | LANCE | 骑士 3 | (2,18) | (2,18) | IRONSWORD, JAVELIN, VULNERARY, IRONLANCE | 0 |
| U01-5 | BORS | 重甲兵 3 | (5,19) | (5,19) | SILVERLANCE, IRONLANCE, IRONLANCE | 0 |
| U01-6 | WOLT | 弓手 4 | (2,20) | (2,20) | IRONBOW, IRONBOW | 0 |
| U01-7 | DIECK | 佣兵 5 | (6,20) | (6,20) | IRONSWORD, IRONBLADE, ARMORSLAYER | 0 |
| U01-8 | WARD | 战士 2 | (4,20) | (4,20) | HANDAXE, IRONAXE, HAMMER, VULNERARY | 0 |
| U01-9 | LOT | 战士 3 | (5,21) | (5,21) | IRONAXE, STEELAXE | 0 |
| U01-10 | SHANNA | 天马骑士 1 | (3,21) | (3,21) | JAVELIN, SLIMLANCE, IRONLANCE | 0 |
| U01-11 | ELEN | 修女 2 | (1,21) | (1,21) | HEALSTAFF, VULNERARY, VULNERARY, VULNERARY | 0 |
| U01-12 | MERLINUS | 输送队 1 | (0,20) | (0,20) | 0 | 0 |
| U03-1 | CHAD | 盗贼 1 | (3,18) | (3,17) | IRONSWORD, LOCKPICK | 0 |
| U08-1 | LUGH | 魔法师 1 | (3,3) | (3,4) | FIRE, VULNERARY | 00, 00, 0x01, 0x00 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | CHAPTER3_BERN | 重甲兵 2 | (10,7) | (10,7) | IRONLANCE | 00, 03, 0x01, 0x00 |
| U02-2 | CHAPTER3_BERN | 重甲兵 3 | (15,12) | (15,12) | IRONLANCE | 00, 03, 0x01, 0x00 |
| U02-3 | CHAPTER3_BERN | 重甲兵 3 | (18,12) | (18,12) | IRONLANCE, JAVELIN, VULNERARY | 03, 03, 0x01, 0x00 |
| U02-4 | CHAPTER3_LANCER | 士兵 5 | (9,17) | (9,17) | JAVELIN | 00, 00, 0x11, 0x00 |
| U02-5 | CHAPTER3_LANCER | 士兵 5 | (11,17) | (11,17) | IRONLANCE | 00, 00, 0x11, 0x00 |
| U02-6 | CHAPTER3_LANCER | 士兵 5 | (14,11) | (14,11) | IRONLANCE | 00, 00, 0x11, 0x00 |
| U02-7 | CHAPTER3_LANCER | 士兵 5 | (13,4) | (13,4) | JAVELIN | 00, 00, 0x11, 0x00 |
| U02-8 | CHAPTER3_LANCER | 士兵 5 | (7,9) | (7,9) | IRONLANCE | 00, 00, 0x11, 0x00 |
| U02-9 | CHAPTER3_LANCER | 士兵 5 | (5,11) | (5,11) | IRONLANCE | 00, 03, 0x11, 0x00 |
| U02-10 | CHAPTER3_LANCER | 士兵 5 | (14,8) | (14,8) | IRONLANCE | 00, 03, 0x11, 0x00 |
| U02-11 | CHAPTER3_LANCER | 士兵 5 | (6,13) | (6,13) | IRONLANCE | 00, 00, 0x11, 0x00 |
| U02-12 | CHAPTER3_LANCER | 士兵 5 | (16,19) | (16,19) | IRONLANCE | 00, 00, 0x11, 0x00 |
| U02-13 | CHAPTER3_LANCER | 士兵 5 | (17,21) | (17,21) | IRONLANCE | 00, 00, 0x11, 0x00 |
| U02-14 | CHAPTER3_LANCER | 士兵 5 | (1,5) | (1,5) | IRONLANCE | 00, 00, 0x51, 0x00 |
| U02-15 | CHAPTER3_LANCER | 士兵 5 | (0,6) | (0,6) | JAVELIN | 00, 00, 0x51, 0x00 |
| U02-16 | CHAPTER3_BERN | 士兵 3 | (17,13) | (17,13) | IRONLANCE | 00, 00, 0x11, 0x00 |
| U02-17 | CHAPTER3_BERN | 弓手 2 | (2,4) | (2,4) | IRONBOW | 00, 03, 0x29, 0x00 |
| U02-18 | CHAPTER3_BERN | 弓手 2 | (9,13) | (9,13) | IRONBOW | 00, 03, 0x29, 0x00 |
| U04-1 | ZEPHIEL | 国王 8 | (19,4) | (19,4) | STEELLANCE, JAVELIN | 03, 03, 0x01, 0x00 |
| U04-2 | IDUNN | 萨满 4 | (18,5) | (18,5) | HANDAXE | 00, 00, 0x01, 0x00 |
| U04-3 | NARCIAN | 龙骑将 4 | (20,5) | (20,5) | IRONAXE | 00, 03, 0x01, 0x00 |
| U04-4 | UNKNOWN_4C | 重甲兵 7 | (21,5) | (21,5) | STEELLANCE, JAVELIN | 03, 03, 0x19, 0x20 |
| U04-5 | CHAPTER3_BERN | 战士 4 | (16,5) | (16,5) | HANDAXE | 00, 03, 0x19, 0x00 |
| U04-6 | CHAPTER3_BERN | 战士 4 | (22,5) | (22,5) | IRONAXE | 00, 03, 0x19, 0x00 |
| U05-1 | CHAPTER3_BERN | 骑士 1 | (24,8) | (23,8) | IRONSWORD | 00, 00, 0x01, 0x00 |
| U05-2 | CHAPTER3_BERN | 骑士 1 | (24,9) | (23,9) | JAVELIN | 00, 00, 0x01, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U06-1 | UNKNOWN_56 | 主教 1 | (3,3) | (5,4) | 0 | 00, 00, 0x01, 0x00 |
| U07-1 | CATH | 儿童 1 | (3,3) | (4,4) | 0 | 0 |
| U07-2 | RAIGH | 儿童 1 | (3,3) | (4,5) | 0 | 0 |
| U07-3 | LILINA | 儿童 1 | (3,3) | (3,4) | 0 | 00, 00, 0x01, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T3 红 | 移动 | NARCIAN 19 5 |
| T3 红 | 移动 | NARCIAN 20 5 |
| T3 红 | 移动 | ZEPHIEL 19 5 |
| T3 红 | 移动 | ZEPHIEL 25 8 |
| T3 红 | 移动 | IDUNN 25 8 |
| T3 红 | 退场 | ZEPHIEL |
| T3 红 | 退场 | IDUNN |
| T3 红 | 移动 | NARCIAN 19 4 |
| T3 红 | 移动 | UNKNOWN_4C 19 5 |
| T3 红 | 移动 | UNKNOWN_4C 18 5 |
| T3 红 | 移动 | NARCIAN 25 9 |
| T3 红 | 退场 | NARCIAN |
| T3 红 | 移动 | UNKNOWN_4C 19 4 |
| T3 红 | 按格移动 | (16,5) → (17,4) |
| T3 红 | 按格移动 | (22,5) → (21,4) |
| T2 蓝 | 移动 | UNKNOWN_56 5 -1 |
| T2 蓝 | 移动 | CATH 5 -1 |
| T2 蓝 | 移动 | RAIGH 6 -1 |
| T2 蓝 | 移动 | LILINA 4 -1 |
| T2 蓝 | 退场 | UNKNOWN_56 |
| T2 蓝 | 退场 | CATH |
| T2 蓝 | 退场 | RAIGH |
| T2 蓝 | 退场 | LILINA |

</details>

<details>
<summary>地图变化 · 7 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (2,2) | 3×2 | (3,3) 访问、(3,2) 破坏 |
| 1 | (18,18) | 3×2 | (19,19) 访问、(19,18) 破坏 |
| 2 | (3,3) | 1×1 | (3,3) 访问 |
| 3 | (19,19) | 1×1 | (19,19) 访问 |
| 4 | (20,11) | 1×1 | (20,11) 宝箱 |
| 5 | (22,12) | 1×1 | (22,12) 宝箱 |
| 6 | (15,2) | 9×5 | (19,4) 制压 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch3-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 220、WALL × 110、FLOOR_17 × 101、ROAD × 39、ROOF × 34、FOREST × 21、TILE_2E × 10、STAIRS × 8、DOOR × 3、VILLAGE × 2、CHEST × 2。

**红方 18 人**　士兵×13、重甲兵×3、弓手×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 士兵×3、重甲兵×1、弓手×1 |
| 东北 | 2 | 士兵×2 |
| 西南 | 5 | 士兵×4、弓手×1 |
| 东南 | 6 | 士兵×4、重甲兵×2 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 部署出击队 / 蓝1 CHAD (3,17) | — |
| T2 蓝 | 绿1 UNKNOWN_56 (5,4) / 绿3 CATH、RAIGH、LILINA (4,4) (4,5) (3,4) / 移动 UNKNOWN_56,5,-1 / 移动 CATH,5,-1 / 移动 RAIGH,6,-1 / 移动 LILINA,4,-1 / 退场 UNKNOWN_56 / 退场 CATH / 退场 RAIGH / 退场 LILINA | FLAG_CHAPTER3_ORPHANAGECUTSCENE |
| T3 红 | 改格 19,4 / 红6 战士×2、国王×1、萨满×1、龙骑将×1、重甲兵×1 (19,4) (18,5) (20,5) (21,5) (16,5) (22,5) / 移动 NARCIAN,19,5 / 移动 NARCIAN,20,5 / 移动 ZEPHIEL,19,5 / 移动 ZEPHIEL,25,8 / 移动 IDUNN,25,8 / 退场 ZEPHIEL / 退场 IDUNN / 移动 NARCIAN,19,4 / 移动 UNKNOWN_4C,19,5 / 移动 UNKNOWN_4C,18,5 / 移动 NARCIAN,25,9 / 退场 NARCIAN / 移动 UNKNOWN_4C,19,4 / 红2 骑士×2 (23,8) (23,9) | — |
| 困难 T5 红 | 红2 骑士×2 (23,8) (23,9) | — |
| 困难 T10 红 | 红2 骑士×2 (23,8) (23,9) | — |
| 困难 T15 红 | 红2 骑士×2 (23,8) (23,9) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_CHAPTER3_GOTLUGH | 红2 骑士×2 (23,8) (23,9) | FLAG_CHAPTER3_CAVALIERSPOSTLUGH |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| CHAD → LUGH | 见关联事件文件 | FLAG_CHAPTER3_CHADLUGHTALK |
| LUGH → CHAD | 见关联事件文件 | FLAG_CHAPTER3_CHADLUGHTALK |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (3,3) 访问 | 含分支 · 置位 FLAG_CHAPTER3_CHADLUGHTALK / 蓝1 LUGH (3,4) | FLAG_CHAPTER3_GOTLUGH |
| (3,2) 破坏 | — | FLAG_CHAPTER3_GOTLUGH |
| (19,19) 访问 | 获得 MENDSTAFF | — |
| (19,18) 破坏 | — | — |
| (20,11) 宝箱 | HALBERD | — |
| (22,12) 宝箱 | GOLD × 3000 | — |
| (19,4) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter3.c](../../../../gameinfo/chapterinfo/event_scripts/chapter3.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch3.c](../../../../gameinfo/chapterinfo/events/ch3.c)

底图 `MapTsa_Ch3`，地形 `MapAsset02_TsaConf`，变化表 `MapChange_Ch3`。

</details>

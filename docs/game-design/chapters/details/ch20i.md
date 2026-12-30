# 第 20I 章 · 折向西南的救援

[章节总览](../README.md) · `CHAPTER_20_I` · 32×26

**目标**　制压 (3,19)

**去向**　25 回合内且朱诺、泽洛特均为蓝军 → 20XI，否则 21

**玩法重点**　让救人、护送与取宝在有限的室内通道里争夺通行顺序。

![我方推进、敌军部署与关键登场点](../images/ch20i-play.png)

[放大玩法图](../images/ch20i-play.png) · [地形白模](../images/ch20i-grid.png) · [无标记底图](../images/ch20i-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 西进找朱诺**　把夏妮、缇特或泽洛特编入西队，先接触朱诺，再清理通往西南的守军。

**紫红线 · 中厅护平民**　带护卫进入青框，处理平民周围的敌人。开锁者跟进中南宝库，别占住撤离的门口。

**T25 前制压**　西队到王座后等朱诺加入，确认泽洛特仍在队中。宝库落后时优先保外传。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 下雪，无初始雾 |
| 图集与配置 | `MapAsset10_Img` · `MapAsset10_TsaConf` |
| 部署基数 | 蓝方 13 位，红方 32 人，绿方 6 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 北边 (19,1) 到朱诺 (9,7) 需要说客随队。
- 中厅 (8,10) 至 (18,14) 的触发区会被抢箱队经过。
- 西南 (3,19) 是主队汇合点，东侧宝库离它较远。

## 节奏与取舍

T10 盗贼登场，T11–14 和 T15–18 两批追兵衔接。T26 转为暴风雪，同时错过外传。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T10 | 敌军 | (30,20) (13,0) (14,0) |
| B | T15–18 | 敌军 | (31,19) (31,20) |
| C | T11–14 | 敌军 | (29,0) (30,0) (31,0) |

## 我方出发位置

**出击位**　罗伊 (19,1) (16,0) (17,1) (19,3) (21,3) (16,4) (22,4) (22,0) (21,1) (20,2) (18,2) (17,3) (19,0)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　对比先接朱诺和先过中厅，记录平民通路被友军堵住的回合以及 T25 前可取的箱数。
2. **设计取舍**　护送成功与外传条件要不要在提示中分开说明？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_0867FE94 | 13 |
| U02 | 初始表 | Unk_0867FF74 | 38 |
| U03 | T10 红 | Unk_08680254 | 1 |
| U04 | T10 红 | Unk_08680274 | 2 |
| U05 | T15–18 红、困难 T11–14 红 | Unk_086801E4 | 2 |
| U06 | T11–14 红、困难 T15–18 红 | Unk_08680214 | 3 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 20 | (19,1) | (19,1) | RAPIER, IRONSWORD, DOORKEY, ARMORSLAYER | 0 |
| U01-2 | MARCUS | 圣骑士 16 | (16,0) | (16,0) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | LANCE | 骑士 20 | (17,1) | (17,1) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-4 | BORS | 重甲兵 18 | (19,3) | (19,3) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-5 | MELADY | 龙骑士 15 | (21,3) | (21,3) | STEELLANCE, JAVELIN, IRONLANCE, VULNERARY | 0 |
| U01-6 | ECHIDNA | 勇者 8 | (16,4) | (16,4) | BRAVEAXE, IRONSWORD, IRONBLADE, STEELSWORD | 0 |
| U01-7 | BARTRE | 勇士 5 | (22,4) | (22,4) | STEELAXE, IRONAXE, HANDAXE | 0 |
| U01-8 | HUGH | 魔法师 20 | (22,0) | (22,0) | FIRE, AIRCALIBUR, ELFIRE, THUNDER | 0 |
| U01-9 | CHAD | 盗贼 20 | (21,1) | (21,1) | IRONSWORD, LOCKPICK | 0 |
| U01-10 | IGRENE | 狙击手 7 | (20,2) | (20,2) | IRONBOW, SILVERBOW, VULNERARY, STEELBOW | 0 |
| U01-11 | CECILIA | 女武神 8 | (18,2) | (18,2) | ELFIRE, THUNDER, HEALSTAFF, VULNERARY | 0 |
| U01-12 | THEA | 天马骑士 20 | (17,3) | (17,3) | BRAVELANCE, STEELLANCE, JAVELIN, IRONLANCE | 0 |
| U01-13 | MERLINUS | 输送队 1 | (19,0) | (19,0) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_61 | 将军 10 | (3,19) | (3,19) | SPEAR, REDGEM | 03, 03, 0x00, 0x20 |
| U02-2 | UNKNOWN_9C | 重甲兵 20 | (7,18) | (7,18) | HORSESLAYER | 03, 03, 0x38, 0x00 |
| U02-3 | UNKNOWN_9C | 重甲兵 20 | (15,10) | (15,10) | HORSESLAYER | 00, 03, 0x38, 0x00 |
| U02-4 | UNKNOWN_9C | 重甲兵 19 | (12,21) | (12,21) | AXEREAVER | 00, 03 |
| U02-5 | UNKNOWN_9C | 重甲兵 19 | (21,15) | (21,15) | AXEREAVER | 00, 03 |
| U02-6 | UNKNOWN_9C | 佣兵 18 | (14,12) | (14,12) | ARMORSLAYER | 00, 00, 0x30, 0x00 |
| U02-7 | UNKNOWN_9C | 佣兵 18 | (16,12) | (16,12) | ARMORSLAYER | 00, 00, 0x30, 0x00 |
| U02-8 | UNKNOWN_9C | 佣兵 19 | (9,14) | (9,14) | KILLINGEDGE | 00, 03 |
| U02-9 | UNKNOWN_9C | 佣兵 18 | (22,12) | (22,12) | LANCEREAVER | 00, 03 |
| U02-10 | UNKNOWN_9C | 佣兵 19 | (22,14) | (22,14) | KILLINGEDGE | 03, 03 |
| U02-11 | UNKNOWN_9C | 佣兵 18 | (9,2) | (9,2) | STEELSWORD | 00, 00, 0x08, 0x00 |
| U02-12 | UNKNOWN_9C | 佣兵 18 | (7,3) | (7,3) | STEELSWORD | 00, 00, 0x08, 0x00 |
| U02-13 | UNKNOWN_9C | 佣兵 18 | (28,7) | (28,7) | STEELSWORD | 0 |
| U02-14 | UNKNOWN_9C | 勇者 7 | (22,16) | (22,16) | IRONBLADE | 00, 03 |
| U02-15 | UNKNOWN_9C | 勇者 7 | (15,13) | (15,13) | LIGHTBRAND | 00, 00, 0x08, 0x00 |
| U02-16 | UNKNOWN_9C | 狙击手 8 | (18,11) | (18,11) | LONGBOW | 00, 03, 0x28, 0x00 |
| U02-17 | UNKNOWN_9C | 狙击手 8 | (22,21) | (22,21) | LONGBOW | 00, 06, 0x28, 0x00 |
| U02-18 | UNKNOWN_9C | 狙击手 8 | (8,20) | (8,20) | KILLERBOW | 00, 03 |
| U02-19 | UNKNOWN_9C | 德鲁伊 6 | (14,14) | (14,14) | NOSFERATU | 00, 00, 0x08, 0x00 |
| U02-20 | UNKNOWN_9C | 德鲁伊 6 | (16,14) | (16,14) | FLUX, SLEEPSTAFF, REDGEM | 00, 00, 0x08, 0x00 |
| U02-21 | UNKNOWN_9C | 德鲁伊 6 | (23,15) | (23,15) | FLUX, SLEEPSTAFF | 00, 03 |
| U02-22 | UNKNOWN_9C | 德鲁伊 6 | (1,20) | (1,20) | NOSFERATU, BERSERKSTAFF | 03, 03 |
| U02-23 | UNKNOWN_9C | 战士 20 | (14,9) | (14,9) | STEELAXE, HANDAXE | 00, 00, 0x08, 0x00 |
| U02-24 | UNKNOWN_9C | 战士 20 | (16,9) | (16,9) | SWORDREAVER, VULNERARY | 00, 00, 0x08, 0x00 |
| U02-25 | UNKNOWN_9C | 战士 18 | (20,11) | (20,11) | STEELAXE, HANDAXE | 00, 03 |
| U02-26 | UNKNOWN_9C | 战士 19 | (23,11) | (23,11) | SWORDREAVER, VULNERARY | 00, 03 |
| U02-27 | UNKNOWN_9C | 主教 7 | (15,16) | (15,16) | LIGHTNING, PURGE, PHYSICSTAFF | 0E, 03, 0x08, 0x20 |
| U02-28 | UNKNOWN_9C | 主教 7 | (12,14) | (12,14) | LIGHTNING, MENDSTAFF | 00, 03 |
| U02-29 | UNKNOWN_9C | 主教 7 | (24,19) | (24,19) | LIGHTNING, MENDSTAFF | 00, 06 |
| U02-30 | UNKNOWN_AD | 弓手 18 | (3,15) | (3,15) | KILLERBOW, ELYSIANWHIP | 03, 03, 0x28, 0x20 |
| U02-31 | UNKNOWN_AD | 弓手 18 | (17,25) | (17,25) | STEELBOW | 03, 03, 0x28, 0x20 |
| U02-32 | UNKNOWN_AD | 弓手 18 | (28,12) | (28,12) | STEELBOW | 03, 03, 0x28, 0x20 |
| U03-1 | CATH | 盗贼 5 | (31,20) | (30,20) | IRONSWORD, LOCKPICK, VULNERARY | 06, 05, 0x1B, 0x00 |
| U04-1 | UNKNOWN_9E | 盗贼 20 | (13,0) | (13,0) | IRONSWORD, LOCKPICK | 06, 05, 0x18, 0x00 |
| U04-2 | UNKNOWN_9E | 盗贼 20 | (14,0) | (14,0) | IRONSWORD, LOCKPICK | 06, 05, 0x18, 0x00 |
| U05-1 | UNKNOWN_9C | 佣兵 18 | (31,19) | (31,19) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U05-2 | UNKNOWN_9C | 佣兵 18 | (31,20) | (31,20) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U06-1 | UNKNOWN_9C | 战士 20 | (29,0) | (29,0) | STEELAXE | 00, 00, 0x09, 0x00 |
| U06-2 | UNKNOWN_9C | 战士 20 | (30,0) | (30,0) | STEELAXE | 00, 00, 0x09, 0x00 |
| U06-3 | UNKNOWN_9C | 战士 20 | (31,0) | (31,0) | STEELAXE | 00, 00, 0x09, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-33 | JUNO | 隼骑士 9 | (9,7) | (9,7) | 0 | 03, 03, 0x10, 0x00 |
| U02-34 | UNKNOWN_9D | 平民 10 | (7,7) | (7,7) | 0 | 03, 0C, 0x10, 0x00 |
| U02-35 | UNKNOWN_CE | 平民 10 | (6,6) | (6,6) | 0 | 03, 0C, 0x10, 0x00 |
| U02-36 | UNKNOWN_9D | 平民 10 | (10,6) | (10,6) | 0 | 03, 0C, 0x10, 0x00 |
| U02-37 | UNKNOWN_CE | 平民 10 | (8,6) | (8,6) | 0 | 03, 0C, 0x10, 0x00 |
| U02-38 | UNKNOWN_9D | 平民 10 | (9,6) | (9,6) | 0 | 03, 0C, 0x10, 0x00 |

</details>

<details>
<summary>地图变化 · 15 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (2,10) | 1×1 | (2,10) 宝箱 |
| 1 | (3,11) | 1×1 | (3,11) 宝箱 |
| 2 | (4,11) | 1×1 | (4,11) 宝箱 |
| 3 | (5,10) | 1×1 | (5,10) 宝箱 |
| 4 | (12,16) | 1×1 | (12,16) 宝箱 |
| 5 | (15,16) | 1×1 | (15,16) 宝箱 |
| 6 | (17,16) | 1×1 | (17,16) 宝箱 |
| 7 | (16,18) | 1×1 | (16,18) 宝箱 |
| 8 | (9,8) | 1×1 | (9,8) 门 |
| 9 | (7,10) | 1×3 | (7,11) 门 |
| 10 | (7,17) | 1×1 | (7,17) 门 |
| 11 | (12,15) | 3×1 | — |
| 12 | (15,20) | 2×2 | — |
| 13 | (17,20) | 3×2 | (18,20) 门 |
| 14 | (21,18) | 2×1 | (22,18) 门 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch20i-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　FLOOR_17 × 256、WALL × 225、PLAINS × 217、PEAK × 76、CLIFF × 23、GLACIER × 10、CHEST × 8、DOOR × 5、LONGBALLISTA × 2、WALL_BREAKABLE × 2、MOUNTAIN × 2、ARMORY × 1、VENDOR × 1、ARENA_08 × 1、STAIRS × 1、KILLERBALLISTA × 1、THRONE × 1。

**红方 32 人**　佣兵×8、重甲兵×4、德鲁伊×4、战士×4、狙击手×3、主教×3、弓手×3、勇者×2、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 佣兵×3、重甲兵×1、战士×1 |
| 东北 | 8 | 佣兵×3、战士×3、狙击手×1、弓手×1 |
| 西南 | 11 | 重甲兵×2、德鲁伊×2、主教×2、将军×1、佣兵×1、勇者×1、狙击手×1、弓手×1 |
| 东南 | 8 | 德鲁伊×2、重甲兵×1、佣兵×1、勇者×1、狙击手×1、主教×1、弓手×1 |

**绿方 6 人**　平民×5、隼骑士×1

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 置位 FLAG_CHAPTER20I_10 / 置位 FLAG_CHAPTER20I_7 / 置位 FLAG_CHAPTER20I_8 / 置位 FLAG_CHAPTER20I_9 / 部署出击队 | — |
| T10 红 | 含分支 · 红1 盗贼×1 (30,20) / 红2 盗贼×2 (13,0) (14,0) | — |
| T11–14 红 | 红3 战士×3 (29,0) (30,0) (31,0) | — |
| 困难 T11–14 红 | 红2 佣兵×2 (31,19) (31,20) | — |
| T15–18 红 | 红2 佣兵×2 (31,19) (31,20) | — |
| 困难 T15–18 红 | 红3 战士×3 (29,0) (30,0) (31,0) | — |
| T26 蓝 | 见关联事件文件 | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |
| (8,10) 至 (18,14) | 含分支 · 检查 IsBluePhase / 改 AI 20,11,AI_A_00,AI_B_00,0 / 改 AI 23,11,AI_A_00,AI_B_00,0 / 改 AI 22,12,AI_A_00,AI_B_00,0 / 改 AI 22,14,AI_A_00,AI_B_00,0 / 改 AI 21,15,AI_A_00,AI_B_00,0 / 改 AI 22,16,AI_A_00,AI_B_00,0 | FLAG_CHAPTER20I_5 |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| SHANNA → JUNO | 转阵营 JUNO,BLUE | FLAG_CHAPTER20I_6 |
| THEA → JUNO | 转阵营 JUNO,BLUE | FLAG_CHAPTER20I_6 |
| ZELOT → JUNO | 转阵营 JUNO,BLUE | FLAG_CHAPTER20I_6 |
| ROY → CATH | 含分支 · AI CATH,AI_A_06,AI_B_0C,0 / 置位 FLAG_103 / 置位 FLAG_104 / 转阵营 CATH,BLUE / 置位 FLAG_105 | FLAG_CHAPTER20I_10 |
| SHANNA → JUNO | 见关联事件文件 | FLAG_CHAPTER20I_7 |
| JUNO → SHANNA | 见关联事件文件 | FLAG_CHAPTER20I_7 |
| THEA → JUNO | 见关联事件文件 | FLAG_CHAPTER20I_8 |
| JUNO → THEA | 见关联事件文件 | FLAG_CHAPTER20I_8 |
| ZELOT → JUNO | 见关联事件文件 | FLAG_CHAPTER20I_9 |
| JUNO → ZELOT | 见关联事件文件 | FLAG_CHAPTER20I_9 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (8,0) 武器店 | `ShopItems_Unk_0866A96A` | — |
| (5,1) 道具店 | `ShopItems_Unk_0866A98A` | — |
| (2,10) 宝箱 | SPEEDWING | — |
| (3,11) 宝箱 | AXEREAVER | — |
| (4,11) 宝箱 | LONGBOW | — |
| (5,10) 宝箱 | WODAO | — |
| (16,18) 宝箱 | PURGE | — |
| (17,16) 宝箱 | SLEEPSTAFF | — |
| (15,16) 宝箱 | NOSFERATU | — |
| (12,16) 宝箱 | WYRMSLAYER | — |
| (7,11) 门 | — | — |
| (7,17) 门 | — | — |
| (9,8) 门 | — | — |
| (18,20) 门 | — | — |
| (22,18) 门 | — | — |
| (3,19) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter20a.c](../../../../gameinfo/chapterinfo/event_scripts/chapter20a.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch20a.c](../../../../gameinfo/chapterinfo/events/ch20a.c)

底图 `MapTsa_Ch20c`，地形 `MapAsset10_TsaConf`，变化表 `MapChange_Ch20c`。

</details>

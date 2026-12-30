# 第 20I 章 · 折向西南的救援

[章节总览](README.md) · [原始底图](images/ch20i-map.png) · `CHAPTER_20_I` · 32×26

**目标**　制压 (3,19)

**去向**　25 回合内且朱诺、泽洛特均为蓝军 → 20XI，否则 21

## 推进与取舍

从北部进入室内，向西南王座折返。中间区域有平民和朱诺，分一队保护绿军，另一队清理靠近王座的远程敌人。

进入 (8,10) 至 (18,14) 会触发区域事件。把护送、朱诺对话、开箱与 T25 制压排在一起检查，别让救援队堵死出口。

## 地形与部署

![地形白模及部署](images/ch20i-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　FLOOR_17 × 256、WALL × 225、PLAINS × 217、PEAK × 76、CLIFF × 23、GLACIER × 10、CHEST × 8、DOOR × 5、LONGBALLISTA × 2、WALL_BREAKABLE × 2、MOUNTAIN × 2、ARMORY × 1、VENDOR × 1、ARENA_08 × 1、STAIRS × 1、KILLERBALLISTA × 1、THRONE × 1。

**红方 32 人**　佣兵×8、重甲兵×4、德鲁伊×4、战士×4、狙击手×3、主教×3、弓手×3、勇者×2、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 佣兵×3、重甲兵×1、战士×1 |
| 东北 | 8 | 佣兵×3、战士×3、狙击手×1、弓手×1 |
| 西南 | 11 | 重甲兵×2、德鲁伊×2、主教×2、将军×1、佣兵×1、勇者×1、狙击手×1、弓手×1 |
| 东南 | 8 | 德鲁伊×2、重甲兵×1、佣兵×1、勇者×1、狙击手×1、主教×1、弓手×1 |

**绿方 6 人**　平民×5、隼骑士×1

**蓝方模板**　13 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (9,2) | 红 UNKNOWN_9C | 佣兵 Lv.18 | STEELSWORD | 00, 00, 0x08, 0x00 |
| (7,3) | 红 UNKNOWN_9C | 佣兵 Lv.18 | STEELSWORD | 00, 00, 0x08, 0x00 |
| (6,6) | 绿 UNKNOWN_CE | 平民 Lv.10 | 0 | 03, 0C, 0x10, 0x00 |
| (8,6) | 绿 UNKNOWN_CE | 平民 Lv.10 | 0 | 03, 0C, 0x10, 0x00 |
| (9,6) | 绿 UNKNOWN_9D | 平民 Lv.10 | 0 | 03, 0C, 0x10, 0x00 |
| (10,6) | 绿 UNKNOWN_9D | 平民 Lv.10 | 0 | 03, 0C, 0x10, 0x00 |
| (7,7) | 绿 UNKNOWN_9D | 平民 Lv.10 | 0 | 03, 0C, 0x10, 0x00 |
| (9,7) | 绿 JUNO | 隼骑士 Lv.9 | 0 | 03, 03, 0x10, 0x00 |
| (28,7) | 红 UNKNOWN_9C | 佣兵 Lv.18 | STEELSWORD | 0 |
| (14,9) | 红 UNKNOWN_9C | 战士 Lv.20 | STEELAXE, HANDAXE | 00, 00, 0x08, 0x00 |
| (16,9) | 红 UNKNOWN_9C | 战士 Lv.20 | SWORDREAVER, VULNERARY | 00, 00, 0x08, 0x00 |
| (15,10) | 红 UNKNOWN_9C | 重甲兵 Lv.20 | HORSESLAYER | 00, 03, 0x38, 0x00 |
| (18,11) | 红 UNKNOWN_9C | 狙击手 Lv.8 | LONGBOW | 00, 03, 0x28, 0x00 |
| (20,11) | 红 UNKNOWN_9C | 战士 Lv.18 | STEELAXE, HANDAXE | 00, 03 |
| (23,11) | 红 UNKNOWN_9C | 战士 Lv.19 | SWORDREAVER, VULNERARY | 00, 03 |
| (14,12) | 红 UNKNOWN_9C | 佣兵 Lv.18 | ARMORSLAYER | 00, 00, 0x30, 0x00 |
| (16,12) | 红 UNKNOWN_9C | 佣兵 Lv.18 | ARMORSLAYER | 00, 00, 0x30, 0x00 |
| (22,12) | 红 UNKNOWN_9C | 佣兵 Lv.18 | LANCEREAVER | 00, 03 |
| (28,12) | 红 UNKNOWN_AD | 弓手 Lv.18 | STEELBOW | 03, 03, 0x28, 0x20 |
| (15,13) | 红 UNKNOWN_9C | 勇者 Lv.7 | LIGHTBRAND | 00, 00, 0x08, 0x00 |
| (9,14) | 红 UNKNOWN_9C | 佣兵 Lv.19 | KILLINGEDGE | 00, 03 |
| (12,14) | 红 UNKNOWN_9C | 主教 Lv.7 | LIGHTNING, MENDSTAFF | 00, 03 |
| (14,14) | 红 UNKNOWN_9C | 德鲁伊 Lv.6 | NOSFERATU | 00, 00, 0x08, 0x00 |
| (16,14) | 红 UNKNOWN_9C | 德鲁伊 Lv.6 | FLUX, SLEEPSTAFF, REDGEM | 00, 00, 0x08, 0x00 |
| (22,14) | 红 UNKNOWN_9C | 佣兵 Lv.19 | KILLINGEDGE | 03, 03 |
| (3,15) | 红 UNKNOWN_AD | 弓手 Lv.18 | KILLERBOW, ELYSIANWHIP | 03, 03, 0x28, 0x20 |
| (21,15) | 红 UNKNOWN_9C | 重甲兵 Lv.19 | AXEREAVER | 00, 03 |
| (23,15) | 红 UNKNOWN_9C | 德鲁伊 Lv.6 | FLUX, SLEEPSTAFF | 00, 03 |
| (15,16) | 红 UNKNOWN_9C | 主教 Lv.7 | LIGHTNING, PURGE, PHYSICSTAFF | 0E, 03, 0x08, 0x20 |
| (22,16) | 红 UNKNOWN_9C | 勇者 Lv.7 | IRONBLADE | 00, 03 |
| (7,18) | 红 UNKNOWN_9C | 重甲兵 Lv.20 | HORSESLAYER | 03, 03, 0x38, 0x00 |
| (3,19) | 红 UNKNOWN_61 | 将军 Lv.10 | SPEAR, REDGEM | 03, 03, 0x00, 0x20 |
| (24,19) | 红 UNKNOWN_9C | 主教 Lv.7 | LIGHTNING, MENDSTAFF | 00, 06 |
| (1,20) | 红 UNKNOWN_9C | 德鲁伊 Lv.6 | NOSFERATU, BERSERKSTAFF | 03, 03 |
| (8,20) | 红 UNKNOWN_9C | 狙击手 Lv.8 | KILLERBOW | 00, 03 |
| (12,21) | 红 UNKNOWN_9C | 重甲兵 Lv.19 | AXEREAVER | 00, 03 |
| (22,21) | 红 UNKNOWN_9C | 狙击手 Lv.8 | LONGBOW | 00, 06, 0x28, 0x00 |
| (17,25) | 红 UNKNOWN_AD | 弓手 Lv.18 | STEELBOW | 03, 03, 0x28, 0x20 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 置位 FLAG_CHAPTER20I_10 / 置位 FLAG_CHAPTER20I_7 / 置位 FLAG_CHAPTER20I_8 / 置位 FLAG_CHAPTER20I_9 / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L4221) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L22) | — |
| T10 红 | 含分支 · [红1 盗贼×1 (30,20)](../../../gameinfo/chapterinfo/chapterunits.c#L4301) / [红2 盗贼×2 (13,0) (14,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4308) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L69) | — |
| T11–14 红 | [红3 战士×3 (29,0) (30,0) (31,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4292) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4345) | — |
| 困难 T11–14 红 | [红2 佣兵×2 (31,19) (31,20)](../../../gameinfo/chapterinfo/chapterunits.c#L4284) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4336) | — |
| T15–18 红 | [红2 佣兵×2 (31,19) (31,20)](../../../gameinfo/chapterinfo/chapterunits.c#L4284) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4336) | — |
| 困难 T15–18 红 | [红3 战士×3 (29,0) (30,0) (31,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4292) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4345) | — |
| T26 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L92) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |
| (8,10) 至 (18,14) | 含分支 · 检查 IsBluePhase / 改 AI 20,11,AI_A_00,AI_B_00,0 / 改 AI 23,11,AI_A_00,AI_B_00,0 / 改 AI 22,12,AI_A_00,AI_B_00,0 / 改 AI 22,14,AI_A_00,AI_B_00,0 / 改 AI 21,15,AI_A_00,AI_B_00,0 / 改 AI 22,16,AI_A_00,AI_B_00,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L106) | FLAG_CHAPTER20I_5 |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| SHANNA → JUNO | 转阵营 JUNO,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L127) | FLAG_CHAPTER20I_6 |
| THEA → JUNO | 转阵营 JUNO,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L141) | FLAG_CHAPTER20I_6 |
| ZELOT → JUNO | 转阵营 JUNO,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L155) | FLAG_CHAPTER20I_6 |
| ROY → CATH | 含分支 · AI CATH,AI_A_06,AI_B_0C,0 / 置位 FLAG_103 / 置位 FLAG_104 / 转阵营 CATH,BLUE / 置位 FLAG_105 · [脚本](../../../gameinfo/chapterinfo/event_scripts/common.c#L55) | FLAG_CHAPTER20I_10 |
| SHANNA → JUNO | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L169) | FLAG_CHAPTER20I_7 |
| JUNO → SHANNA | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L169) | FLAG_CHAPTER20I_7 |
| THEA → JUNO | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L180) | FLAG_CHAPTER20I_8 |
| JUNO → THEA | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L180) | FLAG_CHAPTER20I_8 |
| ZELOT → JUNO | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L191) | FLAG_CHAPTER20I_9 |
| JUNO → ZELOT | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L191) | FLAG_CHAPTER20I_9 |

## 地图交互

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

## 源码定位

[ChapterEventInfo_Ch20c](../../../gameinfo/chapterinfo/events/ch20a.c#L72) · [UnitInfo_Unk_0867FE94](../../../gameinfo/chapterinfo/chapterunits.c#L4221) · [UnitInfo_Unk_0867FF74](../../../gameinfo/chapterinfo/chapterunits.c#L4240) · [EventScr_Unk_086719B8](../../../gameinfo/chapterinfo/event_scripts/chapter20a.c#L202)

底图 `MapTsa_Ch20c`，地形 `MapAsset10_TsaConf`，变化表 `MapChange_Ch20c`。

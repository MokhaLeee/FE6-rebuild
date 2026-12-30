# 第 10B 章 · 从南向北的接应战

[章节总览](README.md) · [原始底图](images/ch10b-map.png) · `CHAPTER_10_B` · 23×32

**目标**　制压 (20,2)

**去向**　11B

## 推进与取舍

从西南冲向东北，比 A 线更早遇到克莱因和缇特的接应问题。弓手与萨满交错，让飞兵很难独自先行。

T4 到 T10 要兼顾冈萨雷斯与两支部队。先让能说服克莱因的人跟上，再决定是否追击远处弓兵，给后续转阵营留空间。

## 地形与部署

![地形白模及部署](images/ch10b-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 456、FENCE_19 × 125、PEAK × 51、TILE_2E × 40、CLIFF × 22、FOREST × 11、WALL × 10、MOUNTAIN × 9、VILLAGE × 7、WALL_BREAKABLE × 3、GATE_0B × 1、ARMORY × 1。

**红方 26 人**　战士×9、弓手×7、萨满×5、佣兵×2、神官×2、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 3 | 战士×2、弓手×1 |
| 东北 | 10 | 神官×2、战士×2、弓手×2、萨满×2、将军×1、佣兵×1 |
| 西南 | 2 | 弓手×1、战士×1 |
| 东南 | 11 | 战士×4、弓手×3、萨满×3、佣兵×1 |

**蓝方模板**　12 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (20,2) | 红 UNKNOWN_68 | 将军 Lv.5 | SILVERLANCE, JAVELIN | 03, 03, 0x01, 0x20 |
| (18,4) | 红 UNKNOWN_81 | 神官 Lv.11 | PHYSICSTAFF | 00, 03, 0x01, 0x00 |
| (19,4) | 红 UNKNOWN_81 | 佣兵 Lv.12 | STEELBLADE | 00, 00, 0x09, 0x00 |
| (21,4) | 红 UNKNOWN_81 | 神官 Lv.12 | PHYSICSTAFF | 0E, 03, 0x11, 0x20 |
| (6,6) | 红 UNKNOWN_81 | 战士 Lv.10 | HANDAXE | 00, 03, 0x01, 0x00 |
| (18,8) | 红 UNKNOWN_81 | 弓手 Lv.11 | STEELBOW | 00, 06, 0x29, 0x00 |
| (12,9) | 红 UNKNOWN_81 | 弓手 Lv.11 | IRONBOW | 00, 06, 0x29, 0x00 |
| (22,9) | 红 UNKNOWN_81 | 战士 Lv.10 | STEELAXE | 00, 03, 0x01, 0x00 |
| (7,11) | 红 UNKNOWN_81 | 弓手 Lv.12 | IRONBOW | 00, 00, 0x29, 0x00 |
| (11,11) | 红 UNKNOWN_81 | 战士 Lv.10 | STEELAXE | 00, 00, 0x09, 0x00 |
| (17,13) | 红 UNKNOWN_81 | 萨满 Lv.9 | NOSFERATU | 00, 03, 0x01, 0x00 |
| (19,13) | 红 UNKNOWN_81 | 战士 Lv.12 | KILLERAXE | 00, 03, 0x09, 0x00 |
| (13,15) | 红 UNKNOWN_81 | 萨满 Lv.12 | FLUX | 00, 03, 0x01, 0x00 |
| (3,16) | 红 UNKNOWN_81 | 战士 Lv.10 | STEELAXE | 00, 03, 0x01, 0x00 |
| (8,17) | 红 UNKNOWN_81 | 弓手 Lv.12 | STEELBOW | 00, 03, 0x29, 0x00 |
| (15,17) | 红 UNKNOWN_81 | 萨满 Lv.10 | FLUX | 00, 06, 0x01, 0x00 |
| (13,19) | 红 UNKNOWN_81 | 战士 Lv.10 | STEELAXE | 00, 00, 0x09, 0x00 |
| (16,19) | 红 UNKNOWN_81 | 弓手 Lv.11 | STEELBOW | 00, 06, 0x29, 0x00 |
| (18,19) | 红 UNKNOWN_81 | 弓手 Lv.12 | STEELBOW | 00, 00, 0x29, 0x00 |
| (22,19) | 红 UNKNOWN_81 | 战士 Lv.10 | STEELAXE | 00, 03, 0x01, 0x00 |
| (17,21) | 红 UNKNOWN_81 | 萨满 Lv.10 | FLUX | 00, 06, 0x01, 0x00 |
| (13,23) | 红 UNKNOWN_81 | 萨满 Lv.9 | FLUX | 00, 03, 0x01, 0x00 |
| (15,24) | 红 UNKNOWN_81 | 弓手 Lv.12 | STEELBOW | 00, 06, 0x29, 0x00 |
| (18,27) | 红 UNKNOWN_81 | 佣兵 Lv.9 | STEELSWORD | 00, 03, 0x01, 0x00 |
| (12,28) | 红 UNKNOWN_81 | 战士 Lv.10 | STEELAXE | 00, 00, 0x09, 0x00 |
| (14,28) | 红 UNKNOWN_81 | 战士 Lv.10 | HANDAXE | 00, 03, 0x01, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_CHAPTER10B_11 / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L5564) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L22) | — |
| T1 红 | [红1 龙骑将×1 (6,0)](../../../gameinfo/chapterinfo/chapterunits.c#L5705) / [红1 龙骑士×1 (6,1)](../../../gameinfo/chapterinfo/chapterunits.c#L5698) / 移动 GALLE,7,1 / 移动 GALLE,13,-1 / 移动 MELADY,12,-1 / 退场 GALLE / 退场 MELADY · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L51) | — |
| T1 绿 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L77) | — |
| T4 红 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L95) | — |
| T6 红 | [红2 山贼×2 (0,0) (0,1)](../../../gameinfo/chapterinfo/chapterunits.c#L5622) / [红2 山贼×2 (1,1) (1,0)](../../../gameinfo/chapterinfo/chapterunits.c#L5614) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L112) | — |
| T8 红 | [红3 弓手×2、狙击手×1 (21,30) (20,29) (22,29)](../../../gameinfo/chapterinfo/chapterunits.c#L5647) / [红2 弓手×2 (20,31) (22,31)](../../../gameinfo/chapterinfo/chapterunits.c#L5656) / [红1 天马骑士×1 (20,30)](../../../gameinfo/chapterinfo/chapterunits.c#L5712) / 移动 THEA,17,32 / 退场 THEA · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L127) | — |
| T9 红 | [红2 山贼×2 (1,1) (1,0)](../../../gameinfo/chapterinfo/chapterunits.c#L5614) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L5746) | — |
| T9 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L167) | — |
| T10 红 | [红3 天马骑士×3 (12,1) (11,0) (13,0)](../../../gameinfo/chapterinfo/chapterunits.c#L5664) / [红2 天马骑士×2 (12,2) (14,2)](../../../gameinfo/chapterinfo/chapterunits.c#L5673) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L151) | — |
| T10 红 | 含分支 · [红3 骑士×3 (2,30) (1,29) (1,31)](../../../gameinfo/chapterinfo/chapterunits.c#L5681) / [红2 骑士×2 (3,29) (3,31)](../../../gameinfo/chapterinfo/chapterunits.c#L5690) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L189) | — |
| T11 红 | [红2 山贼×2 (1,1) (1,0)](../../../gameinfo/chapterinfo/chapterunits.c#L5614) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L5746) | — |
| T13 红 | [红2 山贼×2 (1,1) (1,0)](../../../gameinfo/chapterinfo/chapterunits.c#L5614) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L5746) | — |
| 困难 T14 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L204) | — |
| 困难 T15 红 | 含分支 · [红3 骑士×2、圣骑士×1 (2,30) (1,29) (1,31)](../../../gameinfo/chapterinfo/chapterunits.c#L5630) / [红2 骑士×2 (3,29) (3,31)](../../../gameinfo/chapterinfo/chapterunits.c#L5639) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L226) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| [Chapter10B_CheckTalkShannaThea](../../../src/Common/event/eventfunctions.c#L298) | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L253) | FLAG_CHAPTER10B_5 |
| [Chapter10B_CheckShannaRecruitsThea](../../../src/Common/event/eventfunctions.c#L320) | 转阵营 THEA,BLUE / 置位 FLAG_CHAPTER10B_10 / 转阵营 THEA_SQUAD,GREEN / AI THEA_SQUAD,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L293) | FLAG_CHAPTER10B_8 |
| [Chapter10B_CheckTalkShannaTheaAfterKlein](../../../src/Common/event/eventfunctions.c#L309) | 转阵营 THEA,GREEN / 转阵营 THEA_SQUAD,GREEN · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L323) | FLAG_CHAPTER10B_10 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| LILINA → GONZALEZ | 转阵营 GONZALEZ,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L241) | FLAG_CHAPTER10B_4 |
| ROY → KLEIN | 转阵营 KLEIN,BLUE / 转阵营 KLEIN_SQUAD,GREEN / AI KLEIN_SQUAD,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L264) | FLAG_CHAPTER10B_6 |
| CLARINE → KLEIN | 转阵营 KLEIN,BLUE / 转阵营 KLEIN_SQUAD,GREEN / AI KLEIN_SQUAD,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L279) | FLAG_CHAPTER10B_6 |
| KLEIN → THEA | 转阵营 THEA,BLUE / 置位 FLAG_CHAPTER10B_10 / 转阵营 THEA_SQUAD,GREEN / AI THEA_SQUAD,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L308) | FLAG_CHAPTER10B_8 |
| CLARINE → KLEIN | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L336) | FLAG_CHAPTER10B_11 |
| KLEIN → CLARINE | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L336) | FLAG_CHAPTER10B_11 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (18,11) 访问 | 获得 SLEEPSTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L345) | FLAG_CHAPTER10B_12 |
| (18,10) 破坏 | — | FLAG_CHAPTER10B_12 |
| (18,16) 访问 | 获得 ORIONSBOLT · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L363) | FLAG_CHAPTER10B_13 |
| (18,15) 破坏 | — | FLAG_CHAPTER10B_13 |
| (8,20) 访问 | 获得 BARRIERSTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L381) | FLAG_CHAPTER10B_14 |
| (8,19) 破坏 | — | FLAG_CHAPTER10B_14 |
| (8,8) 访问 | 含分支 · 获得 DOORKEY / 获得 SWORDREAVER · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L399) | FLAG_CHAPTER10B_15 |
| (8,7) 破坏 | — | FLAG_CHAPTER10B_15 |
| (4,8) 访问 | 含分支 · 获得 ELIXIR / 获得 SPEEDWING · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L436) | FLAG_CHAPTER10B_16 |
| (4,7) 破坏 | — | FLAG_CHAPTER10B_16 |
| (5,13) 访问 | 获得 DRACOSHIELD · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L473) | — |
| (5,12) 破坏 | — | — |
| (17,23) 访问 | 获得 SWORDREAVER · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L491) | — |
| (17,22) 破坏 | — | — |
| (4,22) 武器店 | `ShopItems_Chapter10B_Armory` | — |
| (20,2) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch10b](../../../gameinfo/chapterinfo/events/ch10b.c#L77) · [UnitInfo_Chapter10B_Deploy](../../../gameinfo/chapterinfo/chapterunits.c#L5564) · [UnitInfo_Chapter10B_Red](../../../gameinfo/chapterinfo/chapterunits.c#L5582) · [EventScr_Chapter10B_Victory](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L509)

底图 `MapTsa_Ch10b`，地形 `MapAsset06_TsaConf`，变化表 `MapChange_Ch10b`。

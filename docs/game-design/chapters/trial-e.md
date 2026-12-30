# 试炼 E · 单人清场

[章节总览](README.md) · [原始底图](images/trial-e-map.png) · `CHAPTER_TRIAL_E` · 32×32

**目标**　消灭所有非蓝军

**去向**　独立试炼

## 推进与取舍

唯一出击位在 (16,14)，要消灭全部非蓝军。战士与勇士以斧为主，佣兵迫使玩家调整对敌顺序。

T10 起每两回合都有增援记录，直到 T20。控制单轮接敌数与武器消耗，判断能否赶在下批出现前收尾。

## 地形与部署

![地形白模及部署](images/trial-e-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　DESERT × 469、PLAINS × 200、SAND × 151、CLIFF × 139、SEA × 36、FOREST × 14、TILE_2C × 9、FORT × 6。

**红方 25 人**　战士×14、勇士×6、佣兵×5

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 7 | 战士×5、勇士×2 |
| 东北 | 7 | 战士×4、佣兵×2、勇士×1 |
| 西南 | 7 | 战士×4、佣兵×2、勇士×1 |
| 东南 | 4 | 勇士×2、佣兵×1、战士×1 |

**蓝方模板**　1 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (8,0) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (4,1) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (21,1) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (27,1) | 红 UNKNOWN_89 | 佣兵 Lv.18 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (0,5) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (30,5) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (3,10) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (13,10) | 红 UNKNOWN_89 | 勇士 Lv.10 | SILVERAXE, STEELBOW | 03, 03, 0x09, 0x20 |
| (20,10) | 红 UNKNOWN_89 | 勇士 Lv.10 | KILLERAXE, STEELBOW | 03, 03, 0x09, 0x20 |
| (18,11) | 红 UNKNOWN_89 | 佣兵 Lv.12 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (13,13) | 红 UNKNOWN_89 | 战士 Lv.12 | STEELAXE | 00, 00, 0x09, 0x00 |
| (21,13) | 红 UNKNOWN_89 | 战士 Lv.12 | STEELAXE | 00, 00, 0x09, 0x00 |
| (31,13) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (10,14) | 红 UNKNOWN_89 | 勇士 Lv.10 | LONGBOW, STEELAXE | 03, 03, 0x09, 0x20 |
| (2,16) | 红 UNKNOWN_89 | 佣兵 Lv.18 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (21,16) | 红 UNKNOWN_89 | 勇士 Lv.10 | HALBERD, STEELBOW | 03, 03, 0x09, 0x20 |
| (12,18) | 红 UNKNOWN_89 | 勇士 Lv.10 | KILLERBOW, STEELAXE | 03, 03, 0x09, 0x20 |
| (15,18) | 红 UNKNOWN_89 | 战士 Lv.12 | STEELAXE | 00, 00, 0x09, 0x00 |
| (17,20) | 红 UNKNOWN_89 | 勇士 Lv.10 | SILVERBOW, STEELAXE | 03, 03, 0x09, 0x20 |
| (2,21) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (18,25) | 红 UNKNOWN_89 | 佣兵 Lv.18 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (4,26) | 红 UNKNOWN_89 | 佣兵 Lv.18 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (29,26) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (1,30) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (10,30) | 红 UNKNOWN_89 | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/trial_e.c#L22) | — |
| T10–22 红 | [红1 战士×1 (13,10)](../../../gameinfo/chapterinfo/chapterunits.c#L9208) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9270) | — |
| T12–24 红 | [红1 战士×1 (20,10)](../../../gameinfo/chapterinfo/chapterunits.c#L9215) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9279) | — |
| T14–26 红 | [红1 战士×1 (21,16)](../../../gameinfo/chapterinfo/chapterunits.c#L9222) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9288) | — |
| T16–28 红 | [红1 战士×1 (17,20)](../../../gameinfo/chapterinfo/chapterunits.c#L9229) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9297) | — |
| T18–30 红 | [红1 战士×1 (12,18)](../../../gameinfo/chapterinfo/chapterunits.c#L9236) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9306) | — |
| T20–32 红 | [红1 战士×1 (10,14)](../../../gameinfo/chapterinfo/chapterunits.c#L9243) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9315) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| [AreAllNonBlueUnitsDead](../../../src/Common/event/eventfunctions.c#L656) | 转入 CHAPTER_TRIAL_E · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_e.c#L29) | FLAG_3 |
| 已置位 FLAG_101 | 转入 0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_e.c#L40) | FLAG_3 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 源码定位

[ChapterEventInfo_Xmap5](../../../gameinfo/chapterinfo/events/trail5.c#L47) · [UnitInfo_TrialE_Deploy](../../../gameinfo/chapterinfo/chapterunits.c#L9170) · [UnitInfo_TrialE_Red](../../../gameinfo/chapterinfo/chapterunits.c#L9177) · [EventScr_TrialE_Victory](../../../gameinfo/chapterinfo/event_scripts/trial_e.c#L29)

底图 `MapTsa_Xmap5`，地形 `MapAsset08_TsaConf`，变化表 `无`。

# 第 2 章 · 两支队伍夹攻

[章节总览](README.md) · [原始底图](images/ch2-map.png) · `CHAPTER_2` · 19×19

**目标**　制压 (16,3)

**去向**　3

## 推进与取舍

西侧主队带着商队和治疗者向东，东北守军与东南援军之间隔着一段接敌区。

T2 迪克等四人在南边展开。让他们先顶住近敌可为主队争取时间，若两队过早相遇，这一回合的救场作用会消失。

开场士兵脚本移动到 (17,11)，Red 组的一名战士也以此为目标。两条记录在图上重合，实际占格需实机确认。

## 地形与部署

![地形白模及部署](images/ch2-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 190、PEAK × 95、FOREST × 29、CLIFF × 14、TILE_2C × 8、TILE_2E × 8、MOUNTAIN × 7、HOUSE × 3、FORT × 3、ARMORY × 1、GATE_0B × 1、VILLAGE × 1、VENDOR × 1。

**红方 20 人**　士兵×8、战士×8、弓手×2、重甲兵×1、佣兵×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 东北 | 9 | 士兵×3、战士×2、弓手×2、重甲兵×1、佣兵×1 |
| 西南 | 6 | 士兵×3、战士×3 |
| 东南 | 5 | 战士×3、士兵×2 |

**蓝方模板**　8 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (16,4) | 红 CHAPTER2_4B | 重甲兵 Lv.5 | JAVELIN | 03, 03, 0x01, 0x20 |
| (17,4) | 红 CHAPTER2_GENERIC | 弓手 Lv.3 | IRONBOW | 0C, 12, 0x29, 0x00 |
| (15,6) | 红 CHAPTER2_GENERIC | 战士 Lv.2 | IRONAXE | 0C, 11, 0x09, 0x00 |
| (18,6) | 红 CHAPTER2_SOLDIER_JAVELIN | 士兵 Lv.3 | JAVELIN | 00, 00, 0x01, 0x00 |
| (16,7) | 红 CHAPTER2_GENERIC | 弓手 Lv.1 | IRONBOW | 00, 06, 0x09, 0x00 |
| (17,7) | 红 CHAPTER2_MERCENARY | 佣兵 Lv.3 | IRONBLADE | 00, 03, 0x01, 0x00 |
| (18,8) | 红 CHAPTER2_GENERIC | 士兵 Lv.1 | JAVELIN | 00, 00, 0x09, 0x00 |
| (17,9) | 红 CHAPTER2_SOLDIER_JAVELIN | 士兵 Lv.3 | JAVELIN | 00, 03, 0x01, 0x00 |
| (18,9) | 红 CHAPTER2_GENERIC | 战士 Lv.1 | IRONAXE | 00, 00, 0x09, 0x00 |
| (16,10) | 红 CHAPTER2_GENERIC | 战士 Lv.3 | STEELAXE | 00, 03, 0x01, 0x00 |
| (18,10) | 红 CHAPTER2_GENERIC | 战士 Lv.2 | IRONAXE | 00, 03, 0x09, 0x00 |
| (17,11) | 红 CHAPTER2_SOLDIER_JAVELIN | 士兵 Lv.3 | IRONLANCE | 00, 00, 0x01, 0x00 |
| (17,11) | 红 CHAPTER2_GENERIC | 战士 Lv.1 | IRONAXE | 00, 06, 0x09, 0x00 |
| (18,11) | 红 CHAPTER2_GENERIC | 士兵 Lv.2 | IRONLANCE | 00, 06, 0x01, 0x00 |
| (3,14) | 红 CHAPTER2_SOLDIER_JAVELIN | 士兵 Lv.3 | IRONLANCE | 00, 03, 0x01, 0x00 |
| (1,16) | 红 CHAPTER2_SOLDIER_JAVELIN | 士兵 Lv.3 | IRONLANCE | 00, 03, 0x01, 0x00 |
| (5,16) | 红 CHAPTER2_SOLDIER_JAVELIN | 士兵 Lv.3 | IRONLANCE | 00, 03, 0x01, 0x00 |
| (8,17) | 红 CHAPTER2_GENERIC | 战士 Lv.1 | IRONAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (4,18) | 红 CHAPTER2_GENERIC | 战士 Lv.2 | HANDAXE | 00, 03, 0x09, 0x00 |
| (6,18) | 红 CHAPTER2_GENERIC | 战士 Lv.1 | IRONAXE | 00, 00, 0x09, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 准备后 | [红1 重甲兵×1 (16,4)](../../../gameinfo/chapterinfo/events/ch2.c#L100) / [红1 龙骑士×1 (16,3)](../../../gameinfo/chapterinfo/events/ch2.c#L94) / 移动 CHAPTER2_4B,17,4 / 移动 MELADY,13,-1 / 退场 MELADY / 移动 CHAPTER2_4B,16,4 / [红1 士兵×1 (16,3)](../../../gameinfo/chapterinfo/events/ch2.c#L106) / 移动 CHAPTER2_4B,16,3 / [红12 战士×5、士兵×4、弓手×2、佣兵×1](../../../gameinfo/chapterinfo/events/ch2.c#L42) / [部署出击队](../../../gameinfo/chapterinfo/events/ch2.c#L20) / [蓝1 MERLINUS (1,9)](../../../gameinfo/chapterinfo/events/ch2.c#L31) / 移动 MERLINUS,2,9 / [蓝1 ELEN (4,14)](../../../gameinfo/chapterinfo/events/ch2.c#L112) / [红1 士兵×1 (3,14)](../../../gameinfo/chapterinfo/events/ch2.c#L59) / [红2 士兵×2 (5,16) (1,16)](../../../gameinfo/chapterinfo/events/ch2.c#L65) / [红3 战士×3 (8,17) (6,18) (4,18)](../../../gameinfo/chapterinfo/events/ch2.c#L72) / 移动 MERLINUS,1,9 / 移动 ELEN,4,10 · [脚本](../../../gameinfo/chapterinfo/events/ch2.c#L139) | — |
| T2 蓝 | [蓝2 WARD、LOT (12,16) (12,18)](../../../gameinfo/chapterinfo/events/ch2.c#L80) / [蓝2 DIECK、SHANNA (13,17) (14,17)](../../../gameinfo/chapterinfo/events/ch2.c#L87) / 移动 SHANNA,0,13 / 移动 WARD,13,16 / 移动 LOT,13,18 / 移动 SHANNA,12,17 / 移动 WARD,12,16 / 移动 LOT,12,18 / 移动 SHANNA,14,17 · [脚本](../../../gameinfo/chapterinfo/events/ch2.c#L217) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → DIECK | [查看事件](../../../gameinfo/chapterinfo/events/ch2.c#L250) | FLAG_CHAPTER2_ROYDIECKTALK |
| DIECK → ROY | [查看事件](../../../gameinfo/chapterinfo/events/ch2.c#L250) | FLAG_CHAPTER2_ROYDIECKTALK |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (7,9) 道具店 | `ShopItems_Chapter2_Vendor` | — |
| (6,1) 武器店 | `ShopItems_Chapter2_Armory` | — |
| (3,4) 访问 | 获得 ARMORSLAYER · [脚本](../../../gameinfo/chapterinfo/events/ch2.c#L260) | — |
| (3,3) 破坏 | — | — |
| (6,7) 访问 | [查看事件](../../../gameinfo/chapterinfo/events/ch2.c#L277) | — |
| (0,4) 访问 | [查看事件](../../../gameinfo/chapterinfo/events/ch2.c#L292) | — |
| (5,7) 访问 | [查看事件](../../../gameinfo/chapterinfo/events/ch2.c#L307) | — |
| (16,3) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Chapter2](../../../gameinfo/chapterinfo/events/ch2.c#L389) · [UnitInfo_Chapter2_Blue](../../../gameinfo/chapterinfo/events/ch2.c#L20) · [UnitInfo_Chapter2_Elen](../../../gameinfo/chapterinfo/events/ch2.c#L112) · [UnitInfo_Chapter2_Merlinus](../../../gameinfo/chapterinfo/events/ch2.c#L31) · [UnitInfo_Chapter2_Boss](../../../gameinfo/chapterinfo/events/ch2.c#L100) · [UnitInfo_Chapter2_OpeningSoldier](../../../gameinfo/chapterinfo/events/ch2.c#L106) · [UnitInfo_Chapter2_RedA](../../../gameinfo/chapterinfo/events/ch2.c#L42) · [UnitInfo_Chapter2_RedB](../../../gameinfo/chapterinfo/events/ch2.c#L59) · [UnitInfo_Chapter2_RedC](../../../gameinfo/chapterinfo/events/ch2.c#L65) · [UnitInfo_Chapter2_RedD](../../../gameinfo/chapterinfo/events/ch2.c#L72) · [EventScr_Chapter2_Victory](../../../gameinfo/chapterinfo/events/ch2.c#L322)

底图 `MapTsa_Ch2`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch2`。

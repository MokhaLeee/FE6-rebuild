# 第 3 章 · 孤儿院与城内推进

[章节总览](README.md) · [原始底图](images/ch3-map.png) · `CHAPTER_3` · 25×22

**目标**　制压 (19,4)

**去向**　4

## 推进与取舍

从西南向东北推进。枪兵构成第一道消耗，重甲堵路，东侧两只宝箱把盗贼引离制压路线。

访问孤儿院可接应卢，相关标志也会引出骑兵。困难模式另查 T5、10、15，改动村庄时要给折返的队伍留掩护。

## 地形与部署

![地形白模及部署](images/ch3-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 220、WALL × 110、FLOOR_17 × 101、ROAD × 39、ROOF × 34、FOREST × 21、TILE_2E × 10、STAIRS × 8、DOOR × 3、VILLAGE × 2、CHEST × 2。

**红方 18 人**　士兵×13、重甲兵×3、弓手×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 士兵×3、重甲兵×1、弓手×1 |
| 东北 | 2 | 士兵×2 |
| 西南 | 5 | 士兵×4、弓手×1 |
| 东南 | 6 | 士兵×4、重甲兵×2 |

**蓝方模板**　12 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (2,4) | 红 CHAPTER3_BERN | 弓手 Lv.2 | IRONBOW | 00, 03, 0x29, 0x00 |
| (13,4) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | JAVELIN | 00, 00, 0x11, 0x00 |
| (1,5) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 00, 0x51, 0x00 |
| (0,6) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | JAVELIN | 00, 00, 0x51, 0x00 |
| (10,7) | 红 CHAPTER3_BERN | 重甲兵 Lv.2 | IRONLANCE | 00, 03, 0x01, 0x00 |
| (14,8) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 03, 0x11, 0x00 |
| (7,9) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 00, 0x11, 0x00 |
| (5,11) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 03, 0x11, 0x00 |
| (14,11) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 00, 0x11, 0x00 |
| (15,12) | 红 CHAPTER3_BERN | 重甲兵 Lv.3 | IRONLANCE | 00, 03, 0x01, 0x00 |
| (18,12) | 红 CHAPTER3_BERN | 重甲兵 Lv.3 | IRONLANCE, JAVELIN, VULNERARY | 03, 03, 0x01, 0x00 |
| (6,13) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 00, 0x11, 0x00 |
| (9,13) | 红 CHAPTER3_BERN | 弓手 Lv.2 | IRONBOW | 00, 03, 0x29, 0x00 |
| (17,13) | 红 CHAPTER3_BERN | 士兵 Lv.3 | IRONLANCE | 00, 00, 0x11, 0x00 |
| (9,17) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | JAVELIN | 00, 00, 0x11, 0x00 |
| (11,17) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 00, 0x11, 0x00 |
| (16,19) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 00, 0x11, 0x00 |
| (17,21) | 红 CHAPTER3_LANCER | 士兵 Lv.5 | IRONLANCE | 00, 00, 0x11, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L161) / [蓝1 CHAD (3,17)](../../../gameinfo/chapterinfo/chapterunits.c#L179) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter3.c#L21) | — |
| T2 蓝 | [绿1 UNKNOWN_56 (5,4)](../../../gameinfo/chapterinfo/chapterunits.c#L252) / [绿3 CATH、RAIGH、LILINA (4,4) (4,5) (3,4)](../../../gameinfo/chapterinfo/chapterunits.c#L259) / 移动 UNKNOWN_56,5,-1 / 移动 CATH,5,-1 / 移动 RAIGH,6,-1 / 移动 LILINA,4,-1 / 退场 UNKNOWN_56 / 退场 CATH / 退场 RAIGH / 退场 LILINA · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter3.c#L56) | FLAG_CHAPTER3_ORPHANAGECUTSCENE |
| T3 红 | 改格 19,4 / [红6 战士×2、国王×1、萨满×1、龙骑将×1、重甲兵×1 (19,4) (18,5) (20,5) (21,5) (16,5) (22,5)](../../../gameinfo/chapterinfo/chapterunits.c#L210) / 移动 NARCIAN,19,5 / 移动 NARCIAN,20,5 / 移动 ZEPHIEL,19,5 / 移动 ZEPHIEL,25,8 / 移动 IDUNN,25,8 / 退场 ZEPHIEL / 退场 IDUNN / 移动 NARCIAN,19,4 / 移动 UNKNOWN_4C,19,5 / 移动 UNKNOWN_4C,18,5 / 移动 NARCIAN,25,9 / 退场 NARCIAN / 移动 UNKNOWN_4C,19,4 / [红2 骑士×2 (23,8) (23,9)](../../../gameinfo/chapterinfo/chapterunits.c#L237) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter3.c#L89) | — |
| 困难 T5 红 | [红2 骑士×2 (23,8) (23,9)](../../../gameinfo/chapterinfo/chapterunits.c#L237) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L324) | — |
| 困难 T10 红 | [红2 骑士×2 (23,8) (23,9)](../../../gameinfo/chapterinfo/chapterunits.c#L237) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L324) | — |
| 困难 T15 红 | [红2 骑士×2 (23,8) (23,9)](../../../gameinfo/chapterinfo/chapterunits.c#L237) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L324) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_CHAPTER3_GOTLUGH | [红2 骑士×2 (23,8) (23,9)](../../../gameinfo/chapterinfo/chapterunits.c#L237) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L324) | FLAG_CHAPTER3_CAVALIERSPOSTLUGH |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| CHAD → LUGH | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter3.c#L141) | FLAG_CHAPTER3_CHADLUGHTALK |
| LUGH → CHAD | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter3.c#L141) | FLAG_CHAPTER3_CHADLUGHTALK |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (3,3) 访问 | 含分支 · 置位 FLAG_CHAPTER3_CHADLUGHTALK / [蓝1 LUGH (3,4)](../../../gameinfo/chapterinfo/chapterunits.c#L245) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter3.c#L154) | FLAG_CHAPTER3_GOTLUGH |
| (3,2) 破坏 | — | FLAG_CHAPTER3_GOTLUGH |
| (19,19) 访问 | 获得 MENDSTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter3.c#L180) | — |
| (19,18) 破坏 | — | — |
| (20,11) 宝箱 | HALBERD | — |
| (22,12) 宝箱 | GOLD × 3000 | — |
| (19,4) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Chapter3](../../../gameinfo/chapterinfo/events/ch3.c#L48) · [UnitInfo_Chapter3_Blue](../../../gameinfo/chapterinfo/chapterunits.c#L161) · [UnitInfo_Chapter3_Red](../../../gameinfo/chapterinfo/chapterunits.c#L186) · [EventScr_Chapter3_Victory](../../../gameinfo/chapterinfo/event_scripts/chapter3.c#L197)

底图 `MapTsa_Ch3`，地形 `MapAsset02_TsaConf`，变化表 `MapChange_Ch3`。

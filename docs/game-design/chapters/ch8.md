# 第 8 章 · 回折长廊与孤立友军

[章节总览](README.md) · [原始底图](images/ch8-map.png) · `CHAPTER_8` · 30×24

**目标**　制压 (6,17)

**去向**　莉莉娜为蓝军 → 8X，否则 9

## 推进与取舍

我军在东南，王座在西南。两点纵坐标接近，实际要沿城内通道绕行。莉莉娜与主队隔离，先解决能威胁她的射手。

中途接入重甲小队，再分人开箱、追凯丝。改墙时先看隔墙射程和救援距离，莉莉娜状态直接决定外传入口。

## 地形与部署

![地形白模及部署](images/ch8-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　FLOOR_17 × 464、WALL × 202、STAIRS × 32、CHEST × 8、PILLAR × 7、DOOR × 4、WALL_BREAKABLE × 2、THRONE × 1。

**红方 29 人**　士兵×10、弓手×6、重甲兵×6、魔法师×6、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 10 | 士兵×4、重甲兵×2、弓手×2、魔法师×2 |
| 东北 | 8 | 士兵×4、弓手×2、重甲兵×1、魔法师×1 |
| 西南 | 10 | 魔法师×3、士兵×2、弓手×2、重甲兵×2、将军×1 |
| 东南 | 1 | 重甲兵×1 |

**蓝方模板**　12 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (10,0) | 红 UNKNOWN_77 | 弓手 Lv.10 | STEELBOW | 00, 06, 0x29, 0x00 |
| (12,1) | 红 UNKNOWN_77 | 重甲兵 Lv.8 | HORSESLAYER, CHESTKEY, VULNERARY | 00, 00, 0x38, 0x00 |
| (20,2) | 红 UNKNOWN_77 | 士兵 Lv.11 | IRONLANCE, JAVELIN, DOORKEY | 00, 00, 0x01, 0x00 |
| (10,3) | 红 UNKNOWN_77 | 士兵 Lv.12 | STEELLANCE | 00, 00, 0x01, 0x00 |
| (20,3) | 红 UNKNOWN_77 | 士兵 Lv.12 | STEELLANCE | 00, 00, 0x01, 0x00 |
| (4,5) | 红 UNKNOWN_77 | 弓手 Lv.10 | STEELBOW, VULNERARY | 00, 00, 0x29, 0x00 |
| (10,5) | 红 UNKNOWN_77 | 士兵 Lv.11 | IRONLANCE | 00, 00, 0x01, 0x00 |
| (18,5) | 红 UNKNOWN_77 | 重甲兵 Lv.7 | STEELLANCE | 00, 00, 0x01, 0x00 |
| (19,5) | 红 UNKNOWN_77 | 魔法师 Lv.7 | FIRE, VULNERARY | 00, 00, 0x01, 0x00 |
| (1,7) | 红 UNKNOWN_77 | 魔法师 Lv.8 | ELFIRE, DOORKEY | 00, 06, 0x01, 0x00 |
| (27,7) | 红 UNKNOWN_77 | 弓手 Lv.8 | STEELBOW, VULNERARY | 00, 00, 0x29, 0x00 |
| (4,8) | 红 UNKNOWN_77 | 士兵 Lv.11 | IRONLANCE | 00, 00, 0x01, 0x00 |
| (7,8) | 红 UNKNOWN_77 | 魔法师 Lv.7 | FIRE | 00, 06, 0x01, 0x00 |
| (26,9) | 红 UNKNOWN_77 | 士兵 Lv.12 | STEELLANCE | 00, 00, 0x01, 0x00 |
| (28,9) | 红 UNKNOWN_77 | 士兵 Lv.12 | IRONLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (3,11) | 红 UNKNOWN_77 | 士兵 Lv.11 | STEELLANCE | 00, 03, 0x01, 0x00 |
| (5,11) | 红 UNKNOWN_77 | 重甲兵 Lv.8 | STEELLANCE | 00, 03, 0x01, 0x00 |
| (20,11) | 红 UNKNOWN_77 | 弓手 Lv.9 | IRONBOW | 00, 0F, 0x51, 0x00 |
| (3,12) | 红 UNKNOWN_77 | 弓手 Lv.10 | STEELBOW, VULNERARY | 00, 03, 0x29, 0x00 |
| (5,12) | 红 UNKNOWN_77 | 士兵 Lv.11 | IRONLANCE | 00, 03, 0x01, 0x00 |
| (4,14) | 红 UNKNOWN_77 | 重甲兵 Lv.8 | STEELLANCE | 00, 06, 0x01, 0x00 |
| (6,14) | 红 UNKNOWN_77 | 魔法师 Lv.8 | THUNDER | 00, 06, 0x01, 0x00 |
| (11,14) | 红 UNKNOWN_77 | 士兵 Lv.11 | IRONLANCE | 00, 00, 0x01, 0x00 |
| (13,14) | 红 UNKNOWN_77 | 弓手 Lv.10 | STEELBOW, VULNERARY | 00, 00, 0x29, 0x00 |
| (6,17) | 红 UNKNOWN_51 | 将军 Lv.1 | STEELLANCE, JAVELIN | 03, 03, 0x01, 0x20 |
| (4,18) | 红 UNKNOWN_77 | 魔法师 Lv.7 | ELFIRE, VULNERARY | 00, 03, 0x09, 0x00 |
| (8,18) | 红 UNKNOWN_77 | 魔法师 Lv.7 | AIRCALIBUR | 00, 03, 0x09, 0x00 |
| (6,19) | 红 UNKNOWN_77 | 重甲兵 Lv.8 | STEELLANCE, JAVELIN | 03, 03, 0x02, 0x00 |
| (17,22) | 红 UNKNOWN_77 | 重甲兵 Lv.8 | KILLERLANCE, CHESTKEY | 00, 03, 0x09, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 调用 Chapter8_WeakenNorthWestWall / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L1261) / [蓝1 ASTOLFO (25,18)](../../../gameinfo/chapterinfo/chapterunits.c#L1279) / [蓝1 LILINA (18,10)](../../../gameinfo/chapterinfo/chapterunits.c#L1367) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L71) | — |
| T1 红 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L123) | — |
| T6 蓝 | [蓝3 GWENDOLYN、BARTHE、OGIER (4,0) (4,1) (5,2)](../../../gameinfo/chapterinfo/chapterunits.c#L1374) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L136) | — |
| T10 红 | 含分支 · [红2 盗贼×2 (15,18) (20,18)](../../../gameinfo/chapterinfo/chapterunits.c#L1321) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L105) | — |
| 困难 T15–16 红 | [红3 弓手×1、佣兵×1、士兵×1 (1,1) (1,2) (0,2)](../../../gameinfo/chapterinfo/chapterunits.c#L1349) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1524) | — |
| T16–17 红 | [红4 士兵×2、弓手×1、佣兵×1 (15,17) (20,17) (0,23) (0,18)](../../../gameinfo/chapterinfo/chapterunits.c#L1329) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1506) | — |
| 困难 T17–18 红 | [红3 弓手×1、佣兵×1、士兵×1 (1,1) (1,2) (0,2)](../../../gameinfo/chapterinfo/chapterunits.c#L1358) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1533) | — |
| T18–19 红 | [红4 弓手×1、佣兵×1、重甲兵×1、士兵×1 (15,17) (20,17) (0,23) (0,18)](../../../gameinfo/chapterinfo/chapterunits.c#L1339) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1515) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |
| 已置位 FLAG_CHAPTER8_14 | AI UNKNOWN_78,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L155) | FLAG_CHAPTER8_15 |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| LILINA → ROY | 获得 THUNDER · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L163) | FLAG_CHAPTER8_5 |
| BORS → GWENDOLYN | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L176) | FLAG_CHAPTER8_6 |
| GWENDOLYN → BORS | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L176) | FLAG_CHAPTER8_6 |
| LILINA → BORS | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L185) | FLAG_CHAPTER8_7 |
| LILINA → BARTHE | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L194) | FLAG_CHAPTER8_8 |
| ROY → CATH | 含分支 · AI CATH,AI_A_06,AI_B_0C,0 / 置位 FLAG_103 / 置位 FLAG_104 / 转阵营 CATH,BLUE / 置位 FLAG_105 · [脚本](../../../gameinfo/chapterinfo/event_scripts/common.c#L55) | FLAG_CHAPTER8_9 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (0,9) 宝箱 | ELYSIANWHIP | — |
| (1,10) 宝箱 | SILVERAXE | — |
| (0,11) 宝箱 | SECRETBOOK | — |
| (1,12) 宝箱 | GUIDINGRING | — |
| (8,9) 宝箱 | LIGHTBRAND | — |
| (9,10) 宝箱 | KILLERBOW | — |
| (10,9) 宝箱 | ELFIRE | — |
| (11,10) 宝箱 | KNIGHTCREST | — |
| (1,15) 门 | — | — |
| (6,9) 门 | — | — |
| (13,10) 门 | — | — |
| (18,12) 门 | — | — |
| (6,17) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch8](../../../gameinfo/chapterinfo/events/ch8.c#L65) · [UnitInfo_Unk_0867BB5C](../../../gameinfo/chapterinfo/chapterunits.c#L1261) · [UnitInfo_Unk_0867BC4C](../../../gameinfo/chapterinfo/chapterunits.c#L1286) · [EventScr_Unk_0866D818](../../../gameinfo/chapterinfo/event_scripts/chapter8.c#L267)

底图 `MapTsa_Ch8`，地形 `MapAsset04_TsaConf`，变化表 `MapChange_Ch8`。

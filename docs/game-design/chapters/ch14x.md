# 第 14X 章 · 会消失的水路

[章节总览](README.md) · [原始底图](images/ch14x-map.png) · `CHAPTER_14X` · 30×29

**目标**　制压 (13,12)

**去向**　15

## 推进与取舍

从西北接近中部目标，海盗能绕过陆上队列，弓手压制试图飞渡的单位。

成对的定时地形变化会改变落脚点。过窄路前确认最后一个步兵能否跟上，飞兵留作接回掉队者。

开场将变化 ID 26–51 与 0–25 一一配对，各组由 delay 和 interval 控制。重画时需要同时核对两种状态。

## 地形与部署

![地形白模及部署](images/ch14x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　FLOOR_17 × 420、LAKE × 361、WALL × 79、STAIRS × 9、THRONE × 1。

**红方 32 人**　海盗×13、弓手×5、佣兵×4、龙骑士×4、贤者×2、德鲁伊×2、狂战士×1、神官×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 9 | 海盗×4、贤者×2、狂战士×1、佣兵×1、神官×1 |
| 东北 | 6 | 海盗×2、龙骑士×2、佣兵×1、弓手×1 |
| 西南 | 10 | 海盗×4、德鲁伊×2、佣兵×2、弓手×2 |
| 东南 | 7 | 海盗×3、弓手×2、龙骑士×2 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (22,6) | 红 UNKNOWN_88 | 龙骑士 Lv.16 | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| (24,6) | 红 UNKNOWN_88 | 龙骑士 Lv.16 | AXEREAVER | 00, 00, 0x09, 0x00 |
| (13,8) | 红 UNKNOWN_88 | 海盗 Lv.16 | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (21,8) | 红 UNKNOWN_88 | 海盗 Lv.18 | POISONAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (23,8) | 红 UNKNOWN_88 | 佣兵 Lv.18 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (25,8) | 红 UNKNOWN_88 | 海盗 Lv.18 | POISONAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (9,9) | 红 UNKNOWN_88 | 狂战士 Lv.9 | DEVILAXE | 00, 06, 0x21, 0x00 |
| (11,9) | 红 UNKNOWN_88 | 海盗 Lv.17 | POISONAXE | 00, 00, 0x09, 0x00 |
| (15,9) | 红 UNKNOWN_88 | 弓手 Lv.17 | STEELBOW | 00, 06, 0x29, 0x00 |
| (9,11) | 红 UNKNOWN_88 | 神官 Lv.16 | PHYSICSTAFF | 00, 06, 0x11, 0x00 |
| (9,12) | 红 UNKNOWN_88 | 海盗 Lv.15 | POISONAXE | 00, 06, 0x01, 0x00 |
| (13,12) | 红 UNKNOWN_B9 | 贤者 Lv.10 | ELFIRE, BOLTING | 03, 03, 0x01, 0x20 |
| (8,13) | 红 UNKNOWN_88 | 海盗 Lv.16 | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (9,14) | 红 UNKNOWN_88 | 佣兵 Lv.17 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (13,14) | 红 UNKNOWN_88 | 贤者 Lv.3 | BOLTING, ELFIRE, PHYSICSTAFF | 00, 03, 0x01, 0x20 |
| (8,15) | 红 UNKNOWN_88 | 弓手 Lv.16 | STEELBOW | 00, 06, 0x29, 0x00 |
| (12,17) | 红 UNKNOWN_88 | 德鲁伊 Lv.4 | ECLIPSE, PHYSICSTAFF | 0E, 06, 0x00, 0x20 |
| (14,17) | 红 UNKNOWN_88 | 德鲁伊 Lv.5 | NOSFERATU, MENDSTAFF | 00, 06 |
| (2,23) | 红 UNKNOWN_88 | 海盗 Lv.16 | POISONAXE | 00, 00, 0x09, 0x00 |
| (4,23) | 红 UNKNOWN_88 | 海盗 Lv.16 | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (13,23) | 红 UNKNOWN_88 | 海盗 Lv.16 | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (15,23) | 红 UNKNOWN_88 | 弓手 Lv.18 | STEELBOW | 00, 06, 0x29, 0x00 |
| (23,23) | 红 UNKNOWN_88 | 海盗 Lv.17 | POISONAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (27,23) | 红 UNKNOWN_88 | 龙骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| (3,24) | 红 UNKNOWN_88 | 佣兵 Lv.16 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (14,24) | 红 UNKNOWN_88 | 佣兵 Lv.18 | LANCEREAVER | 00, 06, 0x01, 0x00 |
| (25,24) | 红 UNKNOWN_88 | 海盗 Lv.17 | SWORDREAVER | 00, 06, 0x01, 0x00 |
| (3,25) | 红 UNKNOWN_88 | 弓手 Lv.16 | STEELBOW | 00, 06, 0x29, 0x00 |
| (13,25) | 红 UNKNOWN_88 | 海盗 Lv.16 | POISONAXE | 00, 00, 0x09, 0x00 |
| (15,25) | 红 UNKNOWN_88 | 弓手 Lv.18 | LONGBOW | 00, 06, 0x29, 0x00 |
| (23,25) | 红 UNKNOWN_88 | 海盗 Lv.17 | POISONAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (27,25) | 红 UNKNOWN_88 | 龙骑士 Lv.18 | AXEREAVER | 00, 06, 0x01, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 调用 AddChapter14xTimedMapChanges / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L7521) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter14x.c#L52) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (13,12) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch14x](../../../gameinfo/chapterinfo/events/ch14x.c#L40) · [UnitInfo_Unk_08684A94](../../../gameinfo/chapterinfo/chapterunits.c#L7521) · [UnitInfo_Unk_08684B44](../../../gameinfo/chapterinfo/chapterunits.c#L7537) · [EventScr_Chapter14X_Victory](../../../gameinfo/chapterinfo/event_scripts/chapter14x.c#L81)

底图 `MapTsa_Ch14x`，地形 `MapAsset04_TsaConf`，变化表 `MapChange_Ch14x`。

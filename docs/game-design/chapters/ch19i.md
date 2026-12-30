# 第 19I 章 · 低视距下的空袭

[章节总览](README.md) · [原始底图](images/ch19i-map.png) · `CHAPTER_19_I` · 32×22 · 初始视距 3

**目标**　制压 (28,3)

**去向**　20I

## 推进与取舍

西南起步向东北走。低视距叠加天马、隼骑和骑兵，水面或山脊无法保证侧翼安全。

先扩视野再让骑兵冲刺。T11 至 T16 的事件段里，若队伍拉成横穿全图的长线，后排很难得到弓手支援。

## 地形与部署

![地形白模及部署](images/ch19i-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PEAK × 366、PLAINS × 239、FOREST × 32、TILE_2E × 16、CLIFF × 15、MOUNTAIN × 11、TILE_2C × 8、FORT × 4、HOUSE × 4、BALLISTA × 3、LONGBALLISTA × 2、VILLAGE × 2、GATE_0B × 1、VENDOR × 1。

**红方 37 人**　天马骑士×12、骑士×8、弓手×5、隼骑士×4、重甲兵×2、圣骑士×2、神官骑士×2、德鲁伊×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 7 | 天马骑士×4、隼骑士×1、弓手×1、德鲁伊×1 |
| 东北 | 15 | 天马骑士×4、骑士×4、隼骑士×2、重甲兵×2、圣骑士×1、神官骑士×1、弓手×1 |
| 西南 | 1 | 弓手×1 |
| 东南 | 14 | 天马骑士×4、骑士×4、弓手×2、隼骑士×1、圣骑士×1、神官骑士×1、德鲁伊×1 |

**蓝方模板**　13 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (4,2) | 红 UNKNOWN_9A | 弓手 Lv.18 | IRONBOW, VULNERARY | 00, 03, 0x28, 0x00 |
| (28,3) | 红 UNKNOWN_60 | 隼骑士 Lv.9 | SPEAR | 03, 03, 0x02, 0x20 |
| (23,4) | 红 UNKNOWN_9A | 弓手 Lv.18 | IRONBOW, VULNERARY | 00, 03, 0x28, 0x00 |
| (27,4) | 红 UNKNOWN_9A | 重甲兵 Lv.18 | AXEREAVER, JAVELIN | 00, 03, 0x02, 0x00 |
| (29,4) | 红 UNKNOWN_9A | 重甲兵 Lv.18 | STEELLANCE, JAVELIN | 00, 03, 0x02, 0x00 |
| (4,5) | 红 UNKNOWN_99 | 隼骑士 Lv.6 | SILVERLANCE, ELIXIR | 00, 06, 0x02, 0x00 |
| (17,5) | 红 UNKNOWN_99 | 隼骑士 Lv.7 | SILVERLANCE, ELIXIR | 00, 06, 0x02, 0x00 |
| (2,6) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE, JAVELIN | 00, 09, 0x1A, 0x00 |
| (3,6) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE, JAVELIN | 00, 06, 0x02, 0x00 |
| (4,6) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE, VULNERARY | 00, 03, 0x02, 0x00 |
| (5,6) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE | 00, 03, 0x02, 0x00 |
| (16,6) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE | 00, 06, 0x02, 0x00 |
| (17,6) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE, JAVELIN | 00, 06, 0x02, 0x00 |
| (18,6) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE, VULNERARY | 00, 06, 0x02, 0x00 |
| (19,6) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE | 00, 09, 0x1A, 0x00 |
| (26,7) | 红 UNKNOWN_9A | 神官骑士 Lv.19 | MENDSTAFF, VULNERARY | 00, 06 |
| (25,8) | 红 UNKNOWN_9A | 骑士 Lv.19 | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| (27,8) | 红 UNKNOWN_9A | 骑士 Lv.18 | STEELLANCE, VULNERARY | 00, 06, 0x01, 0x00 |
| (11,9) | 红 UNKNOWN_9A | 德鲁伊 Lv.6 | PHYSICSTAFF, SLEEPSTAFF | 0E, 03, 0x10, 0x20 |
| (26,9) | 红 UNKNOWN_9A | 圣骑士 Lv.7 | SILVERLANCE, ELIXIR | 00, 06, 0x01, 0x00 |
| (25,10) | 红 UNKNOWN_9A | 骑士 Lv.18 | STEELSWORD, JAVELIN | 00, 06, 0x01, 0x00 |
| (27,10) | 红 UNKNOWN_9A | 骑士 Lv.18 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (22,13) | 红 UNKNOWN_9A | 弓手 Lv.18 | IRONBOW, VULNERARY | 00, 03, 0x28, 0x00 |
| (18,15) | 红 UNKNOWN_9A | 骑士 Lv.19 | STEELSWORD, JAVELIN | 00, 00, 0x0A, 0x00 |
| (19,15) | 红 UNKNOWN_9A | 骑士 Lv.18 | STEELSWORD, JAVELIN | 00, 09, 0x1A, 0x00 |
| (22,15) | 红 UNKNOWN_9A | 德鲁伊 Lv.6 | PHYSICSTAFF, SILENCESTAFF | 0E, 03, 0x10, 0x20 |
| (19,16) | 红 UNKNOWN_9A | 圣骑士 Lv.8 | SILVERLANCE, KNIGHTCREST | 00, 00, 0x0A, 0x00 |
| (20,16) | 红 UNKNOWN_9A | 神官骑士 Lv.19 | MENDSTAFF, VULNERARY | 00, 00, 0x08, 0x00 |
| (18,17) | 红 UNKNOWN_9A | 骑士 Lv.18 | STEELSWORD, VULNERARY | 00, 00, 0x0A, 0x00 |
| (19,17) | 红 UNKNOWN_9A | 骑士 Lv.18 | STEELSWORD | 00, 09, 0x18, 0x00 |
| (24,17) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE | 00, 03, 0x02, 0x00 |
| (29,17) | 红 UNKNOWN_9A | 弓手 Lv.18 | IRONBOW, VULNERARY | 00, 03, 0x28, 0x00 |
| (24,18) | 红 UNKNOWN_99 | 天马骑士 Lv.18 | STEELLANCE, JAVELIN | 00, 03, 0x02, 0x00 |
| (25,18) | 红 UNKNOWN_99 | 隼骑士 Lv.8 | SILVERLANCE, ELIXIR | 00, 03, 0x02, 0x00 |
| (13,19) | 红 UNKNOWN_9A | 弓手 Lv.18 | IRONBOW, VULNERARY | 00, 00, 0x28, 0x00 |
| (24,19) | 红 UNKNOWN_99 | 天马骑士 Lv.16 | STEELLANCE, VULNERARY | 00, 03, 0x02, 0x00 |
| (24,20) | 红 UNKNOWN_99 | 天马骑士 Lv.16 | STEELLANCE | 00, 09, 0x1A, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L4081) / [蓝1 NIIME (1,20)](../../../gameinfo/chapterinfo/chapterunits.c#L4100) / 移动 NIIME,2,20 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L22) | — |
| T11–15 红 | [红2 山贼×2 (13,21) (17,21)](../../../gameinfo/chapterinfo/chapterunits.c#L4150) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4196) | — |
| T13 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L50) | — |
| T16–20 红 | 含分支 · [红3 天马骑士×3 (1,1) (16,21) (18,1)](../../../gameinfo/chapterinfo/chapterunits.c#L4158) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L71) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (10,14) 访问 | 获得 AIRCALIBUR · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L85) | — |
| (10,13) 破坏 | — | — |
| (29,14) 访问 | 获得 ENERGYRING · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L103) | — |
| (29,13) 破坏 | — | — |
| (4,18) 道具店 | `ShopItems_Unk_0866A956` | — |
| (1,19) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L169) | — |
| (3,17) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L153) | — |
| (1,14) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L137) | — |
| (3,11) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L121) | — |
| (28,3) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch19c](../../../gameinfo/chapterinfo/events/ch19a.c#L52) · [UnitInfo_Unk_0867FA58](../../../gameinfo/chapterinfo/chapterunits.c#L4081) · [UnitInfo_Unk_0867FB58](../../../gameinfo/chapterinfo/chapterunits.c#L4107) · [EventScr_Unk_086715E0](../../../gameinfo/chapterinfo/event_scripts/chapter19a.c#L185)

底图 `MapTsa_Ch19c`，地形 `MapAsset09_TsaConf`，变化表 `MapChange_Ch19c`。

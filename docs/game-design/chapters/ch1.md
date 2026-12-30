# 第 1 章 · 绕湖与救村

[章节总览](README.md) · [原始底图](images/ch1-map.png) · `CHAPTER_1` · 18×21

**目标**　制压 (8,4)

**去向**　2

## 推进与取舍

罗伊从南侧北上。西岸窄路通向北村，东侧民居和红宝玉会吸引快马折返。两路要在城前重新合流。

T2 敌方派出劫掠者，T3 守将从 (8,6) 退上城门，T5 再来一批。保住北村可拿铁剑。调整湖宽时分别量骑兵到北村、步兵到城下的回合差。

[本章设计过程](../../../contents/maps/Chapter01/design/README.md)

## 地形与部署

![地形白模及部署](images/ch1-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 218、FOREST × 43、PEAK × 36、MOUNTAIN × 21、TILE_2E × 16、CLIFF × 13、SEA × 11、TILE_2C × 8、RIVER × 6、HOUSE × 3、VILLAGE × 2、GATE_0B × 1。

**红方 5 人**　战士×4、弓手×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 4 | 战士×3、弓手×1 |
| 东北 | 1 | 战士×1 |

**蓝方模板**　6 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (4,2) | 红 CHAPTER1_ARCHER | 弓手 Lv.1 | IRONBOW | 00, 06, 0x29, 0x00 |
| (4,3) | 红 CHAPTER1_BANDIT | 战士 Lv.1 | IRONAXE | 00, 06, 0x09, 0x00 |
| (7,5) | 红 CHAPTER1_BANDIT | 战士 Lv.1 | IRONAXE | 00, 03, 0x09, 0x00 |
| (9,5) | 红 CHAPTER1_BANDIT | 战士 Lv.1 | IRONAXE | 00, 03, 0x09, 0x00 |
| (8,6) | 红 CHAPTER1_4A | 战士 Lv.5 | STEELAXE | 03, 03, 0x09, 0x20 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [红5 战士×4、弓手×1 (4,2) (8,6) (4,3) (7,5) (9,5)](../../../gameinfo/chapterinfo/events/ch1.c#L57) / [蓝2 ROY、MARCUS (5,18) (4,17)](../../../gameinfo/chapterinfo/events/ch1.c#L36) / [蓝3 ALEN、BORS、WOLT (6,17) (6,19) (5,16)](../../../gameinfo/chapterinfo/events/ch1.c#L43) / [蓝1 LANCE (5,17)](../../../gameinfo/chapterinfo/events/ch1.c#L51) / 移动 LANCE,7,18 · [脚本](../../../gameinfo/chapterinfo/events/ch1.c#L96) | — |
| T1 红 | [查看事件](../../../gameinfo/chapterinfo/events/ch1.c#L142) | FLAG_CHAPTER1_TURN1 |
| T2 红 | [红1 角色默认职业×1 (10,7)](../../../gameinfo/chapterinfo/events/ch1.c#L90) · [脚本](../../../gameinfo/chapterinfo/events/ch1.c#L118) | — |
| T3 红 | [红4 战士×3、弓手×1 (11,9) (12,9) (14,7) (13,10)](../../../gameinfo/chapterinfo/events/ch1.c#L67) / 移动 CHAPTER1_4A,8,4 · [脚本](../../../gameinfo/chapterinfo/events/ch1.c#L125) | — |
| T5 红 | [红4 战士×4 (10,15) (11,14) (15,13) (11,18)](../../../gameinfo/chapterinfo/events/ch1.c#L76) · [脚本](../../../gameinfo/chapterinfo/events/ch1.c#L135) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (15,19) 访问 | 获得 REDGEM · [脚本](../../../gameinfo/chapterinfo/events/ch1.c#L154) | FLAG_CHAPTER1_VILLAGE |
| (15,18) 破坏 | — | FLAG_CHAPTER1_VILLAGE |
| (7,9) 访问 | 获得 IRONSWORD · [脚本](../../../gameinfo/chapterinfo/events/ch1.c#L171) | FLAG_CHAPTER1_TOPVILLAGE |
| (7,8) 破坏 | — | FLAG_CHAPTER1_TOPVILLAGE |
| (15,15) 访问 | [查看事件](../../../gameinfo/chapterinfo/events/ch1.c#L179) | — |
| (12,16) 访问 | [查看事件](../../../gameinfo/chapterinfo/events/ch1.c#L194) | — |
| (12,19) 访问 | [查看事件](../../../gameinfo/chapterinfo/events/ch1.c#L209) | — |
| (8,4) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Chapter1](../../../gameinfo/chapterinfo/events/ch1.c#L286) · [UnitInfo_Chapter1_BlueA](../../../gameinfo/chapterinfo/events/ch1.c#L36) · [UnitInfo_Chapter1_BlueB](../../../gameinfo/chapterinfo/events/ch1.c#L43) · [UnitInfo_Chapter1_Lance](../../../gameinfo/chapterinfo/events/ch1.c#L51) · [UnitInfo_Chapter1_RedA](../../../gameinfo/chapterinfo/events/ch1.c#L57) · [EventScr_Chapter1_Victory](../../../gameinfo/chapterinfo/events/ch1.c#L224)

底图 `MapTsa_Ch1`，地形 `TsaConf_Ch1`，变化表 `MapChange_Ch1`。

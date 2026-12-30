# 第 10A 章 · 南下穿越斧兵防线

[章节总览](README.md) · [原始底图](images/ch10a-map.png) · `CHAPTER_10_A` · 21×32

**目标**　制压 (18,29)

**去向**　11A

## 推进与取舍

从北向南纵贯全图，战士和佣兵混排，靠剑系处理战士时仍需防弓手。侧面村庄为冈萨雷斯、基斯的接应增加停顿。

T4、6 前后留出莉莉娜与罗伊的行动。后续多轮增援会逼迫前锋决定继续南冲还是回护访村队。

## 地形与部署

![地形白模及部署](images/ch10a-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 326、SEA × 126、RIVER × 76、CLIFF × 57、PEAK × 45、TILE_2E × 8、FOREST × 8、TILE_2C × 8、BRIDGE × 6、MOUNTAIN × 5、FORT × 3、VILLAGE × 1、BALLISTA × 1、HOUSE × 1、GATE_0B × 1。

**红方 23 人**　战士×9、佣兵×7、弓手×3、萨满×2、德鲁伊×1、狂战士×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 1 | 佣兵×1 |
| 东北 | 8 | 战士×5、佣兵×2、弓手×1 |
| 西南 | 3 | 弓手×2、佣兵×1 |
| 东南 | 11 | 战士×4、佣兵×3、萨满×2、德鲁伊×1、狂战士×1 |

**蓝方模板**　12 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (11,10) | 红 UNKNOWN_7C | 战士 Lv.10 | STEELAXE | 00, 00, 0x01, 0x00 |
| (13,10) | 红 UNKNOWN_7C | 战士 Lv.10 | HANDAXE | 00, 03, 0x01, 0x00 |
| (11,11) | 红 UNKNOWN_7C | 战士 Lv.11 | STEELAXE | 00, 03, 0x01, 0x00 |
| (13,11) | 红 UNKNOWN_7C | 战士 Lv.11 | STEELAXE, HANDAXE | 00, 03, 0x01, 0x00 |
| (11,12) | 红 UNKNOWN_7C | 佣兵 Lv.11 | STEELSWORD, VULNERARY | 00, 00, 0x01, 0x00 |
| (13,12) | 红 UNKNOWN_7C | 佣兵 Lv.12 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (10,13) | 红 UNKNOWN_7C | 佣兵 Lv.11 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (12,13) | 红 UNKNOWN_7C | 战士 Lv.14 | HALBERD, VULNERARY | 00, 00, 0x09, 0x00 |
| (14,13) | 红 UNKNOWN_7C | 弓手 Lv.10 | IRONBOW | 00, 00, 0x29, 0x00 |
| (12,18) | 红 UNKNOWN_7C | 佣兵 Lv.10 | KILLINGEDGE | 00, 06, 0x01, 0x00 |
| (6,19) | 红 UNKNOWN_7C | 弓手 Lv.10 | IRONBOW | 03, 03, 0x29, 0x00 |
| (10,19) | 红 UNKNOWN_7C | 佣兵 Lv.12 | STEELSWORD | 00, 03, 0x01, 0x00 |
| (11,19) | 红 UNKNOWN_7C | 战士 Lv.12 | STEELAXE | 00, 00, 0x09, 0x00 |
| (13,19) | 红 UNKNOWN_7C | 战士 Lv.11 | IRONAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (14,19) | 红 UNKNOWN_7C | 佣兵 Lv.11 | STEELSWORD | 00, 03, 0x01, 0x00 |
| (11,20) | 红 UNKNOWN_7C | 战士 Lv.11 | IRONAXE, HANDAXE | 00, 03, 0x01, 0x00 |
| (13,20) | 红 UNKNOWN_7C | 战士 Lv.11 | STEELAXE | 00, 03, 0x01, 0x00 |
| (12,21) | 红 UNKNOWN_7C | 狂战士 Lv.1 | STEELAXE, VULNERARY | 00, 03, 0x02, 0x00 |
| (10,22) | 红 UNKNOWN_7C | 弓手 Lv.13 | IRONBOW | 00, 06, 0x2A, 0x00 |
| (14,22) | 红 UNKNOWN_7C | 佣兵 Lv.11 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (18,29) | 红 UNKNOWN_53 | 德鲁伊 Lv.5 | NOSFERATU | 03, 03, 0x00, 0x20 |
| (14,30) | 红 UNKNOWN_7C | 萨满 Lv.12 | FLUX | 00, 00, 0x08, 0x00 |
| (19,30) | 红 UNKNOWN_7C | 萨满 Lv.12 | NOSFERATU | 00, 03, 0x01, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_106 / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L1851) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L22) | — |
| T4 绿 | [绿1 GEESE (18,12)](../../../gameinfo/chapterinfo/chapterunits.c#L1943) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L76) | — |
| T4 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1898) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1993) | — |
| 困难 T5 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1905) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L2002) | — |
| T6 红 | 含分支 · [红1 山贼×1 (18,31)](../../../gameinfo/chapterinfo/chapterunits.c#L1936) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L52) | — |
| T6 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1912) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L2011) | — |
| T7 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1898) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1993) | — |
| 困难 T8 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1905) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L2002) | — |
| T9 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1912) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L2011) | — |
| T10 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1898) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1993) | — |
| 困难 T11 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1905) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L2002) | — |
| T12 红 | [红1 海盗×1 (0,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1912) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L2011) | — |
| T13–18 红 | [红2 战士×2 (9,31) (11,31)](../../../gameinfo/chapterinfo/chapterunits.c#L1919) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L2020) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| LILINA → GONZALEZ | 转阵营 GONZALEZ,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L120) | FLAG_CHAPTER10A_6 |
| ROY → GEESE | 转阵营 GEESE,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L132) | FLAG_CHAPTER10A_7 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (18,17) 访问 | 获得 SWORDREAVER · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L144) | FLAG_CHAPTER10A_8 |
| (18,16) 破坏 | — | FLAG_CHAPTER10A_8 |
| (17,19) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L162) | — |
| (18,29) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch10a](../../../gameinfo/chapterinfo/events/ch10a.c#L56) · [UnitInfo_Unk_0867C898](../../../gameinfo/chapterinfo/chapterunits.c#L1851) · [UnitInfo_Unk_0867C968](../../../gameinfo/chapterinfo/chapterunits.c#L1869) · [EventScr_Unk_0866E2AC](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L178)

底图 `MapTsa_Ch10a`，地形 `MapAsset05_TsaConf`，变化表 `MapChange_Ch10a`。

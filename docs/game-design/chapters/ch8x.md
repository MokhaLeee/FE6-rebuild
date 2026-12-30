# 第 8X 章 · 火焰地板上的接力

[章节总览](README.md) · [原始底图](images/ch8x-map.png) · `CHAPTER_8X` · 26×26

**目标**　制压 (3,2)

**去向**　9

## 推进与取舍

从东南向西北绕行。战士数量多，佣兵掺在斧兵中，法师能趁前排停下时攻击。

火焰机关让等待也有成本。前锋过弯前先找能让治疗者停留的安全格，重画时把队尾也放进机关范围检查。

## 地形与部署

![地形白模及部署](images/ch8x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　ROAD × 265、WALL × 125、VALLEY × 105、PLAINS × 99、CLIFF × 50、FLOOR_17 × 28、STAIRS × 3、THRONE × 1。

**红方 31 人**　战士×14、佣兵×6、魔法师×5、弓手×3、剑士×2、勇者×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 8 | 战士×2、魔法师×2、勇者×1、弓手×1、剑士×1、佣兵×1 |
| 东北 | 13 | 战士×7、佣兵×3、魔法师×2、弓手×1 |
| 西南 | 6 | 战士×3、弓手×1、剑士×1、魔法师×1 |
| 东南 | 4 | 战士×2、佣兵×2 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (15,1) | 红 UNKNOWN_B3 | 战士 Lv.6 | STEELAXE | 00, 03, 0x02, 0x00 |
| (19,1) | 红 UNKNOWN_B3 | 战士 Lv.5 | IRONAXE, HANDAXE | 00, 03, 0x0A, 0x00 |
| (0,2) | 红 UNKNOWN_B3 | 战士 Lv.10 | STEELAXE | 00, 03, 0x02, 0x00 |
| (3,2) | 红 UNKNOWN_B5 | 勇者 Lv.1 | STEELBLADE, HANDAXE | 03, 03, 0x02, 0x20 |
| (6,2) | 红 UNKNOWN_B3 | 战士 Lv.10 | STEELAXE | 00, 03, 0x02, 0x00 |
| (14,2) | 红 UNKNOWN_B4 | 佣兵 Lv.10 | STEELSWORD, VULNERARY | 00, 03, 0x01, 0x20 |
| (15,3) | 红 UNKNOWN_B3 | 战士 Lv.6 | STEELAXE | 00, 03, 0x02, 0x00 |
| (20,3) | 红 UNKNOWN_B3 | 战士 Lv.5 | IRONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| (23,3) | 红 UNKNOWN_B3 | 佣兵 Lv.7 | STEELSWORD | 00, 03, 0x02, 0x00 |
| (25,3) | 红 UNKNOWN_B3 | 战士 Lv.6 | IRONAXE, HANDAXE | 00, 03, 0x0A, 0x00 |
| (3,4) | 红 UNKNOWN_B3 | 魔法师 Lv.12 | AIRCALIBUR, VULNERARY | 03, 03, 0x01, 0x20 |
| (24,4) | 红 UNKNOWN_B4 | 佣兵 Lv.6 | IRONSWORD, VULNERARY | 00, 03, 0x09, 0x00 |
| (24,8) | 红 UNKNOWN_B3 | 魔法师 Lv.6 | THUNDER, VULNERARY | 03, 03, 0x01, 0x20 |
| (14,9) | 红 UNKNOWN_B3 | 魔法师 Lv.8 | ELFIRE, VULNERARY | 03, 03, 0x01, 0x20 |
| (8,11) | 红 UNKNOWN_B3 | 魔法师 Lv.7 | ELFIRE, VULNERARY | 03, 03, 0x01, 0x20 |
| (13,11) | 红 UNKNOWN_B3 | 战士 Lv.6 | STEELAXE | 00, 03, 0x02, 0x00 |
| (15,11) | 红 UNKNOWN_B3 | 战士 Lv.6 | STEELAXE | 00, 03, 0x02, 0x00 |
| (24,11) | 红 UNKNOWN_B3 | 弓手 Lv.5 | STEELBOW | 00, 03, 0x2A, 0x00 |
| (3,12) | 红 UNKNOWN_B3 | 弓手 Lv.8 | STEELBOW | 00, 00, 0x0A, 0x00 |
| (6,12) | 红 UNKNOWN_B3 | 剑士 Lv.8 | ARMORSLAYER | 00, 03, 0x32, 0x00 |
| (10,12) | 红 UNKNOWN_B3 | 佣兵 Lv.10 | KILLINGEDGE, VULNERARY | 03, 03, 0x01, 0x20 |
| (8,13) | 红 UNKNOWN_B3 | 弓手 Lv.6 | STEELBOW | 03, 03, 0x2A, 0x00 |
| (23,13) | 红 UNKNOWN_B3 | 战士 Lv.6 | STEELAXE | 00, 00, 0x0A, 0x00 |
| (25,13) | 红 UNKNOWN_B3 | 战士 Lv.7 | STEELAXE, HANDAXE, DOORKEY | 00, 00, 0x2A, 0x00 |
| (16,21) | 红 UNKNOWN_B4 | 佣兵 Lv.3 | IRONSWORD | 00, 00, 0x02, 0x00 |
| (6,22) | 红 UNKNOWN_B3 | 战士 Lv.10 | HALBERD | 00, 00, 0x0A, 0x00 |
| (9,22) | 红 UNKNOWN_B3 | 剑士 Lv.6 | STEELSWORD, VULNERARY | 00, 00, 0x09, 0x00 |
| (12,22) | 红 UNKNOWN_B3 | 魔法师 Lv.5 | FIRE | 00, 00, 0x02, 0x00 |
| (3,23) | 红 UNKNOWN_B3 | 战士 Lv.5 | IRONAXE, HANDAXE | 00, 00, 0x02, 0x00 |
| (16,23) | 红 UNKNOWN_B4 | 佣兵 Lv.3 | STEELSWORD | 00, 00, 0x02, 0x00 |
| (6,24) | 红 UNKNOWN_B3 | 战士 Lv.5 | IRONAXE, HANDAXE | 00, 00, 0x02, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 调用 AddChapter8xFireTraps / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L7189) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter8x.c#L58) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (3,2) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch8x](../../../gameinfo/chapterinfo/events/ch8x.c#L40) · [UnitInfo_Unk_0868424C](../../../gameinfo/chapterinfo/chapterunits.c#L7189) · [UnitInfo_Unk_086842FC](../../../gameinfo/chapterinfo/chapterunits.c#L7205) · [EventScr_Unk_08674BB0](../../../gameinfo/chapterinfo/event_scripts/chapter8x.c#L84)

底图 `MapTsa_Ch8x`，地形 `MapAsset07_TsaConf`，变化表 `无`。

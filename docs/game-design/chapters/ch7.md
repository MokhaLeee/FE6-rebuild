# 第 7 章 · 城镇救援转攻城

[章节总览](README.md) · [原始底图](images/ch7-map.png) · `CHAPTER_7` · 21×28

**目标**　制压 (5,1)

**去向**　8

## 推进与取舍

先在街巷接应泽洛特、诺亚和特雷克，再收拢队伍北进。绕访各家会拉开骑兵和步兵的距离。

北侧整片区域与城门前窄条共用触发标志。飞兵提前越线也要考虑主队能否跟进，不能只测试从正门步行的情况。

## 地形与部署

![地形白模及部署](images/ch7-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　ROAD × 224、PLAINS × 91、TILE_2E × 82、WALL × 72、FOREST × 36、FLOOR_17 × 31、FENCE_19 × 20、STAIRS × 8、VILLAGE × 8、VILLAGE_CLOSED × 6、DOOR × 3、CHEST × 2、ARMORY × 2、THRONE × 1、VENDOR × 1、ARENA_08 × 1。

**红方 22 人**　重甲兵×5、弓手×4、骑士×3、龙骑士×2、神官×2、佣兵×2、魔法师×2、士兵×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 11 | 重甲兵×3、骑士×3、龙骑士×2、神官×1、魔法师×1、弓手×1 |
| 东北 | 4 | 神官×1、魔法师×1、士兵×1、弓手×1 |
| 西南 | 2 | 佣兵×1、重甲兵×1 |
| 东南 | 5 | 弓手×2、佣兵×1、重甲兵×1、士兵×1 |

**蓝方模板**　13 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (5,1) | 红 UNKNOWN_50 | 重甲兵 Lv.13 | SPEAR | 03, 03, 0x00, 0x20 |
| (6,5) | 红 UNKNOWN_75 | 魔法师 Lv.6 | ELFIRE | 00, 00, 0x19, 0x00 |
| (3,6) | 红 UNKNOWN_76 | 龙骑士 Lv.9 | STEELLANCE | 00, 06, 0x09, 0x00 |
| (9,6) | 红 UNKNOWN_76 | 龙骑士 Lv.10 | STEELLANCE, REDGEM | 00, 03, 0x09, 0x00 |
| (8,8) | 红 UNKNOWN_75 | 神官 Lv.7 | PHYSICSTAFF, VULNERARY | 0E, 03, 0x10, 0x00 |
| (11,8) | 红 UNKNOWN_75 | 神官 Lv.7 | PHYSICSTAFF, VULNERARY | 0E, 03, 0x10, 0x00 |
| (15,8) | 红 UNKNOWN_75 | 魔法师 Lv.6 | THUNDER | 00, 00, 0x19, 0x00 |
| (0,9) | 红 UNKNOWN_75 | 骑士 Lv.7 | IRONSWORD, JAVELIN | 00, 00, 0x01, 0x00 |
| (5,10) | 红 UNKNOWN_75 | 骑士 Lv.9 | STEELSWORD, JAVELIN | 00, 03, 0x01, 0x00 |
| (8,10) | 红 UNKNOWN_75 | 骑士 Lv.9 | STEELSWORD, JAVELIN | 00, 03, 0x01, 0x00 |
| (4,11) | 红 UNKNOWN_75 | 重甲兵 Lv.6 | JAVELIN, VULNERARY | 00, 06, 0x01, 0x00 |
| (10,11) | 红 UNKNOWN_75 | 重甲兵 Lv.6 | STEELLANCE, VULNERARY | 00, 06, 0x01, 0x00 |
| (0,13) | 红 UNKNOWN_75 | 弓手 Lv.10 | IRONBOW | 00, 00, 0x28, 0x00 |
| (17,13) | 红 UNKNOWN_75 | 士兵 Lv.11 | JAVELIN, VULNERARY | 00, 00, 0x01, 0x00 |
| (19,13) | 红 UNKNOWN_75 | 弓手 Lv.9 | IRONBOW | 00, 00, 0x28, 0x00 |
| (3,14) | 红 UNKNOWN_75 | 佣兵 Lv.6 | IRONSWORD | 00, 00, 0x01, 0x00 |
| (11,14) | 红 UNKNOWN_75 | 佣兵 Lv.6 | IRONSWORD | 00, 00, 0x01, 0x00 |
| (19,16) | 红 UNKNOWN_75 | 弓手 Lv.7 | STEELBOW | 00, 03, 0x28, 0x00 |
| (3,18) | 红 UNKNOWN_75 | 重甲兵 Lv.7 | JAVELIN | 00, 00, 0x01, 0x00 |
| (11,18) | 红 UNKNOWN_75 | 重甲兵 Lv.6 | STEELLANCE | 00, 00, 0x01, 0x00 |
| (17,19) | 红 UNKNOWN_75 | 士兵 Lv.11 | JAVELIN, VULNERARY | 00, 00, 0x01, 0x00 |
| (19,22) | 红 UNKNOWN_75 | 弓手 Lv.8 | STEELBOW | 00, 03, 0x28, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 置位 FLAG_CHAPTER7_9 / 移动 UNKNOWN_50,4,2 / [红1 将军×1 (5,1)](../../../gameinfo/chapterinfo/chapterunits.c#L1153) / 移动 UNKNOWN_50,5,2 / 移动 UNKNOWN_51,8,-1 / 退场 UNKNOWN_51 / 移动 UNKNOWN_50,5,1 / 检查 IsHard / [红5 骑士×2、重甲兵×2、龙骑士×1 (13,6) (6,12) (6,14) (17,16) (17,22)](../../../gameinfo/chapterinfo/chapterunits.c#L1103) / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L1056) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L34) | — |
| T2 蓝 | [绿2 ZELOT、TREC (13,16) (14,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1114) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L90) | — |
| T3 蓝 | [绿1 FIR (6,17)](../../../gameinfo/chapterinfo/chapterunits.c#L1160) / 移动 FIR,7,28 / 退场 FIR / [绿1 NOAH (6,19)](../../../gameinfo/chapterinfo/chapterunits.c#L1122) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L106) | — |
| T9 绿 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L134) | — |
| T10 绿 | 含分支 · [红4 骑士×4 (6,26) (5,26) (7,26) (8,26)](../../../gameinfo/chapterinfo/chapterunits.c#L1143) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L150) | — |
| 困难 T15 红 | [红4 骑士×4 (6,26) (5,26) (7,26) (8,26)](../../../gameinfo/chapterinfo/chapterunits.c#L1143) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1223) | — |
| 困难 T20 红 | [红4 骑士×4 (6,26) (5,26) (7,26) (8,26)](../../../gameinfo/chapterinfo/chapterunits.c#L1143) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1223) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_CHAPTER7_14 | 含分支 · [红8 士兵×4、魔法师×2、弓手×2 (3,0) (2,0) (1,0) (0,0) (7,0) (8,0) (9,0) (10,0)](../../../gameinfo/chapterinfo/chapterunits.c#L1129) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L163) | FLAG_CHAPTER7_5 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |
| (0,0) 至 (22,6) | 含分支 · 检查 IsBluePhase · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L78) | FLAG_CHAPTER7_14 |
| (5,7) 至 (8,7) | 含分支 · 检查 IsBluePhase · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L78) | FLAG_CHAPTER7_14 |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → ZELOT | 转阵营 ZELOT,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L176) | FLAG_CHAPTER7_6 |
| NOAH → ZELOT | 转阵营 ZELOT,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L236) | FLAG_CHAPTER7_6 |
| TREC → ZELOT | 转阵营 ZELOT,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L249) | FLAG_CHAPTER7_6 |
| ROY → NOAH | 转阵营 NOAH,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L188) | FLAG_CHAPTER7_7 |
| ZELOT → NOAH | 转阵营 NOAH,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L200) | FLAG_CHAPTER7_7 |
| ZELOT → TREC | 转阵营 TREC,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L212) | FLAG_CHAPTER7_8 |
| ROY → TREC | 转阵营 TREC,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L224) | FLAG_CHAPTER7_8 |
| ROY → ZELOT | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L262) | FLAG_CHAPTER7_9 |
| ZELOT → ROY | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L262) | FLAG_CHAPTER7_9 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (19,21) 访问 | 获得 HEROCREST · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L381) | — |
| (19,20) 破坏 | — | — |
| (1,18) 访问 | 获得 LONGBOW · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L273) | — |
| (1,17) 破坏 | — | — |
| (1,24) 访问 | 获得 TORCHSTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L291) | — |
| (1,23) 破坏 | — | — |
| (15,15) 访问 | 获得 ELIXIR · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L309) | — |
| (15,14) 破坏 | — | — |
| (13,18) 访问 | 获得 REDGEM · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L327) | — |
| (13,17) 破坏 | — | — |
| (15,21) 访问 | 获得 PHYSICSTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L345) | — |
| (15,20) 破坏 | — | — |
| (13,24) 访问 | 获得 KILLINGEDGE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L363) | — |
| (13,23) 破坏 | — | — |
| (19,15) 访问 | 获得 HORSESLAYER · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L399) | — |
| (19,14) 破坏 | — | — |
| (18,1) 宝箱 | RAPIER | — |
| (20,1) 宝箱 | BARRIERSTAFF | — |
| (14,10) 武器店 | `ShopItems_Unk_0866A84E` | — |
| (19,11) 武器店 | `ShopItems_Unk_0866A85E` | — |
| (2,12) 道具店 | `ShopItems_Unk_0866A86C` | — |
| (4,8) 门 | — | — |
| (5,8) 门 | — | — |
| (17,3) 门 | — | — |
| (5,1) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch7](../../../gameinfo/chapterinfo/events/ch7.c#L81) · [UnitInfo_Unk_0867B680](../../../gameinfo/chapterinfo/chapterunits.c#L1056) · [UnitInfo_Unk_0867B760](../../../gameinfo/chapterinfo/chapterunits.c#L1075) · [EventScr_Unk_0866D498](../../../gameinfo/chapterinfo/event_scripts/chapter7.c#L417)

底图 `MapTsa_Ch7`，地形 `MapAsset02_TsaConf`，变化表 `MapChange_Ch7`。

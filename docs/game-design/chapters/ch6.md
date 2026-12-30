# 第 6 章 · 两翼搜刮与中路突进

[章节总览](README.md) · [原始底图](images/ch6-map.png) · `CHAPTER_6` · 26×24

**目标**　制压 (12,1)

**去向**　7

## 推进与取舍

从南厅向北，重甲和士兵卡门，魔法师隔排输出。八个宝箱分摊在侧室，开锁者的行程决定能否同步搜完。

为罗伊预留与苏、凯丝接触的路线。全军离开南部后敌方阶段另有检查，最后一人北上也是节奏开关。

## 地形与部署

![地形白模及部署](images/ch6-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　ROOF × 206、PLAINS × 151、WALL × 129、FLOOR_17 × 112、DOOR × 10、STAIRS × 8、FOREST × 7、THRONE × 1。

**红方 28 人**　士兵×12、魔法师×7、重甲兵×6、佣兵×2、萨满×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 14 | 士兵×6、魔法师×4、重甲兵×3、萨满×1 |
| 东北 | 12 | 士兵×6、重甲兵×3、魔法师×3 |
| 西南 | 1 | 佣兵×1 |
| 东南 | 1 | 佣兵×1 |

**绿方 1 人**　游牧民×1

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (11,1) | 红 UNKNOWN_74 | 重甲兵 Lv.8 | IRONLANCE, JAVELIN | 03, 03, 0x02, 0x00 |
| (12,1) | 红 UNKNOWN_4F | 萨满 Lv.9 | FLUX | 03, 03, 0x00, 0x20 |
| (13,1) | 红 UNKNOWN_74 | 重甲兵 Lv.7 | STEELLANCE, JAVELIN | 03, 03, 0x02, 0x00 |
| (10,2) | 红 UNKNOWN_74 | 魔法师 Lv.4 | FIRE, VULNERARY | 00, 03, 0x01, 0x00 |
| (14,2) | 红 UNKNOWN_74 | 魔法师 Lv.4 | THUNDER, VULNERARY | 00, 03, 0x01, 0x00 |
| (4,3) | 红 UNKNOWN_74 | 魔法师 Lv.4 | THUNDER | 00, 03, 0x02, 0x00 |
| (6,3) | 红 UNKNOWN_74 | 重甲兵 Lv.5 | IRONLANCE, VULNERARY | 00, 03, 0x01, 0x00 |
| (18,3) | 红 UNKNOWN_74 | 重甲兵 Lv.5 | IRONLANCE, VULNERARY | 00, 00, 0x09, 0x00 |
| (20,3) | 红 UNKNOWN_74 | 魔法师 Lv.4 | FIRE | 00, 00, 0x0A, 0x00 |
| (4,5) | 红 UNKNOWN_74 | 士兵 Lv.9 | IRONLANCE | 00, 00, 0x0A, 0x00 |
| (6,5) | 红 UNKNOWN_74 | 士兵 Lv.9 | JAVELIN | 00, 03, 0x02, 0x00 |
| (12,5) | 红 UNKNOWN_74 | 魔法师 Lv.7 | THUNDER | 03, 03, 0x0A, 0x00 |
| (18,5) | 红 UNKNOWN_74 | 士兵 Lv.9 | JAVELIN | 00, 00, 0x0A, 0x00 |
| (20,5) | 红 UNKNOWN_74 | 士兵 Lv.9 | IRONLANCE | 00, 00, 0x0A, 0x00 |
| (12,7) | 红 UNKNOWN_74 | 重甲兵 Lv.7 | STEELLANCE | 00, 00, 0x02, 0x00 |
| (13,7) | 红 UNKNOWN_74 | 重甲兵 Lv.10 | IRONLANCE | 00, 00, 0x02, 0x00 |
| (7,8) | 红 UNKNOWN_74 | 士兵 Lv.8 | STEELLANCE | 00, 06, 0x02, 0x00 |
| (11,8) | 红 UNKNOWN_74 | 士兵 Lv.10 | JAVELIN | 00, 00, 0x0A, 0x00 |
| (12,8) | 红 UNKNOWN_74 | 士兵 Lv.9 | IRONLANCE | 00, 00, 0x0A, 0x00 |
| (13,8) | 红 UNKNOWN_74 | 士兵 Lv.10 | IRONLANCE | 00, 00, 0x0A, 0x00 |
| (14,8) | 红 UNKNOWN_74 | 士兵 Lv.9 | JAVELIN | 00, 03, 0x02, 0x00 |
| (18,8) | 红 UNKNOWN_74 | 士兵 Lv.7 | JAVELIN | 00, 06, 0x02, 0x00 |
| (2,9) | 绿 SUE | 游牧民 Lv.1 | 0 | 00, 03 |
| (6,9) | 红 UNKNOWN_74 | 士兵 Lv.10 | JAVELIN | 00, 00, 0x0A, 0x00 |
| (12,9) | 红 UNKNOWN_74 | 魔法师 Lv.4 | FIRE, VULNERARY | 00, 00, 0x09, 0x00 |
| (13,9) | 红 UNKNOWN_74 | 魔法师 Lv.3 | THUNDER, VULNERARY | 00, 00, 0x09, 0x00 |
| (19,9) | 红 UNKNOWN_74 | 士兵 Lv.9 | JAVELIN | 00, 00, 0x0A, 0x00 |
| (7,14) | 红 UNKNOWN_74 | 佣兵 Lv.5 | IRONSWORD | 00, 03, 0x02, 0x00 |
| (18,14) | 红 UNKNOWN_74 | 佣兵 Lv.5 | IRONSWORD | 00, 03, 0x02, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L750) / [蓝2 SAUL、DOROTHY (11,23) (14,23)](../../../gameinfo/chapterinfo/chapterunits.c#L766) / 移动 UNKNOWN_4F,13,10 / 移动 ROY,13,18 / 移动 UNKNOWN_4F,13,17 / 移动 UNKNOWN_4F,12,1 / 移动 ROY,12,20 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L22) | — |
| T1 红 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L115) | FLAG_CHAPTER6_13 |
| T5 红 | [红1 盗贼×1 (17,23)](../../../gameinfo/chapterinfo/chapterunits.c#L857) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L102) | FLAG_CHAPTER6_12 |
| 困难 T8 红 | [红4 弓手×2、士兵×2 (9,1) (10,1) (14,1) (15,1)](../../../gameinfo/chapterinfo/chapterunits.c#L864) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L995) | — |
| 困难 T12 红 | [红4 魔法师×2、士兵×2 (9,1) (10,1) (14,1) (15,1)](../../../gameinfo/chapterinfo/chapterunits.c#L874) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1004) | — |
| 困难 T16 红 | [红4 重甲兵×2、士兵×2 (9,1) (10,1) (14,1) (15,1)](../../../gameinfo/chapterinfo/chapterunits.c#L884) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1013) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_CHAPTER6_4 | 含分支 · 检查 Chapter6_CheckWestDoorReinforcements / [红4 士兵×2、重甲兵×1、弓手×1 (6,18) (5,18) (6,20) (5,20)](../../../gameinfo/chapterinfo/chapterunits.c#L809) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L68) | FLAG_CHAPTER6_7 |
| 已置位 FLAG_CHAPTER6_8 | 含分支 · 检查 Chapter6_CheckEastDoorReinforcements / [红4 士兵×2、重甲兵×1、弓手×1 (19,18) (20,18) (19,20) (20,20)](../../../gameinfo/chapterinfo/chapterunits.c#L819) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L85) | FLAG_CHAPTER6_11 |
| [Chapter6_CheckNoBlueInSouth](../../../src/Common/event/eventinfo.c#L364) 敌方阶段检查蓝军已撤离 (0,15) 至 (25,23) | [红3 重甲兵×1、弓手×1、士兵×1 (13,22) (12,22) (14,22)](../../../gameinfo/chapterinfo/chapterunits.c#L894) / [红3 士兵×2、魔法师×1 (12,22) (14,22) (13,22)](../../../gameinfo/chapterinfo/chapterunits.c#L903) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L132) | FLAG_CHAPTER6_14 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → SUE | 转阵营 SUE,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L143) | FLAG_CHAPTER6_15 |
| ROY → CATH | 含分支 · AI CATH,AI_A_06,AI_B_0C,0 / 置位 FLAG_103 / 置位 FLAG_104 / 转阵营 CATH,BLUE / 置位 FLAG_105 · [脚本](../../../gameinfo/chapterinfo/event_scripts/common.c#L55) | FLAG_CHAPTER6_16 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (22,8) 宝箱 | SHORTBOW | — |
| (23,9) 宝箱 | GODDESSICON | — |
| (22,10) 宝箱 | KILLERAXE | — |
| (23,13) 宝箱 | GOLD × 2000 | — |
| (22,15) 宝箱 | SILVERLANCE | — |
| (3,3) 宝箱 | UNLOCKSTAFF | — |
| (2,13) 宝箱 | GOLD × 5000 | — |
| (2,15) 宝箱 | GOLD × 3000 | — |
| (5,14) 门 | — | — |
| (5,9) 门 | — | — |
| (20,9) 门 | — | — |
| (20,14) 门 | — | — |
| (7,17) 门 | — | FLAG_CHAPTER6_4 |
| (8,4) 门 | 改格 6,4 / 改格 6,6 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L155) | — |
| (6,6) 门 | 改格 6,4 / 改格 6,6 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L155) | — |
| (19,6) 门 | 改格 19,4 / 改格 19,6 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L164) | — |
| (16,4) 门 | 改格 19,4 / 改格 19,6 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L164) | — |
| (19,17) 门 | — | FLAG_CHAPTER6_8 |
| (12,1) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch6](../../../gameinfo/chapterinfo/events/ch6.c#L67) · [UnitInfo_Unk_0867AFA0](../../../gameinfo/chapterinfo/chapterunits.c#L750) · [UnitInfo_Unk_0867B080](../../../gameinfo/chapterinfo/chapterunits.c#L774) · [EventScr_Unk_0866CDC8](../../../gameinfo/chapterinfo/event_scripts/chapter6.c#L173)

底图 `MapTsa_Ch6`，地形 `MapAsset03_TsaConf`，变化表 `MapChange_Ch6`。

# 试炼 C · 据点防守

[章节总览](README.md) · [原始底图](images/trial-c-map.png) · `CHAPTER_TRIAL_C` · 32×32

**目标**　守住 (10,14) 至 T21

**去向**　独立试炼

## 推进与取舍

围绕 (10,14) 组织防线，坚持到 T21。敌方阶段若红军站上该点就会进入失败判定。

骑兵沿地面推进，天马可以绕侧。T12 有多条记录，前排外推时至少要留人阻止飞兵直接落在据点。

源码注释对据点失守的含义仍有保留。可以确认的是红方阶段该格有红军时，脚本会执行 NextChapter(0)，结果画面待实机确认。

## 地形与部署

![地形白模及部署](images/trial-c-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 521、PEAK × 195、FOREST × 127、RIVER × 85、LAKE × 58、FORT × 12、BRIDGE × 10、TILE_2C × 8、LONGBALLISTA × 3、CLIFF × 2、BALLISTA × 2、GATE_0B × 1。

**红方 25 人**　骑士×8、天马骑士×8、狙击手×3、圣骑士×2、神官骑士×2、隼骑士×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 6 | 骑士×4、圣骑士×1、神官骑士×1 |
| 东北 | 12 | 骑士×4、天马骑士×4、狙击手×1、圣骑士×1、神官骑士×1、隼骑士×1 |
| 西南 | 5 | 狙击手×2、天马骑士×2、隼骑士×1 |
| 东南 | 2 | 天马骑士×2 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (23,1) | 红 UNKNOWN_9A | 天马骑士 Lv.17 | KILLERLANCE | 03, 18, 0x0C, 0x00 |
| (25,1) | 红 UNKNOWN_9A | 天马骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 18, 0x0C, 0x00 |
| (24,2) | 红 UNKNOWN_9A | 隼骑士 Lv.12 | SILVERLANCE | 00, 18, 0x0C, 0x00 |
| (2,3) | 红 UNKNOWN_9A | 神官骑士 Lv.17 | RECOVERSTAFF | 0E, 00, 0x0C, 0x00 |
| (23,3) | 红 UNKNOWN_9A | 天马骑士 Lv.17 | AXEREAVER | 00, 18, 0x0C, 0x00 |
| (25,3) | 红 UNKNOWN_9A | 天马骑士 Lv.17 | SPEAR | 00, 18, 0x0C, 0x00 |
| (2,4) | 红 UNKNOWN_9A | 圣骑士 Lv.12 | SILVERLANCE | 00, 00, 0x0C, 0x00 |
| (1,5) | 红 UNKNOWN_9A | 骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 00, 0x0C, 0x00 |
| (3,5) | 红 UNKNOWN_9A | 骑士 Lv.17 | SPEAR | 00, 00, 0x0C, 0x00 |
| (1,6) | 红 UNKNOWN_9A | 骑士 Lv.17 | KILLERLANCE | 00, 00, 0x0C, 0x00 |
| (3,6) | 红 UNKNOWN_9A | 骑士 Lv.17 | AXEREAVER | 00, 00, 0x0C, 0x00 |
| (23,12) | 红 UNKNOWN_9A | 骑士 Lv.17 | HORSESLAYER | 00, 00, 0x0C, 0x00 |
| (24,12) | 红 UNKNOWN_9A | 骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 00, 0x0C, 0x00 |
| (25,13) | 红 UNKNOWN_9A | 圣骑士 Lv.12 | SILVERLANCE | 00, 00, 0x0C, 0x00 |
| (26,13) | 红 UNKNOWN_9A | 神官骑士 Lv.17 | RECOVERSTAFF | 0E, 00, 0x0C, 0x00 |
| (23,14) | 红 UNKNOWN_9A | 骑士 Lv.17 | AXEREAVER | 00, 00, 0x0C, 0x00 |
| (24,14) | 红 UNKNOWN_9A | 骑士 Lv.17 | SPEAR | 00, 00, 0x0C, 0x00 |
| (16,15) | 红 UNKNOWN_9A | 狙击手 Lv.10 | STEELBOW | 00, 03, 0x2C, 0x20 |
| (8,22) | 红 UNKNOWN_9A | 狙击手 Lv.10 | STEELBOW | 00, 03, 0x2C, 0x20 |
| (3,23) | 红 UNKNOWN_9A | 狙击手 Lv.10 | STEELBOW | 00, 03, 0x2C, 0x20 |
| (14,29) | 红 UNKNOWN_9A | 天马骑士 Lv.17 | STEELLANCE | 03, 00, 0x0C, 0x00 |
| (16,29) | 红 UNKNOWN_9A | 天马骑士 Lv.17 | AXEREAVER | 00, 18, 0x0C, 0x00 |
| (15,30) | 红 UNKNOWN_9A | 隼骑士 Lv.12 | SILVERLANCE | 00, 00, 0x0C, 0x00 |
| (14,31) | 红 UNKNOWN_9A | 天马骑士 Lv.17 | SPEAR | 00, 18, 0x0C, 0x00 |
| (16,31) | 红 UNKNOWN_9A | 天马骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 18, 0x0C, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/trial_c.c#L22) | — |
| T4 红 | [红4 骑士×3、圣骑士×1 (26,26) (24,26) (25,27) (25,28)](../../../gameinfo/chapterinfo/chapterunits.c#L8870) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8950) | — |
| T8 红 | [红4 骑士×3、圣骑士×1 (15,2) (17,2) (16,1) (16,0)](../../../gameinfo/chapterinfo/chapterunits.c#L8880) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8959) | — |
| T12 红 | [红4 战士×4 (4,27) (2,28) (24,30) (21,30)](../../../gameinfo/chapterinfo/chapterunits.c#L8890) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8968) | — |
| T12 红 | [红4 战士×4 (2,3) (4,1) (26,4) (19,8)](../../../gameinfo/chapterinfo/chapterunits.c#L8900) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8977) | — |
| T16 红 | [红4 天马骑士×3、隼骑士×1 (27,4) (25,4) (24,3) (24,5)](../../../gameinfo/chapterinfo/chapterunits.c#L8910) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8986) | — |
| T18 红 | [红4 天马骑士×3、隼骑士×1 (5,31) (5,30) (4,29) (6,29)](../../../gameinfo/chapterinfo/chapterunits.c#L8920) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8995) | — |
| T21 蓝 | 转入 CHAPTER_TRIAL_C · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_c.c#L29) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| [TrialC_CheckRedOnTile](../../../src/Common/event/eventfunctions.c#L355) | 含分支 · 检查 IsRedPhase / 转入 0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_c.c#L40) | FLAG_3 |
| 已置位 FLAG_101 | 含分支 · 检查 IsRedPhase / 转入 0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_c.c#L40) | FLAG_3 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 源码定位

[ChapterEventInfo_Xmap3](../../../gameinfo/chapterinfo/events/trail3.c#L48) · [UnitInfo_Unk_08686A4C](../../../gameinfo/chapterinfo/chapterunits.c#L8823) · [UnitInfo_Unk_08686AFC](../../../gameinfo/chapterinfo/chapterunits.c#L8839) · [EventScr_Unk_08676088](../../../gameinfo/chapterinfo/event_scripts/trial_c.c#L29)

底图 `MapTsa_Xmap3`，地形 `MapAsset09_TsaConf`，变化表 `无`。

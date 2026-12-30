# 试炼 B · 雾中持久战

[章节总览](README.md) · [原始底图](images/trial-b-map.png) · `CHAPTER_TRIAL_B` · 32×32 · 初始视距 5

**目标**　坚持至 T21 蓝方阶段

**去向**　独立试炼

## 推进与取舍

在中央附近布置防线，撑到 T21。雾里步兵、天马、游牧民抵达时间不同，追击离队会削弱另一侧。

多组增援在同回合出现。按连续数回合接敌的方向轮换伤员，优先给治疗与补给留可退的中心区。

## 地形与部署

![地形白模及部署](images/trial-b-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 753、PEAK × 94、CLIFF × 59、RIVER × 41、SEA × 29、FOREST × 27、FORT × 19、BRIDGE × 2。

**红方 21 人**　佣兵×3、战士×3、魔法师×3、弓手×3、天马骑士×3、游牧民×2、勇者×1、狂战士×1、狙击手×1、德鲁伊×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 6 | 弓手×2、天马骑士×1、战士×1、魔法师×1、德鲁伊×1 |
| 东北 | 6 | 佣兵×2、战士×1、魔法师×1、狙击手×1、游牧民×1 |
| 西南 | 5 | 魔法师×1、佣兵×1、天马骑士×1、游牧民×1、勇者×1 |
| 东南 | 4 | 弓手×1、天马骑士×1、战士×1、狂战士×1 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (17,1) | 红 UNKNOWN_7A | 狙击手 Lv.10 | SILVERBOW | 00, 00, 0x2C, 0x00 |
| (6,3) | 红 UNKNOWN_7A | 弓手 Lv.20 | LONGBOW | 00, 00, 0x0C, 0x00 |
| (20,4) | 红 UNKNOWN_7A | 佣兵 Lv.20 | SILVERSWORD | 00, 00, 0x2C, 0x00 |
| (13,5) | 红 UNKNOWN_7A | 弓手 Lv.20 | SILVERBOW | 00, 00, 0x0C, 0x00 |
| (27,5) | 红 UNKNOWN_7A | 游牧民 Lv.20 | SHORTBOW | 00, 00, 0x0C, 0x00 |
| (11,8) | 红 UNKNOWN_7A | 天马骑士 Lv.20 | STEELLANCE, JAVELIN | 00, 00, 0x0C, 0x00 |
| (21,8) | 红 UNKNOWN_7A | 战士 Lv.20 | STEELAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| (8,10) | 红 UNKNOWN_7A | 战士 Lv.20 | KILLERAXE | 00, 00, 0x0C, 0x00 |
| (17,10) | 红 UNKNOWN_7A | 佣兵 Lv.20 | STEELSWORD | 00, 00, 0x0C, 0x00 |
| (23,13) | 红 UNKNOWN_7A | 魔法师 Lv.20 | ELFIRE | 00, 00, 0x0C, 0x00 |
| (1,14) | 红 UNKNOWN_7A | 德鲁伊 Lv.10 | FLUX, SLEEPSTAFF | 00, 00, 0x2C, 0x00 |
| (7,14) | 红 UNKNOWN_7A | 魔法师 Lv.20 | BOLTING, FIRE | 00, 00, 0x0C, 0x00 |
| (26,16) | 红 UNKNOWN_7A | 狂战士 Lv.10 | STEELAXE, HANDAXE | 00, 00, 0x2C, 0x00 |
| (3,18) | 红 UNKNOWN_7A | 天马骑士 Lv.20 | SPEAR | 00, 00, 0x0C, 0x00 |
| (23,18) | 红 UNKNOWN_7A | 弓手 Lv.20 | STEELBOW | 00, 00, 0x0C, 0x00 |
| (10,19) | 红 UNKNOWN_7A | 佣兵 Lv.20 | LIGHTBRAND | 00, 00, 0x0C, 0x00 |
| (20,20) | 红 UNKNOWN_7A | 天马骑士 Lv.20 | SILVERLANCE | 00, 00, 0x0C, 0x00 |
| (16,21) | 红 UNKNOWN_7A | 战士 Lv.20 | SILVERAXE | 00, 00, 0x0C, 0x00 |
| (9,23) | 红 UNKNOWN_7A | 勇者 Lv.10 | LIGHTBRAND | 00, 00, 0x2C, 0x00 |
| (1,26) | 红 UNKNOWN_7A | 游牧民 Lv.20 | SHORTBOW | 00, 00, 0x0C, 0x00 |
| (13,29) | 红 UNKNOWN_7A | 魔法师 Lv.20 | AIRCALIBUR | 00, 00, 0x0C, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/trial_b.c#L22) | — |
| T3 红 | [红1 佣兵×1 (20,4)](../../../gameinfo/chapterinfo/chapterunits.c#L8510) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8649) | — |
| T3 红 | [红1 游牧民×1 (1,25)](../../../gameinfo/chapterinfo/chapterunits.c#L8615) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8784) | — |
| T3 红 | [红1 天马骑士×1 (3,18)](../../../gameinfo/chapterinfo/chapterunits.c#L8608) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8775) | — |
| T4 红 | [红1 战士×1 (21,8)](../../../gameinfo/chapterinfo/chapterunits.c#L8517) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8658) | — |
| T4 红 | [红1 弓手×1 (6,3)](../../../gameinfo/chapterinfo/chapterunits.c#L8601) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8766) | — |
| T4 红 | [红1 佣兵×1 (10,19)](../../../gameinfo/chapterinfo/chapterunits.c#L8580) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8739) | — |
| T5 红 | [红1 魔法师×1 (23,13)](../../../gameinfo/chapterinfo/chapterunits.c#L8524) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8667) | — |
| T5 红 | [红1 魔法师×1 (7,14)](../../../gameinfo/chapterinfo/chapterunits.c#L8594) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8757) | — |
| T5 红 | [红1 战士×1 (8,10)](../../../gameinfo/chapterinfo/chapterunits.c#L8587) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8748) | — |
| T7 红 | [红1 弓手×1 (23,18)](../../../gameinfo/chapterinfo/chapterunits.c#L8531) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8676) | — |
| T7 红 | [红1 战士×1 (8,10)](../../../gameinfo/chapterinfo/chapterunits.c#L8587) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8748) | — |
| T7 红 | [红1 魔法师×1 (7,14)](../../../gameinfo/chapterinfo/chapterunits.c#L8594) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8757) | — |
| T8 红 | [红1 天马骑士×1 (20,20)](../../../gameinfo/chapterinfo/chapterunits.c#L8538) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8685) | — |
| T8 红 | [红1 佣兵×1 (10,19)](../../../gameinfo/chapterinfo/chapterunits.c#L8580) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8739) | — |
| T8 红 | [红1 弓手×1 (6,3)](../../../gameinfo/chapterinfo/chapterunits.c#L8601) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8766) | — |
| T9 红 | [红1 佣兵×1 (17,10)](../../../gameinfo/chapterinfo/chapterunits.c#L8545) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8694) | — |
| T9 红 | [红1 天马骑士×1 (11,8)](../../../gameinfo/chapterinfo/chapterunits.c#L8573) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8730) | — |
| T9 红 | [红1 天马骑士×1 (3,18)](../../../gameinfo/chapterinfo/chapterunits.c#L8608) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8775) | — |
| T11 红 | [红1 战士×1 (16,21)](../../../gameinfo/chapterinfo/chapterunits.c#L8552) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8703) | — |
| T11 红 | [红1 弓手×1 (13,5)](../../../gameinfo/chapterinfo/chapterunits.c#L8566) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8721) | — |
| T11 红 | [红1 游牧民×1 (1,25)](../../../gameinfo/chapterinfo/chapterunits.c#L8615) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8784) | — |
| T12 红 | [红1 魔法师×1 (13,29)](../../../gameinfo/chapterinfo/chapterunits.c#L8559) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8712) | — |
| T12 红 | [红1 战士×1 (16,21)](../../../gameinfo/chapterinfo/chapterunits.c#L8552) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8703) | — |
| T12 红 | [红1 佣兵×1 (20,4)](../../../gameinfo/chapterinfo/chapterunits.c#L8510) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8649) | — |
| T13 红 | [红1 弓手×1 (13,5)](../../../gameinfo/chapterinfo/chapterunits.c#L8566) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8721) | — |
| T13 红 | [红1 游牧民×1 (27,5)](../../../gameinfo/chapterinfo/chapterunits.c#L8622) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8793) | — |
| T13 红 | [红1 战士×1 (21,8)](../../../gameinfo/chapterinfo/chapterunits.c#L8517) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8658) | — |
| T15 红 | [红1 天马骑士×1 (11,8)](../../../gameinfo/chapterinfo/chapterunits.c#L8573) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8730) | — |
| T15 红 | [红1 佣兵×1 (17,10)](../../../gameinfo/chapterinfo/chapterunits.c#L8545) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8694) | — |
| T15 红 | [红1 魔法师×1 (23,13)](../../../gameinfo/chapterinfo/chapterunits.c#L8524) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8667) | — |
| T16 红 | [红1 佣兵×1 (10,19)](../../../gameinfo/chapterinfo/chapterunits.c#L8580) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8739) | — |
| T16 红 | [红1 天马骑士×1 (20,20)](../../../gameinfo/chapterinfo/chapterunits.c#L8538) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8685) | — |
| T16 红 | [红1 弓手×1 (23,18)](../../../gameinfo/chapterinfo/chapterunits.c#L8531) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8676) | — |
| T17 红 | [红1 战士×1 (8,10)](../../../gameinfo/chapterinfo/chapterunits.c#L8587) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8748) | — |
| T17 红 | [红1 弓手×1 (23,18)](../../../gameinfo/chapterinfo/chapterunits.c#L8531) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8676) | — |
| T17 红 | [红1 天马骑士×1 (20,20)](../../../gameinfo/chapterinfo/chapterunits.c#L8538) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8685) | — |
| T18 红 | [红1 魔法师×1 (7,14)](../../../gameinfo/chapterinfo/chapterunits.c#L8594) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8757) | — |
| T18 红 | [红1 魔法师×1 (23,13)](../../../gameinfo/chapterinfo/chapterunits.c#L8524) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8667) | — |
| T18 红 | [红1 游牧民×1 (27,5)](../../../gameinfo/chapterinfo/chapterunits.c#L8622) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8793) | — |
| T21 蓝 | 转入 CHAPTER_TRIAL_B · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_b.c#L29) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 转入 0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_b.c#L40) | FLAG_3 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 源码定位

[ChapterEventInfo_Xmap2](../../../gameinfo/chapterinfo/events/trail2.c#L80) · [UnitInfo_Unk_08686498](../../../gameinfo/chapterinfo/chapterunits.c#L8467) · [UnitInfo_Unk_08686548](../../../gameinfo/chapterinfo/chapterunits.c#L8483) · [EventScr_Unk_08676038](../../../gameinfo/chapterinfo/event_scripts/trial_b.c#L29)

底图 `MapTsa_Xmap2`，地形 `MapAsset05_TsaConf`，变化表 `MapChange_Ch10a`。

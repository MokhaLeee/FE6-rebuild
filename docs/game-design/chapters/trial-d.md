# 试炼 D · 清场后追击

[章节总览](README.md) · [原始底图](images/trial-d-map.png) · `CHAPTER_TRIAL_D` · 32×32

**目标**　清场后击破指定狂战士

**去向**　独立试炼

## 推进与取舍

从中部向外围清敌，海盗和飞龙容易停在陆军难以迅速抵达的位置。先清机动敌人再围剿余部。

非蓝军清空会设置章节标志并加载下一组。随后还需检查指定狂战士 PID_UNKNOWN_DA 的击破，首轮清空前先调整阵形。

## 地形与部署

![地形白模及部署](images/trial-d-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　SEA × 443、PLAINS × 351、CLIFF × 169、FOREST × 41、FORT × 20。

**红方 26 人**　海盗×9、佣兵×5、龙骑士×4、狂战士×2、弓手×2、贤者×1、德鲁伊×1、龙骑将×1、狙击手×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 狂战士×2、海盗×1、龙骑士×1、佣兵×1 |
| 东北 | 8 | 海盗×3、龙骑士×2、佣兵×2、弓手×1 |
| 西南 | 7 | 佣兵×2、海盗×1、德鲁伊×1、龙骑士×1、龙骑将×1、弓手×1 |
| 东南 | 6 | 海盗×4、贤者×1、狙击手×1 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (7,2) | 红 UNKNOWN_A5 | 狂战士 Lv.10 | KILLERAXE | 00, 00, 0x0C, 0x00 |
| (14,2) | 红 UNKNOWN_A5 | 狂战士 Lv.10 | SILVERAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| (17,2) | 红 UNKNOWN_A5 | 海盗 Lv.15 | STEELAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| (28,2) | 红 UNKNOWN_A5 | 龙骑士 Lv.18 | SPEAR | 00, 00, 0x0C, 0x00 |
| (23,5) | 红 UNKNOWN_A5 | 海盗 Lv.17 | POISONAXE | 00, 00, 0x0C, 0x00 |
| (4,6) | 红 UNKNOWN_A5 | 龙骑士 Lv.18 | STEELLANCE | 00, 00, 0x0C, 0x00 |
| (10,6) | 红 UNKNOWN_A5 | 海盗 Lv.15 | POISONAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| (23,7) | 红 UNKNOWN_A5 | 海盗 Lv.17 | STEELAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| (14,10) | 红 UNKNOWN_A5 | 佣兵 Lv.10 | STEELSWORD | 00, 00, 0x0C, 0x00 |
| (19,10) | 红 UNKNOWN_A5 | 佣兵 Lv.11 | STEELSWORD | 00, 00, 0x0C, 0x00 |
| (20,12) | 红 UNKNOWN_A5 | 佣兵 Lv.10 | STEELSWORD | 00, 00, 0x0C, 0x00 |
| (28,12) | 红 UNKNOWN_A5 | 龙骑士 Lv.18 | HORSESLAYER, JAVELIN | 00, 00, 0x0C, 0x00 |
| (21,15) | 红 UNKNOWN_A5 | 弓手 Lv.14 | LONGBOW | 00, 00, 0x0C, 0x00 |
| (12,17) | 红 UNKNOWN_A5 | 佣兵 Lv.11 | STEELSWORD | 00, 00, 0x0C, 0x00 |
| (22,17) | 红 UNKNOWN_A5 | 贤者 Lv.15 | ELFIRE, MENDSTAFF | 00, 00, 0x0C, 0x00 |
| (10,18) | 红 UNKNOWN_A5 | 德鲁伊 Lv.15 | NOSFERATU, PHYSICSTAFF | 00, 00, 0x0C, 0x00 |
| (15,18) | 红 UNKNOWN_A5 | 弓手 Lv.15 | KILLERBOW | 00, 00, 0x0C, 0x00 |
| (14,19) | 红 UNKNOWN_A5 | 佣兵 Lv.10 | STEELSWORD | 00, 00, 0x0C, 0x00 |
| (19,20) | 红 UNKNOWN_A5 | 狙击手 Lv.15 | LONGBOW | 00, 00, 0x0C, 0x00 |
| (27,21) | 红 UNKNOWN_A5 | 海盗 Lv.16 | POISONAXE | 00, 00, 0x0C, 0x00 |
| (26,23) | 红 UNKNOWN_A5 | 海盗 Lv.15 | STEELAXE | 00, 00, 0x0C, 0x00 |
| (6,25) | 红 UNKNOWN_A5 | 龙骑士 Lv.15 | KILLERLANCE | 00, 00, 0x0C, 0x00 |
| (15,26) | 红 UNKNOWN_A5 | 海盗 Lv.16 | POISONAXE | 00, 00, 0x0C, 0x00 |
| (17,26) | 红 UNKNOWN_A5 | 海盗 Lv.17 | POISONAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| (9,28) | 红 UNKNOWN_A5 | 龙骑将 Lv.7 | SILVERLANCE, SPEAR | 00, 00, 0x0C, 0x00 |
| (22,28) | 红 UNKNOWN_A5 | 海盗 Lv.15 | POISONAXE | 00, 00, 0x0C, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/trial_d.c#L22) | — |
| T3 红 | [红7 海盗×3、龙骑士×2、狂战士×1、贤者×1 (7,2) (10,6) (28,2) (27,21) (26,23) (22,17) (4,6)](../../../gameinfo/chapterinfo/chapterunits.c#L9062) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9126) | — |
| T4 红 | [红6 海盗×3、狂战士×1、龙骑士×1、德鲁伊×1 (14,2) (17,2) (28,12) (15,26) (17,26) (10,18)](../../../gameinfo/chapterinfo/chapterunits.c#L9075) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9135) | — |
| T5 红 | [红6 海盗×3、龙骑士×1、龙骑将×1、狙击手×1 (23,5) (23,7) (22,28) (6,25) (9,28) (19,20)](../../../gameinfo/chapterinfo/chapterunits.c#L9087) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9144) | — |
| T6 红 | [红7 海盗×3、龙骑士×2、狂战士×1、贤者×1 (7,2) (10,6) (28,2) (27,21) (26,23) (22,17) (4,6)](../../../gameinfo/chapterinfo/chapterunits.c#L9062) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9126) | — |
| T7 红 | [红6 海盗×3、狂战士×1、龙骑士×1、德鲁伊×1 (14,2) (17,2) (28,12) (15,26) (17,26) (10,18)](../../../gameinfo/chapterinfo/chapterunits.c#L9075) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9135) | — |
| T8 红 | [红6 海盗×3、龙骑士×1、龙骑将×1、狙击手×1 (23,5) (23,7) (22,28) (6,25) (9,28) (19,20)](../../../gameinfo/chapterinfo/chapterunits.c#L9087) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9144) | — |
| T9 红 | [红7 海盗×3、龙骑士×2、狂战士×1、贤者×1 (7,2) (10,6) (28,2) (27,21) (26,23) (22,17) (4,6)](../../../gameinfo/chapterinfo/chapterunits.c#L9062) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9126) | — |
| T10 红 | [红6 海盗×3、狂战士×1、龙骑士×1、德鲁伊×1 (14,2) (17,2) (28,12) (15,26) (17,26) (10,18)](../../../gameinfo/chapterinfo/chapterunits.c#L9075) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9135) | — |
| T11 红 | [红6 海盗×3、龙骑士×1、龙骑将×1、狙击手×1 (23,5) (23,7) (22,28) (6,25) (9,28) (19,20)](../../../gameinfo/chapterinfo/chapterunits.c#L9087) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9144) | — |
| T12 红 | [红7 海盗×3、龙骑士×2、狂战士×1、贤者×1 (7,2) (10,6) (28,2) (27,21) (26,23) (22,17) (4,6)](../../../gameinfo/chapterinfo/chapterunits.c#L9062) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9126) | — |
| T13 红 | [红6 海盗×3、狂战士×1、龙骑士×1、德鲁伊×1 (14,2) (17,2) (28,12) (15,26) (17,26) (10,18)](../../../gameinfo/chapterinfo/chapterunits.c#L9075) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9135) | — |
| T14 红 | [红6 海盗×3、龙骑士×1、龙骑将×1、狙击手×1 (23,5) (23,7) (22,28) (6,25) (9,28) (19,20)](../../../gameinfo/chapterinfo/chapterunits.c#L9087) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9144) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| [AreAllNonBlueUnitsDead](../../../src/Common/event/eventfunctions.c#L656) | [红1 狂战士×1 (3,16)](../../../gameinfo/chapterinfo/chapterunits.c#L9099) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L9153) | FLAG_CHAPTER_BASE |
| [TrialD_CheckBerserkerDefeated](../../../src/Common/event/eventfunctions.c#L363) | 转入 CHAPTER_TRIAL_D · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_d.c#L29) | FLAG_3 |
| 已置位 FLAG_101 | 转入 0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_d.c#L40) | FLAG_3 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 源码定位

[ChapterEventInfo_Xmap4](../../../gameinfo/chapterinfo/events/trail4.c#L54) · [UnitInfo_Unk_08686F24](../../../gameinfo/chapterinfo/chapterunits.c#L9014) · [UnitInfo_Unk_08686FD4](../../../gameinfo/chapterinfo/chapterunits.c#L9030) · [EventScr_Unk_08676104](../../../gameinfo/chapterinfo/event_scripts/trial_d.c#L29)

底图 `MapTsa_Xmap4`，地形 `MapAsset01_TsaConf`，变化表 `无`。

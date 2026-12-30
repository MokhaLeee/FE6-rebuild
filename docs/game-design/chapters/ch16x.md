# 第 16X 章 · 箭雨下穿越中轴

[章节总览](README.md) · [原始底图](images/ch16x-map.png) · `CHAPTER_16X` · 31×32

**目标**　制压 (15,2)

**去向**　按经验分线

## 推进与取舍

从底部正中向北，骑兵与重甲限制横移，魔法师让高防单位无法一直占住通道。

箭矢机关改变可停留的列。T8、10 与 T18、20 两段事件之间要让后队通过，避免整队挤在同一条受击线上。

苏与辛累计获得的经验之和严格大于缇特与夏妮之和时走 17S，持平或更低走 17I。

## 地形与部署

![地形白模及部署](images/ch16x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　WALL × 401、FLOOR_17 × 394、TILE_00 × 128、STAIRS × 68、THRONE × 1。

**红方 31 人**　魔法师×6、骑士×6、重甲兵×4、佣兵×4、主教×3、贤者×2、圣骑士×2、弓手×2、狙击手×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 9 | 主教×2、重甲兵×2、贤者×2、魔法师×2、狙击手×1 |
| 东北 | 6 | 重甲兵×2、魔法师×2、主教×1、狙击手×1 |
| 西南 | 8 | 骑士×3、佣兵×2、魔法师×1、弓手×1、圣骑士×1 |
| 东南 | 8 | 骑士×3、佣兵×2、魔法师×1、圣骑士×1、弓手×1 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (5,0) | 红 UNKNOWN_C7 | 主教 Lv.6 | PURGE, LIGHTNING, PHYSICSTAFF | 0E, 03, 0x10, 0x00 |
| (25,0) | 红 UNKNOWN_C7 | 主教 Lv.6 | PURGE, DIVINE, PHYSICSTAFF | 0E, 03, 0x10, 0x00 |
| (15,2) | 红 UNKNOWN_C6 | 主教 Lv.12 | DIVINE, BERSERKSTAFF | 03, 03, 0x11, 0x20 |
| (12,5) | 红 UNKNOWN_C7 | 魔法师 Lv.14 | BOLTING, FIRE | 03, 03, 0x01, 0x00 |
| (15,5) | 红 UNKNOWN_C7 | 贤者 Lv.4 | SILENCESTAFF, AIRCALIBUR | 00, 06, 0x01, 0x00 |
| (18,5) | 红 UNKNOWN_C7 | 魔法师 Lv.13 | BOLTING, THUNDER | 03, 03, 0x01, 0x00 |
| (11,7) | 红 UNKNOWN_C7 | 重甲兵 Lv.15 | HORSESLAYER | 00, 03, 0x01, 0x00 |
| (19,7) | 红 UNKNOWN_C7 | 重甲兵 Lv.15 | SILVERLANCE | 00, 03, 0x01, 0x00 |
| (9,10) | 红 UNKNOWN_C7 | 狙击手 Lv.14 | LONGBOW | 03, 03, 0x29, 0x00 |
| (21,10) | 红 UNKNOWN_C7 | 狙击手 Lv.14 | LONGBOW | 03, 03, 0x29, 0x00 |
| (5,11) | 红 UNKNOWN_C7 | 魔法师 Lv.12 | AIRCALIBUR | 00, 03, 0x01, 0x00 |
| (25,11) | 红 UNKNOWN_C7 | 魔法师 Lv.13 | AIRCALIBUR | 00, 03, 0x01, 0x00 |
| (15,13) | 红 UNKNOWN_C7 | 贤者 Lv.5 | BOLTING | 03, 06, 0x01, 0x00 |
| (11,15) | 红 UNKNOWN_C7 | 重甲兵 Lv.14 | STEELLANCE | 00, 03, 0x01, 0x00 |
| (19,15) | 红 UNKNOWN_C7 | 重甲兵 Lv.14 | STEELLANCE | 00, 03, 0x01, 0x00 |
| (27,16) | 红 UNKNOWN_C7 | 骑士 Lv.15 | AXEREAVER, VULNERARY | 00, 03, 0x01, 0x00 |
| (5,17) | 红 UNKNOWN_C7 | 骑士 Lv.15 | AXEREAVER, VULNERARY | 00, 03, 0x01, 0x00 |
| (9,17) | 红 UNKNOWN_C7 | 魔法师 Lv.13 | ELFIRE | 00, 00, 0x09, 0x00 |
| (12,17) | 红 UNKNOWN_C7 | 佣兵 Lv.14 | STEELSWORD, VULNERARY | 03, 03 |
| (18,17) | 红 UNKNOWN_C7 | 佣兵 Lv.15 | STEELSWORD, VULNERARY | 03, 03 |
| (21,17) | 红 UNKNOWN_C7 | 魔法师 Lv.14 | ELFIRE | 00, 00, 0x09, 0x00 |
| (25,17) | 红 UNKNOWN_C7 | 圣骑士 Lv.6 | SILVERLANCE | 00, 06, 0x01, 0x00 |
| (3,18) | 红 UNKNOWN_C7 | 圣骑士 Lv.6 | SILVERLANCE | 00, 06, 0x01, 0x00 |
| (3,20) | 红 UNKNOWN_C7 | 骑士 Lv.15 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (5,20) | 红 UNKNOWN_C7 | 骑士 Lv.14 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (25,20) | 红 UNKNOWN_C7 | 骑士 Lv.13 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (27,20) | 红 UNKNOWN_C7 | 骑士 Lv.13 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (3,22) | 红 UNKNOWN_C7 | 弓手 Lv.13 | STEELBOW | 00, 06, 0x01, 0x00 |
| (27,22) | 红 UNKNOWN_C7 | 弓手 Lv.12 | STEELBOW | 00, 06, 0x01, 0x00 |
| (9,23) | 红 UNKNOWN_C7 | 佣兵 Lv.12 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (21,23) | 红 UNKNOWN_C7 | 佣兵 Lv.15 | STEELSWORD | 00, 03, 0x01, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 调用 AddChapter16xArrowTraps / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L7599) / [蓝1 DOUGLAS (15,28)](../../../gameinfo/chapterinfo/chapterunits.c#L7666) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter16x.c#L22) | — |
| T8 红 | [红1 主教×1 (5,0)](../../../gameinfo/chapterinfo/chapterunits.c#L7652) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L7693) | — |
| T10 红 | [红1 主教×1 (25,0)](../../../gameinfo/chapterinfo/chapterunits.c#L7659) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L7702) | — |
| T18 红 | [红1 主教×1 (5,0)](../../../gameinfo/chapterinfo/chapterunits.c#L7652) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L7693) | — |
| T20 红 | [红1 主教×1 (25,0)](../../../gameinfo/chapterinfo/chapterunits.c#L7659) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L7702) | — |
| T25 红 | 含分支 · 检查 IsUnknownC6NonBlue / AI UNKNOWN_C7,AI_A_00,AI_B_00,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter16x.c#L57) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (15,2) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch16x](../../../gameinfo/chapterinfo/events/ch16x.c#L45) · [UnitInfo_Unk_08684D84](../../../gameinfo/chapterinfo/chapterunits.c#L7599) · [UnitInfo_Unk_08684E34](../../../gameinfo/chapterinfo/chapterunits.c#L7615) · [EventScr_Unk_08675410](../../../gameinfo/chapterinfo/event_scripts/chapter16x.c#L70)

底图 `MapTsa_Ch16x`，地形 `MapAsset12_TsaConf`，变化表 `无`。

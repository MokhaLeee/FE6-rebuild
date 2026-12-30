# 第 18S 章 · 突入游牧包围圈

[章节总览](README.md) · [原始底图](images/ch18s-map.png) · `CHAPTER_18_S` · 28×29

**目标**　制压 (17,19)

**去向**　19S

## 推进与取舍

从西侧靠近中南部据点。游牧民和游牧骑兵能从多个角度射击，中央数个相接矩形构成进入检查。

进入环内前先让短腿单位跟上。T10 后还有多轮增援，孤身切入会把外围弓骑和内部事件的压力叠在一起。

## 地形与部署

![地形白模及部署](images/ch18s-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 598、PEAK × 85、RIVER × 48、FOREST × 35、HOUSE × 19、TILE_2C × 8、CLIFF × 6、MOUNTAIN × 4、BRIDGE × 4、LAKE × 2、VENDOR × 1、ARMORY × 1、GATE_0B × 1。

**红方 31 人**　游牧民×12、游牧骑兵×7、剑士×6、萨满×2、龙骑士×2、德鲁伊×1、龙骑将×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 剑士×3、萨满×2 |
| 东北 | 6 | 龙骑士×2、剑士×1、游牧民×1、游牧骑兵×1、龙骑将×1 |
| 西南 | 14 | 游牧民×9、游牧骑兵×5 |
| 东南 | 6 | 游牧民×2、剑士×2、游牧骑兵×1、德鲁伊×1 |

**蓝方模板**　15 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (25,6) | 红 UNKNOWN_AA | 龙骑士 Lv.16 | STEELLANCE | 00, 06, 0x0A, 0x00 |
| (26,7) | 红 UNKNOWN_AA | 龙骑将 Lv.5 | AXEREAVER, ELIXIR | 00, 06, 0x0A, 0x00 |
| (13,8) | 红 UNKNOWN_A9 | 剑士 Lv.15 | STEELSWORD | 00, 03, 0x02, 0x00 |
| (25,8) | 红 UNKNOWN_AA | 龙骑士 Lv.16 | STEELLANCE, JAVELIN | 00, 06, 0x0A, 0x00 |
| (11,10) | 红 UNKNOWN_A9 | 剑士 Lv.15 | STEELSWORD, ELIXIR | 00, 03, 0x02, 0x00 |
| (13,10) | 红 UNKNOWN_A9 | 萨满 Lv.18 | FLUX | 00, 03, 0x02, 0x00 |
| (16,10) | 红 UNKNOWN_A9 | 剑士 Lv.17 | ARMORSLAYER, VULNERARY | 00, 00, 0x32, 0x00 |
| (13,11) | 红 UNKNOWN_A9 | 萨满 Lv.18 | FLUX | 00, 03, 0x02, 0x00 |
| (25,12) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW | 00, 00, 0x2A, 0x00 |
| (13,13) | 红 UNKNOWN_A9 | 剑士 Lv.17 | LANCEREAVER | 00, 00, 0x0A, 0x00 |
| (27,14) | 红 UNKNOWN_A9 | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| (3,15) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW | 00, 00, 0x2A, 0x00 |
| (8,15) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW, ELIXIR | 03, 03, 0x2A, 0x00 |
| (10,15) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW, VULNERARY | 00, 00, 0x2A, 0x00 |
| (17,16) | 红 UNKNOWN_A9 | 剑士 Lv.15 | KILLINGEDGE | 00, 00, 0x0A, 0x00 |
| (3,18) | 红 UNKNOWN_A9 | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| (6,19) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW | 00, 00, 0x2A, 0x00 |
| (13,19) | 红 UNKNOWN_A9 | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 03, 0x0A, 0x00 |
| (17,19) | 红 UNKNOWN_69 | 游牧骑兵 Lv.9 | BRAVEBOW, BRAVESWORD, ELIXIR | 03, 03, 0x00, 0x20 |
| (21,19) | 红 UNKNOWN_A9 | 剑士 Lv.16 | LANCEREAVER | 00, 03, 0x0A, 0x00 |
| (2,22) | 红 UNKNOWN_A9 | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| (17,22) | 红 UNKNOWN_A9 | 德鲁伊 Lv.6 | ECLIPSE, PHYSICSTAFF | 0E, 03, 0x28, 0x00 |
| (8,23) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW, VULNERARY | 00, 06, 0x2A, 0x00 |
| (10,23) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW, ELIXIR | 00, 06, 0x2A, 0x00 |
| (2,24) | 红 UNKNOWN_A9 | 游牧民 Lv.19 | SHORTBOW | 00, 00, 0x0A, 0x00 |
| (9,24) | 红 UNKNOWN_A9 | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 06, 0x0A, 0x00 |
| (8,25) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW | 00, 06, 0x2A, 0x00 |
| (10,25) | 红 UNKNOWN_A9 | 游牧民 Lv.17 | SHORTBOW | 00, 06, 0x2A, 0x00 |
| (2,26) | 红 UNKNOWN_A9 | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| (26,26) | 红 UNKNOWN_A9 | 游牧民 Lv.18 | SHORTBOW | 00, 00, 0x2A, 0x00 |
| (24,28) | 红 UNKNOWN_A9 | 游牧民 Lv.17 | SHORTBOW | 00, 00, 0x2A, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L6416) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L22) | — |
| T10 红 | [红3 游牧民×2、游牧骑兵×1 (2,27) (1,27) (0,27)](../../../gameinfo/chapterinfo/chapterunits.c#L6474) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6626) | — |
| T12 红 | [红3 游牧民×2、游牧骑兵×1 (26,26) (26,27) (15,28)](../../../gameinfo/chapterinfo/chapterunits.c#L6483) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6635) | — |
| T13 红 | [红3 龙骑士×3 (26,0) (26,1) (26,2)](../../../gameinfo/chapterinfo/chapterunits.c#L6597) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6779) | — |
| T15 红 | [红3 游牧民×2、游牧骑兵×1 (2,27) (1,27) (0,27)](../../../gameinfo/chapterinfo/chapterunits.c#L6474) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6626) | — |
| T17 红 | [红3 游牧民×2、游牧骑兵×1 (26,26) (26,27) (15,28)](../../../gameinfo/chapterinfo/chapterunits.c#L6483) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6635) | — |
| T20 红 | [红3 游牧民×2、游牧骑兵×1 (2,27) (1,27) (0,27)](../../../gameinfo/chapterinfo/chapterunits.c#L6474) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6626) | — |
| T22 红 | [红3 游牧民×2、游牧骑兵×1 (26,26) (26,27) (15,28)](../../../gameinfo/chapterinfo/chapterunits.c#L6483) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6635) | — |
| T23 红 | [红3 龙骑士×3 (26,0) (26,1) (26,2)](../../../gameinfo/chapterinfo/chapterunits.c#L6597) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6779) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_CHAPTER18S_5 | 含分支 · 调用 Chapter18S_UpdateReinforcementState / 检查 Chapter18S_CheckReinforcements / [红1 游牧民×1 (15,14)](../../../gameinfo/chapterinfo/chapterunits.c#L6492) / [红1 游牧骑兵×1 (17,14)](../../../gameinfo/chapterinfo/chapterunits.c#L6499) / [红1 游牧民×1 (19,14)](../../../gameinfo/chapterinfo/chapterunits.c#L6506) / [红1 游牧骑兵×1 (13,15)](../../../gameinfo/chapterinfo/chapterunits.c#L6513) / [红1 游牧民×1 (21,15)](../../../gameinfo/chapterinfo/chapterunits.c#L6520) / [红1 游牧骑兵×1 (12,17)](../../../gameinfo/chapterinfo/chapterunits.c#L6527) / [红1 游牧民×1 (22,17)](../../../gameinfo/chapterinfo/chapterunits.c#L6534) / [红1 游牧骑兵×1 (12,19)](../../../gameinfo/chapterinfo/chapterunits.c#L6541) / [红1 游牧民×1 (22,19)](../../../gameinfo/chapterinfo/chapterunits.c#L6548) / [红1 游牧骑兵×1 (12,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6555) / [红1 游牧民×1 (22,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6562) / [红1 游牧骑兵×1 (13,23)](../../../gameinfo/chapterinfo/chapterunits.c#L6569) / [红1 游牧民×1 (21,23)](../../../gameinfo/chapterinfo/chapterunits.c#L6576) / [红1 游牧骑兵×1 (15,24)](../../../gameinfo/chapterinfo/chapterunits.c#L6583) / [红1 游牧民×1 (19,24)](../../../gameinfo/chapterinfo/chapterunits.c#L6590) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L61) | FLAG_CHAPTER18S_6 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |
| (14,15) 至 (20,15) | 含分支 · 检查 IsBluePhase · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L49) | FLAG_CHAPTER18S_5 |
| (13,16) 至 (21,22) | 含分支 · 检查 IsBluePhase · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L49) | FLAG_CHAPTER18S_5 |
| (14,23) 至 (20,23) | 含分支 · 检查 IsBluePhase · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L49) | FLAG_CHAPTER18S_5 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (4,3) 武器店 | `ShopItems_Unk_0866AA98` | — |
| (2,3) 道具店 | `ShopItems_Unk_0866AAB0` | — |
| (8,17) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L163) | — |
| (8,21) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L179) | — |
| (12,7) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L195) | — |
| (15,6) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L211) | — |
| (17,19) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch18d](../../../gameinfo/chapterinfo/events/ch18b.c#L58) · [UnitInfo_Unk_086830B8](../../../gameinfo/chapterinfo/chapterunits.c#L6416) · [UnitInfo_Unk_086831B8](../../../gameinfo/chapterinfo/chapterunits.c#L6437) · [EventScr_Unk_086742C8](../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c#L227)

底图 `MapTsa_Ch18d`，地形 `MapAsset13_TsaConf`，变化表 `无`。

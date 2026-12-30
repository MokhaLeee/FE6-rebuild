# 第 11A 章 · 城镇多线接人

[章节总览](README.md) · [原始底图](images/ch11a-map.png) · `CHAPTER_11_A` · 30×26

**目标**　制压 (27,2)

**去向**　12

## 推进与取舍

主力从西北向东，城门也在北侧。若沿最短线直进，南边的村庄和后续登场人物会落在队尾。

先接触克莱因，再处理缇特一队，同时派拉拉姆靠近埃姬多娜。T5 至 T10 要给不同对话者留路，也要控制反击。

## 地形与部署

![地形白模及部署](images/ch11a-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 491、FENCE_19 × 93、TILE_2E × 70、PEAK × 61、FOREST × 22、WALL × 10、CLIFF × 9、VILLAGE × 8、MOUNTAIN × 5、VILLAGE_CLOSED × 3、WALL_BREAKABLE × 2、FORT × 2、GATE_0B × 1、VENDOR × 1、ARENA_08 × 1、ARMORY × 1。

**红方 22 人**　战士×12、弓手×6、萨满×3、主教×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 2 | 弓手×2 |
| 东北 | 10 | 战士×5、弓手×2、萨满×2、主教×1 |
| 西南 | 6 | 战士×4、弓手×2 |
| 东南 | 4 | 战士×3、萨满×1 |

**蓝方模板**　12 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (27,2) | 红 UNKNOWN_56 | 主教 Lv.8 | DIVINE | 03, 03, 0x01, 0x20 |
| (26,3) | 红 UNKNOWN_7F | 萨满 Lv.16 | FLUX | 00, 00, 0x01, 0x00 |
| (28,3) | 红 UNKNOWN_7F | 萨满 Lv.16 | FLUX | 00, 03, 0x01, 0x00 |
| (14,6) | 红 UNKNOWN_7F | 弓手 Lv.14 | STEELBOW | 00, 03, 0x29, 0x00 |
| (21,6) | 红 UNKNOWN_7F | 弓手 Lv.14 | KILLERBOW | 00, 06, 0x29, 0x00 |
| (20,7) | 红 UNKNOWN_7F | 战士 Lv.15 | STEELAXE | 00, 06, 0x01, 0x00 |
| (22,7) | 红 UNKNOWN_7F | 战士 Lv.14 | HANDAXE | 00, 06, 0x01, 0x00 |
| (21,8) | 红 UNKNOWN_7F | 战士 Lv.15 | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| (20,9) | 红 UNKNOWN_7F | 战士 Lv.14 | STEELAXE | 00, 06, 0x01, 0x00 |
| (22,9) | 红 UNKNOWN_7F | 战士 Lv.14 | HANDAXE | 00, 06, 0x01, 0x00 |
| (21,10) | 红 UNKNOWN_7F | 弓手 Lv.15 | STEELBOW | 00, 06, 0x29, 0x00 |
| (14,11) | 红 UNKNOWN_7F | 弓手 Lv.14 | LONGBOW | 00, 00, 0x29, 0x00 |
| (3,16) | 红 UNKNOWN_7F | 战士 Lv.13 | STEELAXE | 00, 00, 0x09, 0x00 |
| (8,16) | 红 UNKNOWN_7F | 战士 Lv.14 | STEELAXE | 00, 03, 0x01, 0x00 |
| (13,16) | 红 UNKNOWN_7F | 弓手 Lv.13 | STEELBOW | 00, 03, 0x29, 0x00 |
| (20,16) | 红 UNKNOWN_7F | 战士 Lv.15 | STEELAXE | 00, 00, 0x01, 0x00 |
| (22,16) | 红 UNKNOWN_7F | 战士 Lv.15 | STEELAXE | 00, 00, 0x01, 0x00 |
| (21,17) | 红 UNKNOWN_7F | 战士 Lv.14 | IRONAXE, HANDAXE | 00, 00, 0x01, 0x00 |
| (8,19) | 红 UNKNOWN_7F | 战士 Lv.13 | STEELAXE, HANDAXE | 00, 03, 0x01, 0x00 |
| (15,19) | 红 UNKNOWN_7F | 萨满 Lv.14 | FLUX | 00, 00, 0x01, 0x00 |
| (8,23) | 红 UNKNOWN_7F | 战士 Lv.16 | HALBERD | 00, 03, 0x39, 0x00 |
| (14,23) | 红 UNKNOWN_7F | 弓手 Lv.14 | LONGBOW | 00, 00, 0x29, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_CHAPTER11A_13 / 退场 UNKNOWN_56 / [红1 龙骑士×1 (27,2)](../../../gameinfo/chapterinfo/chapterunits.c#L2251) / 移动 MELADY,30,5 / 退场 MELADY / [红1 主教×1 (27,2)](../../../gameinfo/chapterinfo/chapterunits.c#L2140) / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L2087) / [蓝1 LARUM (2,7)](../../../gameinfo/chapterinfo/chapterunits.c#L2105) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L22) | — |
| T1 红 | [红1 龙骑士×1 (27,13)](../../../gameinfo/chapterinfo/chapterunits.c#L2258) / [红1 龙骑士×1 (27,12)](../../../gameinfo/chapterinfo/chapterunits.c#L2265) / 移动 GALLE,30,18 / 移动 MELADY,30,17 / 退场 GALLE / 退场 MELADY · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L67) | — |
| T5 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L107) | FLAG_CHAPTER11A_4 |
| T5 红 | [红3 弓手×2、狙击手×1 (22,24) (21,23) (23,23)](../../../gameinfo/chapterinfo/chapterunits.c#L2217) / [红2 弓手×2 (21,25) (23,25)](../../../gameinfo/chapterinfo/chapterunits.c#L2226) / [红1 天马骑士×1 (21,24)](../../../gameinfo/chapterinfo/chapterunits.c#L2272) / 移动 THEA,18,26 / 退场 THEA · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L168) | — |
| T6 红 | 含分支 · [红2 山贼×2 (26,9) (27,15)](../../../gameinfo/chapterinfo/chapterunits.c#L2166) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L131) | FLAG_CHAPTER11A_5 |
| T7 蓝 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L152) | — |
| T7 红 | [红3 天马骑士×3 (2,1) (1,0) (3,0)](../../../gameinfo/chapterinfo/chapterunits.c#L2234) / [红2 天马骑士×2 (2,2) (3,2)](../../../gameinfo/chapterinfo/chapterunits.c#L2243) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L191) | — |
| T8 红 | [红3 战士×3 (16,11) (18,12) (20,11)](../../../gameinfo/chapterinfo/chapterunits.c#L2189) / [绿1 ECHIDNA (18,11)](../../../gameinfo/chapterinfo/chapterunits.c#L2182) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L89) | — |
| T9 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L206) | — |
| T10 红 | 含分支 · [红4 骑士×4 (3,1) (1,2) (2,2) (3,2)](../../../gameinfo/chapterinfo/chapterunits.c#L2147) / [红3 骑士×3 (4,2) (5,2) (3,3)](../../../gameinfo/chapterinfo/chapterunits.c#L2157) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L228) | — |
| T12–15 红 | [红2 山贼×2 (26,9) (27,15)](../../../gameinfo/chapterinfo/chapterunits.c#L2174) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L2351) | — |
| 困难 T13 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L243) | — |
| 困难 T14 红 | 含分支 · [红4 骑士×3、圣骑士×1 (20,25) (18,24) (19,24) (20,24)](../../../gameinfo/chapterinfo/chapterunits.c#L2198) / [红3 骑士×3 (21,24) (22,24) (23,24)](../../../gameinfo/chapterinfo/chapterunits.c#L2208) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L265) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| [Chapter11A_CheckTalkShannaThea](../../../src/Common/event/eventfunctions.c#L106) | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L297) | FLAG_CHAPTER11A_7 |
| [Chapter11A_CheckShannaRecruitsThea](../../../src/Common/event/eventfunctions.c#L117) | 转阵营 THEA,BLUE / 置位 FLAG_CHAPTER11A_12 / 转阵营 THEA_SQUAD,GREEN / AI THEA_SQUAD,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L337) | FLAG_CHAPTER11A_10 |
| [Chapter11A_CheckTalkShannaTheaAfterKlein](../../../src/Common/event/eventfunctions.c#L128) | 转阵营 THEA,GREEN / 转阵营 THEA_SQUAD,GREEN · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L367) | FLAG_CHAPTER11A_12 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| LARUM → ECHIDNA | 转阵营 ECHIDNA,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L280) | FLAG_CHAPTER11A_6 |
| ROY → KLEIN | 转阵营 KLEIN,BLUE / 转阵营 KLEIN_SQUAD,GREEN / AI KLEIN_SQUAD,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L308) | FLAG_CHAPTER11A_8 |
| CLARINE → KLEIN | 转阵营 KLEIN,BLUE / 转阵营 KLEIN_SQUAD,GREEN / AI KLEIN_SQUAD,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L323) | FLAG_CHAPTER11A_8 |
| KLEIN → THEA | 转阵营 THEA,BLUE / 置位 FLAG_CHAPTER11A_12 / 转阵营 THEA_SQUAD,GREEN / AI THEA_SQUAD,AI_A_06,AI_B_0C,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L352) | FLAG_CHAPTER11A_10 |
| CLARINE → KLEIN | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L336) | FLAG_CHAPTER11A_13 |
| KLEIN → CLARINE | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c#L336) | FLAG_CHAPTER11A_13 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (11,18) 访问 | 获得 DRACOSHIELD · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L380) | FLAG_CHAPTER11A_14 |
| (11,17) 破坏 | — | FLAG_CHAPTER11A_14 |
| (24,18) 访问 | 获得 SLEEPSTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L398) | FLAG_CHAPTER11A_15 |
| (24,17) 破坏 | — | FLAG_CHAPTER11A_15 |
| (18,14) 访问 | 金钱 5000 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L416) | FLAG_CHAPTER11A_16 |
| (18,13) 破坏 | — | FLAG_CHAPTER11A_16 |
| (5,18) 访问 | 获得 RESTORESTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L434) | FLAG_CHAPTER11A_17 |
| (5,17) 破坏 | — | FLAG_CHAPTER11A_17 |
| (18,6) 访问 | 获得 SPEEDWING · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L452) | FLAG_CHAPTER11A_18 |
| (18,5) 破坏 | — | FLAG_CHAPTER11A_18 |
| (24,6) 访问 | 获得 SERAPHROBE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L470) | FLAG_CHAPTER11A_19 |
| (24,5) 破坏 | — | FLAG_CHAPTER11A_19 |
| (5,24) 访问 | 获得 ORIONSBOLT · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L488) | FLAG_CHAPTER11A_20 |
| (5,23) 破坏 | — | FLAG_CHAPTER11A_20 |
| (11,24) 访问 | 获得 AXEREAVER · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L506) | FLAG_CHAPTER11A_21 |
| (11,23) 破坏 | — | FLAG_CHAPTER11A_21 |
| (11,12) 武器店 | `ShopItems_Unk_0866A8A0` | — |
| (11,6) 道具店 | `ShopItems_Unk_0866A8B8` | — |
| (27,2) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch11a](../../../gameinfo/chapterinfo/events/ch11a.c#L79) · [UnitInfo_Unk_0867CDAC](../../../gameinfo/chapterinfo/chapterunits.c#L2087) · [UnitInfo_Unk_0867CE9C](../../../gameinfo/chapterinfo/chapterunits.c#L2112) · [EventScr_Unk_0866EBC4](../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c#L524)

底图 `MapTsa_Ch11a`，地形 `MapAsset06_TsaConf`，变化表 `MapChange_Ch11a`。

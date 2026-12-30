# 第 11B 章 · 向西南角收网

[章节总览](README.md) · [原始底图](images/ch11b-map.png) · `CHAPTER_11_B` · 30×28

**目标**　制压 (2,25)

**去向**　12

## 推进与取舍

从东北斜穿至西南。战士占据陆路，弓手压缩飞行路线。基斯、巴特尔与菲尔的接触会让部分队员离开主队。

敌方阶段检查西南三块相邻区域。接近城门前收拢访村队，特别检查从北面抄近路是否比沿南侧推进更早触发。

## 地形与部署

![地形白模及部署](images/ch11b-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 323、SEA × 217、PEAK × 137、CLIFF × 114、FOREST × 12、TILE_2E × 8、TILE_2C × 8、MOUNTAIN × 7、BRIDGE × 7、FORT × 2、LONGBALLISTA × 1、VENDOR × 1、BALLISTA × 1、VILLAGE × 1、GATE_0B × 1。

**红方 21 人**　战士×10、弓手×5、佣兵×3、将军×1、萨满×1、狂战士×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 6 | 战士×2、弓手×2、萨满×1、狂战士×1 |
| 东北 | 5 | 战士×4、佣兵×1 |
| 西南 | 5 | 战士×2、将军×1、佣兵×1、弓手×1 |
| 东南 | 5 | 战士×2、弓手×2、佣兵×1 |

**蓝方模板**　13 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (12,2) | 红 UNKNOWN_A3 | 战士 Lv.12 | STEELAXE | 00, 03, 0x61, 0x00 |
| (9,3) | 红 UNKNOWN_A3 | 弓手 Lv.13 | STEELBOW | 09, 03, 0x61, 0x00 |
| (16,3) | 红 UNKNOWN_A3 | 战士 Lv.13 | STEELAXE | 00, 00, 0x61, 0x00 |
| (11,4) | 红 UNKNOWN_A3 | 狂战士 Lv.3 | STEELAXE | 00, 03, 0x62, 0x00 |
| (12,4) | 红 UNKNOWN_A3 | 战士 Lv.13 | STEELAXE | 00, 03, 0x61, 0x00 |
| (16,5) | 红 UNKNOWN_A3 | 战士 Lv.13 | HANDAXE | 00, 00, 0x61, 0x00 |
| (21,10) | 红 UNKNOWN_A3 | 战士 Lv.12 | HANDAXE | 00, 00, 0x61, 0x00 |
| (23,10) | 红 UNKNOWN_A3 | 佣兵 Lv.12 | STEELSWORD | 00, 00, 0x61, 0x00 |
| (9,11) | 红 UNKNOWN_A3 | 萨满 Lv.13 | FLUX | 00, 00, 0x61, 0x00 |
| (22,11) | 红 UNKNOWN_A3 | 战士 Lv.11 | STEELAXE | 00, 00, 0x61, 0x00 |
| (10,12) | 红 UNKNOWN_A3 | 弓手 Lv.12 | STEELBOW | 09, 03, 0x61, 0x00 |
| (16,16) | 红 UNKNOWN_A3 | 战士 Lv.13 | STEELAXE | 00, 00, 0x61, 0x00 |
| (18,16) | 红 UNKNOWN_A3 | 战士 Lv.13 | HANDAXE | 00, 00, 0x61, 0x00 |
| (17,18) | 红 UNKNOWN_A3 | 佣兵 Lv.12 | STEELSWORD | 00, 00, 0x61, 0x00 |
| (22,19) | 红 UNKNOWN_A3 | 弓手 Lv.13 | IRONBOW | 09, 03, 0x61, 0x00 |
| (15,20) | 红 UNKNOWN_A3 | 弓手 Lv.12 | IRONBOW | 00, 00, 0x61, 0x00 |
| (2,25) | 红 UNKNOWN_C8 | 将军 Lv.8 | SILVERAXE, HORSESLAYER, JAVELIN | 03, 03, 0x60, 0x20 |
| (12,25) | 红 UNKNOWN_A3 | 战士 Lv.15 | STEELAXE | 00, 03, 0x61, 0x00 |
| (14,25) | 红 UNKNOWN_A3 | 战士 Lv.15 | HANDAXE | 00, 03, 0x61, 0x00 |
| (13,26) | 红 UNKNOWN_A3 | 佣兵 Lv.14 | STEELSWORD | 00, 03, 0x61, 0x00 |
| (13,27) | 红 UNKNOWN_A3 | 弓手 Lv.14 | STEELBOW | 00, 03, 0x61, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_CHAPTER11B_12 / 退场 UNKNOWN_C8 / [绿4 平民×4 (0,20) (0,19) (1,19) (1,18)](../../../gameinfo/chapterinfo/chapterunits.c#L5988) / [红1 圣骑士×1 (2,25)](../../../gameinfo/chapterinfo/chapterunits.c#L6053) / 移动 UNKNOWN_5E,-1,26 / 退场 UNKNOWN_5E / [红3 佣兵×3 (1,26) (2,27) (3,26)](../../../gameinfo/chapterinfo/chapterunits.c#L5943) / [红1 将军×1 (2,25)](../../../gameinfo/chapterinfo/chapterunits.c#L6046) / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L5890) / [蓝1 ELFFIN (28,4)](../../../gameinfo/chapterinfo/chapterunits.c#L5909) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L22) | — |
| T4 红 | [红3 德鲁伊×1、战士×1、萨满×1 (4,26) (4,25) (4,24)](../../../gameinfo/chapterinfo/chapterunits.c#L5979) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6125) | — |
| T5–7 红 | [红2 海盗×2 (28,19) (26,24)](../../../gameinfo/chapterinfo/chapterunits.c#L5971) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6116) | — |
| T5 绿 | [绿1 GEESE (18,22)](../../../gameinfo/chapterinfo/chapterunits.c#L6007) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L78) | — |
| T8 绿 | [绿3 BARTRE、UNKNOWN_7E、UNKNOWN_7E (1,11) (0,11) (0,12)](../../../gameinfo/chapterinfo/chapterunits.c#L5962) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L66) | — |
| T10 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L100) | — |
| T11 红 | 含分支 · [红2 战士×2 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6022) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L122) | — |
| 困难 T12 红 | 含分支 · [红2 佣兵×1、战士×1 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6030) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L135) | — |
| T13 红 | 含分支 · [红2 佣兵×1、弓手×1 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6038) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L148) | — |
| T14 红 | 含分支 · [红2 战士×2 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6022) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L122) | — |
| 困难 T15 红 | 含分支 · [红2 佣兵×1、战士×1 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6030) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L135) | — |
| T16 红 | 含分支 · [红2 佣兵×1、弓手×1 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6038) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L148) | — |
| T17 红 | 含分支 · [红2 战士×2 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6022) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L122) | — |
| 困难 T18 红 | 含分支 · [红2 佣兵×1、战士×1 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6030) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L135) | — |
| T19 红 | 含分支 · [红2 佣兵×1、弓手×1 (4,24) (1,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6038) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L148) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| [Chapter11B_CheckBlueInSouthwest](../../../src/Common/event/eventinfo.c#L375) 红方检查蓝军在场 (0,24) 至 (16,27)、(0,21) 至 (2,23)、(3,20) 至 (5,22) | AI UNKNOWN_D4,AI_A_00,AI_B_00,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L161) | FLAG_CHAPTER11B_5 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → BARTRE | 转阵营 BARTRE,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L169) | FLAG_CHAPTER11B_6 |
| FIR → BARTRE | 转阵营 BARTRE,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter10_a.c#L108) | FLAG_CHAPTER11B_6 |
| ROY → GEESE | 转阵营 GEESE,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L198) | FLAG_CHAPTER11B_11 |
| FIR → BARTRE | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L182) | FLAG_CHAPTER11B_12 |
| BARTRE → FIR | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L182) | FLAG_CHAPTER11B_12 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (23,17) 道具店 | `ShopItems_Unk_0866AA64` | — |
| (18,21) 访问 | 获得 REDGEM · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L210) | — |
| (18,20) 破坏 | — | — |
| (18,21) 访问 | 获得 REDGEM · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L210) | — |
| (18,20) 破坏 | — | — |
| (2,25) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch11b](../../../gameinfo/chapterinfo/events/ch11b.c#L65) · [UnitInfo_Unk_086825C4](../../../gameinfo/chapterinfo/chapterunits.c#L5890) · [UnitInfo_Unk_086826C4](../../../gameinfo/chapterinfo/chapterunits.c#L5916) · [EventScr_Unk_08673BF8](../../../gameinfo/chapterinfo/event_scripts/chapter11_b.c#L228)

底图 `MapTsa_Ch11b`，地形 `MapAsset05_TsaConf`，变化表 `MapChange_Ch11b`。

# 第 9 章 · 雾中双村选线

[章节总览](README.md) · [原始底图](images/ch9-map.png) · `CHAPTER_9` · 24×26 · 初始视距 5

**目标**　制压 (2,3)

**去向**　优先检查 (18,2) 的标志 8，成立走 10A。仅标志 7 即 (21,2) 成立走 10B，均无走 10A

## 推进与取舍

从东侧在雾中向西北推进。斧兵牵制陆路，海盗让水边也可能接敌。留诺亚接触菲尔，苏接触辛。

北面两村决定下一张地图。侦察兵先辨认目标，主队再向西压，避免把分支选择拖到制压以后。

## 地形与部署

![地形白模及部署](images/ch9-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 279、CLIFF × 137、SEA × 103、TILE_2E × 24、PEAK × 21、FOREST × 17、BRIDGE × 10、TILE_2C × 8、RIVER × 7、HOUSE × 4、MOUNTAIN × 4、VILLAGE × 3、FORT × 3、GATE_0B × 1、STAIRS × 1、ARMORY × 1、VENDOR × 1。

**红方 29 人**　战士×8、弓手×7、海盗×6、佣兵×4、魔法师×3、狂战士×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 12 | 佣兵×4、战士×3、弓手×2、魔法师×2、狂战士×1 |
| 东北 | 7 | 战士×4、弓手×3 |
| 西南 | 8 | 海盗×4、弓手×2、战士×1、魔法师×1 |
| 东南 | 2 | 海盗×2 |

**蓝方模板**　13 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (2,0) | 红 UNKNOWN_7A | 魔法师 Lv.9 | ELFIRE, VULNERARY | 00, 06, 0x02, 0x00 |
| (14,0) | 红 UNKNOWN_7A | 战士 Lv.12 | HALBERD | 00, 03, 0x2A, 0x00 |
| (0,2) | 红 UNKNOWN_7A | 佣兵 Lv.12 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (13,2) | 红 UNKNOWN_7A | 战士 Lv.12 | STEELAXE | 00, 06, 0x3A, 0x00 |
| (2,3) | 红 UNKNOWN_52 | 狂战士 Lv.3 | KILLERAXE, HANDAXE | 03, 03, 0x02, 0x20 |
| (14,3) | 红 UNKNOWN_7A | 弓手 Lv.12 | IRONBOW | 00, 03, 0x2A, 0x00 |
| (17,3) | 红 UNKNOWN_7A | 战士 Lv.12 | STEELAXE, HANDAXE | 00, 03, 0x22, 0x00 |
| (20,3) | 红 UNKNOWN_7A | 战士 Lv.12 | POISONAXE, ANTITOXIN | 00, 06, 0x3A, 0x00 |
| (17,5) | 红 UNKNOWN_7A | 弓手 Lv.11 | IRONBOW | 00, 06, 0x2A, 0x00 |
| (20,5) | 红 UNKNOWN_7A | 弓手 Lv.11 | IRONBOW | 00, 03 |
| (10,7) | 红 UNKNOWN_7A | 战士 Lv.9 | HANDAXE | 00, 03, 0x02, 0x00 |
| (11,7) | 红 UNKNOWN_7A | 佣兵 Lv.8 | IRONSWORD, ANTITOXIN | 00, 00, 0x0A, 0x00 |
| (11,8) | 红 UNKNOWN_7A | 弓手 Lv.11 | STEELBOW, ANTITOXIN | 00, 00, 0x2A, 0x00 |
| (0,10) | 红 UNKNOWN_7A | 佣兵 Lv.12 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (8,10) | 红 UNKNOWN_7A | 佣兵 Lv.10 | STEELSWORD | 00, 03, 0x01, 0x00 |
| (10,10) | 红 UNKNOWN_7A | 战士 Lv.9 | STEELAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| (0,11) | 红 UNKNOWN_7A | 弓手 Lv.12 | STEELBOW | 00, 06, 0x2A, 0x00 |
| (1,11) | 红 UNKNOWN_7A | 魔法师 Lv.9 | ELFIRE, VULNERARY | 00, 06, 0x02, 0x00 |
| (9,12) | 红 UNKNOWN_7A | 战士 Lv.9 | POISONAXE | 00, 03, 0x22, 0x00 |
| (9,15) | 红 UNKNOWN_7A | 战士 Lv.11 | POISONAXE | 00, 03, 0x22, 0x00 |
| (8,16) | 红 UNKNOWN_7A | 弓手 Lv.9 | STEELBOW | 00, 03, 0x2A, 0x00 |
| (15,18) | 红 UNKNOWN_7A | 海盗 Lv.8 | HANDAXE | 00, 03, 0x02, 0x00 |
| (8,20) | 红 UNKNOWN_7A | 海盗 Lv.10 | STEELAXE | 00, 03, 0x02, 0x00 |
| (9,20) | 红 UNKNOWN_7A | 魔法师 Lv.10 | THUNDER | 00, 03, 0x02, 0x00 |
| (10,20) | 红 UNKNOWN_7A | 海盗 Lv.10 | HANDAXE | 00, 03, 0x02, 0x00 |
| (17,20) | 红 UNKNOWN_7A | 海盗 Lv.8 | STEELAXE, VULNERARY | 00, 00, 0x0A, 0x00 |
| (4,21) | 红 UNKNOWN_7A | 海盗 Lv.11 | POISONAXE | 00, 06, 0x22, 0x00 |
| (4,22) | 红 UNKNOWN_7A | 弓手 Lv.12 | STEELBOW | 00, 06, 0x2A, 0x00 |
| (5,23) | 红 UNKNOWN_7A | 海盗 Lv.11 | STEELAXE | 00, 06, 0x02, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L1672) / [绿2 CECILIA、GUINIVERE (19,16) (18,16)](../../../gameinfo/chapterinfo/chapterunits.c#L1752) / 移动 ROY,19,15 / 移动 CECILIA,18,22 / 移动 GUINIVERE,18,21 / 退场 CECILIA / 退场 GUINIVERE / 移动 ROY,19,13 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L22) | — |
| T2 红 | [红2 剑士×1、游牧民×1 (1,10) (0,7)](../../../gameinfo/chapterinfo/chapterunits.c#L1744) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L58) | — |
| T5 红 | AI SIN,AI_A_00,AI_B_00,0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L93) | — |
| T12–20 红 | [红3 海盗×3 (5,15) (5,13) (7,5)](../../../gameinfo/chapterinfo/chapterunits.c#L1726) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L1797) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| NOAH → FIR | 转阵营 FIR,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L101) | FLAG_CHAPTER9_5 |
| SUE → SIN | 转阵营 SIN,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L113) | FLAG_CHAPTER9_6 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (18,2) 访问 | 获得 KILLERBOW / 改格 21,2 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L162) | FLAG_CHAPTER9_8 |
| (18,1) 破坏 | — | FLAG_CHAPTER9_8 |
| (21,2) 访问 | 获得 RESTORESTAFF / 改格 18,2 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L143) | FLAG_CHAPTER9_7 |
| (21,1) 破坏 | — | FLAG_CHAPTER9_7 |
| (2,24) 访问 | 获得 SILVERSWORD · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L125) | — |
| (2,23) 破坏 | — | — |
| (23,4) 武器店 | `ShopItems_Unk_0866A87C` | — |
| (21,6) 道具店 | `ShopItems_Unk_0866A890` | — |
| (1,20) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L181) | — |
| (19,22) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L197) | — |
| (18,13) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L213) | — |
| (16,1) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L229) | — |
| (2,3) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch9](../../../gameinfo/chapterinfo/events/ch9.c#L56) · [UnitInfo_Unk_0867C3A4](../../../gameinfo/chapterinfo/chapterunits.c#L1672) · [UnitInfo_Unk_0867C484](../../../gameinfo/chapterinfo/chapterunits.c#L1691) · [EventScr_Unk_0866DF34](../../../gameinfo/chapterinfo/event_scripts/chapter9.c#L245)

底图 `MapTsa_Ch9`，地形 `MapAsset05_TsaConf`，变化表 `MapChange_Ch9`。

# 第 19S 章 · 北门前的混合火力

[章节总览](README.md) · [原始底图](images/ch19s-map.png) · `CHAPTER_19_S` · 32×32

**目标**　制压 (16,1)

**去向**　20S

## 推进与取舍

从最南端向北门推进。游牧弓骑与飞龙同时存在，前排需要既能还击弓箭又能保护两侧脆弱单位。

T7 起多批事件持续到后段。攻门时留一支能掉头应战的机动队，核对缇特相关对话的位置，避免全队堵在同条路上。

## 地形与部署

![地形白模及部署](images/ch19s-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 684、WALL × 104、RIVER × 70、HOUSE × 42、FENCE_19 × 37、FOREST × 27、CLIFF × 18、LAKE × 14、WALL_BREAKABLE × 6、BRIDGE × 6、TILE_2C × 5、VILLAGE × 5、DOOR × 2、VENDOR × 1、ARMORY × 1、GATE_0B × 1、STAIRS × 1。

**红方 44 人**　游牧民×12、龙骑士×8、弓手×5、剑士×4、魔法师×4、游牧骑兵×4、剑圣×3、贤者×2、龙骑将×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 16 | 龙骑士×4、弓手×2、剑士×2、魔法师×2、游牧民×2、剑圣×1、贤者×1、游牧骑兵×1、龙骑将×1 |
| 东北 | 20 | 龙骑士×4、弓手×3、游牧民×3、剑圣×2、剑士×2、魔法师×2、游牧骑兵×2、贤者×1、龙骑将×1 |
| 西南 | 3 | 游牧民×3 |
| 东南 | 5 | 游牧民×4、游牧骑兵×1 |

**蓝方模板**　15 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (16,1) | 红 UNKNOWN_6A | 剑圣 Lv.10 | LIGHTBRAND | 03, 03, 0x00, 0x20 |
| (6,2) | 红 UNKNOWN_AB | 魔法师 Lv.18 | AIRCALIBUR | 00, 00, 0x2A, 0x00 |
| (28,2) | 红 UNKNOWN_AB | 魔法师 Lv.18 | ELFIRE | 03, 03, 0x02, 0x00 |
| (12,3) | 红 UNKNOWN_AB | 游牧骑兵 Lv.8 | SHORTBOW, STEELSWORD | 00, 06, 0x09, 0x00 |
| (20,3) | 红 UNKNOWN_AB | 游牧骑兵 Lv.8 | SHORTBOW, STEELSWORD | 00, 06, 0x29, 0x00 |
| (12,4) | 红 UNKNOWN_AB | 游牧民 Lv.19 | SHORTBOW | 00, 06, 0x29, 0x00 |
| (14,4) | 红 UNKNOWN_AB | 贤者 Lv.7 | ELFIRE, PHYSICSTAFF, SILENCESTAFF | 0 |
| (18,4) | 红 UNKNOWN_AB | 贤者 Lv.6 | AIRCALIBUR, MENDSTAFF, SLEEPSTAFF | 00, 03, 0x28, 0x00 |
| (20,4) | 红 UNKNOWN_AB | 游牧民 Lv.18 | SHORTBOW | 00, 06, 0x29, 0x00 |
| (20,5) | 红 UNKNOWN_AB | 弓手 Lv.18 | LONGBOW | 00, 03, 0x2A, 0x00 |
| (8,6) | 红 UNKNOWN_AB | 剑士 Lv.17 | LANCEREAVER | 00, 00, 0x0A, 0x00 |
| (12,6) | 红 UNKNOWN_AB | 弓手 Lv.18 | STEELBOW | 00, 00, 0x2A, 0x00 |
| (16,6) | 红 UNKNOWN_AB | 游牧骑兵 Lv.8 | SHORTBOW, STEELSWORD, ELIXIR | 00, 06, 0x09, 0x00 |
| (19,6) | 红 UNKNOWN_AB | 弓手 Lv.18 | LONGBOW | 00, 03, 0x2A, 0x00 |
| (24,6) | 红 UNKNOWN_AB | 剑士 Lv.17 | LANCEREAVER | 00, 00, 0x0A, 0x00 |
| (15,7) | 红 UNKNOWN_AB | 游牧民 Lv.19 | SHORTBOW | 00, 06, 0x29, 0x00 |
| (16,7) | 红 UNKNOWN_AB | 游牧民 Lv.18 | SHORTBOW | 00, 06, 0x29, 0x00 |
| (17,7) | 红 UNKNOWN_AB | 游牧民 Lv.18 | SHORTBOW | 00, 06, 0x29, 0x00 |
| (29,8) | 红 UNKNOWN_AC | 龙骑将 Lv.7 | SILVERLANCE | 00, 00, 0x09, 0x00 |
| (2,9) | 红 UNKNOWN_AC | 龙骑士 Lv.18 | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| (4,9) | 红 UNKNOWN_AC | 龙骑将 Lv.7 | SILVERLANCE | 00, 00, 0x09, 0x00 |
| (6,9) | 红 UNKNOWN_AC | 龙骑士 Lv.18 | KILLERLANCE | 00, 00, 0x09, 0x00 |
| (13,9) | 红 UNKNOWN_AB | 剑圣 Lv.5 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (19,9) | 红 UNKNOWN_AB | 剑圣 Lv.5 | KILLINGEDGE | 00, 06, 0x01, 0x00 |
| (3,10) | 红 UNKNOWN_AC | 龙骑士 Lv.17 | AXEREAVER | 00, 00, 0x09, 0x00 |
| (5,10) | 红 UNKNOWN_AC | 龙骑士 Lv.19 | STEELLANCE | 00, 00, 0x09, 0x00 |
| (28,10) | 红 UNKNOWN_AC | 龙骑士 Lv.17 | AXEREAVER | 00, 00, 0x09, 0x00 |
| (30,10) | 红 UNKNOWN_AC | 龙骑士 Lv.18 | KILLERLANCE | 00, 00, 0x09, 0x00 |
| (9,12) | 红 UNKNOWN_AB | 弓手 Lv.19 | STEELBOW | 00, 00, 0x2A, 0x00 |
| (28,12) | 红 UNKNOWN_AC | 龙骑士 Lv.19 | STEELLANCE | 00, 00, 0x09, 0x00 |
| (30,12) | 红 UNKNOWN_AC | 龙骑士 Lv.18 | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| (8,13) | 红 UNKNOWN_AB | 魔法师 Lv.17 | ELFIRE | 00, 00, 0x0A, 0x00 |
| (12,13) | 红 UNKNOWN_AB | 剑士 Lv.18 | STEELSWORD | 00, 00, 0x0A, 0x00 |
| (16,13) | 红 UNKNOWN_AB | 弓手 Lv.19 | STEELBOW | 00, 00, 0x2A, 0x00 |
| (19,13) | 红 UNKNOWN_AB | 剑士 Lv.18 | STEELSWORD | 00, 00, 0x0A, 0x00 |
| (24,13) | 红 UNKNOWN_AB | 魔法师 Lv.17 | AIRCALIBUR | 00, 00, 0x2A, 0x00 |
| (16,19) | 红 UNKNOWN_AB | 游牧骑兵 Lv.8 | SHORTBOW, STEELSWORD, ELIXIR | 00, 06, 0x09, 0x00 |
| (13,21) | 红 UNKNOWN_AB | 游牧民 Lv.19 | SHORTBOW | 00, 06, 0x29, 0x00 |
| (16,21) | 红 UNKNOWN_AB | 游牧民 Lv.18 | SHORTBOW | 00, 00, 0x29, 0x00 |
| (19,21) | 红 UNKNOWN_AB | 游牧民 Lv.18 | SHORTBOW | 00, 00, 0x29, 0x00 |
| (3,28) | 红 UNKNOWN_AB | 游牧民 Lv.17 | SHORTBOW | 00, 00, 0x29, 0x00 |
| (28,28) | 红 UNKNOWN_AB | 游牧民 Lv.16 | SHORTBOW | 00, 00, 0x29, 0x00 |
| (1,30) | 红 UNKNOWN_AB | 游牧民 Lv.16 | SHORTBOW | 00, 00, 0x29, 0x00 |
| (30,30) | 红 UNKNOWN_AB | 游牧民 Lv.17 | SHORTBOW | 00, 00, 0x29, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L6810) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L22) | — |
| T1 绿 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L49) | — |
| T7 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L80) | — |
| T8 红 | 含分支 · [红4 龙骑士×4 (31,20) (31,23) (31,22) (31,21)](../../../gameinfo/chapterinfo/chapterunits.c#L6907) / [红4 游牧民×4 (2,31) (4,31) (3,31) (1,31)](../../../gameinfo/chapterinfo/chapterunits.c#L6917) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L102) | — |
| T8 红 | [红2 游牧民×2 (2,31) (4,31)](../../../gameinfo/chapterinfo/chapterunits.c#L6899) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6965) | — |
| T10 红 | [红2 龙骑士×2 (31,20) (31,23)](../../../gameinfo/chapterinfo/chapterunits.c#L6891) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6956) | — |
| T12 红 | 含分支 · 改格 16,16 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L117) | — |
| T13 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L140) | — |
| T13 红 | [红2 游牧民×2 (2,31) (4,31)](../../../gameinfo/chapterinfo/chapterunits.c#L6899) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6965) | — |
| T15 红 | 含分支 · [红4 剑士×4 (6,4) (27,3) (12,11) (17,11)](../../../gameinfo/chapterinfo/chapterunits.c#L6881) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L67) | — |
| T15 红 | [红2 龙骑士×2 (31,20) (31,23)](../../../gameinfo/chapterinfo/chapterunits.c#L6891) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6956) | — |
| 困难 T17–19 红 | [红4 剑士×4 (6,4) (27,3) (12,11) (17,11)](../../../gameinfo/chapterinfo/chapterunits.c#L6881) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6947) | — |
| T18 红 | [红2 游牧民×2 (2,31) (4,31)](../../../gameinfo/chapterinfo/chapterunits.c#L6899) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6965) | — |
| T20 红 | [红2 龙骑士×2 (31,20) (31,23)](../../../gameinfo/chapterinfo/chapterunits.c#L6891) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6956) | — |
| T23 红 | [红2 游牧民×2 (2,31) (4,31)](../../../gameinfo/chapterinfo/chapterunits.c#L6899) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6965) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| SHANNA → THEA | 转阵营 THEA,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L162) | FLAG_CHAPTER19S_5 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (6,5) 访问 | 获得 WYRMSLAYER · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L176) | — |
| (6,4) 破坏 | — | — |
| (10,10) 访问 | 获得 ENERGYRING · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L194) | — |
| (10,9) 破坏 | — | — |
| (15,12) 访问 | 获得 GODDESSICON · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L212) | — |
| (15,11) 破坏 | — | — |
| (17,10) 访问 | 获得 WODAO · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L230) | — |
| (17,9) 破坏 | — | — |
| (26,3) 访问 | 获得 LONGBOW · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L248) | — |
| (26,2) 破坏 | — | — |
| (8,1) 武器店 | `ShopItems_Unk_0866AAC4` | — |
| (27,0) 道具店 | `ShopItems_Unk_0866AAE4` | — |
| (16,1) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch19d](../../../gameinfo/chapterinfo/events/ch19b.c#L67) · [UnitInfo_Unk_086837F0](../../../gameinfo/chapterinfo/chapterunits.c#L6810) · [UnitInfo_Unk_086838F0](../../../gameinfo/chapterinfo/chapterunits.c#L6831) · [EventScr_Unk_0867476C](../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c#L266)

底图 `MapTsa_Ch19d`，地形 `MapAsset13b_TsaConf`，变化表 `MapChange_Ch19d`。

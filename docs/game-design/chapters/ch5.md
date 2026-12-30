# 第 5 章 · 山道与捷径

[章节总览](README.md) · [原始底图](images/ch5-map.png) · `CHAPTER_5` · 20×22

**目标**　制压 (2,14)

**去向**　6

## 推进与取舍

起点与西侧城门几乎同高。走外围山道可分批接战，靠近 (7,16) 至 (7,17) 则会改变近路。

开近路同时缩短双方距离。先摆好前排再触发，和沿北路去商店的打法形成对照。后期堡垒增援会追赶留在后面的单位。

## 地形与部署

![地形白模及部署](images/ch5-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 194、PEAK × 159、FOREST × 44、MOUNTAIN × 15、TILE_2E × 8、TILE_2C × 8、FORT × 4、HOUSE × 3、WALL × 2、VENDOR × 1、VILLAGE × 1、GATE_0B × 1。

**红方 23 人**　战士×8、佣兵×6、山贼×5、游牧民×3、魔法师×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 9 | 战士×5、佣兵×4 |
| 东北 | 4 | 战士×3、佣兵×1 |
| 西南 | 10 | 山贼×5、游牧民×3、佣兵×1、魔法师×1 |

**蓝方模板**　16 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (12,2) | 红 CHAPTER5_BANDIT | 佣兵 Lv.2 | IRONSWORD | 00, 00, 0x0A, 0x00 |
| (9,3) | 红 CHAPTER5_BANDIT | 战士 Lv.5 | IRONAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| (4,4) | 红 CHAPTER5_BANDIT | 战士 Lv.5 | STEELAXE | 00, 00, 0x0C, 0x00 |
| (7,4) | 红 CHAPTER5_BANDIT | 战士 Lv.5 | STEELAXE | 00, 00, 0x0C, 0x00 |
| (3,5) | 红 CHAPTER5_BANDIT | 战士 Lv.5 | IRONAXE, HANDAXE | 00, 00, 0x0C, 0x00 |
| (11,5) | 红 CHAPTER5_BANDIT | 战士 Lv.5 | STEELAXE | 00, 00, 0x0C, 0x00 |
| (14,5) | 红 CHAPTER5_BANDIT | 战士 Lv.4 | HANDAXE | 00, 03, 0x04, 0x00 |
| (5,6) | 红 CHAPTER5_BANDIT | 战士 Lv.5 | IRONAXE, HANDAXE | 00, 03, 0x04, 0x00 |
| (7,6) | 红 CHAPTER5_BANDIT | 佣兵 Lv.4 | STEELSWORD | 03, 03, 0x02, 0x00 |
| (14,7) | 红 CHAPTER5_BANDIT | 战士 Lv.4 | IRONAXE | 00, 00, 0x0C, 0x00 |
| (1,8) | 红 CHAPTER5_BANDIT | 佣兵 Lv.3 | IRONSWORD | 00, 06, 0x02, 0x00 |
| (3,9) | 红 CHAPTER5_BANDIT | 佣兵 Lv.3 | IRONSWORD | 00, 06, 0x02, 0x00 |
| (2,10) | 红 CHAPTER5_BANDIT | 佣兵 Lv.4 | STEELSWORD | 00, 06, 0x02, 0x00 |
| (1,11) | 红 CHAPTER5_BANDIT | 游牧民 Lv.3 | IRONBOW | 00, 00, 0x2A, 0x00 |
| (4,11) | 红 CHAPTER5_BANDIT | 游牧民 Lv.3 | IRONBOW | 00, 03, 0x2A, 0x00 |
| (4,13) | 红 CHAPTER5_BANDIT | 游牧民 Lv.4 | STEELBOW | 00, 00, 0x2A, 0x00 |
| (2,14) | 红 UNKNOWN_4E | 山贼 Lv.11 | KILLERAXE, HANDAXE | 03, 03, 0x00, 0x20 |
| (1,15) | 红 CHAPTER5_BANDIT | 山贼 Lv.6 | HANDAXE | 00, 03, 0x04, 0x00 |
| (3,15) | 红 CHAPTER5_BANDIT | 山贼 Lv.6 | HANDAXE | 00, 03, 0x04, 0x00 |
| (2,16) | 红 CHAPTER5_BANDIT | 山贼 Lv.6 | HANDAXE | 00, 00, 0x0C, 0x00 |
| (2,17) | 红 CHAPTER5_BANDIT | 山贼 Lv.6 | HANDAXE | 00, 00, 0x0C, 0x00 |
| (1,18) | 红 CHAPTER5_BANDIT | 魔法师 Lv.5 | FIRE | 00, 06, 0x0A, 0x00 |
| (3,18) | 红 CHAPTER5_BANDIT | 佣兵 Lv.5 | STEELBLADE | 00, 06, 0x0A, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L567) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter5.c#L21) | — |
| T1 绿 | [绿2 SAUL、DOROTHY (10,4) (10,3)](../../../gameinfo/chapterinfo/chapterunits.c#L650) / 移动 SAUL,20,5 / 移动 DOROTHY,20,6 / 退场 SAUL / 退场 DOROTHY · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter5.c#L45) | FLAG_CHAPTER5_4 |
| T12–15 红 | [红2 山贼×2 (0,4) (0,17)](../../../gameinfo/chapterinfo/chapterunits.c#L624) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L695) | — |
| 困难 T15–20 红 | [红2 山贼×2 (18,7) (17,8)](../../../gameinfo/chapterinfo/chapterunits.c#L642) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L713) | — |
| 困难 T15–20 红 | [红2 山贼×2 (18,7) (17,8)](../../../gameinfo/chapterinfo/chapterunits.c#L642) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L713) | — |
| 困难 T16–18 红 | [红2 山贼×2 (0,4) (0,17)](../../../gameinfo/chapterinfo/chapterunits.c#L624) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L695) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |
| (7,16) 至 (7,17) | 含分支 · 检查 IsBluePhase / 改格 6,16 / 检查 IsHard / [红4 佣兵×2、游牧民×2 (5,16) (5,17) (4,17) (4,16)](../../../gameinfo/chapterinfo/chapterunits.c#L632) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter5.c#L69) | FLAG_CHAPTER5_BARRIER |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (7,2) 道具店 | `ShopItems_Chapter5_Vendor` | — |
| (10,2) 访问 | 获得 GANTSLANCE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter5.c#L99) | FLAG_CHAPTER5_VILLAGE |
| (10,1) 破坏 | — | FLAG_CHAPTER5_VILLAGE |
| (11,20) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter5.c#L116) | — |
| (12,20) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter5.c#L131) | — |
| (8,19) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter5.c#L146) | — |
| (2,14) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Chapter5](../../../gameinfo/chapterinfo/events/ch5.c#L46) · [UnitInfo_Chapter5_Blue](../../../gameinfo/chapterinfo/chapterunits.c#L567) · [UnitInfo_Chapter5_Red](../../../gameinfo/chapterinfo/chapterunits.c#L589) · [EventScr_Chapter5_Victory](../../../gameinfo/chapterinfo/event_scripts/chapter5.c#L161)

底图 `MapTsa_Ch5`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch5`。

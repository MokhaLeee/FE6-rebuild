# 第 12X 章 · 暗道盗宝竞速

[章节总览](README.md) · [原始底图](images/ch12x-map.png) · `CHAPTER_12X` · 28×27 · 初始视距 5

**目标**　制压 (25,1)

**去向**　13

## 推进与取舍

八个出击位从西南向东北，视野有限。三名盗贼与大量山贼把开箱和清路变成并行任务。

先按盗贼距离分配宝箱，再给罗伊留出直达王座的人手。若一条近路让同一人包办全部开锁，分兵动机会明显降低。

## 地形与部署

![地形白模及部署](images/ch12x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　ROAD × 415、WALL × 298、FLOOR_17 × 18、CHEST × 12、CLIFF × 9、STAIRS × 3、THRONE × 1。

**红方 26 人**　山贼×13、剑士×4、盗贼×3、弓手×3、狂战士×1、德鲁伊×1、萨满×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 山贼×3、剑士×1、弓手×1 |
| 东北 | 7 | 山贼×2、剑士×2、狂战士×1、德鲁伊×1、弓手×1 |
| 西南 | 6 | 山贼×3、盗贼×2、弓手×1 |
| 东南 | 8 | 山贼×5、盗贼×1、萨满×1、剑士×1 |

**蓝方模板**　8 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (17,0) | 红 UNKNOWN_B7 | 剑士 Lv.15 | STEELSWORD | 00, 00, 0x0A, 0x00 |
| (25,1) | 红 UNKNOWN_B8 | 狂战士 Lv.2 | SILVERAXE, HANDAXE | 03, 03, 0x02, 0x20 |
| (24,2) | 红 UNKNOWN_B7 | 山贼 Lv.14 | DEVILAXE | 03, 03, 0x22, 0x00 |
| (26,2) | 红 UNKNOWN_B7 | 剑士 Lv.14 | KILLINGEDGE | 03, 03, 0x0A, 0x00 |
| (21,3) | 红 UNKNOWN_B7 | 德鲁伊 Lv.1 | ECLIPSE, PHYSICSTAFF, NOSFERATU | 00, 03, 0x02, 0x00 |
| (1,4) | 红 UNKNOWN_B7 | 剑士 Lv.13 | STEELSWORD | 00, 00, 0x0A, 0x00 |
| (16,5) | 红 UNKNOWN_B7 | 山贼 Lv.14 | POISONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| (8,6) | 红 UNKNOWN_B7 | 山贼 Lv.14 | STEELAXE | 00, 03, 0x0A, 0x00 |
| (18,6) | 红 UNKNOWN_B7 | 弓手 Lv.14 | STEELBOW | 00, 03, 0x2A, 0x00 |
| (4,8) | 红 UNKNOWN_B7 | 山贼 Lv.14 | POISONAXE, HANDAXE | 00, 03, 0x0A, 0x00 |
| (3,13) | 红 UNKNOWN_B7 | 山贼 Lv.14 | POISONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| (10,13) | 红 UNKNOWN_B7 | 弓手 Lv.14 | STEELBOW | 00, 00, 0x2A, 0x00 |
| (11,14) | 红 UNKNOWN_B7 | 盗贼 Lv.15 | IRONSWORD, LOCKPICK | 06, 05, 0x1A, 0x00 |
| (25,14) | 红 UNKNOWN_B7 | 山贼 Lv.15 | POISONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| (4,15) | 红 UNKNOWN_B7 | 盗贼 Lv.14 | IRONSWORD, LOCKPICK | 06, 05, 0x1A, 0x00 |
| (12,16) | 红 UNKNOWN_B7 | 山贼 Lv.14 | HALBERD | 00, 03, 0x3A, 0x00 |
| (5,17) | 红 UNKNOWN_B7 | 弓手 Lv.13 | STEELBOW | 00, 03, 0x2A, 0x00 |
| (26,18) | 红 UNKNOWN_B7 | 山贼 Lv.15 | POISONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| (6,19) | 红 UNKNOWN_B7 | 山贼 Lv.13 | STEELAXE | 00, 00, 0x0A, 0x00 |
| (14,21) | 红 UNKNOWN_B7 | 萨满 Lv.15 | FLUX | 00, 03, 0x0A, 0x00 |
| (13,22) | 红 UNKNOWN_B7 | 山贼 Lv.14 | HALBERD | 00, 03, 0x3A, 0x00 |
| (24,23) | 红 UNKNOWN_B7 | 剑士 Lv.15 | STEELSWORD | 00, 00, 0x0A, 0x00 |
| (18,25) | 红 UNKNOWN_B7 | 山贼 Lv.15 | STEELAXE | 00, 03, 0x0A, 0x00 |
| (24,25) | 红 UNKNOWN_B7 | 山贼 Lv.14 | STEELAXE | 00, 00, 0x0A, 0x00 |
| (18,26) | 红 UNKNOWN_B7 | 盗贼 Lv.14 | IRONSWORD, LOCKPICK | 06, 05, 0x1A, 0x00 |
| (26,26) | 红 UNKNOWN_B7 | 山贼 Lv.14 | POISONAXE, HANDAXE | 00, 03, 0x0A, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 调用 AddChapter12xGasTraps / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L7451) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter12x.c#L22) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (12,24) 宝箱 | ELIXIR | — |
| (3,17) 宝箱 | ANTITOXIN | — |
| (7,8) 宝箱 | TORCH | — |
| (18,16) 宝箱 | ANTITOXIN | — |
| (19,9) 宝箱 | ELIXIR | — |
| (11,4) 宝箱 | LOCKPICK | — |
| (25,12) 宝箱 | REDGEM | — |
| (25,20) 宝箱 | ANTITOXIN | — |
| (26,24) 宝箱 | ANTITOXIN | — |
| (1,3) 宝箱 | CHESTKEY | — |
| (13,15) 宝箱 | ELIXIR | — |
| (13,0) 宝箱 | WHITEGEM | — |
| (25,1) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch12x](../../../gameinfo/chapterinfo/events/ch12x.c#L52) · [UnitInfo_Unk_08684824](../../../gameinfo/chapterinfo/chapterunits.c#L7451) · [UnitInfo_Unk_086848B4](../../../gameinfo/chapterinfo/chapterunits.c#L7465) · [EventScr_Unk_08674F84](../../../gameinfo/chapterinfo/event_scripts/chapter12x.c#L48)

底图 `MapTsa_Ch12x`，地形 `MapAsset8b_TsaConf`，变化表 `MapChange_Ch12x`。

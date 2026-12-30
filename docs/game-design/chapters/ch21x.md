# 第 21X 章 · 暗室陷阱与宝箱

[章节总览](README.md) · [原始底图](images/ch21x-map.png) · `CHAPTER_21X` · 32×29 · 初始视距 8

**目标**　制压 (15,1)

**去向**　22

## 推进与取舍

从南向北，狙击手和佣兵封住走廊，德鲁伊补足魔法伤害。六只宝箱的结果受脚本控制。

踩踏式火焰和尖刺使抢箱路线带有风险。先探路再送开锁者进入，衡量逐箱搜索相对直取王座的额外损耗。

## 地形与部署

![地形白模及部署](images/ch21x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　FLOOR_17 × 599、WALL × 223、LAKE × 89、CHEST × 6、STAIRS × 6、BRIDGE × 4、THRONE × 1。

**红方 45 人**　佣兵×9、狙击手×9、德鲁伊×6、勇者×6、萨满×5、重甲兵×4、将军×4、狂战士×1、弓手×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 15 | 德鲁伊×4、勇者×3、佣兵×3、狙击手×2、萨满×1、狂战士×1、弓手×1 |
| 东北 | 13 | 德鲁伊×2、狙击手×2、佣兵×2、重甲兵×2、将军×2、萨满×2、勇者×1 |
| 西南 | 9 | 狙击手×3、佣兵×2、勇者×1、重甲兵×1、将军×1、萨满×1 |
| 东南 | 8 | 狙击手×2、佣兵×2、重甲兵×1、将军×1、勇者×1、萨满×1 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (15,1) | 红 UNKNOWN_C4 | 德鲁伊 Lv.17 | NOSFERATU | 03, 03, 0x01, 0x20 |
| (10,2) | 红 UNKNOWN_C5 | 狂战士 Lv.10 | DEVILAXE, HANDAXE | 03, 03, 0x29, 0x00 |
| (13,2) | 红 UNKNOWN_C5 | 德鲁伊 Lv.10 | FENRIR, PHYSICSTAFF | 03, 03, 0x01, 0x00 |
| (17,2) | 红 UNKNOWN_C5 | 德鲁伊 Lv.10 | FENRIR, PHYSICSTAFF | 03, 03, 0x01, 0x00 |
| (20,2) | 红 UNKNOWN_C5 | 将军 Lv.10 | SILVERLANCE, HANDAXE | 03, 03, 0x29, 0x00 |
| (27,2) | 红 UNKNOWN_C5 | 佣兵 Lv.20 | LANCEREAVER | 00, 03, 0x01, 0x00 |
| (5,5) | 红 UNKNOWN_C5 | 萨满 Lv.18 | NOSFERATU | 00, 03, 0x01, 0x00 |
| (29,5) | 红 UNKNOWN_C5 | 萨满 Lv.19 | FENRIR | 00, 00, 0x09, 0x00 |
| (2,6) | 红 UNKNOWN_C5 | 勇者 Lv.12 | ARMORSLAYER | 03, 03, 0x29, 0x00 |
| (11,6) | 红 UNKNOWN_C5 | 弓手 Lv.19 | STEELBOW | 00, 03, 0x09, 0x00 |
| (15,6) | 红 UNKNOWN_C5 | 勇者 Lv.10 | BRAVESWORD | 00, 03, 0x01, 0x00 |
| (19,6) | 红 UNKNOWN_C5 | 萨满 Lv.19 | FLUX | 00, 03, 0x09, 0x00 |
| (29,6) | 红 UNKNOWN_C5 | 将军 Lv.12 | HORSESLAYER, HANDAXE | 03, 03, 0x29, 0x00 |
| (6,9) | 红 UNKNOWN_C5 | 佣兵 Lv.19 | STEELSWORD | 00, 03, 0x09, 0x00 |
| (7,9) | 红 UNKNOWN_C5 | 佣兵 Lv.20 | LANCEREAVER | 00, 00, 0x09, 0x00 |
| (10,9) | 红 UNKNOWN_C5 | 狙击手 Lv.10 | KILLERBOW | 00, 03, 0x01, 0x00 |
| (20,9) | 红 UNKNOWN_C5 | 德鲁伊 Lv.10 | FENRIR | 00, 03, 0x01, 0x00 |
| (23,9) | 红 UNKNOWN_C5 | 重甲兵 Lv.19 | AXEREAVER, JAVELIN | 00, 03, 0x09, 0x00 |
| (24,9) | 红 UNKNOWN_C5 | 重甲兵 Lv.19 | AXEREAVER, JAVELIN | 00, 03, 0x09, 0x00 |
| (15,10) | 红 UNKNOWN_C5 | 德鲁伊 Lv.8 | SILENCESTAFF, FENRIR, PHYSICSTAFF | 03, 03, 0x09, 0x00 |
| (11,11) | 红 UNKNOWN_C5 | 德鲁伊 Lv.6 | NOSFERATU | 00, 00, 0x29, 0x00 |
| (19,11) | 红 UNKNOWN_C5 | 狙击手 Lv.6 | STEELBOW | 00, 06, 0x29, 0x00 |
| (0,13) | 红 UNKNOWN_C5 | 勇者 Lv.10 | SILVERSWORD | 00, 06, 0x01, 0x00 |
| (1,13) | 红 UNKNOWN_C5 | 狙击手 Lv.7 | STEELBOW | 00, 06, 0x29, 0x00 |
| (27,13) | 红 UNKNOWN_C5 | 佣兵 Lv.18 | STEELSWORD | 00, 03, 0x01, 0x00 |
| (29,13) | 红 UNKNOWN_C5 | 狙击手 Lv.7 | STEELBOW | 00, 06, 0x29, 0x00 |
| (30,13) | 红 UNKNOWN_C5 | 勇者 Lv.10 | SILVERSWORD | 00, 06, 0x01, 0x00 |
| (3,14) | 红 UNKNOWN_C5 | 佣兵 Lv.18 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (3,17) | 红 UNKNOWN_C5 | 狙击手 Lv.7 | STEELBOW | 00, 03, 0x29, 0x00 |
| (4,19) | 红 UNKNOWN_C5 | 狙击手 Lv.7 | STEELBOW | 00, 06, 0x29, 0x00 |
| (6,19) | 红 UNKNOWN_C5 | 萨满 Lv.18 | NOSFERATU | 03, 03, 0x01, 0x00 |
| (23,19) | 红 UNKNOWN_C5 | 萨满 Lv.19 | FENRIR | 00, 00, 0x09, 0x00 |
| (26,19) | 红 UNKNOWN_C5 | 将军 Lv.12 | SILVERLANCE, HANDAXE | 00, 06, 0x29, 0x00 |
| (0,20) | 红 UNKNOWN_C5 | 重甲兵 Lv.19 | STEELLANCE, JAVELIN | 03, 03, 0x01, 0x00 |
| (3,20) | 红 UNKNOWN_C5 | 将军 Lv.12 | SILVERLANCE, HANDAXE | 00, 06, 0x29, 0x00 |
| (27,20) | 红 UNKNOWN_C5 | 狙击手 Lv.7 | STEELBOW | 00, 06, 0x29, 0x00 |
| (30,20) | 红 UNKNOWN_C5 | 重甲兵 Lv.19 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (4,26) | 红 UNKNOWN_C5 | 佣兵 Lv.20 | STEELSWORD | 00, 00, 0x01, 0x00 |
| (26,26) | 红 UNKNOWN_C5 | 佣兵 Lv.19 | LIGHTBRAND | 00, 03, 0x01, 0x00 |
| (0,27) | 红 UNKNOWN_C5 | 勇者 Lv.10 | BRAVESWORD, VULNERARY | 00, 00, 0x01, 0x00 |
| (2,27) | 红 UNKNOWN_C5 | 狙击手 Lv.8 | SILVERBOW | 00, 00, 0x01, 0x00 |
| (28,27) | 红 UNKNOWN_C5 | 狙击手 Lv.8 | SILVERBOW | 00, 00, 0x01, 0x00 |
| (30,27) | 红 UNKNOWN_C5 | 勇者 Lv.10 | SILVERSWORD, VULNERARY | 00, 00, 0x01, 0x00 |
| (4,28) | 红 UNKNOWN_C5 | 佣兵 Lv.20 | STEELSWORD | 00, 00, 0x01, 0x00 |
| (26,28) | 红 UNKNOWN_C5 | 佣兵 Lv.20 | STEELSWORD | 00, 00, 0x01, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 调用 AddChapter21xStepTraps / 调用 Chapter21x_ChooseTrappedChests / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L8126) / 检查 IsMeladyBlueDeployed / 检查 IsZeissBlueDeployed · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter21x.c#L32) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (3,1) 宝箱 | 含分支 · 获得 ELIXIR / [红1 龙人×1 (3,0)](../../../gameinfo/chapterinfo/chapterunits.c#L8193) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter21x.c#L90) | — |
| (6,1) 宝箱 | 含分支 · 获得 ELIXIR / [红1 龙人×1 (6,0)](../../../gameinfo/chapterinfo/chapterunits.c#L8200) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter21x.c#L108) | — |
| (14,12) 宝箱 | 含分支 · 获得 ELIXIR / [红1 龙人×1 (14,11)](../../../gameinfo/chapterinfo/chapterunits.c#L8207) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter21x.c#L126) | — |
| (16,12) 宝箱 | 含分支 · 获得 ELIXIR / [红1 龙人×1 (16,11)](../../../gameinfo/chapterinfo/chapterunits.c#L8214) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter21x.c#L144) | — |
| (25,1) 宝箱 | 含分支 · 获得 ELIXIR / [红1 龙人×1 (25,0)](../../../gameinfo/chapterinfo/chapterunits.c#L8221) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter21x.c#L162) | — |
| (29,1) 宝箱 | 含分支 · 获得 ELIXIR / [红1 龙人×1 (29,0)](../../../gameinfo/chapterinfo/chapterunits.c#L8228) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter21x.c#L180) | — |
| (15,1) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch21x](../../../gameinfo/chapterinfo/events/ch21x.c#L46) · [UnitInfo_Unk_08685BC0](../../../gameinfo/chapterinfo/chapterunits.c#L8126) · [UnitInfo_Unk_08685C70](../../../gameinfo/chapterinfo/chapterunits.c#L8142) · [EventScr_Unk_08675E8C](../../../gameinfo/chapterinfo/event_scripts/chapter21x.c#L198)

底图 `MapTsa_Ch21x`，地形 `MapAsset04_TsaConf`，变化表 `MapChange_Ch21x`。

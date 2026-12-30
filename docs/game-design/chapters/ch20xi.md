# 第 20XI 章 · 北上突破密集守军

[章节总览](README.md) · [原始底图](images/ch20xi-map.png) · `CHAPTER_20X_I` · 32×32

**目标**　制压 (16,1)

**去向**　21

## 推进与取舍

从南缘朝北端王座走。弓手、战士和萨满共同守路，先拆能覆盖通道的远程点，再让近战处理斧兵。

没有固定回合增援表催促，压力取决于一次接触多少守军。改墙后检查相邻通道是否会同时受到同一批远程敌人攻击。

## 地形与部署

![地形白模及部署](images/ch20xi-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　FLOOR_17 × 655、WALL × 327、WALL_BREAKABLE × 38、STAIRS × 3、THRONE × 1。

**红方 40 人**　弓手×7、战士×7、萨满×6、勇士×6、狙击手×5、德鲁伊×3、剑圣×3、剑士×2、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 10 | 萨满×2、弓手×2、勇士×2、德鲁伊×1、狙击手×1、剑士×1、战士×1 |
| 东北 | 12 | 萨满×2、狙击手×2、战士×2、将军×1、德鲁伊×1、剑圣×1、剑士×1、弓手×1、勇士×1 |
| 西南 | 9 | 弓手×2、战士×2、狙击手×1、剑圣×1、萨满×1、德鲁伊×1、勇士×1 |
| 东南 | 9 | 弓手×2、勇士×2、战士×2、狙击手×1、萨满×1、剑圣×1 |

**蓝方模板**　13 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (16,1) | 红 UNKNOWN_BA | 将军 Lv.12 | SILVERLANCE, SPEAR | 03, 03, 0x01, 0x20 |
| (9,2) | 红 UNKNOWN_BB | 勇士 Lv.18 | HAMMER | 00, 06, 0x01, 0x00 |
| (5,3) | 红 UNKNOWN_BB | 战士 Lv.18 | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| (21,3) | 红 UNKNOWN_BB | 剑士 Lv.18 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (27,3) | 红 UNKNOWN_BB | 战士 Lv.18 | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| (8,4) | 红 UNKNOWN_BB | 萨满 Lv.16 | FLUX | 00, 06, 0x01, 0x00 |
| (16,4) | 红 UNKNOWN_BB | 剑圣 Lv.8 | KILLINGEDGE | 00, 06, 0x01, 0x00 |
| (24,5) | 红 UNKNOWN_BB | 弓手 Lv.20 | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| (6,6) | 红 UNKNOWN_BB | 弓手 Lv.17 | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| (11,6) | 红 UNKNOWN_BB | 狙击手 Lv.7 | LONGBOW | 00, 06, 0x29, 0x00 |
| (21,8) | 红 UNKNOWN_BB | 狙击手 Lv.7 | LONGBOW | 00, 06, 0x29, 0x00 |
| (23,8) | 红 UNKNOWN_BB | 勇士 Lv.18 | HAMMER | 00, 06, 0x01, 0x00 |
| (5,9) | 红 UNKNOWN_BB | 勇士 Lv.6 | SILVERAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| (15,9) | 红 UNKNOWN_BB | 萨满 Lv.18 | FLUX | 00, 03, 0x01, 0x00 |
| (17,9) | 红 UNKNOWN_BB | 萨满 Lv.18 | FLUX | 00, 03, 0x01, 0x00 |
| (23,10) | 红 UNKNOWN_BB | 萨满 Lv.18 | FLUX | 00, 06, 0x01, 0x00 |
| (11,12) | 红 UNKNOWN_BB | 剑士 Lv.18 | STEELSWORD | 00, 06, 0x01, 0x00 |
| (27,12) | 红 UNKNOWN_BB | 战士 Lv.18 | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| (15,13) | 红 UNKNOWN_BB | 德鲁伊 Lv.5 | BERSERKSTAFF, PHYSICSTAFF, FLUX | 00, 06, 0x01, 0x00 |
| (17,13) | 红 UNKNOWN_BB | 德鲁伊 Lv.5 | SLEEPSTAFF, PHYSICSTAFF, NOSFERATU | 00, 06, 0x01, 0x00 |
| (9,14) | 红 UNKNOWN_BB | 弓手 Lv.19 | STEELBOW, VULNERARY | 00, 06, 0x01, 0x00 |
| (26,14) | 红 UNKNOWN_BB | 狙击手 Lv.7 | LONGBOW | 00, 06, 0x29, 0x00 |
| (27,16) | 红 UNKNOWN_BB | 弓手 Lv.17 | STEELBOW | 00, 06, 0x29, 0x00 |
| (5,17) | 红 UNKNOWN_BB | 战士 Lv.18 | STEELAXE | 00, 06, 0x01, 0x00 |
| (9,17) | 红 UNKNOWN_BB | 剑圣 Lv.7 | BRAVESWORD | 00, 06, 0x29, 0x00 |
| (12,17) | 红 UNKNOWN_BB | 狙击手 Lv.7 | LONGBOW | 03, 03, 0x29, 0x00 |
| (21,17) | 红 UNKNOWN_BB | 狙击手 Lv.7 | LONGBOW | 00, 06, 0x29, 0x00 |
| (8,19) | 红 UNKNOWN_BB | 萨满 Lv.16 | FLUX | 00, 06, 0x01, 0x00 |
| (6,21) | 红 UNKNOWN_BB | 弓手 Lv.17 | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| (17,21) | 红 UNKNOWN_BB | 勇士 Lv.7 | BRAVEAXE | 00, 06, 0x29, 0x00 |
| (24,21) | 红 UNKNOWN_BB | 弓手 Lv.19 | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| (13,22) | 红 UNKNOWN_BB | 弓手 Lv.19 | STEELBOW, VULNERARY | 00, 06, 0x29, 0x00 |
| (19,22) | 红 UNKNOWN_BB | 萨满 Lv.18 | FLUX | 00, 06, 0x01, 0x00 |
| (5,24) | 红 UNKNOWN_BB | 德鲁伊 Lv.7 | NOSFERATU, MENDSTAFF | 00, 06, 0x01, 0x00 |
| (10,25) | 红 UNKNOWN_BB | 勇士 Lv.18 | HAMMER | 00, 06, 0x01, 0x00 |
| (18,25) | 红 UNKNOWN_BB | 勇士 Lv.18 | HAMMER | 00, 06, 0x01, 0x00 |
| (24,25) | 红 UNKNOWN_BB | 剑圣 Lv.7 | LIGHTBRAND | 00, 06, 0x01, 0x00 |
| (11,26) | 红 UNKNOWN_BB | 战士 Lv.18 | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| (17,26) | 红 UNKNOWN_BB | 战士 Lv.18 | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| (26,26) | 红 UNKNOWN_BB | 战士 Lv.19 | POISONAXE, HANDAXE | 00, 06, 0x29, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L7727) / 检查 IsZelotBlueDeployed / 检查 IsJunoBlueDeployed · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20ax.c#L22) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (16,1) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch20cx](../../../gameinfo/chapterinfo/events/ch20ax.c#L40) · [UnitInfo_Unk_08685100](../../../gameinfo/chapterinfo/chapterunits.c#L7727) · [UnitInfo_Unk_086851E0](../../../gameinfo/chapterinfo/chapterunits.c#L7746) · [EventScr_Unk_086756A8](../../../gameinfo/chapterinfo/event_scripts/chapter20ax.c#L76)

底图 `MapTsa_Ch20cx`，地形 `MapAsset10_TsaConf`，变化表 `MapChange_Ch20cx`。

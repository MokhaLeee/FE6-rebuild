# 教学 · 横向教学走廊

[章节总览](README.md) · [原始底图](images/tutorial-map.png) · `CHAPTER_TUTORIAL` · 27×10

**目标**　制压 (22,4)

**去向**　独立教学

## 推进与取舍

从最西端独自向东。先接触散兵，再在 (12,3) 访问，最后挑战据守 (22,4) 的 Bors。

全图移动检查与分回合提示交织。改动第一个士兵的位置时，核对玩家提前接敌是否会跳过提示。

## 地形与部署

![地形白模及部署](images/tutorial-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 178、PEAK × 28、CLIFF × 16、MOUNTAIN × 14、SEA × 9、TILE_2E × 8、TILE_2C × 8、FOREST × 7、VILLAGE × 1、GATE_0B × 1。

**红方 5 人**　角色默认职业×5

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 东北 | 1 | 角色默认职业×1 |
| 西南 | 1 | 角色默认职业×1 |
| 东南 | 3 | 角色默认职业×3 |

**蓝方模板**　1 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (22,4) | 红 BORS_TUTORIAL | 角色默认职业 Lv.1 | IRONLANCE | 03, 03 |
| (9,5) | 红 TUTORIAL_SOLDIER | 角色默认职业 Lv.1 | SLIMLANCE | 0 |
| (19,5) | 红 TUTORIAL_SOLDIER | 角色默认职业 Lv.1 | SLIMLANCE | 0 |
| (18,6) | 红 TUTORIAL_ARCHER | 角色默认职业 Lv.1 | IRONBOW | 00, 03 |
| (17,7) | 红 TUTORIAL_SOLDIER | 角色默认职业 Lv.1 | SLIMLANCE | 00, 03 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_TUTORIAL_4 / [红5 角色默认职业×5 (22,4) (9,5) (19,5) (17,7) (18,6)](../../../gameinfo/chapterinfo/chapterunits.c#L43) / [蓝1 ROY (1,0)](../../../gameinfo/chapterinfo/chapterunits.c#L16) / 调用 StartMapSongBgm · [脚本](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L21) | — |
| T1 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L79) | — |
| T2 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L98) | — |
| T3 蓝 | [蓝1 WOLT (10,0)](../../../gameinfo/chapterinfo/chapterunits.c#L23) · [脚本](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L43) | — |
| T4 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L108) | — |
| T5 蓝 | [蓝1 LILINA (13,9)](../../../gameinfo/chapterinfo/chapterunits.c#L30) · [脚本](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L66) | — |
| T7 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L118) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |
| (0,0) 至 (26,9) | 含分支 · 检查 IsActiveUnitRoy / 检查 IsActiveUnitWolt / 检查 IsActiveUnitLilina / 检查 IsCombatAction / 置位 FLAG_TUTORIAL_14 / 检查 Tutorial_CheckFirstVisit / 调用 Tutorial_DisableUnitMenuHelp / 置位 FLAG_TUTORIAL_15 / 置位 FLAG_TUTORIAL_16 / 检查 IsAnyTutorialUnitDamaged / 置位 FLAG_TUTORIAL_25 / 检查 IsBossDefeated / 置位 FLAG_TUTORIAL_26 / 检查 IsAnyTutorialUnitPastColumn16 / 置位 FLAG_TUTORIAL_24 · [脚本](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L369) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (12,3) 访问 | 地形变化 0 / 获得 VULNERARY · [脚本](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L349) | FLAG_TUTORIAL_13 |
| (12,2) 破坏 | — | FLAG_TUTORIAL_13 |
| (22,4) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Tutorial](../../../gameinfo/chapterinfo/events/ch0.c#L52) · [UnitInfo_Unk_086799E4](../../../gameinfo/chapterinfo/chapterunits.c#L43) · [UnitInfo_Unk_08679974](../../../gameinfo/chapterinfo/chapterunits.c#L16) · [EventScr_Unk_0866B5A0](../../../gameinfo/chapterinfo/event_scripts/tutorial.c#L476)

底图 `MapTsa_Chapter0`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch0`。

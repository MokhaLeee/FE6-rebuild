# 终章 · 短纵深首领战

[章节总览](README.md) · [原始底图](images/chfinal-map.png) · `CHAPTER_FINAL` · 17×18

**目标**　击破伊敦

**去向**　结局

## 推进与取舍

队伍从南面靠近 (8,2)。初始表中的伊敦使用女性萨满职业，开场演出和实际战斗形态要分开看。

目标是击倒伊敦并触发标志 114。随机增援使拖延有代价，规划最后一击时也要给身后的队员留安全格。

## 地形与部署

![地形白模及部署](images/chfinal-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　FLOOR_18 × 119、WALL × 110、TILE_00 × 48、STAIRS × 15、FLOOR_17 × 14。

**红方 3 人**　龙人×2、萨满×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 2 | 萨满×1、龙人×1 |
| 东北 | 1 | 龙人×1 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (8,2) | 红 IDUNN | 萨满 Lv.20 | DARKBREATH | 00, 03 |
| (5,7) | 红 UNKNOWN_B2 | 龙人 Lv.19 | FIRESTONE, ELIXIR | 00, 00, 0x09, 0x00 |
| (11,7) | 红 UNKNOWN_B2 | 龙人 Lv.18 | FIRESTONE, ELIXIR | 00, 00, 0x09, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 调用 InitPlayerDeployUnits / 调用 InitPlayerDeployUnitPositions / 调用 RefreshEntityMaps / 调用 RefreshUnitSprites / 移动 ROY,8,9 / 调用 PlaySe269 / 退场 IDUNN / [红1 魔龙×1 (8,2)](../../../gameinfo/chapterinfo/chapterunits.c#L5438) / 调用 FinalChapter_InitUnitQuotes / 移动 ROY,8,16 · [脚本](../../../gameinfo/chapterinfo/event_scripts/final.c#L24) | — |
| T1–255 红 | 含分支 · 检查 IsThreeOrMoreNonBlueAlive / 检查 EventRandOneInFive / [红1 龙人×1 (2,2)](../../../gameinfo/chapterinfo/chapterunits.c#L5445) / [红1 龙人×1 (14,2)](../../../gameinfo/chapterinfo/chapterunits.c#L5452) / [红1 龙人×1 (2,7)](../../../gameinfo/chapterinfo/chapterunits.c#L5459) / [红1 龙人×1 (14,7)](../../../gameinfo/chapterinfo/chapterunits.c#L5466) · [脚本](../../../gameinfo/chapterinfo/event_scripts/final.c#L74) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 源码定位

[ChapterEventInfo_Ch25](../../../gameinfo/chapterinfo/events/final.c#L40) · [UnitInfo_Unk_08681D04](../../../gameinfo/chapterinfo/chapterunits.c#L5413) · [UnitInfo_Unk_08681DB4](../../../gameinfo/chapterinfo/chapterunits.c#L5429) · [EventScr_FinalEnding](../../../gameinfo/chapterinfo/event_scripts/final.c#L134)

底图 `MapTsa_Ch25`，地形 `MapAsset12_TsaConf`，变化表 `无`。

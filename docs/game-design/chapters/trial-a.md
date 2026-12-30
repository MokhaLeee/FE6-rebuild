# 试炼 A · 横向突击

[章节总览](README.md) · [原始底图](images/trial-a-map.png) · `CHAPTER_TRIAL_A` · 28×16

**目标**　制压 (2,3)

**去向**　独立试炼

## 推进与取舍

从东面向西北制压，二十名狂战士和六名剑圣构成近战压力。利用窄处减少同回合能攻击前排的人数。

T5、10、15、20 有增援。底图为 28×16，却引用 MapChange_Ch5，其中 ID 1 从 (6,16) 开始，高 2，超出底图。白模只取原始地形，实际是否调用需另查。

## 地形与部署

![地形白模及部署](images/trial-a-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 210、PEAK × 160、MOUNTAIN × 40、FOREST × 23、TILE_2C × 8、CLIFF × 6、GATE_0B × 1。

**红方 26 人**　狂战士×20、剑圣×6

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 9 | 狂战士×6、剑圣×3 |
| 东北 | 1 | 狂战士×1 |
| 西南 | 13 | 狂战士×10、剑圣×3 |
| 东南 | 3 | 狂战士×3 |

**蓝方模板**　10 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (0,0) | 红 CHAPTER5_BANDIT | 剑圣 Lv.10 | SILVERSWORD | 00, 03, 0x09, 0x00 |
| (4,0) | 红 CHAPTER5_BANDIT | 剑圣 Lv.10 | SILVERSWORD | 00, 03, 0x09, 0x00 |
| (2,3) | 红 UNKNOWN_DB | 狂战士 Lv.15 | KILLERAXE, HANDAXE | 03, 03, 0x09, 0x20 |
| (15,4) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (1,5) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE, ELIXIR | 00, 06, 0x09, 0x00 |
| (3,5) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE | 00, 06, 0x09, 0x00 |
| (2,6) | 红 CHAPTER5_BANDIT | 剑圣 Lv.12 | WODAO | 00, 06, 0x09, 0x00 |
| (11,6) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE, ELIXIR | 00, 06, 0x09, 0x00 |
| (13,6) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| (6,7) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE | 00, 06, 0x09, 0x00 |
| (7,8) | 红 CHAPTER5_BANDIT | 剑圣 Lv.10 | WODAO | 00, 06, 0x09, 0x00 |
| (8,8) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (12,8) | 红 CHAPTER5_BANDIT | 剑圣 Lv.10 | WODAO | 00, 06, 0x09, 0x00 |
| (6,9) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE, ELIXIR | 00, 06, 0x09, 0x00 |
| (13,9) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE, ELIXIR | 00, 00, 0x09, 0x00 |
| (2,12) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| (4,12) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE, ELIXIR | 00, 06, 0x09, 0x00 |
| (8,12) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE | 00, 00, 0x09, 0x00 |
| (3,13) | 红 CHAPTER5_BANDIT | 剑圣 Lv.10 | WODAO | 00, 06, 0x09, 0x00 |
| (22,13) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE | 00, 06, 0x09, 0x00 |
| (0,14) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| (2,14) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| (4,14) | 红 CHAPTER5_BANDIT | 狂战士 Lv.12 | SILVERAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| (21,14) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| (23,14) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE | 00, 06, 0x09, 0x00 |
| (1,15) | 红 CHAPTER5_BANDIT | 狂战士 Lv.10 | STEELAXE, ELIXIR | 00, 00, 0x09, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/trial_a.c#L22) | — |
| T5 红 | [红3 狂战士×3 (1,13) (1,12) (1,11)](../../../gameinfo/chapterinfo/chapterunits.c#L8367) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8423) | — |
| T10 红 | [红3 狂战士×3 (5,2) (4,2) (4,1)](../../../gameinfo/chapterinfo/chapterunits.c#L8376) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8432) | — |
| T15 红 | [红3 狂战士×3 (26,15) (26,14) (26,13)](../../../gameinfo/chapterinfo/chapterunits.c#L8385) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8441) | — |
| T20 红 | [红3 狂战士×3 (26,0) (26,1) (26,2)](../../../gameinfo/chapterinfo/chapterunits.c#L8394) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L8450) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 转入 0 · [脚本](../../../gameinfo/chapterinfo/event_scripts/trial_a.c#L39) | FLAG_3 |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (2,3) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Xmap1](../../../gameinfo/chapterinfo/events/trail1.c#L45) · [UnitInfo_Unk_086860B8](../../../gameinfo/chapterinfo/chapterunits.c#L8319) · [UnitInfo_Unk_08686168](../../../gameinfo/chapterinfo/chapterunits.c#L8335) · [EventScr_Unk_08675FF8](../../../gameinfo/chapterinfo/event_scripts/trial_a.c#L29)

底图 `MapTsa_Xmap1`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch5`。

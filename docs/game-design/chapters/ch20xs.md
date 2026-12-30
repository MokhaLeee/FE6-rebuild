# 第 20XS 章 · 六处候选据点

[章节总览](README.md) · [原始底图](images/ch20xs-map.png) · `CHAPTER_20X_S` · 29×29

**目标**　找出真据点并制压 (3,10)、(8,14)、(3,24)、(12,26)、(17,8)、(21,15)

**去向**　21

## 推进与取舍

从东北向六处候选点展开侦察。开场选定真据点，罗伊要实际前往候选格，不能预设单一路线。

错误制压会招来增援。弓骑覆盖开阔地，分队搜索前先给罗伊留护卫，分别测试第一处命中和连续猜错的行程。

## 地形与部署

![地形白模及部署](images/ch20xs-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 561、RIVER × 149、TILE_2C × 48、PEAK × 41、FOREST × 26、BRIDGE × 7、GATE_0B × 6、MOUNTAIN × 3。

**红方 34 人**　游牧民×15、游牧骑兵×10、德鲁伊×3、龙骑士×3、龙骑将×2、萨满×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 13 | 游牧民×7、游牧骑兵×4、德鲁伊×1、萨满×1 |
| 东北 | 7 | 游牧骑兵×3、游牧民×3、龙骑士×1 |
| 西南 | 11 | 游牧民×5、游牧骑兵×3、德鲁伊×1、龙骑士×1、龙骑将×1 |
| 东南 | 3 | 德鲁伊×1、龙骑士×1、龙骑将×1 |

**蓝方模板**　14 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (7,1) | 红 UNKNOWN_BC | 萨满 Lv.19 | FLUX, VULNERARY | 00, 03, 0x0A, 0x00 |
| (9,1) | 红 UNKNOWN_BC | 游牧民 Lv.20 | SHORTBOW | 00, 00, 0x0A, 0x00 |
| (11,1) | 红 UNKNOWN_BC | 游牧骑兵 Lv.7 | SHORTBOW, STEELSWORD | 00, 03, 0x0A, 0x00 |
| (14,1) | 红 UNKNOWN_BC | 游牧民 Lv.20 | SHORTBOW | 00, 00, 0x0A, 0x00 |
| (17,8) | 红 UNKNOWN_BE | 游牧骑兵 Lv.8 | SHORTBOW, SILVERSWORD | 03, 03, 0x02, 0x20 |
| (7,9) | 红 UNKNOWN_BC | 游牧民 Lv.20 | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| (9,9) | 红 UNKNOWN_BC | 游牧民 Lv.18 | SHORTBOW | 00, 03, 0x2A, 0x00 |
| (3,10) | 红 UNKNOWN_C0 | 游牧骑兵 Lv.8 | SHORTBOW, LANCEREAVER | 03, 03, 0x0A, 0x20 |
| (8,10) | 红 UNKNOWN_BC | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 03, 0x0A, 0x00 |
| (16,10) | 红 UNKNOWN_BC | 游牧民 Lv.18 | SHORTBOW, VULNERARY | 00, 06, 0x2A, 0x00 |
| (19,10) | 红 UNKNOWN_BC | 游牧民 Lv.19 | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| (8,11) | 红 UNKNOWN_BC | 游牧民 Lv.19 | SHORTBOW | 00, 03, 0x2A, 0x00 |
| (18,11) | 红 UNKNOWN_BC | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 06, 0x0A, 0x00 |
| (20,11) | 红 UNKNOWN_BC | 游牧骑兵 Lv.7 | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| (17,12) | 红 UNKNOWN_BC | 游牧民 Lv.19 | SHORTBOW | 00, 06, 0x2A, 0x00 |
| (1,13) | 红 UNKNOWN_BC | 游牧民 Lv.20 | SHORTBOW, VULNERARY | 00, 00, 0x2A, 0x00 |
| (3,13) | 红 UNKNOWN_BC | 游牧民 Lv.18 | SHORTBOW | 00, 00, 0x2A, 0x00 |
| (27,13) | 红 UNKNOWN_BD | 龙骑士 Lv.18 | STEELLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| (2,14) | 红 UNKNOWN_BC | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| (8,14) | 红 UNKNOWN_C1 | 德鲁伊 Lv.7 | FENRIR, SLEEPSTAFF | 03, 03, 0x0A, 0x20 |
| (2,15) | 红 UNKNOWN_BC | 游牧民 Lv.19 | SHORTBOW | 00, 00, 0x2A, 0x00 |
| (21,15) | 红 UNKNOWN_BF | 德鲁伊 Lv.7 | FENRIR, BERSERKSTAFF | 03, 03, 0x0A, 0x20 |
| (27,15) | 红 UNKNOWN_BD | 龙骑将 Lv.9 | SILVERLANCE | 00, 00, 0x0A, 0x00 |
| (13,17) | 红 UNKNOWN_BD | 龙骑士 Lv.18 | STEELLANCE, JAVELIN | 00, 06, 0x0A, 0x00 |
| (27,17) | 红 UNKNOWN_BD | 龙骑士 Lv.18 | AXEREAVER, JAVELIN | 00, 00, 0x0A, 0x00 |
| (2,19) | 红 UNKNOWN_BC | 游牧民 Lv.19 | SHORTBOW, VULNERARY | 00, 00, 0x2A, 0x00 |
| (4,19) | 红 UNKNOWN_BC | 游牧民 Lv.19 | SHORTBOW | 00, 00, 0x2A, 0x00 |
| (14,19) | 红 UNKNOWN_BD | 龙骑将 Lv.9 | SILVERLANCE | 00, 06, 0x0A, 0x00 |
| (3,20) | 红 UNKNOWN_BC | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| (3,24) | 红 UNKNOWN_C2 | 游牧骑兵 Lv.8 | SHORTBOW, KILLINGEDGE | 03, 03, 0x0A, 0x20 |
| (7,25) | 红 UNKNOWN_BC | 游牧民 Lv.19 | SHORTBOW, VULNERARY | 00, 00, 0x2A, 0x00 |
| (9,25) | 红 UNKNOWN_BC | 游牧民 Lv.19 | SHORTBOW | 00, 03, 0x2A, 0x00 |
| (8,26) | 红 UNKNOWN_BC | 游牧骑兵 Lv.6 | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| (12,26) | 红 UNKNOWN_C3 | 德鲁伊 Lv.7 | NOSFERATU, SILENCESTAFF | 03, 03, 0x0A, 0x20 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 调用 Chapter20xS_ChooseRealSeizeTile / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L7816) / 检查 IsSinBlueDeployed / 检查 IsDayanBlueDeployed / 检查 IsSueBlueDeployed · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c#L32) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (3,10) 制压 | 含分支 · 置位 FLAG_3 / [红3 剑士×2、萨满×1 (1,8) (1,10) (2,12)](../../../gameinfo/chapterinfo/chapterunits.c#L7876) / [红3 游牧民×2、萨满×1 (5,8) (5,10) (4,12)](../../../gameinfo/chapterinfo/chapterunits.c#L7885) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c#L97) | FLAG_CHAPTER20XS_4 |
| (8,14) 制压 | 含分支 · 置位 FLAG_3 / [红3 剑士×2、萨满×1 (6,12) (6,13) (7,15)](../../../gameinfo/chapterinfo/chapterunits.c#L7894) / [红2 游牧民×2 (10,13) (10,11)](../../../gameinfo/chapterinfo/chapterunits.c#L7903) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c#L118) | FLAG_CHAPTER20XS_5 |
| (3,24) 制压 | 含分支 · 置位 FLAG_3 / [红3 剑士×2、萨满×1 (1,22) (1,24) (2,26)](../../../gameinfo/chapterinfo/chapterunits.c#L7911) / [红3 游牧民×2、萨满×1 (5,22) (5,24) (4,26)](../../../gameinfo/chapterinfo/chapterunits.c#L7920) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c#L139) | FLAG_CHAPTER20XS_6 |
| (12,26) 制压 | 含分支 · 置位 FLAG_3 / [红3 剑士×2、萨满×1 (10,24) (10,26) (11,28)](../../../gameinfo/chapterinfo/chapterunits.c#L7929) / [红3 游牧民×2、萨满×1 (14,24) (14,26) (13,28)](../../../gameinfo/chapterinfo/chapterunits.c#L7938) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c#L160) | FLAG_CHAPTER20XS_7 |
| (17,8) 制压 | 含分支 · 置位 FLAG_3 / [红3 剑士×2、萨满×1 (15,6) (15,8) (16,10)](../../../gameinfo/chapterinfo/chapterunits.c#L7947) / [红3 游牧民×2、萨满×1 (19,6) (19,8) (18,10)](../../../gameinfo/chapterinfo/chapterunits.c#L7956) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c#L181) | FLAG_CHAPTER20XS_8 |
| (21,15) 制压 | 含分支 · 置位 FLAG_3 / [红3 剑士×2、萨满×1 (19,13) (19,15) (20,17)](../../../gameinfo/chapterinfo/chapterunits.c#L7965) / [红2 萨满×1、游牧民×1 (23,14) (22,17)](../../../gameinfo/chapterinfo/chapterunits.c#L7974) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c#L202) | FLAG_CHAPTER20XS_9 |

## 源码定位

[ChapterEventInfo_Ch20dx](../../../gameinfo/chapterinfo/events/ch20bx.c#L45) · [UnitInfo_Unk_086854A0](../../../gameinfo/chapterinfo/chapterunits.c#L7816) · [UnitInfo_Unk_08685590](../../../gameinfo/chapterinfo/chapterunits.c#L7836) · [EventScr_Unk_08675AE4](../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c#L223)

底图 `MapTsa_Ch20dx`，地形 `MapAsset13_TsaConf`，变化表 `无`。

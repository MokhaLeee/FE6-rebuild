# 第 4 章 · 沿岸接应

[章节总览](README.md) · [原始底图](images/ch4-map.png) · `CHAPTER_4` · 30×17

**目标**　制压 (3,8)

**去向**　5

## 推进与取舍

从东北向西走，南侧商店和村落迫使主力分兵。海盗可从水面迫近，骑兵又能迅速穿过陆地。

T3 接应克拉莉奈，再为 T6 出场的鲁特加留出对话通道。T4、6、8 海盗与接应重叠，推进太快容易让反击击倒招募对象。

## 地形与部署

![地形白模及部署](images/ch4-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 279、SEA × 61、PEAK × 50、CLIFF × 40、TILE_2E × 24、FOREST × 17、RIVER × 15、TILE_2C × 8、HOUSE × 3、VILLAGE × 3、BRIDGE × 3、MOUNTAIN × 2、FORT × 2、GATE_0B × 1、ARMORY × 1、VENDOR × 1。

**红方 17 人**　骑士×11、弓手×3、游牧民×2、龙骑将×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 7 | 骑士×4、龙骑将×1、弓手×1、游牧民×1 |
| 西南 | 10 | 骑士×7、弓手×2、游牧民×1 |

**蓝方模板**　14 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (13,2) | 红 CHAPTER4_LAUS | 骑士 Lv.2 | IRONSWORD | 07, 01, 0x01, 0x00 |
| (1,5) | 红 CHAPTER4_LAUS | 骑士 Lv.4 | IRONSWORD | 07, 07, 0x01, 0x00 |
| (0,6) | 红 CHAPTER4_LAUS | 弓手 Lv.5 | IRONBOW | 07, 03, 0x01, 0x00 |
| (13,7) | 红 CHAPTER4_LAUS | 游牧民 Lv.1 | IRONBOW | 07, 03, 0x01, 0x00 |
| (14,7) | 红 CHAPTER4_LAUS | 骑士 Lv.2 | IRONLANCE | 07, 01, 0x01, 0x00 |
| (3,8) | 红 NARCIAN | 龙骑将 Lv.1 | SILVERLANCE, JAVELIN | 03, 03 |
| (12,8) | 红 CHAPTER4_LAUS | 骑士 Lv.2 | IRONLANCE | 07, 01, 0x01, 0x00 |
| (1,9) | 红 CHAPTER4_LAUS | 游牧民 Lv.1 | IRONBOW | 07, 01, 0x01, 0x00 |
| (2,9) | 红 UNKNOWN_4D | 骑士 Lv.10 | STEELSWORD, JAVELIN | 03, 03, 0x01, 0x20 |
| (4,9) | 红 CHAPTER4_LAUS | 弓手 Lv.4 | IRONBOW | 07, 07, 0x01, 0x00 |
| (0,10) | 红 CHAPTER4_LAUS | 骑士 Lv.3 | IRONSWORD | 07, 01, 0x01, 0x00 |
| (3,10) | 红 CHAPTER4_LAUS | 骑士 Lv.3 | IRONLANCE | 07, 01, 0x01, 0x00 |
| (6,10) | 红 CHAPTER4_LAUS | 骑士 Lv.3 | IRONSWORD | 07, 03, 0x01, 0x00 |
| (0,11) | 红 CHAPTER4_LAUS | 骑士 Lv.5 | IRONLANCE | 07, 07, 0x01, 0x00 |
| (3,11) | 红 CHAPTER4_LAUS | 骑士 Lv.3 | IRONLANCE | 07, 01, 0x01, 0x00 |
| (6,11) | 红 CHAPTER4_LAUS | 骑士 Lv.3 | IRONLANCE | 07, 03, 0x01, 0x00 |
| (1,12) | 红 CHAPTER4_LAUS | 弓手 Lv.5 | IRONBOW | 07, 07, 0x01, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 移动 NARCIAN,3,8 / 退场 NARCIAN / [红17 骑士×11、弓手×3、游牧民×2、龙骑将×1](../../../gameinfo/chapterinfo/chapterunits.c#L399) / 移动 NARCIAN,13,-1 / 移动 UNKNOWN_4D,3,8 / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L372) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L21) | — |
| T2 绿 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L75) | — |
| T3 绿 | [绿1 CLARINE (5,5)](../../../gameinfo/chapterinfo/chapterunits.c#L440) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L92) | — |
| T4 红 | [红2 海盗×2 (29,15) (23,16)](../../../gameinfo/chapterinfo/chapterunits.c#L422) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L61) | — |
| 困难 T4 红 | [红2 海盗×2 (29,15) (23,16)](../../../gameinfo/chapterinfo/chapterunits.c#L422) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L502) | — |
| T5 红 | 含分支 · [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L131) | — |
| T6 红 | [红2 海盗×2 (29,15) (23,16)](../../../gameinfo/chapterinfo/chapterunits.c#L422) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L502) | — |
| T6 红 | 含分支 · [红4 战士×2、弓手×1、剑士×1 (5,7) (7,7) (6,7) (6,8)](../../../gameinfo/chapterinfo/chapterunits.c#L447) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L113) | — |
| 困难 T6 红 | [红2 海盗×2 (29,15) (23,16)](../../../gameinfo/chapterinfo/chapterunits.c#L422) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L502) | — |
| T8 红 | [红2 海盗×2 (29,15) (23,16)](../../../gameinfo/chapterinfo/chapterunits.c#L422) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L502) | — |
| 困难 T8–10 红 | [红2 海盗×2 (29,15) (23,16)](../../../gameinfo/chapterinfo/chapterunits.c#L422) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L502) | — |
| 困难 T11 红 | [红4 骑士×4 (28,5) (28,6) (28,7) (28,8)](../../../gameinfo/chapterinfo/chapterunits.c#L430) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L511) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_CHAPTER4_CLARINE | 调用 RefreshClarine · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L180) | FLAG_CHAPTER4_REFRESHCLARINE |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| CLARINE → ROY | 转阵营 CLARINE,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L164) | FLAG_CHAPTER4_CLARINE |
| CLARINE → RUTGER | 转阵营 RUTGER,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L187) | FLAG_CHAPTER4_RUTGER |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (13,15) 道具店 | `ShopItems_Chapter4_Vendor` | — |
| (11,14) 武器店 | `ShopItems_Chapter4_Armory` | — |
| (27,2) 访问 | 获得 DOORKEY · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L198) | FLAG_CHAPTER4_VILLAGEC |
| (27,1) 破坏 | — | FLAG_CHAPTER4_VILLAGEC |
| (11,4) 访问 | 获得 STEELBLADE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L215) | FLAG_CHAPTER4_VILLAGEB |
| (11,3) 破坏 | — | FLAG_CHAPTER4_VILLAGEB |
| (8,15) 访问 | 获得 SERAPHROBE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L232) | FLAG_CHAPTER4_VILLAGEA |
| (8,14) 破坏 | — | FLAG_CHAPTER4_VILLAGEA |
| (24,1) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L249) | — |
| (13,3) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L264) | — |
| (9,5) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L279) | — |
| (3,8) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Chapter4](../../../gameinfo/chapterinfo/events/ch4.c#L59) · [UnitInfo_Chapter4_Blue](../../../gameinfo/chapterinfo/chapterunits.c#L372) · [UnitInfo_Chapter4_Red](../../../gameinfo/chapterinfo/chapterunits.c#L399) · [EventScr_Chapter4_Victory](../../../gameinfo/chapterinfo/event_scripts/chapter4.c#L294)

底图 `MapTsa_Ch4`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch4`。

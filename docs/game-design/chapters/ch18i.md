# 第 18I 章 · 穿越飞兵走廊

[章节总览](README.md) · [原始底图](images/ch18i-map.png) · `CHAPTER_18_I` · 23×32

**目标**　制压 (19,3)

**去向**　19I

## 推进与取舍

从西南一路向北。天马和龙骑可跨越地面绕行区，佣兵牵住前卫，队列过长时中段容易脱节。

T7 后分批到来的部队持续到后半程。按飞兵能切到的后排位置布弓手，不能只看正面的地面入口。

## 地形与部署

![地形白模及部署](images/ch18i-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　FOREST × 346、PLAINS × 146、RIVER × 117、CLIFF × 42、LAKE × 39、TILE_2E × 24、TILE_2C × 8、BRIDGE × 4、HOUSE × 4、VILLAGE × 3、BALLISTA × 2、GATE_0B × 1。

**红方 32 人**　天马骑士×8、佣兵×7、龙骑士×4、神官×4、萨满×4、隼骑士×2、弓手×2、主教×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 9 | 天马骑士×4、佣兵×2、隼骑士×1、神官×1、弓手×1 |
| 东北 | 14 | 天马骑士×4、佣兵×3、神官×3、萨满×2、主教×1、隼骑士×1 |
| 西南 | 2 | 佣兵×2 |
| 东南 | 7 | 龙骑士×4、萨满×2、弓手×1 |

**蓝方模板**　15 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (19,3) | 红 UNKNOWN_5F | 主教 Lv.10 | PURGE, DIVINE | 03, 03, 0x10, 0x20 |
| (8,4) | 红 UNKNOWN_95 | 隼骑士 Lv.6 | SILVERLANCE | 00, 06 |
| (7,5) | 红 UNKNOWN_95 | 天马骑士 Lv.17 | AXEREAVER | 00, 06 |
| (8,5) | 红 UNKNOWN_95 | 天马骑士 Lv.17 | KILLERLANCE | 00, 06 |
| (9,5) | 红 UNKNOWN_95 | 天马骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 06 |
| (10,5) | 红 UNKNOWN_95 | 天马骑士 Lv.17 | STEELLANCE | 00, 06 |
| (15,6) | 红 UNKNOWN_97 | 神官 Lv.15 | PHYSICSTAFF | 0E, 03, 0x10, 0x20 |
| (16,6) | 红 UNKNOWN_97 | 神官 Lv.15 | MENDSTAFF, BERSERKSTAFF | 00, 00, 0x10, 0x00 |
| (18,6) | 红 UNKNOWN_97 | 萨满 Lv.18 | NOSFERATU | 00, 03, 0x01, 0x00 |
| (20,6) | 红 UNKNOWN_97 | 萨满 Lv.18 | FLUX | 00, 03, 0x01, 0x00 |
| (14,10) | 红 UNKNOWN_97 | 佣兵 Lv.17 | LIGHTBRAND | 00, 06, 0x02, 0x00 |
| (13,11) | 红 UNKNOWN_97 | 佣兵 Lv.17 | STEELSWORD | 00, 06, 0x02, 0x00 |
| (21,11) | 红 UNKNOWN_95 | 天马骑士 Lv.17 | AXEREAVER | 00, 03 |
| (14,12) | 红 UNKNOWN_97 | 佣兵 Lv.17 | STEELSWORD | 00, 06, 0x02, 0x00 |
| (21,12) | 红 UNKNOWN_95 | 天马骑士 Lv.17 | AXEREAVER | 00, 03 |
| (6,13) | 红 UNKNOWN_97 | 神官 Lv.15 | PHYSICSTAFF | 0E, 03, 0x10, 0x20 |
| (21,13) | 红 UNKNOWN_95 | 天马骑士 Lv.17 | KILLERLANCE | 00, 03 |
| (22,13) | 红 UNKNOWN_95 | 隼骑士 Lv.6 | SILVERLANCE | 00, 03 |
| (5,14) | 红 UNKNOWN_97 | 弓手 Lv.18 | IRONBOW | 00, 03, 0x01, 0x00 |
| (21,14) | 红 UNKNOWN_95 | 天马骑士 Lv.16 | STEELLANCE, JAVELIN | 00, 03 |
| (4,15) | 红 UNKNOWN_97 | 佣兵 Lv.17 | ARMORSLAYER | 00, 00, 0x31, 0x00 |
| (6,15) | 红 UNKNOWN_97 | 佣兵 Lv.16 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (18,15) | 红 UNKNOWN_97 | 神官 Lv.15 | MENDSTAFF, SILENCESTAFF | 00, 00, 0x10, 0x00 |
| (18,16) | 红 UNKNOWN_97 | 萨满 Lv.18 | FLUX | 00, 06, 0x01, 0x00 |
| (17,17) | 红 UNKNOWN_97 | 弓手 Lv.18 | IRONBOW | 00, 03, 0x01, 0x00 |
| (7,18) | 红 UNKNOWN_97 | 佣兵 Lv.16 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (18,18) | 红 UNKNOWN_97 | 萨满 Lv.18 | FLUX | 00, 06, 0x01, 0x00 |
| (4,21) | 红 UNKNOWN_97 | 佣兵 Lv.16 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (20,27) | 红 UNKNOWN_96 | 龙骑士 Lv.17 | HORSESLAYER | 00, 03, 0x3A, 0x00 |
| (20,28) | 红 UNKNOWN_96 | 龙骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| (20,29) | 红 UNKNOWN_96 | 龙骑士 Lv.16 | STEELLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| (20,30) | 红 UNKNOWN_96 | 龙骑士 Lv.17 | STEELLANCE | 00, 00, 0x0A, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L3944) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L22) | — |
| T5–9 红 | [红2 山贼×2 (15,0) (22,15)](../../../gameinfo/chapterinfo/chapterunits.c#L4019) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4065) | — |
| T7 红 | 含分支 · 地形变化 6 / 地形变化 7 / 地形变化 8 / 地形变化 9 / 地形变化 10 / 地形变化 11 / 地形变化 12 / 地形变化 13 / 地形变化 14 / 地形变化 15 / 地形变化 16 / 地形变化 17 / 地形变化 18 / 地形变化 19 · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L51) | — |
| T10 红 | [红2 天马骑士×2 (10,0) (12,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4003) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4047) | — |
| T11 红 | [红2 天马骑士×2 (22,9) (22,11)](../../../gameinfo/chapterinfo/chapterunits.c#L4011) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4056) | — |
| 困难 T11 红 | [红2 天马骑士×2 (10,0) (12,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4003) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4047) | — |
| T12 红 | [红2 天马骑士×2 (10,0) (12,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4003) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4047) | — |
| 困难 T12 红 | [红2 天马骑士×2 (22,9) (22,11)](../../../gameinfo/chapterinfo/chapterunits.c#L4011) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4056) | — |
| T13 红 | [红2 天马骑士×2 (22,9) (22,11)](../../../gameinfo/chapterinfo/chapterunits.c#L4011) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4056) | — |
| 困难 T13 红 | [红2 天马骑士×2 (10,0) (12,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4003) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4047) | — |
| T14 红 | [红2 天马骑士×2 (10,0) (12,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4003) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4047) | — |
| 困难 T14 红 | [红2 天马骑士×2 (22,9) (22,11)](../../../gameinfo/chapterinfo/chapterunits.c#L4011) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4056) | — |
| T15 红 | [红2 天马骑士×2 (22,9) (22,11)](../../../gameinfo/chapterinfo/chapterunits.c#L4011) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4056) | — |
| 困难 T15 红 | [红2 天马骑士×2 (10,0) (12,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4003) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4047) | — |
| T16 红 | [红2 天马骑士×2 (10,0) (12,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4003) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4047) | — |
| 困难 T16 红 | [红2 天马骑士×2 (22,9) (22,11)](../../../gameinfo/chapterinfo/chapterunits.c#L4011) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4056) | — |
| T17 红 | [红2 天马骑士×2 (22,9) (22,11)](../../../gameinfo/chapterinfo/chapterunits.c#L4011) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4056) | — |
| 困难 T17–20 红 | [红2 天马骑士×2 (10,0) (12,0)](../../../gameinfo/chapterinfo/chapterunits.c#L4003) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4047) | — |
| 困难 T18–20 红 | [红2 天马骑士×2 (22,9) (22,11)](../../../gameinfo/chapterinfo/chapterunits.c#L4011) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L4056) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (2,4) 访问 | 获得 GODDESSICON · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L119) | — |
| (2,3) 破坏 | — | — |
| (20,9) 访问 | 获得 GUIDINGRING · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L137) | — |
| (20,8) 破坏 | — | — |
| (18,24) 访问 | 获得 SECRETBOOK · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L155) | — |
| (18,23) 破坏 | — | — |
| (3,22) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L173) | — |
| (8,23) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L189) | — |
| (4,20) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L205) | — |
| (7,17) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L221) | — |
| (19,3) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch18c](../../../gameinfo/chapterinfo/events/ch18a.c#L68) · [UnitInfo_Unk_0867F64C](../../../gameinfo/chapterinfo/chapterunits.c#L3944) · [UnitInfo_Unk_0867F74C](../../../gameinfo/chapterinfo/chapterunits.c#L3965) · [EventScr_Unk_086712DC](../../../gameinfo/chapterinfo/event_scripts/chapter18a.c#L237)

底图 `MapTsa_Ch18c`，地形 `MapAsset09_TsaConf`，变化表 `MapChange_Ch18c`。

# 第 17I 章 · 冰雪线的长距离对冲

[章节总览](README.md) · [原始底图](images/ch17i-map.png) · `CHAPTER_17_I` · 32×24

**目标**　制压 (29,3)

**去向**　18I

## 推进与取舍

从西南向东北横穿。骑士和圣骑士能沿开阔面迅速合击，法师迫使重甲避免独自堵口。

T6 至 T12 连续检查增援。前锋向东时，后卫要能守住补给队折返的路，尤其注意困难追加组与常规组重合。

## 地形与部署

![地形白模及部署](images/ch17i-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 321、SEA × 262、CLIFF × 79、FOREST × 48、PEAK × 20、TILE_2C × 8、TILE_2E × 8、RIVER × 6、FORT × 5、HOUSE × 2、BALLISTA × 2、MOUNTAIN × 2、GATE_0B × 1、ARMORY × 1、VILLAGE × 1、ARENA_08 × 1、BRIDGE × 1。

**红方 28 人**　骑士×12、圣骑士×4、魔法师×4、弓手×3、重甲兵×2、主教×2、战士×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 1 | 魔法师×1 |
| 东北 | 11 | 骑士×4、圣骑士×2、重甲兵×2、魔法师×2、主教×1 |
| 西南 | 3 | 骑士×2、圣骑士×1 |
| 东南 | 13 | 骑士×6、弓手×3、魔法师×1、圣骑士×1、主教×1、战士×1 |

**蓝方模板**　14 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (25,3) | 红 UNKNOWN_91 | 魔法师 Lv.17 | ELFIRE | 00, 00, 0x09, 0x00 |
| (29,3) | 红 UNKNOWN_5E | 圣骑士 Lv.10 | SILVERAXE, JAVELIN | 03, 03, 0x00, 0x20 |
| (20,4) | 红 UNKNOWN_91 | 骑士 Lv.15 | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| (22,4) | 红 UNKNOWN_91 | 骑士 Lv.15 | STEELLANCE, VULNERARY | 00, 06, 0x01, 0x00 |
| (28,4) | 红 UNKNOWN_91 | 重甲兵 Lv.16 | HORSESLAYER | 00, 03, 0x39, 0x00 |
| (30,4) | 红 UNKNOWN_91 | 重甲兵 Lv.16 | AXEREAVER | 00, 03, 0x01, 0x00 |
| (21,5) | 红 UNKNOWN_91 | 圣骑士 Lv.5 | SILVERLANCE, ELIXIR | 00, 06, 0x01, 0x00 |
| (29,5) | 红 UNKNOWN_91 | 主教 Lv.5 | PHYSICSTAFF, DIVINE, SLEEPSTAFF | 0E, 03, 0x11, 0x20 |
| (20,6) | 红 UNKNOWN_91 | 骑士 Lv.16 | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| (22,6) | 红 UNKNOWN_91 | 骑士 Lv.15 | AXEREAVER | 00, 06, 0x01, 0x00 |
| (28,9) | 红 UNKNOWN_91 | 魔法师 Lv.17 | FIMBULVETR | 00, 00, 0x09, 0x00 |
| (6,10) | 红 UNKNOWN_91 | 魔法师 Lv.15 | THUNDER | 03, 03, 0x01, 0x00 |
| (6,12) | 红 UNKNOWN_91 | 圣骑士 Lv.5 | SILVERLANCE, ELIXIR | 00, 00, 0x09, 0x00 |
| (27,12) | 红 UNKNOWN_91 | 弓手 Lv.17 | STEELBOW, VULNERARY | 00, 00, 0x29, 0x00 |
| (29,12) | 红 UNKNOWN_91 | 主教 Lv.6 | PHYSICSTAFF, PURGE | 00, 00, 0x11, 0x00 |
| (5,13) | 红 UNKNOWN_91 | 骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| (7,13) | 红 UNKNOWN_91 | 骑士 Lv.15 | KILLERLANCE | 00, 00, 0x09, 0x00 |
| (17,14) | 红 UNKNOWN_91 | 弓手 Lv.17 | STEELBOW, VULNERARY | 00, 03, 0x29, 0x00 |
| (18,14) | 红 UNKNOWN_91 | 战士 Lv.17 | STEELAXE | 00, 00, 0x29, 0x00 |
| (27,15) | 红 UNKNOWN_91 | 骑士 Lv.17 | KILLERLANCE | 00, 03, 0x01, 0x00 |
| (29,15) | 红 UNKNOWN_91 | 骑士 Lv.16 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (28,16) | 红 UNKNOWN_91 | 圣骑士 Lv.5 | SILVERLANCE, ELIXIR | 00, 03, 0x01, 0x00 |
| (21,17) | 红 UNKNOWN_91 | 弓手 Lv.17 | STEELBOW, VULNERARY | 00, 03, 0x29, 0x00 |
| (27,17) | 红 UNKNOWN_91 | 骑士 Lv.17 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (29,17) | 红 UNKNOWN_91 | 骑士 Lv.16 | STEELLANCE, VULNERARY | 00, 03, 0x01, 0x00 |
| (28,20) | 红 UNKNOWN_91 | 魔法师 Lv.16 | THUNDER | 00, 00, 0x09, 0x00 |
| (20,22) | 红 UNKNOWN_91 | 骑士 Lv.15 | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| (23,23) | 红 UNKNOWN_91 | 骑士 Lv.15 | STEELLANCE, VULNERARY | 00, 00, 0x09, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_107 / 退场 UNKNOWN_5E / [红1 将军×1 (29,3)](../../../gameinfo/chapterinfo/chapterunits.c#L3791) / 移动 UNKNOWN_61,32,5 / 退场 UNKNOWN_61 / [红2 龙骑将×1、将军×1 (28,7) (29,7)](../../../gameinfo/chapterinfo/chapterunits.c#L3805) / 移动 MURDOCK,28,12 / 移动 GALLE,28,11 / 退场 MURDOCK / 退场 GALLE / [红1 圣骑士×1 (29,3)](../../../gameinfo/chapterinfo/chapterunits.c#L3813) / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L3689) / [绿1 YODER (3,20)](../../../gameinfo/chapterinfo/chapterunits.c#L3798) / 移动 YODER,-1,19 / 退场 YODER · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter17a.c#L22) | — |
| T1 红 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter17a.c#L75) | — |
| T2 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter17a.c#L82) | — |
| T6 蓝 | 含分支 · 改格 11,8 / 检查 IsUnknown5ENonBlue · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter17a.c#L89) | — |
| T8–11 红 | [红2 骑士×2 (28,6) (24,3)](../../../gameinfo/chapterinfo/chapterunits.c#L3743) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L3840) | — |
| T8–11 红 | [红1 弓手×1 (29,7)](../../../gameinfo/chapterinfo/chapterunits.c#L3759) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L3858) | — |
| 困难 T8–9 红 | [红2 天马骑士×2 (31,23) (30,23)](../../../gameinfo/chapterinfo/chapterunits.c#L3751) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L3849) | — |
| T10–15 红 | [红2 天马骑士×2 (31,23) (30,23)](../../../gameinfo/chapterinfo/chapterunits.c#L3751) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L3849) | — |
| 困难 T12–15 红 | [红2 骑士×2 (28,6) (24,3)](../../../gameinfo/chapterinfo/chapterunits.c#L3743) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L3840) | — |
| 困难 T12–15 红 | [红1 弓手×1 (29,7)](../../../gameinfo/chapterinfo/chapterunits.c#L3759) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L3858) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (2,12) 访问 | 获得 TINASSTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter17a.c#L112) | — |
| (2,11) 破坏 | — | — |
| (6,8) 武器店 | `ShopItems_Unk_0866A93A` | — |
| (8,13) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter17a.c#L130) | — |
| (8,14) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter17a.c#L146) | — |
| (29,3) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch17c](../../../gameinfo/chapterinfo/events/ch17a.c#L54) · [UnitInfo_Unk_0867F0E4](../../../gameinfo/chapterinfo/chapterunits.c#L3689) · [UnitInfo_Unk_0867F1D4](../../../gameinfo/chapterinfo/chapterunits.c#L3709) · [EventScr_Unk_08670E74](../../../gameinfo/chapterinfo/event_scripts/chapter17a.c#L162)

底图 `MapTsa_Ch17c`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch17c`。

# 第 17S 章 · 雾中反向横穿

[章节总览](README.md) · [原始底图](images/ch17s-map.png) · `CHAPTER_17_S` · 32×21 · 初始视距 3

**目标**　制压 (29,18)

**去向**　18S

## 推进与取舍

从西北向东南走，视距仅三格。龙骑越过视野边界，法师和骑兵占据陆路，沿边缘快进很容易暴露治疗者。

T2、3 已有事件，T6 后仍有多轮检查。侦察者与能反击飞兵的单位要一起抵达下一处明亮区域。

## 地形与部署

![地形白模及部署](images/ch17s-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 351、PEAK × 147、FOREST × 49、RIVER × 36、MOUNTAIN × 28、CLIFF × 21、TILE_2E × 16、TILE_2C × 8、FORT × 5、VILLAGE × 2、BALLISTA × 2、BRIDGE × 2、HOUSE × 2、ARENA_08 × 1、GATE_0B × 1、ARMORY × 1。

**红方 28 人**　龙骑士×7、魔法师×5、骑士×4、游牧民×4、贤者×2、弓手×2、游牧骑兵×2、圣骑士×1、盗贼×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 3 | 魔法师×3 |
| 东北 | 9 | 龙骑士×4、魔法师×2、贤者×2、弓手×1 |
| 西南 | 4 | 骑士×4 |
| 东南 | 12 | 游牧民×4、龙骑士×3、游牧骑兵×2、圣骑士×1、弓手×1、盗贼×1 |

**蓝方模板**　14 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (20,1) | 红 UNKNOWN_A6 | 贤者 Lv.6 | BOLTING, PHYSICSTAFF | 0E, 03, 0x00, 0x20 |
| (16,2) | 红 UNKNOWN_A6 | 魔法师 Lv.15 | ELFIRE | 00, 00, 0x08, 0x00 |
| (14,3) | 红 UNKNOWN_A6 | 魔法师 Lv.14 | THUNDER | 00, 00, 0x08, 0x00 |
| (25,3) | 红 UNKNOWN_A8 | 龙骑士 Lv.16 | AXEREAVER | 00, 09, 0x01, 0x00 |
| (27,3) | 红 UNKNOWN_A8 | 龙骑士 Lv.16 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (17,4) | 红 UNKNOWN_A6 | 贤者 Lv.4 | ELFIRE, MENDSTAFF | 00, 00, 0x08, 0x00 |
| (12,5) | 红 UNKNOWN_A6 | 魔法师 Lv.15 | FIRE | 00, 00, 0x09, 0x00 |
| (21,5) | 红 UNKNOWN_A6 | 弓手 Lv.17 | STEELBOW | 00, 00, 0x29, 0x00 |
| (15,6) | 红 UNKNOWN_A6 | 魔法师 Lv.16 | FIRE | 00, 00, 0x08, 0x00 |
| (18,6) | 红 UNKNOWN_A6 | 魔法师 Lv.17 | ELFIRE | 00, 00, 0x08, 0x00 |
| (19,10) | 红 UNKNOWN_A8 | 龙骑士 Lv.13 | AXEREAVER | 00, 03, 0x01, 0x00 |
| (21,10) | 红 UNKNOWN_A8 | 龙骑士 Lv.13 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (20,12) | 红 UNKNOWN_A8 | 龙骑士 Lv.13 | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| (11,14) | 红 UNKNOWN_A6 | 骑士 Lv.17 | IRONLANCE | 03, 03, 0x09, 0x00 |
| (13,14) | 红 UNKNOWN_A6 | 骑士 Lv.17 | JAVELIN | 00, 09, 0x01, 0x00 |
| (16,14) | 红 UNKNOWN_A7 | 游牧民 Lv.15 | SHORTBOW | 00, 00, 0x29, 0x00 |
| (18,14) | 红 UNKNOWN_A7 | 游牧民 Lv.14 | SHORTBOW | 00, 00, 0x29, 0x00 |
| (19,15) | 红 UNKNOWN_A7 | 游牧骑兵 Lv.4 | SHORTBOW, STEELSWORD | 00, 03, 0x01, 0x00 |
| (21,15) | 红 UNKNOWN_A7 | 游牧骑兵 Lv.5 | SHORTBOW, STEELSWORD | 00, 09, 0x01, 0x00 |
| (27,15) | 红 UNKNOWN_A8 | 龙骑士 Lv.16 | AXEREAVER | 00, 06, 0x01, 0x00 |
| (13,16) | 红 UNKNOWN_A6 | 骑士 Lv.16 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (16,16) | 红 UNKNOWN_A7 | 游牧民 Lv.16 | SHORTBOW | 00, 09, 0x29, 0x00 |
| (18,16) | 红 UNKNOWN_A7 | 游牧民 Lv.16 | SHORTBOW | 00, 03, 0x29, 0x00 |
| (11,17) | 红 UNKNOWN_A6 | 骑士 Lv.17 | IRONLANCE | 00, 00, 0x09, 0x00 |
| (19,17) | 红 UNKNOWN_A7 | 盗贼 Lv.17 | IRONSWORD, LOCKPICK | 06, 05, 0x01, 0x00 |
| (21,18) | 红 UNKNOWN_A6 | 弓手 Lv.17 | STEELBOW | 03, 03, 0x29, 0x00 |
| (29,18) | 红 UNKNOWN_5E | 圣骑士 Lv.10 | SILVERLANCE, JAVELIN | 03, 03, 0x00, 0x20 |
| (27,19) | 红 UNKNOWN_A8 | 龙骑士 Lv.16 | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L6234) / [绿1 YODER (2,1)](../../../gameinfo/chapterinfo/chapterunits.c#L6325) / 移动 YODER,-1,0 / 退场 YODER / [红1 盗贼×1 (14,5)](../../../gameinfo/chapterinfo/chapterunits.c#L6288) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter17_s.c#L22) | — |
| T2 蓝 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter17_s.c#L60) | — |
| T3 红 | [红1 盗贼×1 (17,3)](../../../gameinfo/chapterinfo/chapterunits.c#L6295) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6361) | — |
| T6 红 | [红1 盗贼×1 (17,3)](../../../gameinfo/chapterinfo/chapterunits.c#L6295) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6361) | — |
| T6–8 红 | [红2 骑士×2 (5,1) (29,11)](../../../gameinfo/chapterinfo/chapterunits.c#L6302) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6370) | — |
| T9 红 | [红1 盗贼×1 (17,3)](../../../gameinfo/chapterinfo/chapterunits.c#L6295) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6361) | — |
| 困难 T11–15 红 | [红2 游牧民×2 (16,2) (17,3)](../../../gameinfo/chapterinfo/chapterunits.c#L6310) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6379) | — |
| T12–15 红 | [红2 游牧民×2 (16,2) (17,3)](../../../gameinfo/chapterinfo/chapterunits.c#L6310) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6379) | — |
| 困难 T16–20 红 | [红2 骑士×2 (5,1) (29,11)](../../../gameinfo/chapterinfo/chapterunits.c#L6302) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L6370) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (2,17) 访问 | 获得 TINASSTAFF · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter17_s.c#L67) | — |
| (2,16) 破坏 | — | — |
| (30,2) 访问 | 获得 ECLIPSE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter17_s.c#L85) | — |
| (30,1) 破坏 | — | — |
| (3,19) 武器店 | `ShopItems_Unk_0866AA76` | — |
| (1,18) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter17_s.c#L103) | — |
| (6,15) 访问 | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter17_s.c#L119) | — |
| (29,18) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch17d](../../../gameinfo/chapterinfo/events/ch17b.c#L55) · [UnitInfo_Unk_08682C70](../../../gameinfo/chapterinfo/chapterunits.c#L6234) · [UnitInfo_Unk_08682D60](../../../gameinfo/chapterinfo/chapterunits.c#L6254) · [EventScr_Unk_08673ECC](../../../gameinfo/chapterinfo/event_scripts/chapter17_s.c#L135)

底图 `MapTsa_Ch17d`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch17d`。

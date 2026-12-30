# 第 20S 章 · 暗室内寻人

[章节总览](README.md) · [原始底图](images/ch20s-map.png) · `CHAPTER_20_S` · 32×26 · 初始视距 9

**目标**　制压 (15,2)

**去向**　25 回合内且苏、辛、日安均为蓝军 → 20XS，否则 21

## 推进与取舍

南端起步向北。视野受限，贤者的远程压力与剑圣的近战压力交替。先清安全房间，再派苏或辛接近日安。

T10、12 附近要同时处理开锁与接应。外传要求三人状态，给日安留一条不用穿过己方堵门阵形的路线。

## 地形与部署

![地形白模及部署](images/ch20s-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　WALL × 351、PLAINS × 260、FLOOR_17 × 201、CHEST × 6、DOOR × 5、PILLAR × 4、KILLERBALLISTA × 2、THRONE × 1、WALL_BREAKABLE × 1、STAIRS × 1。

**红方 33 人**　贤者×6、剑士×5、剑圣×4、勇士×4、战士×4、狙击手×4、重甲兵×3、魔法师×2、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 12 | 贤者×3、重甲兵×2、狙击手×2、将军×1、魔法师×1、剑圣×1、剑士×1、勇士×1 |
| 东北 | 6 | 狙击手×2、重甲兵×1、贤者×1、剑圣×1、剑士×1 |
| 西南 | 8 | 勇士×2、战士×2、贤者×1、魔法师×1、剑圣×1、剑士×1 |
| 东南 | 7 | 剑士×2、战士×2、贤者×1、剑圣×1、勇士×1 |

**蓝方模板**　13 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (7,0) | 红 UNKNOWN_AD | 狙击手 Lv.8 | LONGBOW | 00, 00, 0x29, 0x00 |
| (23,0) | 红 UNKNOWN_AD | 狙击手 Lv.8 | LONGBOW | 00, 00, 0x29, 0x00 |
| (15,2) | 红 UNKNOWN_61 | 将军 Lv.10 | SPEAR, REDGEM | 03, 03, 0x00, 0x20 |
| (7,5) | 红 UNKNOWN_AE | 剑圣 Lv.8 | SILVERSWORD | 00, 06, 0x09, 0x00 |
| (12,5) | 红 UNKNOWN_AD | 重甲兵 Lv.20 | STEELLANCE, JAVELIN | 00, 06, 0x09, 0x00 |
| (15,5) | 红 UNKNOWN_AD | 重甲兵 Lv.20 | AXEREAVER | 00, 06, 0x01, 0x00 |
| (18,5) | 红 UNKNOWN_AD | 重甲兵 Lv.20 | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| (21,5) | 红 UNKNOWN_AE | 剑圣 Lv.8 | WODAO | 00, 03, 0x01, 0x00 |
| (5,7) | 红 UNKNOWN_AE | 剑士 Lv.17 | LANCEREAVER | 00, 06, 0x09, 0x00 |
| (15,7) | 红 UNKNOWN_AD | 贤者 Lv.4 | AIRCALIBUR | 0E, 03, 0x29, 0x00 |
| (25,7) | 红 UNKNOWN_AE | 剑士 Lv.17 | KILLINGEDGE | 00, 06, 0x09, 0x00 |
| (6,9) | 红 UNKNOWN_AD | 魔法师 Lv.18 | ELFIRE | 00, 06, 0x09, 0x00 |
| (15,9) | 红 UNKNOWN_AD | 贤者 Lv.2 | ELFIRE | 00, 03, 0x09, 0x00 |
| (8,10) | 红 UNKNOWN_AD | 贤者 Lv.8 | BOLTING | 00, 00, 0x01, 0x00 |
| (21,10) | 红 UNKNOWN_AD | 贤者 Lv.8 | BOLTING | 00, 00, 0x09, 0x00 |
| (5,11) | 红 UNKNOWN_AD | 勇士 Lv.8 | KILLERAXE | 00, 03, 0x01, 0x00 |
| (0,12) | 红 UNKNOWN_AD | 狙击手 Lv.8 | STEELBOW, ORIONSBOLT | 00, 00, 0x29, 0x00 |
| (29,12) | 红 UNKNOWN_AD | 狙击手 Lv.8 | STEELBOW | 00, 00, 0x29, 0x00 |
| (6,13) | 红 UNKNOWN_AD | 魔法师 Lv.18 | AIRCALIBUR | 00, 06, 0x09, 0x00 |
| (4,14) | 红 UNKNOWN_AE | 剑圣 Lv.8 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (26,14) | 红 UNKNOWN_AD | 勇士 Lv.8 | SILVERAXE | 00, 09, 0x01, 0x00 |
| (6,15) | 红 UNKNOWN_AE | 剑士 Lv.16 | STEELSWORD | 00, 03, 0x09, 0x00 |
| (20,15) | 红 UNKNOWN_AE | 剑士 Lv.17 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (22,15) | 红 UNKNOWN_AE | 剑圣 Lv.8 | STEELSWORD | 00, 03, 0x01, 0x00 |
| (25,15) | 红 UNKNOWN_AE | 剑士 Lv.16 | STEELSWORD | 00, 00, 0x09, 0x00 |
| (11,16) | 红 UNKNOWN_AD | 战士 Lv.18 | SWORDREAVER | 00, 00, 0x09, 0x00 |
| (14,16) | 红 UNKNOWN_AD | 勇士 Lv.3 | STEELAXE | 00, 00, 0x01, 0x00 |
| (15,16) | 红 UNKNOWN_AD | 勇士 Lv.3 | SWORDREAVER | 00, 00, 0x01, 0x00 |
| (18,16) | 红 UNKNOWN_AD | 战士 Lv.18 | HALBERD | 00, 00, 0x09, 0x00 |
| (13,18) | 红 UNKNOWN_AD | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (16,18) | 红 UNKNOWN_AD | 战士 Lv.18 | STEELAXE | 00, 00, 0x09, 0x00 |
| (4,19) | 红 UNKNOWN_AD | 贤者 Lv.7 | AIRCALIBUR, PHYSICSTAFF, REDGEM | 0E, 03, 0x29, 0x00 |
| (26,19) | 红 UNKNOWN_AD | 贤者 Lv.5 | ELFIRE, PHYSICSTAFF, BERSERKSTAFF | 00, 00, 0x09, 0x00 |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 置位 FLAG_CHAPTER20S_10 / 置位 FLAG_CHAPTER20S_8 / 置位 FLAG_CHAPTER20S_9 / [部署出击队](../../../gameinfo/chapterinfo/chapterunits.c#L7001) / [蓝1 NIIME (13,24)](../../../gameinfo/chapterinfo/chapterunits.c#L7020) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L22) | — |
| T2 绿 | [绿1 DAYAN_ALT (14,22)](../../../gameinfo/chapterinfo/chapterunits.c#L7035) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L55) | — |
| T10 红 | 含分支 · [红1 盗贼×1 (15,9)](../../../gameinfo/chapterinfo/chapterunits.c#L7081) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L83) | — |
| T12 红 | [红1 盗贼×1 (15,8)](../../../gameinfo/chapterinfo/chapterunits.c#L7088) · [脚本](../../../gameinfo/chapterinfo/chapterunits.c#L7161) | — |
| T26 蓝 | [红4 游牧骑兵×2、德鲁伊×2 (14,23) (15,23) (15,24) (14,24)](../../../gameinfo/chapterinfo/chapterunits.c#L7095) · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L72) | — |

## 区域与状态

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | [失败](../../../gameinfo/chapterinfo/event_scripts/common.c#L90) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → DAYAN | 转阵营 DAYAN,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L102) | FLAG_CHAPTER20S_5 |
| SUE → DAYAN | 转阵营 DAYAN,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L116) | FLAG_CHAPTER20S_5 |
| SIN → DAYAN | 转阵营 DAYAN,BLUE · [脚本](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L129) | FLAG_CHAPTER20S_5 |
| ROY → CATH | 含分支 · AI CATH,AI_A_06,AI_B_0C,0 / 置位 FLAG_103 / 置位 FLAG_104 / 转阵营 CATH,BLUE / 置位 FLAG_105 · [脚本](../../../gameinfo/chapterinfo/event_scripts/common.c#L55) | FLAG_CHAPTER20S_10 |
| SUE → DAYAN | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L142) | FLAG_CHAPTER20S_8 |
| DAYAN → SUE | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L142) | FLAG_CHAPTER20S_8 |
| SIN → DAYAN | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L153) | FLAG_CHAPTER20S_9 |
| DAYAN → SIN | [查看事件](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L153) | FLAG_CHAPTER20S_9 |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (24,5) 宝箱 | SLEEPSTAFF | — |
| (24,8) 宝箱 | AXEREAVER | — |
| (26,6) 宝箱 | GUIDINGRING | — |
| (26,9) 宝箱 | BLUEGEM | — |
| (22,6) 宝箱 | NOSFERATU | — |
| (26,4) 宝箱 | DRACOSHIELD | — |
| (10,4) 门 | — | — |
| (20,5) 门 | — | — |
| (25,11) 门 | — | — |
| (23,15) 门 | — | — |
| (19,15) 门 | — | — |
| (15,2) 制压 | — | FLAG_3 |

## 源码定位

[ChapterEventInfo_Ch20d](../../../gameinfo/chapterinfo/events/ch20b.c#L63) · [UnitInfo_Unk_08683DA4](../../../gameinfo/chapterinfo/chapterunits.c#L7001) · [UnitInfo_Unk_08683EF4](../../../gameinfo/chapterinfo/chapterunits.c#L7042) · [EventScr_Unk_08674A10](../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c#L164)

底图 `MapTsa_Ch20d`，地形 `MapAsset14_TsaConf`，变化表 `MapChange_Ch20d`。

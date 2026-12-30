# 测试章 · 自由移动交互测试

[章节总览](README.md) · [原始底图](images/test-map.png) · `CHAPTER_TEST` · 18×21

**目标**　自由移动功能测试

**去向**　独立测试

## 推进与取舍

从 (7,6) 附近逐点验证。先看对话与访问，再测门、吊桥、商店和宝箱，最后测地面物品与跳图。

这是测试夹具。检查重复交互是否受标志约束，以及切图后事件是否仍正确绑定，勿把密集交互视作主线设计。

## 地形与部署

![地形白模及部署](images/test-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](README.md#读图)

**底图地形**　PLAINS × 196、FOREST × 76、PEAK × 23、CLIFF × 23、MOUNTAIN × 17、TILE_2E × 16、SEA × 12、TILE_2C × 8、HOUSE × 3、VILLAGE × 2、GATE_0B × 1、CHEST × 1。

**红方 5 人**　战士×1、弓手×1、萨满×1、佣兵×1、山贼×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 2 | 战士×1、萨满×1 |
| 东北 | 3 | 弓手×1、佣兵×1、山贼×1 |

**蓝方模板**　12 格。另见开场脚本中的追加、移动及撤离。

<details>
<summary>逐格查阅敌军和友军的装备、等级与 AI 原值</summary>

| 坐标 | 阵营与 PID | 职业 | 携带物 | AI |
| --- | --- | --- | --- | --- |
| (8,5) | 红 CHAPTER2_4B | 萨满 Lv.1 | FLUX | — |
| (8,6) | 红 CHAPTER1_BANDIT | 战士 Lv.1 | IRONAXE | — |
| (10,7) | 红 CHAPTER2_MERCENARY | 佣兵 Lv.1 | IRONSWORD | — |
| (15,7) | 红 CHAPTER1_4A | 山贼 Lv.20 | IRONAXE | — |
| (9,10) | 红 CHAPTER1_ARCHER | 弓手 Lv.1 | IRONBOW | — |

</details>

## 回合与登场

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | [蓝4 领主×1、骑士×1、魔法师×1、修女×1 (7,6) (9,7) (8,8) (10,8)](../../../src/Test/fixtures/test-chapter.c#L344) / 调用 TestFreeMove_Setup / 调用 TestBmSupply_Setup / 调用 TestSoloAnim_Setup / 调用 TestLevelCap_SetupBattle / 调用 TestHpBar_SetupDummy / 调用 TestCombatArtBattle · [脚本](../../../src/Test/fixtures/test-chapter.c#L140) | — |

## 人物对话

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → CHAPTER1_BANDIT | [查看事件](../../../src/Test/fixtures/test-chapter.c#L292) | TEST_FLAG_FREE_MOVE_TALK |

## 地图交互

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (6,6) 访问 | 获得 CHESTKEY · [脚本](../../../src/Test/fixtures/test-chapter.c#L219) | TEST_FLAG_FREE_MOVE_VISIT |
| (5,5) 宝箱 | GOLD × 4000 | TEST_FLAG_FREE_MOVE_CHEST |
| (3,5) 门 | — | TEST_FLAG_FREE_MOVE_DOOR |
| (1,5) 吊桥 | — | TEST_FLAG_FREE_MOVE_BRIDGE |
| (4,4) 武器店 | `ShopItems_Test` | — |
| (5,4) 访问 | [查看事件](../../../src/Test/fixtures/test-chapter.c#L283) | — |
| (6,4) 秘密店 | `ShopItems_Test` | — |
| (4,6) 互动 | 交付 VULNERARY,ALEN · [脚本](../../../src/Test/fixtures/test-chapter.c#L276) | TEST_FLAG_FREE_MOVE_GROUND |
| (4,7) 互动 | [蓝1 ROY (8,13)](../../../src/Test/fixtures/test-chapter.c#L237) / [红1 战士×1 (9,13)](../../../src/Test/fixtures/test-chapter.c#L237) · [脚本](../../../src/Test/fixtures/test-chapter.c#L263) | TEST_FLAG_FREE_MOVE_JUMP |
| (5,6) 移动 | 金钱 100 · [脚本](../../../src/Test/fixtures/test-chapter.c#L212) | TEST_FLAG_FREE_MOVE_MOVE_EVENT |

## 源码定位

[ChapterEventInfo_Test](../../../src/Test/fixtures/test-chapter.c#L331) · [UnitInfo_TestPrep_Blue](../../../src/Test/fixtures/test-chapter.c#L922) · [UnitInfo_Test_Red](../../../src/Test/fixtures/test-chapter.c#L405) · [EventScr_TestBattle_Victory](../../../src/Test/fixtures/test-chapter.c#L153)

底图 `MapTsa_Test`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Test`。

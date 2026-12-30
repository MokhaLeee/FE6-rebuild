# 测试章 · 自由移动交互测试

[章节总览](../README.md) · `CHAPTER_TEST` · 18×21

**目标**　自由移动功能测试

**去向**　独立测试

**玩法重点**　把自由移动交互拆成可单独复现的操作顺序。

![我方推进、敌军部署与关键登场点](../images/test-play.png)

[放大玩法图](../images/test-play.png) · [地形白模](../images/test-grid.png) · [无标记底图](../images/test-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 先测访问**　从罗伊附近触发对话和访问，向西依次验证宝箱、门和吊桥。

**紫红线 · 检查地面事件**　从起点再次向西，先测地面物品，再测跳图。商店和告示牌可以在跳图前一起核对。

**复查状态**　重复走一遍相同路线，检查一次性奖励是否重复发放，切图后再看事件绑定。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 暴风雪，无初始雾 |
| 图集与配置 | `MapAsset01_Img1` · `MapAsset01_TsaConf` |
| 部署基数 | 蓝方 4 位，红方 5 人，绿方 0 人 |
| 失败条件 | 不按战役胜败判定 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 罗伊 (7,6) 附近先验证对话。
- 西侧一排 (5,5)、(3,5)、(1,5) 连续测试宝箱、门、吊桥。
- 地面物品 (4,6) 与跳图 (4,7) 相邻，操作顺序会影响复查。

## 节奏与取舍

开场后不按战役回合评分。先访问再跳图和先跳图再回来应分开记录，才能定位一次性标志与地图切换的关系。

## 我方出发位置

**出击位**　罗伊 (7,6) (9,7) (8,8) (10,8)

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　重复拾取同一物品并往返切图，核对背包、金钱和已开宝箱状态。
2. **设计取舍**　哪些交互在重入地图时需要恢复，哪些应继续保持已完成？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表 | TestPrep_Blue | 12 |
| U02 | 初始表 | Test_Red | 5 |
| U03 | T1 蓝 | TestLevel_Blue | 4 |
| U04 | (4,7) 互动 | TestJumpMap | 2 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 1 | (7,6) | (7,6) | IRONSWORD | — |
| U01-2 | MARCUS | 圣骑士 1 | (6,5) | (6,5) | IRONLANCE | — |
| U01-3 | ALEN | 骑士 1 | (9,7) | (9,7) | IRONSWORD | — |
| U01-4 | LANCE | 骑士 1 | (9,5) | (9,5) | IRONLANCE | — |
| U01-5 | BORS | 重甲兵 1 | (10,6) | (10,6) | IRONLANCE | — |
| U01-6 | WOLT | 弓手 1 | (6,8) | (6,8) | IRONBOW | — |
| U01-7 | LILINA | 魔法师 1 | (8,8) | (8,8) | FIRE | — |
| U01-8 | ELEN | 修女 1 | (10,8) | (10,8) | LIGHTNING | — |
| U01-9 | LUGH | 魔法师 1 | (7,10) | (7,10) | FIRE | — |
| U01-10 | THEA | 天马骑士 1 | (15,6) | (15,6) | IRONLANCE | — |
| U01-11 | SHANNA | 天马骑士 1 | (15,8) | (15,8) | IRONLANCE | — |
| U01-12 | JUNO | 隼骑士 1 | (14,7) | (14,7) | IRONLANCE | — |
| U03-1 | ROY | 领主 1 | (7,6) | (7,6) | IRONSWORD | — |
| U03-2 | ALEN | 骑士 1 | (9,7) | (9,7) | IRONSWORD | — |
| U03-3 | LILINA | 魔法师 1 | (8,8) | (8,8) | FIRE | — |
| U03-4 | ELEN | 修女 1 | (10,8) | (10,8) | HEALSTAFF | — |
| U04-1 | ROY | 领主 1 | (8,13) | (8,13) | IRONSWORD | — |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | CHAPTER1_BANDIT | 战士 1 | (8,6) | (8,6) | IRONAXE | — |
| U02-2 | CHAPTER1_ARCHER | 弓手 1 | (9,10) | (9,10) | IRONBOW | — |
| U02-3 | CHAPTER2_4B | 萨满 1 | (8,5) | (8,5) | FLUX | — |
| U02-4 | CHAPTER2_MERCENARY | 佣兵 1 | (10,7) | (10,7) | IRONSWORD | — |
| U02-5 | CHAPTER1_4A | 山贼 20 | (15,7) | (15,7) | IRONAXE | — |
| U04-2 | CHAPTER1_BANDIT | 战士 1 | (9,13) | (9,13) | IRONAXE | — |

</details>

<details>
<summary>地图变化 · 3 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (5,5) | 1×1 | (5,5) 宝箱 |
| 1 | (3,5) | 1×1 | (3,5) 门 |
| 2 | (1,5) | 1×1 | (1,5) 吊桥 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/test-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 196、FOREST × 76、PEAK × 23、CLIFF × 23、MOUNTAIN × 17、TILE_2E × 16、SEA × 12、TILE_2C × 8、HOUSE × 3、VILLAGE × 2、GATE_0B × 1、CHEST × 1。

**红方 5 人**　战士×1、弓手×1、萨满×1、佣兵×1、山贼×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 2 | 战士×1、萨满×1 |
| 东北 | 3 | 弓手×1、佣兵×1、山贼×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 蓝4 领主×1、骑士×1、魔法师×1、修女×1 (7,6) (9,7) (8,8) (10,8) / 调用 TestFreeMove_Setup / 调用 TestBmSupply_Setup / 调用 TestSoloAnim_Setup / 调用 TestLevelCap_SetupBattle / 调用 TestHpBar_SetupDummy / 调用 TestCombatArtBattle | — |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → CHAPTER1_BANDIT | 见关联事件文件 | TEST_FLAG_FREE_MOVE_TALK |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (6,6) 访问 | 获得 CHESTKEY | TEST_FLAG_FREE_MOVE_VISIT |
| (5,5) 宝箱 | GOLD × 4000 | TEST_FLAG_FREE_MOVE_CHEST |
| (3,5) 门 | — | TEST_FLAG_FREE_MOVE_DOOR |
| (1,5) 吊桥 | — | TEST_FLAG_FREE_MOVE_BRIDGE |
| (4,4) 武器店 | `ShopItems_Test` | — |
| (5,4) 访问 | 见关联事件文件 | — |
| (6,4) 秘密店 | `ShopItems_Test` | — |
| (4,6) 互动 | 交付 VULNERARY,ALEN | TEST_FLAG_FREE_MOVE_GROUND |
| (4,7) 互动 | 蓝1 ROY (8,13) / 红1 战士×1 (9,13) | TEST_FLAG_FREE_MOVE_JUMP |
| (5,6) 移动 | 金钱 100 | TEST_FLAG_FREE_MOVE_MOVE_EVENT |

</details>

<details>
<summary>关联文件与地图资源</summary>

[test-chapter.c](../../../../src/Test/fixtures/test-chapter.c)

底图 `MapTsa_Test`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Test`。

</details>

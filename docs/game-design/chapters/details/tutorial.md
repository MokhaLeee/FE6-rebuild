# 教学 · 横向教学走廊

[章节总览](../README.md) · `CHAPTER_TUTORIAL` · 27×10

**目标**　制压 (22,4)

**去向**　独立教学

**玩法重点**　让玩家先学会独立接敌，再学会等同伴配合。

![我方推进、敌军部署与关键登场点](../images/tutorial-play.png)

[放大玩法图](../images/tutorial-play.png) · [地形白模](../images/tutorial-grid.png) · [无标记底图](../images/tutorial-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 罗伊向东**　沿路先用罗伊接住第一名士兵，在村口停下完成访问。

**紫红线 · 同伴跟进**　T3 沃尔特从北侧加入，T5 莉莉娜从南面靠近。让远程攻击接在前排后面。

**攻下东门**　让同伴先削弱守将，再把门口留给罗伊制压。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset01_Img1` · `MapAsset01_TsaConf` |
| 部署基数 | 蓝方 1 位，红方 5 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西端 (1,0) 的单人起步限制了可选行动。
- 中段村口 (12,3) 把访问嵌在前进方向上。
- 东门 (22,4) 检验能否把远程削血与制压串起来。

## 节奏与取舍

T3 沃尔特、T5 莉莉娜先后加入。若罗伊一路抢跑，第二名同伴可能还没参与战斗就到了门前。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T3 | 我方 | (10,0) |
| B | T5 | 我方 | (13,9) |

## 我方出发位置

**出击位**　罗伊 (1,0)

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　把第一名士兵的接敌线前后各移一格，比较 T2 提示前是否已经打完首战。
2. **设计取舍**　村口教学是必须停下的操作，还是熟练玩家可以略过的奖励？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_08679974 | 1 |
| U02 | T1 蓝 | Unk_086799E4 | 5 |
| U03 | T3 蓝 | Unk_08679994 | 1 |
| U04 | T5 蓝 | Unk_086799B4 | 1 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 1 | (0,0) | (1,0) | RAPIER, IRONSWORD | 0 |
| U03-1 | WOLT | 弓手 1 | (13,0) | (10,0) | IRONBOW | 0 |
| U04-1 | LILINA | 魔法师 1 | (10,9) | (13,9) | FIRE | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | BORS_TUTORIAL | 重甲兵 1 | (22,4) | (22,4) | IRONLANCE | 03, 03 |
| U02-2 | TUTORIAL_SOLDIER | 士兵 1 | (14,4) | (9,5) | SLIMLANCE | 0 |
| U02-3 | TUTORIAL_SOLDIER | 士兵 1 | (19,5) | (19,5) | SLIMLANCE | 0 |
| U02-4 | TUTORIAL_SOLDIER | 士兵 1 | (17,7) | (17,7) | SLIMLANCE | 00, 03 |
| U02-5 | TUTORIAL_ARCHER | 弓手 1 | (18,6) | (18,6) | IRONBOW | 00, 03 |

</details>

<details>
<summary>地图变化 · 1 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (12,3) | 1×1 | (12,3) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/tutorial-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 178、PEAK × 28、CLIFF × 16、MOUNTAIN × 14、SEA × 9、TILE_2E × 8、TILE_2C × 8、FOREST × 7、VILLAGE × 1、GATE_0B × 1。

**红方 5 人**　角色默认职业×5

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 东北 | 1 | 角色默认职业×1 |
| 西南 | 1 | 角色默认职业×1 |
| 东南 | 3 | 角色默认职业×3 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_TUTORIAL_4 / 红5 角色默认职业×5 (22,4) (9,5) (19,5) (17,7) (18,6) / 蓝1 ROY (1,0) / 调用 StartMapSongBgm | — |
| T1 蓝 | 见关联事件文件 | — |
| T2 蓝 | 见关联事件文件 | — |
| T3 蓝 | 蓝1 WOLT (10,0) | — |
| T4 蓝 | 见关联事件文件 | — |
| T5 蓝 | 蓝1 LILINA (13,9) | — |
| T7 蓝 | 见关联事件文件 | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |
| (0,0) 至 (26,9) | 含分支 · 检查 IsActiveUnitRoy / 检查 IsActiveUnitWolt / 检查 IsActiveUnitLilina / 检查 IsCombatAction / 置位 FLAG_TUTORIAL_14 / 检查 Tutorial_CheckFirstVisit / 调用 Tutorial_DisableUnitMenuHelp / 置位 FLAG_TUTORIAL_15 / 置位 FLAG_TUTORIAL_16 / 检查 IsAnyTutorialUnitDamaged / 置位 FLAG_TUTORIAL_25 / 检查 IsBossDefeated / 置位 FLAG_TUTORIAL_26 / 检查 IsAnyTutorialUnitPastColumn16 / 置位 FLAG_TUTORIAL_24 | — |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (12,3) 访问 | 地形变化 0 / 获得 VULNERARY | FLAG_TUTORIAL_13 |
| (12,2) 破坏 | — | FLAG_TUTORIAL_13 |
| (22,4) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [tutorial.c](../../../../gameinfo/chapterinfo/event_scripts/tutorial.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch0.c](../../../../gameinfo/chapterinfo/events/ch0.c)

底图 `MapTsa_Chapter0`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch0`。

</details>

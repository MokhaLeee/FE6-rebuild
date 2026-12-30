# 试炼 A · 横向突击

[章节总览](../README.md) · `CHAPTER_TRIAL_A` · 28×16

**目标**　制压 (2,3)

**去向**　独立试炼

**玩法重点**　让玩家在固定的五回合间隔内决定突击还是整队。

![我方推进、敌军部署与关键登场点](../images/trial-a-play.png)

[放大玩法图](../images/trial-a-play.png) · [地形白模](../images/trial-a-grid.png) · [无标记底图](../images/trial-a-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 西进抢窄口**　先让持剑前卫向西顶住狂战士，后排留在他身后。不要同时引到多名剑圣。

**紫红线 · 侧翼挡追兵**　机动队从中段侧面接近，T5 起每隔五回合留意新敌人，优先保护治疗者。

**突入西北**　清掉城前近战敌人后让罗伊先过口。后队边打边收缩，避免追敌离开目标。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset01_Img1` · `MapAsset01_TsaConf` |
| 部署基数 | 蓝方 10 位，红方 26 人，绿方 0 人 |
| 失败条件 | 罗伊战败会触发失败事件 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 东侧 (25,4) 能先确定前后排。
- 中段 (12,8) 狂战士占据通路，剑圣能惩罚单一兵种迎击。
- 西北 (2,3) 给突破成功者提前收尾的机会。

## 节奏与取舍

T5、10、15、20 均有补入。每次休整都要看下一批是落在前面还是留给后卫。

底图为 28×16，却引用 MapChange_Ch5。ID 1 的左上角是 (6,16)，高两格，超出底图。当前白模只画初始地形，未假定这一变化会执行。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T5 | 敌军 | (1,13) (1,12) (1,11) |
| B | T10 | 敌军 | (5,2) (4,2) (4,1) |
| C | T15 | 敌军 | (26,15) (26,14) (26,13) |
| D | T20 | 敌军 | (26,0) (26,1) (26,2) |

## 我方出发位置

**出击位**　罗伊 (25,4) (24,5) (26,5) (24,3) (26,3) (27,4) (23,4) (23,6) (22,5) (25,6)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　分别在首批补入前后越过中段，比较后卫需要独自接战几轮。
2. **设计取舍**　应先修正超界变化表还是彻底取消该场地不使用的变化引用？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表 | Unk_086860B8 | 10 |
| U02 | 初始表 | Unk_08686168 | 26 |
| U03 | T5 红 | Unk_08686318 | 3 |
| U04 | T10 红 | Unk_08686358 | 3 |
| U05 | T15 红 | Unk_08686398 | 3 |
| U06 | T20 红 | Unk_086863D8 | 3 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 20 | (25,4) | (25,4) | RAPIER, IRONSWORD, VULNERARY | 0 |
| U01-2 | MARCUS | 圣骑士 20 | (24,5) | (24,5) | IRONLANCE | 0 |
| U01-3 | ALEN | 骑士 20 | (26,5) | (26,5) | IRONSWORD, IRONLANCE, VULNERARY | 0 |
| U01-4 | LANCE | 骑士 20 | (24,3) | (24,3) | IRONSWORD, JAVELIN, VULNERARY, IRONLANCE | 0 |
| U01-5 | BORS | 重甲兵 20 | (26,3) | (26,3) | SILVERLANCE, IRONLANCE, IRONLANCE | 0 |
| U01-6 | WOLT | 弓手 20 | (27,4) | (27,4) | IRONBOW, IRONBOW | 0 |
| U01-7 | DIECK | 佣兵 20 | (23,4) | (23,4) | IRONSWORD, IRONBLADE, ARMORSLAYER | 0 |
| U01-8 | WARD | 战士 20 | (23,6) | (23,6) | HANDAXE, IRONAXE, HAMMER, VULNERARY | 0 |
| U01-9 | LOT | 战士 20 | (22,5) | (22,5) | IRONAXE, STEELAXE | 0 |
| U01-10 | MERLINUS | 输送队 20 | (25,6) | (25,6) | 0 | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_DB | 狂战士 15 | (2,3) | (2,3) | KILLERAXE, HANDAXE | 03, 03, 0x09, 0x20 |
| U02-2 | CHAPTER5_BANDIT | 狂战士 10 | (21,14) | (21,14) | STEELAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| U02-3 | CHAPTER5_BANDIT | 狂战士 10 | (23,14) | (23,14) | STEELAXE | 00, 06, 0x09, 0x00 |
| U02-4 | CHAPTER5_BANDIT | 狂战士 10 | (22,13) | (22,13) | STEELAXE | 00, 06, 0x09, 0x00 |
| U02-5 | CHAPTER5_BANDIT | 剑圣 10 | (12,8) | (12,8) | WODAO | 00, 06, 0x09, 0x00 |
| U02-6 | CHAPTER5_BANDIT | 狂战士 12 | (13,6) | (13,6) | SILVERAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| U02-7 | CHAPTER5_BANDIT | 狂战士 12 | (11,6) | (11,6) | SILVERAXE, ELIXIR | 00, 06, 0x09, 0x00 |
| U02-8 | CHAPTER5_BANDIT | 狂战士 12 | (6,7) | (6,7) | SILVERAXE | 00, 06, 0x09, 0x00 |
| U02-9 | CHAPTER5_BANDIT | 狂战士 12 | (6,9) | (6,9) | SILVERAXE, ELIXIR | 00, 06, 0x09, 0x00 |
| U02-10 | CHAPTER5_BANDIT | 剑圣 10 | (7,8) | (7,8) | WODAO | 00, 06, 0x09, 0x00 |
| U02-11 | CHAPTER5_BANDIT | 狂战士 12 | (2,12) | (2,12) | SILVERAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| U02-12 | CHAPTER5_BANDIT | 狂战士 12 | (4,12) | (4,12) | SILVERAXE, ELIXIR | 00, 06, 0x09, 0x00 |
| U02-13 | CHAPTER5_BANDIT | 剑圣 10 | (3,13) | (3,13) | WODAO | 00, 06, 0x09, 0x00 |
| U02-14 | CHAPTER5_BANDIT | 狂战士 12 | (4,14) | (4,14) | SILVERAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| U02-15 | CHAPTER5_BANDIT | 狂战士 12 | (2,14) | (2,14) | SILVERAXE, HANDAXE | 00, 06, 0x09, 0x00 |
| U02-16 | CHAPTER5_BANDIT | 狂战士 12 | (1,5) | (1,5) | SILVERAXE, ELIXIR | 00, 06, 0x09, 0x00 |
| U02-17 | CHAPTER5_BANDIT | 狂战士 12 | (3,5) | (3,5) | SILVERAXE | 00, 06, 0x09, 0x00 |
| U02-18 | CHAPTER5_BANDIT | 剑圣 12 | (2,6) | (2,6) | WODAO | 00, 06, 0x09, 0x00 |
| U02-19 | CHAPTER5_BANDIT | 剑圣 10 | (0,0) | (0,0) | SILVERSWORD | 00, 03, 0x09, 0x00 |
| U02-20 | CHAPTER5_BANDIT | 剑圣 10 | (4,0) | (4,0) | SILVERSWORD | 00, 03, 0x09, 0x00 |
| U02-21 | CHAPTER5_BANDIT | 狂战士 10 | (15,4) | (15,4) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U02-22 | CHAPTER5_BANDIT | 狂战士 10 | (13,9) | (13,9) | STEELAXE, ELIXIR | 00, 00, 0x09, 0x00 |
| U02-23 | CHAPTER5_BANDIT | 狂战士 10 | (8,8) | (8,8) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U02-24 | CHAPTER5_BANDIT | 狂战士 10 | (8,12) | (8,12) | STEELAXE | 00, 00, 0x09, 0x00 |
| U02-25 | CHAPTER5_BANDIT | 狂战士 10 | (0,14) | (0,14) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U02-26 | CHAPTER5_BANDIT | 狂战士 10 | (1,15) | (1,15) | STEELAXE, ELIXIR | 00, 00, 0x09, 0x00 |
| U03-1 | CHAPTER5_BANDIT | 狂战士 15 | (0,13) | (1,13) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U03-2 | CHAPTER5_BANDIT | 狂战士 10 | (0,12) | (1,12) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U03-3 | CHAPTER5_BANDIT | 狂战士 10 | (0,11) | (1,11) | STEELAXE | 00, 00, 0x09, 0x00 |
| U04-1 | CHAPTER5_BANDIT | 狂战士 15 | (4,0) | (5,2) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U04-2 | CHAPTER5_BANDIT | 狂战士 10 | (4,0) | (4,2) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U04-3 | CHAPTER5_BANDIT | 狂战士 10 | (4,0) | (4,1) | STEELAXE | 00, 00, 0x09, 0x00 |
| U05-1 | CHAPTER5_BANDIT | 狂战士 15 | (27,15) | (26,15) | KILLERAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U05-2 | CHAPTER5_BANDIT | 狂战士 10 | (27,14) | (26,14) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U05-3 | CHAPTER5_BANDIT | 狂战士 10 | (27,13) | (26,13) | STEELAXE | 00, 00, 0x09, 0x00 |
| U06-1 | CHAPTER5_BANDIT | 狂战士 15 | (27,0) | (26,0) | KILLERAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U06-2 | CHAPTER5_BANDIT | 狂战士 10 | (27,1) | (26,1) | STEELAXE, HANDAXE | 00, 00, 0x09, 0x00 |
| U06-3 | CHAPTER5_BANDIT | 狂战士 10 | (27,2) | (26,2) | STEELAXE | 00, 00, 0x09, 0x00 |

</details>

<details>
<summary>地图变化 · 3 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (9,0) | 3×3 | — |
| 1 | (6,16) | 1×2 | — |
| 2 | (10,2) | 1×1 | — |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/trial-a-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 210、PEAK × 160、MOUNTAIN × 40、FOREST × 23、TILE_2C × 8、CLIFF × 6、GATE_0B × 1。

**红方 26 人**　狂战士×20、剑圣×6

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 9 | 狂战士×6、剑圣×3 |
| 东北 | 1 | 狂战士×1 |
| 西南 | 13 | 狂战士×10、剑圣×3 |
| 东南 | 3 | 狂战士×3 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 见关联事件文件 | — |
| T5 红 | 红3 狂战士×3 (1,13) (1,12) (1,11) | — |
| T10 红 | 红3 狂战士×3 (5,2) (4,2) (4,1) | — |
| T15 红 | 红3 狂战士×3 (26,15) (26,14) (26,13) | — |
| T20 红 | 红3 狂战士×3 (26,0) (26,1) (26,2) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 转入 0 | FLAG_3 |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (2,3) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[trial_a.c](../../../../gameinfo/chapterinfo/event_scripts/trial_a.c) · [chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [trail1.c](../../../../gameinfo/chapterinfo/events/trail1.c)

底图 `MapTsa_Xmap1`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch5`。

</details>

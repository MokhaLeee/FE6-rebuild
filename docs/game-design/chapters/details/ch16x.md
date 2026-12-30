# 第 16X 章 · 箭雨下穿越中轴

[章节总览](../README.md) · `CHAPTER_16X` · 31×32

**目标**　制压 (15,2)

**去向**　按经验分线

**玩法重点**　让玩家横向换列躲箭时仍能维持治疗距离。

![我方推进、敌军部署与关键登场点](../images/ch16x-play.png)

[放大玩法图](../images/ch16x-play.png) · [地形白模](../images/ch16x-grid.png) · [无标记底图](../images/ch16x-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 中队避箭**　罗伊沿中路北上，前排交替接骑兵。每轮结束让伤员退出箭矢覆盖的列。

**紫红线 · 西翼截援**　侧队向西北推进，注意 T8 和 T18 的主教。东侧也有对应波次，保留治疗距离。

**攻入北厅**　待两侧能威胁中轴的敌人减少后再集中冲刺。进王座前先清魔法师。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 云层，无初始雾 |
| 图集与配置 | `MapAsset12_Img` · `MapAsset12_TsaConf` |
| 部署基数 | 蓝方 10 位，红方 31 人，绿方 0 人 |
| 开场另行调用 | 蓝 DOUGLAS (15,28)。按脚本分支取用。 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 南端 (15,29) 到中央需要轮换前排。
- 西北 (5,0) 与东北 (25,0) 先后出现主教。
- 王座 (15,2) 居中，两边分出去的人要及时回收。

## 节奏与取舍

T8、18 左侧和 T10、20 右侧分别有主教登场，T25 还有 AI 调整。等箭雨过去会积累新的远程压力。

苏与辛累计获得的经验之和严格大于缇特与夏妮之和时走 17S，持平或更低走 17I。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T8、T18 | 敌军 | (5,0) |
| B | T10、T20 | 敌军 | (25,0) |

## 我方出发位置

**出击位**　罗伊 (15,29) (14,28) (16,28) (16,30) (14,30) (15,27) (15,31) (13,27) (17,27) (15,26)

**开场另行加载**　DOUGLAS (15,28)。具体位置还会受演出、剧情条件和队伍状态影响。

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　比较全队挤中路和提前分一队向西，记录每轮为了避箭被迫放弃攻击的单位数。
2. **设计取舍**　主教登场间隔是否足够让同一组机动兵处理两侧？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_08684D84 | 10 |
| U02 | 初始表 | Unk_08684E34 | 31 |
| U03 | T1 蓝 | Unk_08685074 | 1 |
| U04 | T8 红、T18 红 | Unk_08685034 | 1 |
| U05 | T10 红、T20 红 | Unk_08685054 | 1 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 15 | (15,29) | (15,29) | RAPIER, IRONSWORD, DOORKEY, SILVERSWORD | 0 |
| U01-2 | MARCUS | 圣骑士 9 | (14,28) | (14,28) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | LANCE | 骑士 17 | (16,28) | (16,28) | STEELSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-4 | BORS | 重甲兵 13 | (16,30) | (16,30) | IRONLANCE, JAVELIN, SILVERLANCE, CHESTKEY | 0 |
| U01-5 | KLEIN | 狙击手 5 | (14,30) | (14,30) | IRONBOW, SILVERBOW, STEELBOW, KILLERBOW | 0 |
| U01-6 | ECHIDNA | 勇者 4 | (15,27) | (15,27) | BRAVEAXE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-7 | SHANNA | 天马骑士 17 | (15,31) | (15,31) | SLIMLANCE, JAVELIN, SILVERLANCE, VULNERARY | 0 |
| U01-8 | CLARINE | 神官骑士 18 | (13,27) | (13,27) | HEALSTAFF, BERSERKSTAFF, RESTORESTAFF, TORCHSTAFF | 0 |
| U01-9 | MELADY | 龙骑士 10 | (17,27) | (17,27) | STEELLANCE, JAVELIN, IRONLANCE, VULNERARY | 0 |
| U01-10 | MERLINUS | 输送队 1 | (15,26) | (15,26) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |
| U03-1 | DOUGLAS | 将军 8 | (15,29) | (15,28) | SILVERAXE, SILVERLANCE | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_C6 | 主教 12 | (15,2) | (15,2) | DIVINE, BERSERKSTAFF | 03, 03, 0x11, 0x20 |
| U02-2 | UNKNOWN_C7 | 主教 6 | (5,0) | (5,0) | PURGE, LIGHTNING, PHYSICSTAFF | 0E, 03, 0x10, 0x00 |
| U02-3 | UNKNOWN_C7 | 主教 6 | (25,0) | (25,0) | PURGE, DIVINE, PHYSICSTAFF | 0E, 03, 0x10, 0x00 |
| U02-4 | UNKNOWN_C7 | 重甲兵 15 | (11,7) | (11,7) | HORSESLAYER | 00, 03, 0x01, 0x00 |
| U02-5 | UNKNOWN_C7 | 重甲兵 15 | (19,7) | (19,7) | SILVERLANCE | 00, 03, 0x01, 0x00 |
| U02-6 | UNKNOWN_C7 | 贤者 4 | (15,5) | (15,5) | SILENCESTAFF, AIRCALIBUR | 00, 06, 0x01, 0x00 |
| U02-7 | UNKNOWN_C7 | 贤者 5 | (15,13) | (15,13) | BOLTING | 03, 06, 0x01, 0x00 |
| U02-8 | UNKNOWN_C7 | 魔法师 12 | (5,11) | (5,11) | AIRCALIBUR | 00, 03, 0x01, 0x00 |
| U02-9 | UNKNOWN_C7 | 魔法师 13 | (25,11) | (25,11) | AIRCALIBUR | 00, 03, 0x01, 0x00 |
| U02-10 | UNKNOWN_C7 | 魔法师 14 | (12,5) | (12,5) | BOLTING, FIRE | 03, 03, 0x01, 0x00 |
| U02-11 | UNKNOWN_C7 | 魔法师 13 | (18,5) | (18,5) | BOLTING, THUNDER | 03, 03, 0x01, 0x00 |
| U02-12 | UNKNOWN_C7 | 魔法师 13 | (9,17) | (9,17) | ELFIRE | 00, 00, 0x09, 0x00 |
| U02-13 | UNKNOWN_C7 | 魔法师 14 | (21,17) | (21,17) | ELFIRE | 00, 00, 0x09, 0x00 |
| U02-14 | UNKNOWN_C7 | 圣骑士 6 | (25,17) | (25,17) | SILVERLANCE | 00, 06, 0x01, 0x00 |
| U02-15 | UNKNOWN_C7 | 骑士 15 | (27,16) | (27,16) | AXEREAVER, VULNERARY | 00, 03, 0x01, 0x00 |
| U02-16 | UNKNOWN_C7 | 骑士 13 | (25,20) | (25,20) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-17 | UNKNOWN_C7 | 骑士 13 | (27,20) | (27,20) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-18 | UNKNOWN_C7 | 弓手 13 | (3,22) | (3,22) | STEELBOW | 00, 06, 0x01, 0x00 |
| U02-19 | UNKNOWN_C7 | 弓手 12 | (27,22) | (27,22) | STEELBOW | 00, 06, 0x01, 0x00 |
| U02-20 | UNKNOWN_C7 | 圣骑士 6 | (3,18) | (3,18) | SILVERLANCE | 00, 06, 0x01, 0x00 |
| U02-21 | UNKNOWN_C7 | 骑士 15 | (5,17) | (5,17) | AXEREAVER, VULNERARY | 00, 03, 0x01, 0x00 |
| U02-22 | UNKNOWN_C7 | 骑士 14 | (5,20) | (5,20) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-23 | UNKNOWN_C7 | 骑士 15 | (3,20) | (3,20) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-24 | UNKNOWN_C7 | 狙击手 14 | (9,10) | (9,10) | LONGBOW | 03, 03, 0x29, 0x00 |
| U02-25 | UNKNOWN_C7 | 狙击手 14 | (21,10) | (21,10) | LONGBOW | 03, 03, 0x29, 0x00 |
| U02-26 | UNKNOWN_C7 | 佣兵 12 | (9,23) | (9,23) | STEELSWORD | 00, 06, 0x01, 0x00 |
| U02-27 | UNKNOWN_C7 | 佣兵 15 | (21,23) | (21,23) | STEELSWORD | 00, 03, 0x01, 0x00 |
| U02-28 | UNKNOWN_C7 | 佣兵 14 | (12,17) | (12,17) | STEELSWORD, VULNERARY | 03, 03 |
| U02-29 | UNKNOWN_C7 | 佣兵 15 | (18,17) | (18,17) | STEELSWORD, VULNERARY | 03, 03 |
| U02-30 | UNKNOWN_C7 | 重甲兵 14 | (11,15) | (11,15) | STEELLANCE | 00, 03, 0x01, 0x00 |
| U02-31 | UNKNOWN_C7 | 重甲兵 14 | (19,15) | (19,15) | STEELLANCE | 00, 03, 0x01, 0x00 |
| U04-1 | UNKNOWN_C7 | 主教 8 | (5,0) | (5,0) | LIGHTNING, SILENCESTAFF, PHYSICSTAFF | 0E, 03, 0x12, 0x00 |
| U05-1 | UNKNOWN_C7 | 主教 8 | (25,0) | (25,0) | DIVINE, SILENCESTAFF, PHYSICSTAFF | 0E, 03, 0x12, 0x00 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch16x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　WALL × 401、FLOOR_17 × 394、TILE_00 × 128、STAIRS × 68、THRONE × 1。

**红方 31 人**　魔法师×6、骑士×6、重甲兵×4、佣兵×4、主教×3、贤者×2、圣骑士×2、弓手×2、狙击手×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 9 | 主教×2、重甲兵×2、贤者×2、魔法师×2、狙击手×1 |
| 东北 | 6 | 重甲兵×2、魔法师×2、主教×1、狙击手×1 |
| 西南 | 8 | 骑士×3、佣兵×2、魔法师×1、弓手×1、圣骑士×1 |
| 东南 | 8 | 骑士×3、佣兵×2、魔法师×1、圣骑士×1、弓手×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 调用 AddChapter16xArrowTraps / 部署出击队 / 蓝1 DOUGLAS (15,28) | — |
| T8 红 | 红1 主教×1 (5,0) | — |
| T10 红 | 红1 主教×1 (25,0) | — |
| T18 红 | 红1 主教×1 (5,0) | — |
| T20 红 | 红1 主教×1 (25,0) | — |
| T25 红 | 含分支 · 检查 IsUnknownC6NonBlue / AI UNKNOWN_C7,AI_A_00,AI_B_00,0 | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (15,2) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter16x.c](../../../../gameinfo/chapterinfo/event_scripts/chapter16x.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch16x.c](../../../../gameinfo/chapterinfo/events/ch16x.c)

底图 `MapTsa_Ch16x`，地形 `MapAsset12_TsaConf`，变化表 `无`。

</details>

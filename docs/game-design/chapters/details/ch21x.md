# 第 21X 章 · 暗室陷阱与宝箱

[章节总览](../README.md) · `CHAPTER_21X` · 32×29 · 初始视距 8

**目标**　制压 (15,1)

**去向**　22

**玩法重点**　把风险从穿越走廊延伸到开箱动作本身。

![我方推进、敌军部署与关键登场点](../images/ch21x-play.png)

[放大玩法图](../images/ch21x-play.png) · [地形白模](../images/ch21x-grid.png) · [无标记底图](../images/ch21x-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 中队探陷阱**　前排逐段探路，别让开锁者先踩到尖刺或火焰。清掉狙击手再把治疗者带上来。

**紫红线 · 侧队试箱**　带护卫开箱，留一个行动单位应付可能出现的龙人。想拿东边的宝箱就对称分队。

**北厅收尾**　罗伊先到王座外等候。最后一箱开完、两翼脱离危险后再制压。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，初始视距 8 |
| 图集与配置 | `MapAsset04_Img` · `MapAsset04_TsaConf` |
| 部署基数 | 蓝方 10 位，红方 45 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 南端 (15,27) 先决定谁踩机关。
- 两翼靠北的箱子及中部两处箱子可能引来龙人。
- 王座 (15,1) 周围要留出处理最后一次开箱结果的行动力。

## 节奏与取舍

地面机关在移动时起作用，宝箱结果由开场脚本安排。先用完护卫的行动再开箱，会把风险留到敌方阶段。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | 宝箱 | 敌军 | (3,0) (6,0) (14,11) (16,11) (25,0) (29,0) |

## 我方出发位置

**出击位**　罗伊 (15,27) (14,26) (16,26) (14,27) (16,27) (13,26) (17,26) (13,25) (17,25) (15,28)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　在 (3,1) 分别先开箱和全队行动后开箱，比较出现龙人时当回合能处理它的人数。
2. **设计取舍**　是否应让玩家在开箱前看出附近适合护卫站立的位置？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_08685BC0 | 10 |
| U02 | 初始表 | Unk_08685C70 | 45 |
| U03 | (3,1) 宝箱 | Unk_08685F50 | 1 |
| U04 | (6,1) 宝箱 | Unk_08685F70 | 1 |
| U05 | (14,12) 宝箱 | Unk_08685F90 | 1 |
| U06 | (16,12) 宝箱 | Unk_08685FB0 | 1 |
| U07 | (25,1) 宝箱 | Unk_08685FD0 | 1 |
| U08 | (29,1) 宝箱 | Unk_08685FF0 | 1 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 7 | (15,27) | (15,27) | RAPIER, IRONSWORD, DOORKEY, ARMORSLAYER | 0 |
| U01-2 | MARCUS | 圣骑士 6 | (14,26) | (14,26) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | ALEN | 骑士 8 | (16,26) | (16,26) | IRONSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-4 | LANCE | 骑士 5 | (14,27) | (14,27) | IRONSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-5 | BORS | 重甲兵 10 | (16,27) | (16,27) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-6 | RUTGER | 剑士 6 | (13,26) | (13,26) | KILLINGEDGE | 0 |
| U01-7 | ASTOLFO | 盗贼 10 | (17,26) | (17,26) | LOCKPICK, IRONSWORD | 0 |
| U01-8 | BARTHE | 重甲兵 9 | (13,25) | (13,25) | STEELLANCE | 0 |
| U01-9 | CHAD | 盗贼 10 | (17,25) | (17,25) | LOCKPICK, IRONSWORD | 0 |
| U01-10 | MERLINUS | 输送队 1 | (15,28) | (15,28) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_C4 | 德鲁伊 17 | (15,1) | (15,1) | NOSFERATU | 03, 03, 0x01, 0x20 |
| U02-2 | UNKNOWN_C5 | 德鲁伊 10 | (13,2) | (13,2) | FENRIR, PHYSICSTAFF | 03, 03, 0x01, 0x00 |
| U02-3 | UNKNOWN_C5 | 德鲁伊 10 | (17,2) | (17,2) | FENRIR, PHYSICSTAFF | 03, 03, 0x01, 0x00 |
| U02-4 | UNKNOWN_C5 | 佣兵 20 | (4,28) | (4,28) | STEELSWORD | 00, 00, 0x01, 0x00 |
| U02-5 | UNKNOWN_C5 | 勇者 10 | (0,27) | (0,27) | BRAVESWORD, VULNERARY | 00, 00, 0x01, 0x00 |
| U02-6 | UNKNOWN_C5 | 佣兵 20 | (4,26) | (4,26) | STEELSWORD | 00, 00, 0x01, 0x00 |
| U02-7 | UNKNOWN_C5 | 狙击手 8 | (2,27) | (2,27) | SILVERBOW | 00, 00, 0x01, 0x00 |
| U02-8 | UNKNOWN_C5 | 重甲兵 19 | (0,20) | (0,20) | STEELLANCE, JAVELIN | 03, 03, 0x01, 0x00 |
| U02-9 | UNKNOWN_C5 | 重甲兵 19 | (30,20) | (30,20) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-10 | UNKNOWN_C5 | 勇者 10 | (30,13) | (30,13) | SILVERSWORD | 00, 06, 0x01, 0x00 |
| U02-11 | UNKNOWN_C5 | 狙击手 7 | (29,13) | (29,13) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-12 | UNKNOWN_C5 | 勇者 10 | (0,13) | (0,13) | SILVERSWORD | 00, 06, 0x01, 0x00 |
| U02-13 | UNKNOWN_C5 | 狙击手 7 | (1,13) | (1,13) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-14 | UNKNOWN_C5 | 佣兵 18 | (27,13) | (27,13) | STEELSWORD | 00, 03, 0x01, 0x00 |
| U02-15 | UNKNOWN_C5 | 狙击手 7 | (27,20) | (27,20) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-16 | UNKNOWN_C5 | 将军 12 | (26,19) | (26,19) | SILVERLANCE, HANDAXE | 00, 06, 0x29, 0x00 |
| U02-17 | UNKNOWN_C5 | 狙击手 7 | (4,19) | (4,19) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-18 | UNKNOWN_C5 | 将军 12 | (3,20) | (3,20) | SILVERLANCE, HANDAXE | 00, 06, 0x29, 0x00 |
| U02-19 | UNKNOWN_C5 | 佣兵 19 | (26,26) | (26,26) | LIGHTBRAND | 00, 03, 0x01, 0x00 |
| U02-20 | UNKNOWN_C5 | 勇者 10 | (30,27) | (30,27) | SILVERSWORD, VULNERARY | 00, 00, 0x01, 0x00 |
| U02-21 | UNKNOWN_C5 | 佣兵 20 | (26,28) | (26,28) | STEELSWORD | 00, 00, 0x01, 0x00 |
| U02-22 | UNKNOWN_C5 | 狙击手 8 | (28,27) | (28,27) | SILVERBOW | 00, 00, 0x01, 0x00 |
| U02-23 | UNKNOWN_C5 | 佣兵 18 | (3,14) | (3,14) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U02-24 | UNKNOWN_C5 | 狙击手 7 | (3,17) | (3,17) | STEELBOW | 00, 03, 0x29, 0x00 |
| U02-25 | UNKNOWN_C5 | 重甲兵 19 | (24,9) | (24,9) | AXEREAVER, JAVELIN | 00, 03, 0x09, 0x00 |
| U02-26 | UNKNOWN_C5 | 将军 12 | (29,6) | (29,6) | HORSESLAYER, HANDAXE | 03, 03, 0x29, 0x00 |
| U02-27 | UNKNOWN_C5 | 重甲兵 19 | (23,9) | (23,9) | AXEREAVER, JAVELIN | 00, 03, 0x09, 0x00 |
| U02-28 | UNKNOWN_C5 | 佣兵 19 | (6,9) | (6,9) | STEELSWORD | 00, 03, 0x09, 0x00 |
| U02-29 | UNKNOWN_C5 | 勇者 12 | (2,6) | (2,6) | ARMORSLAYER | 03, 03, 0x29, 0x00 |
| U02-30 | UNKNOWN_C5 | 萨满 18 | (6,19) | (6,19) | NOSFERATU | 03, 03, 0x01, 0x00 |
| U02-31 | UNKNOWN_C5 | 萨满 19 | (23,19) | (23,19) | FENRIR | 00, 00, 0x09, 0x00 |
| U02-32 | UNKNOWN_C5 | 萨满 18 | (5,5) | (5,5) | NOSFERATU | 00, 03, 0x01, 0x00 |
| U02-33 | UNKNOWN_C5 | 萨满 19 | (29,5) | (29,5) | FENRIR | 00, 00, 0x09, 0x00 |
| U02-34 | UNKNOWN_C5 | 佣兵 20 | (27,2) | (27,2) | LANCEREAVER | 00, 03, 0x01, 0x00 |
| U02-35 | UNKNOWN_C5 | 佣兵 20 | (7,9) | (7,9) | LANCEREAVER | 00, 00, 0x09, 0x00 |
| U02-36 | UNKNOWN_C5 | 德鲁伊 6 | (11,11) | (11,11) | NOSFERATU | 00, 00, 0x29, 0x00 |
| U02-37 | UNKNOWN_C5 | 将军 10 | (20,2) | (20,2) | SILVERLANCE, HANDAXE | 03, 03, 0x29, 0x00 |
| U02-38 | UNKNOWN_C5 | 狂战士 10 | (10,2) | (10,2) | DEVILAXE, HANDAXE | 03, 03, 0x29, 0x00 |
| U02-39 | UNKNOWN_C5 | 德鲁伊 10 | (20,9) | (20,9) | FENRIR | 00, 03, 0x01, 0x00 |
| U02-40 | UNKNOWN_C5 | 萨满 19 | (19,6) | (19,6) | FLUX | 00, 03, 0x09, 0x00 |
| U02-41 | UNKNOWN_C5 | 狙击手 10 | (10,9) | (10,9) | KILLERBOW | 00, 03, 0x01, 0x00 |
| U02-42 | UNKNOWN_C5 | 弓手 19 | (11,6) | (11,6) | STEELBOW | 00, 03, 0x09, 0x00 |
| U02-43 | UNKNOWN_C5 | 狙击手 6 | (19,11) | (19,11) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-44 | UNKNOWN_C5 | 勇者 10 | (15,6) | (15,6) | BRAVESWORD | 00, 03, 0x01, 0x00 |
| U02-45 | UNKNOWN_C5 | 德鲁伊 8 | (15,10) | (15,10) | SILENCESTAFF, FENRIR, PHYSICSTAFF | 03, 03, 0x09, 0x00 |
| U03-1 | COMMON_MANAKETE | 龙人 12 | (3,1) | (3,0) | FIRESTONE | 00, 03, 0x0A, 0x00 |
| U04-1 | COMMON_MANAKETE | 龙人 12 | (6,1) | (6,0) | FIRESTONE | 00, 03, 0x0A, 0x00 |
| U05-1 | COMMON_MANAKETE | 龙人 12 | (14,12) | (14,11) | FIRESTONE | 00, 03, 0x0A, 0x00 |
| U06-1 | COMMON_MANAKETE | 龙人 12 | (16,12) | (16,11) | FIRESTONE | 00, 03, 0x0A, 0x00 |
| U07-1 | COMMON_MANAKETE | 龙人 12 | (25,1) | (25,0) | FIRESTONE | 00, 03, 0x0A, 0x00 |
| U08-1 | COMMON_MANAKETE | 龙人 12 | (29,1) | (29,0) | FIRESTONE | 00, 03, 0x0A, 0x00 |

</details>

<details>
<summary>地图变化 · 6 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (3,1) | 1×1 | (3,1) 宝箱 |
| 1 | (6,1) | 1×1 | (6,1) 宝箱 |
| 2 | (14,12) | 1×1 | (14,12) 宝箱 |
| 3 | (16,12) | 1×1 | (16,12) 宝箱 |
| 4 | (25,1) | 1×1 | (25,1) 宝箱 |
| 5 | (29,1) | 1×1 | (29,1) 宝箱 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch21x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　FLOOR_17 × 599、WALL × 223、LAKE × 89、CHEST × 6、STAIRS × 6、BRIDGE × 4、THRONE × 1。

**红方 45 人**　佣兵×9、狙击手×9、德鲁伊×6、勇者×6、萨满×5、重甲兵×4、将军×4、狂战士×1、弓手×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 15 | 德鲁伊×4、勇者×3、佣兵×3、狙击手×2、萨满×1、狂战士×1、弓手×1 |
| 东北 | 13 | 德鲁伊×2、狙击手×2、佣兵×2、重甲兵×2、将军×2、萨满×2、勇者×1 |
| 西南 | 9 | 狙击手×3、佣兵×2、勇者×1、重甲兵×1、将军×1、萨满×1 |
| 东南 | 8 | 狙击手×2、佣兵×2、重甲兵×1、将军×1、勇者×1、萨满×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 调用 AddChapter21xStepTraps / 调用 Chapter21x_ChooseTrappedChests / 部署出击队 / 检查 IsMeladyBlueDeployed / 检查 IsZeissBlueDeployed | — |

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
| (3,1) 宝箱 | 含分支 · 获得 ELIXIR / 红1 龙人×1 (3,0) | — |
| (6,1) 宝箱 | 含分支 · 获得 ELIXIR / 红1 龙人×1 (6,0) | — |
| (14,12) 宝箱 | 含分支 · 获得 ELIXIR / 红1 龙人×1 (14,11) | — |
| (16,12) 宝箱 | 含分支 · 获得 ELIXIR / 红1 龙人×1 (16,11) | — |
| (25,1) 宝箱 | 含分支 · 获得 ELIXIR / 红1 龙人×1 (25,0) | — |
| (29,1) 宝箱 | 含分支 · 获得 ELIXIR / 红1 龙人×1 (29,0) | — |
| (15,1) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter21x.c](../../../../gameinfo/chapterinfo/event_scripts/chapter21x.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch21x.c](../../../../gameinfo/chapterinfo/events/ch21x.c)

底图 `MapTsa_Ch21x`，地形 `MapAsset04_TsaConf`，变化表 `MapChange_Ch21x`。

</details>

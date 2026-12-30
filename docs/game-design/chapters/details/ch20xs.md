# 第 20XS 章 · 六处候选据点

[章节总览](../README.md) · `CHAPTER_20X_S` · 29×29

**目标**　找出真据点并制压 (3,10)、(8,14)、(3,24)、(12,26)、(17,8)、(21,15)

**去向**　21

**玩法重点**　让侦察、护送罗伊和猜错后的处理成为三个独立任务。

![我方推进、敌军部署与关键登场点](../images/ch20xs-play.png)

[放大玩法图](../images/ch20xs-play.png) · [地形白模](../images/ch20xs-grid.png) · [无标记底图](../images/ch20xs-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 罗伊试据点**　从东北就近尝试候选点。图上的路线只是一种检查顺序，开场才决定真据点。

**紫红线 · 两翼先探路**　西北队清西侧，东南队接应南侧。先扫清据点附近的弓骑，给罗伊准备下一次转场。

**猜错先清援军**　假目标会引出敌人。让护卫贴近后再试，猜错就先处理新敌军，别让罗伊单独赶路。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset13_Img` · `MapAsset13_TsaConf` |
| 部署基数 | 蓝方 14 位，红方 34 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 东北 (25,2) 离两处候选点较近。
- 西北 (0,1) 和东南 (23,26) 的分队可先清外围。
- 六个候选点分布在不同方向，最后一次试探仍需要罗伊抵达。

## 节奏与取舍

开场决定真点，试错带来守军。若连续误判，积累的威胁取决于有没有先处理上一批敌人。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | 假据点 | 敌军 | (1,8) (1,10) (2,12) (5,8) (5,10) (4,12) (6,12) (6,13) (7,15) (10,13) (10,11) (1,22) (1,24) (2,26) (5,22) (5,24) (4,26) (10,24) (10,26) (11,28) (14,24) (14,26) (13,28) (15,6) (15,8) (16,10) (19,6) (19,8) (18,10) (19,13) (19,15) (20,17) (23,14) (22,17) |

## 我方出发位置

**出击位**　罗伊 (25,2) (0,1) (23,26) (23,2) (0,3) (25,4) (22,25) (1,2) (25,0) (22,27) (1,0) (24,27) (23,4) (27,0)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　用同一路线分别测试首个据点命中和最后才命中，记录罗伊空走回合、错误波次与治疗消耗。
2. **设计取舍**　是否需要给玩家逐步排除候选点的线索？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_086854A0 | 14 |
| U02 | 初始表 | Unk_08685590 | 34 |
| U03 | (3,10) 制压 | Unk_086857C0 | 3 |
| U04 | (3,10) 制压 | Unk_08685800 | 3 |
| U05 | (8,14) 制压 | Unk_08685840 | 3 |
| U06 | (8,14) 制压 | Unk_08685880 | 2 |
| U07 | (3,24) 制压 | Unk_086858B0 | 3 |
| U08 | (3,24) 制压 | Unk_086858F0 | 3 |
| U09 | (12,26) 制压 | Unk_08685930 | 3 |
| U10 | (12,26) 制压 | Unk_08685970 | 3 |
| U11 | (17,8) 制压 | Unk_086859B0 | 3 |
| U12 | (17,8) 制压 | Unk_086859F0 | 3 |
| U13 | (21,15) 制压 | Unk_08685A30 | 3 |
| U14 | (21,15) 制压 | Unk_08685A70 | 2 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 7 | (25,2) | (25,2) | RAPIER, IRONSWORD, DOORKEY, ARMORSLAYER | 0 |
| U01-2 | MARCUS | 圣骑士 6 | (0,1) | (0,1) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | ALEN | 骑士 8 | (23,26) | (23,26) | IRONSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-4 | LANCE | 骑士 5 | (23,2) | (23,2) | IRONSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-5 | BORS | 重甲兵 10 | (0,3) | (0,3) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-6 | RUTGER | 剑士 6 | (25,4) | (25,4) | KILLINGEDGE | 0 |
| U01-7 | ASTOLFO | 盗贼 10 | (22,25) | (22,25) | LOCKPICK, IRONSWORD | 0 |
| U01-8 | BARTHE | 重甲兵 15 | (1,2) | (1,2) | STEELLANCE | 0 |
| U01-9 | CHAD | 盗贼 10 | (25,0) | (25,0) | LOCKPICK, IRONSWORD | 0 |
| U01-10 | GWENDOLYN | 重甲兵 6 | (22,27) | (22,27) | STEELLANCE | 0 |
| U01-11 | CHAD | 盗贼 10 | (1,0) | (1,0) | IRONSWORD, LOCKPICK | 0 |
| U01-12 | CECILIA | 女武神 6 | (24,27) | (24,27) | MENDSTAFF, ELFIRE | 0 |
| U01-13 | MERLINUS | 输送队 1 | (23,4) | (23,4) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |
| U01-14 | SUE | 游牧民 6 | (27,0) | (27,0) | SHORTBOW | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_BE | 游牧骑兵 8 | (17,8) | (17,8) | SHORTBOW, SILVERSWORD | 03, 03, 0x02, 0x20 |
| U02-2 | UNKNOWN_BF | 德鲁伊 7 | (21,15) | (21,15) | FENRIR, BERSERKSTAFF | 03, 03, 0x0A, 0x20 |
| U02-3 | UNKNOWN_C0 | 游牧骑兵 8 | (3,10) | (3,10) | SHORTBOW, LANCEREAVER | 03, 03, 0x0A, 0x20 |
| U02-4 | UNKNOWN_C1 | 德鲁伊 7 | (8,14) | (8,14) | FENRIR, SLEEPSTAFF | 03, 03, 0x0A, 0x20 |
| U02-5 | UNKNOWN_C2 | 游牧骑兵 8 | (3,24) | (3,24) | SHORTBOW, KILLINGEDGE | 03, 03, 0x0A, 0x20 |
| U02-6 | UNKNOWN_C3 | 德鲁伊 7 | (12,26) | (12,26) | NOSFERATU, SILENCESTAFF | 03, 03, 0x0A, 0x20 |
| U02-7 | UNKNOWN_BC | 游牧民 20 | (14,1) | (14,1) | SHORTBOW | 00, 00, 0x0A, 0x00 |
| U02-8 | UNKNOWN_BC | 游牧骑兵 7 | (11,1) | (11,1) | SHORTBOW, STEELSWORD | 00, 03, 0x0A, 0x00 |
| U02-9 | UNKNOWN_BC | 游牧民 20 | (9,1) | (9,1) | SHORTBOW | 00, 00, 0x0A, 0x00 |
| U02-10 | UNKNOWN_BC | 萨满 19 | (7,1) | (7,1) | FLUX, VULNERARY | 00, 03, 0x0A, 0x00 |
| U02-11 | UNKNOWN_BC | 游牧民 20 | (7,9) | (7,9) | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| U02-12 | UNKNOWN_BC | 游牧民 18 | (9,9) | (9,9) | SHORTBOW | 00, 03, 0x2A, 0x00 |
| U02-13 | UNKNOWN_BC | 游牧骑兵 6 | (8,10) | (8,10) | SHORTBOW, STEELSWORD | 00, 03, 0x0A, 0x00 |
| U02-14 | UNKNOWN_BC | 游牧民 19 | (8,11) | (8,11) | SHORTBOW | 00, 03, 0x2A, 0x00 |
| U02-15 | UNKNOWN_BC | 游牧民 20 | (1,13) | (1,13) | SHORTBOW, VULNERARY | 00, 00, 0x2A, 0x00 |
| U02-16 | UNKNOWN_BC | 游牧民 18 | (3,13) | (3,13) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U02-17 | UNKNOWN_BC | 游牧骑兵 6 | (2,14) | (2,14) | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-18 | UNKNOWN_BC | 游牧民 19 | (2,15) | (2,15) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U02-19 | UNKNOWN_BC | 游牧民 19 | (7,25) | (7,25) | SHORTBOW, VULNERARY | 00, 00, 0x2A, 0x00 |
| U02-20 | UNKNOWN_BC | 游牧民 19 | (9,25) | (9,25) | SHORTBOW | 00, 03, 0x2A, 0x00 |
| U02-21 | UNKNOWN_BC | 游牧骑兵 6 | (8,26) | (8,26) | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-22 | UNKNOWN_BC | 游牧民 19 | (2,19) | (2,19) | SHORTBOW, VULNERARY | 00, 00, 0x2A, 0x00 |
| U02-23 | UNKNOWN_BC | 游牧民 19 | (4,19) | (4,19) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U02-24 | UNKNOWN_BC | 游牧骑兵 6 | (3,20) | (3,20) | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-25 | UNKNOWN_BC | 游牧民 18 | (16,10) | (16,10) | SHORTBOW, VULNERARY | 00, 06, 0x2A, 0x00 |
| U02-26 | UNKNOWN_BC | 游牧民 19 | (17,12) | (17,12) | SHORTBOW | 00, 06, 0x2A, 0x00 |
| U02-27 | UNKNOWN_BC | 游牧骑兵 6 | (18,11) | (18,11) | SHORTBOW, STEELSWORD | 00, 06, 0x0A, 0x00 |
| U02-28 | UNKNOWN_BC | 游牧民 19 | (19,10) | (19,10) | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| U02-29 | UNKNOWN_BC | 游牧骑兵 7 | (20,11) | (20,11) | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-30 | UNKNOWN_BD | 龙骑士 18 | (13,17) | (13,17) | STEELLANCE, JAVELIN | 00, 06, 0x0A, 0x00 |
| U02-31 | UNKNOWN_BD | 龙骑将 9 | (14,19) | (14,19) | SILVERLANCE | 00, 06, 0x0A, 0x00 |
| U02-32 | UNKNOWN_BD | 龙骑士 18 | (27,17) | (27,17) | AXEREAVER, JAVELIN | 00, 00, 0x0A, 0x00 |
| U02-33 | UNKNOWN_BD | 龙骑士 18 | (27,13) | (27,13) | STEELLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U02-34 | UNKNOWN_BD | 龙骑将 9 | (27,15) | (27,15) | SILVERLANCE | 00, 00, 0x0A, 0x00 |
| U03-1 | UNKNOWN_BC | 剑士 19 | (2,10) | (1,8) | STEELSWORD | 00, 03, 0x0A, 0x00 |
| U03-2 | UNKNOWN_BC | 剑士 19 | (2,10) | (1,10) | STEELSWORD, VULNERARY | 00, 03, 0x0A, 0x00 |
| U03-3 | UNKNOWN_BC | 萨满 18 | (2,10) | (2,12) | FLUX | 00, 03, 0x0A, 0x00 |
| U04-1 | UNKNOWN_BC | 萨满 18 | (4,10) | (5,8) | NOSFERATU | 00, 03, 0x0A, 0x00 |
| U04-2 | UNKNOWN_BC | 游牧民 19 | (4,10) | (5,10) | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| U04-3 | UNKNOWN_BC | 游牧民 18 | (4,10) | (4,12) | SHORTBOW | 00, 03, 0x2A, 0x00 |
| U05-1 | UNKNOWN_BC | 剑士 19 | (7,14) | (6,12) | STEELSWORD | 00, 03, 0x0A, 0x00 |
| U05-2 | UNKNOWN_BC | 剑士 19 | (7,14) | (6,13) | STEELSWORD, VULNERARY | 00, 03, 0x0A, 0x00 |
| U05-3 | UNKNOWN_BC | 萨满 18 | (7,14) | (7,15) | FLUX | 00, 03, 0x0A, 0x00 |
| U06-1 | UNKNOWN_BC | 游牧民 19 | (9,12) | (10,13) | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| U06-2 | UNKNOWN_BC | 游牧民 18 | (9,12) | (10,11) | SHORTBOW | 00, 03, 0x2A, 0x00 |
| U07-1 | UNKNOWN_BC | 剑士 19 | (2,24) | (1,22) | STEELSWORD | 00, 03, 0x0A, 0x00 |
| U07-2 | UNKNOWN_BC | 剑士 19 | (2,24) | (1,24) | STEELSWORD, VULNERARY | 00, 03, 0x0A, 0x00 |
| U07-3 | UNKNOWN_BC | 萨满 18 | (2,24) | (2,26) | FLUX | 00, 03, 0x0A, 0x00 |
| U08-1 | UNKNOWN_BC | 萨满 18 | (4,24) | (5,22) | NOSFERATU | 00, 03, 0x0A, 0x00 |
| U08-2 | UNKNOWN_BC | 游牧民 19 | (4,24) | (5,24) | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| U08-3 | UNKNOWN_BC | 游牧民 19 | (4,24) | (4,26) | SHORTBOW | 00, 03, 0x2A, 0x00 |
| U09-1 | UNKNOWN_BC | 剑士 19 | (11,26) | (10,24) | STEELSWORD | 00, 03, 0x0A, 0x00 |
| U09-2 | UNKNOWN_BC | 剑士 19 | (11,26) | (10,26) | STEELSWORD, VULNERARY | 00, 03, 0x0A, 0x00 |
| U09-3 | UNKNOWN_BC | 萨满 18 | (11,26) | (11,28) | FLUX | 00, 03, 0x0A, 0x00 |
| U10-1 | UNKNOWN_BC | 萨满 18 | (13,26) | (14,24) | NOSFERATU | 00, 03, 0x0A, 0x00 |
| U10-2 | UNKNOWN_BC | 游牧民 19 | (13,26) | (14,26) | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| U10-3 | UNKNOWN_BC | 游牧民 19 | (13,26) | (13,28) | SHORTBOW | 00, 03, 0x2A, 0x00 |
| U11-1 | UNKNOWN_BC | 剑士 19 | (16,8) | (15,6) | STEELSWORD | 00, 03, 0x0A, 0x00 |
| U11-2 | UNKNOWN_BC | 剑士 19 | (16,8) | (15,8) | STEELSWORD, VULNERARY | 00, 03, 0x0A, 0x00 |
| U11-3 | UNKNOWN_BC | 萨满 18 | (16,8) | (16,10) | FLUX | 00, 03, 0x0A, 0x00 |
| U12-1 | UNKNOWN_BC | 萨满 18 | (20,8) | (19,6) | NOSFERATU | 00, 03, 0x0A, 0x00 |
| U12-2 | UNKNOWN_BC | 游牧民 19 | (18,7) | (19,8) | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |
| U12-3 | UNKNOWN_BC | 游牧民 19 | (20,7) | (18,10) | SHORTBOW | 00, 03, 0x2A, 0x00 |
| U13-1 | UNKNOWN_BC | 剑士 19 | (20,15) | (19,13) | STEELSWORD | 00, 03, 0x0A, 0x00 |
| U13-2 | UNKNOWN_BC | 剑士 19 | (20,15) | (19,15) | STEELSWORD, VULNERARY | 00, 03, 0x0A, 0x00 |
| U13-3 | UNKNOWN_BC | 萨满 18 | (20,15) | (20,17) | FLUX | 00, 03, 0x0A, 0x00 |
| U14-1 | UNKNOWN_BC | 萨满 18 | (24,15) | (23,14) | NOSFERATU | 00, 03, 0x2A, 0x00 |
| U14-2 | UNKNOWN_BC | 游牧民 19 | (22,15) | (22,17) | SHORTBOW, VULNERARY | 00, 03, 0x2A, 0x00 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch20xs-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 561、RIVER × 149、TILE_2C × 48、PEAK × 41、FOREST × 26、BRIDGE × 7、GATE_0B × 6、MOUNTAIN × 3。

**红方 34 人**　游牧民×15、游牧骑兵×10、德鲁伊×3、龙骑士×3、龙骑将×2、萨满×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 13 | 游牧民×7、游牧骑兵×4、德鲁伊×1、萨满×1 |
| 东北 | 7 | 游牧骑兵×3、游牧民×3、龙骑士×1 |
| 西南 | 11 | 游牧民×5、游牧骑兵×3、德鲁伊×1、龙骑士×1、龙骑将×1 |
| 东南 | 3 | 德鲁伊×1、龙骑士×1、龙骑将×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 调用 Chapter20xS_ChooseRealSeizeTile / 部署出击队 / 检查 IsSinBlueDeployed / 检查 IsDayanBlueDeployed / 检查 IsSueBlueDeployed | — |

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
| (3,10) 制压 | 含分支 · 置位 FLAG_3 / 红3 剑士×2、萨满×1 (1,8) (1,10) (2,12) / 红3 游牧民×2、萨满×1 (5,8) (5,10) (4,12) | FLAG_CHAPTER20XS_4 |
| (8,14) 制压 | 含分支 · 置位 FLAG_3 / 红3 剑士×2、萨满×1 (6,12) (6,13) (7,15) / 红2 游牧民×2 (10,13) (10,11) | FLAG_CHAPTER20XS_5 |
| (3,24) 制压 | 含分支 · 置位 FLAG_3 / 红3 剑士×2、萨满×1 (1,22) (1,24) (2,26) / 红3 游牧民×2、萨满×1 (5,22) (5,24) (4,26) | FLAG_CHAPTER20XS_6 |
| (12,26) 制压 | 含分支 · 置位 FLAG_3 / 红3 剑士×2、萨满×1 (10,24) (10,26) (11,28) / 红3 游牧民×2、萨满×1 (14,24) (14,26) (13,28) | FLAG_CHAPTER20XS_7 |
| (17,8) 制压 | 含分支 · 置位 FLAG_3 / 红3 剑士×2、萨满×1 (15,6) (15,8) (16,10) / 红3 游牧民×2、萨满×1 (19,6) (19,8) (18,10) | FLAG_CHAPTER20XS_8 |
| (21,15) 制压 | 含分支 · 置位 FLAG_3 / 红3 剑士×2、萨满×1 (19,13) (19,15) (20,17) / 红2 萨满×1、游牧民×1 (23,14) (22,17) | FLAG_CHAPTER20XS_9 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter20x_s.c](../../../../gameinfo/chapterinfo/event_scripts/chapter20x_s.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch20bx.c](../../../../gameinfo/chapterinfo/events/ch20bx.c)

底图 `MapTsa_Ch20dx`，地形 `MapAsset13_TsaConf`，变化表 `无`。

</details>

# 第 20S 章 · 暗室内寻人

[章节总览](../README.md) · `CHAPTER_20_S` · 32×26 · 初始视距 9

**目标**　制压 (15,2)

**去向**　25 回合内且苏、辛、日安均为蓝军 → 20XS，否则 21

**玩法重点**　让早期接应影响后续拿宝和赶外传的可用人手。

![我方推进、敌军部署与关键登场点](../images/ch20s-play.png)

[放大玩法图](../images/ch20s-play.png) · [地形白模](../images/ch20s-grid.png) · [无标记底图](../images/ch20s-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 接应日安**　苏或辛先留在起点附近，T2 日安出现后尽快接触。带侦察者护送罗伊沿中路北上。

**紫红线 · 东翼开锁**　开锁队带抗魔护卫先拿东侧近箱，再深入东北角。T10 后注意盗贼动向。

**守住外传**　主队提前清出王座周围，确保苏、辛、日安三人都在蓝方，最迟 T25 制压。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，初始视距 9 |
| 图集与配置 | `MapAsset14_Img` · `MapAsset14_TsaConf` |
| 部署基数 | 蓝方 13 位，红方 33 人，绿方 0 人 |
| 开场另行调用 | 蓝 NIIME (13,24)。按脚本分支取用。 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 南端 (15,24) 靠近日安出场位置。
- 东北宝库 (24,5) 一带远离中央走廊。
- 北端 (15,2) 制压时要检查三人状态，单纯抵达没有解决护送任务。

## 节奏与取舍

T2 绿方日安接近，T10 与 T12 盗贼先后出现。T26 起点附近的骑射队会追上掉队者，外传也已错过。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T2 | 友军 | (14,22) |
| B | T10 | 敌军 | (15,9) |
| C | T12 | 敌军 | (15,8) |
| D | T26 | 敌军 | (14,23) (15,23) (15,24) (14,24) |

## 我方出发位置

**出击位**　罗伊 (15,24) (15,23) (14,24) (15,25) (13,23) (16,23) (13,22) (16,22) (14,23) (16,24) (13,25) (16,25) (14,25)

**开场另行加载**　NIIME (13,24)。具体位置还会受演出、剧情条件和队伍状态影响。

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　比较苏或辛留下接人和罗伊自己接人，记录 T10 时有多少人已到东侧宝库。
2. **设计取舍**　是否要让玩家在进宝库前就知道三名角色都必须保全？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_08683DA4 | 13 |
| U02 | 初始表 | Unk_08683EF4 | 33 |
| U03 | T1 蓝 | Unk_08683E84 | 1 |
| U04 | T2 绿 | Unk_08683ED4 | 1 |
| U05 | T10 红 | Unk_08684114 | 1 |
| U06 | T12 红 | Unk_08684134 | 1 |
| U07 | T26 蓝 | Unk_08684154 | 4 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 20 | (15,24) | (15,24) | RAPIER, IRONSWORD, DOORKEY, ARMORSLAYER | 0 |
| U01-2 | MARCUS | 圣骑士 16 | (15,23) | (15,23) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | ALEN | 骑士 20 | (14,24) | (14,24) | IRONSWORD, IRONLANCE, JAVELIN, KILLERLANCE | 0 |
| U01-4 | CECILIA | 女武神 8 | (15,25) | (15,25) | ELFIRE, THUNDER, HEALSTAFF, VULNERARY | 0 |
| U01-5 | BORS | 重甲兵 18 | (13,23) | (13,23) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-6 | WOLT | 弓手 20 | (16,23) | (16,23) | IRONBOW, STEELBOW, SILVERBOW, LONGBOW | 0 |
| U01-7 | DIECK | 勇者 8 | (13,22) | (13,22) | BRAVEAXE, IRONSWORD, IRONBLADE, STEELSWORD | 0 |
| U01-8 | WARD | 战士 19 | (16,22) | (16,22) | IRONAXE, HANDAXE, SILVERAXE, KILLERAXE | 0 |
| U01-9 | CHAD | 盗贼 20 | (14,23) | (14,23) | IRONSWORD, LOCKPICK | 0 |
| U01-10 | FIR | 剑士 20 | (16,24) | (16,24) | WODAO, IRONSWORD, LIGHTBRAND | 0 |
| U01-11 | SUE | 游牧民 20 | (13,25) | (13,25) | SHORTBOW, IRONBOW, SILVERBOW, VULNERARY | 0 |
| U01-12 | ZEISS | 龙骑士 20 | (16,25) | (16,25) | BRAVELANCE, STEELLANCE, JAVELIN, IRONLANCE | 0 |
| U01-13 | MERLINUS | 输送队 1 | (14,25) | (14,25) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |
| U03-1 | NIIME | 德鲁伊 18 | (13,24) | (13,24) | FLUX, ECLIPSE, PHYSICSTAFF, HEALSTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_61 | 将军 10 | (15,2) | (15,2) | SPEAR, REDGEM | 03, 03, 0x00, 0x20 |
| U02-2 | UNKNOWN_AD | 重甲兵 20 | (12,5) | (12,5) | STEELLANCE, JAVELIN | 00, 06, 0x09, 0x00 |
| U02-3 | UNKNOWN_AD | 重甲兵 20 | (15,5) | (15,5) | AXEREAVER | 00, 06, 0x01, 0x00 |
| U02-4 | UNKNOWN_AD | 重甲兵 20 | (18,5) | (18,5) | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| U02-5 | UNKNOWN_AD | 贤者 8 | (8,10) | (8,10) | BOLTING | 00, 00, 0x01, 0x00 |
| U02-6 | UNKNOWN_AD | 贤者 8 | (21,10) | (21,10) | BOLTING | 00, 00, 0x09, 0x00 |
| U02-7 | UNKNOWN_AD | 贤者 7 | (4,19) | (4,19) | AIRCALIBUR, PHYSICSTAFF, REDGEM | 0E, 03, 0x29, 0x00 |
| U02-8 | UNKNOWN_AD | 贤者 5 | (26,19) | (26,19) | ELFIRE, PHYSICSTAFF, BERSERKSTAFF | 00, 00, 0x09, 0x00 |
| U02-9 | UNKNOWN_AD | 贤者 4 | (15,7) | (15,7) | AIRCALIBUR | 0E, 03, 0x29, 0x00 |
| U02-10 | UNKNOWN_AD | 贤者 2 | (15,9) | (15,9) | ELFIRE | 00, 03, 0x09, 0x00 |
| U02-11 | UNKNOWN_AD | 魔法师 18 | (6,9) | (6,9) | ELFIRE | 00, 06, 0x09, 0x00 |
| U02-12 | UNKNOWN_AD | 魔法师 18 | (6,13) | (6,13) | AIRCALIBUR | 00, 06, 0x09, 0x00 |
| U02-13 | UNKNOWN_AE | 剑圣 8 | (7,5) | (7,5) | SILVERSWORD | 00, 06, 0x09, 0x00 |
| U02-14 | UNKNOWN_AE | 剑圣 8 | (21,5) | (21,5) | WODAO | 00, 03, 0x01, 0x00 |
| U02-15 | UNKNOWN_AE | 剑圣 8 | (4,14) | (4,14) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U02-16 | UNKNOWN_AE | 剑圣 8 | (22,15) | (22,15) | STEELSWORD | 00, 03, 0x01, 0x00 |
| U02-17 | UNKNOWN_AE | 剑士 17 | (20,15) | (20,15) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U02-18 | UNKNOWN_AE | 剑士 17 | (5,7) | (5,7) | LANCEREAVER | 00, 06, 0x09, 0x00 |
| U02-19 | UNKNOWN_AE | 剑士 17 | (25,7) | (25,7) | KILLINGEDGE | 00, 06, 0x09, 0x00 |
| U02-20 | UNKNOWN_AD | 勇士 8 | (5,11) | (5,11) | KILLERAXE | 00, 03, 0x01, 0x00 |
| U02-21 | UNKNOWN_AD | 勇士 8 | (26,14) | (26,14) | SILVERAXE | 00, 09, 0x01, 0x00 |
| U02-22 | UNKNOWN_AE | 剑士 16 | (6,15) | (6,15) | STEELSWORD | 00, 03, 0x09, 0x00 |
| U02-23 | UNKNOWN_AE | 剑士 16 | (25,15) | (25,15) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U02-24 | UNKNOWN_AD | 勇士 3 | (14,16) | (14,16) | STEELAXE | 00, 00, 0x01, 0x00 |
| U02-25 | UNKNOWN_AD | 勇士 3 | (15,16) | (15,16) | SWORDREAVER | 00, 00, 0x01, 0x00 |
| U02-26 | UNKNOWN_AD | 战士 18 | (11,16) | (11,16) | SWORDREAVER | 00, 00, 0x09, 0x00 |
| U02-27 | UNKNOWN_AD | 战士 18 | (18,16) | (18,16) | HALBERD | 00, 00, 0x09, 0x00 |
| U02-28 | UNKNOWN_AD | 战士 18 | (13,18) | (13,18) | STEELAXE | 00, 00, 0x09, 0x00 |
| U02-29 | UNKNOWN_AD | 战士 18 | (16,18) | (16,18) | STEELAXE | 00, 00, 0x09, 0x00 |
| U02-30 | UNKNOWN_AD | 狙击手 8 | (0,12) | (0,12) | STEELBOW, ORIONSBOLT | 00, 00, 0x29, 0x00 |
| U02-31 | UNKNOWN_AD | 狙击手 8 | (29,12) | (29,12) | STEELBOW | 00, 00, 0x29, 0x00 |
| U02-32 | UNKNOWN_AD | 狙击手 8 | (7,0) | (7,0) | LONGBOW | 00, 00, 0x29, 0x00 |
| U02-33 | UNKNOWN_AD | 狙击手 8 | (23,0) | (23,0) | LONGBOW | 00, 00, 0x29, 0x00 |
| U05-1 | CATH | 盗贼 5 | (15,8) | (15,9) | IRONSWORD, LOCKPICK, VULNERARY | 06, 05, 0x1B, 0x00 |
| U06-1 | UNKNOWN_AF | 盗贼 20 | (15,8) | (15,8) | IRONSWORD, LOCKPICK | 06, 05, 0x18, 0x00 |
| U07-1 | UNKNOWN_BE | 游牧骑兵 8 | (14,25) | (14,23) | SHORTBOW | 00, 00, 0x02, 0x20 |
| U07-2 | UNKNOWN_BF | 德鲁伊 7 | (15,25) | (15,23) | FENRIR | 00, 00, 0x0A, 0x00 |
| U07-3 | UNKNOWN_C0 | 游牧骑兵 8 | (15,25) | (15,24) | SHORTBOW | 00, 00, 0x0A, 0x00 |
| U07-4 | UNKNOWN_C1 | 德鲁伊 7 | (14,25) | (14,24) | FENRIR | 00, 00, 0x0A, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U04-1 | DAYAN_ALT | 游牧骑兵 12 | (14,25) | (14,22) | SHORTBOW, STEELSWORD | 0 |

</details>

<details>
<summary>地图变化 · 12 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (10,3) | 2×3 | (10,4) 门 |
| 1 | (20,5) | 2×2 | (20,5) 门 |
| 2 | (25,11) | 1×2 | (25,11) 门 |
| 3 | (23,14) | 2×3 | (23,15) 门 |
| 4 | (19,14) | 2×3 | (19,15) 门 |
| 5 | (26,4) | 1×1 | (26,4) 宝箱 |
| 6 | (24,5) | 1×1 | (24,5) 宝箱 |
| 7 | (22,6) | 1×1 | (22,6) 宝箱 |
| 8 | (26,6) | 1×1 | (26,6) 宝箱 |
| 9 | (24,8) | 1×1 | (24,8) 宝箱 |
| 10 | (26,9) | 1×1 | (26,9) 宝箱 |
| 11 | (10,6) | 2×2 | — |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch20s-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　WALL × 351、PLAINS × 260、FLOOR_17 × 201、CHEST × 6、DOOR × 5、PILLAR × 4、KILLERBALLISTA × 2、THRONE × 1、WALL_BREAKABLE × 1、STAIRS × 1。

**红方 33 人**　贤者×6、剑士×5、剑圣×4、勇士×4、战士×4、狙击手×4、重甲兵×3、魔法师×2、将军×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 12 | 贤者×3、重甲兵×2、狙击手×2、将军×1、魔法师×1、剑圣×1、剑士×1、勇士×1 |
| 东北 | 6 | 狙击手×2、重甲兵×1、贤者×1、剑圣×1、剑士×1 |
| 西南 | 8 | 勇士×2、战士×2、贤者×1、魔法师×1、剑圣×1、剑士×1 |
| 东南 | 7 | 剑士×2、战士×2、贤者×1、剑圣×1、勇士×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 含分支 · 置位 FLAG_CHAPTER20S_10 / 置位 FLAG_CHAPTER20S_8 / 置位 FLAG_CHAPTER20S_9 / 部署出击队 / 蓝1 NIIME (13,24) | — |
| T2 绿 | 绿1 DAYAN_ALT (14,22) | — |
| T10 红 | 含分支 · 红1 盗贼×1 (15,9) | — |
| T12 红 | 红1 盗贼×1 (15,8) | — |
| T26 蓝 | 红4 游牧骑兵×2、德鲁伊×2 (14,23) (15,23) (15,24) (14,24) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| ROY → DAYAN | 转阵营 DAYAN,BLUE | FLAG_CHAPTER20S_5 |
| SUE → DAYAN | 转阵营 DAYAN,BLUE | FLAG_CHAPTER20S_5 |
| SIN → DAYAN | 转阵营 DAYAN,BLUE | FLAG_CHAPTER20S_5 |
| ROY → CATH | 含分支 · AI CATH,AI_A_06,AI_B_0C,0 / 置位 FLAG_103 / 置位 FLAG_104 / 转阵营 CATH,BLUE / 置位 FLAG_105 | FLAG_CHAPTER20S_10 |
| SUE → DAYAN | 见关联事件文件 | FLAG_CHAPTER20S_8 |
| DAYAN → SUE | 见关联事件文件 | FLAG_CHAPTER20S_8 |
| SIN → DAYAN | 见关联事件文件 | FLAG_CHAPTER20S_9 |
| DAYAN → SIN | 见关联事件文件 | FLAG_CHAPTER20S_9 |

</details>

<details>
<summary>地图交互</summary>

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

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter20_s.c](../../../../gameinfo/chapterinfo/event_scripts/chapter20_s.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch20b.c](../../../../gameinfo/chapterinfo/events/ch20b.c)

底图 `MapTsa_Ch20d`，地形 `MapAsset14_TsaConf`，变化表 `MapChange_Ch20d`。

</details>

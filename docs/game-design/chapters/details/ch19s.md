# 第 19S 章 · 北门前的混合火力

[章节总览](../README.md) · `CHAPTER_19_S` · 32×32

**目标**　制压 (16,1)

**去向**　20S

**玩法重点**　考验两支纵队能否在北门前互相接替。

![我方推进、敌军部署与关键登场点](../images/ch19s-play.png)

[放大玩法图](../images/ch19s-play.png) · [地形白模](../images/ch19s-grid.png) · [无标记底图](../images/ch19s-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 右队压北门**　罗伊沿右侧向北，先拆能从侧面射击的游牧民，再靠近中部村庄。

**紫红线 · 左队巡村**　左队沿西侧街巷向北访问，安排一名能反击飞龙的护卫守住开锁与治疗单位。

**合兵穿城**　T8 起注意多方向增援。两队在北门外靠拢，避免排成一列承受远程攻击。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset13_Img` · `MapAsset13b_TsaConf` |
| 部署基数 | 蓝方 15 位，红方 44 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 南部两个出发簇相隔数列。
- 西侧 (6,5) 和东侧 (26,3) 的村庄让两队继续分散。
- 北门 (16,1) 位于中间，先到的一翼会暴露侧面。

## 节奏与取舍

T8 西南与东面均有部队出现。T10、15、20 东面再来飞龙，另一侧也有周期波次，收队过早会放空村庄。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T15 | 敌军 | (6,4) (27,3) (12,11) (17,11) |
| B | T8、T10、T15、T20 | 敌军 | (31,20) (31,23) |
| C | T8 | 敌军 | (31,22) (31,21) (3,31) (1,31) |
| D | T8、T13、T18、T23 | 敌军 | (2,31) (4,31) |

## 我方出发位置

**出击位**　罗伊 (20,31) (19,30) (21,30) (18,29) (20,29) (22,29) (11,30) (10,29) (10,31) (12,29) (12,31) (22,31) (9,30) (23,30) (18,31)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　改变第一支队伍转向北门的时间，记录 T15 时东西侧各有多少可反击远程的单位。
2. **设计取舍**　两侧村庄是否都值得让主队暂缓攻门？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_086837F0 | 15 |
| U02 | 初始表 | Unk_086838F0 | 44 |
| U03 | T15 红、困难 T17–19 红 | Unk_08683BC0 | 4 |
| U04 | T8 红 | Unk_08683C70 | 4 |
| U05 | T8 红 | Unk_08683CC0 | 4 |
| U06 | T10 红、T15 红、T20 红 | Unk_08683C10 | 2 |
| U07 | T8 红、T13 红、T18 红、T23 红 | Unk_08683C40 | 2 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 20 | (20,31) | (20,31) | RAPIER, IRONSWORD, DOORKEY, SILVERSWORD | 0 |
| U01-2 | MARCUS | 圣骑士 15 | (19,30) | (19,30) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | LANCE | 骑士 20 | (21,30) | (21,30) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-4 | LUGH | 魔法师 20 | (18,29) | (18,29) | FIRE, AIRCALIBUR, ELFIRE, THUNDER | 0 |
| U01-5 | BORS | 重甲兵 17 | (20,29) | (20,29) | IRONLANCE, JAVELIN, SILVERLANCE, CHESTKEY | 0 |
| U01-6 | IGRENE | 狙击手 6 | (22,29) | (22,29) | IRONBOW, SILVERBOW, STEELBOW, KILLERBOW | 0 |
| U01-7 | DIECK | 勇者 7 | (11,30) | (11,30) | BRAVEAXE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-8 | WARD | 战士 18 | (10,29) | (10,29) | IRONAXE, HANDAXE, SILVERAXE, KILLERAXE | 0 |
| U01-9 | CECILIA | 女武神 7 | (10,31) | (10,31) | ELFIRE, TORCHSTAFF, BOLTING, HEALSTAFF | 0 |
| U01-10 | FIR | 剑士 18 | (12,29) | (12,29) | WODAO, IRONSWORD, HEROCREST, STEELSWORD | 0 |
| U01-11 | SUE | 游牧民 20 | (12,31) | (12,31) | SHORTBOW, IRONBOW, LONGBOW, BRAVEBOW | 0 |
| U01-12 | ZEISS | 龙骑士 15 | (22,31) | (22,31) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-13 | SIN | 游牧民 20 | (9,30) | (9,30) | SHORTBOW, IRONBOW, LONGBOW, BRAVEBOW | 0 |
| U01-14 | MELADY | 龙骑士 15 | (23,30) | (23,30) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-15 | MERLINUS | 输送队 1 | (18,31) | (18,31) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_6A | 剑圣 10 | (16,1) | (16,1) | LIGHTBRAND | 03, 03, 0x00, 0x20 |
| U02-2 | UNKNOWN_AB | 剑圣 5 | (13,9) | (13,9) | STEELSWORD | 00, 06, 0x01, 0x00 |
| U02-3 | UNKNOWN_AB | 剑圣 5 | (19,9) | (19,9) | KILLINGEDGE | 00, 06, 0x01, 0x00 |
| U02-4 | UNKNOWN_AB | 贤者 7 | (14,4) | (14,4) | ELFIRE, PHYSICSTAFF, SILENCESTAFF | 0 |
| U02-5 | UNKNOWN_AB | 贤者 6 | (18,4) | (18,4) | AIRCALIBUR, MENDSTAFF, SLEEPSTAFF | 00, 03, 0x28, 0x00 |
| U02-6 | UNKNOWN_AB | 弓手 18 | (20,5) | (20,5) | LONGBOW | 00, 03, 0x2A, 0x00 |
| U02-7 | UNKNOWN_AB | 弓手 18 | (19,6) | (19,6) | LONGBOW | 00, 03, 0x2A, 0x00 |
| U02-8 | UNKNOWN_AB | 弓手 18 | (12,6) | (12,6) | STEELBOW | 00, 00, 0x2A, 0x00 |
| U02-9 | UNKNOWN_AB | 剑士 17 | (8,6) | (8,6) | LANCEREAVER | 00, 00, 0x0A, 0x00 |
| U02-10 | UNKNOWN_AB | 剑士 17 | (24,6) | (24,6) | LANCEREAVER | 00, 00, 0x0A, 0x00 |
| U02-11 | UNKNOWN_AB | 魔法师 18 | (6,2) | (6,2) | AIRCALIBUR | 00, 00, 0x2A, 0x00 |
| U02-12 | UNKNOWN_AB | 魔法师 18 | (28,2) | (28,2) | ELFIRE | 03, 03, 0x02, 0x00 |
| U02-13 | UNKNOWN_AB | 弓手 19 | (9,12) | (9,12) | STEELBOW | 00, 00, 0x2A, 0x00 |
| U02-14 | UNKNOWN_AB | 弓手 19 | (16,13) | (16,13) | STEELBOW | 00, 00, 0x2A, 0x00 |
| U02-15 | UNKNOWN_AB | 剑士 18 | (12,13) | (12,13) | STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-16 | UNKNOWN_AB | 剑士 18 | (19,13) | (19,13) | STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-17 | UNKNOWN_AB | 魔法师 17 | (8,13) | (8,13) | ELFIRE | 00, 00, 0x0A, 0x00 |
| U02-18 | UNKNOWN_AB | 魔法师 17 | (24,13) | (24,13) | AIRCALIBUR | 00, 00, 0x2A, 0x00 |
| U02-19 | UNKNOWN_AB | 游牧骑兵 8 | (12,3) | (12,3) | SHORTBOW, STEELSWORD | 00, 06, 0x09, 0x00 |
| U02-20 | UNKNOWN_AB | 游牧民 19 | (12,4) | (12,4) | SHORTBOW | 00, 06, 0x29, 0x00 |
| U02-21 | UNKNOWN_AB | 游牧骑兵 8 | (20,3) | (20,3) | SHORTBOW, STEELSWORD | 00, 06, 0x29, 0x00 |
| U02-22 | UNKNOWN_AB | 游牧民 18 | (20,4) | (20,4) | SHORTBOW | 00, 06, 0x29, 0x00 |
| U02-23 | UNKNOWN_AB | 游牧骑兵 8 | (16,6) | (16,6) | SHORTBOW, STEELSWORD, ELIXIR | 00, 06, 0x09, 0x00 |
| U02-24 | UNKNOWN_AB | 游牧民 19 | (15,7) | (15,7) | SHORTBOW | 00, 06, 0x29, 0x00 |
| U02-25 | UNKNOWN_AB | 游牧民 18 | (16,7) | (16,7) | SHORTBOW | 00, 06, 0x29, 0x00 |
| U02-26 | UNKNOWN_AB | 游牧民 18 | (17,7) | (17,7) | SHORTBOW | 00, 06, 0x29, 0x00 |
| U02-27 | UNKNOWN_AB | 游牧骑兵 8 | (16,19) | (16,19) | SHORTBOW, STEELSWORD, ELIXIR | 00, 06, 0x09, 0x00 |
| U02-28 | UNKNOWN_AB | 游牧民 19 | (13,21) | (13,21) | SHORTBOW | 00, 06, 0x29, 0x00 |
| U02-29 | UNKNOWN_AB | 游牧民 18 | (16,21) | (16,21) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U02-30 | UNKNOWN_AB | 游牧民 18 | (19,21) | (19,21) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U02-31 | UNKNOWN_AB | 游牧民 17 | (3,28) | (3,28) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U02-32 | UNKNOWN_AB | 游牧民 16 | (1,30) | (1,30) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U02-33 | UNKNOWN_AB | 游牧民 16 | (28,28) | (28,28) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U02-34 | UNKNOWN_AB | 游牧民 17 | (30,30) | (30,30) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U02-35 | UNKNOWN_AC | 龙骑将 7 | (29,8) | (29,8) | SILVERLANCE | 00, 00, 0x09, 0x00 |
| U02-36 | UNKNOWN_AC | 龙骑士 17 | (28,10) | (28,10) | AXEREAVER | 00, 00, 0x09, 0x00 |
| U02-37 | UNKNOWN_AC | 龙骑士 18 | (30,10) | (30,10) | KILLERLANCE | 00, 00, 0x09, 0x00 |
| U02-38 | UNKNOWN_AC | 龙骑士 19 | (28,12) | (28,12) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U02-39 | UNKNOWN_AC | 龙骑士 18 | (30,12) | (30,12) | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| U02-40 | UNKNOWN_AC | 龙骑将 7 | (4,9) | (4,9) | SILVERLANCE | 00, 00, 0x09, 0x00 |
| U02-41 | UNKNOWN_AC | 龙骑士 17 | (3,10) | (3,10) | AXEREAVER | 00, 00, 0x09, 0x00 |
| U02-42 | UNKNOWN_AC | 龙骑士 18 | (6,9) | (6,9) | KILLERLANCE | 00, 00, 0x09, 0x00 |
| U02-43 | UNKNOWN_AC | 龙骑士 19 | (5,10) | (5,10) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U02-44 | UNKNOWN_AC | 龙骑士 18 | (2,9) | (2,9) | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| U03-1 | UNKNOWN_AB | 剑士 18 | (6,4) | (6,4) | ARMORSLAYER | 00, 00, 0x09, 0x00 |
| U03-2 | UNKNOWN_AB | 剑士 18 | (27,3) | (27,3) | LANCEREAVER | 00, 00, 0x09, 0x00 |
| U03-3 | UNKNOWN_AB | 剑士 18 | (12,11) | (12,11) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U03-4 | UNKNOWN_AB | 剑士 18 | (17,11) | (17,11) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U04-1 | UNKNOWN_AC | 龙骑士 17 | (31,20) | (31,20) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U04-2 | UNKNOWN_AC | 龙骑士 17 | (31,23) | (31,23) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U04-3 | UNKNOWN_AC | 龙骑士 17 | (31,22) | (31,22) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U04-4 | UNKNOWN_AC | 龙骑士 17 | (31,21) | (31,21) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U05-1 | UNKNOWN_AB | 游牧民 17 | (2,31) | (2,31) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U05-2 | UNKNOWN_AB | 游牧民 17 | (4,31) | (4,31) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U05-3 | UNKNOWN_AB | 游牧民 17 | (3,31) | (3,31) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U05-4 | UNKNOWN_AB | 游牧民 17 | (1,31) | (1,31) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U06-1 | UNKNOWN_AC | 龙骑士 17 | (31,20) | (31,20) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U06-2 | UNKNOWN_AC | 龙骑士 17 | (31,23) | (31,23) | STEELLANCE | 00, 00, 0x09, 0x00 |
| U07-1 | UNKNOWN_AB | 游牧民 17 | (2,31) | (2,31) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U07-2 | UNKNOWN_AB | 游牧民 17 | (4,31) | (4,31) | SHORTBOW | 00, 00, 0x29, 0x00 |

</details>

<details>
<summary>地图变化 · 16 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (6,4) | 1×2 | (6,5) 访问、(6,4) 破坏 |
| 1 | (10,9) | 1×2 | (10,10) 访问、(10,9) 破坏 |
| 2 | (15,11) | 1×2 | (15,12) 访问、(15,11) 破坏 |
| 3 | (17,9) | 1×2 | (17,10) 访问、(17,9) 破坏 |
| 4 | (26,2) | 1×2 | (26,3) 访问、(26,2) 破坏 |
| 5 | (3,7) | 3×2 | — |
| 6 | (10,4) | 1×2 | — |
| 7 | (14,8) | 1×1 | — |
| 8 | (15,14) | 2×4 | — |
| 9 | (22,4) | 1×2 | — |
| 10 | (27,5) | 3×3 | — |
| 11 | (6,5) | 1×1 | (6,5) 访问 |
| 12 | (10,10) | 1×1 | (10,10) 访问 |
| 13 | (15,12) | 1×1 | (15,12) 访问 |
| 14 | (17,10) | 1×1 | (17,10) 访问 |
| 15 | (26,3) | 1×1 | (26,3) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch19s-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 684、WALL × 104、RIVER × 70、HOUSE × 42、FENCE_19 × 37、FOREST × 27、CLIFF × 18、LAKE × 14、WALL_BREAKABLE × 6、BRIDGE × 6、TILE_2C × 5、VILLAGE × 5、DOOR × 2、VENDOR × 1、ARMORY × 1、GATE_0B × 1、STAIRS × 1。

**红方 44 人**　游牧民×12、龙骑士×8、弓手×5、剑士×4、魔法师×4、游牧骑兵×4、剑圣×3、贤者×2、龙骑将×2

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 16 | 龙骑士×4、弓手×2、剑士×2、魔法师×2、游牧民×2、剑圣×1、贤者×1、游牧骑兵×1、龙骑将×1 |
| 东北 | 20 | 龙骑士×4、弓手×3、游牧民×3、剑圣×2、剑士×2、魔法师×2、游牧骑兵×2、贤者×1、龙骑将×1 |
| 西南 | 3 | 游牧民×3 |
| 东南 | 5 | 游牧民×4、游牧骑兵×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 部署出击队 | — |
| T1 绿 | 见关联事件文件 | — |
| T7 红 | 含分支 | — |
| T8 红 | 含分支 · 红4 龙骑士×4 (31,20) (31,23) (31,22) (31,21) / 红4 游牧民×4 (2,31) (4,31) (3,31) (1,31) | — |
| T8 红 | 红2 游牧民×2 (2,31) (4,31) | — |
| T10 红 | 红2 龙骑士×2 (31,20) (31,23) | — |
| T12 红 | 含分支 · 改格 16,16 | — |
| T13 红 | 含分支 | — |
| T13 红 | 红2 游牧民×2 (2,31) (4,31) | — |
| T15 红 | 含分支 · 红4 剑士×4 (6,4) (27,3) (12,11) (17,11) | — |
| T15 红 | 红2 龙骑士×2 (31,20) (31,23) | — |
| 困难 T17–19 红 | 红4 剑士×4 (6,4) (27,3) (12,11) (17,11) | — |
| T18 红 | 红2 游牧民×2 (2,31) (4,31) | — |
| T20 红 | 红2 龙骑士×2 (31,20) (31,23) | — |
| T23 红 | 红2 游牧民×2 (2,31) (4,31) | — |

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
| SHANNA → THEA | 转阵营 THEA,BLUE | FLAG_CHAPTER19S_5 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (6,5) 访问 | 获得 WYRMSLAYER | — |
| (6,4) 破坏 | — | — |
| (10,10) 访问 | 获得 ENERGYRING | — |
| (10,9) 破坏 | — | — |
| (15,12) 访问 | 获得 GODDESSICON | — |
| (15,11) 破坏 | — | — |
| (17,10) 访问 | 获得 WODAO | — |
| (17,9) 破坏 | — | — |
| (26,3) 访问 | 获得 LONGBOW | — |
| (26,2) 破坏 | — | — |
| (8,1) 武器店 | `ShopItems_Unk_0866AAC4` | — |
| (27,0) 道具店 | `ShopItems_Unk_0866AAE4` | — |
| (16,1) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter19_s.c](../../../../gameinfo/chapterinfo/event_scripts/chapter19_s.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch19b.c](../../../../gameinfo/chapterinfo/events/ch19b.c)

底图 `MapTsa_Ch19d`，地形 `MapAsset13b_TsaConf`，变化表 `MapChange_Ch19d`。

</details>

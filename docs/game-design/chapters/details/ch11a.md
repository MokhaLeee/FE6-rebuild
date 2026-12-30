# 第 11A 章 · 城镇多线接人

[章节总览](../README.md) · `CHAPTER_11_A` · 30×26

**目标**　制压 (27,2)

**去向**　12

**玩法重点**　把三次接应分散到城市的不同角落，考验行动顺序。

![我方推进、敌军部署与关键登场点](../images/ch11a-play.png)

[放大玩法图](../images/ch11a-play.png) · [地形白模](../images/ch11a-grid.png) · [无标记底图](../images/ch11a-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 南下找克莱因**　让克拉莉奈或罗伊提前南下接近 T5 的弓兵队。保护克莱因，后续还要借他接触缇特。

**紫红线 · 舞者走中街**　拉拉姆随护卫穿过中街，T8 接应埃姬多娜。北侧另留人照看 T7 的天马队。

**北上收尾**　用已接应的骑兵保护村庄和友军。让南队先脱离追兵，再合力攻东北城门。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset06_Img` · `MapAsset06_TsaConf` |
| 部署基数 | 蓝方 12 位，红方 22 人，绿方 0 人 |
| 开场另行调用 | 蓝 LARUM (2,7)。按脚本分支取用。 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西北 (5,5) 离缇特近，离克莱因远。
- 东南 (22,24) 需要先派说客赶到。
- 中街 (18,11) 要为拉拉姆让出位置，城门却在东北。

## 节奏与取舍

T5 克莱因、T7 缇特、T8 埃姬多娜先后进入战场。先将克莱因转蓝会改变后续对话，舞者若忙着再动就会落后。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T5 | 敌军 | (22,24) (21,23) (23,23) (21,25) (23,25) |
| B | T6、T12–15 | 敌军 | (26,9) (27,15) |
| C | T7 | 敌军 | (2,1) (1,0) (3,0) |
| D | T7、T10 | 敌军 | (2,2) (3,2) |
| E | T8 | 敌军 | (16,11) (18,12) (20,11) |
| F | T8 | 友军 | (18,11) |
| G | T10 | 敌军 | (3,1) (1,2) (4,2) (5,2) (3,3) |

## 我方出发位置

**出击位**　罗伊 (5,5) (2,3) (4,3) (5,3) (7,3) (3,4) (6,4) (2,5) (4,5) (3,6) (6,6) (5,7)

**开场另行加载**　LARUM (2,7)。具体位置还会受演出、剧情条件和队伍状态影响。

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　对比克拉莉奈南下和罗伊亲自南下，记录 T8 时拉拉姆离中街还有几格。
2. **设计取舍**　保全弓兵和天马小队应当比招募队长多付出几次行动？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_0867CDAC | 12 |
| U02 | 初始表 | Unk_0867CE9C | 22 |
| U03 | T1 蓝 | Unk_0867D2EC | 1 |
| U04 | T1 蓝 | Unk_0867D00C | 1 |
| U05 | T1 蓝 | Unk_0867CE7C | 1 |
| U06 | T1 红 | Unk_0867D30C | 1 |
| U07 | T1 红 | Unk_0867D32C | 1 |
| U08 | T5 红 | Unk_0867D20C | 3 |
| U09 | T5 红 | Unk_0867D24C | 2 |
| U10 | T5 红 | Unk_0867D34C | 1 |
| U11 | T6 红 | Unk_0867D0BC | 2 |
| U12 | T7 红 | Unk_0867D27C | 3 |
| U13 | T7 红 | Unk_0867D2BC | 2 |
| U14 | T8 红 | Unk_0867D13C | 3 |
| U15 | T8 红 | Unk_0867D11C | 1 |
| U16 | T10 红 | Unk_0867D02C | 4 |
| U17 | T10 红 | Unk_0867D07C | 3 |
| U18 | T12–15 红 | Unk_0867D0EC | 2 |
| U19 | 困难 T14 红 | Unk_0867D17C | 4 |
| U20 | 困难 T14 红 | Unk_0867D1CC | 3 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 12 | (5,5) | (5,5) | RAPIER, IRONSWORD, DOORKEY | 0 |
| U01-2 | CLARINE | 神官骑士 13 | (2,3) | (2,3) | HEALSTAFF, UNLOCKSTAFF, RESTORESTAFF, VULNERARY | 0 |
| U01-3 | ALEN | 骑士 13 | (4,3) | (4,3) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-4 | BORS | 重甲兵 9 | (5,3) | (5,3) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-5 | WOLT | 弓手 12 | (7,3) | (7,3) | IRONBOW, SILVERBOW, VULNERARY, STEELBOW | 0 |
| U01-6 | DIECK | 佣兵 15 | (3,4) | (3,4) | IRONBLADE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-7 | LOT | 战士 11 | (6,4) | (6,4) | IRONAXE, HAMMER, HANDAXE, STEELAXE | 0 |
| U01-8 | SHANNA | 天马骑士 13 | (2,5) | (2,5) | SLIMLANCE, JAVELIN, VULNERARY | 0 |
| U01-9 | CHAD | 盗贼 9 | (4,5) | (4,5) | IRONSWORD, LOCKPICK | 0 |
| U01-10 | LUGH | 魔法师 11 | (3,6) | (3,6) | FIRE, THUNDER, VULNERARY | 0 |
| U01-11 | SUE | 游牧民 11 | (6,6) | (6,6) | IRONBOW, LONGBOW, ANTITOXIN, PUREWATER | 0 |
| U01-12 | MERLINUS | 输送队 1 | (5,7) | (5,7) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |
| U05-1 | LARUM | 舞者 1 | (2,6) | (2,7) | VULNERARY | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_56 | 主教 8 | (27,2) | (27,2) | DIVINE | 03, 03, 0x01, 0x20 |
| U02-2 | UNKNOWN_7F | 战士 13 | (3,16) | (3,16) | STEELAXE | 00, 00, 0x09, 0x00 |
| U02-3 | UNKNOWN_7F | 战士 14 | (8,16) | (8,16) | STEELAXE | 00, 03, 0x01, 0x00 |
| U02-4 | UNKNOWN_7F | 战士 13 | (8,19) | (8,19) | STEELAXE, HANDAXE | 00, 03, 0x01, 0x00 |
| U02-5 | UNKNOWN_7F | 弓手 13 | (13,16) | (13,16) | STEELBOW | 00, 03, 0x29, 0x00 |
| U02-6 | UNKNOWN_7F | 萨满 14 | (15,19) | (15,19) | FLUX | 00, 00, 0x01, 0x00 |
| U02-7 | UNKNOWN_7F | 战士 15 | (20,16) | (20,16) | STEELAXE | 00, 00, 0x01, 0x00 |
| U02-8 | UNKNOWN_7F | 战士 15 | (22,16) | (22,16) | STEELAXE | 00, 00, 0x01, 0x00 |
| U02-9 | UNKNOWN_7F | 战士 14 | (21,17) | (21,17) | IRONAXE, HANDAXE | 00, 00, 0x01, 0x00 |
| U02-10 | UNKNOWN_7F | 弓手 15 | (21,10) | (21,10) | STEELBOW | 00, 06, 0x29, 0x00 |
| U02-11 | UNKNOWN_7F | 战士 15 | (20,7) | (20,7) | STEELAXE | 00, 06, 0x01, 0x00 |
| U02-12 | UNKNOWN_7F | 战士 14 | (22,7) | (22,7) | HANDAXE | 00, 06, 0x01, 0x00 |
| U02-13 | UNKNOWN_7F | 战士 14 | (22,9) | (22,9) | HANDAXE | 00, 06, 0x01, 0x00 |
| U02-14 | UNKNOWN_7F | 战士 14 | (20,9) | (20,9) | STEELAXE | 00, 06, 0x01, 0x00 |
| U02-15 | UNKNOWN_7F | 战士 15 | (21,8) | (21,8) | STEELAXE, HANDAXE | 00, 06, 0x01, 0x00 |
| U02-16 | UNKNOWN_7F | 弓手 14 | (21,6) | (21,6) | KILLERBOW | 00, 06, 0x29, 0x00 |
| U02-17 | UNKNOWN_7F | 萨满 16 | (26,3) | (26,3) | FLUX | 00, 00, 0x01, 0x00 |
| U02-18 | UNKNOWN_7F | 萨满 16 | (28,3) | (28,3) | FLUX | 00, 03, 0x01, 0x00 |
| U02-19 | UNKNOWN_7F | 弓手 14 | (14,6) | (14,6) | STEELBOW | 00, 03, 0x29, 0x00 |
| U02-20 | UNKNOWN_7F | 弓手 14 | (14,11) | (14,11) | LONGBOW | 00, 00, 0x29, 0x00 |
| U02-21 | UNKNOWN_7F | 弓手 14 | (14,23) | (14,23) | LONGBOW | 00, 00, 0x29, 0x00 |
| U02-22 | UNKNOWN_7F | 战士 16 | (8,23) | (8,23) | HALBERD | 00, 03, 0x39, 0x00 |
| U03-1 | MELADY | 龙骑士 8 | (27,2) | (27,2) | DIVINE | 03, 03, 0x01, 0x20 |
| U04-1 | UNKNOWN_56 | 主教 8 | (27,2) | (27,2) | DIVINE | 03, 03, 0x01, 0x20 |
| U06-1 | GALLE | 龙骑士 8 | (29,14) | (27,13) | DIVINE | 03, 03, 0x01, 0x20 |
| U07-1 | MELADY | 龙骑士 8 | (29,8) | (27,12) | DIVINE | 03, 03, 0x01, 0x20 |
| U08-1 | KLEIN | 狙击手 1 | (22,25) | (22,24) | SILVERBOW, WHITEGEM | 01, 00, 0x29, 0x00 |
| U08-2 | KLEIN_SQUAD | 弓手 14 | (21,24) | (21,23) | STEELBOW | 00, 00, 0x29, 0x00 |
| U08-3 | KLEIN_SQUAD | 弓手 14 | (23,24) | (23,23) | STEELBOW | 00, 00, 0x29, 0x00 |
| U09-1 | KLEIN_SQUAD | 弓手 14 | (20,25) | (21,25) | STEELBOW | 00, 00, 0x29, 0x00 |
| U09-2 | KLEIN_SQUAD | 弓手 15 | (24,25) | (23,25) | STEELBOW | 00, 00, 0x29, 0x00 |
| U10-1 | THEA | 天马骑士 8 | (18,25) | (21,24) | DIVINE | 03, 03, 0x01, 0x20 |
| U11-1 | UNKNOWN_82 | 山贼 14 | (26,9) | (26,9) | STEELAXE, HANDAXE | 00, 04, 0x0A, 0x00 |
| U11-2 | UNKNOWN_82 | 山贼 15 | (27,15) | (27,15) | STEELAXE | 00, 04, 0x0A, 0x00 |
| U12-1 | THEA | 天马骑士 8 | (2,0) | (2,1) | SLIMLANCE, JAVELIN | 01, 00, 0x69, 0x00 |
| U12-2 | THEA_SQUAD | 天马骑士 6 | (0,0) | (1,0) | STEELLANCE | 00, 00, 0x69, 0x00 |
| U12-3 | THEA_SQUAD | 天马骑士 6 | (4,0) | (3,0) | STEELLANCE | 00, 00, 0x69, 0x00 |
| U13-1 | THEA_SQUAD | 天马骑士 6 | (1,1) | (2,2) | IRONLANCE, JAVELIN | 00, 00, 0x69, 0x00 |
| U13-2 | THEA_SQUAD | 天马骑士 6 | (5,1) | (3,2) | IRONLANCE, JAVELIN | 00, 00, 0x69, 0x00 |
| U14-1 | UNKNOWN_7F | 战士 17 | (16,10) | (16,11) | HANDAXE | 00, 00, 0x0A, 0x00 |
| U14-2 | UNKNOWN_7F | 战士 15 | (20,12) | (18,12) | HANDAXE | 00, 00, 0x0A, 0x00 |
| U14-3 | UNKNOWN_7F | 战士 15 | (20,10) | (20,11) | HANDAXE | 00, 00, 0x0A, 0x00 |
| U16-1 | UNKNOWN_7F | 骑士 19 | (3,0) | (3,1) | KILLERLANCE | 00, 00, 0x0A, 0x00 |
| U16-2 | UNKNOWN_7F | 骑士 15 | (1,0) | (1,2) | IRONLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U16-3 | UNKNOWN_7F | 骑士 15 | (2,0) | (2,2) | IRONLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U16-4 | UNKNOWN_7F | 骑士 14 | (4,0) | (3,2) | IRONLANCE | 00, 00, 0x0A, 0x00 |
| U17-1 | UNKNOWN_7F | 骑士 14 | (4,0) | (4,2) | IRONLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U17-2 | UNKNOWN_7F | 骑士 15 | (5,0) | (5,2) | IRONLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U17-3 | UNKNOWN_7F | 骑士 14 | (3,0) | (3,3) | IRONLANCE | 00, 00, 0x0A, 0x00 |
| U18-1 | UNKNOWN_82 | 山贼 14 | (26,9) | (26,9) | STEELAXE, HANDAXE | 00, 04, 0x0A, 0x00 |
| U18-2 | UNKNOWN_82 | 山贼 15 | (27,15) | (27,15) | STEELAXE | 00, 04, 0x0A, 0x00 |
| U19-1 | UNKNOWN_57 | 圣骑士 1 | (20,25) | (20,25) | SILVERLANCE | 00, 00, 0x0A, 0x00 |
| U19-2 | UNKNOWN_7F | 骑士 15 | (18,24) | (18,24) | IRONLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U19-3 | UNKNOWN_7F | 骑士 15 | (19,24) | (19,24) | IRONLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U19-4 | UNKNOWN_7F | 骑士 14 | (20,24) | (20,24) | IRONLANCE | 00, 00, 0x0A, 0x00 |
| U20-1 | UNKNOWN_7F | 骑士 14 | (21,24) | (21,24) | IRONLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U20-2 | UNKNOWN_7F | 骑士 15 | (22,24) | (22,24) | IRONLANCE, JAVELIN | 00, 00, 0x0A, 0x00 |
| U20-3 | UNKNOWN_7F | 骑士 14 | (23,24) | (23,24) | IRONLANCE | 00, 00, 0x0A, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U15-1 | ECHIDNA | 勇者 1 | (18,10) | (18,11) | STEELAXE | 00, 00, 0x69, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 退场 | UNKNOWN_56 |
| T1 蓝 | 移动 | MELADY 30 5 |
| T1 蓝 | 退场 | MELADY |
| T1 红 | 移动 | GALLE 30 18 |
| T1 红 | 移动 | MELADY 30 17 |
| T1 红 | 退场 | GALLE |
| T1 红 | 退场 | MELADY |
| T5 红 | 移动 | THEA 18 26 |
| T5 红 | 退场 | THEA |

</details>

<details>
<summary>地图变化 · 18 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (4,17) | 3×2 | (5,18) 访问、(5,17) 破坏 |
| 1 | (4,23) | 3×2 | (5,24) 访问、(5,23) 破坏 |
| 2 | (10,23) | 3×2 | (11,24) 访问、(11,23) 破坏 |
| 3 | (10,17) | 3×2 | (11,18) 访问、(11,17) 破坏 |
| 4 | (23,17) | 3×2 | (24,18) 访问、(24,17) 破坏 |
| 5 | (17,13) | 3×2 | (18,14) 访问、(18,13) 破坏 |
| 6 | (17,5) | 3×2 | (18,6) 访问、(18,5) 破坏 |
| 7 | (23,5) | 3×2 | (24,6) 访问、(24,5) 破坏 |
| 8 | (18,2) | 3×1 | — |
| 9 | (13,21) | 3×1 | — |
| 10 | (5,24) | 1×1 | (5,24) 访问 |
| 11 | (11,24) | 1×1 | (11,24) 访问 |
| 12 | (5,18) | 1×1 | (5,18) 访问 |
| 13 | (11,18) | 1×1 | (11,18) 访问 |
| 14 | (24,18) | 1×1 | (24,18) 访问 |
| 15 | (18,14) | 1×1 | (18,14) 访问 |
| 16 | (18,6) | 1×1 | (18,6) 访问 |
| 17 | (24,6) | 1×1 | (24,6) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch11a-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 491、FENCE_19 × 93、TILE_2E × 70、PEAK × 61、FOREST × 22、WALL × 10、CLIFF × 9、VILLAGE × 8、MOUNTAIN × 5、VILLAGE_CLOSED × 3、WALL_BREAKABLE × 2、FORT × 2、GATE_0B × 1、VENDOR × 1、ARENA_08 × 1、ARMORY × 1。

**红方 22 人**　战士×12、弓手×6、萨满×3、主教×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 2 | 弓手×2 |
| 东北 | 10 | 战士×5、弓手×2、萨满×2、主教×1 |
| 西南 | 6 | 战士×4、弓手×2 |
| 东南 | 4 | 战士×3、萨满×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_CHAPTER11A_13 / 退场 UNKNOWN_56 / 红1 龙骑士×1 (27,2) / 移动 MELADY,30,5 / 退场 MELADY / 红1 主教×1 (27,2) / 部署出击队 / 蓝1 LARUM (2,7) | — |
| T1 红 | 红1 龙骑士×1 (27,13) / 红1 龙骑士×1 (27,12) / 移动 GALLE,30,18 / 移动 MELADY,30,17 / 退场 GALLE / 退场 MELADY | — |
| T5 红 | 含分支 | FLAG_CHAPTER11A_4 |
| T5 红 | 红3 弓手×2、狙击手×1 (22,24) (21,23) (23,23) / 红2 弓手×2 (21,25) (23,25) / 红1 天马骑士×1 (21,24) / 移动 THEA,18,26 / 退场 THEA | — |
| T6 红 | 含分支 · 红2 山贼×2 (26,9) (27,15) | FLAG_CHAPTER11A_5 |
| T7 蓝 | 含分支 | — |
| T7 红 | 红3 天马骑士×3 (2,1) (1,0) (3,0) / 红2 天马骑士×2 (2,2) (3,2) | — |
| T8 红 | 红3 战士×3 (16,11) (18,12) (20,11) / 绿1 ECHIDNA (18,11) | — |
| T9 红 | 含分支 | — |
| T10 红 | 含分支 · 红4 骑士×4 (3,1) (1,2) (2,2) (3,2) / 红3 骑士×3 (4,2) (5,2) (3,3) | — |
| T12–15 红 | 红2 山贼×2 (26,9) (27,15) | — |
| 困难 T13 红 | 含分支 | — |
| 困难 T14 红 | 含分支 · 红4 骑士×3、圣骑士×1 (20,25) (18,24) (19,24) (20,24) / 红3 骑士×3 (21,24) (22,24) (23,24) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| Chapter11A_CheckTalkShannaThea | 见关联事件文件 | FLAG_CHAPTER11A_7 |
| Chapter11A_CheckShannaRecruitsThea | 转阵营 THEA,BLUE / 置位 FLAG_CHAPTER11A_12 / 转阵营 THEA_SQUAD,GREEN / AI THEA_SQUAD,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER11A_10 |
| Chapter11A_CheckTalkShannaTheaAfterKlein | 转阵营 THEA,GREEN / 转阵营 THEA_SQUAD,GREEN | FLAG_CHAPTER11A_12 |
| 已置位 FLAG_101 | 失败 | — |

</details>

<details>
<summary>人物对话</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| LARUM → ECHIDNA | 转阵营 ECHIDNA,BLUE | FLAG_CHAPTER11A_6 |
| ROY → KLEIN | 转阵营 KLEIN,BLUE / 转阵营 KLEIN_SQUAD,GREEN / AI KLEIN_SQUAD,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER11A_8 |
| CLARINE → KLEIN | 转阵营 KLEIN,BLUE / 转阵营 KLEIN_SQUAD,GREEN / AI KLEIN_SQUAD,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER11A_8 |
| KLEIN → THEA | 转阵营 THEA,BLUE / 置位 FLAG_CHAPTER11A_12 / 转阵营 THEA_SQUAD,GREEN / AI THEA_SQUAD,AI_A_06,AI_B_0C,0 | FLAG_CHAPTER11A_10 |
| CLARINE → KLEIN | 见关联事件文件 | FLAG_CHAPTER11A_13 |
| KLEIN → CLARINE | 见关联事件文件 | FLAG_CHAPTER11A_13 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (11,18) 访问 | 获得 DRACOSHIELD | FLAG_CHAPTER11A_14 |
| (11,17) 破坏 | — | FLAG_CHAPTER11A_14 |
| (24,18) 访问 | 获得 SLEEPSTAFF | FLAG_CHAPTER11A_15 |
| (24,17) 破坏 | — | FLAG_CHAPTER11A_15 |
| (18,14) 访问 | 金钱 5000 | FLAG_CHAPTER11A_16 |
| (18,13) 破坏 | — | FLAG_CHAPTER11A_16 |
| (5,18) 访问 | 获得 RESTORESTAFF | FLAG_CHAPTER11A_17 |
| (5,17) 破坏 | — | FLAG_CHAPTER11A_17 |
| (18,6) 访问 | 获得 SPEEDWING | FLAG_CHAPTER11A_18 |
| (18,5) 破坏 | — | FLAG_CHAPTER11A_18 |
| (24,6) 访问 | 获得 SERAPHROBE | FLAG_CHAPTER11A_19 |
| (24,5) 破坏 | — | FLAG_CHAPTER11A_19 |
| (5,24) 访问 | 获得 ORIONSBOLT | FLAG_CHAPTER11A_20 |
| (5,23) 破坏 | — | FLAG_CHAPTER11A_20 |
| (11,24) 访问 | 获得 AXEREAVER | FLAG_CHAPTER11A_21 |
| (11,23) 破坏 | — | FLAG_CHAPTER11A_21 |
| (11,12) 武器店 | `ShopItems_Unk_0866A8A0` | — |
| (11,6) 道具店 | `ShopItems_Unk_0866A8B8` | — |
| (27,2) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter11_a.c](../../../../gameinfo/chapterinfo/event_scripts/chapter11_a.c) · [eventfunctions.c](../../../../src/Common/event/eventfunctions.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [chapter10_b.c](../../../../gameinfo/chapterinfo/event_scripts/chapter10_b.c) · [ch11a.c](../../../../gameinfo/chapterinfo/events/ch11a.c)

底图 `MapTsa_Ch11a`，地形 `MapAsset06_TsaConf`，变化表 `MapChange_Ch11a`。

</details>

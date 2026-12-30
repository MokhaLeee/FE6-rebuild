# 第 12X 章 · 暗道盗宝竞速

[章节总览](../README.md) · `CHAPTER_12X` · 28×27 · 初始视距 5

**目标**　制压 (25,1)

**去向**　13

**玩法重点**　迫使八人队在视野、开锁和护卫之间分配稀缺位置。

![我方推进、敌军部署与关键登场点](../images/ch12x-play.png)

[放大玩法图](../images/ch12x-play.png) · [地形白模](../images/ch12x-grid.png) · [无标记底图](../images/ch12x-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 左队探路**　只带八人。罗伊和侦察者沿西边北上，顺路截住接近左侧宝箱的盗贼。

**紫红线 · 右队抢箱**　开锁者和护卫先取南侧宝箱，再沿东面向北。看到敌盗贼时优先阻断他去下一只箱子的路。

**北端会合**　左队转向东北等右队，先清能追到盗贼的山贼。两边都拿完想要的物品再制压。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，初始视距 5 |
| 图集与配置 | `MapAsset08_Img` · `MapAsset8b_TsaConf` |
| 部署基数 | 蓝方 8 位，红方 26 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西南 (4,24) 可向西北或沿下缘向东。
- 南箱 (12,24) 与西箱 (3,17) 给两路不同的第一站。
- 东北 (25,1) 让东路可以顺势扫箱，西路则要横穿。

## 节奏与取舍

初始盗贼已经在争夺宝箱。每多花一次行动照明或治疗，就少一次抢先开箱的机会。

## 我方出发位置

**出击位**　罗伊 (4,24) (5,24) (3,23) (6,23) (3,25) (6,25) (4,22) (4,26)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　同样八个位置，换入第二名开锁者或第二名护卫，比较敌盗贼首次得手前我方拿到的箱数。
2. **设计取舍**　是否要保留一个必须追盗贼才能挽回的远端奖励？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_08684824 | 8 |
| U02 | 初始表 | Unk_086848B4 | 26 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 6 | (4,24) | (4,24) | RAPIER, IRONSWORD, DOORKEY, ARMORSLAYER | 0 |
| U01-2 | ALEN | 骑士 13 | (5,24) | (5,24) | IRONSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-3 | LANCE | 骑士 13 | (3,23) | (3,23) | IRONSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-4 | BORS | 重甲兵 12 | (6,23) | (6,23) | IRONLANCE, JAVELIN, CHESTKEY, SILVERLANCE | 0 |
| U01-5 | WOLT | 弓手 16 | (3,25) | (3,25) | IRONBOW, STEELBOW, KILLERBOW, LONGBOW | 0 |
| U01-6 | CLARINE | 神官骑士 12 | (6,25) | (6,25) | HEALSTAFF, HEALSTAFF, MENDSTAFF, VULNERARY | 0 |
| U01-7 | CHAD | 盗贼 10 | (4,22) | (4,22) | IRONSWORD, LOCKPICK | 0 |
| U01-8 | LUGH | 魔法师 15 | (4,26) | (4,26) | FIRE, FIRE, THUNDER, ELFIRE | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_B8 | 狂战士 2 | (25,1) | (25,1) | SILVERAXE, HANDAXE | 03, 03, 0x02, 0x20 |
| U02-2 | UNKNOWN_B7 | 盗贼 14 | (4,15) | (4,15) | IRONSWORD, LOCKPICK | 06, 05, 0x1A, 0x00 |
| U02-3 | UNKNOWN_B7 | 盗贼 14 | (18,26) | (18,26) | IRONSWORD, LOCKPICK | 06, 05, 0x1A, 0x00 |
| U02-4 | UNKNOWN_B7 | 盗贼 15 | (11,14) | (11,14) | IRONSWORD, LOCKPICK | 06, 05, 0x1A, 0x00 |
| U02-5 | UNKNOWN_B7 | 德鲁伊 1 | (21,3) | (21,3) | ECLIPSE, PHYSICSTAFF, NOSFERATU | 00, 03, 0x02, 0x00 |
| U02-6 | UNKNOWN_B7 | 山贼 13 | (6,19) | (6,19) | STEELAXE | 00, 00, 0x0A, 0x00 |
| U02-7 | UNKNOWN_B7 | 弓手 13 | (5,17) | (5,17) | STEELBOW | 00, 03, 0x2A, 0x00 |
| U02-8 | UNKNOWN_B7 | 山贼 14 | (3,13) | (3,13) | POISONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| U02-9 | UNKNOWN_B7 | 山贼 14 | (4,8) | (4,8) | POISONAXE, HANDAXE | 00, 03, 0x0A, 0x00 |
| U02-10 | UNKNOWN_B7 | 剑士 13 | (1,4) | (1,4) | STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-11 | UNKNOWN_B7 | 山贼 14 | (8,6) | (8,6) | STEELAXE | 00, 03, 0x0A, 0x00 |
| U02-12 | UNKNOWN_B7 | 山贼 14 | (16,5) | (16,5) | POISONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| U02-13 | UNKNOWN_B7 | 弓手 14 | (18,6) | (18,6) | STEELBOW | 00, 03, 0x2A, 0x00 |
| U02-14 | UNKNOWN_B7 | 弓手 14 | (10,13) | (10,13) | STEELBOW | 00, 00, 0x2A, 0x00 |
| U02-15 | UNKNOWN_B7 | 山贼 14 | (12,16) | (12,16) | HALBERD | 00, 03, 0x3A, 0x00 |
| U02-16 | UNKNOWN_B7 | 山贼 15 | (25,14) | (25,14) | POISONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| U02-17 | UNKNOWN_B7 | 萨满 15 | (14,21) | (14,21) | FLUX | 00, 03, 0x0A, 0x00 |
| U02-18 | UNKNOWN_B7 | 山贼 15 | (26,18) | (26,18) | POISONAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| U02-19 | UNKNOWN_B7 | 山贼 15 | (18,25) | (18,25) | STEELAXE | 00, 03, 0x0A, 0x00 |
| U02-20 | UNKNOWN_B7 | 剑士 15 | (24,23) | (24,23) | STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-21 | UNKNOWN_B7 | 山贼 14 | (26,26) | (26,26) | POISONAXE, HANDAXE | 00, 03, 0x0A, 0x00 |
| U02-22 | UNKNOWN_B7 | 山贼 14 | (24,25) | (24,25) | STEELAXE | 00, 00, 0x0A, 0x00 |
| U02-23 | UNKNOWN_B7 | 山贼 14 | (13,22) | (13,22) | HALBERD | 00, 03, 0x3A, 0x00 |
| U02-24 | UNKNOWN_B7 | 剑士 15 | (17,0) | (17,0) | STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-25 | UNKNOWN_B7 | 山贼 14 | (24,2) | (24,2) | DEVILAXE | 03, 03, 0x22, 0x00 |
| U02-26 | UNKNOWN_B7 | 剑士 14 | (26,2) | (26,2) | KILLINGEDGE | 03, 03, 0x0A, 0x00 |

</details>

<details>
<summary>地图变化 · 12 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (1,3) | 1×1 | (1,3) 宝箱 |
| 1 | (3,17) | 1×1 | (3,17) 宝箱 |
| 2 | (7,8) | 1×1 | (7,8) 宝箱 |
| 3 | (11,4) | 1×1 | (11,4) 宝箱 |
| 4 | (13,0) | 1×1 | (13,0) 宝箱 |
| 5 | (13,15) | 1×1 | (13,15) 宝箱 |
| 6 | (19,9) | 1×1 | (19,9) 宝箱 |
| 7 | (12,24) | 1×1 | (12,24) 宝箱 |
| 8 | (18,16) | 1×1 | (18,16) 宝箱 |
| 9 | (25,12) | 1×1 | (25,12) 宝箱 |
| 10 | (25,20) | 1×1 | (25,20) 宝箱 |
| 11 | (26,24) | 1×1 | (26,24) 宝箱 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch12x-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　ROAD × 415、WALL × 298、FLOOR_17 × 18、CHEST × 12、CLIFF × 9、STAIRS × 3、THRONE × 1。

**红方 26 人**　山贼×13、剑士×4、盗贼×3、弓手×3、狂战士×1、德鲁伊×1、萨满×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 山贼×3、剑士×1、弓手×1 |
| 东北 | 7 | 山贼×2、剑士×2、狂战士×1、德鲁伊×1、弓手×1 |
| 西南 | 6 | 山贼×3、盗贼×2、弓手×1 |
| 东南 | 8 | 山贼×5、盗贼×1、萨满×1、剑士×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 调用 AddChapter12xGasTraps / 部署出击队 | — |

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
| (12,24) 宝箱 | ELIXIR | — |
| (3,17) 宝箱 | ANTITOXIN | — |
| (7,8) 宝箱 | TORCH | — |
| (18,16) 宝箱 | ANTITOXIN | — |
| (19,9) 宝箱 | ELIXIR | — |
| (11,4) 宝箱 | LOCKPICK | — |
| (25,12) 宝箱 | REDGEM | — |
| (25,20) 宝箱 | ANTITOXIN | — |
| (26,24) 宝箱 | ANTITOXIN | — |
| (1,3) 宝箱 | CHESTKEY | — |
| (13,15) 宝箱 | ELIXIR | — |
| (13,0) 宝箱 | WHITEGEM | — |
| (25,1) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter12x.c](../../../../gameinfo/chapterinfo/event_scripts/chapter12x.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch12x.c](../../../../gameinfo/chapterinfo/events/ch12x.c)

底图 `MapTsa_Ch12x`，地形 `MapAsset8b_TsaConf`，变化表 `MapChange_Ch12x`。

</details>

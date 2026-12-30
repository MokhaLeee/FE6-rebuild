# 第 17S 章 · 雾中反向横穿

[章节总览](../README.md) · `CHAPTER_17_S` · 32×21 · 初始视距 3

**目标**　制压 (29,18)

**去向**　18S

**玩法重点**　用视野不足掩盖对两个远端村庄的竞争。

![我方推进、敌军部署与关键登场点](../images/ch17s-play.png)

[放大玩法图](../images/ch17s-play.png) · [地形白模](../images/ch17s-grid.png) · [无标记底图](../images/ch17s-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 北路抢村**　派带照明的机动队沿北路向东。T3 起留意盗贼，先保证远端村庄可访问。

**紫红线 · 西南接应**　另一队沿西侧南下访村，带能反击飞龙的前排。视野不足时让侦察者先行。

**沿东缘合兵**　两队都看到东南城门前的敌人后再压上。留一骑回护仍在北边的队员。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，初始视距 3 |
| 图集与配置 | `MapAsset01_Img1` · `MapAsset01_TsaConf` |
| 部署基数 | 蓝方 14 位，红方 28 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西北起点 (2,3) 和西南村 (2,17) 在同一列。
- 北面 (17,3) 是盗贼反复出现的方向。
- 东北村 (30,2) 到东南终点 (29,18) 还要再走一段。

## 节奏与取舍

T3、6、9 盗贼登场。T6–8 骑士和 T12–15 游牧民先后加入，使北队不能只追盗贼。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T3、T6、T9、T12–15 | 敌军 | (17,3) |
| B | T6–8 | 敌军 | (5,1) (29,11) |
| C | T12–15 | 敌军 | (16,2) |

## 我方出发位置

**出击位**　罗伊 (2,3) (3,3) (1,4) (1,2) (4,5) (2,5) (4,2) (3,4) (5,3) (4,4) (5,5) (3,6) (1,6) (0,4)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　把照明资源先给北队或南队，记录第一次看见盗贼时距可阻截位置还有多少格。
2. **设计取舍**　是否要给分去西南的队员更清楚的回归方向？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_08682C70 | 14 |
| U02 | 初始表 | Unk_08682D60 | 28 |
| U03 | T1 蓝 | Unk_08682FF0 | 1 |
| U04 | T1 蓝 | Unk_08682F30 | 1 |
| U05 | T3 红、T6 红、T9 红 | Unk_08682F50 | 1 |
| U06 | T6–8 红、困难 T16–20 红 | Unk_08682F70 | 2 |
| U07 | T12–15 红、困难 T11–15 红 | Unk_08682FA0 | 2 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 18 | (2,3) | (2,3) | RAPIER, IRONSWORD, DOORKEY, SILVERSWORD | 0 |
| U01-2 | MARCUS | 圣骑士 13 | (3,3) | (3,3) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | ALEN | 骑士 20 | (1,4) | (1,4) | STEELSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-4 | BORS | 重甲兵 15 | (1,2) | (1,2) | IRONLANCE, JAVELIN, SILVERLANCE, CHESTKEY | 0 |
| U01-5 | KLEIN | 狙击手 5 | (4,5) | (4,5) | IRONBOW, SILVERBOW, STEELBOW, KILLERBOW | 0 |
| U01-6 | ECHIDNA | 勇者 5 | (2,5) | (2,5) | BRAVEAXE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-7 | CECILIA | 女武神 3 | (4,2) | (4,2) | ELFIRE, THUNDER, BOLTING, HEALSTAFF | 0 |
| U01-8 | BARTRE | 勇士 2 | (3,4) | (3,4) | KILLERAXE, IRONAXE, HANDAXE, HALBERD | 0 |
| U01-9 | ELFFIN | 吟游诗人 1 | (5,3) | (5,3) | PUREWATER, CHESTKEY, VULNERARY | 0 |
| U01-10 | RAIGH | 萨满 16 | (4,4) | (4,4) | NOSFERATU, FLUX, ECLIPSE, VULNERARY | 0 |
| U01-11 | SHANNA | 天马骑士 20 | (5,5) | (5,5) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-12 | SAUL | 神官 18 | (3,6) | (3,6) | MENDSTAFF, RESTORESTAFF, WARPSTAFF, RECOVERSTAFF | 0 |
| U01-13 | THEA | 天马骑士 20 | (1,6) | (1,6) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-14 | MERLINUS | 输送队 1 | (0,4) | (0,4) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_5E | 圣骑士 10 | (29,18) | (29,18) | SILVERLANCE, JAVELIN | 03, 03, 0x00, 0x20 |
| U02-2 | UNKNOWN_A6 | 魔法师 15 | (12,5) | (12,5) | FIRE | 00, 00, 0x09, 0x00 |
| U02-3 | UNKNOWN_A6 | 魔法师 14 | (14,3) | (14,3) | THUNDER | 00, 00, 0x08, 0x00 |
| U02-4 | UNKNOWN_A6 | 魔法师 16 | (15,6) | (15,6) | FIRE | 00, 00, 0x08, 0x00 |
| U02-5 | UNKNOWN_A6 | 魔法师 15 | (16,2) | (16,2) | ELFIRE | 00, 00, 0x08, 0x00 |
| U02-6 | UNKNOWN_A6 | 魔法师 17 | (18,6) | (18,6) | ELFIRE | 00, 00, 0x08, 0x00 |
| U02-7 | UNKNOWN_A6 | 贤者 4 | (17,4) | (17,4) | ELFIRE, MENDSTAFF | 00, 00, 0x08, 0x00 |
| U02-8 | UNKNOWN_A6 | 贤者 6 | (20,1) | (20,1) | BOLTING, PHYSICSTAFF | 0E, 03, 0x00, 0x20 |
| U02-9 | UNKNOWN_A6 | 弓手 17 | (21,5) | (21,5) | STEELBOW | 00, 00, 0x29, 0x00 |
| U02-10 | UNKNOWN_A6 | 弓手 17 | (21,18) | (21,18) | STEELBOW | 03, 03, 0x29, 0x00 |
| U02-11 | UNKNOWN_A6 | 骑士 17 | (11,14) | (11,14) | IRONLANCE | 03, 03, 0x09, 0x00 |
| U02-12 | UNKNOWN_A6 | 骑士 17 | (11,17) | (11,17) | IRONLANCE | 00, 00, 0x09, 0x00 |
| U02-13 | UNKNOWN_A6 | 骑士 17 | (13,14) | (13,14) | JAVELIN | 00, 09, 0x01, 0x00 |
| U02-14 | UNKNOWN_A6 | 骑士 16 | (13,16) | (13,16) | STEELSWORD | 00, 00, 0x09, 0x00 |
| U02-15 | UNKNOWN_A7 | 游牧民 15 | (16,14) | (16,14) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U02-16 | UNKNOWN_A7 | 游牧民 16 | (16,16) | (16,16) | SHORTBOW | 00, 09, 0x29, 0x00 |
| U02-17 | UNKNOWN_A7 | 游牧民 14 | (18,14) | (18,14) | SHORTBOW | 00, 00, 0x29, 0x00 |
| U02-18 | UNKNOWN_A7 | 游牧民 16 | (18,16) | (18,16) | SHORTBOW | 00, 03, 0x29, 0x00 |
| U02-19 | UNKNOWN_A7 | 游牧骑兵 4 | (19,15) | (19,15) | SHORTBOW, STEELSWORD | 00, 03, 0x01, 0x00 |
| U02-20 | UNKNOWN_A7 | 游牧骑兵 5 | (21,15) | (21,15) | SHORTBOW, STEELSWORD | 00, 09, 0x01, 0x00 |
| U02-21 | UNKNOWN_A8 | 龙骑士 16 | (27,15) | (27,15) | AXEREAVER | 00, 06, 0x01, 0x00 |
| U02-22 | UNKNOWN_A8 | 龙骑士 16 | (27,19) | (27,19) | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| U02-23 | UNKNOWN_A8 | 龙骑士 16 | (25,3) | (25,3) | AXEREAVER | 00, 09, 0x01, 0x00 |
| U02-24 | UNKNOWN_A8 | 龙骑士 16 | (27,3) | (27,3) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-25 | UNKNOWN_A8 | 龙骑士 13 | (21,10) | (21,10) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-26 | UNKNOWN_A8 | 龙骑士 13 | (19,10) | (19,10) | AXEREAVER | 00, 03, 0x01, 0x00 |
| U02-27 | UNKNOWN_A8 | 龙骑士 13 | (20,12) | (20,12) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-28 | UNKNOWN_A7 | 盗贼 17 | (19,17) | (19,17) | IRONSWORD, LOCKPICK | 06, 05, 0x01, 0x00 |
| U04-1 | UNKNOWN_A7 | 盗贼 17 | (17,3) | (14,5) | POISONSWORD, LOCKPICK | 06, 05 |
| U05-1 | UNKNOWN_A7 | 盗贼 17 | (17,3) | (17,3) | POISONSWORD, LOCKPICK | 06, 05 |
| U06-1 | UNKNOWN_A6 | 骑士 16 | (5,1) | (5,1) | STEELSWORD, VULNERARY | 00, 00, 0x09, 0x00 |
| U06-2 | UNKNOWN_A6 | 骑士 17 | (29,11) | (29,11) | STEELSWORD, VULNERARY | 00, 00, 0x09, 0x00 |
| U07-1 | UNKNOWN_A7 | 游牧民 16 | (16,2) | (16,2) | SHORTBOW | 00, 00, 0x09, 0x00 |
| U07-2 | UNKNOWN_A7 | 游牧民 15 | (17,3) | (17,3) | SHORTBOW | 00, 00, 0x09, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U03-1 | YODER | 主教 10 | (2,1) | (2,1) | SILVERLANCE, JAVELIN | 03, 03, 0x00, 0x20 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 移动 | YODER -1 0 |
| T1 蓝 | 退场 | YODER |

</details>

<details>
<summary>地图变化 · 4 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (1,15) | 3×3 | (2,17) 访问、(2,16) 破坏 |
| 1 | (29,0) | 3×3 | (30,2) 访问、(30,1) 破坏 |
| 2 | (2,17) | 1×1 | (2,17) 访问 |
| 3 | (30,2) | 1×1 | (30,2) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch17s-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 351、PEAK × 147、FOREST × 49、RIVER × 36、MOUNTAIN × 28、CLIFF × 21、TILE_2E × 16、TILE_2C × 8、FORT × 5、VILLAGE × 2、BALLISTA × 2、BRIDGE × 2、HOUSE × 2、ARENA_08 × 1、GATE_0B × 1、ARMORY × 1。

**红方 28 人**　龙骑士×7、魔法师×5、骑士×4、游牧民×4、贤者×2、弓手×2、游牧骑兵×2、圣骑士×1、盗贼×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 3 | 魔法师×3 |
| 东北 | 9 | 龙骑士×4、魔法师×2、贤者×2、弓手×1 |
| 西南 | 4 | 骑士×4 |
| 东南 | 12 | 游牧民×4、龙骑士×3、游牧骑兵×2、圣骑士×1、弓手×1、盗贼×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 部署出击队 / 绿1 YODER (2,1) / 移动 YODER,-1,0 / 退场 YODER / 红1 盗贼×1 (14,5) | — |
| T2 蓝 | 见关联事件文件 | — |
| T3 红 | 红1 盗贼×1 (17,3) | — |
| T6 红 | 红1 盗贼×1 (17,3) | — |
| T6–8 红 | 红2 骑士×2 (5,1) (29,11) | — |
| T9 红 | 红1 盗贼×1 (17,3) | — |
| 困难 T11–15 红 | 红2 游牧民×2 (16,2) (17,3) | — |
| T12–15 红 | 红2 游牧民×2 (16,2) (17,3) | — |
| 困难 T16–20 红 | 红2 骑士×2 (5,1) (29,11) | — |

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
| (2,17) 访问 | 获得 TINASSTAFF | — |
| (2,16) 破坏 | — | — |
| (30,2) 访问 | 获得 ECLIPSE | — |
| (30,1) 破坏 | — | — |
| (3,19) 武器店 | `ShopItems_Unk_0866AA76` | — |
| (1,18) 访问 | 见关联事件文件 | — |
| (6,15) 访问 | 见关联事件文件 | — |
| (29,18) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter17_s.c](../../../../gameinfo/chapterinfo/event_scripts/chapter17_s.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch17b.c](../../../../gameinfo/chapterinfo/events/ch17b.c)

底图 `MapTsa_Ch17d`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch17d`。

</details>

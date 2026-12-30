# 第 17I 章 · 冰雪线的长距离对冲

[章节总览](../README.md) · `CHAPTER_17_I` · 32×24

**目标**　制压 (29,3)

**去向**　18I

**玩法重点**　让速度快的骑兵决定是在西面拿收益，还是给主队先抢一处展开面。

![我方推进、敌军部署与关键登场点](../images/ch17i-play.png)

[放大玩法图](../images/ch17i-play.png) · [地形白模](../images/ch17i-grid.png) · [无标记底图](../images/ch17i-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 骑兵迎击**　从西南出发，先在能让后排展开的位置接住第一批骑兵。别让骑士一路追进法师射程。

**紫红线 · 西侧访村**　快马沿西缘去村庄。清理后转向东北，避免和主力之间隔着未处理的骑兵。

**轮换前卫**　T8 起检查侧后增援，先护送补给队通过，再把前卫换到城门前。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset01_Img1` · `MapAsset01_TsaConf` |
| 部署基数 | 蓝方 14 位，红方 28 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西南 (6,21) 离东北终点远。
- 西村 (2,12) 让沿边推进的队伍偏离主轴。
- 东北 (29,3) 临近骑兵与弓手增援点。

## 节奏与取舍

T8–11 前方骑兵、弓手与 T10–15 东南天马重叠。最后离开西村的人可能先于主队遭遇空袭。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T8–11 | 敌军 | (28,6) (24,3) (29,7) |
| B | T10–15 | 敌军 | (31,23) (30,23) |

## 我方出发位置

**出击位**　罗伊 (6,21) (4,19) (7,19) (8,20) (5,20) (6,20) (4,21) (7,21) (9,21) (5,22) (6,22) (8,22) (10,22) (9,23)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　让访村者在 T8 前后分别折返，比较主队为等他需要停几轮。
2. **设计取舍**　西路回归主路时是否需要额外一处可防守的停点？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_0867F0E4 | 14 |
| U02 | 初始表 | Unk_0867F1D4 | 28 |
| U03 | T1 蓝 | Unk_0867F4C4 | 1 |
| U04 | T1 蓝 | Unk_0867F504 | 2 |
| U05 | T1 蓝 | Unk_0867F534 | 1 |
| U06 | T1 蓝 | Unk_0867F4E4 | 1 |
| U07 | T8–11 红、困难 T12–15 红 | Unk_0867F3A4 | 2 |
| U08 | T10–15 红、困难 T8–9 红 | Unk_0867F3D4 | 2 |
| U09 | T8–11 红、困难 T12–15 红 | Unk_0867F404 | 1 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 18 | (6,21) | (6,21) | RAPIER, IRONSWORD, DOORKEY, SILVERSWORD | 0 |
| U01-2 | MARCUS | 圣骑士 13 | (4,19) | (4,19) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | ALEN | 骑士 20 | (7,19) | (7,19) | STEELSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-4 | BORS | 重甲兵 15 | (8,20) | (8,20) | IRONLANCE, JAVELIN, SILVERLANCE, CHESTKEY | 0 |
| U01-5 | KLEIN | 狙击手 5 | (5,20) | (5,20) | IRONBOW, SILVERBOW, STEELBOW, KILLERBOW | 0 |
| U01-6 | ECHIDNA | 勇者 5 | (6,20) | (6,20) | BRAVEAXE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-7 | CECILIA | 女武神 3 | (4,21) | (4,21) | ELFIRE, THUNDER, BOLTING, HEALSTAFF | 0 |
| U01-8 | BARTRE | 勇士 2 | (7,21) | (7,21) | KILLERAXE, IRONAXE, HANDAXE, HALBERD | 0 |
| U01-9 | LARUM | 舞者 1 | (9,21) | (9,21) | PUREWATER, CHESTKEY, VULNERARY | 0 |
| U01-10 | RAIGH | 萨满 16 | (5,22) | (5,22) | NOSFERATU, FLUX, ECLIPSE, VULNERARY | 0 |
| U01-11 | SHANNA | 天马骑士 20 | (6,22) | (6,22) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-12 | SAUL | 神官 18 | (8,22) | (8,22) | MENDSTAFF, RESTORESTAFF, WARPSTAFF, RECOVERSTAFF | 0 |
| U01-13 | THEA | 天马骑士 20 | (10,22) | (10,22) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-14 | MERLINUS | 输送队 1 | (9,23) | (9,23) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_5E | 圣骑士 10 | (29,3) | (29,3) | SILVERAXE, JAVELIN | 03, 03, 0x00, 0x20 |
| U02-2 | UNKNOWN_91 | 重甲兵 16 | (28,4) | (28,4) | HORSESLAYER | 00, 03, 0x39, 0x00 |
| U02-3 | UNKNOWN_91 | 重甲兵 16 | (30,4) | (30,4) | AXEREAVER | 00, 03, 0x01, 0x00 |
| U02-4 | UNKNOWN_91 | 魔法师 17 | (25,3) | (25,3) | ELFIRE | 00, 00, 0x09, 0x00 |
| U02-5 | UNKNOWN_91 | 魔法师 17 | (28,9) | (28,9) | FIMBULVETR | 00, 00, 0x09, 0x00 |
| U02-6 | UNKNOWN_91 | 魔法师 16 | (28,20) | (28,20) | THUNDER | 00, 00, 0x09, 0x00 |
| U02-7 | UNKNOWN_91 | 魔法师 15 | (6,10) | (6,10) | THUNDER | 03, 03, 0x01, 0x00 |
| U02-8 | UNKNOWN_91 | 圣骑士 5 | (28,16) | (28,16) | SILVERLANCE, ELIXIR | 00, 03, 0x01, 0x00 |
| U02-9 | UNKNOWN_91 | 骑士 17 | (27,15) | (27,15) | KILLERLANCE | 00, 03, 0x01, 0x00 |
| U02-10 | UNKNOWN_91 | 骑士 17 | (27,17) | (27,17) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-11 | UNKNOWN_91 | 骑士 16 | (29,15) | (29,15) | STEELLANCE, JAVELIN | 00, 03, 0x01, 0x00 |
| U02-12 | UNKNOWN_91 | 骑士 16 | (29,17) | (29,17) | STEELLANCE, VULNERARY | 00, 03, 0x01, 0x00 |
| U02-13 | UNKNOWN_91 | 圣骑士 5 | (6,12) | (6,12) | SILVERLANCE, ELIXIR | 00, 00, 0x09, 0x00 |
| U02-14 | UNKNOWN_91 | 骑士 17 | (5,13) | (5,13) | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| U02-15 | UNKNOWN_91 | 骑士 15 | (7,13) | (7,13) | KILLERLANCE | 00, 00, 0x09, 0x00 |
| U02-16 | UNKNOWN_91 | 骑士 15 | (20,22) | (20,22) | STEELLANCE, JAVELIN | 00, 00, 0x09, 0x00 |
| U02-17 | UNKNOWN_91 | 骑士 15 | (23,23) | (23,23) | STEELLANCE, VULNERARY | 00, 00, 0x09, 0x00 |
| U02-18 | UNKNOWN_91 | 圣骑士 5 | (21,5) | (21,5) | SILVERLANCE, ELIXIR | 00, 06, 0x01, 0x00 |
| U02-19 | UNKNOWN_91 | 骑士 16 | (20,6) | (20,6) | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| U02-20 | UNKNOWN_91 | 骑士 15 | (22,6) | (22,6) | AXEREAVER | 00, 06, 0x01, 0x00 |
| U02-21 | UNKNOWN_91 | 骑士 15 | (20,4) | (20,4) | STEELLANCE, JAVELIN | 00, 06, 0x01, 0x00 |
| U02-22 | UNKNOWN_91 | 骑士 15 | (22,4) | (22,4) | STEELLANCE, VULNERARY | 00, 06, 0x01, 0x00 |
| U02-23 | UNKNOWN_91 | 主教 6 | (29,12) | (29,12) | PHYSICSTAFF, PURGE | 00, 00, 0x11, 0x00 |
| U02-24 | UNKNOWN_91 | 主教 5 | (29,5) | (29,5) | PHYSICSTAFF, DIVINE, SLEEPSTAFF | 0E, 03, 0x11, 0x20 |
| U02-25 | UNKNOWN_91 | 弓手 17 | (17,14) | (17,14) | STEELBOW, VULNERARY | 00, 03, 0x29, 0x00 |
| U02-26 | UNKNOWN_91 | 战士 17 | (18,14) | (18,14) | STEELAXE | 00, 00, 0x29, 0x00 |
| U02-27 | UNKNOWN_91 | 弓手 17 | (21,17) | (21,17) | STEELBOW, VULNERARY | 00, 03, 0x29, 0x00 |
| U02-28 | UNKNOWN_91 | 弓手 17 | (27,12) | (27,12) | STEELBOW, VULNERARY | 00, 00, 0x29, 0x00 |
| U03-1 | UNKNOWN_61 | 将军 18 | (29,3) | (29,3) | STEELAXE | 03, 03 |
| U04-1 | GALLE | 龙骑将 18 | (29,3) | (28,7) | STEELAXE, VULNERARY | 03, 03 |
| U04-2 | MURDOCK | 将军 18 | (29,3) | (29,7) | STEELAXE, VULNERARY | 03, 03 |
| U05-1 | UNKNOWN_5E | 圣骑士 10 | (29,3) | (29,3) | SILVERAXE, JAVELIN | 03, 03, 0x00, 0x20 |
| U07-1 | UNKNOWN_91 | 骑士 16 | (28,6) | (28,6) | STEELSWORD, VULNERARY | 00, 00, 0x09, 0x00 |
| U07-2 | UNKNOWN_91 | 骑士 15 | (24,3) | (24,3) | STEELLANCE, VULNERARY | 00, 00, 0x09, 0x00 |
| U08-1 | UNKNOWN_91 | 天马骑士 13 | (31,23) | (31,23) | STEELLANCE, VULNERARY | 00, 00, 0x09, 0x00 |
| U08-2 | UNKNOWN_91 | 天马骑士 13 | (30,23) | (30,23) | STEELLANCE, VULNERARY | 00, 00, 0x09, 0x00 |
| U09-1 | UNKNOWN_91 | 弓手 17 | (29,7) | (29,7) | STEELBOW | 00, 00, 0x29, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U06-1 | YODER | 主教 18 | (3,20) | (3,20) | STEELAXE | 03, 03 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 退场 | UNKNOWN_5E |
| T1 蓝 | 移动 | UNKNOWN_61 32 5 |
| T1 蓝 | 退场 | UNKNOWN_61 |
| T1 蓝 | 移动 | MURDOCK 28 12 |
| T1 蓝 | 移动 | GALLE 28 11 |
| T1 蓝 | 退场 | MURDOCK |
| T1 蓝 | 退场 | GALLE |
| T1 蓝 | 移动 | YODER -1 19 |
| T1 蓝 | 退场 | YODER |

</details>

<details>
<summary>地图变化 · 3 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (1,10) | 3×3 | (2,12) 访问、(2,11) 破坏 |
| 1 | (2,12) | 1×1 | (2,12) 访问 |
| 2 | (9,6) | 6×7 | — |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch17i-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 321、SEA × 262、CLIFF × 79、FOREST × 48、PEAK × 20、TILE_2C × 8、TILE_2E × 8、RIVER × 6、FORT × 5、HOUSE × 2、BALLISTA × 2、MOUNTAIN × 2、GATE_0B × 1、ARMORY × 1、VILLAGE × 1、ARENA_08 × 1、BRIDGE × 1。

**红方 28 人**　骑士×12、圣骑士×4、魔法师×4、弓手×3、重甲兵×2、主教×2、战士×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 1 | 魔法师×1 |
| 东北 | 11 | 骑士×4、圣骑士×2、重甲兵×2、魔法师×2、主教×1 |
| 西南 | 3 | 骑士×2、圣骑士×1 |
| 东南 | 13 | 骑士×6、弓手×3、魔法师×1、圣骑士×1、主教×1、战士×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 置位 FLAG_107 / 退场 UNKNOWN_5E / 红1 将军×1 (29,3) / 移动 UNKNOWN_61,32,5 / 退场 UNKNOWN_61 / 红2 龙骑将×1、将军×1 (28,7) (29,7) / 移动 MURDOCK,28,12 / 移动 GALLE,28,11 / 退场 MURDOCK / 退场 GALLE / 红1 圣骑士×1 (29,3) / 部署出击队 / 绿1 YODER (3,20) / 移动 YODER,-1,19 / 退场 YODER | — |
| T1 红 | 见关联事件文件 | — |
| T2 蓝 | 见关联事件文件 | — |
| T6 蓝 | 含分支 · 改格 11,8 / 检查 IsUnknown5ENonBlue | — |
| T8–11 红 | 红2 骑士×2 (28,6) (24,3) | — |
| T8–11 红 | 红1 弓手×1 (29,7) | — |
| 困难 T8–9 红 | 红2 天马骑士×2 (31,23) (30,23) | — |
| T10–15 红 | 红2 天马骑士×2 (31,23) (30,23) | — |
| 困难 T12–15 红 | 红2 骑士×2 (28,6) (24,3) | — |
| 困难 T12–15 红 | 红1 弓手×1 (29,7) | — |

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
| (2,12) 访问 | 获得 TINASSTAFF | — |
| (2,11) 破坏 | — | — |
| (6,8) 武器店 | `ShopItems_Unk_0866A93A` | — |
| (8,13) 访问 | 见关联事件文件 | — |
| (8,14) 访问 | 见关联事件文件 | — |
| (29,3) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter17a.c](../../../../gameinfo/chapterinfo/event_scripts/chapter17a.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch17a.c](../../../../gameinfo/chapterinfo/events/ch17a.c)

底图 `MapTsa_Ch17c`，地形 `MapAsset01_TsaConf`，变化表 `MapChange_Ch17c`。

</details>

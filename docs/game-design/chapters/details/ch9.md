# 第 9 章 · 雾中双村选线

[章节总览](../README.md) · `CHAPTER_9` · 24×26 · 初始视距 5

**目标**　制压 (2,3)

**去向**　优先检查 (18,2) 的标志 8，成立走 10A。仅标志 7 即 (21,2) 成立走 10B，均无走 10A

**玩法重点**　让分线决定发生在能见度有限、队伍尚未会合的时候。

![我方推进、敌军部署与关键登场点](../images/ch9-play.png)

[放大玩法图](../images/ch9-play.png) · [地形白模](../images/ch9-grid.png) · [无标记底图](../images/ch9-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 北村定路线**　侦察兵探明北路，去 (18,2) 或 (21,2) 决定分线。先看清两处村庄再下访问指令。

**紫红线 · 西路接人**　让诺亚和苏跟在前卫后方，分别接触菲尔与辛。收起容易一击致命的反击武器。

**雾中合流**　两队在西北城门附近重新集合，确认村庄标志和招募结果再制压。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，初始视距 5 |
| 图集与配置 | `MapAsset05_Img` · `MapAsset05_TsaConf` |
| 部署基数 | 蓝方 13 位，红方 29 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 东侧 (19,13) 到北面双村有专门的侦察距离。
- 西侧 (1,10) 的接触任务需要诺亚与苏。
- 西北门 (2,3) 允许在没走完南岸之前结束战斗。

## 节奏与取舍

T2 菲尔和辛登场，T5 辛的 AI 变化。T12–20 的海盗让迟迟未撤的南队付出代价。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T12–20 | 敌军 | (5,15) (5,13) (7,5) |
| B | T2 | 敌军 | (1,10) (0,7) |

## 我方出发位置

**出击位**　罗伊 (19,13) (18,12) (20,12) (17,13) (18,13) (20,13) (21,13) (17,14) (18,14) (18,15) (20,14) (21,14) (20,15)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　依次记录只访问左村、只访问右村、放弃两村和一村遭破坏时的下一章。
2. **设计取舍**　是否在访问前明确讲清 (18,2) 与 (21,2) 各自通往哪条路线？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_0867C3A4 | 13 |
| U02 | 初始表 | Unk_0867C484 | 29 |
| U03 | T1 蓝 | Unk_0867C714 | 2 |
| U04 | T12–20 红 | Unk_0867C664 | 3 |
| U05 | T2 红 | Unk_0867C6E4 | 2 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 8 | (19,13) | (19,13) | RAPIER, IRONSWORD, DOORKEY | 0 |
| U01-2 | MARCUS | 圣骑士 4 | (18,12) | (18,12) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | LANCE | 骑士 9 | (20,12) | (20,12) | IRONSWORD, IRONLANCE, JAVELIN | 0 |
| U01-4 | BORS | 重甲兵 5 | (17,13) | (17,13) | IRONLANCE, JAVELIN, CHESTKEY | 0 |
| U01-5 | DOROTHY | 弓手 7 | (18,13) | (18,13) | IRONBOW, SILVERBOW, VULNERARY, STEELBOW | 0 |
| U01-6 | DIECK | 佣兵 11 | (20,13) | (20,13) | IRONBLADE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-7 | WARD | 战士 7 | (21,13) | (21,13) | IRONAXE, HAMMER, HANDAXE, STEELAXE | 0 |
| U01-8 | SHANNA | 天马骑士 8 | (17,14) | (17,14) | SLIMLANCE, JAVELIN, VULNERARY | 0 |
| U01-9 | ELEN | 修女 10 | (18,14) | (18,14) | HEALSTAFF, UNLOCKSTAFF, RESTORESTAFF, VULNERARY | 0 |
| U01-10 | NOAH | 骑士 9 | (18,15) | (18,15) | IRONSWORD, STEELLANCE, JAVELIN | 0 |
| U01-11 | LUGH | 魔法师 5 | (20,14) | (20,14) | FIRE, THUNDER, VULNERARY | 0 |
| U01-12 | SUE | 游牧民 6 | (21,14) | (21,14) | IRONBOW, TORCH, LONGBOW, ANTITOXIN | 0 |
| U01-13 | MERLINUS | 输送队 1 | (20,15) | (20,15) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_52 | 狂战士 3 | (2,3) | (2,3) | KILLERAXE, HANDAXE | 03, 03, 0x02, 0x20 |
| U02-2 | UNKNOWN_7A | 海盗 8 | (17,20) | (17,20) | STEELAXE, VULNERARY | 00, 00, 0x0A, 0x00 |
| U02-3 | UNKNOWN_7A | 海盗 8 | (15,18) | (15,18) | HANDAXE | 00, 03, 0x02, 0x00 |
| U02-4 | UNKNOWN_7A | 战士 9 | (10,7) | (10,7) | HANDAXE | 00, 03, 0x02, 0x00 |
| U02-5 | UNKNOWN_7A | 战士 9 | (9,12) | (9,12) | POISONAXE | 00, 03, 0x22, 0x00 |
| U02-6 | UNKNOWN_7A | 战士 9 | (10,10) | (10,10) | STEELAXE, HANDAXE | 00, 00, 0x0A, 0x00 |
| U02-7 | UNKNOWN_7A | 弓手 11 | (11,8) | (11,8) | STEELBOW, ANTITOXIN | 00, 00, 0x2A, 0x00 |
| U02-8 | UNKNOWN_7A | 佣兵 10 | (8,10) | (8,10) | STEELSWORD | 00, 03, 0x01, 0x00 |
| U02-9 | UNKNOWN_7A | 佣兵 8 | (11,7) | (11,7) | IRONSWORD, ANTITOXIN | 00, 00, 0x0A, 0x00 |
| U02-10 | UNKNOWN_7A | 战士 11 | (9,15) | (9,15) | POISONAXE | 00, 03, 0x22, 0x00 |
| U02-11 | UNKNOWN_7A | 弓手 9 | (8,16) | (8,16) | STEELBOW | 00, 03, 0x2A, 0x00 |
| U02-12 | UNKNOWN_7A | 海盗 10 | (10,20) | (10,20) | HANDAXE | 00, 03, 0x02, 0x00 |
| U02-13 | UNKNOWN_7A | 海盗 10 | (8,20) | (8,20) | STEELAXE | 00, 03, 0x02, 0x00 |
| U02-14 | UNKNOWN_7A | 魔法师 10 | (9,20) | (9,20) | THUNDER | 00, 03, 0x02, 0x00 |
| U02-15 | UNKNOWN_7A | 海盗 11 | (4,21) | (4,21) | POISONAXE | 00, 06, 0x22, 0x00 |
| U02-16 | UNKNOWN_7A | 海盗 11 | (5,23) | (5,23) | STEELAXE | 00, 06, 0x02, 0x00 |
| U02-17 | UNKNOWN_7A | 弓手 12 | (4,22) | (4,22) | STEELBOW | 00, 06, 0x2A, 0x00 |
| U02-18 | UNKNOWN_7A | 佣兵 12 | (0,2) | (0,2) | STEELSWORD | 00, 06, 0x01, 0x00 |
| U02-19 | UNKNOWN_7A | 魔法师 9 | (2,0) | (2,0) | ELFIRE, VULNERARY | 00, 06, 0x02, 0x00 |
| U02-20 | UNKNOWN_7A | 弓手 12 | (0,13) | (0,11) | STEELBOW | 00, 06, 0x2A, 0x00 |
| U02-21 | UNKNOWN_7A | 佣兵 12 | (0,12) | (0,10) | STEELSWORD | 00, 06, 0x01, 0x00 |
| U02-22 | UNKNOWN_7A | 魔法师 9 | (1,13) | (1,11) | ELFIRE, VULNERARY | 00, 06, 0x02, 0x00 |
| U02-23 | UNKNOWN_7A | 弓手 12 | (14,3) | (14,3) | IRONBOW | 00, 03, 0x2A, 0x00 |
| U02-24 | UNKNOWN_7A | 战士 12 | (13,2) | (13,2) | STEELAXE | 00, 06, 0x3A, 0x00 |
| U02-25 | UNKNOWN_7A | 战士 12 | (17,3) | (17,3) | STEELAXE, HANDAXE | 00, 03, 0x22, 0x00 |
| U02-26 | UNKNOWN_7A | 战士 12 | (20,3) | (20,3) | POISONAXE, ANTITOXIN | 00, 06, 0x3A, 0x00 |
| U02-27 | UNKNOWN_7A | 战士 12 | (14,0) | (14,0) | HALBERD | 00, 03, 0x2A, 0x00 |
| U02-28 | UNKNOWN_7A | 弓手 11 | (17,5) | (17,5) | IRONBOW | 00, 06, 0x2A, 0x00 |
| U02-29 | UNKNOWN_7A | 弓手 11 | (20,5) | (20,5) | IRONBOW | 00, 03 |
| U04-1 | UNKNOWN_7B | 海盗 10 | (5,15) | (5,15) | STEELAXE | 00, 04, 0x22, 0x00 |
| U04-2 | UNKNOWN_7B | 海盗 10 | (5,13) | (5,13) | HANDAXE | 00, 04, 0x22, 0x00 |
| U04-3 | UNKNOWN_7B | 海盗 11 | (7,5) | (7,5) | POISONAXE, ANTITOXIN | 00, 04, 0x22, 0x00 |
| U05-1 | FIR | 剑士 1 | (0,10) | (1,10) | WODAO, VULNERARY | 00, 00, 0x20, 0x00 |
| U05-2 | SIN | 游牧民 5 | (0,5) | (0,7) | SHORTBOW | 00, 03, 0x21, 0x00 |

</details>

<details>
<summary>友军编组 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U03-1 | CECILIA | 女武神 1 | (19,16) | (19,16) | WODAO, VULNERARY | 00, 00, 0x20, 0x00 |
| U03-2 | GUINIVERE | 贤者 1 | (18,16) | (18,16) | WODAO, VULNERARY | 00, 00, 0x20, 0x00 |

</details>

<details>
<summary>登场后的移动与退场</summary>

按事件列出直接移动指令，分支不一定同时执行。出界坐标也可能用于退场。

| 事件 | 操作 | 对象与参数 |
| --- | --- | --- |
| T1 蓝 | 移动 | ROY 19 15 |
| T1 蓝 | 移动 | CECILIA 18 22 |
| T1 蓝 | 移动 | GUINIVERE 18 21 |
| T1 蓝 | 退场 | CECILIA |
| T1 蓝 | 退场 | GUINIVERE |
| T1 蓝 | 移动 | ROY 19 13 |

</details>

<details>
<summary>地图变化 · 6 个矩形</summary>

只列空间上的重叠。事件实际选择的 ID 还取决于脚本、标志和变化表顺序。

| ID | 左上 | 宽×高 | 范围内的交互 |
| --- | --- | --- | --- |
| 0 | (1,22) | 3×3 | (2,24) 访问、(2,23) 破坏 |
| 1 | (17,0) | 3×3 | (18,2) 访问、(18,1) 破坏 |
| 2 | (20,0) | 3×3 | (21,2) 访问、(21,1) 破坏 |
| 3 | (2,24) | 1×1 | (2,24) 访问 |
| 4 | (18,2) | 1×1 | (18,2) 访问 |
| 5 | (21,2) | 1×1 | (21,2) 访问 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch9-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 279、CLIFF × 137、SEA × 103、TILE_2E × 24、PEAK × 21、FOREST × 17、BRIDGE × 10、TILE_2C × 8、RIVER × 7、HOUSE × 4、MOUNTAIN × 4、VILLAGE × 3、FORT × 3、GATE_0B × 1、STAIRS × 1、ARMORY × 1、VENDOR × 1。

**红方 29 人**　战士×8、弓手×7、海盗×6、佣兵×4、魔法师×3、狂战士×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 12 | 佣兵×4、战士×3、弓手×2、魔法师×2、狂战士×1 |
| 东北 | 7 | 战士×4、弓手×3 |
| 西南 | 8 | 海盗×4、弓手×2、战士×1、魔法师×1 |
| 东南 | 2 | 海盗×2 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 部署出击队 / 绿2 CECILIA、GUINIVERE (19,16) (18,16) / 移动 ROY,19,15 / 移动 CECILIA,18,22 / 移动 GUINIVERE,18,21 / 退场 CECILIA / 退场 GUINIVERE / 移动 ROY,19,13 | — |
| T2 红 | 红2 剑士×1、游牧民×1 (1,10) (0,7) | — |
| T5 红 | AI SIN,AI_A_00,AI_B_00,0 | — |
| T12–20 红 | 红3 海盗×3 (5,15) (5,13) (7,5) | — |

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
| NOAH → FIR | 转阵营 FIR,BLUE | FLAG_CHAPTER9_5 |
| SUE → SIN | 转阵营 SIN,BLUE | FLAG_CHAPTER9_6 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (18,2) 访问 | 获得 KILLERBOW / 改格 21,2 | FLAG_CHAPTER9_8 |
| (18,1) 破坏 | — | FLAG_CHAPTER9_8 |
| (21,2) 访问 | 获得 RESTORESTAFF / 改格 18,2 | FLAG_CHAPTER9_7 |
| (21,1) 破坏 | — | FLAG_CHAPTER9_7 |
| (2,24) 访问 | 获得 SILVERSWORD | — |
| (2,23) 破坏 | — | — |
| (23,4) 武器店 | `ShopItems_Unk_0866A87C` | — |
| (21,6) 道具店 | `ShopItems_Unk_0866A890` | — |
| (1,20) 访问 | 见关联事件文件 | — |
| (19,22) 访问 | 见关联事件文件 | — |
| (18,13) 访问 | 见关联事件文件 | — |
| (16,1) 访问 | 见关联事件文件 | — |
| (2,3) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter9.c](../../../../gameinfo/chapterinfo/event_scripts/chapter9.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch9.c](../../../../gameinfo/chapterinfo/events/ch9.c)

底图 `MapTsa_Ch9`，地形 `MapAsset05_TsaConf`，变化表 `MapChange_Ch9`。

</details>

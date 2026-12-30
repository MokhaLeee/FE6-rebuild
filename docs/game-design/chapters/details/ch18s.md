# 第 18S 章 · 突入游牧包围圈

[章节总览](../README.md) · `CHAPTER_18_S` · 28×29

**目标**　制压 (17,19)

**去向**　19S

**玩法重点**　让冲入环内和留在外围各自承担一种风险。

![我方推进、敌军部署与关键登场点](../images/ch18s-play.png)

[放大玩法图](../images/ch18s-play.png) · [地形白模](../images/ch18s-grid.png) · [无标记底图](../images/ch18s-map.png) · [读图说明](../README.md#读图)

## 我方怎么打

**蓝线 · 主队靠近环口**　沿西北向据点靠近，带足投枪和弓。让能反击弓骑的单位先站到环外。

**紫红线 · 侧队守退路**　从西侧绕向环边，等治疗者进入支援范围。别让侦察骑兵提前越过青框。

**一起入环**　前卫触发伏兵后，侧队先清退路上的弓骑。罗伊跟着主队进入中心制压。

## 关卡概览

| 项目 | 现状 |
| --- | --- |
| 天气与视野 | 无特殊天气，无初始雾 |
| 图集与配置 | `MapAsset13_Img` · `MapAsset13_TsaConf` |
| 部署基数 | 蓝方 15 位，红方 31 人，绿方 0 人 |
| 失败条件 | 罗伊战败 |

人数按部署表与本页白模统计。开场的追加、撤离和困难配置单独看事件，不能直接累加。

## 地形如何影响行动

- 西面 (3,7) 能先集结再南下。
- 环边 (14,15) 附近有多个矩形检查，先到者决定启动顺序。
- 中心 (17,19) 靠近多个骑射落点，进攻队需要安全退路。

## 节奏与取舍

西南 T10、15、20 和东南 T12、17、22 交替补入游牧民。等齐再进环会换来外围追兵。

## 图中波次

同一字母对应一组候选落点。条件触发和重复波次可能共用一格，表中坐标按登场编组的移动目标列出。

| 标记 | 回合或条件 | 阵营 | 落点 |
| --- | --- | --- | --- |
| A | T10、T15、T20 | 敌军 | (2,27) (1,27) (0,27) |
| B | T12、T17、T22 | 敌军 | (26,26) (26,27) (15,28) |
| C | T13、T23 | 敌军 | (26,0) (26,1) (26,2) |

## 我方出发位置

**出击位**　罗伊 (3,7) (2,6) (1,7) (4,8) (2,10) (3,5) (5,5) (0,6) (1,9) (3,11) (4,6) (1,11) (5,7) (1,5) (3,9)

其余蓝点表示编队位置，出击名单可随存档变化。

## 改动与待评审项

本页复盘现行版本，地图和事件数据未改。以下为待验证的设计选择。

1. **对照走法**　比较在 T10 前后进入环边，记录进入后的首个敌方阶段，内外两批弓骑能否同时射到治疗者。
2. **设计取舍**　外围能否保留一格让低移动力队员恢复阵形的掩护？

## 设计资料

<details>
<summary>登场编组索引 · 初始表、追加、条件分支和过场</summary>

同组多次调用只列一份。编号对应以下逐人表，图上的字母按同一时机和落点归类。编组包含演出角色，不能累加为战斗人数。

| 组号 | 调用条件 | 编组名 | 人数 |
| --- | --- | --- | --- |
| U01 | 初始表、T1 蓝 | Unk_086830B8 | 15 |
| U02 | 初始表 | Unk_086831B8 | 31 |
| U03 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683438 | 1 |
| U04 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683458 | 1 |
| U05 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683478 | 1 |
| U06 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683498 | 1 |
| U07 | 已置位 FLAG_CHAPTER18S_5 | Unk_086834B8 | 1 |
| U08 | 已置位 FLAG_CHAPTER18S_5 | Unk_086834D8 | 1 |
| U09 | 已置位 FLAG_CHAPTER18S_5 | Unk_086834F8 | 1 |
| U10 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683518 | 1 |
| U11 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683538 | 1 |
| U12 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683558 | 1 |
| U13 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683578 | 1 |
| U14 | 已置位 FLAG_CHAPTER18S_5 | Unk_08683598 | 1 |
| U15 | 已置位 FLAG_CHAPTER18S_5 | Unk_086835B8 | 1 |
| U16 | 已置位 FLAG_CHAPTER18S_5 | Unk_086835D8 | 1 |
| U17 | 已置位 FLAG_CHAPTER18S_5 | Unk_086835F8 | 1 |
| U18 | T10 红、T15 红、T20 红 | Unk_086833B8 | 3 |
| U19 | T12 红、T17 红、T22 红 | Unk_086833F8 | 3 |
| U20 | T13 红、T23 红 | Unk_08683618 | 3 |

</details>

<details>
<summary>我方编组与出击模板 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U01-1 | ROY | 领主 19 | (3,7) | (3,7) | RAPIER, IRONSWORD, DOORKEY, SILVERSWORD | 0 |
| U01-2 | MARCUS | 圣骑士 14 | (2,6) | (2,6) | SILVERLANCE, IRONSWORD, IRONLANCE, HORSESLAYER | 0 |
| U01-3 | ALEN | 骑士 20 | (1,7) | (1,7) | STEELSWORD, IRONLANCE, JAVELIN, SILVERLANCE | 0 |
| U01-4 | LANCE | 骑士 20 | (4,8) | (4,8) | STEELSWORD, KILLERLANCE, JAVELIN, HORSESLAYER | 0 |
| U01-5 | BORS | 重甲兵 16 | (2,10) | (2,10) | IRONLANCE, JAVELIN, SILVERLANCE, CHESTKEY | 0 |
| U01-6 | KLEIN | 狙击手 5 | (3,5) | (3,5) | IRONBOW, SILVERBOW, STEELBOW, KILLERBOW | 0 |
| U01-7 | ECHIDNA | 勇者 6 | (5,5) | (5,5) | BRAVEAXE, IRONSWORD, ARMORSLAYER, STEELSWORD | 0 |
| U01-8 | BARTRE | 勇士 3 | (0,6) | (0,6) | KILLERAXE, IRONAXE, HANDAXE, HALBERD | 0 |
| U01-9 | FIR | 剑士 18 | (1,9) | (1,9) | KILLINGEDGE, IRONSWORD, VULNERARY, STEELSWORD | 0 |
| U01-10 | SHANNA | 天马骑士 20 | (3,11) | (3,11) | STEELLANCE, JAVELIN, HORSESLAYER, BRAVELANCE | 0 |
| U01-11 | MELADY | 龙骑士 14 | (4,6) | (4,6) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-12 | ZEISS | 龙骑士 12 | (1,11) | (1,11) | STEELLANCE, JAVELIN, SILVERLANCE, HORSESLAYER | 0 |
| U01-13 | CECILIA | 女武神 6 | (5,7) | (5,7) | ELFIRE, THUNDER, BOLTING, HEALSTAFF | 0 |
| U01-14 | ELFFIN | 吟游诗人 3 | (1,5) | (1,5) | PUREWATER, CHESTKEY, VULNERARY | 0 |
| U01-15 | MERLINUS | 输送队 1 | (3,9) | (3,9) | IRONSWORD, IRONLANCE, JAVELIN, RESTORESTAFF | 0 |

</details>

<details>
<summary>敌方编组与波次 · 载入格和移动目标</summary>

等级、装备取自编组原值。职业编号为 0 时取角色默认职业。编队和难度修正、后续脚本及占格处理可能改变实际结果。

| 编号 | 角色 | 职业与等级 | 载入 | 目标 | 装备 | AI |
| --- | --- | --- | --- | --- | --- | --- |
| U02-1 | UNKNOWN_69 | 游牧骑兵 9 | (17,19) | (17,19) | BRAVEBOW, BRAVESWORD, ELIXIR | 03, 03, 0x00, 0x20 |
| U02-2 | UNKNOWN_A9 | 剑士 15 | (13,8) | (13,8) | STEELSWORD | 00, 03, 0x02, 0x00 |
| U02-3 | UNKNOWN_A9 | 剑士 15 | (11,10) | (11,10) | STEELSWORD, ELIXIR | 00, 03, 0x02, 0x00 |
| U02-4 | UNKNOWN_A9 | 萨满 18 | (13,10) | (13,10) | FLUX | 00, 03, 0x02, 0x00 |
| U02-5 | UNKNOWN_A9 | 萨满 18 | (13,11) | (13,11) | FLUX | 00, 03, 0x02, 0x00 |
| U02-6 | UNKNOWN_A9 | 剑士 17 | (16,10) | (16,10) | ARMORSLAYER, VULNERARY | 00, 00, 0x32, 0x00 |
| U02-7 | UNKNOWN_A9 | 剑士 17 | (13,13) | (13,13) | LANCEREAVER | 00, 00, 0x0A, 0x00 |
| U02-8 | UNKNOWN_A9 | 游牧民 18 | (26,26) | (26,26) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U02-9 | UNKNOWN_A9 | 游牧民 18 | (10,15) | (10,15) | SHORTBOW, VULNERARY | 00, 00, 0x2A, 0x00 |
| U02-10 | UNKNOWN_A9 | 游牧民 18 | (8,15) | (8,15) | SHORTBOW, ELIXIR | 03, 03, 0x2A, 0x00 |
| U02-11 | UNKNOWN_A9 | 游牧民 17 | (24,28) | (24,28) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U02-12 | UNKNOWN_A9 | 游牧民 18 | (3,15) | (3,15) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U02-13 | UNKNOWN_A9 | 游牧骑兵 6 | (3,18) | (3,18) | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-14 | UNKNOWN_A9 | 游牧民 18 | (6,19) | (6,19) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U02-15 | UNKNOWN_A9 | 游牧骑兵 6 | (13,19) | (13,19) | SHORTBOW, STEELSWORD | 00, 03, 0x0A, 0x00 |
| U02-16 | UNKNOWN_A9 | 游牧民 18 | (25,12) | (25,12) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U02-17 | UNKNOWN_A9 | 游牧骑兵 6 | (27,14) | (27,14) | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-18 | UNKNOWN_A9 | 游牧民 18 | (8,23) | (8,23) | SHORTBOW, VULNERARY | 00, 06, 0x2A, 0x00 |
| U02-19 | UNKNOWN_A9 | 游牧民 18 | (10,23) | (10,23) | SHORTBOW, ELIXIR | 00, 06, 0x2A, 0x00 |
| U02-20 | UNKNOWN_A9 | 游牧民 17 | (10,25) | (10,25) | SHORTBOW | 00, 06, 0x2A, 0x00 |
| U02-21 | UNKNOWN_A9 | 游牧民 18 | (8,25) | (8,25) | SHORTBOW | 00, 06, 0x2A, 0x00 |
| U02-22 | UNKNOWN_A9 | 游牧骑兵 6 | (9,24) | (9,24) | SHORTBOW, STEELSWORD | 00, 06, 0x0A, 0x00 |
| U02-23 | UNKNOWN_A9 | 游牧骑兵 6 | (2,22) | (2,22) | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-24 | UNKNOWN_A9 | 游牧民 19 | (2,24) | (2,24) | SHORTBOW | 00, 00, 0x0A, 0x00 |
| U02-25 | UNKNOWN_A9 | 游牧骑兵 6 | (2,26) | (2,26) | SHORTBOW, STEELSWORD | 00, 00, 0x0A, 0x00 |
| U02-26 | UNKNOWN_A9 | 剑士 15 | (17,16) | (17,16) | KILLINGEDGE | 00, 00, 0x0A, 0x00 |
| U02-27 | UNKNOWN_A9 | 剑士 16 | (21,19) | (21,19) | LANCEREAVER | 00, 03, 0x0A, 0x00 |
| U02-28 | UNKNOWN_A9 | 德鲁伊 6 | (17,22) | (17,22) | ECLIPSE, PHYSICSTAFF | 0E, 03, 0x28, 0x00 |
| U02-29 | UNKNOWN_AA | 龙骑士 16 | (25,6) | (25,6) | STEELLANCE | 00, 06, 0x0A, 0x00 |
| U02-30 | UNKNOWN_AA | 龙骑士 16 | (25,8) | (25,8) | STEELLANCE, JAVELIN | 00, 06, 0x0A, 0x00 |
| U02-31 | UNKNOWN_AA | 龙骑将 5 | (26,7) | (26,7) | AXEREAVER, ELIXIR | 00, 06, 0x0A, 0x00 |
| U03-1 | UNKNOWN_A9 | 游牧民 17 | (15,14) | (15,14) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U04-1 | UNKNOWN_A9 | 游牧骑兵 6 | (17,14) | (17,14) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U05-1 | UNKNOWN_A9 | 游牧民 17 | (19,14) | (19,14) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U06-1 | UNKNOWN_A9 | 游牧骑兵 6 | (13,15) | (13,15) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U07-1 | UNKNOWN_A9 | 游牧民 17 | (21,15) | (21,15) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U08-1 | UNKNOWN_A9 | 游牧骑兵 6 | (12,17) | (12,17) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U09-1 | UNKNOWN_A9 | 游牧民 17 | (22,17) | (22,17) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U10-1 | UNKNOWN_A9 | 游牧骑兵 6 | (12,19) | (12,19) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U11-1 | UNKNOWN_A9 | 游牧民 17 | (22,19) | (22,19) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U12-1 | UNKNOWN_A9 | 游牧骑兵 6 | (12,21) | (12,21) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U13-1 | UNKNOWN_A9 | 游牧民 17 | (22,21) | (22,21) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U14-1 | UNKNOWN_A9 | 游牧骑兵 6 | (13,23) | (13,23) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U15-1 | UNKNOWN_A9 | 游牧民 17 | (21,23) | (21,23) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U16-1 | UNKNOWN_A9 | 游牧骑兵 6 | (15,24) | (15,24) | SHORTBOW | 00, 00, 0x28, 0x00 |
| U17-1 | UNKNOWN_A9 | 游牧民 17 | (19,24) | (19,24) | SHORTBOW | 00, 00, 0x28, 0x00 |
| U18-1 | UNKNOWN_A9 | 游牧民 17 | (2,28) | (2,27) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U18-2 | UNKNOWN_A9 | 游牧民 17 | (1,28) | (1,27) | SHORTBOW, 0, VULNERARY | 00, 00, 0x2A, 0x00 |
| U18-3 | UNKNOWN_A9 | 游牧骑兵 4 | (0,28) | (0,27) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U19-1 | UNKNOWN_A9 | 游牧民 17 | (27,26) | (26,26) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U19-2 | UNKNOWN_A9 | 游牧民 17 | (27,27) | (26,27) | SHORTBOW, 0, VULNERARY | 00, 00, 0x2A, 0x00 |
| U19-3 | UNKNOWN_A9 | 游牧骑兵 5 | (27,28) | (15,28) | SHORTBOW | 00, 00, 0x2A, 0x00 |
| U20-1 | UNKNOWN_AA | 龙骑士 14 | (27,0) | (26,0) | STEELLANCE | 00, 00, 0x08, 0x00 |
| U20-2 | UNKNOWN_AA | 龙骑士 14 | (27,1) | (26,1) | AXEREAVER | 00, 00, 0x08, 0x00 |
| U20-3 | UNKNOWN_AA | 龙骑士 15 | (27,2) | (26,2) | HORSESLAYER | 00, 00, 0x38, 0x00 |

</details>

<details>
<summary>地形白模与敌我部署</summary>

![地形白模及部署](../images/ch18s-grid.png)

蓝点为出击位，R 为罗伊模板，红点为敌军，绿点为友军。紫框标目标，青框标矩形检查范围。V 访问、C 宝箱、D 门、S 商店。[颜色与统计口径](../README.md#读图)

**底图地形**　PLAINS × 598、PEAK × 85、RIVER × 48、FOREST × 35、HOUSE × 19、TILE_2C × 8、CLIFF × 6、MOUNTAIN × 4、BRIDGE × 4、LAKE × 2、VENDOR × 1、ARMORY × 1、GATE_0B × 1。

**红方 31 人**　游牧民×12、游牧骑兵×7、剑士×6、萨满×2、龙骑士×2、德鲁伊×1、龙骑将×1

| 按地图中线分区 | 人数 | 兵种 |
| --- | --- | --- |
| 西北 | 5 | 剑士×3、萨满×2 |
| 东北 | 6 | 龙骑士×2、剑士×1、游牧民×1、游牧骑兵×1、龙骑将×1 |
| 西南 | 14 | 游牧民×9、游牧骑兵×5 |
| 东南 | 6 | 游牧民×2、剑士×2、游牧骑兵×1、德鲁伊×1 |

</details>

<details>
<summary>回合与登场</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| T1 蓝 | 部署出击队 | — |
| T10 红 | 红3 游牧民×2、游牧骑兵×1 (2,27) (1,27) (0,27) | — |
| T12 红 | 红3 游牧民×2、游牧骑兵×1 (26,26) (26,27) (15,28) | — |
| T13 红 | 红3 龙骑士×3 (26,0) (26,1) (26,2) | — |
| T15 红 | 红3 游牧民×2、游牧骑兵×1 (2,27) (1,27) (0,27) | — |
| T17 红 | 红3 游牧民×2、游牧骑兵×1 (26,26) (26,27) (15,28) | — |
| T20 红 | 红3 游牧民×2、游牧骑兵×1 (2,27) (1,27) (0,27) | — |
| T22 红 | 红3 游牧民×2、游牧骑兵×1 (26,26) (26,27) (15,28) | — |
| T23 红 | 红3 龙骑士×3 (26,0) (26,1) (26,2) | — |

</details>

<details>
<summary>区域与状态</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| 已置位 FLAG_CHAPTER18S_5 | 含分支 · 调用 Chapter18S_UpdateReinforcementState / 检查 Chapter18S_CheckReinforcements / 红1 游牧民×1 (15,14) / 红1 游牧骑兵×1 (17,14) / 红1 游牧民×1 (19,14) / 红1 游牧骑兵×1 (13,15) / 红1 游牧民×1 (21,15) / 红1 游牧骑兵×1 (12,17) / 红1 游牧民×1 (22,17) / 红1 游牧骑兵×1 (12,19) / 红1 游牧民×1 (22,19) / 红1 游牧骑兵×1 (12,21) / 红1 游牧民×1 (22,21) / 红1 游牧骑兵×1 (13,23) / 红1 游牧民×1 (21,23) / 红1 游牧骑兵×1 (15,24) / 红1 游牧民×1 (19,24) | FLAG_CHAPTER18S_6 |
| 已置位 FLAG_101 | 失败 | — |
| (14,15) 至 (20,15) | 含分支 · 检查 IsBluePhase | FLAG_CHAPTER18S_5 |
| (13,16) 至 (21,22) | 含分支 · 检查 IsBluePhase | FLAG_CHAPTER18S_5 |
| (14,23) 至 (20,23) | 含分支 · 检查 IsBluePhase | FLAG_CHAPTER18S_5 |

</details>

<details>
<summary>地图交互</summary>

| 触发 | 脚本内的动作与候选编组 | 事件标志 |
| --- | --- | --- |
| (4,3) 武器店 | `ShopItems_Unk_0866AA98` | — |
| (2,3) 道具店 | `ShopItems_Unk_0866AAB0` | — |
| (8,17) 访问 | 见关联事件文件 | — |
| (8,21) 访问 | 见关联事件文件 | — |
| (12,7) 访问 | 见关联事件文件 | — |
| (15,6) 访问 | 见关联事件文件 | — |
| (17,19) 制压 | — | FLAG_3 |

</details>

<details>
<summary>关联文件与地图资源</summary>

[chapterunits.c](../../../../gameinfo/chapterinfo/chapterunits.c) · [chapter18_s.c](../../../../gameinfo/chapterinfo/event_scripts/chapter18_s.c) · [common.c](../../../../gameinfo/chapterinfo/event_scripts/common.c) · [ch18b.c](../../../../gameinfo/chapterinfo/events/ch18b.c)

底图 `MapTsa_Ch18d`，地形 `MapAsset13_TsaConf`，变化表 `无`。

</details>

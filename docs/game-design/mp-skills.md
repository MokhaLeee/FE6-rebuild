# MP 技能与构筑设计 v1

> 设计稿，不是实现记录。
>
> 2026-12-01 v1.1 更新：消耗光环统一在战前计算并缓存；恢复光环在每阵营
> phase 开始时算好；`MpOverflow` 定为“吸收伤害”；敌人不参与“高达”构筑；
> 新 SID 统一 `SID_Mp*` 前缀。
>
> 2026-12-01 v1.2 更新：§0 增加实现进度；阀门 1 改成“减费是取高阶梯、
> 上限 3”，因为新增了 3/2/1 格 −1/−2/−3 的三个光环；光环框架抽成
> `src/SkillEffects/MapSkills/MpAura.c` 的一张表，加技能只要加一行。
>
> 2026-12-01 v1.3 更新：`ManaBurn` 已实现（敌人干扰类，保留 `SID_ManaBurn`
> 原名，不套 `SID_Mp*` 前缀）；命中结算时直接扣战斗快照的 MP。
>
> 2026-12-01 v1.4 更新：`MpSiphon` 已实现，走战斗内结算（每击按伤害的
> 25% 回 MP，单次上限 5，clamp 到池上限）。
>
> 依赖与背景：
> - MP 的存储、上限、消耗、每回合回复见 `docs/develop-notes/gaiden-magic-mp.md`；
> - 技能框架与“技能 = 触发器 + 决策”的原则见 `docs/game-design/技能分配.md`；
> - 当前 MP 只由 `GetUnitMpRecovery()` 按职业回复（外加光环），消耗走两个入口：
>   `GetGaidenWeaponMpCost()`（法术，每击）和 `GetCombatArtMpCost()`（战技，
>   每次攻击一次）；每阵营 phase 开始调用一次 `RecoverUnitMp()`。
>
> 目标：**单个技能只是零件；玩家把多个零件拼起来，在条件满足时把 MP
> 负循环翻成正循环。** 条件越苛刻，正循环可以越强；条件一破，循环立刻断。

## 0. 现状与设计前提

| 项 | 现状 | 实现 |
|---|---|---|
| 池上限 | 职业 12~30（物理 2026-12 整体上调），角色修正，`UNIT_MP_MAX` 99 只作安全钳 | 已有 |
| 每击消耗 | 2~5 MP，按 iid 查 `gGaidenWeaponCostList` | 已有 |
| 战技消耗 | 每次攻击 3~7 MP（`CombatArtInfo::mp_cost`），一次性 | 已有（`docs/game-design/combat-art.md`） |
| 每回合回复 | 职业表 2~3 + 光环，每阵营 phase 开始时回自己阵营 | 已有 |
| 每章 | 新建/跨章单位置满；SAV 不存 MP，SUS 存 | 已有 |
| 减费 | 自身 + 阶梯光环，`GetUnitMpCostReduction()` 是唯一入口（两个消费者共用） | §2.3 已实现 |
| 击杀/战后回复 | `MpHunter` / `MpVengeance` / `MpRefresh` | §2.1 已实现 |
| 低血联动 | `Vantage` / `Wrath` | §2.2 已实现 |
| 光环 | `{sid, kind, 数值槽, 范围槽}` 表，扫描与技能无关 | §2.3/§2.4 已实现 |
| 冷却/每回合一次 | 无框架 | 未实现 |

按现在的收支，一个 30 上限的贤者每回合打两发 Fire/Thunder 约花 4~6，
职业表回 3，净消耗 1~3，十来个回合就会见底。这就是“MP 紧俏”的来源，
也是构筑要解决的问题。

**设计底线**：不做常驻“回复 ≥ 消耗”。MP 自由必须绑定条件（击杀、低血、
站位、回合），并且有次数/叠加上限。否则 MP 系统退化成没有 MP。

## 1. 组合规则与模块角色

### 1.1 五个可构筑的旋钮

| 旋钮 | 现有落点 | 技能能做什么 |
|---|---|---|
| 池上限 | `GetUnitMaxStatusMp()` | +5/+10、临时超载 |
| 回复速率 | `GetUnitMpRecovery()` | 自身/光环 +回蓝 |
| 消耗 | `GetGaidenWeaponMpCost()`（法术）、`GetCombatArtMpCost()`（战技） | 减费、条件减费 |
| 触发条件 | 每阵营 phase | 击杀、战后、待机、被击 |
| 转化 | 无 | HP→MP、MP→护盾、溢出转护盾 |

两个消耗入口共用 `GetUnitMpCostReduction()` 这一个减费阀门，所以
「站在法师光环旁边」对物理职业放战技同样有效。

### 1.2 五条阀门（系统层先定死，防止叠乘爆炸）

1. **减费走阶梯、回复只相加，异类不乘**：减费光环是 3 格 −1 / 2 格 −2 /
   1 格 −3 的阶梯，**只取最强的那一个**（相加会在两个持有者之间叠成 −6），
   再叠加自身减费，总量上限 3；回复只做加法；不允许“回复量 × 减费”这种乘法。
2. **同一技能取高不叠加**：同一个光环两个持有者只算一次；不同光环按 kind
   决定取高（减费）还是相加（回复），每回合总回复封顶为 MP 上限的 50%。
3. **再动/免死/免费施法每回合一次**：用 EWRAM 表按 `unit->id` 记标志，
   章节开始和读档清零。`struct Unit` 已满（只剩 `0x32` 高 4 bit），不放
   单位结构里。击杀回蓝不按次数，而受“每回合总回复封顶 50%”约束。
4. **减费后最低 1**：`cost = max(1, base - reduction)`，表里没有的物品
   （0 费）保持免费。
5. **光环先算后读**：`GetMpAuraBonus(unit, kind)` 是唯一入口——消耗光环在
   定价时算（菜单每行每帧都会问价，所以扫描只做「距离 → 取格 → 阵营 →
   `SkillFastTester`」，绝不用会洗穿缓存池的 `SkillTester`），恢复光环在
   每阵营 phase 开始时算；施法者自己的技能在战斗里查战斗快照，受 Nihil 影响。

### 1.3 模块角色（拼高达的零件分类）

| 角色 | 作用 | 代表技能 |
|---|---|---|
| 引擎 | 产出 MP | `MpHunter`、`MpVengeance`、`BloodPact` |
| 燃料 | 降低消耗 | `MpCostDown`、`MpCostAura` |
| 传动 | 把击杀变成下一轮行动 | `MpHunter` + 再移动/再动 |
| 装甲 | 把低血风险换回来 | `Vantage`、`Wrath`、护盾/吸血 |
| 增幅 | 光环放大主 C | `MpRegenAura`、`MpCostAura` |

一套“高达”至少要有 **引擎 + 燃料** 两个模块，否则只是续航变长。

## 2. 技能清单

优先级：P0 = 最小闭环，P1 = 续航与减费，P2 = 光环与转化。
数值均为起始值，参数走 `skill-extra.c` 的 `SKILL_EFF0..3`。

### 2.1 击杀与战后（P0/P1）

| SID | 中文名 | 效果 | 参数 | 触发/条件 | 实现落点 |
|---|---|---|---|---|---|
| `SID_MpHunter` | 夺魔 | 主动攻击击杀敌人时回复 8 MP | EFF0=回复量 | 正手、`gBattleUnitA.result.foe_defeated` | `PostActionSkill_Mp` |
| `SID_MpVengeance` | 血偿 | 反手击杀回复 10 MP；自身 HP ≤ 50% 时改为 20 | EFF0=基础、EFF1=低血、EFF2=阈值 | 反手、`gBattleUnitB.result.foe_defeated` | `PostActionSkill_MpTarget` |
| `SID_MpRefresh` | 冥想 | 战斗后回复 2 MP；本场击杀时不触发（与击杀回蓝互斥） | EFF0=回复量 | 任意战斗后 | `PostActionSkill_Mp` |

- 两个 hook 都挂在 `gPostActionFuncs`（`src/SkillEffects/PostActionSkills/MpRecover.c`）：
  正手看 `gBattleUnitA.result.foe_defeated`、反手看 `gBattleUnitB.result.foe_defeated`
  并用 `GetUnit(gAction.target)` 取防守方。
- 回复由 MP 版地图动画应用（`src/Common/manim/MpAnim.c`，圣水特效 + 蓝色仪表 +
  `MP` 标记），`unit->mp` 随条逐点上浮；池已满时整个 hook 直接跳过，不播空动画。
- `MpRefresh` 与击杀回蓝互斥，是“稳定小回”对“击杀大回”的取舍，避免两者
  无条件叠加。
- 击杀回蓝不设次数限制（击杀本身有门槛），但受总回复封顶约束；冷却框架
  在 M4 做，优先给再动/免死类技能。

### 2.2 低血联动（P0）

| SID | 中文名 | 效果 | 参数 | 实现落点 |
|---|---|---|---|---|
| `SID_Vantage` | 埋伏 | HP ≤ 50% 被攻击时先制 | EFF0=阈值(50) | `BattleOrder.c` 的 `CheckVantageOrder()` |
| `SID_Wrath` | 怒 | HP ≤ 50% 时必杀 +30 | EFF0=暴击、EFF1=阈值(50) | `SkillEffects/BattleSkills/AttackerSkills.c` |

- 埋伏接在 `BattleUnwind()` 的 `UNWIND_VANTAGE` 位上，只对防守方 B 生效。
- `Wrath` 放在 `PreBattleCalc_AttackerSkills()`——`ComputeBattleUnitStats()` 每侧
  各跑一次，所以 A/B 都会判到；不能同时塞进 `DefenderSkills`，否则同一侧会加两次。
- 这两个技能本身不碰 MP，但和 `MpVengeance` 一起构成“低血反杀回蓝”的闭环。

### 2.3 减费（P1）

| SID | 中文名 | 效果 | 参数 | 实现落点 |
|---|---|---|---|---|
| `SID_MpCostDown` | 魔力节约 | 自身 gaiden 魔法每击消耗 -1，最低 1 | EFF0=减量 | `GetGaidenWeaponMpCost()` |
| `SID_MpCostAura` | 魔力共鸣 | 3 格内友军每击消耗 -1 | EFF0=减量、EFF1=范围(3) | `GetMpAuraBonus()` |
| `SID_MpCostAuraPlus` | 魔力共鸣+ | 2 格内友军每击消耗 -2 | EFF0=2、EFF1=2 | 同上 |
| `SID_MpCostAuraMax` | 魔力共鸣++ | 1 格内友军每击消耗 -3 | EFF0=3、EFF1=1 | 同上 |

- 三个光环是**一条阶梯**：越近越强，只取最强的那一个（取高，不相加），否则站在两个
  持有者旁边会叠成 -6。总减费上限 3、有价物品最低 1（`MP_COST_REDUCTION_MAX` /
  `MP_COST_MIN`）。
- 光环注册在 `src/SkillEffects/MapSkills/MpAura.c` 的表里：`{sid, kind, 数值槽, 范围槽}`，
  加新光环 = 加一行 + 一个 SID，扫描代码不动。
- `GetGaidenWeaponMpCost()` 是菜单可用性、战斗扣费、`CheckCanContinueAttack()`
  共用的唯一入口，改这一处全链路生效。
- **光环按需扫描，不落缓存**：菜单每行每帧都会问价、战斗每次命中也会问，所以
  `GetMpAuraBonus()` 只做「距离过滤 → 取格子 → 阵营 → `SkillFastTester`」，
  最多 24 次很便宜的循环；用 `SkillTester()` 反而更慢（`GetSkillList()` 的缓存池
  只有几个槽，扫 24 个邻居会把缓存洗穿）。
- **Nihil**：战斗里施法者是 `gBattleUnitA/B.unit` 拷贝，自身 `MpCostDown` 查
  `BattleSkillTester()`（战斗快照），否则对方的虚无封不住它；邻军光环按上游
  `PreBattleCalcAuraEffect()` 的语义不受影响。

### 2.4 回蓝（P1/P2）

| SID | 中文名 | 效果 | 参数 | 实现落点 |
|---|---|---|---|---|
| `SID_MpRegen` | 灵脉 | 每回合自身额外回复 2 MP | EFF0=回复量 | `GetUnitMpRecovery()` |
| `SID_MpRegenAura` | 回响 | 3 格内友军每回合额外回复 1 MP | EFF0=回复量、EFF1=范围(3) | `GetMpAuraBonus(MP_AURA_RECOVER)` |

- 已实现的做法：`GetUnitMpRecovery()` = 职业表基础值 + 自身 `SID_MpRegen` 的
  `SKILL_EFF0` + `GetMpAuraBonus(unit, MP_AURA_RECOVER)`，由 `RecoverUnitMp()`
  在每阵营 phase 开始时按上限 clamp。
- 自身技能与光环**相加**（2 + 2 + 1 = 5）；恢复类光环彼此也相加（不同技能可以叠，
  比如一个 +1、一个 +2），只有同一技能多人持有取高——与减费阶梯相反，见 §1.2。
- “每回合总回复封顶为上限的 50%”还没做，当前只 clamp 到上限。

### 2.5 转化与溢出（P2）

| SID | 中文名 | 效果 | 参数 | 实现落点 |
|---|---|---|---|---|
| `SID_BloodPact` | 血祭 | 每回合一次，支付 3 HP 换 2 MP，不能致死 | EFF0=HP、EFF1=MP | phase tick 或菜单技能 |
| `SID_MpSiphon` | 汲魂 | 造成伤害的 25% 转 MP，每次最多 5 | EFF0=比例、EFF1=上限 | `BattleHit.c` 的 `BattleApplyMpSiphon()` |
| `SID_MpOverflow` | 魔力溢出 | 回复超过上限的部分转伤害吸收护盾，上限 10，持续一场战斗 | EFF0=上限 | `RecoverUnitMp()` 溢出分支 + 命中伤害结算 |

- `BloodPact` 需要“每回合一次”标志，是 M4 冷却框架的第一个用户。
- `MpSiphon` 在战斗内结算：命中伤害结算时按**实际造成伤害**的
  `SKILL_EFF0`% 给攻击者回 MP，单次最多 `SKILL_EFF1`，并 clamp 到池上限；
  写的是 `bu->unit.mp`，战后由 `battle_to_unit_hook()` 写回真单位。Devil
  反噬（打自己）不算“造成伤害”，不触发；Nihil 通过战斗快照封住。
- `MpOverflow` 的护盾**吸收伤害**：命中伤害结算时先扣护盾、护盾空了再扣
  HP；护盾量进 `BattleUnit` 或按单位 id 的 EWRAM 表，战后清空。它让
  “回复 > 上限”不再是浪费，给另一条构筑路线。

### 2.6 敌人与反制（P2，可选）

| SID | 中文名 | 效果 | 参数 | 用途 |
|---|---|---|---|---|
| `SID_ManaBurn` | 燃魔 | 攻击命中时扣目标 3 MP | EFF0=扣除量 | 敌人术士，专门打光环辅助 |
| `SID_AuraBreak` | 禁域 | 3 格内敌方光环失效 | EFF0=范围 | Boss 反制阵地流 |

- **敌人不参与“高达”构筑**：不给击杀回蓝、光环叠加、再动滚雪球。只给
  干扰/反制技能：普通术士带 `ManaBurn`，Boss 带 `AuraBreak`。
- 敌人技能遵守“可读、可反制”：图标和名字可见，效果有提示；普通敌人
  1 个、精英 2 个、Boss 3 个，沿用 `技能分配.md` 的约定。
- `ManaBurn` 落在命中结算（`src/Core/BattleSys/BattleHit.c` 的
  `BattleApplyManaBurn()`）：每次命中的 `BattleUnit` 拷贝扣 `SKILL_EFF0`
  MP，反手时也生效；目标在本次交战中剩余 MP 变少，付不起 gaiden 法术就
  打不出反手。战后由 `battle_to_unit_hook()` 写回真单位，Nihil 通过战斗
  快照封住。未实现的是 `AuraBreak`。

### 2.7 分配建议

固定技能位有限（`gSkillJTable` / `gSkillPTable` 每项 2 个），复杂机制放
人物固定或 RAM 学习池。建议：

| 技能 | 优先给 | 理由 |
|---|---|---|
| `MpHunter` | 法师/贤者、盗贼、刺客 | 高机动收割，滚雪球引擎 |
| `MpVengeance` | 暗法师、德鲁伊、龙人 | 低血反手，和 `Vantage`/`Wrath` 同池 |
| `MpRefresh` | 神官/修女、吟游诗人 | 辅助续航，稳定小回 |
| `Vantage` | 剑士/剑圣、狂战士 | 低血先制 |
| `Wrath` | 狂战士、勇士、剑圣 | 低血暴击 |
| `MpCostDown` | 贤者、德鲁伊、主教 | 主 C 减费 |
| `MpRegen` | 法师/贤者 | 自身续航 |
| `MpRegenAura` | 神官/修女、吟游诗人、舞者 | 光环辅助 |
| `MpCostAura` | 吟游诗人、舞者、主教 | 光环辅助 |
| `BloodPact` | 暗法师、德鲁伊 | 血魔法主题 |
| `MpSiphon` | 德鲁伊、暗法师 | 伤害转 MP |
| `MpOverflow` | 贤者、主教 | 高阶续航 |

原则：引擎/装甲给战斗职业，光环给辅助职业；一个人只拿 1 个引擎 + 1 个
传动，避免单角色自闭环（那就不是“拼”了）。

## 3. 构筑示例

### 3.1 残血法术反手流（P0 即可拼出）

| 模块 | 技能 |
|---|---|
| 装甲 | `Vantage` 埋伏 |
| 增幅 | `Wrath` 怒 |
| 引擎 | `MpVengeance` 血偿 |
| 保险 | 护盾/吸血类（现有 `Lifetaker` 等） |

**循环**：主动压血 → 敌人来打 → 埋伏先攻 + 怒高暴击 → 反杀回 10~20 MP
→ 下回合继续。质变是“低血从危险变成最强状态”。

**阀门/弱点**：低血极易死；回血技能会把你拉出低血区间，玩家要自己控血；
高 HP/高防敌人反杀不了就断链。

### 3.2 正手斩杀滚雪球

| 模块 | 技能 |
|---|---|
| 引擎 | `MpHunter` 夺魔 |
| 传动 | 再移动 + 击杀再动（每回合一次） |
| 燃料 | `MpCostDown` 魔力节约 |
| 输出 | 高消耗法术 |

**循环**：杀一个 → 回 8 MP + 再移动 → 继续杀。开阔地图强，狭窄地形/高防
阵容前断链。

### 3.3 辅助光环阵地流

| 模块 | 技能 |
|---|---|
| 增幅 | `MpRegenAura` 回响（+1/回合） |
| 燃料 | `MpCostAura` 魔力共鸣（-1） |
| 主 C | 高消耗法术 |
| 辅助 | 再动/治疗，保住光环位 |

**循环**：主 C 站在辅助 3 格内，消耗 2-1=1，回复 3+1=4，净 +3/回合。
最“阵地战”的高达；辅助占一个单位位、不能攻击，被分离/击退/禁域就断。

### 3.4 血祭转化流

| 模块 | 技能 |
|---|---|
| 引擎 | `BloodPact` 血祭（HP→MP） |
| 装甲 | `Wrath` / `Vantage` |
| 回血 | 吸血类 |
| 溢出 | `MpOverflow` 魔力溢出 |

**循环**：主动压血进怒/埋伏 → 血祭把 HP 换成 MP → 伤害吸回 HP → 溢出转
护盾。把“低血”从被动条件变成主动资源。

## 4. 数值基线

| 项 | 建议起始值 | 备注 |
|---|---|---|
| 击杀回蓝 | 8~15 | 约半管，30 上限下 2~4 杀回满；已实现 8 |
| 反手低血击杀 | 20 | 高条件高回报；已实现 10 / 低血 20 |
| 战后回蓝 | 2 | 与击杀回蓝互斥；已实现 2 |
| 自身每回合回蓝 | +2 | 与职业表叠加 |
| 光环回蓝 | +1 | 同一技能取高，不同技能相加 |
| 光环减费 | −1 / −2 / −3 | 3 格 / 2 格 / 1 格，阶梯取最强 |
| 减费总量上限 | 3 | `MP_COST_REDUCTION_MAX` |
| 减费下限 | 1 | `max(1, base - reduction)` |
| 每回合回复封顶 | 上限的 50% | 需要新增，当前只 clamp 到上限 |
| 战技 MP | 3~7 / 次攻击（一次性） | `docs/game-design/combat-art.md` |
| 低血阈值 | HP ≤ 50% | 与现有 FE 习惯一致 |
| 血祭 | 3 HP → 2 MP，每回合一次 | 不能致死 |
| 汲魂 | 伤害 25%，每次最多 5 | 单次上限防爆发 |
| 溢出护盾 | 最多 10 | 吸收伤害，持续一场战斗 |

## 5. 实现落点与依赖

| 能力 | 代码位置 | 状态 |
|---|---|---|
| 击杀/战后回蓝 | `src/SkillEffects/PostActionSkills/MpRecover.c`（`PostActionSkill_Mp` / `_MpTarget`） | 已实现 |
| MP 动画 | `src/Common/manim/MpAnim.c`（圣水特效 + 蓝色仪表 + `MP` 标记） | 已实现 |
| 埋伏 | `src/Core/BattleSys/BattleOrder.c` 的 `CheckVantageOrder()` | 已实现 |
| 怒 | `src/SkillEffects/BattleSkills/AttackerSkills.c` | 已实现 |
| 减费（自身 + 阶梯光环） | `src/Core/GaidenMagic/gaiden-magic.c` 的 `GetGaidenWeaponMpCost()` | 已实现 |
| 光环框架 | `src/SkillEffects/MapSkills/MpAura.c` 的 `GetMpAuraBonus()` | 已实现（两种 kind） |
| 每回合回蓝 | `src/Core/UnitHooks/StatusGetter.c` 的 `GetUnitMpRecovery()` + `MpRecovery.c` | 已实现（职业 + 光环） |
| 燃魔 | `src/Core/BattleSys/BattleHit.c` 的 `BattleApplyManaBurn()` | 已实现 |
| 汲魂 | `src/Core/BattleSys/BattleHit.c` 的 `BattleApplyMpSiphon()` | 已实现 |
| 战前邻域扫描 | `src/SkillEffects/BattleSkills/AuraEffect.c` | 框架已移植，技能块未做 |
| 每回合一次/冷却 | 需要 EWRAM 表（按 `unit->id`） | 未实现 |
| 血祭 / 溢出护盾 | 见 §2.5 | 未实现 |
| 技能数据 | `include/constants/skills.h`、`gameinfo/skillsys/skill-extra.c`、`skill-info.c` | 按表分配 |

## 6. 实现顺序（里程碑）

| 里程碑 | 内容 | 状态 |
|---|---|---|
| M1 | `Vantage` + `Wrath` + `MpHunter` + `MpVengeance` | 已实现 |
| M2 | `MpRefresh` + `MpCostDown` + 减费阶梯 + `MpRegen` | 已实现 |
| M3 | 光环框架 + `MpRegenAura` + `MpCostAura` | 已实现（表驱动，扫描按需） |
| M4 | 冷却/每回合一次框架 + `BloodPact` | 未实现 |
| M5 | `MpSiphon` + `MpOverflow` + 敌人技能 | 部分实现（`ManaBurn`、`MpSiphon`；其余未实现） |

每个里程碑都保持 `make all` 可编译、无 `__aeabi` 除法；运行期验证按仓库
约定需要用户同意后才跑。

## 7. 风险与待决问题

**风险**

1. **无限循环**：击杀回蓝 + 再动 + 减费叠满可能一回合清场。靠“每回合一次 +
   回复封顶 + 减费最低 1”压住。
2. **光环叠乘**：多个辅助叠光环会让主 C 完全无消耗。减费靠“阶梯取高 + 总量
   上限 3”，回复靠“同一技能取高 + 上限 clamp”。
3. **存档**：冷却/护盾这类跨回合状态一旦引入，都放 EWRAM，不落存档；章节开始
   和读档必须清零，否则会跨章残留。
4. **性能**：`GetGaidenWeaponMpCost()` 在菜单每行每帧、战斗每次命中都会被调用，
   光环扫描必须保持廉价（`SkillFastTester` + 距离前置判断），不要改成
   `SkillTester`、也不要在里面做全图遍历。
5. **AI**：敌人也会走 `gPostActionFuncs`（`ai_perform.c`），但设计上不给
   敌人击杀回蓝/光环叠加，避免 AI 滚雪球变得不可读或过强。

**已定**

- 光环按需扫描（`GetMpAuraBonus`），不落 EWRAM 缓存：扫描本身足够廉价，省掉
  一份跨回合状态和它的清零逻辑。
- 减费是阶梯（3/2/1 格 −1/−2/−3），只取最强的一个；回复光环是不同技能相加。
- 施法者自身技能在战斗里查战斗快照，受 Nihil 影响；邻军光环不受影响。
- `MpOverflow` 的护盾吸收伤害，命中时先于 HP 扣除。
- 敌人只做干扰/反制技能，不参与构筑。
- 新 SID 统一 `SID_Mp*` 前缀，放在 `skills.h` 的“MP skills”组。
- **战技是第二个 MP 消费者**：每次攻击一次性扣 3~7 MP，不按 hit 计；
  耐久仍按 per hit 扣，但数据全部回到 1。物理职业的池和回复因此整体上调
  （基础 12~20、转职 22~30；回复 2~3），施法职业不动。
  见 `docs/game-design/combat-art.md`。

**待决**

- 护盾是否显示在战斗预览/血条上：不显示也能玩，但玩家可能困惑。
- 光环缓存的刷新时机：单位移动/再移动/被救出后，菜单侧缓存何时重算。
- 恢复光环是否也进战前快照（目前设计是每 phase 算，不跟战斗走）。

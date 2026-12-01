# MP 技能与构筑设计 v1

> 设计稿，不是实现记录。
>
> 2026-12-01 v1.1 更新：消耗光环统一在战前计算并缓存；恢复光环在每阵营
> phase 开始时算好；`MpOverflow` 定为“吸收伤害”；敌人不参与“高达”构筑；
> 新 SID 统一 `SID_Mp*` 前缀。
>
> 依赖与背景：
> - MP 的存储、上限、消耗、每回合回复见 `docs/gaiden-magic-mp.md`；
> - 技能框架与“技能 = 触发器 + 决策”的原则见 `docs/game-design/技能分配.md`；
> - 当前 MP 只由 `GetUnitMpRecovery()` 按职业回复，消耗只走
>   `GetGaidenWeaponMpCost()`，每阵营 phase 开始调用一次 `RecoverUnitMp()`。
>
> 目标：**单个技能只是零件；玩家把多个零件拼起来，在条件满足时把 MP
> 负循环翻成正循环。** 条件越苛刻，正循环可以越强；条件一破，循环立刻断。

## 0. 现状与设计前提

| 项 | 现状 |
|---|---|
| 池上限 | 职业 6~30，角色修正，`UNIT_MP_MAX` 99 只作安全钳 |
| 每击消耗 | 2~5 MP，按 iid 查 `gGaidenWeaponCostList` |
| 每回合回复 | 职业表 1~3，每阵营 phase 开始时回自己阵营 |
| 每章 | 新建/跨章单位置满；SAV 不存 MP，SUS 存 |
| 减费 | 无；`GetGaidenWeaponMpCost()` 是唯一入口 |
| 击杀/战后回复 | 无 |
| 光环 | 无框架 |
| 冷却/每回合一次 | 无框架 |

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
| 消耗 | `GetGaidenWeaponMpCost()` | 减费、条件减费 |
| 触发条件 | 每阵营 phase | 击杀、战后、待机、被击 |
| 转化 | 无 | HP→MP、MP→护盾、溢出转护盾 |

### 1.2 五条阀门（系统层先定死，防止叠乘爆炸）

1. **同类加法，异类不乘**：减费只做加法（上限 -2），回复只做加法；
   不允许“回复量 × 减费”这种乘法。
2. **光环取高不叠加**：同一种光环多个来源只取最高值；不同光环可叠，
   但每回合总回复封顶为 MP 上限的 50%。
3. **再动/免死/免费施法每回合一次**：用 EWRAM 表按 `unit->id` 记标志，
   章节开始和读档清零。`struct Unit` 已满（只剩 `0x32` 高 4 bit），不放
   单位结构里。击杀回蓝不按次数，而受“每回合总回复封顶 50%”约束。
4. **减费后最低 1**：`cost = max(1, base - reduction)`。
5. **光环先算后读**：消耗光环在战斗初始化（战前）算好缓存，恢复光环在
   每阵营 phase 开始时算好；每击扣费和回蓝 getter 只读缓存，不在热路径
   里遍历全图友军。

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
| `SID_MpHunter` | 夺魔 | 主动攻击击杀敌人时回复 8 MP | EFF0=回复量 | 正手、`gBattleUnitA.result.foe_defeated` | post-action hook（正手） |
| `SID_MpVengeance` | 血偿 | 反手击杀回复 10 MP；自身 HP ≤ 50% 时改为 20 | EFF0=基础、EFF1=低血、EFF2=阈值 | 反手、`gBattleUnitB.result.foe_defeated` | post-action hook（目标侧） |
| `SID_MpRefresh` | 冥想 | 战斗后回复 2 MP；本场击杀时不触发（与击杀回蓝互斥） | EFF0=回复量 | 任意战斗后 | post-action hook |

- 正手/反手都在 `gPostActionFuncs` 里做，复用
  `src/SkillEffects/PostActionSkills/HealAfterAction.c` 的模式：
  `gAction.id == ACTION_COMBAT`，正手看 `gBattleUnitA.result.foe_defeated`，
  反手看 `gBattleUnitB.result.foe_defeated` 并用 `GetUnit(gAction.target)`
  取防守方。
- `MpRefresh` 与击杀回蓝互斥，是“稳定小回”对“击杀大回”的取舍，避免两者
  无条件叠加。
- 击杀回蓝不设次数限制（击杀本身有门槛），但受总回复封顶约束；冷却框架
  在 M4 做，优先给再动/免死类技能。

### 2.2 低血联动（P0）

| SID | 中文名 | 效果 | 参数 | 实现落点 |
|---|---|---|---|---|
| `SID_Vantage` | 埋伏 | HP ≤ 50% 被攻击时先制 | EFF0=阈值(50) | `BattleOrder.c` 的 `BattleUnwind()` 设 `UNWIND_VANTAGE` |
| `SID_Wrath` | 怒 | HP ≤ 50% 时必杀 +30 | EFF0=暴击、EFF1=阈值(50) | `PreBattleCalc.c` 的暴击计算 |

- `BattleOrder.c` 里 `UNWIND_VANTAGE` 位和 4 槽表已经留好，注释明确说
  “fe8u 是技能驱动，FE6 列表还没有这个技能”，接上即可。
- 埋伏只对防守方 B 生效（被攻击方）；`Wrath` 对 A/B 都按各自 HP 判定。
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
- **消耗光环在战前算好**：`SetupBattleSkillList()` 之后遍历攻击者/防守者
  ±N 格友军，把 `mp_cost_reduction` 缓存进 `BattleUnit`（或按单位 id 的
  EWRAM 表）；战斗内 `GetGaidenWeaponMpCost()` 只读缓存，不在每击热路径
  里遍历。
- 菜单和战斗预览没有 `BattleUnit`：打开菜单时实时算一次，或在单位移动
  结束时刷新该单位的 EWRAM 缓存；反正菜单不是热路径。

### 2.4 回蓝（P1/P2）

| SID | 中文名 | 效果 | 参数 | 实现落点 |
|---|---|---|---|---|
| `SID_MpRegen` | 灵脉 | 每回合自身额外回复 2 MP | EFF0=回复量 | `GetUnitMpRecovery()` |
| `SID_MpRegenAura` | 回响 | 3 格内友军每回合额外回复 1 MP，取高不叠 | EFF0=回复量、EFF1=范围 | phase tick 缓存 + `GetUnitMpRecovery()` |

- 恢复光环在每阵营 phase 开始时算一次
  （`TickActiveFactionTurnAndListStatusHeals()` 里），给当前阵营单位写
  `mp_regen_bonus` 到 EWRAM 表；`GetUnitMpRecovery()` 只读缓存 + 自身技能，
  不实时遍历。
- 总回复封顶为上限的 50%，需要在 `RecoverUnitMp()` 里新增封顶逻辑
  （当前只 clamp 到上限）。

### 2.5 转化与溢出（P2）

| SID | 中文名 | 效果 | 参数 | 实现落点 |
|---|---|---|---|---|
| `SID_BloodPact` | 血祭 | 每回合一次，支付 3 HP 换 2 MP，不能致死 | EFF0=HP、EFF1=MP | phase tick 或菜单技能 |
| `SID_MpSiphon` | 汲魂 | 造成伤害的 25% 转 MP，每次最多 5 | EFF0=比例、EFF1=上限 | 战后/战斗内写 `bu->unit.mp` |
| `SID_MpOverflow` | 魔力溢出 | 回复超过上限的部分转伤害吸收护盾，上限 10，持续一场战斗 | EFF0=上限 | `RecoverUnitMp()` 溢出分支 + 命中伤害结算 |

- `BloodPact` 需要“每回合一次”标志，是 M4 冷却框架的第一个用户。
- `MpSiphon` 如果在战斗内结算，操作 `bu->unit.mp`，靠
  `battle_to_unit_hook()` 写回真单位；如果在战后结算，直接操作真单位。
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
| 击杀回蓝 | 8~15 | 约半管，30 上限下 2~4 杀回满 |
| 反手低血击杀 | 20 | 高条件高回报 |
| 战后回蓝 | 2 | 与击杀回蓝互斥 |
| 自身每回合回蓝 | +2 | 与职业表叠加 |
| 光环回蓝 | +1 | 取高不叠 |
| 光环减费 | -1 | 取高不叠 |
| 减费下限 | 1 | `max(1, base - reduction)` |
| 每回合回复封顶 | 上限的 50% | 需要新增，当前只 clamp 到上限 |
| 低血阈值 | HP ≤ 50% | 与现有 FE 习惯一致 |
| 血祭 | 3 HP → 2 MP，每回合一次 | 不能致死 |
| 汲魂 | 伤害 25%，每次最多 5 | 单次上限防爆发 |
| 溢出护盾 | 最多 10 | 吸收伤害，持续一场战斗 |

## 5. 实现落点与依赖

| 能力 | 代码位置 | 依赖/新增 |
|---|---|---|
| 击杀回蓝（正/反手） | `src/SkillEffects/PostActionSkills/` 新增文件，挂 `gPostActionFuncs` | 无，复用 `HealAfterAction.c` 模式 |
| 战后回蓝 | 同上 | 无 |
| 埋伏 | `src/Core/BattleSys/BattleOrder.c` 的 `BattleUnwind()` | `UNWIND_VANTAGE` 位已存在 |
| 怒 | `src/Core/BattleSys/PreBattleCalc.c` 暴击计算 | 无 |
| 减费 | `src/Core/GaidenMagic/gaiden-magic.c` 的 `GetGaidenWeaponMpCost()` | 战前缓存光环减费；菜单实时算 |
| 每回合回蓝 | `src/Core/UnitHooks/StatusGetter.c` / `MpRecovery.c` | 光环缓存 |
| 光环框架 | 战前/phase tick 算好 EWRAM 缓存，getter 只读 | M3 统一做 |
| 每回合一次/冷却 | 新增 EWRAM 表（按 `unit->id`） | M4 统一做，章节开始/读档清零 |
| 血祭 | phase tick 或菜单技能 | 冷却框架 |
| 汲魂 | 战后/战斗内写 `bu->unit.mp` | 注意 `battle_to_unit_hook()` 写回 |
| 溢出护盾 | `RecoverUnitMp()` 溢出分支 + 命中伤害结算先扣护盾 | 新增护盾存储；预览显示可选 |
| 技能数据 | `include/constants/skills.h`（SID）、`gameinfo/skillsys/skill-extra.c`（参数）、`skill-jtable.c` / `skill-ptable.c`（分配） | 按表分配 |
| MP 上限提升 | `src/Core/UnitHooks/UnitMaxStatus.c` | 无 |

## 6. 实现顺序（里程碑）

| 里程碑 | 内容 | 产出 |
|---|---|---|
| M1 | `Vantage` + `Wrath` + `MpHunter` + `MpVengeance` | 最小闭环：低血反杀回蓝 |
| M2 | `MpRefresh` + `MpCostDown` + `MpRegen` | 续航与减费，单体可用 |
| M3 | 光环框架（战前/phase tick 缓存）+ `MpRegenAura` + `MpCostAura` | 辅助角色参与构筑 |
| M4 | 冷却/每回合一次框架 + `BloodPact` | 转化流可用 |
| M5 | `MpSiphon` + `MpOverflow` + 敌人技能 | 完整体系与反制 |

每个里程碑都保持 `make all` 可编译、无 `__aeabi` 除法；运行期验证按仓库
约定需要用户同意后才跑。

## 7. 风险与待决问题

**风险**

1. **无限循环**：击杀回蓝 + 再动 + 减费叠满可能一回合清场。靠“每回合一次 +
   回复封顶 + 减费最低 1”压住。
2. **光环叠乘**：多个辅助叠光环会让主 C 完全无消耗。靠“同类取高 + 总回复
   封顶”压住。
3. **存档**：冷却/光环 buff/护盾都在 EWRAM，不落存档；章节开始和读档必须
   清零，否则会跨章残留。
4. **性能**：光环判定不要放每击热路径，放 phase tick 或战斗初始化缓存。
5. **AI**：敌人也会走 `gPostActionFuncs`（`ai_perform.c`），但设计上不给
   敌人击杀回蓝/光环叠加，避免 AI 滚雪球变得不可读或过强。

**已定**

- 消耗光环在战前算好并缓存；恢复光环在每阵营 phase 开始时算好；getter
  只读缓存。
- `MpOverflow` 的护盾吸收伤害，命中时先于 HP 扣除。
- 敌人只做干扰/反制技能，不参与构筑。
- 新 SID 统一 `SID_Mp*` 前缀，放在 `skills.h` 新增的“MP skills”组。

**待决**

- 护盾是否显示在战斗预览/血条上：不显示也能玩，但玩家可能困惑。
- 光环缓存的刷新时机：单位移动/再移动/被救出后，菜单侧缓存何时重算。
- 恢复光环是否也进战前快照（目前设计是每 phase 算，不跟战斗走）。

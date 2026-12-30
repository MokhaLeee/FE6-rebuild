# 技能资源目录

> 静态快照 · FE6-rebuild \`444925ef\` 与移植指南指定的 \`~/fe8u-cskillsys-kernel\` 主线 \`4c31c1c0\`。服务于 [整体玩法](gameplay-design.md) 和 [首批组合](skill-combos.md)。按 B 偏 C 评估，允许强力组合。没有修改 ROM、分配表或技能行为。

## 1. 读完先做什么

**优先补齐伏怒的取得途径。** 埋伏和怒都已有计算逻辑，但只有埋伏在罗伊的学习池。其次补警戒的实际回避效果。无限祈祷可复用现成的被动战后回血，主要缺口是致死拦截和发动率修正。

| 范围 | 统计结果 | 判断依据 |
| --- | --- | --- |
| FE6 编号 | 51 项，资料表 43 项 | [SID](../../include/constants/skills.h) 排除 NONE，对照 [技能资料](../../gameinfo/skillsys/skill-info.c) |
| FE6 效果 | 44 项有逻辑，1 项仅见演出，6 项占位 | 排除测试代码。逻辑存在不保证能取得或实际触发 |
| FE6 分配 | 10 项有固定分配，11 项仅在学习池，30 项两者皆无 | 按技能去重。固定与学习池重叠 1 项 |
| FE6 有逻辑的 44 项 | 9 项固定，5 项仅学习池，30 项未入表 | 实际主线获得情况还要看出击角色、武器及授予事件 |
| 上游编号 | 527 项，含 28 项 COMBAT_ | 三份枚举、生成头、技能说明的名字集合一致。战技条目只列作对照 |
| 跨库对照 | 35 项同名，4 项改名对应，12 项 FE6 无直接同名或别名，488 项上游无 FE6 对应编号 | 按名字及明确别名配对，不能推断效果相同，也不能视作全部待移植 |

### 1.1 首批组合的缺口

| 目标 | FE6 可复用 | 上游证据与处理建议 |
| --- | --- | --- |
| 单飞回避 | AlertStance 待机入口，当前固定给圣骑士 | **待修改**。补回避状态、过期和资料。BlowDuelist 仅主动时生效，不能替代警戒 |
| 常驻、剑与孤立回避 | 暂无对应 SID | **待移植**。Avoid +10 或 Vigilance +20 选一作为基础，AvoidSword 持剑 +20，Tantivy 三格无友军时命中、回避各 +10。只想要回避时删去命中部分 |
| 回避戒指 | 独立于技能学习池 | **待新增**。上游 \`include/kernel/shield.h\` 和 \`Kernel/Wizardry/Misc/Shield/Source/ShieldCore.c\` 提供装备加成与附带技能思路。优先选择直接加回避或授予技能其中一种，避免同一件饰品重复结算 |
| 伏怒 | Vantage、Wrath 的半血边界都含等号，怒 +30 | **待分配**。先让一人能同时获得两者。上游帮助写怒 +20，移植时保留本地规则 |
| 全距离反击、迎击命中 | BlowUncanny 的主动命中可作实现样板 | **待新增候选**。上游目录未发现直接等价项。Counter、CounterMagic 是反伤，不能解决反击射程。先判反击资格，再排先攻 |
| 无限祈祷 | MysticBoost 固定回血 6，EndlessVitality 回复最大 HP 的 20%，两者均有防守方路径 | **待移植并修改**。Inori 按幸运判定，致死时留 1 并结束战斗。FE6 版应明确要求此次受击前 HP > 1，战斗结束仍走防守方回复 |
| 发动率强化 | 需统一概率技能入口 | **待移植**。RightfulKing +10、RightfulGod +30、RightfulArch 必发。上游普通判定走 Roll2RN，显示值不一定等于实际概率。若希望与组合文档的独立概率示例一致，需先确定掷骰规则 |
| 不纳入本轮 | 不删除任何既有 SID | **待淘汰或合并候选**。排除 Summon、造地形与天气控制链。单纯重复的回避档位可合并成成长阶梯。保留正常地图机关、移动与换位 |

上游重点复核位置均相对上述 kernel 根目录。祈祷看 \`Kernel/Wizardry/Core/BattleSys/Source/BattleHitAttr.c\` 的 CheckBattleInori 与同目录 BattleHit.c 的致死分支。发动率看 \`Kernel/Wizardry/Misc/SkillEffects/Misc/SkillActRate.c\`。回避看 PreBattleCalc.c 与 \`Data/SkillSys/Source/SkillExtraInfo.c\`。FE6 已在 [行动后处理](../../src/Common/action/post-action.c) 注册主动和被动两条回复路径，Lifetaker 只奖励主动击杀。

### 1.2 后续流派可以从哪里开始

| 玩法 | FE6 基础 | 上游检索词 | 优先核对 |
| --- | --- | --- | --- |
| 吸血、反伤、满血 | HpDrain、MysticBoost | Sol、Counter、CounterMagic、Multiscale | 逐击和战后时点、反伤是否重复触发 |
| 击杀连动与机动 | MpHunter、MovePass | Galeforce、CantoPlus、Reposition | 再移动、追加攻击、完整再行动分开处理 |
| 连击与爆发 | Wrath、BlowKilling | Adept、Astra、Luna、DoubleLion | 追加攻击是否再次消耗资源 |
| 远射与 MP | RangeBonus 系列、MpSiphon、减费光环 | MagicEye、PointBlank、StaffSavant | 见[射程与 Shield 提案](gameplay-design.md)第 4.3～4.4 节，最大和最小射程分别看，减费光环取高 |
| 光环与异常 | MpRegenAura、Chill 系列 | DriveStr、SpurSpd、PoisonPoint | 范围、叠加和减益持续时机 |
| 经济成长 | 暂无直接对应编号 | Paragon、Aptitude、Bargain、Despoil | 发放时机与收益来源 |

## 2. FE6 逐项清单

资料、逻辑、分配各自独立。效果按源码和 [参数表](../../gameinfo/skillsys/skill-extra.c) 记录。除注明缺资料或占位者外均有资料登记。入口列给出代表性文件，便于追查。所有编号省略 SID_ 前缀。

[人物固定](../../gameinfo/skillsys/skill-ptable.c) 与 [职业固定](../../gameinfo/skillsys/skill-jtable.c) 记录已有分配。[学习表](../../gameinfo/skillsys/skill-learn-table.c) 当前公共池为空，只有罗伊的 12 项个人列表，部分用于准备画面展示。入池只代表能记录学习状态，未确认主线有实际授予渠道。不要为整理清单重排存档位。

### 已见固定分配（10）

| 编号 | 技能 | 状态 | 效果或缺口 | 分配 | 上游 | 入口 |
| --- | --- | --- | --- | --- | --- | --- |
| 02 | `MagBonus` | 有逻辑 | 魔力 +2 | PID_LILINA | MagBonus | [StatusGetter](../../src/Core/UnitHooks/StatusGetter.c) |
| 10 | `BlowDeath` | 有逻辑 | 主动用物理攻击时攻击 +6 | JID_CAVALIER | BlowDeath | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 17 | `RangeBonusBow1` | 有逻辑 | 弓最大射程 +1 | JID_ARCHER、JID_ROY | RangeBonusBow1 | [range-getter](../../src/Core/WeaponRange/range-getter.c) |
| 18 | `RangeBonusBow2` | 有逻辑 | 弓最大射程 +2 | JID_SNIPER、JID_SNIPER_F | RangeBonusBow2 | [range-getter](../../src/Core/WeaponRange/range-getter.c) |
| 24 | `AlertStance` | 仅演出 | 待机触发演出，未见回避写入，缺资料项 | JID_PALADIN | AlertStance | [AlertStance](../../src/SkillEffects/PostActionSkills/AlertStance.c) |
| 25 | `Lifetaker` | 有逻辑 | 主动战斗击杀后回复最大 HP 的 25% | PID_MARCUS、罗伊学习池 | Lifetaker | [HealAfterAction](../../src/SkillEffects/PostActionSkills/HealAfterAction.c) |
| 29 | `MoveDetailedReport` | 有逻辑 | HP 达 50% 时形成两格移动阻挡 | JID_DEMONDRAGON | DetailedReport | [mapmovement](../../src/Common/mapwork/mapmovement.c) |
| 30 | `HealingFocus` | 有逻辑 | 菜单自疗，回复量按最大 HP 的 100% 计算 | JID_ROY | HealingFocus | [HealingFocus](../../src/SkillEffects/MenuSkills/HealingFocus.c) |
| 33 | `MpHunter` | 有逻辑 | 主动击杀回复 8 MP | PID_ROY | — | [MpRecover](../../src/SkillEffects/PostActionSkills/MpRecover.c) |
| 42 | `ManaBurn` | 有逻辑 | 每次命中削减目标 3 MP | PID_ROY | — | [BattleHit](../../src/Core/BattleSys/BattleHit.c) |

### 仅列入学习池（11）

| 编号 | 技能 | 状态 | 效果或缺口 | 分配 | 上游 | 入口 |
| --- | --- | --- | --- | --- | --- | --- |
| 03 | `SklBonus` | 占位 | 技巧加成未见取值逻辑，缺资料项 | 罗伊学习池 | SklBonus | — |
| 04 | `SpdBonus` | 占位 | 速度加成未见取值逻辑，缺资料项 | 罗伊学习池 | SpdBonus | — |
| 05 | `LckBonus` | 占位 | 幸运加成未见取值逻辑，缺资料项 | 罗伊学习池 | LckBonus | — |
| 06 | `DefBonus` | 占位 | 防御加成未见取值逻辑，缺资料项 | 罗伊学习池 | DefBonus | — |
| 07 | `ResBonus` | 占位 | 魔防加成未见取值逻辑，缺资料项 | 罗伊学习池 | ResBonus | — |
| 08 | `MovBonus` | 占位 | 移动加成未见取值逻辑，缺资料项 | 罗伊学习池 | MovBonus | — |
| 15 | `BlowUncanny` | 有逻辑 | 主动命中 +30，不能直接充当迎击命中 | 罗伊学习池 | BlowUncanny | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 16 | `BlowKilling` | 有逻辑 | 主动必杀 +20 | 罗伊学习池 | BlowKilling | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 31 | `Vantage` | 有逻辑 | 半血及以下被攻时优先反击，仍需具备反击资格 | 罗伊学习池 | Vantage | [BattleOrder](../../src/Core/BattleSys/BattleOrder.c) |
| 43 | `MpSiphon` | 有逻辑 | 按伤害的 25% 回复 MP，每击上限 5 | 罗伊学习池 | — | [BattleHit](../../src/Core/BattleSys/BattleHit.c) |
| 44 | `HpDrain` | 有逻辑 | 按伤害的 30% 回复 HP | 罗伊学习池 | — | [BattleHit](../../src/Core/BattleSys/BattleHit.c) |

### 未见固定或学习表分配（30）

| 编号 | 技能 | 状态 | 效果或缺口 | 分配 | 上游 | 入口 |
| --- | --- | --- | --- | --- | --- | --- |
| 01 | `PowBonus` | 待校正 | 力量 +5，帮助文本写 +2，待统一 | — | StrBonus | [StatusGetter](../../src/Core/UnitHooks/StatusGetter.c) |
| 09 | `BlowDarting` | 有逻辑 | 主动战速 +6 | — | BlowDarting | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 11 | `BlowArmored` | 有逻辑 | 主动迎战物理对手时防御 +6 | — | BlowArmored | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 12 | `BlowFiendish` | 有逻辑 | 主动用魔法攻击时攻击 +6 | — | BlowFiendish | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 13 | `BlowWarding` | 有逻辑 | 主动迎战魔法对手时防御 +6 | — | BlowWarding | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 14 | `BlowDuelist` | 有逻辑 | 主动回避 +20 | — | BlowDuelist | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 19 | `RangeBonusBMag1` | 有逻辑 | 理、光、暗最大射程 +1 | — | RangeBonusBMag1 | [range-getter](../../src/Core/WeaponRange/range-getter.c) |
| 20 | `RangeBonusBMag2` | 有逻辑 | 理、光、暗最大射程 +2 | — | RangeBonusBMag2 | [range-getter](../../src/Core/WeaponRange/range-getter.c) |
| 21 | `Nihil` | 待校正 | 清除对手战斗技能列表和位图，缺资料项 | — | Nihil | [SkillList](../../src/Core/SkillSys/SkillList.c) |
| 22 | `SorceryBlade` | 有逻辑 | 对方按防御和魔防中较低者结算 | — | SorceryBlade | [PreBattleCalc](../../src/Core/BattleSys/PreBattleCalc.c) |
| 23 | `MysticBoost` | 有逻辑 | 防止被取较低防御，行动后或作为战斗目标存活时回复 6 HP | — | MysticBoost | [PreBattleCalc](../../src/Core/BattleSys/PreBattleCalc.c)、[HealAfterAction](../../src/SkillEffects/PostActionSkills/HealAfterAction.c) |
| 26 | `EndlessVitality` | 有逻辑 | 行动后或作为战斗目标存活时回复最大 HP 的 20% | — | EndlessVitality | [HealAfterAction](../../src/SkillEffects/PostActionSkills/HealAfterAction.c) |
| 27 | `MovePass` | 有逻辑 | HP 达 25% 时穿越敌军 | — | Pass | [mapmovement](../../src/Common/mapwork/mapmovement.c) |
| 28 | `MoveObstruct` | 有逻辑 | HP 达 25% 时形成一格移动阻挡 | — | Obstruct | [mapmovement](../../src/Common/mapwork/mapmovement.c) |
| 32 | `Wrath` | 有逻辑 | 半血及以下必杀 +30 | — | Wrath | [AttackerSkills](../../src/SkillEffects/BattleSkills/AttackerSkills.c) |
| 34 | `MpVengeance` | 有逻辑 | 防守击杀回复 10 MP，半血及以下改为 20 | — | — | [MpRecover](../../src/SkillEffects/PostActionSkills/MpRecover.c) |
| 35 | `MpRefresh` | 有逻辑 | 主动战斗未击杀回复 2 MP | — | — | [MpRecover](../../src/SkillEffects/PostActionSkills/MpRecover.c) |
| 36 | `MpCostDown` | 有逻辑 | 自身减费 1 | — | — | [gaiden-magic](../../src/Core/GaidenMagic/gaiden-magic.c) |
| 37 | `MpCostAura` | 有逻辑 | 三格减费 1 | — | — | [MpAura](../../src/SkillEffects/MapSkills/MpAura.c) |
| 38 | `MpRegenAura` | 有逻辑 | 三格回复光环 +1 MP | — | — | [MpAura](../../src/SkillEffects/MapSkills/MpAura.c) |
| 39 | `MpCostAuraPlus` | 有逻辑 | 两格减费 2 | — | — | [MpAura](../../src/SkillEffects/MapSkills/MpAura.c) |
| 40 | `MpCostAuraMax` | 有逻辑 | 一格减费 3 | — | — | [MpAura](../../src/SkillEffects/MapSkills/MpAura.c) |
| 41 | `MpRegen` | 有逻辑 | 自身每回合额外回复 2 MP | — | — | [StatusGetter](../../src/Core/UnitHooks/StatusGetter.c) |
| 45 | `ChillSkl` | 有逻辑 | 阶段开始选敌方技巧最高者，该项减 7，逐回合衰减 | — | ChillSkl | [ChillSkills](../../src/SkillEffects/PrePhaseSkills/ChillSkills.c) |
| 46 | `ChillPow` | 有逻辑 | 阶段开始选敌方力量最高者，该项减 7，逐回合衰减 | — | ChillPow | [ChillSkills](../../src/SkillEffects/PrePhaseSkills/ChillSkills.c) |
| 47 | `ChillMag` | 有逻辑 | 阶段开始选敌方魔力最高者，该项减 7，逐回合衰减 | — | ChillMag | [ChillSkills](../../src/SkillEffects/PrePhaseSkills/ChillSkills.c) |
| 48 | `ChillSpd` | 有逻辑 | 阶段开始选敌方速度最高者，该项减 7，逐回合衰减 | — | ChillSpd | [ChillSkills](../../src/SkillEffects/PrePhaseSkills/ChillSkills.c) |
| 49 | `ChillLck` | 有逻辑 | 阶段开始选敌方幸运最高者，该项减 7，逐回合衰减 | — | ChillLck | [ChillSkills](../../src/SkillEffects/PrePhaseSkills/ChillSkills.c) |
| 50 | `ChillDef` | 有逻辑 | 阶段开始选敌方防御最高者，该项减 7，逐回合衰减 | — | ChillDef | [ChillSkills](../../src/SkillEffects/PrePhaseSkills/ChillSkills.c) |
| 51 | `ChillRes` | 有逻辑 | 阶段开始选敌方魔防最高者，该项减 7，逐回合衰减 | — | ChillRes | [ChillSkills](../../src/SkillEffects/PrePhaseSkills/ChillSkills.c) |

## 3. 上游逐项索引

按 `include/constants/skills-{equip,others,item}.enum.txt` 所属文件分组，编号取 `include/constants/skills.h`。保留 `docs/SkillInfo.md` 英文效果便于检索，数值是上游说明，实际移植需对照代码。已逐名核对 `Data/SkillSys/Source/SkillInfo.c` 的资料项。

- **对应** 表示已有 FE6 编号，状态见第 2 节。**首批**和**储备**是推荐阅读的候选。**备查**仅留索引。**排除**表示当前方向不采用。战技转到 [战技设计](combat-art.md) 独立判断。
- **类别** 沿用上游 Contents/Texts/Source/texts 下 Skills_*.txt 的文本分组。按 MSG_SKILL_ 后缀匹配，未归类表示没有同名文本键匹配。
- **代码线索** 为 Kernel 下去掉注释和预处理指令后直接引用该 SID 的 C 文件名，最多显示两个。未见直引时还可能通过宏、表、程序集或其他模块实现。此列不能证明编译开关已启用。
- **配表** 扫描 Data/SkillSys/Source/SkillTable-*.c，列出人物、职业、通用、物品或武器表引用。含条件分支和调试配置，不推断实际游玩可获得。

### skills-equip（242）

| 编号 | 技能 | 类别 | 处理 | 上游效果 | 代码线索 | 配表 |
| --- | --- | --- | --- | --- | --- | --- |
| 0x001 | `HpBonus` | 单位属性 | 备查 | Unit is granted HP +5. | HpGetter.c | — |
| 0x002 | `StrBonus` | 单位属性 | 对应 PowBonus | Unit is granted STR +2. | PowGetter.c | 通 |
| 0x003 | `MagBonus` | 单位属性 | 对应 MagBonus | Unit is granted MAG +2. | MagGetter.c | — |
| 0x004 | `SklBonus` | 单位属性 | 对应 SklBonus | Unit is granted SKL +2. | SklGetter.c | — |
| 0x005 | `SpdBonus` | 单位属性 | 对应 SpdBonus | Unit is granted SPD +2. | SpdGetter.c | 通 |
| 0x006 | `LckBonus` | 未归类 | 对应 LckBonus | Unit is granted LUCK +2. | LckGetter.c | — |
| 0x007 | `DefBonus` | 单位属性 | 对应 DefBonus | Unit is granted DEF +2. | DefGetter.c | — |
| 0x008 | `ResBonus` | 单位属性 | 对应 ResBonus | Unit is granted RES +2. | ResGetter.c | — |
| 0x009 | `MovBonus` | 单位属性 | 对应 MovBonus | Unit is granted MOV +2. | MovGetter.c | — |
| 0x00A | `Resolve` | 单位属性 | 备查 | When HP &lt; 50%, STR/SKL/SPD +50% bonus. | PowGetter.c、SklGetter.c | — |
| 0x00B | `DefiantStr` | 单位属性 | 备查 | STR +7 if HP &lt; 25% | PowGetter.c | — |
| 0x00C | `DefiantMag` | 单位属性 | 备查 | MAG +7 if HP &lt; 25% | MagGetter.c | — |
| 0x00D | `DefiantSkl` | 单位属性 | 备查 | SKL +7 if HP &lt; 25% | SklGetter.c | — |
| 0x00E | `DefiantSpd` | 单位属性 | 备查 | SPD +7 if HP &lt; 25% | SpdGetter.c | — |
| 0x00F | `DefiantLck` | 单位属性 | 备查 | LUCK +7 if HP &lt; 25% | LckGetter.c | — |
| 0x010 | `DefiantDef` | 单位属性 | 备查 | DEF +7 if HP &lt; 25% | DefGetter.c | — |
| 0x011 | `DefiantRes` | 单位属性 | 备查 | RES +7 if HP &lt; 25% | ResGetter.c | — |
| 0x012 | `DefiantCrit` | 单位属性 | 储备 | Crit Rate +50%, if HP &lt; 25%. | PreBattleCalc.c | — |
| 0x013 | `DefiantAvoid` | 单位属性 | 储备 | Avoid Rate +30%, if HP &lt; 25%. | PreBattleCalc.c | — |
| 0x014 | `PushDefense` | 单位属性 | 备查 | +5 DEF if HP is full. | DefGetter.c | — |
| 0x015 | `PushMagic` | 单位属性 | 备查 | +5 MAG if HP is full. | MagGetter.c | — |
| 0x016 | `PushResistance` | 单位属性 | 备查 | +5 RES when HP is full. | ResGetter.c | — |
| 0x017 | `PushSkill` | 单位属性 | 备查 | +5 SKL if HP is full. | SklGetter.c | — |
| 0x018 | `PushSpeed` | 单位属性 | 备查 | +5 SPD if HP is full. | SpdGetter.c | — |
| 0x019 | `PushStrength` | 单位属性 | 备查 | +5 STR if HP is full. | PowGetter.c | — |
| 0x01A | `PushLuck` | 单位属性 | 备查 | +5 LUCK if HP is full. | LckGetter.c | — |
| 0x01B | `PushSpectrum` | 单位属性 | 备查 | +5 to all stats if HP is full. | DefGetter.c、LckGetter.c | — |
| 0x01C | `Fury` | 单位属性 | 备查 | All stats +3, HP -6 after combat. | DefGetter.c、Hurt.c | — |
| 0x01D | `FuryPlus` | 单位属性 | 备查 | All stats +4, HP -8 after combat. | DefGetter.c、Hurt.c | — |
| 0x01E | `FortressDef` | 单位属性 | 备查 | STR/MAG -3, DEF +5. | DefGetter.c、MagGetter.c | — |
| 0x01F | `FortressRes` | 单位属性 | 备查 | STR/MAG -3, RES +5. | MagGetter.c、PowGetter.c | — |
| 0x020 | `LifeAndDeath` | 单位属性 | 备查 | For both unit and enemy, STR/MAG +5, DEF/RES -5. | DefGetter.c、MagGetter.c | — |
| 0x021 | `Leader` | 其他 | 备查 | Unit grants leadership +2 | LeaderShip.c | — |
| 0x022 | `Resourceful` | 特效 | 备查 | effectiveness attack +100%. | PreBattleCalc.c | — |
| 0x023 | `Nihil` | 封印 | 对应 Nihil | Negates enemy's combat-related skills. | SkillList.c | — |
| 0x024 | `CritSword` | 战斗属性 | 备查 | Crit rate +10%, if a Sword is equipped. | PreBattleCalc.c | — |
| 0x025 | `CritAxe` | 战斗属性 | 备查 | Crit rate +10%, if an Axe is equipped. | PreBattleCalc.c | — |
| 0x026 | `CritLance` | 战斗属性 | 备查 | Crit rate +10%, if a Lance is equipped. | PreBattleCalc.c | — |
| 0x027 | `CritBow` | 战斗属性 | 备查 | Crit rate +10%, if a Bow is equipped. | PreBattleCalc.c | — |
| 0x028 | `FaireSword` | 战斗属性 | 备查 | Atk +5 if unit equips a Sword. | PreBattleCalc.c | — |
| 0x029 | `FaireLance` | 战斗属性 | 备查 | Atk +5 if unit equips a Lance. | PreBattleCalc.c | — |
| 0x02A | `FaireAxe` | 战斗属性 | 备查 | Atk +5 if unit equips an Axe. | PreBattleCalc.c | — |
| 0x02B | `FaireBow` | 战斗属性 | 备查 | Atk +5 if unit equips a Bow. | PreBattleCalc.c | — |
| 0x02C | `FaireBMag` | 战斗属性 | 备查 | Atk +5 if unit equips B.Mag. | PreBattleCalc.c | — |
| 0x02D | `FaireAnima` | 战斗属性 | 备查 | ATK +5 if the unit has anima magic equipped. | PreBattleCalc.c | — |
| 0x02E | `FaireLight` | 战斗属性 | 备查 | ATK +5 if the unit has light magic equipped. | PreBattleCalc.c | — |
| 0x02F | `FaireDark` | 战斗属性 | 备查 | ATK +5 if the unit has dark magic equipped. | PreBattleCalc.c | — |
| 0x030 | `Avoid` | 战斗属性 | 首批 | Avoid rate +10%. | PreBattleCalc.c | — |
| 0x031 | `RuinedBlade` | 战斗属性 | 备查 | Str/Mag-5, Spd+5, increases real damage by 5 in combat. | BattleDamage.c、MagGetter.c | — |
| 0x032 | `HeavyBlade` | 战斗属性 | 备查 | If unit's attack is higher than foe, critical rate +15%. | BattleCalcReal.c | — |
| 0x033 | `FlashingBlade` | 战斗属性 | 备查 | If unit's AS is higher than foe, critical rate +15%. | BattleCalcReal.c | — |
| 0x034 | `HeavyBladePlus` | 战斗属性 | 备查 | Str+5. If unit's attack is higher than foe, critical rate +25%. | BattleCalcReal.c、PowGetter.c | — |
| 0x035 | `FlashingBladePlus` | 战斗属性 | 备查 | Dmg+3. If unit's AS is higher than foe, critical rate +25%. | BattleCalcReal.c、BattleDamage.c | — |
| 0x036 | `LunaAttack` | 战斗属性 | 备查 | Grants real dmg bonus of enemy's DEF / 4. | BattleDamage.c | — |
| 0x037 | `SorceryBlade` | 战斗属性 | 对应 SorceryBlade | Target defense is calculated as lower value of DEF or RES. | PreBattleCalc.c | — |
| 0x038 | `Fortune` | 战斗属性 | 备查 | This unit cannot be crit. | BattleCalcReal.c | — |
| 0x039 | `Frenzy` | 战斗属性 | 备查 | For every 4 damage taken,+1 to damage dealt. | PreBattleCalc.c | — |
| 0x03A | `WonderGuard` | 战斗属性 | 备查 | Cannot be damaged by weapons of the same weapon type as the user's. | BattleCalcReal.c | — |
| 0x03B | `Merciless` | 战斗属性 | 备查 | Guaranteed critical hit against poisoned foes. | BattleCalcReal.c | — |
| 0x03C | `CriticalPierce` | 战斗属性 | 备查 | Ignore enemy's dodge rate. | PreBattleCalc.c | — |
| 0x03D | `HeavyStrikes` | 战斗属性 | 备查 | Add weapon weight to critical chance. | PreBattleCalc.c | — |
| 0x03E | `CatchingUp` | 战斗属性 | 备查 | If foe doubles unit, increase their attack by the amount they're above the doubling threshold. | BattleCalcReal.c | — |
| 0x03F | `ArcaneBlade` | 战斗属性 | 备查 | When initiating battle at 1 range: Add 3+(MAG/2) to Hit and Crit | PreBattleCalc.c | — |
| 0x040 | `Hawkeye` | 战斗属性 | 备查 | User will always hit the enemy. | BattleCalcReal.c | — |
| 0x041 | `MagicEye` | 战斗属性 | 首批 | Unit will not lose hit range when attacking from distance | BattleCalcReal.c | — |
| 0x042 | `DragonSkin` | 战斗属性 | 备查 | Halve damage taken. | PreBattleCalc.c | — |
| 0x043 | `WaterBoost` | 战斗属性 | 备查 | Grants +6 RES if unit's current HP is at least 3 higher than the enemy's. | PreBattleCalc.c | — |
| 0x044 | `EarthBoost` | 战斗属性 | 备查 | Grants +6 DEF if unit's current HP is at least 3 higher than the enemy's. | PreBattleCalc.c | — |
| 0x045 | `WindBoost` | 战斗属性 | 备查 | Grants +6 SPD if unit's current HP is at least 3 higher than the enemy's. | PreBattleCalc.c | — |
| 0x046 | `FireBoost` | 战斗属性 | 备查 | Grants +6 ATK if unit's current HP is at least 3 higher than the enemy's. | PreBattleCalc.c | — |
| 0x047 | `StoneBody` | 战斗属性 | 备查 | If the user's CON is greater than the enemy, boost damage by the difference. | PreBattleCalc.c | — |
| 0x048 | `CriticalForce` | 战斗属性 | 备查 | Base critical is SKL \* 1.5. | PreBattleCalc.c | — |
| 0x049 | `Pursuit` | 战斗属性 | 备查 | When under attack, attack speed +2. | PreBattleCalc.c | — |
| 0x04A | `Patience` | 战斗属性 | 储备 | When under attack, avoid +10. | PreBattleCalc.c | — |
| 0x04B | `StrongRiposte` | 战斗属性 | 备查 | When under attack, damage +3. | PreBattleCalc.c | — |
| 0x04C | `Perfectionist` | 战斗属性 | 备查 | +15 Hit and Avoid when user's HP is at maximum. | PreBattleCalc.c | — |
| 0x04D | `WindDisciple` | 战斗属性 | 备查 | +10 Hit and Avoid when HP is not at max. | PreBattleCalc.c | — |
| 0x04E | `Pragmatic` | 战斗属性 | 备查 | When foe is not at full HP, attack +3 and DEF/RES+1. | PreBattleCalc.c | — |
| 0x04F | `Chivalry` | 战斗属性 | 备查 | When foe is at full HP, attack and DEF/RES +2. | PreBattleCalc.c | — |
| 0x050 | `Charge` | 战斗属性 | 备查 | +1 damage for every two tiles moved. | PreBattleCalc.c | — |
| 0x051 | `ChargePlus` | 战斗属性 | 备查 | Apply brave effect if all movement used this turn. | BattleOrder.c | — |
| 0x052 | `FieryBlood` | 战斗属性 | 备查 | +4 strength if HP is not at max. | PreBattleCalc.c | — |
| 0x053 | `Wrath` | 战斗属性 | 对应 Wrath | If current HP is &lt; 50% of max, +20 Crit Rate. | PreBattleCalc.c | 职 |
| 0x054 | `OutdoorFighter` | 战斗属性 | 备查 | +10 Hit and Avoid when fighting outdoors. | PreBattleCalc.c | — |
| 0x055 | `KnightAspirant` | 战斗属性 | 备查 | When above 75% health, +2 damage, +15% avoid. | PreBattleCalc.c | — |
| 0x056 | `Outrider` | 战斗属性 | 备查 | -1 damage taken and +3% crit per tile moved. | PreBattleCalc.c | — |
| 0x057 | `EvenRhythm` | 战斗属性 | 备查 | +10 Hit and Avoid on even numbered turns. | PreBattleCalc.c | — |
| 0x058 | `OddRhythm` | 战斗属性 | 备查 | +10 Hit and Avoid on odd numbered turns. | PreBattleCalc.c | — |
| 0x059 | `Corrosion` | 战中发动 | 备查 | Reduce enemy's weapon durability by user's level (Skill % activation). | BattleHitAttr.c | — |
| 0x05A | `NoGuard` | 战斗属性 | 备查 | Both sides have a 100% chance of hitting. | BattleCalcReal.c | — |
| 0x05B | `Puissance` | 战斗属性 | 备查 | +3 Attack if the unit's attack is greater than the enemy's. | BattleCalcReal.c | — |
| 0x05C | `Prescience` | 战斗属性 | 备查 | If initiating at melee range, +15 Hit and Avoid. | PreBattleCalc.c | — |
| 0x05D | `SilentPride` | 战斗属性 | 备查 | Gain +2 damage and take -2 damage per 25% below max HP. | PreBattleCalc.c | — |
| 0x05E | `RightfulKing` | 战中发动 | 首批 | Add +10% to the activation rate of this unit's skills. | SkillActRate.c | — |
| 0x05F | `RightfulGod` | 战中发动 | 首批 | Add +30% to the activation rate of this unit's skills. | SkillActRate.c | 通 |
| 0x060 | `RightfulArch` | 战中发动 | 首批 | Set activation rate of this unit's skills to 100%. | SkillActRate.c | — |
| 0x061 | `Hero` | 战斗属性 | 储备 | If unit's HP &lt; 50%, add +30% to unit's activation skill rate. | SkillActRate.c | — |
| 0x062 | `Guts` | 战斗属性 | 备查 | +5 Attack if afflicted by any status condition. | PreBattleCalc.c | — |
| 0x063 | `StrongCon` | 战斗属性 | 备查 | +5 Def/Res if afflicted by any status condition. | PreBattleCalc.c | — |
| 0x064 | `SuperLuck` | 战斗属性 | 备查 | Use Luck as crit rate. | PreBattleCalc.c | 通 |
| 0x065 | `Spurn` | 战斗属性 | 备查 | Reduce damage as 4% AS diff (max 40%). Damage +5 for critical atk if unit HP is less than 75% | AttackerSkills.c、PreBattleCalc.c | — |
| 0x066 | `Counter` | 战中发动 | 储备 | Reflect physical damage dealt at melee range. | BattleHitAttr.c | — |
| 0x067 | `CounterMagic` | 战中发动 | 储备 | Reflect magical damage dealt at range. | BattleHitAttr.c | — |
| 0x068 | `BonusDoubler` | 战斗属性 | 备查 | Grants bonus to unit stats in battle | Misc.c | — |
| 0x069 | `BloodSurge` | 战斗属性 | 备查 | Consumes 5 HP to boost damage by 20% max HP in each round | AttackerSkills.c、PreBattleCalc.c | — |
| 0x06A | `SwordBreaker` | 武器相克 | 备查 | Hit and Avoid +20% if unit battles a Sword with a Lance. | 未见直引 | — |
| 0x06B | `AxeBreaker` | 武器相克 | 备查 | Hit and Avoid +20% if unit battles an Axe with a Sword. | 未见直引 | — |
| 0x06C | `LanceBreaker` | 武器相克 | 备查 | Hit and Avoid +20% if unit battles a Lance with an Axe. | 未见直引 | — |
| 0x06D | `BowBreaker` | 武器相克 | 备查 | Hit and Avoid +20% if unit battles a Bow with B.mag. | 未见直引 | — |
| 0x06E | `BMagBreaker` | 武器相克 | 备查 | Hit and Avoid +20%. | 未见直引 | — |
| 0x06F | `Vantage` | 战斗顺序 | 对应 Vantage | When unit is defender while their HP is &lt; 50%, attack first. | BattleOrder.c | 通 |
| 0x070 | `Desperation` | 战斗顺序 | 备查 | When unit attacks while their HP &lt; 50%, double attack immediately. | BattleOrder.c | — |
| 0x071 | `QuickRiposte` | 战斗顺序 | 储备 | If unit is attacked while their HP &gt; 50%, they attack twice. | BattleOrder.c | — |
| 0x072 | `WaryFighter` | 战斗顺序 | 备查 | Prevents follow up attack if unit's HP &gt; 50%. | BattleOrder.c | — |
| 0x073 | `DoubleLion` | 战斗顺序 | 储备 | If unit attacks with full HP, bestow Brave effect and lose 1 HP. | BattleOrder.c、Hurt.c | 人武 |
| 0x074 | `Adept` | 战斗顺序 | 储备 | Allow unit to perform another attack if HP is full. | BattleOrder.c | 人 |
| 0x075 | `GaleWings` | 战斗顺序 | 备查 | When unit is defender while their HP is 100%, attack first. | BattleOrder.c | — |
| 0x076 | `Astra` | 战斗顺序 | 储备 | Unit attacks 5 times but damage is halved. (SPD % activation). | AttackerSkills.c、BattleOrder.c | 职 |
| 0x077 | `Aegis` | 战中发动 | 备查 | Nullify a magic attack. (Skill % activation). | DefenderSkills.c | — |
| 0x078 | `Pavise` | 战中发动 | 备查 | Nullify a physical attack. (Skill % activation). | DefenderSkills.c | — |
| 0x079 | `Bane` | 战中发动 | 备查 | Leave the opponent at 1 HP (Skill % activation). | BattleDamage.c | — |
| 0x07A | `Mercy` | 战中发动 | 备查 | Leave the opponent at 1 HP if the attack would kill. (Skill % activation). | BattleHitAttr.c | — |
| 0x07B | `Aether` | 战中发动 | 备查 | Negate 80% of enemy defenses and absorb HP. (Skill % activation). | AttackerSkills.c | — |
| 0x07C | `Corona` | 战中发动 | 备查 | Negate enemy resistance. (Skill % activation). | AttackerSkills.c | — |
| 0x07D | `Luna` | 战中发动 | 储备 | Negates enemy defense. (Skill % activation). | AttackerSkills.c | — |
| 0x07E | `Flare` | 战中发动 | 备查 | Halve enemy resistance. (Skill % activation). | AttackerSkills.c | — |
| 0x07F | `Sol` | 战中发动 | 储备 | Restore damage dealt as HP. (Skill % activation). | BattleHitAttr.c | — |
| 0x080 | `DragonFang` | 战中发动 | 备查 | Damage +50%. (Skill % activation). | AttackerSkills.c | — |
| 0x081 | `Foresight` | 战中发动 | 备查 | Avoid the damage from enemy Critical Hits and Skill Activations. | BattleCalcReal.c、SkillActRate.c | — |
| 0x082 | `Colossus` | 战中发动 | 备查 | Damage +200%. (Skill % activation). | AttackerSkills.c | — |
| 0x083 | `Ignis` | 战中发动 | 备查 | Add DEF/2 or RES/2 to attack based on weapon type (Skill % activation). | AttackerSkills.c | — |
| 0x084 | `Impale` | 战中发动 | 备查 | Damage +300%. (Skill % activation). | AttackerSkills.c | — |
| 0x085 | `Glacies` | 战中发动 | 备查 | Add unit resistance to damage dealt.  (Skill % activation). | AttackerSkills.c | — |
| 0x086 | `Vengeance` | 战中发动 | 备查 | Add damage taken to attack. (Skill % activation). | 未见直引 | — |
| 0x087 | `Deadeye` | 战中发动 | 备查 | Doubles hit rate and inflict sleep. (Skill % activation). | BattleHit.c | — |
| 0x088 | `AxeFaith` | 战中发动 | 备查 | When attacking with an Axe, hit + attack%. (Attack % activation). | BattleHit.c | — |
| 0x089 | `BlowDarting` | 主动进攻 | 对应 BlowDarting | If unit initiates combat, grants +6 AS during combat. | PreBattleCalc.c | — |
| 0x08A | `BlowDeath` | 主动进攻 | 对应 BlowDeath | If unit initiates combat, grants +6 STR during combat. | PreBattleCalc.c | — |
| 0x08B | `BlowArmored` | 主动进攻 | 对应 BlowArmored | If unit initiates combat, grants +6 DEF during combat. | PreBattleCalc.c | — |
| 0x08C | `BlowFiendish` | 主动进攻 | 对应 BlowFiendish | If unit initiates combat, grants +6 MAG during combat. | PreBattleCalc.c | — |
| 0x08D | `BlowWarding` | 主动进攻 | 对应 BlowWarding | If unit initiates combat, grants +6 RES during combat. | PreBattleCalc.c | — |
| 0x08E | `BlowDuelist` | 主动进攻 | 对应 BlowDuelist | If unit initiates combat, grants +20 Avoid during combat. | PreBattleCalc.c | — |
| 0x08F | `BlowUncanny` | 主动进攻 | 对应 BlowUncanny | If unit initiates combat, grants +30 Hit during combat. | PreBattleCalc.c | — |
| 0x090 | `BlowKilling` | 主动进攻 | 对应 BlowKilling | If unit initiates combat, grants +20 Crit during combat. | PreBattleCalc.c | — |
| 0x091 | `StanceBracing` | 迎击 | 备查 | Grants +4 DEF and RES if attacked. | PreBattleCalc.c | — |
| 0x092 | `StanceDarting` | 迎击 | 备查 | Grants +6 AS if attacked. | PreBattleCalc.c | — |
| 0x093 | `StanceFierce` | 迎击 | 备查 | Grants +6 ATK if attacked. | PreBattleCalc.c | — |
| 0x094 | `StanceKestrel` | 迎击 | 备查 | Grants +4 ATK and AS if attacked. | PreBattleCalc.c | — |
| 0x095 | `StanceMirror` | 迎击 | 备查 | Grants +4 ATK and RES if attacked. | PreBattleCalc.c | — |
| 0x096 | `StanceReady` | 迎击 | 备查 | Grants +4 AS and DEF if attacked. | PreBattleCalc.c | — |
| 0x097 | `StanceSteady` | 迎击 | 备查 | Grants +6 DEF if attacked. | PreBattleCalc.c | — |
| 0x098 | `StanceSturdy` | 迎击 | 备查 | Grants +4 ATK and DEF if attacked. | PreBattleCalc.c | — |
| 0x099 | `StanceSwift` | 迎击 | 备查 | Grants +4 AS and RES if attacked. | PreBattleCalc.c | — |
| 0x09A | `StanceWarding` | 迎击 | 备查 | Grants +6 RES if attacked. | PreBattleCalc.c | — |
| 0x09B | `StanceSpectrum` | 迎击 | 备查 | Grants +2 ATK, SPD, DEF and RES if attacked. | PreBattleCalc.c | — |
| 0x09C | `RangeBonusBMag1` | 射程 | 对应 RangeBonusBMag1 | Increases black magic range by 1 | RangeGetter.c | 通 |
| 0x09D | `RangeBonusBMag2` | 射程 | 对应 RangeBonusBMag2 | Increases black magic range by 2 | RangeGetter.c | 通 |
| 0x09E | `RangeBonusBow1` | 射程 | 对应 RangeBonusBow1 | Increases bow range by 1 | RangeGetter.c | — |
| 0x09F | `RangeBonusBow2` | 射程 | 对应 RangeBonusBow2 | Increases bow range by 2 | RangeGetter.c | 通 |
| 0x0A0 | `RunningStart` | 射程 | 备查 | +1 attack range for every two tiles moved. | RangeGetter.c | — |
| 0x0A1 | `InnerFlame1` | 范围效果 | 备查 | ATK +10 if no ally with 3 tiles. | PreBattleCalc.c | — |
| 0x0A2 | `InnerFlame2` | 范围效果 | 备查 | ATK +7 if no ally with 2 tiles. | PreBattleCalc.c | — |
| 0x0A3 | `InnerFlame3` | 范围效果 | 备查 | ATK +5 if no ally with 1 tiles. | PreBattleCalc.c | — |
| 0x0A4 | `Canto` | 行动后 | 备查 | Unit can move again after combat. | Canto.c、KeepUp.c | — |
| 0x0A5 | `CantoPlus` | 行动后 | 储备 | Unit can move again. | Canto.c、KeepUp.c | — |
| 0x0A6 | `Galeforce` | 行动后 | 储备 | Move again after attacking and defeating an enemy. (Skill % activation) | BattleHit.c、Tsuzuku.c | — |
| 0x0A7 | `AlertStance` | 行动后 | 对应 AlertStance | If unit takes no action except Wait, grants Avoid +15%. | AlertStance.c | — |
| 0x0A8 | `AlertStancePlus` | 行动后 | 储备 | If unit takes no action except Wait, grants Avoid +30%. | AlertStance.c | 人 |
| 0x0A9 | `SavageBlow` | 行动后 | 备查 | After attacking, enemies within 2 tiles take 20% damage. | SavageBlow.c | — |
| 0x0AA | `BreathOfLife` | 行动后 | 备查 | After attacking, allies in 2 tiles heal for 20% their max HP. | BreathOfLife.c | — |
| 0x0AB | `PosReturn` | 行动后 | 备查 | If the enemy is defeated, you can return to your starting position. | Return.c | 通 |
| 0x0AC | `Lunge` | 行动后 | 备查 | Swap positions with the enemy after attacking them. | Swap.c | 通 |
| 0x0AD | `PowerStaff` | 行动后 | 备查 | Gain another action after using a staff (LCK %). | Tsuzuku.c | — |
| 0x0AE | `SoulSap` | 行动后 | 备查 | At the end of this unit's action, drain up to 10% HP from each enemy within two tiles for healing. | SoulSap.c | — |
| 0x0AF | `Renewal` | 阶段开始 | 备查 | Restore 30% of max HP at the start of each turn. | PrePhaseHeal.c | — |
| 0x0B0 | `Imbue` | 阶段开始 | 备查 | Recover HP equal to MAG at the start of each turn. | PrePhaseHeal.c | — |
| 0x0B1 | `Forager` | 阶段开始 | 备查 | Recover 20% HP each turn if on a Plain, Forest or Mountain. | PrePhaseHeal.c | — |
| 0x0B2 | `Relief` | 阶段开始 | 备查 | Restore 20% of max HP at the start of turn, if there are no allies within 2 tiles. | PrePhaseHeal.c | — |
| 0x0B3 | `Camaraderie` | 阶段开始 | 备查 | Restore 10% of max HP at the start of turn, if there are allies within 2 tiles. | PrePhaseHeal.c | — |
| 0x0B4 | `Anathema` | 范围效果 | 备查 | -10 Avoid/Dodge to all enemies within 3 tiles. | PreBattleCalc.c | — |
| 0x0B5 | `Bond` | 范围效果 | 备查 | +10 Hit, +3 damage to all allies within 3 tiles. | PreBattleCalc.c | — |
| 0x0B6 | `Charm` | 范围效果 | 备查 | Allies within 2 tiles deal +3 attack. | PreBattleCalc.c | — |
| 0x0B7 | `Intimidate` | 范围效果 | 备查 | -10 Avoid to all enemies within 2 tiles. | PreBattleCalc.c | — |
| 0x0B8 | `Tantivy` | 范围效果 | 首批 | +10 Hit/Avoid if there are no allies within 3 tiles. | PreBattleCalc.c | — |
| 0x0B9 | `Focus` | 范围效果 | 备查 | +10 Crit if there are no allies within 3 tiles. | PreBattleCalc.c | — |
| 0x0BA | `Hex` | 范围效果 | 备查 | -15 Avoid to all adjacent enemies. | PreBattleCalc.c | — |
| 0x0BB | `Infiltrator` | 范围效果 | 备查 | If within 2 spaces of two or more enemies, gain +3 damage and +15% Hit. | PreBattleCalc.c | — |
| 0x0BC | `Inspiration` | 范围效果 | 备查 | Allies within 2 tiles deal +2 damage and receive -2 damage. | PreBattleCalc.c | — |
| 0x0BD | `DivinelyInspiring` | 范围效果 | 备查 | Adjacent allies deal +3 damage and receive -1 damage. | PreBattleCalc.c | — |
| 0x0BE | `VoiceOfPeace` | 范围效果 | 备查 | Enemies within 2 tiles deal -2 damage. | PreBattleCalc.c | — |
| 0x0BF | `Peacebringer` | 范围效果 | 备查 | Allies and enemies within 2 tiles deal -2 damage. | PreBattleCalc.c | — |
| 0x0C0 | `BloodTide` | 范围效果 | 备查 | Grants +5 ATK and Hit to adjacent allies. | PreBattleCalc.c | — |
| 0x0C1 | `WhitePool` | 范围效果 | 备查 | Grants +5 ATK and AS to adjacent allies. | PreBattleCalc.c | — |
| 0x0C2 | `NightTide` | 范围效果 | 备查 | Grants +5 DEF and RES to adjacent allies. | PreBattleCalc.c | — |
| 0x0C3 | `DriveStr` | 范围效果 | 储备 | Allies within 2 tiles receive +4 STR. | PreBattleCalc.c | — |
| 0x0C4 | `DriveMag` | 范围效果 | 备查 | Allies within 2 tiles receive +4 MAG. | PreBattleCalc.c | — |
| 0x0C5 | `DriveDef` | 范围效果 | 备查 | Allies within 2 tiles receive +4 DEF. | PreBattleCalc.c | — |
| 0x0C6 | `DriveRes` | 范围效果 | 备查 | Allies within 2 tiles receive +4 RES. | PreBattleCalc.c | — |
| 0x0C7 | `DriveSpd` | 范围效果 | 备查 | Allies within 2 tiles receive +4 SPD. | PreBattleCalc.c | — |
| 0x0C8 | `Charisma` | 范围效果 | 备查 | Grants +10 Hit/Avoid to all allies within three tiles. | PreBattleCalc.c | — |
| 0x0C9 | `Gentilhomme` | 范围效果 | 备查 | Female allies within 2 tiles receive -2 damage. | PreBattleCalc.c | — |
| 0x0CA | `Demoiselle` | 范围效果 | 备查 | Male allies within 2 tiles receive -2 damage. | PreBattleCalc.c | — |
| 0x0CB | `LilysPoise` | 范围效果 | 备查 | Adjacent allies deal +1 damage  and receive -3 damage. | PreBattleCalc.c | — |
| 0x0CC | `Daunt` | 范围效果 | 备查 | -5 Hit and Crit to all enemy units in a 3-tile radius. | PreBattleCalc.c | — |
| 0x0CD | `SpurStr` | 范围效果 | 备查 | Adjacent allies gain +4 STR. | PreBattleCalc.c | — |
| 0x0CE | `SpurMag` | 范围效果 | 备查 | Adjacent allies gain +4 MAG. | PreBattleCalc.c | — |
| 0x0CF | `SpurDef` | 范围效果 | 备查 | Adjacent allies gain +4 DEF. | PreBattleCalc.c | — |
| 0x0D0 | `SpurRes` | 范围效果 | 备查 | Adjacent allies gain +4 RES. | PreBattleCalc.c | — |
| 0x0D1 | `SpurSpd` | 范围效果 | 储备 | Adjacent allies gain +4 SPD. | PreBattleCalc.c | — |
| 0x0D2 | `Solidarity` | 范围效果 | 备查 | +10 Crit and Crit Avoid to adjacent allies. | PreBattleCalc.c | — |
| 0x0D3 | `MaleficAura` | 范围效果 | 备查 | Enemies within 2 tiles receive +2 magic damage. | PreBattleCalc.c | — |
| 0x0D4 | `ChillPow` | 减益 | 对应 ChillPow | Enemy with the highest STR get STR-7 until next action | ChillSkills.c | — |
| 0x0D5 | `ChillMag` | 减益 | 对应 ChillMag | Enemy with the highest MAG get MAG-7 until next action | ChillSkills.c | — |
| 0x0D6 | `ChillSkl` | 减益 | 对应 ChillSkl | Enemy with the highest SKL get SKL-7 until next action | ChillSkills.c | — |
| 0x0D7 | `ChillSpd` | 减益 | 对应 ChillSpd | Enemy with the highest SPD get SPD-7 until next action | ChillSkills.c | — |
| 0x0D8 | `ChillLck` | 减益 | 对应 ChillLck | Enemy with the highest LCK get LCK-7 until next action | ChillSkills.c | — |
| 0x0D9 | `ChillDef` | 减益 | 对应 ChillDef | Enemy with the highest DEF get DEF-7 until next action | ChillSkills.c | — |
| 0x0DA | `ChillRes` | 减益 | 对应 ChillRes | Enemy with the highest RES get RES-7 until next action | ChillSkills.c | — |
| 0x0DB | `PowHone` | 减益 | 备查 | Grants allies in 2x2 +4 STR for one turn during the start of each turn. | HoneFortify.c | — |
| 0x0DC | `MagHone` | 减益 | 备查 | Grants allies in 2x2 +4 MAG for one turn during the start of each turn. | HoneFortify.c | — |
| 0x0DD | `SklHone` | 减益 | 备查 | Grants allies in 2x2 +4 SKL for one turn during the start of each turn. | HoneFortify.c | — |
| 0x0DE | `SpdHone` | 减益 | 备查 | Grants allies in 2x2 +4 SPD for one turn during the start of each turn. | HoneFortify.c | — |
| 0x0DF | `LckHone` | 减益 | 备查 | Grants allies in 2x2 +4 LUCK for one turn during the start of each turn. | HoneFortify.c | — |
| 0x0E0 | `DefHone` | 减益 | 备查 | Grants allies in 2x2 +4 DEF for one turn during the start of each turn. | HoneFortify.c | — |
| 0x0E1 | `ResHone` | 减益 | 备查 | Grants allies in 2x2 Res+4 for one turn during the start of each turn. | HoneFortify.c | — |
| 0x0E2 | `MovHone` | 减益 | 备查 | Grants allies in 2x2 +4 MOV for one turn during the start of each turn. | HoneFortify.c | — |
| 0x0E3 | `Blossom` | 成长 | 备查 | 2x growth rates, but 1/2 EXP gain. | BattleExp.c、GrowthGetter.c | — |
| 0x0E4 | `Paragon` | 成长 | 储备 | Experience gained is doubled. | BattleExp.c | — |
| 0x0E5 | `VoidCurse` | 成长 | 备查 | This unit gives no experience when defeated. | BattleExp.c | — |
| 0x0E6 | `Aptitude` | 成长 | 储备 | +20% to all growth rates. | GrowthGetter.c | — |
| 0x0E7 | `LEGEND_InoriAtk` | 传说 | 备查 | (once per chapter) If attacked to 0 HP, unit will survive and receive +10 ATK, Crit +100% | BattleHitAttr.c、LegendEffect.c | — |
| 0x0E8 | `LEGEND_InoriAvo` | 传说 | 备查 | (once per chapter) If attacked to 0 HP, unit will survive and receive +10 SPD, AVO +100% | BattleHitAttr.c、LegendEffect.c | — |
| 0x0E9 | `LEGEND_InoriDef` | 传说 | 备查 | (once per chapter) If attacked to 0 HP, unit will survive, recover HP and receive +10 DEF/RES. | BattleHitAttr.c、LegendEffect.c | — |
| 0x0EA | `Assist` | 其他 | 备查 | +5 damage dealt on assistance of allies' combo-attack | battle-order-combo.c | — |
| 0x0EB | `Synergism` | 其他 | 备查 | Allies +3 damage dealt on assistance on combo-attack | battle-order-combo.c | — |
| 0x0EC | `Pass` | 移动 | 对应 MovePass | If HP more than 25% unit can move through foes' spaces. | Movement.c | 职 |
| 0x0ED | `Obstruct` | 移动 | 对应 MoveObstruct | If HP more than 50%, foes cannot move through adjacent to unit. (Null on Pass skill) | Movement.c | — |
| 0x0EE | `Aerobatics` | 移动 | 备查 | Non-flier allies can provides 2 additional movement for the unit | Movement.c | — |
| 0x0EF | `FlierGuidance` | 移动 | 备查 | Provide 3 additional movement for flier allies | Movement.c | — |
| 0x0F0 | `HealingFocus` | 指令 | 对应 HealingFocus | Art: Unit recovers 50% HP. | HealingFocus.c、SkillActionInfo.c | — |
| 0x0F1 | `Teleportation` | AI | 备查 | Allows unit to teleport before attack if unit have more than 50% HP. | SkillActionInfo.c、SkillMenuInfo.c | — |
| 0x0F2 | `Swarp` | 指令 | 备查 | Swap positions with a distant ally. | SkillActionInfo.c、SkillMenuInfo.c | — |

### skills-others（262）

| 编号 | 技能 | 类别 | 处理 | 上游效果 | 代码线索 | 配表 |
| --- | --- | --- | --- | --- | --- | --- |
| 0x101 | `GreatShield` | 战中发动 | 备查 | Nullify all attacks. (Skill % activation). | DefenderSkills.c | 职 |
| 0x102 | `HoneCavalry` | 减益 | 备查 | Grants Cavalry allies in 2x2 +6 ATK/SPD at the start of each turn. | HoneFortify.c | 职 |
| 0x103 | `HoneFlier` | 减益 | 备查 | Grants Flier allies in 2x2 +6 ATK/SPD at the start of each turn. | HoneFortify.c | 职 |
| 0x104 | `HoneArmor` | 减益 | 备查 | Grants Armor allies in 2x2 +6 ATK/SPD at the start of each turn. | HoneFortify.c | 职 |
| 0x105 | `FortifyArmor` | 减益 | 备查 | Grants Armor allies in 2x2 +6 LCK/DEF/RES at the start of each turn. | HoneFortify.c | — |
| 0x106 | `Skyguard` | 战斗属性 | 备查 | +4 Defense against flying enemies if within 3 spaces of an ally flier. | PreBattleCalc.c | — |
| 0x107 | `Horseguard` | 战斗属性 | 备查 | +4 Defense against horseback enemies if within 3 spaces of an ally horse rider. | PreBattleCalc.c | — |
| 0x108 | `Armorboost` | 战斗属性 | 备查 | +4 ATK/DEF against armored enemies if within 3 spaces of an armored ally. | PreBattleCalc.c | — |
| 0x109 | `Shade` | AI | 备查 | Enemies are less likely to target this unit. | AiOptimization.c | 职 |
| 0x10A | `ShadePlus` | AI | 备查 | Enemies won't target this unit. | AiOptimization.c | 职 |
| 0x10B | `Provoke` | AI | 备查 | Enemies are more likely to target this unit. | MiscAiSkills.c | — |
| 0x10C | `Lethality` | 战斗属性 | 备查 | Silence rate + SKILL%. | PreBattleCalc.c | 职 |
| 0x10D | `Crit` | 战斗属性 | 备查 | Crit rate +15%. | PreBattleCalc.c | 职 |
| 0x10E | `InfinityEdge` | 战斗属性 | 备查 | Critical attacks damage +100%. | AttackerSkills.c | 职 |
| 0x10F | `SureShot` | 战中发动 | 备查 | 100% hit rate, damage +50%. (Skill % activation). | AttackerSkills.c、BattleHit.c | 职 |
| 0x110 | `WatchfulEye` | 战斗属性 | 备查 | Hit rate +20%. | PreBattleCalc.c | 职 |
| 0x111 | `AversaNight` | 未归类 | 备查 | If enemy's HP &lt; unit's HP -3 and have allies in 2x2, inflicts ATK/SPD/DEF/RES -3 and inflict Panic. | AversaNight.c | 人 |
| 0x112 | `Inori` | 战中发动 | 首批 | Unit may not die if attacked to 0 HP (Luck % activation). | BattleHitAttr.c | — |
| 0x113 | `Armsthrift` | 战中发动 | 备查 | A weapon use is not consumed. (Skill % activation). | BattleHitAttr.c | — |
| 0x114 | `Synchronize` | 行动后 | 备查 | Copy status of unit to target. Allies only get buffs, and vice-versa. | Synchronize.c | — |
| 0x115 | `PoisonPoint` | 战斗属性 | 储备 | Inflict poison on the opponent. | BattleHitAttr.c | — |
| 0x116 | `PushMovement` | 单位属性 | 备查 | +5 MOV if HP is full. | MovGetter.c | — |
| 0x117 | `LightWeight` | 战斗属性 | 备查 | If unit has 3 or less items, +3 speed. | SpdGetter.c | — |
| 0x118 | `Analytic` | 战斗属性 | 备查 | +10 ATK if SPD is less than enemy's by 4 or more. If between 1-3, then +5 ATK. | PreBattleCalc.c | — |
| 0x119 | `Lifetaker` | 行动后 | 对应 Lifetaker | Restore up to 25% current HP after attacking and defeating an enemy. | Heal.c | 人 |
| 0x11A | `Tsuzuku` | 行动后 | 备查 | Gain an additional action at the end of this unit's turn (Skill % activation). | Tsuzuku.c | — |
| 0x11B | `MysticBoost` | 战斗属性 | 对应 MysticBoost | Disables foe's skills as "calculate on lower def/res for damage". Restores 6 HP after combat. | Heal.c、PreBattleCalc.c | — |
| 0x11C | `GuardBearing` | 战斗属性 | 备查 | During first combat in enemy phase, if attacked, reduces 50 %damage from foe's first attack. | DefenderSkills.c、PreBattleCalc.c | — |
| 0x11D | `YuneWhispers` | 阶段开始 | 备查 | At start of turn, put ATK/SPD -6 to enemy who's RES is 3 less than unit's | YuneWhisper.c | 人 |
| 0x11E | `CounterRoar` | 战斗属性 | 备查 | Reduce 30% damage for fist attack from foe, and 70% damage for the next attacks. | DefenderSkills.c、PreBattleCalc.c | — |
| 0x11F | `Gambit` | 战斗属性 | 备查 | Reduce 50% damage on critical attack from the foe in melee. | DefenderSkills.c | — |
| 0x120 | `MagicGambit` | 战斗属性 | 备查 | Reduce 50% damage on critical attack from the foe at 2+ ranges. | DefenderSkills.c | — |
| 0x121 | `BeastAssault` | 战斗属性 | 备查 | Reduce 40% damage on non-critical attack | PreBattleCalc.c | — |
| 0x122 | `LightAndDark` | 战斗属性 | 备查 | Inflicts Atk/Spd/ Def/Res-5 on foe, neutralizes unit's penalties and foe's bonuses in battle | LightAndDark.c | — |
| 0x123 | `Bushido` | 战斗属性 | 备查 | Reduce damage as 4% AS diff (max 40%). Damage +7 | BattleDamage.c、PreBattleCalc.c | — |
| 0x124 | `DragonWall` | 战斗属性 | 备查 | Reduce damage as 4% RES diff (max 40%). | PreBattleCalc.c | — |
| 0x125 | `DragonWarth` | 战斗属性 | 备查 | Damage -20% of the first attack from the foe and attack+20% on first own attack | AttackerSkills.c、DefenderSkills.c | — |
| 0x126 | `BlueLionRule` | 战斗属性 | 备查 | Reduce damage as 4% DEF diff (max 40%). | PreBattleCalc.c | — |
| 0x127 | `FaerghusAncestry` | 战斗属性 | 备查 | Weapon damage doubled, weapon consumption doubled | BattleWeapon.c、PreBattleCalc.c | — |
| 0x128 | `CrusaderWard` | 战斗属性 | 备查 | Reduces damage from foe's second ranged attack onward by 80% | DefenderSkills.c | — |
| 0x129 | `Plus` | 范围效果 | 备查 | At the start of the turn, +4 to all combat stats for adjacent allies that have the 'Minus' skill. | PlusAndMinusSkills.c | — |
| 0x12A | `Minus` | 范围效果 | 备查 | At the start of the turn, +4 to all combat stats for adjacent allies that have the 'Plus' skill. | PlusAndMinusSkills.c | — |
| 0x12B | `VengefulFighter` | 战斗顺序 | 备查 | If HP is higher than 50% Always attack twice when under attack. | BattleOrder.c | — |
| 0x12C | `LuckySeven` | 单位属性 | 备查 | Apply a fresh +7 stat bonus on each subsequent turn. | DefGetter.c、LckGetter.c | — |
| 0x12D | `EvenFooted` | 单位属性 | 备查 | +1 MOV on even numbered turns. | MovGetter.c | — |
| 0x12E | `OddFooted` | 单位属性 | 备查 | +1 MOV on odd numbered turns. | MovGetter.c | — |
| 0x12F | `Slayer` | 特效 | 备查 | Deal effective damage to monster units. | CheckEffective.c | — |
| 0x130 | `Skybreaker` | 特效 | 备查 | Deal effective damage to flying units. | CheckEffective.c | — |
| 0x131 | `Nullify` | 特效 | 备查 | Unit is protected from all effective attacks. | CheckEffective.c | — |
| 0x132 | `Perch` | 战斗属性 | 备查 | Fliers receive terrain bonus. | TerrainBonus.c | 人 |
| 0x133 | `WingedShield` | 特效 | 备查 | Flying weakness is nullified and receive terrain effects. | CheckEffective.c、TerrainBonus.c | — |
| 0x134 | `BeastShield` | 特效 | 备查 | Nullifies any bonus damage targeting beast units equipping this skill. | CheckEffective.c | — |
| 0x135 | `Vigilance` | 战斗属性 | 首批 | Gain +20 Avoid. | PreBattleCalc.c | — |
| 0x136 | `AvoidSword` | 战斗属性 | 首批 | Grants avoid rate +20% if unit equips a Sword. | PreBattleCalc.c | — |
| 0x137 | `Vanity` | 战斗属性 | 备查 | Gain +2 Damage and +10 Hit when fighting enemy at 2 range. | PreBattleCalc.c | — |
| 0x138 | `ShortShield` | 战斗属性 | 备查 | Gain 6 Defense against attacks recieved in melee. | PreBattleCalc.c | — |
| 0x139 | `Opportunist` | 战斗属性 | 备查 | +4 damage if the foe cannot counter. | PreBattleCalc.c | — |
| 0x13A | `TowerShield` | 战斗属性 | 备查 | Gain 6 Defense against attacks received at range. | PreBattleCalc.c | — |
| 0x13B | `StunningSmile` | 战斗属性 | 备查 | If foe is male, inflicts -20 Avoid on that foe during combat. | PreBattleCalc.c | — |
| 0x13C | `Trample` | 战斗属性 | 备查 | +5 damage to unmounted units. | PreBattleCalc.c | — |
| 0x13D | `Loyalty` | 战斗属性 | 备查 | When within 2 spaces of a Lord, -3 damage taken, +15% Hit. | PreBattleCalc.c | — |
| 0x13E | `HolyAura` | 战斗属性 | 备查 | Gain +1 damage, +5% Hit, +5% Avoid, +5% Crit when using Light. | PreBattleCalc.c | — |
| 0x13F | `BlueFlame` | 战斗属性 | 备查 | Attack +2 to this unit. When adjacent to an ally with this skill, gain Attack +2. | PreBattleCalc.c | — |
| 0x140 | `DancingBlade` | 战斗属性 | 备查 | +4 Attack Speed/-2 Damage when unit's CON. is lower than the enemy. | BattleCalcReal.c | — |
| 0x141 | `QuickBurn` | 战斗属性 | 备查 | +15 Hit and Avoid. This bonus decreases each turn. | PreBattleCalc.c | — |
| 0x142 | `SlowBurn` | 战斗属性 | 备查 | +1 Hit and Avoid for each passing turn, up to 15. | PreBattleCalc.c | — |
| 0x143 | `NaturalCover` | 战斗属性 | 备查 | -3 damage taken when on terrain with effects. | PreBattleCalc.c | — |
| 0x144 | `RecklessFighter` | 战斗顺序 | 备查 | If HP is higher than 50% Both sides always attack twice. | BattleOrder.c | — |
| 0x145 | `BoldFighter` | 战斗顺序 | 备查 | If HP is higher than 50% Always attack twice when attacking. | BattleOrder.c | — |
| 0x146 | `Dazzle` | 战斗属性 | 备查 | Enemy cannot counterattack this unit. | BattleWeapon.c | — |
| 0x147 | `BidingBlow` | 战斗顺序 | 备查 | Attack twice if the enemy cannot counterattack. | BattleOrder.c | — |
| 0x148 | `Discipline` | 战中发动 | 备查 | Weapon experience gains are doubled for this unit. | BattleHit.c | — |
| 0x149 | `AdvantageChaser` | 战斗顺序 | 备查 | Unit always doubles if they have Weapon Triangle Advantage. | BattleOrder.c | — |
| 0x14A | `Nonconforming` | 武器相克 | 备查 | Invert the effect of the weapon triangle for both units in battle. | WeaponTriangle.c | — |
| 0x14B | `Moonlight` | 战斗属性 | 备查 | This unit cannot double, but the enemy cannot counterattack. | BattleOrder.c、BattleWeapon.c | — |
| 0x14C | `BlackMagic` | 战斗属性 | 备查 | Inflict a random bad status on the enemy. (Skill % activation). | BattleHitAttr.c | — |
| 0x14D | `LastWord` | 战斗属性 | 备查 | If the enemy doubles, this unit doubles. | BattleOrder.c | — |
| 0x14E | `Multiscale` | 战斗属性 | 储备 | Halve damage taken if the user is at full HP. | DefenderSkills.c、PreBattleCalc.c | — |
| 0x14F | `PridefulWarrior` | 战斗顺序 | 备查 | Unit always attacks last in the round, but always doubles. | BattleOrder.c | — |
| 0x150 | `MageSlayer` | 战斗属性 | 备查 | +2 damage and +10% crit against magical enemies. | PreBattleCalc.c | — |
| 0x151 | `TriangleAdept` | 武器相克 | 备查 | Doubles weapon triangle effects for this unit. | WeaponTriangle.c | — |
| 0x152 | `TriangleAdeptPlus` | 武器相克 | 备查 | Doubles weapon triangle effects for both units. | WeaponTriangle.c | — |
| 0x153 | `TowerShieldPlus` | 战斗属性 | 备查 | Take no damage from attacks received at range. | BattleCalcReal.c、DefenderSkills.c | — |
| 0x154 | `PoisonStrike` | 行动后 | 备查 | If user initiated combat, deal up to 20% of enemy's current HP in damage. | Hurt.c | — |
| 0x155 | `GrislyWound` | 行动后 | 备查 | Deal up to 20% of the enemy's current HP in damage, after combat. | Hurt.c | — |
| 0x156 | `Poise` | 单位属性 | 备查 | +1 MOV. Negates enemy weapon triangle advantage. | MovGetter.c、WeaponTriangle.c | — |
| 0x157 | `Enrage` | 战斗属性 | 备查 | Inflict Berserk on the opponent. (Skill % activation). | BattleHitAttr.c | — |
| 0x158 | `Petrify` | 战斗属性 | 备查 | Inflict stone on the opponent. (Skill % activation). | BattleHitAttr.c | — |
| 0x159 | `Amaterasu` | 阶段开始 | 备查 | Allies within 2 tiles recover 20% HP each turn. | PrePhaseHeal.c | — |
| 0x15A | `AirRaidAttack` | 战斗属性 | 备查 | When standing on a tile the enemy cannot enter, ATK + 5. | PreBattleCalc.c | — |
| 0x15B | `AirRaidAvoid` | 战斗属性 | 备查 | When standing on a tile the enemy cannot enter, AVO + 15. | PreBattleCalc.c | — |
| 0x15C | `AirRaidCrit` | 战斗属性 | 备查 | When standing on a tile the enemy cannot enter, CRT + 5. | PreBattleCalc.c | — |
| 0x15D | `AirRaidDefense` | 战斗属性 | 备查 | When standing on a tile the enemy cannot enter, DEF + 5. | PreBattleCalc.c | — |
| 0x15E | `AirRaidHit` | 战斗属性 | 备查 | When standing on a tile the enemy cannot enter, HIT + 15. | PreBattleCalc.c | — |
| 0x15F | `AirRaidResistance` | 战斗属性 | 备查 | When standing on a tile the enemy cannot enter, RES + 5. | PreBattleCalc.c | — |
| 0x160 | `AirRaidSpeed` | 战斗属性 | 备查 | When standing on a tile the enemy cannot enter, SPD + 5. | PreBattleCalc.c | — |
| 0x161 | `Pickup` | 战斗属性 | 备查 | Obtain the last item in the enemy's inventory after attacking and killing them. (Luck % activation) | BattleHit.c | — |
| 0x162 | `IndoorMarch` | 阶段开始 | 备查 | +2 MOV at the start of the turn, if the unit is on indoor terrain. | TileCheck.c | — |
| 0x163 | `NatureRush` | 阶段开始 | 备查 | +2 MOV at the start of the turn, if the unit is on outdoor terrain. | TileCheck.c | — |
| 0x164 | `Expertise` | 战斗属性 | 备查 | Halve damage taken from critical hits. | DefenderSkills.c | — |
| 0x165 | `PassionsFlow` | 战斗顺序 | 备查 | Unit doubles if currently gaining support bonuses. | BattleOrder.c | — |
| 0x166 | `LadyBlade` | 战斗属性 | 备查 | If this unit is female, double weapon might. | PreBattleCalc.c | — |
| 0x167 | `ShrewdPotential` | 单位属性 | 备查 | +1 to stat boosters used by this unit. | IER-extra.c | — |
| 0x168 | `SteadyBrawler` | 战斗属性 | 备查 | +25% damage if this unit can double, -25% damage if not. | AttackerSkills.c、PreBattleCalc.c | — |
| 0x169 | `KeepUp` | 范围效果 | 备查 | +2 to MOV at the start of the turn, if within 3 tiles of an ally with Canto or Canto+. | KeepUp.c | — |
| 0x16A | `CloseCombat` | 战斗顺序 | 备查 | +2 damage if at 1 range. Your double attacks occur before countering. | BattleOrder.c、PreBattleCalc.c | — |
| 0x16B | `ArmorMarch` | 单位属性 | 备查 | At the start of the turn, if unit is adjacent to an armor ally, unit and adjacent armor allies +2 MOV. | ArmorMarch.c | — |
| 0x16C | `Eclipse` | 战中发动 | 备查 | Halve the opponent's current HP. (Skill % activation). | BattleHitAttr.c | — |
| 0x16D | `Barricade` | 战斗属性 | 备查 | Damage taken is halved in this combat only, after first being struck. | DefenderSkills.c | — |
| 0x16E | `BarricadePlus` | 战斗属性 | 备查 | Damage taken is halved in this combat only, after every strike against this unit. | DefenderSkills.c | — |
| 0x16F | `LunarBrace` | 战斗属性 | 备查 | Negate 25% of enemy defense. | PreBattleCalc.c | — |
| 0x170 | `Pursuer` | 战斗属性 | 备查 | If initiating combat, attack speed +5, attack + 25% of unit speed, double attack immediately. | BattleOrder.c、PreBattleCalc.c | — |
| 0x171 | `QuickLearner` | 战斗顺序 | 备查 | When attacking a higher level enemy, this unit doubles. | BattleOrder.c | — |
| 0x172 | `EffectSpore` | 战斗属性 | 备查 | If attacked, 50% chance of inflicting poison, silence or sleep. | BattleHitAttr.c | — |
| 0x173 | `DominantArm` | 战斗属性 | 备查 | If the unit's equipped weapon is the same type as their highest weapon rank, +50% weapon ATK. | PreBattleCalc.c | — |
| 0x174 | `SolidRock` | 特效 | 备查 | Halves effective damage against this unit. | PreBattleCalc.c | — |
| 0x175 | `Sturdy` | 战中发动 | 储备 | If the unit has full HP at the start of the fight, they cannot die. | BattleHitAttr.c | — |
| 0x176 | `FranticSwing` | 战斗属性 | 备查 | If hit rate is less than or equal to 50%, +50 crit. | BattleCalcReal.c | — |
| 0x177 | `SocialButterfly` | 其他 | 备查 | This unit gains support points at twice the usual rate. | BwlSupport.c | — |
| 0x178 | `MeleeManiac` | 战斗属性 | 备查 | Deal 2x damage at 1 range, take 2x damage otherwise. | PreBattleCalc.c | 人 |
| 0x179 | `CriticalOverload` | 战斗属性 | 备查 | +1% crit for every +3% hit over 100%. | BattleCalcReal.c | — |
| 0x17A | `WyvernFlight` | 战斗属性 | 备查 | Debuff the foe based on DEF diff if unit's SPD &gt; foe's SPD-10 | PreBattleCalc.c | — |
| 0x17B | `YngviAscendant` | 战斗顺序 | 备查 | Follow-up attack cannot be nullified and occurs immediately if exists | BattleOrder.c | — |
| 0x17C | `DragonWrath` | 战斗顺序 | 备查 | Exec none-cancellable guaranteed double attack as defender with HP&gt;50% | BattleOrder.c | — |
| 0x17D | `BrashAssault` | 战斗顺序 | 备查 | If foe can counter, follow-up attack is guaranteed | BattleOrder.c | — |
| 0x17E | `Scendscale` | 战斗属性 | 备查 | Deals 25% of unit's Atk as damage. After combat, if unit attacked, takes 7 damage. | BattleDamage.c、Hurt.c | — |
| 0x17F | `LawsOfSacae` | 战斗属性 | 备查 | If attacked with 2+ allies in 2x2, ATK/SPD/DEF/RES +4 | PreBattleCalc.c | — |
| 0x180 | `ShieldPulse` | 战中发动 | 备查 | Reduce 50% damage on foe's critical attack | DefenderSkills.c | — |
| 0x181 | `BestDefense` | 战斗属性 | 备查 | If unit initiates combat Transfer defense to attack | BattleCalcReal.c | — |
| 0x182 | `DoOrDie` | 战斗属性 | 备查 | If the enemy's damage exceeds current HP, deal effective damage. | CheckEffective.c | — |
| 0x183 | `OverKill` | 战斗属性 | 备查 | Unit is healed for surplus damage if enemy defeated. | BattleHit.c | 人 |
| 0x184 | `Momentum` | 战斗属性 | 备查 | Each follow-up attack increases CRIT +10%. | BattleHit.c | — |
| 0x185 | `FatalTen` | 战中发动 | 备查 | If unit attacks 10 times during one turn, he wins the Duel. | AttackerSkills.c | 职 |
| 0x186 | `LionFlame` | 战斗属性 | 备查 | Grants CRIT+15%, ATK+4 in melee, but cause CRIT-100%, ATK-3 in range | PreBattleCalc.c | — |
| 0x187 | `LimitBreak` | 战中发动 | 备查 | After 5 hits, next attack deals double damage with 100% accuracy. | AttackerSkills.c、BattleHit.c | — |
| 0x188 | `ImmovableObject` | 战斗属性 | 备查 | Unit takes damage -50%, but sets unit and foe's AVO to 0 | BattleCalcReal.c、PreBattleCalc.c | — |
| 0x189 | `UnstoppableForce` | 战斗属性 | 备查 | Unit damage +100%, but sets unit and foe's AVO to 0 | BattleCalcReal.c、PreBattleCalc.c | 人 |
| 0x18A | `WeaponHeal` | 其他 | 备查 | 50% chance to restore 1 durability to ally's equipped weapon after healing. | ItemUse.c | — |
| 0x18B | `BloodReaver` | 战斗属性 | 备查 | Consumes 5 HP to boost damage by foe's 20% max HP in each round | AttackerSkills.c | — |
| 0x18C | `Saint` | 其他 | 备查 | Unit may not cost HP when using B/W.Magic. | HpCost.c | — |
| 0x18D | `Witch` | 战斗属性 | 备查 | B.Magic might +5 | PreBattleCalc.c | — |
| 0x18E | `KeenFighter` | 战斗属性 | 备查 | Unit takes 50% damage if the opponent can double. | PreBattleCalc.c | — |
| 0x18F | `QuickDraw` | 战斗属性 | 备查 | +4 Damage when initiating battle. | PreBattleCalc.c | — |
| 0x190 | `ChaosStyle` | 战斗属性 | 备查 | +3 AS when using a physical weapon against a magical foe, or vice versa. | PreBattleCalc.c | — |
| 0x191 | `ElbowRoom` | 战斗属性 | 备查 | +3 damage dealt when on open terrain. | PreBattleCalc.c | — |
| 0x192 | `BattleVeteran` | 战斗属性 | 备查 | Gain +1 damage and +5% Hit per 10 levels unit has. | PreBattleCalc.c | — |
| 0x193 | `Technician` | 战斗属性 | 备查 | If the user is holding an E-ranked weapon, boost weapon damage by 50%. | PreBattleCalc.c | — |
| 0x194 | `KillingMachine` | 战斗属性 | 备查 | Double this unit's total crit rate. | PreBattleCalc.c | — |
| 0x195 | `DivinePulse` | 战中发动 | 备查 | Try to turn a missed attack into a hit (30% + Luck % activation). | BattleHit.c | — |
| 0x196 | `Dishonorbreaker` | 战斗属性 | 备查 | When only 1 unit attacks, he gain +50 avoid but -50 hit. | PreBattleCalc.c | — |
| 0x197 | `Stubborn` | 战斗属性 | 备查 | If unit has more Losses than enemy, gains +5 str/spd. | PreBattleCalc.c | — |
| 0x198 | `Shakedown` | 行动后 | 备查 | When initiating battle, steal gold equal to damage dealt.(Luck % activation) | Shakedown.c | — |
| 0x199 | `SeaWays` | 移动 | 备查 | Can walk On Water | MoveCost.c | — |
| 0x19A | `Deal` | 其他 | 备查 | Reduce cost of items bought by this unit by 20%. | Price.c | — |
| 0x19B | `Bargain` | 其他 | 储备 | Reduce cost of items bought by this unit by 50%. | Price.c | — |
| 0x19C | `DevilsPact` | 战中发动 | 备查 | Inflict the Devil effect upon the enemy unit. | BattleHitAttr.c | — |
| 0x19D | `DevilsWhim` | 战中发动 | 备查 | Inflict the Devil effect upon both units. | BattleHitAttr.c | — |
| 0x19E | `DevilsLuck` | 战中发动 | 备查 | Give the unit's devil effect to the enemy in battle. | BattleHitAttr.c | — |
| 0x19F | `Guidance` | 移动 | 备查 | Provide 2 additional movement for non-flier allies | Movement.c | — |
| 0x1A0 | `SoaringGuidance` | 移动 | 备查 | Provide 1 additional movement for allies | Movement.c | — |
| 0x1A1 | `FlierFormation` | 移动 | 备查 | Flier allies can provides 3 additional movement for the unit | Movement.c | — |
| 0x1A2 | `SoaringWings` | 移动 | 备查 | Allies can provides 1 additional movement for the unit | Movement.c | — |
| 0x1A3 | `DetailedReport` | 移动 | 对应 MoveDetailedReport | if HP&gt;50%, ranged foes cannot move throgh 2x2 spaces adjacent. | Movement.c | — |
| 0x1A4 | `HighGround` | 射程 | 备查 | +2 range for bows and tomes when unit is atop forts. | RangeGetter.c | — |
| 0x1A5 | `PointBlank` | 射程 | 储备 | Set minimum range of bows to 1. | RangeGetter.c | — |
| 0x1A6 | `StaffSavant` | 射程 | 储备 | +1 range for staves. | RangeGetter.c | — |
| 0x1A7 | `Airlock` | 阶段开始 | 备查 | Set weather to clear at the start of the turn. | WeatherSkills.c | — |
| 0x1A8 | `Drought` | 阶段开始 | 排除 | Set weather to sunny at the start of the turn. | WeatherSkills.c | — |
| 0x1A9 | `Drizzle` | 阶段开始 | 排除 | Set weather to rain at the start of the turn. | WeatherSkills.c | — |
| 0x1AA | `SnowWarning` | 阶段开始 | 排除 | Set weather to snowing at the start of the turn. | WeatherSkills.c | — |
| 0x1AB | `SandStream` | 阶段开始 | 排除 | Set weather to a sandstorm at the start of the turn. | WeatherSkills.c | — |
| 0x1AC | `Chlorophyll` | 战斗属性 | 备查 | If it is sunny, double this unit's battle speed. | PreBattleCalc.c | — |
| 0x1AD | `SlushRush` | 战斗属性 | 备查 | If it is snowing, double this this unit's battle speed. | PreBattleCalc.c | — |
| 0x1AE | `SandRush` | 战斗属性 | 备查 | If there is a sandstorm, double this unit's battle speed. | PreBattleCalc.c | — |
| 0x1AF | `SwiftSwim` | 战斗属性 | 备查 | If it is raining, double this unit's battle speed. | PreBattleCalc.c | — |
| 0x1B0 | `SolarPower` | 战斗属性 | 备查 | If the weather is sunny, +25% damage when using magic. | PreBattleCalc.c | — |
| 0x1B1 | `SealDefense` | 减益 | 备查 | Debuff the enemy's DEF by 6 after combat. Recover 1/turn. | SealSkills.c | — |
| 0x1B2 | `SealLuck` | 减益 | 备查 | Debuff the enemy's LCK by 6 after combat. Recover 1/turn. | SealSkills.c | — |
| 0x1B3 | `SealMagic` | 减益 | 备查 | Debuff the enemy's MAG by 6 after combat. Recover 1/turn. | SealSkills.c | — |
| 0x1B4 | `SealResistance` | 减益 | 备查 | Debuff the enemy's RES by 6 after combat. Recover 1/turn. | SealSkills.c | — |
| 0x1B5 | `SealSkill` | 减益 | 备查 | Debuff the enemy's SKL by 6 after combat. Recover 1/turn. | SealSkills.c | — |
| 0x1B6 | `SealSpeed` | 减益 | 备查 | Debuff the enemy's SPD by 6 after combat. Recover 1/turn. | SealSkills.c | — |
| 0x1B7 | `SealStrength` | 减益 | 备查 | Debuff the enemy's STR by 6 after combat. Recover 1/turn. | SealSkills.c | — |
| 0x1B8 | `InitStrong` | 单位属性 | 备查 | +7 STR at the beginning of the turn. | Initiative.c | — |
| 0x1B9 | `InitClever` | 单位属性 | 备查 | +7 MAG at the beginning of the turn. | Initiative.c | — |
| 0x1BA | `InitDeft` | 单位属性 | 备查 | +7 SKL at the beginning of the turn. | Initiative.c | — |
| 0x1BB | `InitQuick` | 单位属性 | 备查 | +7 SPD at the beginning of the turn. | Initiative.c | — |
| 0x1BC | `InitSturdy` | 单位属性 | 备查 | +7 DEF at the beginning of the turn. | Initiative.c | — |
| 0x1BD | `InitCalm` | 单位属性 | 备查 | +7 RES at the beginning of the turn. | Initiative.c | — |
| 0x1BE | `InitLucky` | 单位属性 | 备查 | +7 LUCK at the beginning of the turn. | Initiative.c | — |
| 0x1BF | `InitNimble` | 单位属性 | 备查 | +7 MOV at the beginning of the turn. | Initiative.c | — |
| 0x1C0 | `InitSpectrum` | 单位属性 | 备查 | +7 to all stats at the beginning of the turn. | Initiative.c | 人 |
| 0x1C1 | `OathDefense` | 单位属性 | 备查 | +4 DEF at the start of the turn if an adjacent ally is present. | OathRouseSkills.c | — |
| 0x1C2 | `OathLuck` | 单位属性 | 备查 | +4 LUCK at the start of the turn if an adjacent ally is present. | OathRouseSkills.c | — |
| 0x1C3 | `OathMagic` | 单位属性 | 备查 | +4 MAG at the start of the turn if an adjacent ally is present. | OathRouseSkills.c | — |
| 0x1C4 | `OathMovement` | 单位属性 | 备查 | +4 MOV at the start of the turn if an adjacent ally is present. | OathRouseSkills.c | — |
| 0x1C5 | `OathResistance` | 单位属性 | 备查 | +4 RES at the start of the turn if an adjacent ally is present. | OathRouseSkills.c | — |
| 0x1C6 | `OathSkill` | 单位属性 | 备查 | +4 SKL at the start of the turn if an adjacent ally is present. | OathRouseSkills.c | — |
| 0x1C7 | `OathSpeed` | 单位属性 | 备查 | +4 SPD at the start of the turn if an adjacent ally is present. | OathRouseSkills.c | — |
| 0x1C8 | `OathStrength` | 单位属性 | 备查 | +4 STR at the start of the turn if an adjacent ally is present. | OathRouseSkills.c | — |
| 0x1C9 | `RouseDefense` | 单位属性 | 备查 | +4 DEF at the start of the turn if an adjacent ally isn't present. | OathRouseSkills.c | — |
| 0x1CA | `RouseLuck` | 单位属性 | 备查 | +4 LUCK at the start of the turn if an adjacent ally isn't present. | OathRouseSkills.c | — |
| 0x1CB | `RouseMagic` | 单位属性 | 备查 | +4 MAG at the start of the turn if an adjacent ally isn't present. | OathRouseSkills.c | — |
| 0x1CC | `RouseMovement` | 单位属性 | 备查 | +4 MOV at the start of the turn if an adjacent ally isn't present. | OathRouseSkills.c | — |
| 0x1CD | `RouseResistance` | 单位属性 | 备查 | +4 RES at the start of the turn if an adjacent ally isn't present. | OathRouseSkills.c | — |
| 0x1CE | `RouseSkill` | 单位属性 | 备查 | +4 SKL at the start of the turn if an adjacent ally isn't present. | OathRouseSkills.c | — |
| 0x1CF | `RouseSpeed` | 单位属性 | 备查 | +4 SPD at the start of the turn if an adjacent ally isn't present. | OathRouseSkills.c | — |
| 0x1D0 | `RouseStrength` | 单位属性 | 备查 | +4 STR at the start of the turn if an adjacent ally isn't present. | OathRouseSkills.c | — |
| 0x1D1 | `DefenseBoost` | 单位属性 | 备查 | +1 DEF per turn up to a maximum of 6 turns. | DefGetter.c | — |
| 0x1D2 | `LuckBoost` | 单位属性 | 备查 | +1 LUCK per turn up to a maximum of 6 turns. | LckGetter.c | — |
| 0x1D3 | `MagicBoost` | 单位属性 | 备查 | +1 MAG per turn up to a maximum of 6 turns. | MagGetter.c | — |
| 0x1D4 | `MoveBoost` | 单位属性 | 备查 | +1 MOV per turn up to a maximum of 6 turns. | MovGetter.c | — |
| 0x1D5 | `ResistanceBoost` | 单位属性 | 备查 | +1 RES per turn up to a maximum of 6 turns. | ResGetter.c | — |
| 0x1D6 | `SkillBoost` | 单位属性 | 备查 | +1 SKL per turn up to a maximum of 6 turns. | SklGetter.c | — |
| 0x1D7 | `SpeedBoost` | 单位属性 | 备查 | +1 SPD per turn up to a maximum of 6 turns. | SpdGetter.c | — |
| 0x1D8 | `StrengthBoost` | 单位属性 | 备查 | +1 STR per turn up to a maximum of 6 turns. | PowGetter.c | — |
| 0x1D9 | `SpectrumBoost` | 单位属性 | 备查 | +1 to all stats per turn up to a maximum of 6 turns. | DefGetter.c、LckGetter.c | 职 |
| 0x1DA | `GentleFlower` | 其他 | 备查 | Allies within 2 spaces restore x1.5 as much HP from healing items. | HealAmount.c | — |
| 0x1DB | `Admiration` | 其他 | 备查 | -2 damage taken if two female allies are adjacent within 2 spaces. | PreBattleCalc.c | — |
| 0x1DC | `FairyTaleFolk` | 其他 | 备查 | +2 damage dealt if a male ally and a female ally are adjacent within 2 spaces. | PreBattleCalc.c | — |
| 0x1DD | `RainDish` | 阶段开始 | 备查 | If it is raining, then restore 30% of max HP at the start of each turn. | PrePhaseHeal.c | — |
| 0x1DE | `Boon` | 阶段开始 | 备查 | Heal bad status effects at the beginning of the turn. | StatusEffects.c | — |
| 0x1DF | `FreeSpirit` | 回合结束 | 备查 | If not act at the end of phase, grants all stats +5 at enemy phase. | FreeSpirit.c | 人 |
| 0x1E0 | `FailGale` | 行动后 | 备查 | Move again after attacking and failing to harm an enemy. | Tsuzuku.c | — |
| 0x1E1 | `Clearance` | 行动后 | 备查 | Clear own negative status after combat | Clearance.c | — |
| 0x1E2 | `Despoil` | 行动后 | 储备 | Gain a red gem after killing an enemy unit. (Skill % activation) | GetItem.c | — |
| 0x1E3 | `GoldDigger` | 行动后 | 备查 | Gain 100 gold after killing an enemy. | GetItem.c | — |
| 0x1E4 | `Glorifier` | 战斗属性 | 备查 | If enemy defeated, grants stat+3 until next combat | Glorifier.c | — |
| 0x1E5 | `Thunderstorm` | 行动后 | 备查 | Call thunder-storm with AOE damage on emey when attacking from distance. | Thunderstorm.c | 人 |
| 0x1E6 | `EndlessVitality` | 未归类 | 对应 EndlessVitality | Unit restores 20% HP after every battle it participates in. | Heal.c | — |
| 0x1E7 | `Dance` | 指令 | 备查 | Art: Unit can use "Dance" command. | SkillMenuInfo.c | 职 |
| 0x1E8 | `LockTouch` | 指令 | 备查 | Art: Unit can use "Pick" command. | SkillMenuInfo.c | 职 |
| 0x1E9 | `Summon` | 指令 | 排除 | Art: Unit summon a monter on assistance | SkillMenuInfo.c | 职 |
| 0x1EA | `Steal` | 指令 | 备查 | Unit can use "Steal" command. | SkillMenuInfo.c | — |
| 0x1EB | `Supply` | 指令 | 备查 | Unit can use "Supply" command. | Supply.c | 人 |
| 0x1EC | `LightRune` | 指令 | 排除 | Art: Consumes 20 HP to seal an area | LightRune.c、SkillActionInfo.c | 人 |
| 0x1ED | `Mine` | 指令 | 排除 | Art: Consumes 20 HP to plant a mine in an area | Mine.c、SkillActionInfo.c | 人 |
| 0x1EE | `RallyDefense` | 指令 | 备查 | Art: +4 DEF to all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | — |
| 0x1EF | `RallyLuck` | 指令 | 备查 | Art: +4 LCK to all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | — |
| 0x1F0 | `RallyMagic` | 指令 | 备查 | Art: +4 MAG to all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | — |
| 0x1F1 | `RallyMovement` | 指令 | 备查 | Art: +4 MOV to all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | 人 |
| 0x1F2 | `RallyResistance` | 指令 | 备查 | Art: +4 RES to all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | — |
| 0x1F3 | `RallySkill` | 指令 | 备查 | Art: +4 SKL to all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | — |
| 0x1F4 | `RallySpeed` | 指令 | 备查 | Art: +4 SPD to all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | — |
| 0x1F5 | `RallyStrength` | 指令 | 备查 | Art: +4 STR to all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | — |
| 0x1F6 | `RallySpectrum` | 指令 | 备查 | Art: +4 all stats for all allies in a 2x2 radius of user. | Rally.c、SkillActionInfo.c | — |
| 0x1F7 | `GoddessDance` | 指令 | 备查 | Art: Refresh all adjacent allies to the user. | GoddessDance.c、SkillActionInfo.c | 职 |
| 0x1F8 | `Stride` | 指令 | 备查 | Increase the movement of all allies within 3 tiles by 3. | SkillActionInfo.c、SkillMenuInfo.c | — |
| 0x1F9 | `Blacksmith` | 指令 | 备查 | Pay 1000 gold to restore the user's equipped weapon, if from armory and C rank or less. | Repair.c、SkillActionInfo.c | 人 |
| 0x1FA | `Latona` | 其他 | 备查 | Unit can use holly W.Mag: Latona. | 未见直引 | 人 |
| 0x1FB | `DivineReprieve` | 未归类 | 备查 | Once per chapter, immediately start next player phase. | DivineReprieve.c、SkillActionInfo.c | 职 |
| 0x1FC | `Pivot` | 未归类 | 备查 | Unit moves to opposite side of target ally. | HmuCommon.c、Pivot.c | — |
| 0x1FD | `Reposition` | 未归类 | 储备 | Target ally moves to opposite side of unit. | HmuCommon.c、Reposition.c | — |
| 0x1FE | `Swap` | 未归类 | 备查 | Unit and target ally swap spaces. | HmuCommon.c、SkillActionInfo.c | — |
| 0x1FF | `Shove` | 未归类 | 备查 | Pushes target ally 1 space away. | HmuCommon.c、Shove.c | — |
| 0x200 | `Smite` | 未归类 | 备查 | Pushes target ally 2 spaces away. | HmuCommon.c、SkillActionInfo.c | — |
| 0x201 | `COMBAT_Galeforce` | 战技 | 战技 | Art: ATK +3, Move again after defeating enemy. | 未见直引 | — |
| 0x202 | `COMBAT_Gamble` | 战技 | 战技 | Art: A reckless attack with halved hit but doubled crit. | BattleCalcReal.c | 职 |
| 0x203 | `COMBAT_Detonate` | 战技 | 战技 | Art: Strike a powerful pierced blow by sacrificing own weapon | 未见直引 | 人 |
| 0x204 | `COMBAT_BloodTribute` | 战技 | 战技 | Art: Sacrifice 30% HP to deal more damage as the cost. | MiscHooks.c | — |
| 0x205 | `COMBAT_CrimsonStrike` | 战技 | 战技 | Art: Sacrifice 50% HP to deal more damage as the cost. | MiscHooks.c | 物 |
| 0x206 | `COMBAT_VitalReckoning` | 战技 | 战技 | Art: Sacrifice 80% HP to deal more damage as the cost. | MiscHooks.c | 职 |

### skills-item（23）

| 编号 | 技能 | 类别 | 处理 | 上游效果 | 代码线索 | 配表 |
| --- | --- | --- | --- | --- | --- | --- |
| 0x301 | `RuinedBladePlus` | 战斗属性 | 备查 | Spd +5, deal real damage +5, battle hit +1 but cannot crit. | BattleDamage.c、BattleOrder.c | 物武 |
| 0x302 | `COMBAT_Grounder` | 战技 | 战技 | Unit get combat-art: Grounder | 未见直引 | 武 |
| 0x303 | `COMBAT_BaneOfMonsters` | 战技 | 战技 | Unit get combat-art: B-Monster | 未见直引 | 武 |
| 0x304 | `COMBAT_Hexblade` | 战技 | 战技 | Unit get combat-art: Hexblade | 未见直引 | 武 |
| 0x305 | `COMBAT_FoudroyantStrike` | 战技 | 战技 | Unit get combat-art: Foudroyant | 未见直引 | — |
| 0x306 | `COMBAT_TempestLance` | 战技 | 战技 | Unit get combat-art: Tempest | 未见直引 | — |
| 0x307 | `COMBAT_SwiftStrikes` | 战技 | 战技 | Unit get combat-art: Swift Strike | 未见直引 | — |
| 0x308 | `COMBAT_FrozenLance` | 战技 | 战技 | Unit get combat-art: Frozen | 未见直引 | — |
| 0x309 | `COMBAT_Vengeance` | 战技 | 战技 | Unit get combat-art: Vengeance | 未见直引 | — |
| 0x30A | `COMBAT_HelmSplitter` | 战技 | 战技 | Unit get combat-art: HelmSplit | 未见直引 | — |
| 0x30B | `COMBAT_LightningAxe` | 战技 | 战技 | Unit get combat-art: Lightning | 未见直引 | — |
| 0x30C | `COMBAT_WarMasterStrike` | 战技 | 战技 | Unit get combat-art: W-M Strike | 未见直引 | — |
| 0x30D | `COMBAT_CurvedShot` | 战技 | 战技 | Unit get combat-art: Curve Shot | 未见直引 | — |
| 0x30E | `COMBAT_Deadeye` | 战技 | 战技 | Unit get combat-art: Dead Eye | 未见直引 | — |
| 0x30F | `COMBAT_Encloser` | 战技 | 战技 | Unit get combat-art: Encloser | 未见直引 | — |
| 0x310 | `COMBAT_EncloserPlus` | 战技 | 战技 | Unit get combat-art: Encloser+ | 未见直引 | — |
| 0x311 | `COMBAT_MonsterBlast` | 战技 | 战技 | Unit get combat-art: M-Blast | 未见直引 | — |
| 0x312 | `COMBAT_SchismShot` | 战技 | 战技 | Unit get combat-art: Schism Shot | 未见直引 | — |
| 0x313 | `COMBAT_BreakShot` | 战技 | 战技 | Unit get combat-art: Break Shot | 未见直引 | — |
| 0x314 | `COMBAT_BreakShotPlus` | 战技 | 战技 | Unit get combat-art: Break Shot+ | 未见直引 | — |
| 0x315 | `COMBAT_WaningShot` | 战技 | 战技 | Unit get combat-art: Waning Shot | 未见直引 | — |
| 0x316 | `COMBAT_WaningShotPlus` | 战技 | 战技 | Unit get combat-art: Waning Shot+ | 未见直引 | — |
| 0x317 | `COMBAT_HuntersVolley` | 战技 | 战技 | Unit get combat-art: H-Volley | 未见直引 | — |

### 未计入编号的资料

以下 13 个名字在上游 SkillInfo.c 有资料位置，但没有进入本次有效 SID 集合。移植前先确认是否为停用或预留条目。

`LEGEND_4`、`LEGEND_5`、`LiquidOoze`、`LiveToServe`、`LullDefense`、`LullLuck`、`LullMagic`、`LullMovement`、`LullResistance`、`LullSkill`、`LullSpectrum`、`LullSpeed`、`LullStrength`。

## 4. 更新口径

换基线时重新比对三份上游枚举、生成头、说明和资料表，优先核对改名项。FE6 分别更新编号、参数、入口及分配，再回看首批组合是否仍有缺口。学习表和 SID 采用追加方式，详见 [移植指南](../../agent-guides/port-skill/SKILL.md)。这份清单未做构建、模拟器或通关验证。

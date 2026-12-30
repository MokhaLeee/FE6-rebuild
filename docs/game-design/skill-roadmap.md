# 技能开发路线图

> 第一轮评审稿。基线为 FE6-rebuild `444925ef` 与 `~/fe8u-cskillsys-kernel` 的 `4c31c1c0`。按 [15 个流派](skill-combos.md) 的成型条件筛选，逐项来源见 [技能目录](skill-catalog.md)。本文决定本轮推荐做哪些工作，原目录中的“首批、储备、备查”仅代表当时的检索建议。未改代码、技能表或存档。

**建议先让现有技能真正能搭在一起，然后只从上游移植 38 项，另写 4 项。** 第一批交付给玩家的体验是自己把埋伏与怒装到同一人身上，或用枪 C 双击同时回 HP 和 MP。下一批再让回避、祈祷和远射能独立成型。允许玩家叠到敌方零命中、稳定免死、连续清场。只有无法结束的自动循环、显示与实际不符、事件卡死需要阻断。

## 1. 范围与口径

| 来源 | 保留 | 修改 | 移植 | 新增 | 淘汰或不纳入 | 合计 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 上游编号逐项归类 | 30 | 3 | 38 | — | 456 | 527 |
| FE6 现有编号 | 42 | 3 | — | — | 6 | 51 |
| 首轮目标技能 | 42 | 3 | 38 | 4 | — | 87 |

前两行有 39 项重合，不能相加。上游 527 项中，39 项在 FE6 有同名或明确别名，其中 6 项为本地占位。剩余 488 项选 38 项移植，450 项按附录分流或暂缓。12 项仅在本地有直接实现，主要是 MP 和吸血。最终 87 项含固定与敌用能力，不等于全军都能自由装备 87 项。

| 工作类型 | 实际开发动作 |
| --- | --- |
| 保留 | 保留核心计算。检查是否有获得渠道、显示、组合结算和适用角色。未分配仍有开发工作 |
| 修改 | 在既有 SID 上修复行为、资料或显示，不另造重复编号 |
| 移植 | 引入上游机制并适配本地结算。需要改语义的移植项仍只计一次 |
| 新增 | 暂定本地名，无直接等价上游 SID。实现前核对中文名和最终命名 |
| 淘汰 | 本轮不作为可玩技能投放。保留已有编号、学习位和测试用途。已分流的战技与职业功能仍可使用 |

**筛选依据。** 优先补齐一个流派缺少的最后一件，再选能被多个流派复用的技能。已有玩法可借战技、职业或装备完成时，优先复用。相同效果的数值档位仅在能创造明确搭配时同时保留，例如两档弓射程相加、两档发动率强化叠加。新增人物签名等角色方案确定后另列，不提前挤占这批名额。

## 2. 按可玩成果安排开发

开发阶段决定先实现什么，具体发放时间另按战役决定。例如 P1 做好必发入口，玩家仍可在后期才拿到 RightfulArch。每阶段的通过条件是未来验收目标，当前未做运行验证。

| 阶段 | 保留 / 修改 / 移植 / 新增 | 先做的公共工作 | 这一阶段应能展示什么 |
| --- | --- | --- | --- |
| P0 接通已有组件 | 12 / 2 / 0 / 0 | 三槽整备、个人习得与公共解锁分离、只学不自动装、取得来源与存档 | 同人伏怒，双击回本，射程叠加。另冻结六个占位 |
| P1 首批强组合 | 11 / 1 / 8 / 2 | 距离命中、Shield 生效位、统一发动率、受击致死与战后回复 | 回避 T、全距离伏怒、无限祈祷和魔眼远射 |
| P2 连锁与分队 | 7 / 0 / 20 / 2 | 完整再动、逐击记录、反伤归属、护盾、光环刷新与合法位移 | 连续击杀、满血防守、先毒后杀、两队互相接应 |
| P3 育成与扩展 | 12 / 0 / 10 / 0 | 经验与成长顺序、库存及商店、复核职业与敌方模板 | 战斗收益转为购书和培养能力，补齐满血连击与命中上限 |

### 2.1 可以直接开工的任务

1. **P0a　先给玩家一套能自己装的技能。** 保留罗伊原个人学习表顺序，给一名同伴开放埋伏，放一本怒与一个公共主动命中选项。先让两个角色能同时装备公共技能，再验证一本书只教一人。槽满只收藏，重新读档时检查来源和装配。
2. **P0b　复用战技。** 给能用枪 C 的角色提供 HpDrain、MpSiphon、MpHunter，使用已有 [SwiftStrikes](../../gameinfo/combatart/combat-art-info.c)。两击各 12 伤可各回 3 MP，抵消 6 MP。对照首击击杀、未命中、回复溢出，确认只对真实发生的伤害返费。不要为 Swift 再建被动 SID。
3. **P1a　先做可读的距离和装备。** 按[整体设计 §4.3](gameplay-design.md)先做射程衰减，再接 MagicEye 与[首批四件 Shield](shield-design.md)。同一目标比较 2、3、4、5 格，镜片换人后双方预览都刷新。回避按不同 SID 累加，饰品与本人同 SID 去重。
4. **P1b　统一判定。** 复用 [BattleOrder](../../src/Core/BattleSys/BattleOrder.c) 的先攻次序。先判能否反击，再判谁先出手。新增概率入口给 Inori、Galeforce、Armsthrift、Despoil 等复用。建议普通概率按显示值单次等概率掷骰，100% 必发，明确区别于上游 Roll2RN。独立的命中、必杀不受发动率强化影响。
5. **P2a　先打通完整再动。** 从一次主动击杀开始，先结算击杀、经验、耐久与回复，再判剧情是否结束和能否续动。上游 Tsuzuku.c 中的已使用标记不可直接照搬到无限击杀链。每次新的合法击杀可再给一次行动，玩家可随时待机。战后再移动不能重复发完整行动。
6. **P2b　先校验记录容量再增加子击。** [BATTLE_HIT_MAX](../../include/battle.h) 当前为 20，双方共用。流星展开与勇者组合可能超限。先定分段记录或扩容，避免静默截断。反伤借用上游 BattleHitAttr.c 的距离与伤害类型条件，另做独立伤害记录，不能直接用恶魔武器自伤替代。
7. **P2c　再接阵型和防守。** 先有吸收盾记录再做蓄震，先有合法落点预览再做换侧。投放 DriveStr 和 SpurSpd 时让两名辅助可同时出击。上毒后从下一场读取状态，避免第一击追溯获得必杀。
8. **P3　让战斗成果留到下一章。** 先接金币与购书，再加成长倍率和节约效果的组合展示。背包满时核对掉落去向，成长超过 100% 时检查额外点与上限。若新流派需要角色或章节才能发挥，先对照第 3 节补足展示机会。

### 2.2 与已有设计稿的取舍

- [MP 稿](mp-skills.md) 中每回合一次再动或免死、总回复 50% 封顶的旧提案不用于这三条连续组合。保留单击汲魂上限 5、总减费上限 3 和正费用最低 1。MP 溢出要在截断前取得，不能靠反复预览制造护盾。
- [技能获取稿](skill-progression.md) 中的三到六槽按战役里程碑开放。不得用底层 12 个存储位置直接充当开放数量。职业固定与自由槽分开，个人先学后全军开放时不能重复生效。
- **全距离反击、迎击命中、魔眼彼此独立。** 前两者解决能否反击及能否打中。远程反击本来不扣距离命中，魔眼只给主动远射。Counter 是反伤，不能提供反击资格。

## 3. 十五个流派的最小交付

成型指预期玩法已能成立。额外上限可以后置，首轮不要为了完整复刻某一套技能名而延迟整条路线。

| 流派 | 首次成型 | 最小组合 | 验收场景 |
| --- | --- | --- | --- |
| 单飞回避 | P1 | Avoid、AlertStance、Tantivy，转职后加 AvoidSword 与戒指 | 待机后孤立时能将命中压到零，友军靠近时只撤掉孤立收益 |
| 伏怒 | P0 → P1 | Vantage、Wrath，补 AllRangeCounter、GuardHit | 最大 HP 31 时 15 触发、16 不触发，远程被攻也能先手 |
| 无限祈祷 | P1 | Inori、MysticBoost、RightfulArch | 受击前 HP > 1 时留 1 并终止攻击，回到 7 后下一场可再触发 |
| 吸血永动 | P0 | HpDrain、Swift，按需加 Lifetaker | 第一击回血可救命，反击击杀不冒领主动击杀回血 |
| 反伤要塞 | P2 | Counter、CounterMagic、EndlessVitality | 防守无反击射程仍可回敬，盾吸收靠 ShieldEcho 另计，反伤不互弹 |
| 满血护盾 | P2 | Multiscale、MpOverflow、Perfectionist | 满血应受 12，减至 6 后盾挡 6，下一击仍为满血 |
| 无限再动 | P2 | Galeforce、RightfulArch、MpHunter | 两次主动击杀能连续行动，最后可选择救人或制压 |
| 连击 | P0 → P2 | Swift、HpDrain，P1 加 ManaBurn，再试 Adept、Astra | 每次有效命中可独立吸血或削蓝，子击不能自我递归 |
| 一击必杀 | P2 | Luna、InfinityEdge、必杀来源 | 同一次攻击可同时破防与暴击，允许一击解决守将 |
| 超远射程 | P1 → P2 | 两档弓射程、MagicEye，后接 PointBlank | 2 格弓最大射程到 5，再开放近射补到 1～5 |
| MP 永动 | P0 | MpSiphon、MpHunter、Swift | 双击和一击击杀均有回本路线 |
| 光环军团 | P1 → P2 | 减费光环、DriveStr、SpurSpd | 移动一格改变追击或价格，再动换位后即时更新 |
| 极限机动 | P2 | MovePass、Reposition、Shove、Canto | 接力送说客到交谈点，被推者行动状态保持 |
| 异常状态 | P2 | PoisonPoint、Merciless，追加 SealDefense | 上毒后交给第二名角色必杀，未命中不算击杀 |
| 经济成长 | P3 | GoldDigger、Bargain 或 Paragon、Blossom | 金钱可用于补书，双倍与减半经验相抵，成长收益保留 |


## 4. 开发清单与投放方式

每个名字只在本节登记一次。名称省略 SID_。括号里的十六进制数是**上游检索号**，不能直接写入 FE6。没有括号的是本地独有或拟新增项。别名行保留两端名称。入口为代表性 C 文件，完整路径与效果见 [目录](skill-catalog.md) 和 [移植指南](../../agent-guides/port-skill/SKILL.md)。

| 标记 | 投放原则 | 数量 |
| --- | --- | ---: |
| 通 | 占一个公共索引，支持跨角色。技能书可以先只授予一人，另由剧情决定是否全军开放 | 60 |
| 个 | 先放进指定角色的个人学习表。只有学员也有对应索引时可传授，显示资格后才收券 | 8 |
| 固 | 人物、职业、敌方或事件模板使用，不额外占通用学习位 | 19 |
| 退 | 不再投放，保留已存在的 SID 和旧档位置 | 6 |

**八项个人候选**为 MpVengeance、MpRefresh、MpRegen、ChillDef、ChillSpd、SorceryBlade、DoubleLion、BloodSurge。优先分给反杀、魔法续航、削弱、混合输出、满血连击与扣血爆发角色。角色名单确定后再落 PID。若需要全员传授，优先将高需求项转入预留公共位。

公共索引 60/64，留 4 位。个人上限 32 按每人独立检查，罗伊已有 12 个历史位置，不因重复或淘汰回收。若旧个人项又进公共表，读取时兼容旧位、按 SID 去重，新增学习明确写入规范位置。首批 38 项移植与 4 项新增按追加后最高本地编号 93 估算，仍在首张图标页内。Shield、射程衰减、战技、物品和通用判定函数另计，不额外伪造技能编号。


### P0

| 处理 | 投放 | 本地名与上游号 | 代表入口 | 具体工作 |
| --- | --- | --- | --- | --- |
| 保留 | 通 | `Vantage` (0x06F)、`Wrath` (0x053) | BattleOrder、AttackerSkills | 伏怒。沿用 HP ≤ 50% 与怒 +30，开放同人取得 |
| 保留 | 通 | `HpDrain`、`MpSiphon`、`MpHunter` | BattleHit、MpRecover | 枪 C 双击回收，区分逐击与击杀 |
| 保留 | 通 | `MysticBoost` (0x11B)、`EndlessVitality` (0x1E6)、`Lifetaker` (0x119) | PreBattleCalc、HealAfterAction | 分别比较固定回血、比例回血和主动击杀回血 |
| 保留 | 通 | `BlowUncanny` (0x08F)、`BlowKilling` (0x090) | AttackerSkills | 给第一次整备提供命中与必杀取舍，仅主动生效 |
| 保留 | 通 | `RangeBonusBow1` (0x09E)、`RangeBonusBow2` (0x09F) | range-getter | 保留独立 SID 相加，为远射留接口 |
| 修改 | 固 | `PowBonus` ← StrBonus (0x002) | StatusGetter | 统一实际 +5 与帮助 +2，首轮建议保留 +5 并修文案，不加入自由学习池 |
| 修改 | 固 | `Nihil` (0x023) | SkillList | 补资料，核查封印范围，仅用于已明示的特殊对手 |
| 淘汰 | 退 | `SklBonus` (0x004)、`SpdBonus` (0x005)、`LckBonus` (0x006)、`DefBonus` (0x007)、`ResBonus` (0x008)、`MovBonus` (0x009) | 原学习表 | 六个展示占位不投放，不挪动旧学习位，数值强化优先走饰品 |

### P1

| 处理 | 投放 | 本地名与上游号 | 代表入口 | 具体工作 |
| --- | --- | --- | --- | --- |
| 修改 | 通 | `AlertStance` (0x0A7) | AlertStance | 保留待机演出，补资料、回避状态与过期处理，排除再移动结束 |
| 移植 | 通 | `Avoid` (0x030)、`AvoidSword` (0x136)、`Tantivy` (0x0B8) | PreBattleCalc | 基础回避、持剑与孤立分别结算，孤立先按 FE6 提案两格，保留调参 |
| 移植 | 通 | `MagicEye` (0x041) | BattleCalcReal | 先接距离衰减，再给镜片和永久版本。只免距离扣点 |
| 移植 | 通 | `Inori` (0x112) | BattleHitAttr | 受击前 HP > 1，成功保留 1 HP，结束攻击并进入战后回复 |
| 移植 | 通 | `RightfulKing` (0x05E)、`RightfulGod` (0x05F) | SkillActRate | 共用发动率入口，+10 与 +30 可叠，限概率技能 |
| 移植 | 通 | `RightfulArch` (0x060) | SkillActRate | 保留必发作为后期极限组件，绕过掷骰但仍检查技能前提 |
| 新增 | 通 | `AllRangeCounter` | 反击资格 | 全距离反击。只放宽反击距离，保留武器与其他资格检查 |
| 新增 | 通 | `GuardHit` | 战前目标计算 | 迎击命中。以原战斗目标为准，埋伏先出的第一击也享受 |
| 保留 | 通 | `RangeBonusBMag1` (0x09C)、`RangeBonusBMag2` (0x09D) | range-getter | 理光暗也能用镜片，覆盖法师分队 |
| 保留 | 通 | `MpCostDown`、`MpCostAura`、`MpCostAuraPlus`、`MpCostAuraMax`、`MpRegenAura` | gaiden-magic、MpAura | 减费取最高光环再加个人，总减费至多 3，回复另算 |
| 保留 | 个 | `MpVengeance`、`MpRefresh`、`MpRegen` | MpRecover、StatusGetter | 反杀、主动未击杀与阶段回复，分别支持不同队伍 |
| 保留 | 固 | `ManaBurn` | BattleHit | 让敌方或特定角色展示逐击削蓝，和汲魂区分 |

### P2

| 处理 | 投放 | 本地名与上游号 | 代表入口 | 具体工作 |
| --- | --- | --- | --- | --- |
| 移植 | 通 | `PointBlank` (0x1A5) | RangeGetter | 只改弓最小射程，和最大射程叠成 1～5 格 |
| 移植 | 通 | `Galeforce` (0x0A6) | BattleHit、Tsuzuku | 主动击杀获得完整行动，取消上游同回合重复拦截，允许主动结束 |
| 移植 | 通 | `Armsthrift` (0x113) | BattleHitAttr | 逐击节省武器耐久，建议按幸运判定，不影响 MP 与盾 |
| 移植 | 通 | `Adept` (0x074)、`Astra` (0x076) | BattleOrder、AttackerSkills | 追加攻击与五次半伤，子击可吸收，禁止自我递归 |
| 移植 | 通 | `Sol` (0x07F) | BattleHitAttr | 按造成伤害回血，可与 HpDrain 相加至满血 |
| 移植 | 通 | `Luna` (0x07D)、`InfinityEdge` (0x10E) | AttackerSkills | 破防与必杀增伤分层，允许一击解决守将 |
| 移植 | 通 | `PoisonPoint` (0x115)、`Merciless` (0x03B) | BattleHitAttr、BattleCalcReal | 先上毒，下一场对毒必杀。必杀与命中分别判断 |
| 移植 | 通 | `SealDefense` (0x1B1) | SealSkills | 战后削防，复用本地持续减益与衰减 |
| 保留 | 个 | `ChillDef` (0x0D9)、`ChillSpd` (0x0D7) | ChillSkills | 阶段减防、减速，给多段与接力创造机会 |
| 移植 | 通 | `DriveStr` (0x0C3)、`SpurSpd` (0x0D1) | PreBattleCalc | 两格力量配相邻速度，阵型改变后刷新 |
| 保留 | 通 | `MovePass` ← Pass (0x0EC) | mapmovement | 沿用 HP 门槛穿越敌军，不改变合法落点 |
| 移植 | 通 | `Reposition` (0x1FD)、`Shove` (0x1FF) | Reposition、Shove | 友军翻越换侧与一格推进，复用合法落点规则 |
| 移植 | 固 | `Canto` (0x0A4) | Canto、KeepUp | 扩展现有再移动资格到战后场景，与原生再移动合并为一次 |
| 移植 | 通 | `Multiscale` (0x14E)、`Perfectionist` (0x04C) | PreBattleCalc、DefenderSkills | 满血减伤与命中回避，逐击核对满血 |
| 新增 | 通 | `MpOverflow` | 回蓝与吸收盾 | 溢出回蓝转吸收盾，复用旧 MP 稿提案，按截断前溢出量计算 |
| 移植 | 通 | `Counter` (0x066)、`CounterMagic` (0x067) | BattleHitAttr | 仅借用上游近物远魔条件，改为先受伤再独立反伤 |
| 新增 | 通 | `ShieldEcho` | 受伤与反弹 | 蓄震。反伤基数计入吸收盾挡下的伤害，不能反弹反伤 |
| 保留 | 固 | `HealingFocus` (0x0F0)、`MoveObstruct` ← Obstruct (0x0ED)、`MoveDetailedReport` ← DetailedReport (0x1A3) | HealingFocus、mapmovement | 保留自疗、近距阻挡与强阻挡，分配给职业或敌方，不设通用书 |
| 保留 | 个 | `SorceryBlade` (0x037) | PreBattleCalc | 攻击较低防御，与 MysticBoost 形成明确交互 |

### P3

| 处理 | 投放 | 本地名与上游号 | 代表入口 | 具体工作 |
| --- | --- | --- | --- | --- |
| 移植 | 通 | `Paragon` (0x0E4)、`Blossom` (0x0E3)、`Aptitude` (0x0E6) | BattleExp、GrowthGetter | 经验与成长分开结算，允许双倍经验抵消经验减半 |
| 移植 | 通 | `GoldDigger` (0x1E3)、`Bargain` (0x19B)、`Despoil` (0x1E2) | GetItem、Price | 击杀获金、购物折扣与概率夺宝，背包满时不丢奖励 |
| 移植 | 个 | `DoubleLion` (0x073)、`BloodSurge` (0x069) | BattleOrder、Hurt、PreBattleCalc、AttackerSkills | 满血勇者与主动扣血增伤，区分支付和承伤 |
| 移植 | 通 | `Hawkeye` (0x040) | BattleCalcReal | 晚于魔眼开放，作为必中终端组件 |
| 移植 | 通 | `Guidance` (0x19F) | Movement | 给地面队友机动支援，移动范围预览同步刷新 |
| 保留 | 固 | `MagBonus` (0x003) | StatusGetter | 已有魔力取值，留给固定配置，不发独立技能书 |
| 保留 | 固 | `BlowDarting` (0x089)、`BlowDeath` (0x08A)、`BlowArmored` (0x08B)、`BlowFiendish` (0x08C)、`BlowWarding` (0x08D)、`BlowDuelist` (0x08E) | AttackerSkills | 主动加成作为现成职业或敌方模板，暂不逐项占公共索引 |
| 保留 | 固 | `ChillPow` (0x0D4)、`ChillMag` (0x0D5)、`ChillSkl` (0x0D6)、`ChillLck` (0x0D8)、`ChillRes` (0x0DA) | ChillSkills | 其余五种减益留给特定章节编队，展示衰减与目标选择 |

## 5. 暂缓与淘汰的边界

六个已占用本地编号的淘汰项见 P0。另有 450 项上游编号没有进入开发清单，其中明确排除 14 项，按其他系统处理 32 项，合并或暂用其他方案 17 项，缺直接代码线索 7 项，其余 380 项暂缓。旧组合稿提到的部分替代组件也列在这里，例如 Glacies 和 Smite。若本路线图获采纳，以本轮清单为开发范围。

| 分组 | 数量 | 理由 |
| --- | ---: | --- |
| 方向排除 | 14 | 不开发召唤流、造障碍或天气控制链。地图原有机关照常保留。 |
| 战技分流 | 28 | 交给独立的武器战技表。已有 Swift 等继续用 CID，不能再占一份被动技能预算。 |
| 职业指令分流 | 4 | 舞蹈、开锁、偷窃、补给保留职业用途，本轮不再移植一份相同指令。 |
| 合并同类效果 | 6 | 首轮用基础回避、警戒、战后再移动和击杀再动建立清晰差别。暂不叠加第二档或平行再动入口。 |
| 组合替代 | 9 | 满血防守先做减伤与吸收盾，爆发先做破防加暴伤，位移先做一格推与换侧。变体经评审后再选。 |
| 效果易混淆 | 2 | PoisonStrike 只追加伤害，不能替代施毒。StaffSavant 只增加杖射程，当前远射原型用弓与攻击魔法。 |
| 缺直接代码线索 | 7 | 静态扫描未找到 Kernel C 文件直接引用，待核对宏、数据表或独立实现。 |
| 其他暂缓 | 380 | 当前 15 个最小组合已能成立。新增项需指出能打开的不同走法、已有替代为何不足，以及准备在哪张图展示 |

**回看条件。** 若角色设计需要魔防转输出，先回看 Glacies。若一格推进不能改变救援路线，先回看 Smite。若治疗者缺少独立的射程培养路线，再看 StaffSavant。若某个暂缓技能能连接两条现有流派，优先与同批仅改变数值的组件比较，再决定是否换入。强度本身不构成淘汰理由。

## 附录　未进入本轮的 450 个上游编号

按处理原因分组，其余沿用上游文本分类。每个名字可在 [技能目录](skill-catalog.md) 搜到编号、说明与引用。此处列出的“未归类”仅指上游文本分组未匹配。编号全集来自三份有效枚举，资料表中没有有效 SID 的预留条目不在 527 项内。

### 方向排除（14）

- `Summon`、`LightRune`、`Mine`、`Airlock`、`Drought`、`Drizzle`、`SnowWarning`、`SandStream`、`Chlorophyll`、`SlushRush`
- `SandRush`、`SwiftSwim`、`SolarPower`、`RainDish`

### 战技分流（28）

- `COMBAT_Galeforce`、`COMBAT_Gamble`、`COMBAT_Detonate`、`COMBAT_BloodTribute`、`COMBAT_CrimsonStrike`、`COMBAT_VitalReckoning`、`COMBAT_Grounder`、`COMBAT_BaneOfMonsters`、`COMBAT_Hexblade`、`COMBAT_FoudroyantStrike`
- `COMBAT_TempestLance`、`COMBAT_SwiftStrikes`、`COMBAT_FrozenLance`、`COMBAT_Vengeance`、`COMBAT_HelmSplitter`、`COMBAT_LightningAxe`、`COMBAT_WarMasterStrike`、`COMBAT_CurvedShot`、`COMBAT_Deadeye`、`COMBAT_Encloser`
- `COMBAT_EncloserPlus`、`COMBAT_MonsterBlast`、`COMBAT_SchismShot`、`COMBAT_BreakShot`、`COMBAT_BreakShotPlus`、`COMBAT_WaningShot`、`COMBAT_WaningShotPlus`、`COMBAT_HuntersVolley`

### 职业指令分流（4）

- `Dance`、`LockTouch`、`Steal`、`Supply`

### 合并同类效果（6）

- `Vigilance`、`AlertStancePlus`、`CantoPlus`、`Tsuzuku`、`FailGale`、`PowerStaff`

### 组合替代（9）

- `Sturdy`、`GreatShield`、`GuardBearing`、`Colossus`、`Glacies`、`Impale`、`Smite`、`Swap`、`Pivot`

### 效果易混淆（2）

- `PoisonStrike`、`StaffSavant`

### 缺直接代码线索（7）

- `SwordBreaker`、`AxeBreaker`、`LanceBreaker`、`BowBreaker`、`BMagBreaker`、`Vengeance`、`Latona`

### 暂缓 · 单位属性（65）

- `HpBonus`、`Resolve`、`DefiantStr`、`DefiantMag`、`DefiantSkl`、`DefiantSpd`、`DefiantLck`、`DefiantDef`、`DefiantRes`、`DefiantCrit`
- `DefiantAvoid`、`PushDefense`、`PushMagic`、`PushResistance`、`PushSkill`、`PushSpeed`、`PushStrength`、`PushLuck`、`PushSpectrum`、`Fury`
- `FuryPlus`、`FortressDef`、`FortressRes`、`LifeAndDeath`、`PushMovement`、`LuckySeven`、`EvenFooted`、`OddFooted`、`Poise`、`ShrewdPotential`
- `ArmorMarch`、`InitStrong`、`InitClever`、`InitDeft`、`InitQuick`、`InitSturdy`、`InitCalm`、`InitLucky`、`InitNimble`、`InitSpectrum`
- `OathDefense`、`OathLuck`、`OathMagic`、`OathMovement`、`OathResistance`、`OathSkill`、`OathSpeed`、`OathStrength`、`RouseDefense`、`RouseLuck`
- `RouseMagic`、`RouseMovement`、`RouseResistance`、`RouseSkill`、`RouseSpeed`、`RouseStrength`、`DefenseBoost`、`LuckBoost`、`MagicBoost`、`MoveBoost`
- `ResistanceBoost`、`SkillBoost`、`SpeedBoost`、`StrengthBoost`、`SpectrumBoost`

### 暂缓 · 其他（10）

- `Leader`、`Assist`、`Synergism`、`SocialButterfly`、`WeaponHeal`、`Saint`、`Deal`、`GentleFlower`、`Admiration`、`FairyTaleFolk`

### 暂缓 · 特效（7）

- `Resourceful`、`Slayer`、`Skybreaker`、`Nullify`、`WingedShield`、`BeastShield`、`SolidRock`

### 暂缓 · 战斗属性（140）

- `CritSword`、`CritAxe`、`CritLance`、`CritBow`、`FaireSword`、`FaireLance`、`FaireAxe`、`FaireBow`、`FaireBMag`、`FaireAnima`
- `FaireLight`、`FaireDark`、`RuinedBlade`、`HeavyBlade`、`FlashingBlade`、`HeavyBladePlus`、`FlashingBladePlus`、`LunaAttack`、`Fortune`、`Frenzy`
- `WonderGuard`、`CriticalPierce`、`HeavyStrikes`、`CatchingUp`、`ArcaneBlade`、`DragonSkin`、`WaterBoost`、`EarthBoost`、`WindBoost`、`FireBoost`
- `StoneBody`、`CriticalForce`、`Pursuit`、`Patience`、`StrongRiposte`、`WindDisciple`、`Pragmatic`、`Chivalry`、`Charge`、`ChargePlus`
- `FieryBlood`、`OutdoorFighter`、`KnightAspirant`、`Outrider`、`EvenRhythm`、`OddRhythm`、`NoGuard`、`Puissance`、`Prescience`、`SilentPride`
- `Hero`、`Guts`、`StrongCon`、`SuperLuck`、`Spurn`、`BonusDoubler`、`Skyguard`、`Horseguard`、`Armorboost`、`Lethality`
- `Crit`、`WatchfulEye`、`LightWeight`、`Analytic`、`CounterRoar`、`Gambit`、`MagicGambit`、`BeastAssault`、`LightAndDark`、`Bushido`
- `DragonWall`、`DragonWarth`、`BlueLionRule`、`FaerghusAncestry`、`CrusaderWard`、`Perch`、`Vanity`、`ShortShield`、`Opportunist`、`TowerShield`
- `StunningSmile`、`Trample`、`Loyalty`、`HolyAura`、`BlueFlame`、`DancingBlade`、`QuickBurn`、`SlowBurn`、`NaturalCover`、`Dazzle`
- `Moonlight`、`BlackMagic`、`LastWord`、`MageSlayer`、`TowerShieldPlus`、`Enrage`、`Petrify`、`AirRaidAttack`、`AirRaidAvoid`、`AirRaidCrit`
- `AirRaidDefense`、`AirRaidHit`、`AirRaidResistance`、`AirRaidSpeed`、`Pickup`、`Expertise`、`LadyBlade`、`SteadyBrawler`、`Barricade`、`BarricadePlus`
- `LunarBrace`、`Pursuer`、`EffectSpore`、`DominantArm`、`FranticSwing`、`MeleeManiac`、`CriticalOverload`、`WyvernFlight`、`Scendscale`、`LawsOfSacae`
- `BestDefense`、`DoOrDie`、`OverKill`、`Momentum`、`LionFlame`、`ImmovableObject`、`UnstoppableForce`、`BloodReaver`、`Witch`、`KeenFighter`
- `QuickDraw`、`ChaosStyle`、`ElbowRoom`、`BattleVeteran`、`Technician`、`KillingMachine`、`Dishonorbreaker`、`Stubborn`、`Glorifier`、`RuinedBladePlus`

### 暂缓 · 战中发动（23）

- `Corrosion`、`Aegis`、`Pavise`、`Bane`、`Mercy`、`Aether`、`Corona`、`Flare`、`DragonFang`、`Foresight`
- `Ignis`、`Deadeye`、`AxeFaith`、`SureShot`、`Discipline`、`Eclipse`、`ShieldPulse`、`FatalTen`、`LimitBreak`、`DivinePulse`
- `DevilsPact`、`DevilsWhim`、`DevilsLuck`

### 暂缓 · 战斗顺序（16）

- `Desperation`、`QuickRiposte`、`WaryFighter`、`GaleWings`、`VengefulFighter`、`RecklessFighter`、`BoldFighter`、`BidingBlow`、`AdvantageChaser`、`PridefulWarrior`
- `PassionsFlow`、`CloseCombat`、`QuickLearner`、`YngviAscendant`、`DragonWrath`、`BrashAssault`

### 暂缓 · 迎击（11）

- `StanceBracing`、`StanceDarting`、`StanceFierce`、`StanceKestrel`、`StanceMirror`、`StanceReady`、`StanceSteady`、`StanceSturdy`、`StanceSwift`、`StanceWarding`
- `StanceSpectrum`

### 暂缓 · 射程（2）

- `RunningStart`、`HighGround`

### 暂缓 · 范围效果（35）

- `InnerFlame1`、`InnerFlame2`、`InnerFlame3`、`Anathema`、`Bond`、`Charm`、`Intimidate`、`Focus`、`Hex`、`Infiltrator`
- `Inspiration`、`DivinelyInspiring`、`VoiceOfPeace`、`Peacebringer`、`BloodTide`、`WhitePool`、`NightTide`、`DriveMag`、`DriveDef`、`DriveRes`
- `DriveSpd`、`Charisma`、`Gentilhomme`、`Demoiselle`、`LilysPoise`、`Daunt`、`SpurStr`、`SpurMag`、`SpurDef`、`SpurRes`
- `Solidarity`、`MaleficAura`、`Plus`、`Minus`、`KeepUp`

### 暂缓 · 行动后（10）

- `SavageBlow`、`BreathOfLife`、`PosReturn`、`Lunge`、`SoulSap`、`Synchronize`、`GrislyWound`、`Shakedown`、`Clearance`、`Thunderstorm`

### 暂缓 · 阶段开始（10）

- `Renewal`、`Imbue`、`Forager`、`Relief`、`Camaraderie`、`YuneWhispers`、`Amaterasu`、`IndoorMarch`、`NatureRush`、`Boon`

### 暂缓 · 减益（18）

- `PowHone`、`MagHone`、`SklHone`、`SpdHone`、`LckHone`、`DefHone`、`ResHone`、`MovHone`、`HoneCavalry`、`HoneFlier`
- `HoneArmor`、`FortifyArmor`、`SealLuck`、`SealMagic`、`SealResistance`、`SealSkill`、`SealSpeed`、`SealStrength`

### 暂缓 · 成长（1）

- `VoidCurse`

### 暂缓 · 传说（3）

- `LEGEND_InoriAtk`、`LEGEND_InoriAvo`、`LEGEND_InoriDef`

### 暂缓 · 移动（6）

- `Aerobatics`、`FlierGuidance`、`SeaWays`、`SoaringGuidance`、`FlierFormation`、`SoaringWings`

### 暂缓 · AI（4）

- `Teleportation`、`Shade`、`ShadePlus`、`Provoke`

### 暂缓 · 指令（13）

- `Swarp`、`RallyDefense`、`RallyLuck`、`RallyMagic`、`RallyMovement`、`RallyResistance`、`RallySkill`、`RallySpeed`、`RallyStrength`、`RallySpectrum`
- `GoddessDance`、`Stride`、`Blacksmith`

### 暂缓 · 未归类（2）

- `AversaNight`、`DivineReprieve`

### 暂缓 · 武器相克（3）

- `Nonconforming`、`TriangleAdept`、`TriangleAdeptPlus`

### 暂缓 · 回合结束（1）

- `FreeSpirit`

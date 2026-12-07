# 战技的代价：MP 主消耗 + 武器耐久辅消耗

> 状态：已实现（2026-12，`make all` 通过，0 warning、无 `__aeabi` 除法；
> 未做模拟器验证）。
>
> 依赖与背景：
> - MP 池的存储、上限、每回合回复、每章回满见 `docs/gaiden-magic-mp.md`；
> - 减费阀门（`SID_MpCostDown` + 3/2/1 格阶梯光环，总量上限 3、最低 1）
>   见 `docs/game-design/mp-skills.md` §1.2 / §2.3；
> - 战技现有的实现（数据行、目标选择、名块）见 `docs/combat-art-port.md`。

## 0. 结论

- 战技（combat art）的**主要代价改成 MP**，在**攻击发动的那一刻一次性扣除**
  （一场战斗扣一次，不按 hit 计）。
- **武器耐久消耗的机制保留**（`CombatArtInfo::cost` 与 `BattleHit.c` 的循环
  都不动），但数据上全部回到 1，即「用战技和普攻一样磨损一刀」，
  只作为**辅助代价**存在，留给设计上明确想表达「沉重」的战技当可选项。
- MP 定价走**唯一入口** `GetCombatArtMpCost()`，并复用 gaiden 那套减费阀门，
  所以 `MpCostDown` / 魔力共鸣光环对物理职业的战技同样生效。
- **不新增任何跨回合状态**：付费发生在 `BattleUnit` 的战斗副本上，写回走已有的
  `battle_to_unit_hook()` → `unit->mp`。存档格式不变。
- 效果：战技从「武器耐久的奢侈品」变成「每张图的节奏资源」，而耐久从
  「能不能放」退化成「放完还剩多少刀」。

## 1. 为什么换

现在的代价是「每击 N 点耐久」（`cost` 2..5）。三条问题：

1. **量纲不对**：耐久是跨地图的长期资源（等于金币），拿它当战术动作的价签，
   玩家的最优解永远是「攒着不用」。MP 是每张图回收的节奏资源，花掉不心疼。
2. **不可读**：铁剑 45  durability 用 4 点一次，11 次就断；玩家在菜单里看不到
   「本图还能放几次战技」，只能心算。MP 有上限、有每回合回复、有状态栏，
   同样的问题只用一个数字就回答了。
3. **和「不坏武器」打架**：`GetCombatArtWeaponCost()` 对
   `ITEM_ATTR_UNBREAKABLE` 直接返回 0，等于**不坏武器放战技免费**。
   耐久当主代价时这是设计漏洞；MP 当主代价后，不坏武器只是「不用额外付耐久」，
   战技仍然被 MP 卡住，漏洞自然消失。

反过来，耐久也不是没用：它是「这把武器还能陪你多久」的物理账，
战技作为「更用力的挥砍」多费一点是合理的。所以保留，但退到次要位置。

## 2. 代价模型

### 2.1 两条代价、两个量纲

| 代价 | 量纲 | 计费单位 | 作用 |
|---|---|---|---|
| MP | 每张图的节奏 | **每次攻击一次** | 主代价：决定「本图能放几次战技」 |
| 武器耐久 | 跨图的长期资源 | **每个命中一次** | 辅代价：默认等于普攻；个别战技可加重 |

这个不对称是**故意的**，也是本设计最重要的一条：

> MP 是「发动一次战技」的仪式成本，与打了几下无关；
> 耐久是「挥了一次武器」的物理成本，与打了几下成正比。

后果：强制双击 / 勇者系 / 追击**不会**让 MP 翻倍，但会让耐久翻倍。
于是「多段攻击的战技」在 MP 口径下天然便宜（每 hit 单价减半），
这正好补偿它们单段威力低——定价时不用再为「双击」单独加很多 MP。

### 2.2 三条不变量

1. **一次性**：一次 `BattleGenerateReal()` 最多扣一次 MP，与
   `BATTLE_HIT_MAX`、双击、勇者、追击都无关。
2. **不退款**：miss 也照付（和 gaiden 的「命中判定之前付费」一致）。
   打空只是没打中，仪式已经完成。要改的话落点在 §10 的备选方案。
3. **预览不付**：`BattleGenerateSimulation()` 只算数不扣费。
   付费点只在 real 路径（§5），所以 BKSEL 预览看多少次都不会掉 MP。

## 3. 数据模型

`include/hacks/combat-art.h`：

```c
struct CombatArtInfo {
	const u8 *icon;
	const u8 *eff_list;
	const struct CombatArtEffect *effect;

	u16 name, desc;

	i8 range_bonus;
	i8 atk, def, hit, avo, crit, dodge;
	i8 param_a, param_b;

	/* 每击消耗的武器耐久；1 = 与普攻相同，0 = 不磨损。 */
	u8 cost;

	/* 每次攻击一次性消耗的 MP；0 = 免费。 */
	u8 mp_cost;

	u8 wtype;
	u8 double_attack;
	u8 magic_attack;

	u8 debuff_type;
	i8 debuff_val;
	u8 aoe_debuff;
};
```

- 结构体 32 → 36 字节（末尾补 3 字节对齐），只是 `GAMEINFO_DATA` 的一行，
  没有 packed / 存档耦合，不需要迁移。
- 「耐久 0 = 免费」的旧语义**不动**。改的是数据：除设计上想加重的战技外，
  全部填 1。
- `cost` 的语义不变，`GetCombatArtWeaponCost()` 也不用改（它已经处理了
  `cost <= 1` 和 `ITEM_ATTR_UNBREAKABLE` 两个分支）。

## 4. 定价：唯一入口 + 减费阀门

和 gaiden 一致，**价格只有一处算**：

```c
/* src/Core/CombatArt/combat-art.c */

/*
 * MP a unit would pay for this art right now.  Reductions come from the same
 * ladder gaiden magic uses (own MpCostDown plus the best aura in range), so a
 * physical unit standing next to a Mage's aura pays less for its arts too.
 * A priced art never drops below MP_COST_MIN.
 */
int GetCombatArtMpCost(struct Unit *unit, u8 cid)
{
	const struct CombatArtInfo *info;
	int cost;

	if (!COMBART_VALID(cid))
		return 0;

	info = GetCombatArtInfo(cid);
	cost = info->mp_cost;

	if (cost <= MP_COST_MIN)
		return cost;

	cost -= GetUnitMpCostReduction(unit);

	if (cost < MP_COST_MIN)
		cost = MP_COST_MIN;

	return cost;
}

bool CanUnitPayCombatArt(struct Unit *unit, u8 cid)
{
	return unit->mp >= GetCombatArtMpCost(unit, cid);
}

/* The only place MP may be spent for an art. */
bool TryPayCombatArtMpCost(struct Unit *unit, u8 cid)
{
	int cost = GetCombatArtMpCost(unit, cid);

	if (unit->mp < cost)
		return false;

	unit->mp -= cost;

	return true;
}
```

配套的**唯一重构**：把 `gaiden-magic.c` 里的 `static int get_mp_cost_reduction()`
提升为 `int GetUnitMpCostReduction(struct Unit *unit)`（`include/hacks/gaiden-magic.h`
声明），`GetGaidenWeaponMpCost()` 改为调用它。同时把
`MP_COST_MIN` / `MP_COST_REDUCTION_MAX` 从 `.c` 里的 `#define` 挪到头文件，
让两个定价函数夹同样的上下界。

这样 `mp-skills.md` §1.2 的阀门 4（「减费后最低 1」）对两个消费者都成立，
不需要各写一份。

## 5. 支付时机与链路

### 5.1 为什么在战斗副本上付

| 候选落点 | 问题 |
|---|---|
| 目标选择按 A（commit）时扣地图单位 | 地图单位立刻变少，banim 的仪表起始值就是「已付费」，掉条动画没了；arena / 脚本战斗各要补一份 |
| 每击（`BattleGenerateHit`） | 违反 §2.2 不变量 1；`CheckCanContinueAttack()` 会变成「MP 不够就少打一段」，和「一次性」矛盾 |
| **真实战斗入口（推荐）** | 只有一处；副本写回已有 `unit->mp` 通路；预览天然不付 |

### 5.2 落点

`src/Core/BattleSys/BattleGenerate.c`，紧接现有 `battle_take_actor_art()`：

```c
gBattleUnitA.combat_art = battle_take_actor_art(instigator);

/*
 * The technique is paid once, before the first hit, on the battle copy that
 * battle_to_unit_hook() writes back.  MP cannot drop while target selection is
 * open, so the only way to get here without enough MP is a scripted battle:
 * drop the art instead of handing out a free technique, so the exchange runs
 * as a plain attack with plain numbers.
 */
if (COMBART_VALID(gBattleUnitA.combat_art) &&
    !TryPayCombatArtMpCost(&gBattleUnitA.unit, gBattleUnitA.combat_art))
	gBattleUnitA.combat_art = CID_NONE;
```

注意顺序：这段必须在 `SetBattleUnitWeapon()` **之前**（art 影响射程与魔法判定），
也必须在 `ComputeBattleUnitStats()` 之前（art 的数值修正），现有的
`combat_art` 赋值已经满足，付费只是往同一个位置加。

`InitBattleUnit()` 里的 `bu->previous_mp = bu->unit.mp` 在付费**之前**取，
所以 `previous_mp` 是付费前的值——这正是 banim 掉条需要的（§7.3）。

### 5.3 写回

不需要改：`battle_to_unit_hook()` 里已有 `unit->mp = bu->unit.mp;`。
单位战死时整场战斗的写回逻辑本来就不关心 MP。

## 6. 可用性检查点

MP 只在**地图侧**变化（每回合回复、药、杖），目标选择打开期间不会掉，
所以「选的时候付得起，打的时候就付得起」这个不变量成立。检查点有五处：

| 位置 | 检查 | 为什么 |
|---|---|---|
| `UnitActionMenu_CombatArt_Available()` | 至少一个**付得起**的 art 有目标 | 没 MP 就不显示「戦技」命令 |
| `CombatArt_HasFarTarget()` | 同上 | 否则「戦技」会为了一个付不起的远程目标冒出来 |
| `CombatArtWeaponMenu_Entry_Available()` | 该武器至少授予一个付得起的 art | 武器行不能是死胡同 |
| `CombatArtWeaponMenu_Entry_Select()` | 自动选的 art 必须付得起 | 进目标选择时不能停在一个付不起的档位 |
| `CombatArt_SwitchArtForTarget()` | SELECT 环跳过付不起的档位 | 和现有的「够不到就跳过」同一个位置 |

后两处最关键：**切换环的过滤条件从「够得到」变成「够得到且付得起」**。
`CID_NONE`（无战技）那一档永远不需要 MP。所以 MP 花光时：

- 当前停在某个 art 上：SELECT 只会把你送回「无战技」；
- 本来就停在「无战技」：环里没有别的可切档位，
  `CombatArt_SwitchArtForTarget()` 返回 `CID_NONE` 且 `*plain_out == FALSE`，
  调用方按现有约定「当作没按」，按键继续留给原版目标移动。

两条路都不需要新分支。

### 6.1 不做「灰显列表」

现在的流程里已经没有独立的 art 列表（第一层是武器菜单，art 在目标选择里切），
所以不存在「灰显一行」的位置。**不做**「在 roster 里过滤 MP」的原因是缓存：

`GetCombatArtList()` 的签名只覆盖 `pinfo/jinfo/level/id/items/wexp`，
不含 `mp`，也不含邻居位置（光环减费会随邻军移动而变）。
把 MP 塞进签名会引入一个「光环挪过来但列表没重建」的窗口；
把 MP 判断放在每帧都会重算的 UI 检查点则完全没有这个问题。

代价是一个已知的小不一致：**行动菜单的蓝色攻击范围**（`GetUnitCombatArtReach()`
取所有 art 的并集）会把付不起的 art 也算进去。这是**偏乐观**的展示，
玩家按进去以后环里不会停在那档，可以接受；要修的话就是让
`GetUnitCombatArtReach()` 也过一遍 `CanUnitPayCombatArt()`（一行）。

## 7. 数值

### 7.1 规则

`mp_cost = 2 + 旧 durability cost`，再按效果强度微调：

- 旧 `cost` 本来就是「这个战技值几刀」的力量预算，+2 是「发动战技」本身的底价；
- **强制双击 +2**（SwiftStrikes：**不**翻倍——MP 按攻击算，双击的每 hit 单价仍然更低）；
- **高暴击 +1**（Assassinate，+25 Crit）；
- **加已损失 HP +1**（Vengeance）；
- **射程 +2 +1**（LongShot）；
- 特效、debuff、魔法化不加（旧 cost 已含）；
- BloodTribute 已经付 20% 当前 HP，不再加价。

结果区间 **3..7**，锚点是「一发中级法术的每击费用（3 MP）到两发（6 MP）」：
放一次战技约等于放一到两次 gaiden 法术，量级可比。

### 7.2 表

| cid | 名称 | 旧 `cost` | 新 `cost` | 新 `mp_cost` | 备注 |
|---|---|---:|---:|---:|---|
| WrathStrike | Wrath | 3 | 1 | **5** | |
| Grounder | Grounder | 4 | 1 | **6** | 特效飞行 |
| Soulblade | Soulblade | 2 | 1 | **4** | 魔法化 |
| Assassinate | Assassin | 4 | 1 | **7** | +25 Crit |
| TempestLance | Tempest | 5 | 1 | **7** | +8 Mt |
| Knightkneeler | Kneeler | 4 | 1 | **6** | 特效骑马 |
| SwiftStrikes | Swift | 2 | 1 | **6** | 强制双击，+2 |
| ShatterSlash | Shatter | 3 | 1 | **5** | DEF −3 |
| Vengeance | Vengeance | 4 | 1 | **7** | +1 已损失 HP |
| HelmSplitter | HelmSplit | 5 | 1 | **7** | 特效重甲 |
| FocusedStrike | Focus | 3 | 1 | **5** | +30 Hit |
| LightningAxe | Bolt Axe | 3 | 1 | **5** | 魔法化 |
| CurvedShot | Curved | 3 | 1 | **5** | +1 射程 |
| Encloser | Encloser | 5 | 1 | **7** | SPD −3 |
| Gamble | Gamble | 1 | 1 | **3** | 底价 |
| LongShot | Long Shot | 4 | 1 | **7** | 射程 +2 |
| BloodTribute | Blood | 1 | 1 | **3** | 已付 20% HP |

### 7.3 「本图能放几次」

物理职业的池按 §13 已定案（b）整体上调，两张表一起改：

| 单位 | 池 / 每回合 | 5 MP 的战技 | 7 MP 的战技 |
|---|---|---|---|
| Roy | 24 / +3 | 4 次 | 3 次 |
| Mercenary / Myrmidon / Cavalier / Nomad | 18 / +2 | 3 次 | 2 次 |
| Fighter / Archer / Wyvern / Thief | 16 / +2 | 3 次 | 2 次 |
| Armor / Soldier | 14 / +2 | 2 次 | 2 次 |
| Mage / Shaman | 24 / +3 | 4 次 | 3 次 |

再叠每回合回复：15 回合的图，Fighter 总预算 16 + 15 × 2 = 46 MP ≈ 9 次
5 MP 战技，Mercenary 18 + 30 = 48 ≈ 9 次。**这张图里战技是常规动作，
不再是奢侈品**，同时 7 MP 的招牌战技仍然要省着放（3 次以内）。

上调幅度是物理职业 +4~6、回复 +1；施法职业（池 24~30、每回合 3）不动，
因为它们的池已经按「每击 2~3 MP 的法术」定过，再抬只会让施法变便宜。

## 8. 表现层

### 8.1 名块显示价格（做）

目标选择里常驻的 art 名块（`src/Core/CombatArt/combat-art-box.c`）右侧补一位
**实际价格**（已经算过减费的数字），蓝色，和 gaiden 的 B.Mag 列表同一个色号：

```
┌────────────┐
│  Wrath   5 │
└────────────┘
```

- 宽度从 `w = (len + 7) / 8 + 2` 改成「名字 + 1 格间隔 + 价格位数」再夹到
  6..24；价格是 1~2 位数，`COMBATART_BOX_TEXT_W` 的固定 chr 槽够用；
- 价格不走 `Text_DrawNumber`（它按右到左扣 x，和这块的居中算法打架），
  而是用 `k_udiv10` / `k_umod10` 拼成字符串再 `Text_DrawString` 右对齐到内边距；
  名字用白色、价格用蓝色（gaiden B.Mag 列表同一个色号），两次绘制落在同一个
  `struct Text` 里——`Text` 的每个字形都用绘制当时的颜色；
- `CombatArtBox_Show(u8 cid)` **签名不变**，内部用 `gActiveUnit` 算价——
  该名块只在攻击目标选择里出现，那里 `gActiveUnit` 就是攻击者
  （`AttackMapSelect_SwitchIn()` 的现有约定）。这样 `CombatArtBox_Redraw()`
  不用改；
- 付不起的 art 不会出现在名块上（§6 的环已经跳过），所以不需要灰显分支。

### 8.2 文本（必改）

`texts/skills/CombatArt.txt` 里 `MSG_COMBATART_UM_DESC`：

```
Spend MP to use[LF]
a combat art.[X]
```

（原文是 `Spend extra weapon uses to use a combat art.`）

各 art 的 `_DESC` **不加**价格：那是静态串，加进去会和减费后的实际价格打架。
价格只由名块回答（§8.1）。

### 8.3 banim 掉条（可选，推荐做）

付费发生在 `InitBattleUnit()` 之后，`previous_mp` 是付费前的值，
所以只要在 `BattleGenerate()` 之后给「己方第一条 hit」挂上
`gBattleHits[i].mp_cost = cost`，banim 的 MP 仪表就会掉一次、
并浮出一次数字——**完全复用 gaiden 现成的那套**
（`ParseBattleHitToBanimCmd()` / `NewEfxMpCost()` / `EfxMpCostTarget()`）。

```c
/*
 * The bar starts from previous_mp (pre-payment) and this stage walks it down,
 * so the cost has to ride the side that pays: pick the first hit this side
 * threw, not simply hit 0 (a vantage puts the defender first).
 */
static void battle_attach_art_mp_cost(int cost)
{
	struct BattleHit *hit;

	for (hit = gBattleHits; !(hit->info & BATTLE_HIT_INFO_END); hit++) {
		if (!(hit->info & BATTLE_HIT_INFO_ACTORB)) {
			hit->mp_cost = cost;
			return;
		}
	}
}
```

`EfxGaugeStep_Get()` 里 MP 的 cost 段**不受 `BATTLE_HIT_ATTR_MISS` 限制**
（gaiden 就是这么写的），正好和 §2.2 的「不退款」对上，不需要额外分支。

不做也能玩（MP 在战后写回时静默下降），做了才有「付费」的反馈。

## 9. 与既存系统的关系

| 系统 | 关系 |
|---|---|
| Gaiden 魔法 | **共用同一个 MP 池**。会放法术的法师放战技也要省着来，这是有意的：MP 是这张图的公共预算。两者不互相触发（gaiden 按 hit 扣、战技按攻击扣一次） |
| 减费（`MpCostDown` / 光环） | 对两者**同时**生效（§4 唯一入口） |
| 每回合回复 / 每章回满 | 不用改，`RecoverUnitMp()` 回的是同一个池 |
| ManaBurn / MpSiphon | 不用改：都是写 `bu->unit.mp`，战后写回 |
| 武器耐久 | 机制保留；数据全部回到 1（§7.2）。`GetCombatArtWeaponCost()` 一行不用动 |
| 不坏武器 | 从「战技免费」变成「不额外付耐久」，MP 仍然照付 |
| 存档 | 不变。MP 已经在 SUS 记录里，`gAction.combat_art` 已经是 1 字节 |
| AI / 敌方 | 不变。敌人不用战技（`combat_art` 只有 A 侧会赋值），所以不存在「敌人付 MP」的通路 |
| 预览（BKSEL） | 不付（只走 simulation）。面板本身仍不显示 art 名与价格（第三期） |

## 10. 边界与失败路径

| 场景 | 行为 |
|---|---|
| 目标选择期间 MP 不变 | 保证「选的时候付得起 = 打的时候付得起」 |
| 脚本战斗强制带 art 但 MP 不够 | 丢掉 art，按普攻打（§5.2）。不要「欠费」也不要「免费」 |
| miss | 照付（§2.2 不变量 2） |
| 强制双击 / 勇者 / 追击 | 只付一次（不变量 1） |
| 攻击方战死 | 写回本来就不关心 MP |
| banim 中途中断存档 | 存档里是**付费前**的 MP（写回在战斗结束），读档等于退款。gaiden 的每击扣费也有同样的窗口，属于已知行为 |
| 竞技场 / 训练 | `gAction.combat_art` 在战斗外是 `CID_NONE`，不会误付 |

**备选（不推荐，但记一下）**：如果实机手感觉得「打空也扣钱」太亏，
改成「整场全 miss 才退款」——落点在 `PostActionCombatArtDebuff()` 同一个
post-action 钩子列表里，判 `gBattleUnitA.result.hit`，退 `GetCombatArtMpCost()`
给 `GetUnit(gAction.instigator)`。代价是多一份跨阶段的定价状态。

## 11. 改动清单

| 文件 | 改动 |
|---|---|
| `include/hacks/combat-art.h` | `CombatArtInfo::mp_cost`；`GetCombatArtMpCost()` / `CanUnitPayCombatArt()` / `TryPayCombatArtMpCost()` 声明 |
| `include/hacks/gaiden-magic.h` | `GetUnitMpCostReduction()` 声明；`MP_COST_MIN` / `MP_COST_REDUCTION_MAX` 从 `.c` 挪过来 |
| `src/Core/GaidenMagic/gaiden-magic.c` | `get_mp_cost_reduction()` → `GetUnitMpCostReduction()`（去 static、加声明）；`GetGaidenWeaponMpCost()` 改调它 |
| `src/Core/CombatArt/combat-art.c` | 三个定价/扣费函数；`CombatArt_SwitchArtForTarget()` 的环加付费过滤 |
| `src/Core/CombatArt/combat-art-menu.c` | 四处可用性检查（§6 表的前四行） |
| `src/Core/CombatArt/combat-art-box.c` | 名块右侧画价格（§8.1） |
| `src/Core/BattleSys/BattleGenerate.c` | 真实战斗入口一次性付费 + 付不起则丢 art；可选挂 `gBattleHits[].mp_cost` |
| `gameinfo/combatart/combat-art-info.c` | `mp_cost` 全表；`cost` 全部改 1（§7.2） |
| `gameinfo/lvup/class-max-mp.c` | 物理职业 MP 上限 +4~6（§7.3 / §13） |
| `gameinfo/lvup/class-mp-recovery.c` | 物理职业每回合回复 +1 |
| `texts/skills/CombatArt.txt` | `MSG_COMBATART_UM_DESC` 改写（§8.2） |
| `src/Test/cases/combatart/combatart_cases.c` | 现有 case 28/29 的期望值 3 → 1；新增 MP 定价与边界断言 |
| `src/Test/fixtures/test-chapter.c` | Battle Test 的耐久期望 `43` → `45`（CurvedShot 的 cost 3 → 1）；借用的 Alen 顶高 MP 并还原（§12.1）；补 MP 断言 |
| `docs/combat-art-port.md` | 新增「代价」小节，指向本文 |
| `docs/game-design/mp-skills.md` | §0 的消费者表加上「战技」一行；§1.1 的「消耗」旋钮补一个落点 |

## 12. 测试计划

按仓库约定先写同步自检（`Test → Combat Art → Self Test`），需要真实战斗的
再挂 `CHAPTER_TEST` 的 turn-1 事件：

| 类型 | 断言 |
|---|---|
| 定价 | `GetCombatArtMpCost()` 对 §7.2 的表逐行相等；`CID_NONE` / 无效 cid 返回 0 |
| 边界 | MP == cost 时 `CanUnitPayCombatArt()` 为真（刚好够可以放，和 gaiden 的 `mp < cost` 一致）；cost − 1 时为假 |
| 减费 | 装 `SID_MpCostDown` 后价格 = base − 1，且不低于 1 |
| 一次性 | 真实战斗打一次：MP 恰好减 `cost`；强制双击/勇者打两段，MP 仍只减一次 |
| 付不起 | 把 MP 设成 0 进真实战斗：`gBattleUnitA.combat_art == CID_NONE`，且 `battle_attack` 不含 art 修正 |
| 环 | `CombatArt_SwitchArtForTarget()` 在 MP 不足时跳过该档，返回 `CID_NONE` + `plain` |
| 耐久 | 现有 case 28/29 期望值改 1；`ITEM_ATTR_UNBREAKABLE` 仍为 0 |

构建自查照旧：`make all`、`arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 无输出。
**模拟器测试按仓库约定需要用户同意后再跑。**

### 12.1 夹具必须先补 MP

现有夹具的 MP 是「顺手设的」，战技一改成付 MP 就会踩到：

1. `combatart_test_unit()`（`combatart_cases.c`）用 `ClearUnit()` 建单位，
   `mp` 是 0。价格/可付性断言之前必须先 `unit->mp = GetUnitMaxStatusMp(unit);`
   （或写字面量），否则新加的断言全落在空池上。
2. `TestCombatArtBattle()`（`test-chapter.c`）借用 Alen 改成弓手，
   而 `TestLevelCap_SetupBattle()` 把 `alen->mp` 设成 4；
   CurvedShot 定价 5 —— **四场战斗会全部退化成普攻**，`flags` 一条都不亮。
   夹具要在借用期间顶高 MP，并像 `jinfo` / `items` 一样在结尾还原：

```c
	u8 saved_mp = archer->mp;

	archer->mp = 30;
	/* ... four battles ... */
	archer->mp = saved_mp;
```

   这条也顺带说明了一个运行期约束：**MP 是新的门槛，给测试单位配数值时不能留 0**。

## 13. 已定 / 待决

**已定（2026-12）**

1. **物理职业的 MP 上限整体上调**：池 +4~6、每回合回复 +1
   （`class-max-mp.c` / `class-mp-recovery.c`）。基础职业 12~20、转职 22~30，
   施法职业不动。理由见 §7.3。
2. **miss 不退款**：付费发生在命中判定之前，打空也照付，和 gaiden 的每击付费
   同一条规则（§2.2 不变量 2）。§10 的备选方案只在实机手感出问题时才考虑。
3. **减费阀门对两者统一**：`MpCostDown` / 魔力共鸣光环对物理职业的战技同样生效，
   走 §4 的同一个入口。

**待决**

1. **名块之外的价格展示**：现在只有目标选择里的名块回答「这一次要多少 MP」，
   进目标选择之前看不到。如果实机觉得不够，第二版可以在「戦技」武器菜单的
   R 帮助里带一句「本行 art 的 MP 区间」。

**风险**

1. **双重定价**：MP 与耐久同时存在，如果设计上两边都调高，战技会变成
   「既贵又磨刀」的不可用项。约束：耐久只有 1（或明确标注的 2），
   剩下的预算全部放在 MP 一个数字上。
2. **共享池的隐性惩罚**：法师放完法术就没 MP 放战技，反之亦然。
   这是设计意图（一张图一份预算），但需要在平衡时把它当成「两个输出方式
   抢同一个池」来算，不能各自独立调。
3. **物理职业的池现在和施法职业接近**（16~24 vs 24~30）。如果以后给物理职业
   发 gaiden 书，它们的续航会明显好于施法职业，届时再单独收。

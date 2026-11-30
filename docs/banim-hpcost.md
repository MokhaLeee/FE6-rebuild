# Banim HP cost：C07Handler_HpCost 移植方案

> 状态：设计 / 实施文档。按用户要求，先只写文档；曾临时写过的代码改动已全部回退，
> 仓库代码保持干净，本文只记录方案，尚未实施。
>
> 参考实现：`~/fe8u-cskillsys-kernel`
> - `Kernel/Wizardry/Common/BanimHack/Source/C07.c`（`C07Handler_HpCost`）
> - `Kernel/Wizardry/Core/BattleSys/HpCost/Source/EfxHpCost.c`
> - `Kernel/Wizardry/Core/BattleSys/HpCost/Source/HpCost.c`
> - `Kernel/Wizardry/Core/BattleSys/RoundAnim/Source/BanimRound.c`
> - `Kernel/Wizardry/Misc/GaidenMagic/Source/HpCost.c`
> - `Kernel/Wizardry/Core/BattleSys/HpCost/Source/MapAnimHpCost.c`（本次不做）
>
> 相关文档：`src/Common/banim/C07/README.md`、
> `src/Core/GaidenMagic/README.md`、`docs/battle-damage-calc.md`。

---

## 0. 结论摘要

1. **HP cost 不是单独一段动画**，而是四个环节串起来的一条链路：
   - 战斗计算时先扣 HP，并按战斗轮次把扣血量记进 `BattleHitExpa::hp_cost`；
   - banim 轮数据（`ParseBattleHitToBanimCmd()`）为该轮攻击者额外写一个「扣 cost 后」的 HP 节点；
   - C07 handler 在每轮攻击动画开头读到 `hp_cost > 0`，播放 `EfxHpCost`；
   - `EfxHpCost` 把血条从当前值降到 cost 后的值，结束时 `gEfxHpLutOff++`，后续伤害血条从扣后的值继续。

2. **触发源是 gaiden magic**。FE6-rebuild 已经有 `GetGaidenWeaponHpCost()`、
   `gGaidenWeaponCostList[]`、`SetBattleUnitWeapon()` 里的 `ITEMSLOT_GAIDEN_*`
   支持，但战斗流程还没真正扣 HP、也没有表现。补齐这条链路后，gaiden 书攻击
   就能在攻击动画开头看到血条下降。

3. **FE6 没有浮动伤害数字**。cskillsys 的 `EfxHpCost` 会调用
   `NewEfxAnimNumber()` 显示 `-N`；FE6 原版没有这套数字资源，
   本次只移植血条下降 + `SONG_75`，不移植飘字。
   因此 C07 的等待条件只等 `EfxHpCostExists()`，不等 `EfxAnimNumberExists()`。

4. **每轮只记一个 `hp_cost`**，属于本轮攻击者。反击轮、追击轮各自写在对应的
   round 上；`ParseBattleHitToBanimCmd()` 只对当前 round 的攻击者位置插节点。

5. 本文是待评审的方案；代码改动已回退，仓库代码干净。
   §4 的修改清单是实施草案，不是已落地代码。

---

## 1. cskillsys 原实现拆解

### 1.1 调用链

```
BattleGenerateHit()                       // 战斗计算
  └─ CheckGaidenMagicAttack()             // 本轮攻击者是否用 gaiden 书
  └─ BattleGenerateHitHpCost()
       └─ AddBattleHpCost(bu, round, cost)
            ├─ bu->unit.curHP -= cost
            └─ ExtBattleHit[round].hp_cost += cost

ParseBattleHitToBanimCmd()                // 构造 banim 轮数据
  └─ if (ExtBattleHit[i].hp_cost > 0)
         HpLutAdvance(attacker_pos, -hp_cost)   // 先写一个「扣 cost 后」的 HP

Banim_C07()                               // 每轮攻击动画开头
  └─ C07Handler_HpCost()
       └─ if (GetExtBattleHit(round)->hp_cost > 0)
              NewEfxHpCost(anim)
            ├─ 从 gEfxHpLut 读当前 HP / cost 后 HP
            ├─ 每 5 帧血条 -1，播 SONG_75
            └─ 结束时 gEfxHpLutOff[pos]++
```

### 1.2 `C07Handler_HpCost`

kernel 原文（`C07.c`）：

```c
STATIC_DECLAR void C07Handler_HpCost(struct ProcC07Handler *proc)
{
	int round;

	round = proc->anim->nextRoundId - 1;
	if (round < 0 || round >= NEW_BATTLE_HIT_MAX)
		return;

	if (GetExtBattleHit(round)->hp_cost > 0)
		NewEfxHpCost(proc->anim);
}

STATIC_DECLAR void C07Handler_WaitHpCost(struct ProcC07Handler *proc)
{
	if (!EfxAnimNumberExists() && !EfxHpCostExists())
		Proc_Break(proc);
}
```

proc 里的顺序：

```c
PROC_YIELD,
PROC_CALL(C07Handler_Init),

/* Hp cost */
PROC_YIELD,
PROC_CALL(C07Handler_HpCost),
PROC_YIELD,
PROC_REPEAT(C07Handler_WaitHpCost),

/* Ekr-skill */
PROC_YIELD,
PROC_CALL(C07Handler_EkrSkill),
PROC_YIELD,
PROC_WHILE(EkrSkillExists),
```

要点：

- 用 `nextRoundId - 1` 取本轮索引；FE6 的 `nextRoundId` 同样从 0 开始、
  每轮递增，`NewEkrSkill()` 已经在用同样的取法。
- 没有 cost 时 `C07Handler_HpCost()` 什么都不做，下一段
  `C07Handler_WaitHpCost()` 第一帧就会 `Proc_Break()`，不会拖慢动画。
- 等待是必要的：`EfxHpCost` 是独立 proc，血条下降需要时间；
  C07 handler 必须把 banim 脚本按住，等它结束。

### 1.3 `EfxHpCost`

kernel 的核心逻辑：

```c
if (proc->hpcur == proc->hpend) {
	Proc_Break(proc);
	return;
}

if (proc->timer > 0) {
	proc->timer--;
	return;
}

proc->timer = proc->step;      /* step = 4 */
proc->hpcur += proc->diff;     /* diff = -1 */

pos = GetAnimPosition(proc->anim);
gEkrGaugeHp[pos] = proc->hpcur;

EfxPlaySE(SONG_75, 0x100);
M4aPlayWithPostionCtrl(SONG_75, proc->anim->xPosition, 1);
```

`NewEfxHpCost()` 的初始化：

```c
proc->step = 4;
proc->timer = proc->step;
proc->hpcur = GetEfxHp((gEfxHpLutOff[pos] + 0) * 2 + pos);
proc->hpend = GetEfxHp((gEfxHpLutOff[pos] + 1) * 2 + pos);
proc->diff = -1;
proc->anim = anim;
```

结束：

```c
gEfxHpLutOff[GetAnimPosition(proc->anim)]++;
```

也就是：**当前值读 lut 的第 `off` 项，目标值读第 `off+1` 项；播完后把
`gEfxHpLutOff` 推到下一项**。这要求 `ParseBattleHitToBanimCmd()` 事先为
cost 单独写一个节点，否则 `off+1` 直接是伤害后的值，cost 段就被跳过或错位。

### 1.4 `HpCost.c` 与 `BanimRound.c`

战斗侧：

```c
bool TryBattleHpCost(struct BattleUnit *bu, int hp_cost)
{
	if (hp_cost >= bu->unit.curHP)
		return false;
	return true;
}

bool AddBattleHpCost(struct BattleUnit *bu, int round, int hp_cost)
{
	if (!TryBattleHpCost(bu, hp_cost))
		return false;

	bu->unit.curHP -= hp_cost;
	GetExtBattleHit(round)->hp_cost += hp_cost;
	return true;
}
```

`BattleGenerateHit()` 里先做一次 `TryBattleHpCost()`，不通过就结束本轮；
通过后 `BattleGenerateHitHpCost()` 调 `AddBattleHpCost()`；
`BattleGenerateHitHpCostForGaidenMagic()` 再按 `CheckGaidenMagicAttack()` 过滤。

轮数据侧（`BanimRound.c`，宏 `HpLutAdvance` 略）：

```c
if (exthit->hp_cost > 0)
	HpLutAdvance(attacker_pos, -exthit->hp_cost);

if (!(hit->attributes & BATTLE_HIT_ATTR_MISS)) {
	/* ... 原有的 devil / damage / drain 处理 ... */
}
```

顺序很关键：**cost 节点必须写在伤害节点之前**，且只写本轮攻击者。

### 1.5 地图动画侧（本次不做）

kernel 的 `MapAnimHpCost.c` 让地图动画也在每轮开始时先扣 cost、
显示地图 HP 条变化。FE6 的地图动画是另一套 `gManimSt` 流程，
本次不碰；等战斗动画侧稳定后再单独评估。

---

## 2. FE6 侧的 API 映射与差异

| cskillsys | FE6-rebuild | 备注 |
| --- | --- | --- |
| `struct Anim` | `struct BaSprite` / `#define Anim BaSprite` | 直接用 `struct Anim` 也可以 |
| `anim->state3` | `anim->flags3` | |
| `anim->state` | `anim->flags` | |
| `anim->pScrCurrent` | `anim->scrCur` | |
| `GetAISLayerId()` | `GetAnimLayer()` | |
| `Proc_Start()` | `SpawnProc()` | |
| `PROC_NAME("...")` | `PROC_NAME_DEBUG("...")` | 实际展开为 `PROC_19` |
| `NEW_BATTLE_HIT_MAX` | `BATTLE_HIT_MAX` | 同为 20 |
| `GetExtBattleHit(round)` | `gBattleHitExpa[round]` | 结构体名 `BattleHitExpa` |
| `NewEfxAnimNumber()` | 无 | FE6 没有浮动伤害数字 |
| `EfxHpCostExists()` | 本次新增 | |
| `TryBattleHpCost()` | 本次新增 | `bu->unit.curHP` → `bu->unit.hp` |
| `AddBattleHpCost()` | 本次新增 | |
| `ForceAddBattleHpCost()` | 暂不移植 | FE6 没有调用方 |
| `CheckGaidenMagicAttack()` | 本次新增（`HpCost.c` 内 static） | `weaponSlotIndex` → `weapon_inventory_slot` |
| `gEfxHpLutOff[]` / `GetEfxHp()` / `gEkrGaugeHp[]` | 已有 | banim 血条同款 |
| `SONG_75` / `EfxPlaySE()` / `M4aPlayWithPostionCtrl()` | 已有 | `include/constants/songs.h` |
| `GetBattleHitRound()` | 已有 | `include/battle.h` inline |

FE6 的 `BattleHitExpa` 现有字段是 `sid_actor` / `sid_target`；
本次追加 `u8 hp_cost`。`ClearBattleHits()` 已经用
`memset(gBattleHitExpa, 0, sizeof(gBattleHitExpa))` 整体清零，
不需要单独加清理代码。

FE6 的 `BattleUnit` 里也没有 `curHP`，HP 字段叫 `unit.hp`。

---

## 3. 数据流（FE6 版）

```
SetBattleUnitWeapon()
  └─ weapon_inventory_slot = ITEMSLOT_GAIDEN_*

BattleGenerateHit()
  └─ BattleGenerateHitHpCost()
       ├─ CheckGaidenMagicAttack(attacker)      // weapon_inventory_slot 在 gaiden 范围
       ├─ hp_cost = GetGaidenWeaponHpCost(&attacker->unit, attacker->weapon)
       └─ AddBattleHpCost(attacker, GetBattleHitRound(gBattleHitIt), hp_cost)
            ├─ attacker->unit.hp -= hp_cost
            └─ gBattleHitExpa[round].hp_cost += hp_cost

BeginBattleAnimations()
  └─ ParseBattleHitToBanimCmd()
       ├─ gEfxHpLut[0/1] = 战斗开始时的 gEkrGaugeHp
       └─ 每轮：
            ├─ 若 gBattleHitExpa[round].hp_cost > 0，先写「扣 cost 后」的 HP
            └─ 再写命中伤害 / miss / devil / HP steal 的 HP

每轮攻击动画 C07
  └─ C07Handler_HpCost()
       └─ gBattleHitExpa[nextRoundId - 1].hp_cost > 0 → NewEfxHpCost()
            ├─ hpcur = gEfxHpLut[off]
            ├─ hpend = gEfxHpLut[off + 1]      // 扣 cost 后的值
            ├─ 每 5 帧 gEkrGaugeHp[pos]--
            └─ End: gEfxHpLutOff[pos]++       // 伤害血条从扣后值继续
```

---

## 4. 修改清单

### 4.1 `include/battle.h`（草案，未落地）

```c
struct BattleHitExpa {
	u16 sid_actor;
	u16 sid_target;
	u8 hp_cost;		/* HP paid by this round's attacker, for banim */
};

bool TryBattleHpCost(struct BattleUnit *bu, int hp_cost);
bool AddBattleHpCost(struct BattleUnit *bu, int round, int hp_cost);
void BattleGenerateHitHpCost(struct BattleUnit *attacker, struct BattleUnit *defender);
```

### 4.2 新增 `src/Core/BattleSys/HpCost.c`（草案，未落地）

要点：

- `CheckGaidenMagicAttack()`：`weapon_inventory_slot` 落在
  `ITEMSLOT_GAIDEN_BMAG1 ... ITEMSLOT_GAIDEN_WMAG7` 才算 gaiden 攻击。
- `TryBattleHpCost()`：cost 必须严格小于当前 HP，保证施法不致死；
  与 `CanUnitUseGaidenMagicNow()` 的判定一致。
- `AddBattleHpCost()`：检查 round 范围、cost 正数、Try 通过后，
  `bu->unit.hp -= hp_cost` 并累加 `gBattleHitExpa[round].hp_cost`。
- `BattleGenerateHitHpCost()`：只在 gaiden 攻击时取 cost 并登记到当前轮。

### 4.3 `src/Core/BattleSys/BattleHit.c`（草案，未落地）

在 `BattleGenerateHit()` 里，`BattleUpdateBattleStats()` 之后、
`BattleGenerateHitTriangleAttack()` 之前调用：

```c
	BattleUpdateBattleStats(attacker, defender);

	/* Gaiden magic pays its HP cost before the hit is resolved. */
	BattleGenerateHitHpCost(attacker, defender);

	BattleGenerateHitTriangleAttack(attacker, defender);
```

放在伤害计算之前，与 kernel 的顺序一致。cost 不会影响伤害公式
（伤害只看 battle_attack / battle_defense），但会先反映到 `unit.hp`。

### 4.4 新增 `src/Common/banim/hacks/EfxHpCost.c`（草案，未落地）

- `struct ProcEfxHpCost`：`hpcur / hpend / diff / timer / step / anim`。
- `EfxHpCost_Start()`：空。
- `EfxHpCost_Loop()`：与 kernel 相同的每 5 帧 -1；更新 `gEkrGaugeHp[pos]`，
  播 `SONG_75`。
- `EfxHpCost_End()`：`gEfxHpLutOff[GetAnimPosition(proc->anim)]++`。
- `NewEfxHpCost()`：从 `gEfxHpLut` 取当前 / 下一节点，`step = 4`、`diff = -1`。
- `EfxHpCostExists()`：`Proc_Exists(ProcScr_EfxHpCost)`。
- 不调用 `NewEfxAnimNumber()`（FE6 无此项）。

### 4.5 `include/banim.h`（待改）

在 `NewEfxHpBarLive()` / `EfxHpBarLive_Loop()` 附近补原型：

```c
void NewEfxHpCost(struct BaSprite *anim);
bool EfxHpCostExists(void);
```

### 4.6 `src/Common/banim/C07/c07.c`（待改）

include 区加 `#include "battle.h"`。

新增两个 handler：

```c
static void C07Handler_HpCost(struct ProcC07Handler *proc)
{
	int round;

	round = proc->anim->nextRoundId - 1;
	if (round < 0 || round >= BATTLE_HIT_MAX)
		return;

	if (gBattleHitExpa[round].hp_cost > 0)
		NewEfxHpCost(proc->anim);
}

static void C07Handler_WaitHpCost(struct ProcC07Handler *proc)
{
	/* FE6 has no floating damage number, so only the HP bar is awaited. */
	if (!EfxHpCostExists())
		Proc_Break(proc);
}
```

proc 脚本插在 `C07Handler_Init` 之后、`C07Handler_EkrSkill` 之前：

```c
	PROC_YIELD,
	PROC_CALL(C07Handler_Init),

	/**
	 * Hp cost
	 */
	PROC_YIELD,
	PROC_CALL(C07Handler_HpCost),
	PROC_YIELD,
	PROC_REPEAT(C07Handler_WaitHpCost),

	/**
	 * Ekr-skill
	 */
	PROC_YIELD,
	PROC_CALL(C07Handler_EkrSkill),
	PROC_YIELD,
	PROC_WHILE(EkrSkillExists),
```

注意：`C07Handler_HpCost()` 和 `C07Handler_WaitHpCost()` 之间必须隔一个
`PROC_YIELD`，否则 Handler 会在同一帧里刚启动 `EfxHpCost` 就检查存在性；
虽然 `SpawnProc` 后 `EfxHpCostExists()` 立刻为真，但保留 kernel 的节奏
更稳妥。

### 4.7 `src/Common/banim/source/banim_ekrcmd.c`（待改）

在 `ParseBattleHitToBanimCmd()` 的每轮循环里，`gAnimRoundData` 赋值之后、
`if ((hit->attributes & BATTLE_HIT_ATTR_MISS) == 0)` 之前，插入：

```c
		/*
		 * HP cost: the attacker's bar first drops by the cost, then the
		 * regular hit HP bar takes over from there.
		 */
		if (gBattleHitExpa[round].hp_cost > 0) {
			int new_hp;
			int hp_cost = gBattleHitExpa[round].hp_cost;

			if (gBanimPosIsTarget[POS_L] == is_target) {
				new_hp = GetEfxHp(ANIM_REF_OFFSET(hpoff_l, POS_L)) - hp_cost;

				if (new_hp < 0)
					new_hp = 0;

				hpoff_l++;
				gEfxHpLut[ANIM_REF_OFFSET(hpoff_l, POS_L)] = new_hp;
			} else {
				new_hp = GetEfxHp(ANIM_REF_OFFSET(hpoff_r, POS_R)) - hp_cost;

				if (new_hp < 0)
					new_hp = 0;

				hpoff_r++;
				gEfxHpLut[ANIM_REF_OFFSET(hpoff_r, POS_R)] = new_hp;
			}
		}
```

注意变量名冲突：后面原有的 `if` 块里还有一个 `i16 new_hp`，但它在更内层
作用域，不冲突。如果不想依赖这一点，可以把这段抽成一个小 helper。

### 4.8 文档（待改）

- `src/Common/banim/C07/README.md`
  - §1.4 表格里 `BanimC07_UpdateHpCost()` / `EfxHpCostExists()` 这一行
    从「FE6 暂无 HP cost 系统，Phase 1 先删除该段」改为「已移植，
    无飘字」；
  - 文末加一小节记录本次实现与验证结果。
- `src/Core/GaidenMagic/README.md`
  - §9 未完成表里的「HP 消耗扣血」改为已完成（战斗侧 + banim 表现），
    注明「无浮动数字」。

---

## 5. 关键设计决定与取舍

1. **不把 cost 塞进 `BattleHit.damage`**。
   cost 是施法代价，不是对目标的伤害；塞进 damage 会改变伤害数字、
   HP steal、devil 等既有逻辑，而且 banim 只能看到一条 HP 曲线。
   单独记 `hp_cost` 与 kernel 一致，也让 C07 能明确判断「本轮要不要播」。

2. **`TryBattleHpCost()` 要求 cost 严格小于当前 HP**。
   施法不能自杀。`CanUnitUseGaidenMagicNow()` 在菜单侧已经有同样的检查，
   这里是战斗侧的最后一道保护。

3. **`AddBattleHpCost()` 返回 bool，调用方目前忽略返回值**。
   kernel 在 `BattleGenerateHit()` 里对 Try 失败会直接结束本轮战斗；
   FE6 的 gaiden 入口还不完整（见 §8），先保持「不扣、不记录、战斗继续」，
   避免在入口未接通的阶段引入难以追踪的战斗提前结束。
   等菜单入口补齐后，可以再决定是否对齐 kernel 的提前结束行为。

4. **仿真（`BATTLE_FLAG_SIMULATE`）也会走这条路径**。
   `BattleGenerateSimulation()` 会扣 `gBattleUnitA/B` 副本的 HP、写
   `gBattleHitExpa`，但 `BattleUnwind()` 每次都 `ClearBattleHits()`，
   真实战斗会重新生成自己的 hits 和 exthit，不会污染。
   仿真时扣的是副本 HP，也不会写回真实 `Unit`。

5. **剧情战斗 `ClearBattleHits()` 会清掉 `hp_cost`**。
   `vanilla/event.c` 的剧情战斗在 `BattleGenerateReal()` 之后重新写入
   剧本 hits，`gBattleHitExpa` 被整体清零。剧情战斗没有 gaiden，
   所以 `hp_cost = 0`、C07 不播 cost，符合预期。

6. **不移植浮动伤害数字**。
   FE6 原版战斗动画没有 `-N` 数字，kernel 的 `NewEfxAnimNumber()` 依赖
   FE8 的 `Img_EfxAnimNumber` / `Pal_EfxAnimNumber` / `AnimScr_AnimNumber`
   资源，仓库里没有对应美术。先只做血条 + SE，避免为了一个数字引入
   一整套数字图形和 OAM 槽位。后续如果做，再单独评估资源与 VRAM 分配。

7. **不移植 `ForceAddBattleHpCost()`**。
   kernel 里它给 combat art 等「强制扣血」用；FE6 没有 combat art，
   也没有调用方，先不加。

8. **不移植 `MapAnimHpCost.c`**。
   地图动画的 HP 条是 `gManimSt` 体系，跟 banim 的 `gEfxHpLut` 不同。
   本次只做战斗动画。

---

## 6. 风险与边界

1. **`gEfxHpLutOff` 的消费必须严格配对**。
   每轮 cost 节点只能被 `EfxHpCost` 消费一次。如果某个 gaiden 攻击的
   banim 脚本没有 C07（FE6 的 122 个 vanilla 脚本中有 81 个含 0x07），
   `EfxHpCost` 不会启动，`gEfxHpLutOff` 不会前进，后续伤害血条会从
   「扣 cost 后」的值开始，导致整场 HP 曲线偏移。
   缓解方案（后续）：在 `BeginBattleAnimations()` 或 `NewEfxHpBar()`
   里做兜底，如果 `gEfxHpLutOff` 仍停在 cost 节点就跳过它。
   本次先按 kernel 的假设（攻击动画都有 C07）实现，并在 README 记录。

2. **`nextRoundId - 1` 与 `gBattleHitExpa` 的索引必须对齐**。
   FE6 的 `nextRoundId` 是 0 起、每轮递增，`NewEkrSkill()` 已经在用
   `-1`。`GetBattleHitRound(gBattleHitIt)` 也返回 0 起的 hit 索引。
   两者目前一致，但如果将来 banim 的 round 计算方式改了，要一起改。

3. **每轮只有一个 `hp_cost`**。
   如果将来出现「同一轮双方都付 cost」的需求（例如某些反击也扣血），
   当前结构装不下，需要拆成 `hp_cost_actor` / `hp_cost_target`。
   现有的 gaiden 攻击只有攻击方付费，够用。

4. **`hp_cost` 是 `u8`**。
   `gGaidenWeaponCostList[]` 也是 `u8`，最大 255。
   `TryBattleHpCost()` 用 `int` 比较，没有溢出问题。

5. **`EfxHpCost_Loop()` 假设 `hpcur > hpend`**。
   `diff = -1` 只在血条下降时能收敛。如果 lut 写入顺序或值异常，
   可能永远到不了 `hpend`。`ParseBattleHitToBanimCmd()` 的 cost 节点
   写入和 `TryBattleHpCost()` 的约定保证正常情况下 `hpcur > hpend`。
   后续可以在 `NewEfxHpCost()` 里加一个「`hpcur <= hpend` 就直接结束」
   的防御分支。

6. **与 EfxSkill / EfxSkillBox 的时序**。
   C07 handler 现在是 HpCost 在前、EkrSkill 在后。HP 条下降结束后
   才播技能 BG，符合 kernel 的顺序；但两者都改 `gEfxBgSemaphore` 的
   可能性需要实机确认，目前 EfxHpCost 不碰 BG，只碰 OBJ 血条。

---

## 7. 验证计划（需要用户许可后再跑）

仓库约定：未经明确要求不自行跑测试。这里只列出计划。

1. **构建**
   ```bash
   export DEVKITPRO=$HOME/devkitpro
   export DEVKITARM=$HOME/devkitpro/devkitARM
   make all -j8
   ```
   并检查无运行期除法：
   ```bash
   arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'
   ```

2. **静态路径**
   - `Banim_C07` 断点命中；
   - `C07Handler_HpCost` 命中，且 `gBattleHitExpa[round].hp_cost > 0`；
   - `NewEfxHpCost` 命中，`hpcur` / `hpend` 差值与 cost 相等；
   - `EfxHpCost_End` 后 `gEfxHpLutOff` 前进 1；
   - 后续 `NewEfxHpBar` 从扣后的 HP 开始下降。

3. **画面**
   - 战斗动画开头血条先降 cost，再播普通伤害血条；
   - 血条数字、颜色同步；
   - 结束后无残留、无卡死；
   - 反击轮 / 追击轮各自只扣一次。

4. **触发场景**
   目前 gaiden 攻击菜单入口还没接通（`src/Core/GaidenMagic/README.md` §7），
   正常流程选不到书。可以先：
   - 在 testmenu 里直接构造 `gAction.item_slot = ITEMSLOT_GAIDEN_BMAG1` 后调用
     `BattleGenerateReal()`；
   - 或临时在 debug 里给 `gBattleHitExpa[0].hp_cost` 赋值来单独验证 EfxHpCost。

---

## 8. 未完成 / 后续

| 项 | 说明 |
| --- | --- |
| gaiden 攻击菜单入口 | `gAction.item_slot` 目前没有调用方赋 gaiden 值，正常游戏选不到书；需要先解决菜单空间（`MENU_MAX_ENTRIES` 与行高），本方案不自带入口 |
| 浮动伤害数字 | FE6 没有数字资源；如要做，需要从 FE8 搬 `Img_EfxAnimNumber` / `Pal_EfxAnimNumber` / `AnimScr_AnimNumber` 并分配 OBJ VRAM |
| `MapAnimHpCost` | 地图动画的 HP cost 表现，等战斗动画侧稳定后单独评估 |
| `ForceAddBattleHpCost()` | 无调用方，暂不移植 |
| 无 C07 脚本的兜底 | 见 §6.1，避免 `gEfxHpLutOff` 错位 |
| `Banim_C07` 的返回值/调用约定 | 目前返回 `bool`，与 FE6 的 `BAS_CMD` 表一致；本次不改 |

---

## 9. 当前仓库状态

用户要求「先别改代码」，随后要求回退代码改动，因此：

- **代码改动已全部回退**
  - `include/battle.h`、`src/Core/BattleSys/BattleHit.c`：
    已用 `git checkout --` 还原；
  - `src/Core/BattleSys/HpCost.c`、`src/Common/banim/hacks/EfxHpCost.c`：
    两个新文件已删除。
- 当前代码目录与 HEAD 一致，没有未跟踪的代码文件。

- **当前 `git status --short`**
  ```
  ?? docs/banim-hpcost.md
  ```

- 下一步：先评审本文档。确认方案后，再按 §4 落地代码，
  然后跑 §7 的构建验证。

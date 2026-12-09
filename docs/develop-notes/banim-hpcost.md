# Banim HP cost：C07Handler_HpCost 移植方案

> 状态：接口、banim 表现、manim 表现（§11）和第一个消费方
> （**武器 HP 消耗**，见 §10）都已实施。
> gaiden magic 仍按 MP 计费（`docs/develop-notes/gaiden-magic-mp.md`），HP 费用走武器表；
> 通用接口 `AddBattleHpCost()` 保留给将来的技能/法术。
>
> 参考实现：`~/fe8u-cskillsys-kernel`
> - `Kernel/Wizardry/Common/BanimHack/Source/C07.c`（`C07Handler_HpCost`）
> - `Kernel/Wizardry/Core/BattleSys/HpCost/Source/EfxHpCost.c`
> - `Kernel/Wizardry/Core/BattleSys/HpCost/Source/HpCost.c`
> - `Kernel/Wizardry/Core/BattleSys/RoundAnim/Source/BanimRound.c`
> - `Kernel/Wizardry/Misc/GaidenMagic/Source/HpCost.c`
> - `Kernel/Wizardry/Core/BattleSys/HpCost/Source/MapAnimHpCost.c`（manim 侧已移植，见 §11）
>
> 相关文档：`src/Common/banim/C07/README.md`、
> `src/Core/GaidenMagic/README.md`、`docs/develop-notes/battle-damage-calc.md`。
>
> **2026-12-03 更新**：banim 血条已改为 `gEfxHpCur` 的「当前值 + 阶段目标」
> 模型，`gEfxHpLut` / `gEfxHpLutOff` / `GetEfxHp()` 已删除。§3、§6、§7、
> §8、§9、§10 已按新模型改写；§1 / §2 / §4 是当时的实现记录，其中出现的
> lut 节点与 `BattleGenerateHitHpCost()` 名称只作历史参考。新模型本体见
> `docs/develop-notes/banim-gauge.md`。

---

## 0. 结论摘要

1. **HP cost 不是单独一段动画**，而是几个环节串起来的一条链路：
   - 战斗计算时先扣 HP，并按战斗轮次把扣血量记进 `BattleHit::hp_cost`；
   - banim 每轮用 `EfxGaugeStep_Get()` 从 `gBattleHits` 现算「先 cost、
     后 hit」两段目标（不再预生成 HP 节点），见 `docs/develop-notes/banim-gauge.md`；
   - C07 handler 在每轮攻击动画开头读到 `hp_cost > 0`，播放 `EfxHpCost`；
   - `EfxHpCost` 把 `gEfxHpCur[pos]` 降到 cost 后的值并提交，后续伤害血条
     （`EfxHpHitTarget()`）从扣后的值继续；
   - manim 侧同样每轮先扣（`Manim_RoundHpCostInit()`），见 §11。

2. **第一个消费方是武器 HP 消耗**。写本文时打算让 gaiden magic 按 HP 计费，
   但它后来改成了 MP（`docs/develop-notes/gaiden-magic-mp.md`），所以 HP 费用改由
   「特定武器」承担：`gWeaponHpCostList[]` 按 iid 配置每命中扣多少 HP
   （见 §10）。通用接口 `AddBattleHpCost(attacker, round, cost)` 仍然公开，
   将来的技能/法术可以照同样方式挂进来。

3. **浮动伤害数字已移植**。cskillsys 的 `EfxHpCost` 会调用
   `NewEfxAnimNumber()` 显示 `-N`；FE6 原版没有这套资源，本移植从 kernel
   搬入 `Img_EfxAnimNumber.png`（十位数字 + 符号，绿/红两套），在
   `gamedata/animnumber` 生成 4bpp 与调色板，由 `EfxAnimNumber.c` 画进
   OBJ VRAM 的两个槽位。因此 C07 的等待条件同时等 `EfxHpCostExists()`
   和 `EfxAnimNumberExists()`。

4. **每轮只记一个 `hp_cost`**，属于本轮攻击者。反击轮、追击轮各自写在对应的
   round 上；`EfxGaugeStep_Get()` 只把本轮攻击者那一侧标上 cost 阶段。

5. 落地顺序：先移植**接口 + banim 表现**（§4.1 / 4.4 / 4.5 / 4.6 / 4.7），
   再接消费方——武器 HP 消耗（§4.3 / §10）。gaiden 专用的
   `BattleGenerateHitHpCost()` 不落，`ForceAddBattleHpCost()` 也没有调用方。
   实施状态见 §9。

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

### 1.5 地图动画侧

kernel 的 `MapAnimHpCost.c` 让地图动画也在每轮开始时先扣 cost、
显示地图 HP 条变化，并阻塞到血条走完。FE6 的地图动画是另一套
`gManimSt` 流程（`hp_cur` + `hp_displayed_q4`），移植方式见 §11。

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
| `GetExtBattleHit(round)` | `gBattleHits[round]` | 结构体名 `BattleHit` |
| `NewEfxAnimNumber()` | 本次新增（§4.9） | 数字美术/动画脚本自带 |
| `EfxHpCostExists()` | 本次新增 | |
| `TryBattleHpCost()` | 本次新增 | `bu->unit.curHP` → `bu->unit.hp` |
| `AddBattleHpCost()` | 本次新增 | |
| `ForceAddBattleHpCost()` | 暂不移植 | FE6 没有调用方 |
| `CheckGaidenMagicAttack()` | 本次新增（`HpCost.c` 内 static） | `weaponSlotIndex` → `weapon_inventory_slot` |
| `gEfxHpLutOff[]` / `GetEfxHp()` / `gEkrGaugeHp[]` | 已有 | banim 血条同款 |
| `SONG_75` / `EfxPlaySE()` / `M4aPlayWithPostionCtrl()` | 已有 | `include/constants/songs.h` |
| `GetBattleHitRound()` | 已有 | `include/battle.h` inline |

FE6 的 `struct BattleHit` 前三字段是命中记录（`attributes` / `info` /
`damage`），扩展字段是 `sid_actor` / `sid_target`；本次追加 `u8 hp_cost`。
`ClearBattleHits()` 现在用
`memset(gBattleHits, 0, sizeof(gBattleHits))` 整体清零，不需要单独加清理代码。

FE6 的 `BattleUnit` 里也没有 `curHP`，HP 字段叫 `unit.hp`。

---

## 3. 数据流（FE6 版）

```
BattleGenerateHit()
  └─ BattleHit_CalcWeaponHpCost(attacker)          // 先付，miss 也付
       └─ AddBattleHpCost(attacker, round, cost)
            ├─ attacker->unit.hp -= cost
            └─ gBattleHits[round].hp_cost += cost

BeginBattleAnimations()
  └─ ParseBattleHitToBanimCmd()                    // 不再预生成节点
       └─ gEfxHpCur[POS_L/R] = gEkrGaugeHp[POS_L/R]

每轮攻击动画 C07
  └─ C07Handler_HpCost()
       └─ gBattleHits[nextRoundId - 1].hp_cost > 0 → NewEfxHpCost()
            ├─ hpcur = gEfxHpCur[pos]
            ├─ hpend = EfxHpCostTarget()           // hpcur - cost，clamp 0
            ├─ 逐点 gEkrGaugeHp[pos]--（计时器按 proc->step 重置）
            └─ End: gEfxHpCur[pos] = hpend          // 伤害血条从这里继续
                                                    // （EfxHpHitTarget()）
```

旧版「`gEfxHpLut` 节点表 + `BattleGenerateHitHpCost()` 的 gaiden 计费」见
§1 / §2 / §4 的实现记录；扩展字段的现状见 `include/battle.h` 的
`struct BattleHit` 注释。

---

## 4. 修改清单

### 4.1 `include/battle.h`（已落地）

```c
struct BattleHit {
	u16 attributes;
	u8 info;
	i8 damage;

	u16 sid_actor;
	u16 sid_target;
	u8 hp_cost;		/* HP paid by this hit's attacker, for banim */

	/* 后来追加：hp_recover / mp_cost / mp_recover / target_mp_cost */
};

bool TryBattleHpCost(struct BattleUnit *bu, int hp_cost);
bool AddBattleHpCost(struct BattleUnit *bu, int round, int hp_cost);
```

`BattleGenerateHitHpCost()` 是消费方接口，本次不落。

### 4.2 新增 `src/Core/BattleSys/HpCost.c`（已落地）

要点：

- `TryBattleHpCost()`：cost 必须严格小于当前 HP，保证施法不致死
  （与 gaiden 菜单侧 MP 版本的「刚好够可以放」不同：HP 花光会死，所以是严格小于）。
- `AddBattleHpCost()`：检查 round 范围、cost 正数、Try 通过后，
  `bu->unit.hp -= hp_cost` 并累加 `gBattleHits[round].hp_cost`。
- **未落地**：`CheckGaidenMagicAttack()` / `BattleGenerateHitHpCost()`
  属于消费方（gaiden 已改用 MP，没有调用方），`ForceAddBattleHpCost()`
  也没有调用方。

### 4.3 `src/Core/BattleSys/BattleHit.c`（已落地）

在 `BattleGenerateHit()` 里，`BattleUpdateBattleStats()` 之后、
`BattleGenerateHitTriangleAttack()` 之前调用：

```c
	BattleUpdateBattleStats(attacker, defender);

	/*
	 * A weapon may charge its wielder HP for the hit.  Pay it before the
	 * hit is rolled (a miss still pays) and record it for the banim, which
	 * shows the bar drop first and then continues with the hit damage.
	 */
	BattleHit_CalcWeaponHpCost(attacker);

	BattleGenerateHitTriangleAttack(attacker, defender);
```

放在伤害计算之前，与 kernel 的顺序一致。cost 不会影响伤害公式
（伤害只看 battle_attack / battle_defense），但会先反映到 `unit.hp`。

### 4.4 新增 `src/Common/banim/hacks/EfxHpCost.c`（已落地）

- `struct ProcEfxHpCost`：`hpcur / hpend / diff / timer / step / anim`。
- `EfxHpCost_Start()`：空（与 kernel 一致，直接省掉）。
- `EfxHpCost_Loop()`：与 kernel 相同的每 5 帧 -1；更新 `gEkrGaugeHp[pos]`，
  播 `SONG_75`。
- `EfxHpCost_End()`：`gEfxHpLutOff[GetAnimPosition(proc->anim)]++`。
- `NewEfxHpCost()`：从 `gEfxHpLut` 取当前 / 下一节点，`step = 4`、`diff = -1`；
  另加一条防御：`hpcur <= hpend` 时不启动（见 §6.5）。
- `EfxHpCostExists()`：`Proc_Exists(ProcScr_EfxHpCost)`。
- 末尾调用 `NewEfxAnimNumber(anim, -gBattleHits[round].hp_cost)`，
  飘字与血条并行（见 §4.9）。

### 4.5 `include/banim.h`（已改）

在 `NewEfxHpBarLive()` / `EfxHpBarLive_Loop()` 附近补原型：

```c
void NewEfxHpCost(struct Anim *anim);
bool EfxHpCostExists(void);
void NewEfxAnimNumber(struct Anim *anim, int number);
bool EfxAnimNumberExists(void);
```

### 4.6 `src/Common/banim/C07/c07.c`（已改）

include 区加 `#include "battle.h"`。

新增两个 handler：

```c
static void C07Handler_HpCost(struct ProcC07Handler *proc)
{
	int round;

	round = proc->anim->nextRoundId - 1;
	if (round < 0 || round >= BATTLE_HIT_MAX)
		return;

	if (gBattleHits[round].hp_cost > 0)
		NewEfxHpCost(proc->anim);
}

static void C07Handler_WaitHpCost(struct ProcC07Handler *proc)
{
	/* The bar drop and the floating number run as separate procs. */
	if (!EfxHpCostExists() && !EfxAnimNumberExists())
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
`PROC_YIELD`，否则 Handler 会在同一帧里刚启动 `EfxHpCost` / `EfxAnimNumber`
就检查存在性；虽然 `SpawnProc` 后 `*Exists()` 立刻为真，但保留 kernel 的节奏
更稳妥。

### 4.7 `src/Common/banim/source/banim_ekrcmd.c`（已改）

在 `ParseBattleHitToBanimCmd()` 的每轮循环里，`gAnimRoundData` 赋值之后、
`if ((hit->attributes & BATTLE_HIT_ATTR_MISS) == 0)` 之前，插入：

```c
		/*
		 * HP cost: the attacker's bar drops by the cost before the hit's
		 * own HP bar, so C07Handler_HpCost() can play EfxHpCost() and the
		 * damage bar then continues from the paid value.
		 */
		if (gBattleHits[round].hp_cost > 0) {
			i16 new_hp;
			u16 *off = &hp_off[attacker_pos];
			int hp_cost = gBattleHits[round].hp_cost;

			new_hp = GetEfxHp(ANIM_REF_OFFSET(*off, attacker_pos)) - hp_cost;

			if (new_hp < 0)
				new_hp = 0;

			(*off)++;
			gEfxHpLut[ANIM_REF_OFFSET(*off, attacker_pos)] = new_hp;
		}
```

游标沿用 `hp_off[]`：`ParseBattleHitToBanimCmd()` 重构后只剩这一套按
`attacker_pos` / `defender_pos` 索引的节点游标，原来的 `hpoff_l` / `hpoff_r`
局部变量已经并掉了。`attacker_pos` 上面已经按 `gBanimPosIsTarget[POS_L] == is_target`
算好，所以这里不需要再判一次。后面原有的 `if` 块里也有一个 `i16 new_hp`，它在更内层
作用域，不冲突。

### 4.8 文档（部分已改）

- `src/Common/banim/C07/README.md`
  - §1.4 表格里 `BanimC07_UpdateHpCost()` / `EfxHpCostExists()` 这一行
    从「FE6 暂无 HP cost 系统，Phase 1 先删除该段」改为「已移植（血条 +
    `EfxAnimNumber` 飘字）」；
  - 文末加一小节记录本次实现与验证结果。
- `src/Core/GaidenMagic/README.md`
  - §9 未完成表里的「HP 消耗扣血」改为已完成（战斗侧 + banim 表现），
    注明「无浮动数字」。

### 4.9 新增 `src/Common/banim/hacks/EfxAnimNumber.c` + `gamedata/animnumber/`（已落地）

kernel 的 `AnimNumber` 模块由四块组成，移植时保留数据流、重写渲染细节：

| 部分 | 本仓库实现 |
|---|---|
| 数字美术 | `gamedata/animnumber/Img_EfxAnimNumber.png`（176x32，绿/橙各 11 格：0-9 与符号），由 `tools/animnumber/gen_anim_number.py` 生成：7x6 像素字 2 倍化 → 14x12 字形 + 1px 描边正好占满 16px 格宽（两位数之间只隔两条描边），符号（14px 宽横杠/十字）下移到字面光心偏下；白面渐变 + 彩色 2px 立体阴影（`STYLE = "C"`；A=3D 挤出、B=贴纸双描边可一键切换）；构建期由 gbagfx 生成 `.4bpp` / `.gbapal` |
| 数字 VRAM | `EfxAnimNumber.c`：每个槽位 8 CHR（4 格 × 2 CHR），两个槽位轮流用，落在 OBJ VRAM `0x2000`（tile 0x100 起；攻击轮次期间空闲，升级特效在战斗之后才用这段） |
| 数字拼装 | 符号 + 最多三位数字（左对齐，短的补空格子）。banim 的 OAM 是 **2D 映射**：16x16 sprite 的下半截在 `+0x400`（+32 tile），所以每格 2 CHR，`VramCopyAnimNumber()` 把图片里 16x8 的下半截写到 `dst + 0x400` |
| 动画 | `AnimScr_AnimNumber`（`gamedata/animnumber/anim_number.s`）：**直接移植 kernel 的 `animscr_num.s`** —— 15 组帧表（1~4 个 sprite，符号先出现、数字逐格揭示，每格带回弹地落下），`WAIT 0x1A` 后反向播放收回；tile 偏移保持 kernel 的 0/2/4/6 |
| 驱动 | `NewEfxAnimNumber()` 用 `BasCreate2()` 接管 sprite；`EfxAnimNumber_Loop()` 每帧查 `BAS_IS_DISABLED()` **和 sprite 的 `script`** 判断结束（`BasCreate2()` 会复用第一个 disabled 槽位，只看 flags 会误判成「还活着」而永久阻塞 C07）；`EfxAnimNumberExists()` 供 C07 等待 |

三种风格的成品图都保存在 `gamedata/animnumber/`：`Img_EfxAnimNumber_A.png`
（3D 挤出）、`_B.png`（贴纸双描边）、`_C.png`（白面 + 彩色投影）。游戏读的是
`Img_EfxAnimNumber.png`（当前 = C）。换风格有两种方式：把目标变体复制成
`Img_EfxAnimNumber.png`，或改生成脚本顶部的 `STYLE` 后重跑
`python3 tools/animnumber/gen_anim_number.py`；`--all` 会一次性重写四个文件。

与 kernel 的差异：kernel 的 15 组 frame 表用 `AnimCreate()`（FE8 专属）驱动，
本移植用 FE6 已有的 `BasCreate2()` + `BaSprite` 脚本，帧表逐字对齐 kernel。
数字用 OBJ palette 15（banim 布局里唯一空着的一个），血条/单位/仪表都不受影响。

C07 的 HP 消耗等待另有 240 帧上限（`C07_HPCOST_TIMEOUT`）：数字本体只有约
62 帧，万一有特效 proc 没结束，也只多等最多 4 秒，不会把整场 banim 锁死。

---

## 5. 关键设计决定与取舍

1. **不把 cost 塞进 `BattleHit.damage`**。
   cost 是施法代价，不是对目标的伤害；塞进 damage 会改变伤害数字、
   HP steal、devil 等既有逻辑，而且 banim 只能看到一条 HP 曲线。
   单独记 `hp_cost` 与 kernel 一致，也让 C07 能明确判断「本轮要不要播」。

2. **`TryBattleHpCost()` 要求 cost 严格小于当前 HP**——施法不能自杀。
   武器路径用同一条规则（`CanUnitPayWeaponHpCost()` 即 `cost < hp`）：
   HP 不够时武器从攻击菜单消失，战斗中途付不起则本轮/追击停下。
   `BattleHit_CalcWeaponHpCost()` 里的钳制只是绕过门槛的兜底。

3. **`AddBattleHpCost()` 返回 bool；武器路径靠门槛而不是失败**。
   kernel 在 `BattleGenerateHit()` 里对 Try 失败会直接结束本轮战斗；FE6 的
   武器路径把判定提前到 `CheckCanContinueAttack()`（以及攻击菜单），付不起的
   那一轮根本不会开始，命中里不会出现「扣费失败」。`AddBattleHpCost()` 的
   失败分支保留给将来的技能/法术。

4. **仿真（`BATTLE_FLAG_SIMULATE`）也会走这条路径**。
   `BattleGenerateSimulation()` 会扣 `gBattleUnitA/B` 副本的 HP、写
   `gBattleHits`，但 `BattleUnwind()` 每次都 `ClearBattleHits()`，
   真实战斗会重新生成自己的 hits 和 exthit，不会污染。
   仿真时扣的是副本 HP，也不会写回真实 `Unit`。

5. **剧情战斗 `ClearBattleHits()` 会清掉 `hp_cost`**。
   `vanilla/event.c` 的剧情战斗在 `BattleGenerateReal()` 之后重新写入
   剧本 hits，`gBattleHits` 被整体清零，所以 banim 侧不会播 cost。
   注意：武器 HP 费用本身已经在战斗计算里付掉了，剧情战斗里如果用了
   带费用的武器，HP 仍会减少，只是没有那段血条表现。

6. **浮动伤害数字沿用 kernel 的格子布局，美术重画、动画简化**。
   图片仍是 176x32、绿/橙两套 11 格（布局和 kernel 一致，所以
   `VramCopyAnimNumber()` 的取址不用改），但字形重画成艺术字：7x6 像素字
   2 倍化，深色描边、白→米色渐变面和彩色 2px 立体阴影；字形占满格宽，
   符号压到光心偏下（生成脚本 `tools/animnumber/gen_anim_number.py`，
   `STYLE` 可切三种风格；字形内孔会被显式清空，避免阴影从洞里透出来）。
   动画直接照搬 kernel 的 `animscr_num.s`（15 组帧表 + WAIT + 反向），
   tile 偏移也是 kernel 的 0/2/4/6；数字逐格揭示、逐格落下/收回。
   注意 banim 的 OAM 是 2D 映射：一个 16x16 sprite 的下半截在 `+0x400`
   （+32 tile），所以每格只占 2 CHR，`VramCopyAnimNumber()` 把图片里
   16x8 的下半截写到 `dst + 0x400`，不能当成 4 个连续 CHR。驱动换成 FE6 的 `BasCreate2()` + BaSprite 脚本
   （kernel 用 FE8 专属的 `AnimCreate()`），动画从 kernel 的逐帧尺寸变化简化
   为上浮。
   OBJ VRAM 用 `0x2000` 起的两个槽位；这个区间在攻击轮次期间不被使用
   （升级特效在战斗结束后才占这段），与 HP 仪表（`0x3800` 起）也不重叠。

7. **不移植 `ForceAddBattleHpCost()`**。
   kernel 里它给 combat art 等「强制扣血」用；FE6 没有 combat art，
   也没有调用方，先不加。

8. **`MapAnimHpCost.c` 按 manim 自己的模型移植**（§11）。
   kernel 用 `RegisterMapHpChangeAnim()`，FE6 没有这个函数；manim 这边的
   对应物是 `ManimAnimateActorDamage()` + 信息窗的 `hp_displayed_q4`
   动画，复用即可，不新造一套 HP 条。

---

## 6. 风险与边界

1. **cost 阶段仍然依赖 C07，缺 0x07 的脚本会静默跳过扣费**。
   `gEfxHpLut` 删掉后「节点错位」不复存在，但 cost 阶段依旧走
   `C07Handler_HpCost()` → `NewEfxHpCost()` → `EfxHpCost_End()` 提交
   `gEfxHpCur = hpend` 这条链。FE6 的 122 个 vanilla 脚本里 81 个含 0x07，
   其余脚本里的 cost 不会播，`gEfxHpCur` 便停在扣费前的值；又因为
   `EfxHpHitTarget()` 是相对 `gEfxHpCur` 计算的，这一份 cost 会变成整条
   曲线的**固定偏移**（之后每轮都偏高同样的量），而不是一次性错位。
   缓解（未做）：在 `NewEfxHpBar()` / `NewEfxHpBarResire()` 这类「本轮第一
   次动条」的入口检查是否有未消费的 cost 并先提交。目前按 kernel 的假设
   （攻击脚本都带 C07）实现，属于已知限制。

2. **`nextRoundId - 1` 与 `gBattleHits` 的索引必须对齐**。
   FE6 的 `nextRoundId` 是 0 起、每轮递增，`NewEkrSkill()` 已经在用
   `-1`。`GetBattleHitRound(gBattleHitIt)` 也返回 0 起的 hit 索引。
   两者目前一致，但如果将来 banim 的 round 计算方式改了，要一起改。

3. **每轮只有一个 `hp_cost`**。
   如果将来出现「同一轮双方都付 cost」的需求（例如某些反击也扣血），
   当前结构装不下，需要拆成 `hp_cost_actor` / `hp_cost_target`。
   现有的 gaiden 攻击只有攻击方付费，够用。

4. **`hp_cost` 是 `u8`**。
   `gWeaponHpCostList[]` 也是 `u8`，最大 255。
   `TryBattleHpCost()` 用 `int` 比较，没有溢出问题。

5. **`EfxHpCost_Loop()` 假设 `hpcur > hpend`**。
   `diff = -1` 只在血条下降时能收敛，所以 `NewEfxHpCost()` 在
   `EfxHpCostTarget()` 给出 `hpcur <= hpend` 时直接不启动效果（例如上一轮
   漏了提交、`gEfxHpCur` 已经低于扣费后的值）。正常路径由
   `TryBattleHpCost()` 的 `cost < 当前 HP` 与逐轮提交保证。

6. **与 EfxSkill / EfxSkillBox 的时序**。
   C07 handler 现在是 HpCost 在前、EkrSkill 在后，HP 条走完才播技能框，
   与 kernel 一致。两者都用 OBJ（血条 + `EfxAnimNumber`、技能框的
   BaSprite），不抢 BG；manim 侧的顺序同样是 cost → 技能图标 → 回合
   （见 §11）。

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
   - `C07Handler_HpCost` 命中，且 `gBattleHits[round].hp_cost > 0`；
   - `NewEfxHpCost` 命中，`hpcur` / `hpend` 差值与 cost 相等；
   - `NewEfxAnimNumber` 命中，数字等于本轮 cost；
   - `EfxHpCost_End` 后 `gEfxHpCur` 提交为 `hpend`；
   - 后续 `NewEfxHpBar` 从扣后的 HP 开始下降。

3. **画面**
   - 战斗动画开头血条先降 cost，再播普通伤害血条；
   - 血条数字、颜色同步；
   - 结束后无残留、无卡死；
   - 反击轮 / 追击轮各自只扣一次。

4. **触发场景**
   武器 HP 消耗已经接上（§10），最直接的验证方式是让一个持 Devil Axe
   （`gWeaponHpCostList` 的示例条目）的单位攻击：
   - 战斗动画开头血条先降 20；
   - HP 不足以支付时该武器从攻击菜单消失（门槛是 `cost < 当前 HP`）；
   - 战斗中途付不起时本轮/追击停止，不会播 cost 也不会扣；
   - 勇者/追击时每命中各扣一次。
   gaiden 书的路径（MP 版）仍可复用 `gAction.item_slot = ITEMSLOT_GAIDEN_BMAG1`
   构造；只想单独验证 EfxHpCost 时，也可以临时给 `gBattleHits[0].hp_cost`
   赋值。

---

## 8. 未完成 / 后续

| 项 | 说明 |
| --- | --- |
| 消费方 | 已接武器 HP 消耗（§10）；技能/法术版的 `BattleGenerateHitHpCost()` 仍未接 |
| 浮动伤害数字 | HP cost 的 `-N` 已移植（§4.9）；普通命中/吸血的伤害数字（kernel 的 `EfxMoji` 路径）还没接 |
| `MapAnimHpCost` | 已移植到 manim，见 §11 |
| `ForceAddBattleHpCost()` | 无调用方，暂不移植 |
| 无 C07 脚本的兜底 | 见 §6.1：缺 0x07 的脚本会跳过 cost，使 `gEfxHpCur` 长期偏高 |
| `Banim_C07` 的返回值/调用约定 | 目前返回 `bool`，与 FE6 的 `BAS_CMD` 表一致；本次不改 |

---

## 9. 实施现状

分两步落地：先接口 + banim 表现，再接第一个消费方（武器 HP 消耗，§10）。

| 文件 | 改动 |
| --- | --- |
| `include/battle.h` | `BattleHit::hp_cost`；`TryBattleHpCost()` / `AddBattleHpCost()` / `BattleHit_CalcWeaponHpCost()` / `CanUnitPayWeaponHpCost()` / `GetBattleUnitWeaponHpCost()` 原型；`gWeaponHpCostList[]` 声明 |
| `src/Core/BattleSys/HpCost.c`（新） | `TryBattleHpCost()` / `AddBattleHpCost()` / `BattleHit_CalcWeaponHpCost()` / `CanUnitPayWeaponHpCost()` / `GetBattleUnitWeaponHpCost()`（gaiden 槽返回 0） |
| `gameinfo/battlesys/hp-cost-data.c`（新，用户区） | `gWeaponHpCostList[0x100]`：iid → 每命中 HP（示例：Devil Axe = 20）；经 `src/reloc/Reloc.S` 的 `gpWeaponHpCostList` 单元格访问 |
| `src/Core/BattleSys/BattleHit.c` | `BattleGenerateHit()` 在伤害判定前调用 `BattleHit_CalcWeaponHpCost()` |
| `src/Core/BattleSys/BattleOrder.c` | `CheckCanContinueAttack()` 增加武器 HP 门槛（付不起就停轮；gaiden 槽走 MP，不参与） |
| `src/Common/menu/mapmenu.c` | 攻击命令与武器条目按 `CanUnitPayWeaponHpCost()` 隐藏 |
| `src/Common/banim/hacks/EfxHpCost.c`（新） | `NewEfxHpCost()` / `EfxHpCostExists()`；血条 + `SONG_75`，并触发飘字 |
| `src/Common/banim/hacks/EfxAnimNumber.c`（新） | `NewEfxAnimNumber()` / `EfxAnimNumberExists()`；数字拼装 + `BasCreate2()` 驱动 |
| `gamedata/animnumber/`（新） | `Img_EfxAnimNumber.png`（kernel 美术）与 `anim_number.s`（图片 incbin + `AnimScr_AnimNumber`） |
| `include/banim.h` | `NewEfxHpCost()` / `EfxHpCostExists()` 原型 |
| `src/Common/banim/C07/c07.c` | HpCost 段：`C07Handler_HpCost()` + `C07Handler_WaitHpCost()`，插在 Init 与 EkrSkill 之间 |
| `src/Common/banim/source/banim_ekrcmd.c` | `EfxGaugeStep_Get()` 把每轮拆成 cost / hit 两段，`EfxHpCostTarget()` / `EfxHpHitTarget()` 据此给出阶段目标 |

- `hp_cost` 跟着 `ClearBattleHits()` 的 `memset(gBattleHits, ...)` 一起清零；
  没有配置 HP 费用的武器时恒为 0，C07 的 HpCost 段第一帧就 `Proc_Break()`，
  不会拖慢动画。
- 未接：`BattleGenerateHitHpCost()`（技能/法术版）、`ForceAddBattleHpCost()`、
  浮动伤害数字（见 §8）。

验证：

- `make all` 通过，0 warning；
- `arm-none-eabi-nm fe6re.elf` 能看到 `TryBattleHpCost` / `AddBattleHpCost` /
  `BattleHit_CalcWeaponHpCost` / `gWeaponHpCostList` / `NewEfxHpCost` /
  `EfxHpCostExists` / `NewEfxAnimNumber` / `EfxAnimNumberExists` /
  `AnimScr_AnimNumber` / `Img_EfxAnimNumber` / `C07Handler_HpCost`；
- `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 无输出；
- 运行期验证（§7）尚未进行。

---

## 10. 武器 HP 消耗（第一个消费方）

### 10.1 配置

`gameinfo/battlesys/hp-cost-data.c`（`GAMEINFO_DATA`，用户区；内核经
`src/reloc/Reloc.S` 的 `gpWeaponHpCostList` 单元格访问）：

```c
const u8 gWeaponHpCostList[0x100] = {
	[IID_DEVILAXE] = 20,
};
```

- 按 **iid** 索引，未列出的武器免费；数值是**每命中**要付的 HP。
- 只对**背包武器**生效：同一个 iid 如果是通过 `ITEMSLOT_GAIDEN_*` 槽使出的
  （B.Mag 菜单、自动装备兜底），按 gaiden 规则只扣 MP，不扣 HP（见 10.2）。
- 示例条目对齐 kernel 的 `WeaponHpCostConfig`（Devil Axe = 20）；
  换成目标武器/数值即可，改成 0 就等于关闭。
- 表是 `const`，改完重新 `make all` 生效。

### 10.2 语义

- **按命中扣**：`BattleGenerateHit()` 在伤害判定之前调用
  `BattleHit_CalcWeaponHpCost()`，所以勇者武器、追击、反击各自按命中付费。
- **miss 也扣**：和 gaiden 的 MP 费用一致，费用在命中判定之前付。
- **付不起就不出手**：`CanUnitPayWeaponHpCost()`（即 `cost < 当前 HP`）同时挡在
  攻击菜单（`UnitActionMenu_Attack_Available()` / `UnitAttackItemMenu_Entry_Available()`）
  和 `CheckCanContinueAttack()` 里。HP 不够时该武器从攻击菜单消失；战斗中途
  付不起（勇者、追击）时本轮/追击停下，既不会白嫖攻击，也不会把自己扣死。
  门槛放在「每轮开打前」，和 gaiden 的 MP 检查同一位置。
- **兜底钳制**：`BattleHit_CalcWeaponHpCost()` 仍把费用钳到 `当前 HP - 1`，
  只给绕过门槛的路径（剧情战斗、强制攻击）兜底。
- **gaiden 书不扣 HP**：账面费用按**槽位**决定，而不是按 iid。
  `GetBattleUnitWeaponHpCost()` 在 `weapon_inventory_slot` 落在
  `ITEMSLOT_GAIDEN_*` 时直接返回 0，所以同一本书（甚至同一把铁剑）通过
  B.Mag 菜单/自动装备使出时只扣 MP；只有当它作为背包武器使用时才走 HP 表。
  这也意味着给某武器配 HP 费用不会影响它作为 gaiden 书的用途。
- **不占伤害**：`hp_cost` 单独记进 `gBattleHits[]`，不改 `BattleHit::damage`，
  所以伤害数字、吸血、devil 判定都不受影响。
- **战后写回**：扣的是 `BattleUnit::unit.hp` 副本，`BattleApplyUnitUpdates()` →
  `UpdateUnitFromBattle()` 会写回真单位。

### 10.3 表现

- banim：`ParseBattleHitToBanimCmd()` 先写「扣费后」的 HP 节点，C07 的
  `C07Handler_HpCost()` 播 `EfxHpCost`（血条 + `SONG_75` + 浮动 `-N` 数字）。
- 地图动画：每轮先扣 cost——血条下降 + `SONG_75`，然后才播技能图标与
  回合脚本（§11）。
- 无 C07 的 banim 脚本：不播血条下降，且这一份 cost 不会提交进
  `gEfxHpCur`，之后整条曲线会固定偏高同样的量（见 §6.1）。

### 10.4 与战斗预览的关系

`BattleGenerateSimulation()` 也会走这条路径（扣的是副本），预览的命中数
来自武器耐久与追击判定，不因 HP 费用变化；但实际战斗里 HP 见底时
`CheckCanContinueAttack()` 会提前停掉后续命中，所以低 HP 时预览可能偏乐观
（和 gaiden 的 MP 限制相同）。

---

## 11. manim 侧（地图动画）

地图动画的 HP 模型是 `gManimSt.actor[].hp_cur` + `hp_displayed_q4`
（`src/Common/manim/manim.c`），数据源同样是 `gBattleHits`。这次补了两处，
都在 `manim.c` 内，没有新增对外 API。

### 11.1 每轮先扣 HP cost

`ProcScr_BattleManim` 在命中断点之后、技能图标与回合脚本之前插了一段：

```c
PROC_REPEAT(Manim_NextHit),
PROC_CALL(Manim_RoundHpCostInit),
PROC_WHILE(Manim_RoundHpCostPending),
PROC_CALL(StartManimRoundSkillAnim),
PROC_WHILE(ManimSkillAnimExists),
PROC_CALL(Manim_HitAnim),
```

- `Manim_RoundHpCostInit()`：round 仍是 `hit_it - 1`，取
  `gBattleHits[round].hp_cost`；> 0 时置 `gManimSt.hp_bar_busy`、
  用 `ManimAnimateActorDamage(gManimSt.attacker_actor, cost)` 扣条、
  在攻击方位置播 `SONG_75`。
- `Manim_RoundHpCostPending()`：等 `hp_bar_busy` 被信息窗的
  `ManimInfoWindow_Loop()` 清掉——血条按原版的 1 HP/帧往下降。
- 一个 `s_manim_hp_cost_pending` 文件级标志区分「本轮没有 cost」和
  「上一轮残留的 busy」，cost 为 0 的回合同一帧通过，**不增加帧**。
- 没有信息窗的 manim（偷窃 / 再动，或 `CheckSpellAssocCombat() == 0`
  的武器）不碰血条，直接跳过。
- 顺序与 banim 的 C07 一致：cost → 技能图标 → 回合脚本。
- manim 没有浮动 `-N` 数字：那是 banim 的 `EfxAnimNumber` 一套，
  kernel 的 `MapAnimHpCost` 同样只有条。

### 11.2 吸血改为按 `hp_recover` 回复

`Manim_HitImpact()` 原来在 `BATTLE_HIT_ATTR_HPSTEAL` 时给攻击方加
`-hit_damage`。这只对「伤害即回复」的原版吸血武器成立；有了
`BattleHit::hp_recover` 之后改成按实际回复量：

```c
ManimAnimateActorDamage(attacker_actor, -(gManimSt.hit_it - 1)->hp_recover);
```

否则 HpDrain（30% 伤害）会按 100% 回血、满血吸血也会让条凭空上涨，
血条与真实 HP 脱节。`hp_recover` 由 `BattleGenerateHitEffects()` 填，
原版 Nosferatu 与 HpDrain 共用，`C07` 的 banim 也读同一字段。

### 11.3 MP 不涉及

manim 没有 MP 条（`struct ManimSt` 里没有 MP 字段），`mp_cost` /
`mp_recover` / `target_mp_cost` 只在 banim 表现，地图动画不处理。

### 11.4 自检

```sh
make all
arm-none-eabi-nm fe6re.elf | grep -E 'Manim_RoundHpCost(Init|Pending)'
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'     # 应无输出
```

运行期确认（带 HP 费用武器打一场，看条是否先掉 cost 再掉伤害）未做。

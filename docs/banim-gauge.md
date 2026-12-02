# Banim 血蓝条：每轮资源变化与当前值模型

> 状态：已实施，`make all` 通过（未做模拟器验证）。
> 范围：全屏战斗动画（banim）HP 条的数据来源，
> `src/Common/banim/source/banim_ekrcmd.c` 与 `banim_efxhpbar.c`。
> 相关：`docs/banim-hpbar.md`（条的美术与四层色）、`docs/banim-hpcost.md`
> （HP cost 的历史链路）、`docs/banim-palettes.md`。
> 地图动画（manim）的同类模型见 `src/Common/manim/manim.c`。

---

## 0. 结论摘要

1. 删除 `gEfxHpLut[22]`、`gEfxHpLutOff[2]`、`GetEfxHp()`、`EfxHpNodeValue()`。
2. 每侧只保留一个逻辑值 `gEfxHpCur[2]`；每轮从 `gBattleHits` 推导
   「先 cost、后 hit」两个阶段，动画逐点追赶，完成时提交当前值。
3. 与 manim 的 `hp_cur` + `hp_displayed_q4` 模型一致：没有预计算节点序列，
   只有「当前值 + 本阶段目标值」。
4. 数据源只剩 `gBattleHits`（含 `BattleHit` 的扩展字段）。

---

## 1. 背景：旧模型

旧实现（`ParseBattleHitToBanimCmd()`）在 banim 开始前把每轮的 HP 节点算好，
存进按 `(node, pos)` 编码的 `gEfxHpLut`：

```
node 0            = 战斗前 HP
每轮 cost         = 一个节点（仅攻击方、且 hp_cost > 0）
每轮 hit          = 一个节点（伤害 / 吸血 / 自伤）
gEfxHpLutOff[pos] = 当前消费到第几个节点
```

消费端（`EfxHpBar`、`EfxHpCost`、`GetEfxHpChangeType`）都通过
`GetEfxHp(off * 2 + pos)` 读取「当前 / 下一节点」。

问题：

- 同一份 HP 变化被存了两遍（`gBattleHits` 一份、`gEfxHpLut` 一份）；
- `gEfxHpLut` 只有 11 节点/侧，节点更多的长战斗会越界；
- 把 `GetEfxHp()` 改成按需计算后，每次调用都要重算。

---

## 2. 数据模型

### 2.1 每轮的资源变化：`EfxGaugeStep`

`EfxGaugeStep_Get(round, pos, &step)` 从 `gBattleHits[round]` 推导该侧本轮
的两段变化：

| 字段 | 含义 |
|---|---|
| `hp_cost` | 命中前支付的 HP（<= 0） |
| `hp_hit` | 命中本身的 HP 净变化 |
| `mp_cost` | 命中前支付的 MP（<= 0） |
| `mp_hit` | 命中本身的 MP 净变化 |
| `has_hp_cost` / `has_hp_hit` / `has_mp_cost` / `has_mp_hit` | 阶段是否存在 |

推导规则：

| 情况 | 攻击方 | 防守方 |
|---|---|---|
| miss | 无 hit | 无 hit |
| 普通命中 | 无 hit | `hp_hit = -damage` |
| devil | `hp_hit = -damage`（自伤） | 无 hit |
| HP steal | `hp_hit = +damage` | `hp_hit = -damage` |
| hp_cost | `hp_cost = -hp_cost`（miss 也付） | — |
| gaiden magic | `mp_cost = -mp_cost`（miss 也付） | — |
| MpSiphon | `mp_hit = +mp_recover` | — |
| ManaBurn | — | `mp_hit = -target_mp_cost` |

### 2.2 每侧逻辑当前值：`gEfxHpCur`

`EWRAM_DATA i16 gEfxHpCur[2]`：

- `ParseBattleHitToBanimCmd()` 把它初始化为战斗前 HP（`gEkrGaugeHp`）；
- promotion / refresh 提前返回时置 `0xFFF`，保持旧哨兵语义；
- 每个阶段动画完成时提交目标值，下一阶段从这里继续。

### 2.3 阶段目标

```c
bool EfxHpCostTarget(int pos, int round, int *target);
bool EfxHpHitTarget(int pos, int round, int *target);
```

- cost 目标 = `gEfxHpCur[pos] + hp_cost`，clamp 0；
- hit 目标 = `gEfxHpCur[pos] + hp_hit`，clamp 0；回复（正变化）cap 到
  `gBanimMaxHP[pos]`。

`round` 统一取 `anim->nextRoundId - 1`，与 C07 的当前轮一致。

---

## 3. 每轮流程

```
C07（攻击脚本开头）
  └─ C07Handler_HpCost()
       └─ NewEfxHpCost(anim)
            ├─ round = anim->nextRoundId - 1
            ├─ hpcur = gEfxHpCur[pos]
            ├─ hpend = EfxHpCostTarget(...)
            ├─ 每 4 帧 gEkrGaugeHp[pos]--
            └─ End: gEfxHpCur[pos] = hpend

命中效果（C04 / C08 / C1A ...）
  └─ StartBattleAnimHitEffects()
       ├─ val1 = gEfxHpCur[pos]
       ├─ val2 = EfxHpHitTarget(...)
       ├─ val1 != val2 → NewEfxHpBar()
       │    ├─ this = gEfxHpCur[pos]
       │    ├─ next = EfxHpHitTarget(...)
       │    ├─ 每 2 帧 gEkrGaugeHp[pos] ± 1
       │    └─ finished: gEfxHpCur[pos] = next
       └─ val1 == val2 → NewEfxNoDamage()（不再推进任何游标）

吸血（HP steal）
  └─ StartBattleAnimResireHitEffects()
       ├─ NewEfxHpBarResire()
       ├─ 先给回复侧涨（WaitOnCurrentSide 完成后提交 cur）
       └─ 再给另一侧降（DeclineToDeath 完成后提交 cur）
```

`GetEfxHpChangeType()`（音效）同样用：

```c
hp1 = gEfxHpCur[pos];
if (!EfxHpHitTarget(pos, round, &hp2))
	hp2 = hp1;
```

---

## 4. 与旧实现的对照

| 项 | 旧 | 新 |
|---|---|---|
| 每轮 HP 值 | `gEfxHpLut` 节点 | `gEfxHpCur` + 阶段 delta |
| 当前进度 | `gEfxHpLutOff[pos]` | `gEfxHpCur[pos]` |
| 读取接口 | `GetEfxHp(index)` | `EfxHpCostTarget` / `EfxHpHitTarget` |
| 节点上限 | 11 节点/侧 | 无上限 |
| miss | 不产生节点 | 无 hit 阶段 |
| 0 伤害命中 | 产生一个 0 变化节点，`EfxNoDamage` 推进 off | `has_hp_hit` 为真、值不变，无需推进 |
| promotion / refresh | `gEfxHpLut[0/1] = 0xFFFF` | `gEfxHpCur = 0xFFF` |

离线对照脚本覆盖：普通 / miss / devil / HP steal / cost / cost+miss / 多轮
混合，每侧 × target 映射，新旧节点序列一致。

---

## 5. 修改清单

| 文件 | 改动 |
|---|---|
| `src/Common/banim/source/banim_ekrbattle.c` | `gEfxHpLut` / `gEfxHpLutOff` → `gEfxHpCur` |
| `include/banim.h` | 删 `GetEfxHp`，加两个阶段目标函数 |
| `src/Common/banim/source/banim_ekrcmd.c` | 删节点函数；Parse 只构建 round 数据 + 初始化 cur |
| `src/Common/banim/source/banim_efxhpbar.c` | 四个 proc 改为 cur → target；删所有 `gEfxHpLutOff++` |
| `src/Common/banim/hacks/EfxHpCost.c` | cost 段用 `EfxHpCostTarget`，结束时提交 cur |
| `src/Common/banim/source/banim_ekrutils.c` | `val1/val2` 改为 cur + hit target |
| `src/Common/banim/source/banim_efxsound.c` | `GetEfxHpChangeType` 改为 cur + hit target |
| `src/Common/banim/source/banim_ekrmain.c` | 删除旧的 `gEfxHpLutOff` 重置 |

---

## 6. 验证

- `make all` 通过，`ROM fixed!`，无 warning；
- `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 无输出；
- 离线对照脚本（见 §4）全部一致；
- 按仓库约定未跑模拟器。

---

## 7. 已知假设与边界

1. `GetEfxHpChangeType()` 假设调用时 cost 已处理、hit 动画尚未完成：
   - 命中效果触发时 C07 已经跑过，成立；
   - 若某动画没有 C07 但带 hp_cost，判断会从「比较 cost」变成「比较 hit」。
2. `EfxHpCost` 的 `hpend == hpcur` 时跳过动画，不提交 cur；下一阶段仍从
   `gEfxHpCur` 继续。
3. MP 字段（`mp_cost` / `mp_hit`）目前只随结构带出，尚未被消费。

---

## 8. 后续：MP 条动画

MP 条可以复用同一模型：

- 每侧维护 `gEfxMpCur[2]`（战斗前 MP + 累计变化）；
- 起始 MP 需要从战斗结束值反推（`BattleUnit` 没有 `previous_mp`）：
  `start = final - Σ(mp 变化)`；
- 触发点：C07 的 `mp_cost` 段、命中效果的 `mp_hit`（MpSiphon / ManaBurn）；
- 显示值仍是 `gEkrGaugeMp`，`EkrGauge_Loop()` 的 `mp_changed` 会重建条。

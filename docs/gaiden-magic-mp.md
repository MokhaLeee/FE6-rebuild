# Gaiden Magic 法力值（MP）设计与改动记录

> 结论先说：gaiden magic 的费用从「HP 消耗」换成了独立的 **MP 池**，存在
> `Unit::mp`（原来的 `_pad_33` 空位）。上限 `GAIDEN_MAGIC_MP_MAX = 15`，每章开始
> 回满，**每次命中**扣一次；三种存档打包结构体的尺寸都没有变（SUS 我方用 4 bit、
> 敌/友军用 1 字节空位，SAV 读档直接回满）。
>
> 状态：已实现，`make all` 通过（0 warning、无 `__aeabi` 除法）。

## 1. 为什么要从 HP 换成 MP

原来的 `gGaidenWeaponCostList` 存的是 HP 消耗，规则是「HP 必须严格大于消耗」，
即施法不会致死。这套规则本身能跑，但有两个问题：

1. HP 是战斗系统的核心资源：吸血、治疗、伤害计算、战后结算都会和「施法扣 HP」
   纠缠，实现扣血时要改 `BattleHitExpa`、命中登记、战后写回，牵一发动全身；
2. 「HP 越低越不敢放魔法」和 FE6 的回复杖/回复地形叠在一起，数值很难调。

换成独立的 MP 后：

- 扣费只碰一个字节，战斗流程、伤害、治疗都不用动；
- MP 不参与任何战斗公式，平衡可以单独调；
- 费用表沿用原来的数值（Fire 2 / Thunder 3 / Flux 2 / Physic 5），
  只是语义从「HP/次」变成「MP/次」。

## 2. 设计决策

| 项 | 结论 | 原因 |
|---|---|---|
| 存储 | `Unit::mp`（0x33，原 `_pad_33`） | `struct Unit` 里唯一的整字节空位，结构体大小仍是 0x48 |
| 上限 | 15 | 方案 1：SUS 我方打包结构体只剩 4 bit 空位 |
| 回复 | 每章开始回满 | 和 HP「新章节满血」一致，不需要额外的战中回复逻辑 |
| 扣费时机 | 每次命中 | 对齐 cskillsys 的 `TryBattleHpCost()`；这样 `CheckCanContinueAttack()` 的检查才有意义 |
| 存档 | 方案 1（复用打包空位） | 三种 packed 结构体尺寸不变，旧 SAV 仍可读 |

考虑过但**没有**采用：

- **上限 20 / 30 + 给 `MsuPackedUnitAlly` 加 1 字节**：尺寸从 0x34 变成 0x36，
  旧 SUS 存档按新尺寸切块会错位（存档系统没有版本号校验）。
- **每次战斗扣一次**：实现更简单，但 `CheckCanContinueAttack()` 里的 MP 检查会
  退化成冗余，勇者书/追击的截断也失去意义。
- **再加一个 max 字段**：`_pad_33` 只有一个字节，上限用常量即可；以后要按职业/
  魔力派生时，把 `GAIDEN_MAGIC_MP_MAX` 换成一个 getter 即可。

## 3. 数据结构

```c
/* include/unit.h */
struct Unit {
    ...
    /* 32 */ u8 torch : 4;
             u8 _unused_32 : 4;
    /* 33 */ u8 mp;          /* 原 _pad_33 */
    /* 34 */ u16 skills[UNIT_DYNAMIC_SKILLS_COUNT];
    ...
};
```

```c
/* include/hacks/gaiden-magic.h */
#define GAIDEN_MAGIC_MP_MAX 15

extern u8 const gGaidenWeaponCostList[0x100];   /* 按 iid，单位是 MP/命中 */

int GetGaidenWeaponMpCost(struct Unit *unit, int item);
bool TryPayGaidenWeaponMpCost(struct Unit *unit, int item);

static inline bool IsGaidenMagicSlot(int slot)
{
    return slot >= ITEMSLOT_GAIDEN_BMAG1 && slot <= ITEMSLOT_GAIDEN_WMAG7;
}
```

- `GetGaidenWeaponMpCost()` 只查表，不看单位（和原来的 HP 版本一致，留给以后接
  减费技能）。
- `TryPayGaidenWeaponMpCost()` 是唯一的扣费入口：`mp < cost` 返回 false，
  否则扣掉并返回 true。
- `IsGaidenMagicSlot()` 统一了原来散在 `BattleOrder.c` / `BattleHit.c` 里的
  `slot >= ... && slot <= ...` 判断。

## 4. 一次施法的完整链路

1. **菜单可用性**：`CanUnitUseGaidenMagicNow()` 用
   `unit->mp < GetGaidenWeaponMpCost(unit, item)` 判不可用；刚好够可以放
   （HP 时代是 `<=`，因为施法不能致死）。
2. **选中书**：`gAction.item_slot = ITEMSLOT_GAIDEN_BMAG1 + id`，后续走
   `MapSelectInfo_Attack`，这一段没有变化。
3. **进战斗**：`InitBattleUnit()` → `InitBattleUnitVanilla()` 的
   `bu->unit = *unit` 是整结构体拷贝，`mp` 自动带进 `BattleUnit`，所以
   `unit_to_battle_hook()` **不需要**再补 mp。
4. **每个 hit 扣费**：`BattleGenerateHit()` 开头：

   ```c
   if (IsGaidenMagicSlot(attacker->weapon_inventory_slot) &&
       !TryPayGaidenWeaponMpCost(&attacker->unit, attacker->weapon)) {
       gBattleHitIt->info |= BATTLE_HIT_INFO_FINISHES;
       gBattleHitIt++;
       return TRUE;
   }
   ```

   付不起时这一 hit 不产生，标 `FINISHES` 结束这次交锋（cskillsys 的 HP 版本
   也是同样的失败路径）。
5. **每轮前的门槛**：`CheckCanContinueAttack()` 在
   `BattleGenerateRoundHits()` 入口和每个 brave hit 之后调用，
   `mp < cost` 就跳过/结束这一轮。勇者书、追击因此在 MP 不够时提前中断。
6. **战后写回**：扣的是 `BattleUnit::unit.mp`（战斗副本），
   `BattleApplyUnitUpdates()` → `UpdateUnitFromBattle()` →
   `battle_to_unit_hook()` 里 `unit->mp = bu->unit.mp;` 写回真单位。
   `UpdateUnitFromBattleVanilla()` 是逐字段白名单（level/exp/hp/flags/items/
   wexp），不会碰 `mp`，这就是为什么写回侧必须显式补一行、而进入侧不用。

## 5. 回满时机

| 场景 | 位置 | 行为 |
|---|---|---|
| 新建单位（含增援、敌方） | `CreateUnit()` | `unit->mp = GAIDEN_MAGIC_MP_MAX` |
| 跨章存活的我方单位 | `CleanupUnitsBeforeChapter()` → `unit_cleanup_hooks()` | 同上 |
| 读章节存档（SAV） | `unpack_msa_unit()` | 直接回满（SAV 本来就不存当前 HP，读档满血） |
| 读中断存档（SUS） | `unpack_msu_unit_ally()` / `unpack_msu_unit_ai()` | 保留存档里的值 |

`CleanupUnitsBeforeChapter()` 在 `GC_InitNextChapter()`（进入下一章）和
`GC_InitTrialChapter()` 时调用，是「每章回满」的落点。

## 6. 存档格式

单位不是整块写存档，而是三个 packed 结构体逐字段打包：

| 格式 | 结构体 | 尺寸 | MP 的放法 |
|---|---|---|---|
| SAV（章节存档） | `MsaPackedUnit` | 0x30 | **不存**，`unpack_msa_unit()` 回满 |
| SUS 我方 | `MsuPackedUnitAlly` | 0x34 | `mp : 4`（复用原来的 `unused_27 : 4`） |
| SUS 敌/友军 | `MsuPackedUnitAI` | 0x3C | `mp`（复用 `_pad_3A[0]`，`_pad_3B[1]` 补位） |

```c
/* EmsFuncs.c */
struct MsuPackedUnitAlly {
    ...
    /* 2B */ u8 torch : 4;
    /* 2B */ u8 mp : 4;
    ...
};

struct MsuPackedUnitAI {
    ...
    /* 32 */ u16 skills[4];
    /* 3A */ u8 mp;
    /* 3B */ u8 _pad_3B[1];
};
```

- 两个 `_Static_assert(sizeof(...) == ...)` 都仍然通过，说明打包尺寸没变，
  SAV/SUS 的 chunk 大小（`UNIT_SAVE_AMOUNT_* * sizeof(...)`）也不变。
- 旧 SUS 存档里这几个位置原本是未初始化内存：敌方读出来会 clamp 到
  `GAIDEN_MAGIC_MP_MAX`，我方按 4 bit 解释成 0–15。旧 SAV 读档直接回满，
  不受影响。

## 7. 改动清单

| 文件 | 改动 |
|---|---|
| `include/unit.h` | `_pad_33` → `u8 mp` |
| `include/hacks/gaiden-magic.h` | `GAIDEN_MAGIC_MP_MAX`、`IsGaidenMagicSlot()`、`GetGaidenWeaponMpCost()`、`TryPayGaidenWeaponMpCost()` |
| `src/Core/GaidenMagic/gaiden-magic.c` | HP 费用函数改名、扣费函数、`CanUnitUseGaidenMagicNow()` 改判 MP |
| `src/Core/GaidenMagic/gaiden-magic-data.c` | 费用表注释改为 MP/命中 |
| `src/Core/BattleSys/BattleHit.c` | `BattleGenerateHit()` 开头逐 hit 扣 MP，付不起则结束 |
| `src/Core/BattleSys/BattleOrder.c` | `CheckCanContinueAttack()` 改判 `mp < cost`，用 `IsGaidenMagicSlot()` |
| `src/Core/UnitHooks/BattleUnit.c` | `battle_to_unit_hook()` 写回 `unit->mp` |
| `src/Core/UnitHooks/source/unit.c` | `CreateUnit()` 置满 |
| `src/Core/UnitHooks/CleanupUnits.c` | `unit_cleanup_hooks()` 每章置满 |
| `src/Core/SaveData/modular-save/EmsFuncs.c` | SAV 读档回满；SUS 我方/AI 打包与解包、clamp |
| `src/Core/GaidenMagic/gaiden-magic-menu.c` | B.Mag 列表右列显示每击 MP 消耗 |
| `src/Core/GaidenMagic/README.md` | §3.2/§3.4 改 MP，新增 §3.5「法力值（MP）」 |

## 8. 验证

- `make all`（`DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM`）通过，
  0 warning；
- `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 无输出；
- `GetGaidenWeaponMpCost` / `TryPayGaidenWeaponMpCost` 已链接进 `fe6re.elf`；
- 三个 packed 结构体的 `_Static_assert` 在编译期通过（尺寸未变）。

没有跑 `tools/emu`（按仓库约定需要用户同意）。运行期还需要确认的点：

- B.Mag 列表右列的消耗数字和实际扣费一致；
- 低 MP 时勇者书/追击确实少打；
- 章节切换、SAV/SUS 读档后 MP 符合预期。

## 9. 已知限制 / 后续

- **状态栏还没有显示 MP**：目前只有 B.Mag 列表右列显示每击消耗。mss 的候选方案
  是放到 page 1 左栏 B.Mag 段的标题（`B.Mag 12/15`），见
  `src/Core/Statscreen/modern-screen/README.md`。
- **上限固定 15**：没有按职业/魔力派生，也没有战中回复。要改只需把
  `GAIDEN_MAGIC_MP_MAX` 换成 getter，再决定是否加回复 hook。
- **W.Mag 未接**：以后接杖菜单时，`TryPayGaidenWeaponMpCost()` 对 staff 槽同样适用，
  只需要在杖的使用路径里加扣费。
- **扣费在命中判定之前**：施法未命中也扣 MP（和 cskillsys 一致）；如果希望
  「miss 不扣」，把扣费挪到 `BattleGenerateHitAttributes()` 之后即可。
- **和武器 HP 消耗互不干扰**：同一本书（或同一个 iid）如果作为**背包武器**使用，
  走的是武器 HP 消耗表（`docs/banim-hpcost.md` §10），扣 HP 不扣 MP；
  只有通过 `ITEMSLOT_GAIDEN_*` 槽使出的才走这里。判定看槽位，不看 iid。
- 旧 SUS 存档的 MP 是随机值（见 §6），测试时最好从新存档开始。

## 10. 修改过程

按实际顺序记一遍，方便以后 review：

1. **读 cskillsys**：确认 `CheckCanContinueAttack()` 里的 HP 检查是逐轮门槛，
   `BattleGenerateHit()` 里的 `TryBattleHpCost()` 是逐 hit 扣费；HP 费用由
   `GetGaidenWeaponHpCost()` 查表。
2. **看 `struct Unit`**：`_pad_33` 是唯一空闲字节；`ClearUnit()` 是 memset、
   `InitBattleUnitVanilla()` 是整结构体拷贝、`UpdateUnitFromBattleVanilla()` 是
   字段白名单——由此决定「进入侧不用改、写回侧补一行」。
3. **盘点存档**：`gMsaChunk`（SAV）和 `gMsuChunk`（SUS）逐字段打包；只有
   `MsuPackedUnitAlly` 没有整字节空位，于是定下「上限 15 + 4 bit」的方案 1。
4. **改列表层**：费用函数改名、加扣费入口、可用性改判 MP。
5. **改战斗**：`BattleHit.c` 逐 hit 扣、`BattleOrder.c` 逐轮门槛、
   `BattleUnit.c` 写回。
6. **改初始化**：`CreateUnit()`、`unit_cleanup_hooks()`、`unpack_msa_unit()`。
7. **改存档**：`MsuPackedUnitAlly::mp:4`、`MsuPackedUnitAI::mp`，保留 `_pad_` 补位。
8. **改菜单**：B.Mag 列表右列画 `GetGaidenWeaponMpCost()`（0 留空）。
9. **构建验证**：`make all`、warning、`__aeabi` 除法、`nm` 符号。
10. **补文档**：gaiden README 的 §3.5，以及这份文档。

设计上唯一一次返工是：一开始想直接沿用 HP 的 `<=` 判断，后来改成
`mp < cost`——MP 花光不致命，刚好够就应该能放。

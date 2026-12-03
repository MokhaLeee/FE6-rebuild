# Gaiden Magic 法力值（MP）设计与改动记录

> 结论先说：gaiden magic 的费用从「HP 消耗」换成了独立的 **MP 池**，存在
> `Unit::mp`（原来的 `_pad_33` 空位）。每章开始回满，**每次命中**扣一次。
>
> 2026-11-30 更新：上限改为按职业/角色派生：职业上限放在独立的
> `gClassMaxMpConfigTable[jid].mp`（`gameinfo/lvup/class-max-mp.c`），角色修正放在
> `gUnitMaxStatusConfigTable[pid].mp`，由 `GetUnitMaxStatusMp()` 夹到
> `UNIT_MP_MAX`。MP 只是法力池上限，没有成长。
>
> 2026-12-01 更新：`UNIT_MP_MAX` 从 15 放到 99，`MsuPackedUnitAlly::mp` 由 4 bit
> 改成整字节（记录 0x34 → 0x38），职业上限表整体 ×2（最高 30）。代价是旧 SUS
> 中断存档不能再用：存档系统没有版本号校验，会按新步长错位解析，清一次即可。
>
> 2026-12-01 更新：新增战中回复。每个阵营 phase 开始时，
> `TickActiveFactionTurnAndListStatusHeals()` 对当前阵营的每个场上单位调用
> `RecoverUnitMp()`，用 `GetUnitMpRecovery()`（职业表
> `gClassMpRecoveryConfigTable[jid].mp`）回 MP，并 clamp 到上限。因此每个
> 单位每 turn 回一次。
>
> 状态：已实现，`make all` 通过（0 warning、无 `__aeabi` 除法）。

## 1. 为什么要从 HP 换成 MP

原来的 `gGaidenWeaponCostList` 存的是 HP 消耗，规则是「HP 必须严格大于消耗」，
即施法不会致死。这套规则本身能跑，但有两个问题：

1. HP 是战斗系统的核心资源：吸血、治疗、伤害计算、战后结算都会和「施法扣 HP」
   纠缠，实现扣血时要改 `BattleHit`、命中登记、战后写回，牵一发动全身；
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
| 上限 | `gClassMaxMpConfigTable[jid].mp` + 角色修正，夹 0..99 | 按职业/角色派生；99 是状态栏两位数字的上限；MP 没有成长 |
| 回复 | 每章开始回满 | 和 HP「新章节满血」一致，不需要额外的战中回复逻辑 |
| 扣费时机 | 每次命中 | 对齐 cskillsys 的 `TryBattleHpCost()`；这样 `CheckCanContinueAttack()` 的检查才有意义 |
| 存档 | 方案 2（给我方 SUS 记录加 1 字节） | 4 bit 只够放 0..15，放开上限必须扩宽记录；敌方记录本来就是整字节 |

> 备忘：2026-11-30 曾定过方案 1（我方 SUS 记录继续用 4 bit、上限压到 15），理由是
> 「加 1 字节会让旧 SUS 存档按新尺寸切块错位，而存档系统没有版本号校验」；
> 2026-12-01 改成方案 2，接受了「中断存档清一次」这个代价。细节见 §6。

考虑过但**没有**采用：

- **每次战斗扣一次**：实现更简单，但 `CheckCanContinueAttack()` 里的 MP 检查会
  退化成冗余，勇者书/追击的截断也失去意义。
- **继续用固定常量做上限**：现在上限由 `gClassMaxMpConfigTable[jid].mp` + 角色修正
  派生的 `GetUnitMaxStatusMp()` 给出，`UNIT_MP_MAX`（99）只作最后的安全钳。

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
/* include/unit.h */
int GetUnitMaxStatusMp(struct Unit *unit);   /* 职业 + 角色修正，夹 0..99 */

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
| 新建单位（含增援、敌方） | `CreateUnit()` | `unit->mp = GetUnitMaxStatusMp(unit)` |
| 跨章存活的我方单位 | `CleanupUnitsBeforeChapter()` → `unit_cleanup_hooks()` | 同上 |
| 读章节存档（SAV） | `unpack_msa_unit()` | 直接回满（SAV 本来就不存当前 HP，读档满血） |
| 读中断存档（SUS） | `unpack_msu_unit_ally()` / `unpack_msu_unit_ai()` | 保留存档里的值，并按当前上限 clamp |
| 战场每阵营 phase 开始 | `TickActiveFactionTurnAndListStatusHeals()` | `RecoverUnitMp()` 按职业表给该阵营每个单位回 MP |

`CleanupUnitsBeforeChapter()` 在 `GC_InitNextChapter()`（进入下一章）和
`GC_InitTrialChapter()` 时调用，是「每章回满」的落点。

## 6. 存档格式

单位不是整块写存档，而是三个 packed 结构体逐字段打包：

| 格式 | 结构体 | 尺寸 | MP 的放法 |
|---|---|---|---|
| SAV（章节存档） | `MsaPackedUnit` | 0x30 | **不存**，`unpack_msa_unit()` 回满 |
| SUS 我方 | `MsuPackedUnitAlly` | 0x38 | `mp`（整字节，0x34；0x35..0x37 补位） |
| SUS 敌/友军 | `MsuPackedUnitAI` | 0x3C | `mp`（复用 `_pad_3A[0]`，`_pad_3B[1]` 补位） |

```c
/* EmsFuncs.c */
struct MsuPackedUnitAlly {
    ...
    /* 2B */ u8 torch : 4;
    /* 2B */ u8 _pad_2B : 4;
    /* 2C */ u16 skills[4];
    /* 34 */ u8 mp;
    /* 35 */ u8 _pad_35[3];
    /* 38 */
};

struct MsuPackedUnitAI {
    ...
    /* 32 */ u16 skills[4];
    /* 3A */ u8 mp;
    /* 3B */ u8 _pad_3B[1];
};
```

- 我方记录的 `_Static_assert` 是 0x38，`MsuPackedUnitAI` 仍是 0x3C；两份记录现在
  都用整字节存 MP，和 `UNIT_MP_MAX`（99）不冲突。
- SUS chunk 总长 8101 → 8283 字节（顺手删掉了表里重复的 `struct Action` 项）。4K 分
  块写要求每个 chunk 完整落在 4K 块内，而 SUS 槽 [0x100, 0x2C00) 切出的三块是
  **4096 / 4096 / 2816**，所以 `gMsuChunk` 重排成「PlaySt, PidStats, 我方单位 /
  敌军, 友军, 陷阱, 补给品 / 章节统计, 章节 flag, 永久 flag, Action」：三块实际用
  0xFE0 / 0xFD8 / 0xA3，最后一块离槽尾还有 0xA5D。`ems_write_loop()` 和
  `ems_read_loop()` 现在带槽大小参数并断言每块不越过槽尾 —— 顺序排错会在开发时
  当场 hang，而不是静默写进下一个槽。
- SAV（`MsaPackedUnit`）没变，仍不存 MP；`gMsaChunk` 尺寸不受影响。
- 读档时仍按 `GetUnitMaxStatusMp()` clamp，超出上限的值会被压回去。
- 旧 SUS 存档不能再读：记录步长 0x34 → 0x38、chunk 顺序也重排了，而存档系统没有
  版本号校验，会按新布局错位解析，表现为单位数据错乱。中断存档清一次即可；SAV
  不受影响。

## 7. 改动清单

| 文件 | 改动 |
|---|---|
| `include/unit.h` | `_pad_33` → `u8 mp`; `ClassMaxMpConfig`; `UnitMaxStatusConfig::mp`; `UNIT_MP_CAP()` 与 getter 声明；`UNIT_MP_MAX` 15 → 99；2026-12-01 增加 `ClassMpRecoveryConfig` / `GetUnitMpRecovery()` / `RecoverUnitMp()` |
| `src/reloc/Reloc.S` | `gpClassMaxMpConfigTable` 指针单元格；`gpClassMpRecoveryConfigTable` 指针单元格 |
| `gameinfo/lvup/class-max-mp.c` | 每个职业的 MP 上限（2026-12-01 整体 ×2，最高 30） |
| `gameinfo/lvup/class-mp-recovery.c` | 每个职业每回合的 MP 回复量（2026-12-01 新增） |
| `include/hacks/gaiden-magic.h` | `IsGaidenMagicSlot()`、`GetGaidenWeaponMpCost()`、`TryPayGaidenWeaponMpCost()`；去掉固定上限宏 |
| `src/Core/UnitHooks/UnitMaxStatus.c` | 新增 `GetUnitMaxStatusMp()` |
| `src/Core/UnitHooks/StatusGetter.c` | 新增 `GetUnitMaxMp()` / `GetUnitCurrentMp()` / `GetUnitMpRecovery()` |
| `src/Core/UnitHooks/MpRecovery.c` | 新增 `RecoverUnitMp()`（每阵营 phase 按职业表回 MP） |
| `src/Core/Debuff/StatusTick.c` | `TickActiveFactionTurnAndListStatusHeals()` 里对当前阵营单位调用 `RecoverUnitMp()` |
| `src/Core/GaidenMagic/gaiden-magic.c` | HP 费用函数改名、扣费函数、`CanUnitUseGaidenMagicNow()` 改判 MP |
| `src/Core/GaidenMagic/gaiden-magic.c` | 列表层实现 |
| `gameinfo/gaidensys/gaiden-magic-data.c` | 两张表（`GAMEINFO_DATA` + reloc）；费用表单位为 MP/命中 |
| `src/Core/BattleSys/BattleHit.c` | `BattleGenerateHit()` 开头逐 hit 扣 MP，付不起则结束 |
| `src/Core/BattleSys/BattleOrder.c` | `CheckCanContinueAttack()` 改判 `mp < cost`，用 `IsGaidenMagicSlot()` |
| `src/Core/UnitHooks/BattleUnit.c` | `battle_to_unit_hook()` 写回 `unit->mp` |
| `src/Core/UnitHooks/source/unit.c` | `CreateUnit()` 按上限置满 |
| `src/Core/UnitHooks/CleanupUnits.c` | `unit_cleanup_hooks()` 每章按上限置满 |
| `gameinfo/lvup/maxstatus.c` | 角色修正 `.mp`（Lilina +5） |
| `src/Core/SaveData/modular-save/EmsFuncs.c` | SAV 读档回满；SUS 我方 `u8 mp`（0x38 记录）、AI clamp；打包前 memset 清零补位 |
| `src/Core/GaidenMagic/gaiden-magic-menu.c` | B.Mag 列表右列显示每击 MP 消耗 |
| `src/Core/Statscreen/modern-screen/draw-pages.c` | DUAL 页显示 `MP 当前/上限` |
| `gameinfo/misc/iinfo.c` | 新增 `[IID_MANAPOTION]`（MP 回复药，3 次/瓶） |
| `texts/misc/item_mp.txt` | 药的名称/说明/使用说明（`MSG_ITEM_MANAPOTION*`） |
| `src/Common/item-sys/source/itemuse.c` | `CanUnitUseMpItem()`、`CanUnitUseItem()` / `GetUnitItemCantUseMsg()` 的 MP 药分支 |
| `src/Common/item-sys/source/itemaction.c` | `DoItemMpRecoverAction()`：扣一次耐久 + `StartMapMpAnim()` |
| `src/Core/GaidenMagic/README.md` | §3.2/§3.4 改 MP，§3.5「法力值（MP）」 |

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

- **状态栏已显示 MP**：现代状态栏 DUAL 页左栏 `MP 当前/上限`，用
  `GetUnitCurrentMp()` / `GetUnitMaxMp()`；帮助框也有 MP 条目。
- **有战中回复**：每个阵营 phase 开始时，`TickActiveFactionTurnAndListStatusHeals()`
  对当前阵营的每个场上单位调用 `RecoverUnitMp()`；回复量由职业表
  `gClassMpRecoveryConfigTable[jid].mp` 决定，角色/技能修正可后续加进
  `GetUnitMpRecovery()`。职业没有表项则不回复。
- **W.Mag 未接**：以后接杖菜单时，`TryPayGaidenWeaponMpCost()` 对 staff 槽同样适用，
  只需要在杖的使用路径里加扣费。
- **扣费在命中判定之前**：施法未命中也扣 MP（和 cskillsys 一致）；如果希望
  「miss 不扣」，把扣费挪到 `BattleGenerateHitAttributes()` 之后即可。
- **和武器 HP 消耗互不干扰**：同一本书（或同一个 iid）如果作为**背包武器**使用，
  走的是武器 HP 消耗表（`docs/banim-hpcost.md` §10），扣 HP 不扣 MP；
  只有通过 `ITEMSLOT_GAIDEN_*` 槽使出的才走这里。判定看槽位，不看 iid。
- 旧 SAV 存档仍可读；旧 SUS 中断存档不行（记录步长 0x34 → 0x38，且没有版本号校验）。
- MP 上限实际由职业表给出（现在最高 30），`UNIT_MP_MAX`（99）只是安全钳；再往上
  要同时改状态栏的两位数字布局。

## 10. 修改过程

按实际顺序记一遍，方便以后 review。以下是 2026-11 初次把 HP 费用改成 MP 时的过程；
MP 上限后来改为按职业/角色派生，以本文顶部说明和 §2/§6 的当前状态为准。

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

---

## 11. MP 回复药（mana potion）

> 2026-12-03 新增，`make all` 通过（未做模拟器验证）。

第一个按 iid 定义的用户道具：**MP potion**（`IID_MANAPOTION`，3 次/瓶，
每次回 10 MP）。

### 11.1 数据

| 项 | 值 |
|---|---|
| iid | `IID_MANAPOTION = 0x80`（`include/constants/iids.h`） |
| 定义 | `gameinfo/misc/iinfo.c` 的 `[IID_MANAPOTION]` |
| 文本 | `texts/misc/item_mp.txt`：`MSG_ITEM_MANAPOTION` / `_DESC` / `_USE` |
| 图标 | 暂时借用纯水的瓶子 `ICON_ITEM_PUREWATER` |
| 次数 / 单价 | 3 次；`cost_per_use = 100`（总价 300） |
| `item_effect` | 新值 `ITEM_EFFECT_2A` |

iid 0x80 为什么安全：FE6 的 id 只到 0x7F，但 `ITEM_IID()` 按 0xFF 取低字节，
按 iid 索引的表（`gWeaponHpCostList` / `gGaidenWeaponCostList` / 技能表等）
都是 0x100 项。`IInfoTable` 多一项长到 0x81 项，`MAX_IIDS` 跟着变成 0x81
（该宏没有别处使用）。

### 11.2 可用性与行动

- `CanUnitUseItem()`：`IID_MANAPOTION` → `CanUnitUseMpItem()`，MP 满时返回
  false，物品菜单的「使う」一项灰显、按下给提示（和满血时的伤药一致）。
- `GetUnitItemCantUseMsg()`：MP 满时与伤药同一条提示 `MSG_C3C`。
- `DoItemAction()`：`IID_MANAPOTION` → `DoItemMpRecoverAction(proc)`：

  ```c
  struct Unit *unit = GetUnit(gAction.instigator);

  UnitUpdateUsedItem(unit, gAction.item_slot);   /* 先扣一次耐久 */
  StartMapMpAnim(proc, unit, MANA_POTION_MP);    /* 锁住行动 proc，放完再继续 */
  ```

  `StartMapMpAnim()` 是 `MpAnim.c` 的地图 MP 回复动画（蓝色条 + MP 数字 +
  纯水特效）。它用 `SpawnProcLocking` 挂在行动 proc 下，所以不需要走
  `BeginBattleAnimations()` 那套：没有 `gManimSt`、不需要给道具配 spell
  assoc，也不需要用 `BattleInitItemEffect()` 造战斗上下文。MP 池由动画的条
  逐点写入（`map_mp_effect_loop()`），不是开场直接跳到新值。

### 11.3 获取

还没有放进任何商店或章节宝箱。**测试章节**配了两个试药角色，配置都在
`TestLevelCap_SetupBattle()` 里：

| 角色 | 配置 | 用途 |
|---|---|---|
| Roy（`PID_ROY`，20 MP 上限） | 背包空位放 1 瓶；MP 压到 5/20 | 最简单的恢复测试 |
| Lilina（`JID_MAGE`，27 MP 上限） | 背包放 1 瓶；MP 压到 6/27；B.Mag 只有 Fire（2 MP/击） | 完整循环：B.Mag 花 MP → 喝药回 10 |

Lilina 在 `UnitInfo_TestLevel_Blue` 里放在 (8,8)，Test Battle 进图即可选。
要进店只需在 `gameinfo/chapterinfo/chapter_shops.c` 对应的 `ShopItems_*`
表里加一行 `IID_MANAPOTION`。

注意事件设置完 MP 后，回合开始还有一次职业回复（Mage +3、Roy +2），所以
进图时实际是 Lilina 9/27、Roy 7/20，不影响看「回 10 点」。

### 11.4 AI

暂不让 AI 使用：`ai_action.c` 的物品使用判断只认 Vulnerary / Elixir，
`ITEM_EFFECT_2A` 也不会让 AI 单位被打上 `AI_UNIT_FLAG_HEALER`。

### 11.5 自检

```sh
make all
arm-none-eabi-nm fe6re.elf | grep -E 'DoItemMpRecoverAction|CanUnitUseMpItem'
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'   # 应无输出
```

运行期（未做）：测试章节里让 Roy 使用 MP potion，确认蓝色条从当前值回
10 点、MP 数字同步、耐久 -1；MP 满时「使う」灰显。

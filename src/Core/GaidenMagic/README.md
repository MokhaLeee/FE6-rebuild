# GaidenMagic 背包外魔法

移植自 fe8u cskillsys 的 gaiden magic。核心思想：把**不占背包栏**的魔法书
塞进 `BattleUnit` 的 weapon slot 号空间，让战斗与杖的两条既有流程原样复用，
只在「由 slot 取 item」这一个入口做重定向。

本目录放**列表层**和 B.Mag 菜单（`gaiden-magic-menu.c`）。slot 解析、射程等
消费方分散在各自模块，契约见下文各节。

## 1. 现状

| 部分 | 状态 | 位置 |
|---|---|---|
| 列表层（表 / 缓存 / 可用性） | 已实现 | `gaiden-magic.c`、`gameinfo/gaidensys/gaiden-magic-data.c` |
| slot 解析 | 已实现 | `src/Core/BattleSys/BattleWeapon.c` |
| 自动装备兜底 | 已实现 | `src/Common/item-sys/source/item.c` |
| `UpdateEquipInfoWindow` | 已实现 | `src/Common/map/bmfx.c` |
| 全局范围显示 | 已实现 | `range-getter.c`、`range-display.c`、`commandflags.c` |
| `GetUnitUseBits` | 已实现 | `src/Core/UnitHooks/source/unit.c` |
| B.Mag 顶层命令 | 已实现，见 §7 | `src/Core/GaidenMagic/gaiden-magic-menu.c`，`unitmenu.c` 挂一行 |
| MP 消耗 | 已实现，见 §3.5 | `gaiden-magic.c`、`BattleHit.c`、`BattleOrder.c` |
| MP 每回合回复 | 已实现，见 §3.5 | `src/Core/UnitHooks/MpRecovery.c`、`gameinfo/lvup/class-mp-recovery.c` |
| W.Mag 菜单 | 未实现 | — |
| AI 使用 | 未实现 | — |
| `gGaidenChaxConfigs` ext 表 | 未实现 | — |

对外 API 见 `include/hacks/gaiden-magic.h`（列表层）与
`include/hacks/gaiden-magic-menu.h`（B.Mag 菜单）。

## 2. slot 编号

```c
ITEMSLOT_INV0..ITEMSLOT_INV4   0..4    背包
ITEMSLOT_OVERFLOW              5       溢出物品
ITEMSLOT_ARENA_PLAYER          6       斗技场
ITEMSLOT_ARENA_OPPONENT        7
ITEMSLOT_BALLISTA              8       弩车
ITEMSLOT_GAIDEN_BMAG1..7       9..15   黑魔法
ITEMSLOT_GAIDEN_WMAG1..7       16..22  白魔法
```

**9 以后没有任何东西存放在 `Unit::items[]` 里**，必须走
`GetItemFromSlot()`，不能直接索引。

## 3. 列表层

### 3.1 `struct GaidenMagicList`

```c
struct GaidenMagicList {
	struct {
		const struct PInfo *pinfo;
		const struct JInfo *jinfo;
		i8 level;
		i8 uid;
	} sign;

	u8 bmag_cnt;
	u8 bmags[GAIDEN_MAGIC_LIST_LEN];
	u8 wmag_cnt;
	u8 wmags[GAIDEN_MAGIC_LIST_LEN];
};
```

- 全局只有一个实例（`static`，放 EWRAM），`GetGaidenMagicList()` 返回它；
- `sign` 是缓存签名，`pinfo` / `jinfo` / `level` / `id` 任一变化即重建，
  所以换人、升级、转职、复用单位槽都不需要手动通知；
- 列表**不落存档**：每次从表重算，天然与存档兼容；
- `uid` 必须是 `i8`。`Unit::id` 是 `i8`，存成 `u8` 会让 `id` 第 7 位为 1
  的单位（友军 / 敌军）永远比不相等，缓存永久失效。

### 3.2 两张表

```c
struct GaidenPinfoConfigEnt { u8 level; u8 iid; };
struct GaidenPinfoConfig    { const struct GaidenPinfoConfigEnt *ent; };

extern struct GaidenPinfoConfig const gGaidenPinfoConfigList[0x100];
extern struct GaidenPinfoConfig const *const gpGaidenPinfoConfigList;

extern u8 const gGaidenWeaponCostList[0x100];
extern u8 const *const gpGaidenWeaponCostList;
```

- 两张表本体在 `gameinfo/gaidensys/gaiden-magic-data.c`，放在用户数据区
  （`GAMEINFO_DATA`），通过 `src/reloc/Reloc.S` 的 `gpGaiden*` 单元格访问——
  和 `gWeaponHpCostList` / `gClassMaxMpConfigTable` 同一套「reloc + 数据表」
  做法，表可以整体搬动/扩容而不用动内核代码。**读表一律走 `gp*`，不要直接引用
  数组符号**，否则就把表焊死在编译期地址上。
- `gGaidenPinfoConfigList`：按 `pinfo->id` 索引，每项是一个 `{level, iid}`
  数组，`iid == IID_NONE` 终止；只有 `unit->level >= level` 才生效；
- `gGaidenWeaponCostList`：按 iid 索引的 MP 消耗（每次命中），未配置即 0（免费）。

表的顺序就是槽位顺序，重复条目在装载时按顺序去重。

> cskillsys 用 256 字节位图 + 两遍倒序扫描来做去重和「高级魔法优先」。
> 这里改成单遍顺序遍历 + 最多 7 次线性查重：省掉 256 字节栈，且表顺序
> 直接等于槽位顺序，比「按 iid 倒序」更符合配置者的直觉。

### 3.3 分类

| 列表 | 判据 |
|---|---|
| B.Mag | `GetItemAttributes(iid) & ITEM_ATTR_WEAPON`，`CONFIG_GAIDEN_MAGIC_MUST_BE_MAGIC` 为真时还要 `ITEM_ATTR_MAGIC` |
| W.Mag | `GetItemKind(iid) == ITEM_KIND_STAFF` |

**B 与 W 互斥**：一本书只会进其中一个列表。`GetGaidenMagicAutoEquipSlot()`
只遍历 bmags 也正因为 wmags 里全是杖，不能当武器自动装备。

菜单层**不再二次过滤**：B.Mag 菜单原样显示 `bmags`。是否把普通武器纳入列表由
`CONFIG_GAIDEN_MAGIC_MUST_BE_MAGIC` 决定（为 0 时铁剑也会出现在菜单里；调试表的
Roy 就是这种用例）。菜单自己再筛一遍会让配置允许的列表变成空菜单。

### 3.4 可用性两层

```c
bool CanUnitUseGaidenMagic(struct Unit *unit, int item);      /* 静态：rank */
bool CanUnitUseGaidenMagicNow(struct Unit *unit, int item);   /* + 封印 + MP */
```

`CONFIG_GAIDEN_MAGIC_REQUIRES_WRANK` 为 0（默认）时，`CanUnitUseGaidenMagic()`
恒真，即「不检查武器等级」；这与 cskillsys 的默认一致。

`CanUnitUseGaidenMagicNow()` 的 MP 判断用 `unit->mp < cost`，刚好够可以放
（和 HP 时代的 `<=` 不同）。每个 hit 在 `BattleGenerateHit()` 里扣一次，见 §3.5。

### 3.5 法力值（MP）

- **存储**：`Unit::mp`（原 `_pad_33`，0x33 的 1 字节空位）。
- **上限**：`GetUnitMaxStatusMp()` = 职业 `gClassMaxMpConfigTable[jid].mp` + 角色
  `gUnitMaxStatusConfigTable[pid].mp`，夹在 0..`UNIT_MP_MAX`（99，状态栏两位数字
  的上限）。职业表现在最高 30。MP 只是法力池上限，没有成长，也不参与升级判上限。
- **回满**：每章开始统一置满——`CreateUnit()` 管新建单位，
  `CleanupUnitsBeforeChapter()` 的 `unit_cleanup_hooks()` 管跨章存活单位，
  SAV 读档时 `unpack_msa_unit()` 也直接置满（SAV 本来就不存当前 HP）。
- **每回合回复**：每个阵营 phase 开始时，`TickActiveFactionTurnAndListStatusHeals()`
  对当前阵营的每个场上单位调用 `RecoverUnitMp()`，按 `GetUnitMpRecovery(unit)`
  （职业表 `gClassMpRecoveryConfigTable[jid].mp` + 自身 `SID_MpRegen` +
  `GetMpAuraBonus(MP_AURA_RECOVER)`）回复并 clamp 到 `GetUnitMaxMp()`。
  所以每个单位每 turn 回一次；职业没有表项、也没带相关技能就不回复。
- **消耗**：每次**命中**扣一次（cskillsys 的 HP 消耗语义）。`BattleGenerateHit()`
  开头扣；不够就标 `FINISHES` 结束这次交锋。`CheckCanContinueAttack()` 每轮
  开打前也查一次，所以勇者书/追击会在 MP 不够时提前中断。
- **写回**：扣的是 `BattleUnit::unit.mp`，战后由 `UpdateUnitFromBattle()` 的
  `battle_to_unit_hook()` 写回真单位，和 `mag` 走同一条路。
- **减费**：`GetGaidenWeaponMpCost()` 是唯一的定价入口，代价 = 表里的基础值
  减去「自身 `SID_MpCostDown`」再减去「`GetMpAuraBonus(unit, MP_AURA_COST_DOWN)`」，
  总量夹到 `MP_COST_REDUCTION_MAX`（2），有价的物品最低 `MP_COST_MIN`（1）；
  表里没有的物品保持免费。
- **光环框架**：`src/SkillEffects/MapSkills/MpAura.c` 用一张 `{sid, kind, 数值槽, 范围槽}`
  的表描述所有 MP 光环，扫描逻辑与技能无关——新增「1 格内友军回 2 MP」只要加一行
  表项和一个 SID。规则：同一技能多人持有**取高不叠**；同类不同技能按 kind 决定是
  「取高」还是「相加」。
- **减费阶梯**：`MpCostAura`（3 格 −1）、`MpCostAuraPlus`（2 格 −2）、
  `MpCostAuraMax`（1 格 −3）是同一条阶梯，**只取最强的那一个**（取高，不相加），
  否则站在两个持有者旁边会变成 −6。所以 `mp_aura_takes_best(MP_AURA_COST_DOWN)`
  为真，而回复类光环仍然是不同技能相加。
- **热路径**：`GetGaidenWeaponMpCost()` 在 B.Mag 菜单里每行每帧都会调，战斗里每次
  命中、每轮门槛也调，所以光环扫描只做「距离 → 取格子 → 阵营 → `SkillFastTester`」。
  注意**不能**用 `SkillTester()`：它走 `GetSkillList()`，列表缓存只有几个槽，扫 24 个
  邻居会把缓存洗穿，每格都要重建一次技能表。
- **Nihil 与减费**：战斗里施法者就是 `gBattleUnitA/B.unit` 那份拷贝，对方带
  `SID_Nihil` 时 `SetupBattleSkillList()` 已经把它的技能位图清空，所以自身
  `MpCostDown` 必须查**战斗快照**（`BattleSkillTester()`）而不是地图态，否则虚无
  形同虚设——`mp_cost_skill_active()` 用指针身份区分这两种上下文。
  邻军的光环则按上游 `PreBattleCalcAuraEffect()` 的语义处理：技能属于**邻军**，
  不受施法者对手的 Nihil 影响，所以那部分仍走 `SkillFastTester()`。
- **存档**：SUS 里我方 `MsuPackedUnitAlly::mp` 是整字节（记录 0x34 → 0x38，0x35
  起补位）、敌/友军用 `MsuPackedUnitAI::mp`；SAV 不存 MP，读档回满。尺寸变化后
  旧的中断存档不能再读（没有版本号校验，会按新步长错位），清一次即可。

完整的设计取舍、存档格式和改动记录见 `docs/develop-notes/gaiden-magic-mp.md`。

## 4. 解析层

`GetItemFromSlot()`（`BattleWeapon.c`）是全游戏唯一的 slot → item 解析入口：

```c
int GetItemFromSlot(struct Unit *unit, int item_slot);
```

- `0..4` 读 `unit->items[]`；
- `5..8` 读溢出物品 / 斗技场 / 弩车；
- `9..22` 调 `GetGaidenMagicItem()`，返回值补 `| (0xFF << ITEM_USES_SHIFT)`，
  给书一个满耐久，防止误走的 `GetItemAfterUse()` 把书「用坏」；
- `iid == 0` 返回 `0`（不是 `0xFF00`），否则会得到一个「有耐久但没有物品」
  的非零值。

`SetBattleUnitWeapon()` 的 gaiden 分支必须同时设：

```c
bu->weapon_inventory_slot = item_slot;
bu->has_inventory_weapon = FALSE;
```

`has_inventory_weapon == TRUE` 时 `BattleApplyItemEffect()` /
`BattleApplyUnitUpdates()` 会把武器写回 `unit->items[weapon_inventory_slot]`，
对 gaiden slot 就是写 `items[9..22]` —— 直接踩进 `wexp[]` 之后的内存。

## 5. 射程分工

这是整套移植里最容易改错的地方，契约写在这里：

**`GetUnit*Reach()` 一概只报背包。** gaiden 射程由两个独立函数提供：

```c
u32 GetGaidenMagicWeaponReach(struct Unit *unit);   /* bmags */
u32 GetGaidenMagicStaffReach(struct Unit *unit);    /* wmags */
```

调用方自己决定要不要 `|` 上：

| 调用点 | OR gaiden | 理由 |
|---|---|---|
| `BuildUnitCompleteAttackRange()` | 武器版 | 游标悬停的全局威胁范围 |
| `BuildUnitCompleteStaffRange()` | 杖版 | 同上 |
| `ListAttackPositions()` | 武器版 | 全局攻击位置枚举 |
| `UnitAttackItemMenu_Entry_SwitchIn()` | 否 | 传具体 slot，靠 `GetItemFromSlot()` 解析 |
| `UnitActionMenu_GaidenBMag_SwitchIn()` | 黑魔法版 | 命令 hover 的射程并集 |
| `UnitGaidenBMagMenu_Entry_SwitchIn()` | 否，传具体 slot | 单本书的射程 |
| `UnitActionMenu_Staff_SwitchIn()` | 否 | 杖菜单尚未接 W.Mag |
| `UnitStaffItemMenu_Entry_SwitchIn()` | 否 | 同上 |

**为什么不直接写进 `GetUnitWeaponReach()`**：它同时被「全局范围显示」和
「单位行动菜单 hover」调用。前者应该包含 gaiden，后者只列背包物品——写进
内层会让菜单画出一个它永远不会提供的范围。同样，不要把 OR 加回
`GetUnitStaffReach()` 内部：它只有全局这一个调用点，但保持「getter 只报
背包」这条规则一致，比省一次 OR 更重要。

## 6. 自动装备

```c
int GetGaidenMagicAutoEquipSlot(struct Unit *unit);   /* 第一个能付得起的书，或 -1 */
```

`GetUnitEquippedWeaponSlot()` / `GetUnitEquippedWeapon()` 在背包遍历不到可用
武器时用它兜底。因此：

- 背包有武器的单位**行为完全不变**（循环先返回）；
- 背包空、但有书的单位会自动用书战斗，敌方 AI 与自动战斗同样适用。

这是 gaiden magic 的预期行为，也是背包里没有武器时的兜底路径
（玩家手动选书见 §7）。

`GetUnitEquippedWeapon()` 也必须走 `GetItemFromSlot()`，否则它会返回 0 而
`GetUnitEquippedWeaponSlot()` 返回 gaiden slot，两者不一致会让
`BattleUnitTargetSetEquippedWeapon()` 把 `weapon_before` 留成 0。

## 7. B.Mag 顶层命令

按 fe8u cskillsys 的做法，B.Mag 是行动菜单里的**一级命令**（`MenuEntInfo_UnitAction`，
排在「攻撃」之后），不是攻击菜单里的一行：

```
黒魔法 → [ 书0 | 书1 | ... | 书6 ] → 选目标
```

实现在 `src/Core/GaidenMagic/gaiden-magic-menu.c`：`unitmenu.c` 只挂一行条目
（`.available` / `.on_select` / hover），`mapmenu.c` 只留一个
`AttackMapSelect_Cancel()` 挂钩用来重开书列表。

- 命令只在「有能用的黑魔法、且射程内有目标」时出现：`CanUnitUseGaidenMagicNow()`
  + `ListAttackTargetsForWeapon()` / `CountTargets()`。有书但一本都用不了时不显示
  （与 fe8u 的 `GaidenBMagActionCommandUsability` 一致）。
- 书列表 7 项（`ent->id` 就是 bmag 下标），每项 icon + 名字；不可用的行画灰，
  选中时弹 `MSG_C3D`（复用「使用できません」）。右列画每击的 MP 消耗
  （`GetGaidenWeaponMpCost()`，可用蓝色 / 不可用灰色），数字左边紧贴着水滴图标
  （`ICON_ITEM_MPCOST`，占用未使用的 icon 槽 0x91，跟普通 item icon 同一套机制；
  图标随数字位数左移，始终贴着数字）。
- 列表原样显示 `bmags`，不再按属性二次过滤；要只留魔法书，把
  `CONFIG_GAIDEN_MAGIC_MUST_BE_MAGIC` 改成 1（`is_bmag()` 在列表层过滤）。
  默认 0，所以 Roy 调试表里的铁剑也会出现在 B.Mag 菜单里。
- 选中可用书：`gAction.item_slot = ITEMSLOT_GAIDEN_BMAG1 + id`，之后完全复用
  `MapSelectInfo_Attack`——战场预览、`BattleGenerateRealInternal()` 的
  `battle_actor_slot()`、战后结算都不变。
- 取消：目标选择按 B 重开书列表；书列表按 B 回行动菜单。
- 命令 hover 用黑魔法射程并集（`MMAP_BLUE | RMAP_RED`）；单本书的 hover 用
  `GetUnitWeaponReach(unit, slot)`。

**为什么不塞进攻击菜单**：5 背包 + 7 书 = 12 项，`rect.h` 到 26 tile（208px），
`MENU_MAX_ENTRIES` 还会静默截断；而且 `攻撃` 命令的可用性只认背包武器，
书塞进去还得改 `UnitActionMenu_Attack_Available()`。一级命令各管各的，边界最清楚。

**菜单高度**：Action 菜单 `2N+2` tile、`StartCenteredMenu` 最多上移 3 tile，
9 项正好 160px。B.Mag 让理论上限多一格，拥挤的章节要留意底部裁切（见 §8.4）。

**`gAction.item_slot` 生命周期**：`battle_actor_slot()` 读完立刻清 0，
`AttackMapSelect_Cancel()` 也清。`gAction` 不随动作整体清零（`playerphase.c`
只清 `gAction.id`），而 `AiStartCombatAction()` 从不写 `item_slot`；不清的话，
玩家放完书再取消，下一次敌方 AI 战斗会采信残留的 gaiden slot，用 AI 自己的
第 N 本书（或空槽）当武器。

## 8. FE6 特有的坑

1. **`Unit::id` 是 `i8`**。签名、比较一律用 `i8`，见 §3.1。
2. **`UNIT_FACTION(unit)` 是 `unit->id & 0xC0`**，取值 `0x00/0x40/0x80/0xC0`，
   不是 FE8 的 `0/1/2`。将来做 `gGaidenChaxConfigs` 的 faction 条件时，
   字段语义必须重新定义（建议用 bit mask，0 表示全阵营）。
3. **没有 `CA_PROMOTED`**。`struct JInfo` 只有 `jid_promote`，没有 FE8 的
   `attributes`。cskillsys 表里的 `level & 0x80`（仅上级职业）这一位在 FE6
   没有对应判定，当前直接不支持。
4. **菜单高度是硬约束**：`MENU_MAX_ENTRIES = 11`，但 9 项就已经占满 160px，
   见 §7。
5. **类型枚举叫 `ITEM_KIND_*`**，属性位叫 `ITEM_ATTR_*`，物品索引用
   `GetItemIid()` 而不是 FE8 的 `GetItemIndex()`。
6. **除法走 klib**。如果要实现 cskillsys 的 `PutGaidenMagicCostNumber()`
   （逐位画数字），`/10`、`%10` 必须用 `k_udiv10` / `k_umod10`。

## 9. 未完成

| 项 | 说明 |
|---|---|
| MP 显示 | DUAL 页已显示 `MP 当前/上限`；战斗预测里还没有 |
| W.Mag | 列表层和 `CanUnitUseGaidenMagic()` 已支持，缺菜单入口与 `DoItemAction` 的 slot 直达 |
| AI | AI 决策的候选武器槽还没收录书；`AiStartCombatAction()` 也还没有 gaiden slot 分支 |
| ext 表 | `gGaidenChaxConfigs`（按 pid/jid/level/faction/skill/evflag 发放）未实现；它依赖 skill 与 event flag，而这两者不在缓存签名里，需要额外脏位机制 |

## 10. 变更记录

- `61a98af` 列表层与两张表
- 未提交：B.Mag 顶层命令（`gaiden-magic-menu.c` 单独成文件，`unitmenu.c`
  挂一行），`battle_actor_slot()` 读完清槽
- 未提交：费用从 HP 改为 MP（`Unit::mp` 原 `_pad_33`、每击扣、每章回满）
- 未提交：MP 上限改为按职业 `gClassMaxMpConfigTable[jid].mp` + 角色修正 `UnitMaxStatusConfig::mp`，
  由 `GetUnitMaxStatusMp()` 夹 0..15；SUS 我方仍用 `mp : 4`（记录 0x34 不变）；
  DUAL 页接上当前/上限显示

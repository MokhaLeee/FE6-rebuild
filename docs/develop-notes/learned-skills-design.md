# Learned Skill（已学技能）系统设计

> 设计稿。每个角色一份「已学会哪些技能」的持久记录，存在
> `PidStats::learned_skills_common`（64 位，全体共用）和
> `PidStats::learned_skills_personal`（32 位，角色专属）；
> **对外只暴露 `UnitLearnSkill()` / `UnitForgetSkill()` 一族 API**，至于这个技能
> 是怎么学会的（升级、武器等级、职业熟练度、道具、对话、访问村庄……）全部由
> 调用方决定，本系统不建习得条件表。
>
> 落地位置：`include/hacks/skill-learn.h`、`src/Core/SkillSys/SkillLearn.c`
> （待新增）、`gameinfo/skillsys/skill-learn-table.c`。
> UI 侧接 `docs/develop-notes/prep-skill-design.md` 的 SKILL EDIT 子屏。

## 1. 它是什么，不是什么

| | 内容 |
|---|---|
| **是** | 两张位图：64 位公共 + 32 位个人；两张对应表：一张全局公共表、每角色一张个人表（都在 ROM），把每一位映射回 skill id |
| **是** | 一套读写 API：`UnitLearnSkill()` / `UnitForgetSkill()` / `UnitHasLearnedSkill()` / `UnitGetLearnedSkillList()` |
| **不是** | 习得条件表。没有 `CharLearnEntry`；升级、武器等级、职业熟练度、道具、对话、村庄各自在自己的流程里调 API |
| **不是** | 生效路径。学会 ≠ 生效，只有进装备槽（`Unit::skills[]` / `SkillDynStat::skills`）才会进战斗快照 |

```
gPidLearnCommonSkillList[0..63]        ROM：公共表，全体共用
PidStats::learned_skills_common (8B)   存档：学过哪 64 个公共技能
        ┊
gPidLearnPersonalSkillList[pid]        ROM：每角色一张个人表（≤32）
PidStats::learned_skills_personal(4B)  存档：学过哪 32 个个人技能
        │  UnitGetLearnedSkillList()
        ▼
装备槽 12 个：Unit::skills[4] + SkillDynStat::skills[8]
        │  setup_skill_list()
        ▼
BattleUnit::skills_bitfile             本场快照
```

为什么要拆成「公共 + 个人」：公共那 64 个是所有人都能走的路（武器精通、通用
高阶），个人那 32 个是角色自己的成长线。分开存以后，公共表只有一张、全局共用
一个 bit 空间，个人表按角色各写各的，两边互不影响。

## 2. 数据结构

### 2.1 两张对应表

```c
#define MAX_LEARNED_COMMON_SKILLS	64
#define MAX_LEARNED_PERSONAL_SKILLS	32

/* 全局公共表：SID_NONE 终止，最多 64 项，所有角色共用 bit 下标 */
extern u16 const *const gpPidLearnCommonSkillList;

/* 每角色个人表：按 pid 索引（和 gPidStats 一致，entry 0 空置），
 * SID_NONE 终止，最多 32 项 */
extern u16 const *const *const gpPidLearnPersonalSkillList;
```

- bit `i` 置位 ⇔ 学过对应表的第 `i` 项；两张表各自独立编号。
- 表是可变长的：有 10 项就 10 项，不占满。
- 只列「学会之后才能装备」的技能。P / J 表的固定技能始终生效，不进这里。
- 一次性给的技能是「装备」问题，不是「学习」问题：直接写进装备槽（见 §2.4），
  不要为了它往对应表里塞。
- 表在 `gameinfo/skillsys/skill-learn-table.c`，两个 reloc 单元格（0x88 / 0x8C），
  和 `gSkillPTable` / `gSkillJTable` 同构。

```c
GAMEINFO_DATA u16 const gPidLearnCommonSkillList[MAX_LEARNED_COMMON_SKILLS + 1] = {
	SID_NONE,
};

GAMEINFO_DATA static u16 const sLearnSkill_Roy[] = {
	SID_HpDrain, SID_Vantage, SID_Lifetaker, SID_MpSiphon, SID_NONE,
};

GAMEINFO_DATA u16 const *const gPidLearnPersonalSkillList[UNIT_AMOUNT_BLUE] = {
	[PID_ROY] = sLearnSkill_Roy,
};
```

### 2.2 两张位图

```c
/* 技能相关的运行时状态，独立于 PidStats */
struct SkillDynStat {
	/* 0x00 */ u8 learned_skills_common[0x40 / 8];		/* 64 slots */
	/* 0x08 */ u8 learned_skills_personal[0x20 / 8];	/* 32 slots */
	/* 0x0C */ u16 skills[8];				/* 装备槽 */
	/* 0x1C */
};

extern struct SkillDynStat EWRAM_DATA gSkillDynStats[UNIT_AMOUNT_BLUE];
```

- 每个角色 **0x1C = 28 字节**，`UNIT_AMOUNT_BLUE` 个角色（当前 50）共 1400 字节（每份存档）。
- `PidStats` 这边只留下战斗账本（`0x14`），技能状态不再和它共用结构，存档里也拆成
  两个 chunk：`gPidStats` 0x3E8 + `gSkillDynStats` 0x578。
- 两者加起来仍是 0x960，所以只有单位记录本身的条数影响总量：SAV 5165 / SUS 9451，
  SRAM 25202（余 7566，见 §6）。
- 位操作直接用 `include/hacks/klib.h` 的 `check_bit()` / `set_bit()` / `clear_bit()`；
  bit 下标只来自对应表，不会越界。
- `GetDynSkillStats(pid)` 和 `GetPidStats()` 同一套规则：pid 0 / 越界 / affinity 为 0
  返回 `NULL`；需要 IWRAM 热路径时用 `get_dyn_skill_unsafe(pid)`。

### 2.3 和装备槽的关系

「已学」是知识，「已装备」是出场配置，两者独立存档。**装备槽有两个来源，语义完全
等效**：

| 槽 | 位置 | 数量 | 存档位置 |
|---|---|---|---|
| `Unit::skills[]` | 单位记录 | 4 | SAV / SUS 的单位 packed 记录 |
| `SkillDynStat::skills[]` | pid 统计（技能块） | 8 | SAV / SUS 的 `gSkillDynStats` |

- 两边合起来 **12 个装备槽**，都进 `setup_skill_list()`，都在 prep 里可装可卸；
  唯一的区别是存放位置和数量，不是「固定 / 可卸」的区别。
- 之所以分两处：`MsaPackedUnit` / `MsuPackedUnitAlly` 里 `skills[4]` 是定死的
  （改它会动单位打包格式和存档排布），把多出来的 8 个槽放进 `PidStats`，
  扩槽就不用碰单位记录。
- `UnitLearnSkill()` 学会一个新技能时，从 12 个槽里找第一个空的装进去，免得
  「章节中期学会的技能」整章用不上；槽满就只进位图，等 prep 再选。
- `UnitForgetSkill()` 反过来要**同时**清掉两个来源里对应的那一项，否则会出现
  「忘了但还装着」。

### 2.4 `SkillDynStat::skills[8]`（第二组装备槽）

`SkillDynStat` 的 0x0C..0x1B 是 8 个 `u16`，和 `Unit::skills[]` **等效**的装备槽：

- 写进去就生效，和 `unit->skills[]` 一样进 `setup_skill_list()`；`JudgeSkillFast()`
  也读它们，所以列表、战斗位图、Nihil / 移动 / MP aura 这些 fast 判定看到的是
  同一集合。
- 与 P/J 表不同：P/J 表的固定技能不可卸，这 8 个槽和 `unit->skills[]` 一样可卸。
- **没有专用 API**：和 `unit->skills[i] = sid` 一样直接读写，装/卸由 prep 或调用方
  自己负责（学习相关的 API 只有 §4 那三个 + 一个列表读取）。
- prep 的 EQUIPPED 列表把 4 + 8 个槽一起显示；卸下时按 sid 找到它在哪个来源，
  清掉对应那一项即可。
- `SkillList` 的缓存签名只含 `pinfo` / `jinfo` / `level` / `uid`，不含装备状态；
  中途改动后要 `ResetSkillList()`。

## 3. 为什么是 64 + 32

| | 早期 0x100 位全局池 | 64 公共 + 32 个人 |
|---|---|---|
| 存档（每 pid） | 32 B | **12 B** |
| 存档总量（50 pid × 4 份） | 6400 B | **2400 B** |
| 对应表 | 全局 1 张（≤256 项） | 1 张公共 + 每角色 1 张个人 |
| 公共技能（武器精通 / 通用高阶） | 混在同一张表里 | 单一 64 项表，所有角色共用一套 bit |
| 角色专属 | 只能靠「全局池 + 学表」间接表达 | 每角色自己的 32 项 |

- 存档是稀缺资源（SRAM 只有 32K，`PidStats` 要在 SAV×3 + SUS 里各存一份），
  ROM 不是；可变长的部分放 ROM，存档只留位图。
- 公共/个人分开，是因为两者的「谁都能学」和「只有这个人能学」语义不同：公共表的
  bit 下标全局统一，个人表的 bit 下标按角色各自编号，写内容时不会互相牵制。
- 12 字节/角色对 0x30 的 `PidStats` 没有副作用，所以这次改数据结构没有重排存档
  （对比上一版从 0x40 缩到 0x30 时那次重排）。

## 4. API

对外只有三个写入/查询接口，加一个给 prep 用的缓存列表。

```c
bool UnitLearnSkill(struct Unit *unit, u16 sid);	/* false = 两张表都没有 */
bool UnitForgetSkill(struct Unit *unit, u16 sid);	/* false = 两张表都没有 */
bool UnitHasLearnedSkill(struct Unit *unit, u16 sid);

/* prep 右列表用：先公共、后个人，按对应表顺序展开；带缓存 */
struct LearnedSkillList *UnitGetLearnedSkillList(struct Unit *unit);
void ResetLearnedSkillList(void);
```

把 sid 映射到「哪张位图的第几位」是内部细节（`static` 的
`find_common_learn_index()` / `find_personal_learn_index()`），不对外：调用方只需要
「学会 / 忘记 / 查是否学会」，位图下标不要泄漏出去。

### 4.1 缓存与 struct

```c
struct LearnedSkillList {
	struct SkillListSign sign;	/* pinfo / jinfo / level / uid */

	u8 amt;
	u8 _pad_;
	u16 sid[MAX_LEARNED_COMMON_SKILLS + MAX_LEARNED_PERSONAL_SKILLS];

	u8 learned_mapping[MAX_SKILL_NUM / 8];
	u8 equipped_mapping[MAX_SKILL_NUM / 8];
};
```

- 单份缓存（`EWRAM_OVERLAY(0)`，和 prep / 状态画面的 scratch 同段），用 `SkillListSign`
  判断是否需要重建：换职业、升级、换单位槽都会失效。
- **签名不包含两张位图，也不包含装备槽**：学 / 忘、装备 / 卸下都不会让签名变化，
  所以这些操作之后必须调 `ResetLearnedSkillList()`。
- 内容顺序：先公共表顺序，再个人表顺序；`UnitGetLearnedSkillList()` 直接返回它，
  prep 右列表照着画，光标位置不会因为「最近学了什么」而跳。
- overlay 0 与 banim / 世界地图等覆盖层共用地址，内容可能在切屏时被别的模块覆盖；
  prep 打开时也应该显式调一次 `ResetLearnedSkillList()`。

### 4.2 实现要点

```c
bool UnitLearnSkill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	if (!set_learned_bit(stats, UNIT_PID(unit), sid, true))
		return false;

	try_equip_learned_skill(unit, sid);
	ResetLearnedSkillList();

	return true;
}
```

- `set_learned_bit(..., on)`：在「列了这个 sid 的每一张位图」上置位 / 清位，返回
  `false` 表示两张学习表里都没有它 —— 这个角色根本学不了，调用方直接失败。
  一次调用就把「能不能学」和「改哪一位」都解决，不用先单独判断再查一遍。
- `try_equip_learned_skill()`：先把 12 个装备槽折成 `equipped_mapping`，已经装着就
  不动；否则从 `unit->skills[]` 找第一个空槽，再退到 `SkillDynStat::skills`；12 个都满就
  只学不装。
- `UnitForgetSkill()` 对称：清位 + 清装备槽 + `ResetLearnedSkillList()`。
- 幂等：重复学同一个技能只是重复 `set_bit()`，不会多占槽。
- 两个查表函数都是**单趟扫描**（遇到 `SID_NONE` 就停，命中就返回），不再先算长度。

### 4.3 两张「按 sid 索引」的汇总位图

公共 / 个人两张位图是**按表内位置**编号的，查一个 sid 要先查表；装备槽又散在
`unit->skills[]` 和 `SkillDynStat::skills` 两处，判断「这个技能是不是已经装了」要扫 12 项。
所以 `struct LearnedSkillList` 里额外带两张**按 sid 索引**的位图（各 `MAX_SKILL_NUM`
位，见 §4.1 的定义），和列表放在一起：

| 表 | 内容 | 何时重建 | 用处 |
|---|---|---|---|
| `learned_mapping` | 公共 + 个人两张位图**汇总**到 sid 空间 | 跟着列表一起建（签名变化 / `ResetLearnedSkillList()`） | `UnitHasLearnedSkill()` 一次 `check_bit`，O(1) |
| `equipped_mapping` | 12 个装备槽里的有效 sid | 列表重建时建一次；**装备/卸下后要再调 `ResetLearnedSkillList()`** | 学习时自动装备前判「已装」；prep 区分已装备项 |

- 两张表和列表同生命周期，`ResetLearnedSkillList()` 一次 `CpuFill16` 就把三者清干净，
  不需要单独管理。
- **learned 必须缓存**：它是每帧 UI 查询（prep 右列表要判断每个格子学过没有），
  每次重建 128 字节 + 96 项扫描 ≈ 3000 cycles，21 个格子就是一帧预算的 20% 以上。
- **equipped 的失效点不同**：列表签名只认 `pinfo / jinfo / level / uid`，装备槽变化
  不会触发重建，所以 prep 每次装备/卸下后都要调 `ResetLearnedSkillList()`，
  否则 `equipped_mapping` 会滞后。
- P/J 表的固定技能**不进** `equipped_mapping`：它们不占装备槽、也不可卸；技能列表里
  有没有它们由 `setup_skill_list()` 按 sid 去重。
- 汇总位图顺便解决了「同一个 sid 同时出现在公共表和个人表」的重复问题：按 sid
  置位天然只有一位。
- **学 / 忘之外不要直接写 `learned_skills_*`**：位图和列表都不知道，必须配套调
  `ResetLearnedSkillList()`。

## 5. 习得条件在哪
## 5. 习得条件在哪
## 5. 习得条件在哪

本系统**不提供**条件表。以下都是调用方的职责，各自在自己的流程里调
`UnitLearnSkill(unit, sid)`：

| 习得方式 | 调用点举例 |
|---|---|
| 升级 | 战斗结束 `UpdateUnitFromBattle()` 里按等级判定 |
| 武器等级 | 武器熟练度变化处比较 `unit->wexp[]` |
| 职业熟练度 | 转职 / 职业计数器变化处 |
| 道具 | 道具使用效果（`itemaction.c`） |
| 对话 / 村庄 / 事件 | 事件脚本命令，直接调 API |
| 调试 / 测试 | testmenu case 直接调 API |

好处是每加一种习得方式都不用动本系统的数据结构；代价是「谁在什么时候学会什么」
分散在各自的模块里——这是刻意的取舍，因为那些条件本来就和各自的系统强耦合。

已学技能**跨职业保留**：位图挂在 pid 上，转职、换装、读档都不丢。

## 6. 存档

- 技能状态从 `PidStats` 拆到 **`SkillDynStat`（0x1C/pid）**，单独一个 chunk；
  `PidStats` 缩到 0x14（只剩战斗账本）。两块加起来仍是 0x960，所以只有单位记录
  本身的条数影响总量。
- 排布（`UNIT_AMOUNT_*` 各 50 / 50 / 10）：

| | 数值 | 槽 | 余量 |
|---|---|---|---|
| SAV | 5165 = 0x142D | SRAM 0x1B00 / FLASH 0x2000 | 1747 / 3027 |
| SUS | 9451 = 0x24EB | SRAM 0x2B00 / FLASH 0x4000 | 1557 / 6933 |
| SRAM 总计 | 25202 | 32768 | 7566 |

4K 装箱（FLASH）：

```
SAV  块 0  到 permanent flags 0xACD；块 1  我方单位 0x960
SUS  块 0  PlaySt 0x20 + PidStats 0x3E8 + SkillDynStats 0x578 = 0x980
     块 1  我方单位 0xAF0                      = 0xAF0
     块 2  敌军 0xBB8 + 友军 0x258 + 陷阱 0x100 + 补给 0xC8 = 0xFD8
     块 3  章节统计 0x80 + flag 0x4/0x5 + Action 0x1A      = 0xA3
```

- **表顺序即 bit 语义**：公共表只许表尾追加；个人表对每个角色也只许表尾追加。
  中间插入或删除会让旧档的 bit 指向别的技能，且 checksum 不报错。
- 旧档：`PidStats` 与 `SkillDynStat` 的尺寸、chunk 顺序都变了（尽管总量相同），
  旧档的 checksum 能抓到 SAV，SUS 会静默读错；开发期清一次档。

## 7. 和 prep skill edit 的接法

`prep-skill-design.md` 里的右列表（LEARNED）就是本设计：

```c
/* 右列表面板每页 21 个 */
struct LearnedSkillList *list = UnitGetLearnedSkillList(unit);

int amt = list->amt;
u16 sid = list->sid[cursor];
```

- 装备：从 12 个槽（`unit->skills[]` 4 个 + `SkillDynStat::skills` 8 个）里找第一个空的
  写进去；卸下：按 sid 找到它在哪个来源，清掉对应那一项。技能**留在已学池里**，
  卸下不删除（卸下不会让 `LearnedSkillList` 失效，只有学/忘才会）。
- 右列表里已装备的项画绿；P/J 表固定技能不出现（不可卸）。
- `SkillDynStat::skills` 和 `Unit::skills[]` 一等公民，同样显示、同样可卸。

## 8. 风险与边界

1. **上限**：公共 64、个人每角色 32。超了要扩位图（公共 128 位 = 16 B），
   但这会改 `PidStats` 尺寸、触发存档重排，尽量别走。
2. **两张表可以重叠，但没必要**：代码已经能处理同一个 sid 同时出现在公共表和个人表
   （学/忘写两张位图、查询取或、列表去重），所以不会出错；但它仍然是冗余内容，
   写表时尽量别重复。
3. **只许表尾追加**：见 §6。
4. **学不到表外的技能**：`UnitLearnSkill()` 返回 `false`。剧情一次性给的技能直接
   装进装备槽（`unit->skills[]` / `SkillDynStat::skills`），不要为了它往对应表里塞。
5. **`UnitLearnSkill()` 有副作用**（自动装备），战斗中途调用要确认 `unit` 是真实
   地图单位，不是 `BattleUnit` 副本或转职预览的临时单位。
6. **缓存**：`SkillList` 的签名不含学习 / 装备状态，改动后要 `ResetSkillList()`。
7. **不要在战斗中直接读位图**：战斗只认 `BattleUnit::skills_bitfile`。
8. **两个装备槽来源要一起清**：`UnitForgetSkill()` / prep 卸下只清一边，会让
   「已学」和「已装备」脱节（忘了还装着，或卸了还在列表里）。

## 9. 测试

按仓库约定写成 testmenu 同步自检 case（`Skill → Learned`），断言写进
`gTestMenuProbe`：

1. **表一致性**：公共表长度 ≤ 64；每个角色的个人表长度 ≤ 32；两张表内部无重复。
2. **往返**：`UnitLearnSkill(u, sid)` → `UnitHasLearnedSkill()` 真；
   `UnitForgetSkill()` → 假，且 12 个装备槽里同 sid 也被清掉。
3. **幂等**：连续学同一个技能两次，两张位图都不变、装备槽不出现两份。
4. **表外拒绝**：随便挑一个两张表里都没有的 sid，`UnitLearnSkill()` 返回 `false`
   且位图不变。
5. **敌我隔离**：`affinity == 0` 的 pid 调用返回 `false`（`GetPidStats()` 为 NULL）。
6. **列表顺序**：`UnitGetLearnedSkillList()` 先公共后个人，各自按表顺序。
7. **重叠**：把同一个 sid 临时塞进两张表，学一次后 `UnitGetLearnedSkillList()`
   里只出现一次，忘记后两张位图都清掉。

## 10. 实施顺序

1. `include/hacks/skill-learn.h` + `gameinfo/skillsys/skill-learn-table.c` +
   reloc 单元格 —— **已完成**。
2. `src/Core/SkillSys/SkillLearn.c`（API 与位读写）。
3. testmenu 自检 case（§9）。
4. 习得调用点（升级 / 道具 / 事件……）按 §5 逐个接。
5. prep 右列表接 `UnitGetLearnedSkillList()`（与 `prep-skill-design.md` 合流）。

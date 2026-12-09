# Learned Skill（已学技能）系统设计

> 设计稿。每个角色一份「已学会哪些技能」的持久记录，存在
> `PidStats::learned_skills`；**对外只暴露 `UnitLearnSkill()` / `UnitForgetSkill()`
> 一族 API**，至于这个技能是怎么学会的（升级、武器等级、职业熟练度、道具、对话、
> 访问村庄……）全部由调用方决定，本系统不建习得条件表。
>
> 落地位置：`include/hacks/skill-learn.h`、`src/Core/SkillSys/SkillLearn.c`
> （新增）、`gameinfo/skillsys/skill-learn-table.c`（新增数据表）。
> UI 侧接 `src/Common/prepscreen/prep-skill-design.md` 的 SKILL EDIT 子屏。

## 1. 它是什么，不是什么

| | 内容 |
|---|---|
| **是** | 每角色 64 位「已学」掩码 + 每角色一张可变长的**对应表**（ROM），把掩码的每一位映射回 skill id |
| **是** | 一套读写 API：`UnitLearnSkill()` / `UnitForgetSkill()` / `UnitHasLearnedSkill()` / `UnitGetLearnedSkillList()` |
| **不是** | 习得条件表。没有 `CharLearnEntry`，没有「几级学什么」的固定结构；升级、武器等级、职业熟练度、道具、对话、村庄各自在自己的流程里调 API |
| **不是** | 生效路径。学会 ≠ 生效，只有进 `Unit::skills[]` 才会进战斗快照 |

```
gpPidLearnSkillList[pid]  ->  u16 const *（SID_NONE 终止，≤64 项）   ROM：对应表
        │  bit i = 该表第 i 项
        ▼
PidStats::learned_skills (8B = 64 bit)                          存档：学过哪些
        │  UnitGetLearnedSkillList()
        ▼
Unit::skills[4]                                                 存档：本场装备
        │  setup_skill_list()
        ▼
BattleUnit::skills_bitfile                                       本场快照
```

## 2. 数据结构

### 2.1 每角色对应表

```c
#define MAX_LEARNED_SKILLS 64	/* = learned_skills 的位数 */

/* 每个 pid 一张，按 pid 索引（和 gPidStats 一致，entry 0 空置）。
 * 表以 SID_NONE 终止，最多 MAX_LEARNED_SKILLS 项。 */
extern u16 const *const gpPidLearnSkillList[PID_STATS_COUNT];
```

- 表是**可变长**的：每个角色只列自己可能学到的技能，10 项就 10 项，不占满 64。
- bit `i` 置位 ⇔ 学过 `gpPidLearnSkillList[pid][i]`。
- 角色没列进表的技能**学不到**（`UnitLearnSkill()` 返回 `false`）；需要一次性、常驻
  授予的技能走 `external_skills`（见 §2.4），不要硬塞进对应表。
- 表在 `gameinfo/skillsys/skill-learn-table.c`，用 `GAMEINFO_DATA` + 一个
  `gpPidLearnSkillList` 的 reloc 指针，和 `gSkillPTable` / `gSkillJTable` 同构。

```c
static u16 const sRoyLearnSkills[] = {
	SID_MpHunter, SID_ManaBurn, SID_HpDrain,
	SID_NONE,
};

GAMEINFO_DATA u16 const *const gPidLearnSkillList[PID_STATS_COUNT] = {
	[PID_ROY] = sRoyLearnSkills,
};
```

### 2.2 已学掩码

```c
struct PidStats {
	/* 0x00 */ u32 win_count    : 9;
	/*      */ u32 battle_count : 11;
	/*      */ u32 exp_gained   : 12;
	/* 0x04 */ u8 defeat_chapter;
	/* 0x05 */ u8 loss_count;
	/* 0x06 */ u8 supports[UNIT_SUPPORT_COUNT];
	/* 0x10 */ u8 learned_skills[MAX_LEARNED_SKILLS / 8];
	/* 0x18 */ u16 external_skills[8];
	/* 0x28 */ u8 _free_[8];
	/* 0x30 */
};
```

位操作直接用 `include/hacks/klib.h` 的 `check_bit()` / `set_bit()` / `clear_bit()`，
和 `skills_bitfile` 同一套；掩码越界不可能发生，因为 bit 下标只来自对应表的下标。

### 2.3 和 `Unit::skills[]` 的关系

- 「已学」是知识，「已装备」是出场配置，两者独立存档：
  掩码在 `PidStats`（SAV / SUS 各一份），`unit->skills[]` 在单位记录里。
- `UnitLearnSkill()` 学会一个新技能时，如果 `unit->skills[]` 还有空槽就顺手装进去，
  免得「章节中期学会的技能」整章用不上；槽满就只进掩码，等 prep 再选。
- `UnitForgetSkill()` 反过来要**同时**清掉 `unit->skills[]` 里对应的那一项，
  否则会出现「忘了但还装着」。

### 2.4 `external_skills[8]`（常驻技能，不进学池）

`PidStats` 的 0x18..0x27 是 8 个 `u16`，存「绕过学池、直接常驻生效」的技能：

- 写进去就生效，不需要装备，不占 `Unit::skills[]` 的动态槽；和 P/J 表一样属于
  「不可卸」的固定技能。用于剧情一次性授予、或者对应表装不下的特例。
- 生效路径：`setup_skill_list()` 在动态槽之后追加，`JudgeSkillFast()` 也读，
  所以列表、战斗位图、Nihil / 移动 / MP aura 这些 fast 判定看到的是同一集合。
- 写入只走 `PidStatsAddExternalSkill(pid, sid)`（去重 + 第一个空槽，槽满返回
  `false`），查询用 `PidStatsHasExternalSkill(pid, sid)`。
- prep 的 EQUIPPED 列表会显示它们，但卸下动作只清 `unit->skills[]`，碰到 external
  要走「固定技能」的拒绝分支（灰字 + SE 6C）。
- `SkillList` 的缓存签名只含 `pinfo` / `jinfo` / `level` / `uid`，不含
  `external_skills` / `learned_skills`；中途授予后要 `ResetSkillList()`。

## 3. 为什么是 64 位 + 每角色一张表

| | 0x100 位全局池 | 64 位 + 每角色表 |
|---|---|---|
| 存档（每 pid） | 32 B | **8 B** |
| 存档总量（50 pid × 4 份） | 6400 B | **1600 B** |
| 对应表 | 全局 1 张（≤256 项） | 每角色 1 张（≤64 项，放 ROM） |
| 「这个角色能学什么」 | 学表（另一张表）+ 全局池 | **只有对应表一处** |
| 上限 | 每角色 256，但全局技能 ≤256 | 每角色 64 |

- 存档是稀缺资源（SRAM 只有 32K，PidStats 要在 SAV×3 + SUS 里各存一份），
  ROM 不是；把「可变长的部分」放到 ROM 的对应表里，存档只留位图，性价比最高。
- 64 位完全够用：一个角色的成长线一般 10~20 项，反派/临时角色更少。
- 每角色一张表还顺带解决了显示顺序：prep 右列表直接按对应表顺序列，不需要再定
  排序规则。

## 4. API

`include/hacks/skill-learn.h`：

```c
#pragma once

#include "prelude.h"
#include "unit.h"
#include "pid-stats.h"

#define MAX_LEARNED_SKILLS 64

extern u16 const *const gpPidLearnSkillList[PID_STATS_COUNT];

int GetPidLearnSkillIndex(fu8 pid, u16 sid);	/* 对应表下标，-1 = 不在表里 */

bool UnitHasLearnedSkill(struct Unit *unit, u16 sid);
bool UnitLearnSkill(struct Unit *unit, u16 sid);	/* false = 不在对应表 / pid 无效 */
bool UnitForgetSkill(struct Unit *unit, u16 sid);	/* false = 不在对应表 */
int UnitGetLearnedSkillList(struct Unit *unit, u16 *out, int max);
```

实现要点（`SkillLearn.c`）：

```c
int GetPidLearnSkillIndex(fu8 pid, u16 sid)
{
	u16 const *table;
	int i;

	if (pid == 0 || pid >= PID_STATS_COUNT)
		return -1;

	table = gpPidLearnSkillList[pid];

	if (table == NULL)
		return -1;

	for (i = 0; i < MAX_LEARNED_SKILLS; i++) {
		if (table[i] == SID_NONE)
			break;

		if (table[i] == sid)
			return i;
	}

	return -1;
}

bool UnitLearnSkill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;
	int index;

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	index = GetPidLearnSkillIndex(UNIT_PID(unit), sid);

	if (index < 0)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	if (check_bit(stats->learned_skills, index))
		return true;

	set_bit(stats->learned_skills, index);
	TryEquipLearnedSkill(unit, sid);

	return true;
}
```

- `UnitLearnSkill()` 幂等：已经学过直接返回 `true`，不会重复装备。
- `UnitForgetSkill()` 清位，并把 `unit->skills[]` 里同 sid 的槽清 0。
- `UnitGetLearnedSkillList()` 按对应表顺序展开，prep 右列表直接用；
  输出顺序静态，光标位置不会因为「最近学了什么」而跳。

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

已学技能**跨职业保留**：掩码挂在 pid 上，转职、换装、读档都不丢。

## 6. 存档

- 掩码 8 B/pid，`EMS_SavePidStats` 整块 `memcpy`；`PidStats` 现在是 0x30（0x40 是
  更早的 0x100 位版本）。
- 当前排布（50 pid）：

| | 数值 | 槽 | 余量 |
|---|---|---|---|
| SAV | 5261 = 0x148D | SRAM 0x1B00 / FLASH 0x2000 | 1651 / 2931 |
| SUS | 9563 = 0x255B | SRAM 0x2B00 / FLASH 0x4000 | 1445 / 6821 |
| SRAM 总计 | 25602 | 32768 | 7166 |

4K 装箱（FLASH）：

```
SAV  块 0  到 permanent flags 0xACD；块 1  我方单位 0x9C0
SUS  块 0  PlaySt 0x20 + PidStats 0x960        = 0x980
     块 1  我方单位 0xB60                      = 0xB60
     块 2  敌军 0xBB8 + 友军 0x258 + 陷阱 0x100 + 补给 0xC8 = 0xFD8
     块 3  章节统计 0x80 + flag 0x4/0x5 + Action 0x1A      = 0xA3
```

- **旧档不兼容**：`PidStats` 尺寸变了，SAV 的 checksum 会直接判损坏（这次是能抓到的），
  清一次档即可。
- **表顺序即 bit 语义**：某个角色的对应表只允许**在表尾追加**。中途插入或删除会让
  该角色旧档的 bit 指向别的技能，且 checksum 不报错。这是本设计最需要守的约定。

## 7. 和 prep skill edit 的接法

`prep-skill-design.md` 里的右列表（LEARNED）就是本设计：

```c
/* 右列表面板每页 21 个 */
int amt = UnitGetLearnedSkillList(unit, sLearnBuf, ARRAY_COUNT(sLearnBuf));
```

- 装备：把选中的 sid 写进 `unit->skills[]` 的第一个空槽；卸下：该槽清 0。
  技能**留在已学池里**，卸下不删除。
- 右列表里已装备的项画绿；P/J 表固定技能不出现（不可卸）。
- `external_skills` 会出现在 EQUIPPED，但卸下要拒绝（固定技能）。

## 8. 风险与边界

1. **每角色 64 上限**：对应表最多 64 项。超了要加密掩码（改成 128 位 = 16 B），
   但正常角色的成长线远到不了。
2. **对应表只许表尾追加**：见 §6，破坏它是静默错位。
3. **学不到表外的技能**：`UnitLearnSkill()` 返回 `false`。一次性授予请走
   `PidStatsAddExternalSkill()`，不要为了一个技能往对应表里塞。
4. **`UnitLearnSkill()` 有副作用**（自动装备），战斗中途调用要确认 `unit` 是真实
   地图单位，不是 `BattleUnit` 的副本或转职预览的临时单位。
5. **缓存**：`SkillList` 的签名不含学习状态，授予后要 `ResetSkillList()`。
6. **不要在战斗中直接读掩码**：战斗只认 `BattleUnit::skills_bitfile`。

## 9. 测试

按仓库约定写成 testmenu 同步自检 case（`Skill → Learned`），断言写进
`gTestMenuProbe`：

1. **对应表一致性**：每个角色的表长度 ≤ 64，且没有重复 sid。
2. **往返**：`UnitLearnSkill(u, sid)` → `UnitHasLearnedSkill()` 真；
   `UnitForgetSkill()` → 假，且 `unit->skills[]` 里同 sid 也被清掉。
3. **幂等**：连续学同一个技能两次，掩码不变、`unit->skills[]` 不出现两份。
4. **表外拒绝**：随便挑一个不在该角色表里的 sid，`UnitLearnSkill()` 返回 `false`
   且掩码不变。
5. **敌我隔离**：`affinity == 0` 的 pid 调用返回 `false`（`GetPidStats()` 为 NULL）。
6. **列表顺序**：`UnitGetLearnedSkillList()` 严格按对应表顺序输出。

## 10. 实施顺序

1. `include/hacks/skill-learn.h` + `src/Core/SkillSys/SkillLearn.c`（API 与位读写）。
2. `gameinfo/skillsys/skill-learn-table.c` + `src/reloc/Reloc.S` 的
   `gpPidLearnSkillList` 指针（和 `gpSkillPTable` 同构）。
3. `PidStats::learned_skills` 已经在 8 B / 64 位（struct 0x30），排布与
   `src/Core/SaveData/README.md` 的图、表已经同步。
4. testmenu 自检 case（§9）。
5. 习得调用点（升级 / 道具 / 事件……）按 §5 逐个接。
6. prep 右列表接 `UnitGetLearnedSkillList()`（与 `prep-skill-design.md` 合流）。

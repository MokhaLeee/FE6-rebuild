# Learned Skill（已学技能）系统设计

> 设计稿，不是实现记录。落地位置：`src/Core/SkillSys/SkillLearn.c`（新增）、
> `include/hacks/skill-learn.h`（新增）、`gameinfo/skillsys/skill-learn-*.c`（新增数据表）。
> UI 侧接 `src/Common/prepscreen/prep-skill-design.md` 的 SKILL EDIT 子屏。

## 1. 目标

给每个角色一份**持久的「已学会哪些技能」记录**，和现在的三层技能来源互补：

| 来源 | 存在哪 | 谁决定 |
|---|---|---|
| 角色固定技能 | `gSkillPTable[pid]`（2 项） | 角色表 |
| 职业固定技能 | `gSkillJTable[jid]`（2 项） | 职业表 |
| **已学技能（本设计）** | `PidStats::learned_skills`（0x100 bit） | 升级 / 事件习得 |
| 已装备技能 | `Unit::skills[4]` | 玩家在 prep 里选 |

「已学」是**知识**，「已装备」是**出场配置**。学会不等于生效，只有装进
`Unit::skills[]` 才会进战斗快照（`SkillList` → `BattleUnit::skills_bitfile`）。

```
gLearnSkillPool[0..0xFF]          ROM，sid 列表（对应表）
        │  bit 下标 i
        ▼
PidStats::learned_skills (32B)    存档，每个 pid 一份
        │  GetLearnedSkillList()
        ▼
Unit::skills[4]                   存档，本场装备
        │  setup_skill_list()
        ▼
BattleUnit::skills_bitfile        本场快照（战斗热路径只读它）
```

## 2. 现状与约束

- `MAX_SKILL_NUM` = `0x400`（`skill-sys.h`），sid 有效范围 0..0x3FF；
  `BattleUnit::skills_bitfile` 也是 0x400 位。
- `PidStats::learned_skills[0x100 / 8]` = 32 字节 = **0x100 = 256 个 bit**，
  每个 pid 一份（`PID_STATS_COUNT` = 50）。
- 因此 **bit 下标 ≠ sid**：256 位装不下 1024 个 sid 空间，必须有一张
  「bit ↔ sid」的对应表。这是本设计的核心。
- 存档侧已经就位：`learned_skills` 在 `PidStats` 的 0x10..0x2F，`EMS_SavePidStats`
  是整块 `memcpy`，SAV / SUS 都会带它。**本设计不改变任何 chunk 布局**。
- 只有玩家角色有 `PidStats`：`GetPidStats()` 对 `pid >= PID_STATS_COUNT` 或
  `GetPInfo(pid)->affinity == 0` 返回 `NULL`。`affinity` 是支援属性，0 表示
  敌人 / NPC。所以「敌人也会学技能」这种路径天然不存在。

## 3. 数据类型

### 3.1 学池（对应表）

```c
#define MAX_LEARN_SKILL_NUM 0x100	/* = learned_skills 的位数 */

/* 全局可学技能池，SID_NONE 终止（多留一格给终止符）；bit i <-> gLearnSkillPool[i] */
extern u16 const gLearnSkillPool[MAX_LEARN_SKILL_NUM + 1];
```

- bit `i` 置位 ⇔ 学过 `gLearnSkillPool[i]`。
- 池当前只需覆盖「可能通过升级/事件学到」的技能。P/J 表的固定技能不进池，
  `BattleUnit::skills_bitfile` 那条路也不走这里。
- 现在 `include/constants/skills.h` 一共 44 个有效技能 id（含 `SID_NONE` 45 个
  枚举项），256 个槽位远远够用；`_Static_assert(ARRAY_COUNT(gLearnSkillPool) - 1
  <= MAX_LEARN_SKILL_NUM)` 兜住上限。

### 3.2 学表（什么时候学）

```c
struct SkillLearnEntry {
	/* 00 */ u8 pid;
	/* 01 */ u8 level;	/* 达到该等级即习得；0 = 初始就会 */
	/* 02 */ u16 sid;

	/* 04 */
};

/* 按 pid 聚拢即可，不要求有序；pid = 0xFF 终止 */
extern struct SkillLearnEntry const gSkillLearnTable[];
```

- 只按 **pid + 绝对等级** 判定，不看职业：转职保留等级（见
  `docs/level-cap-99-promotion.md`），职业带来的技能由 `gSkillJTable` 负责。
- 这样 `UnitPromote()` 不需要挂任何学技能的钩子（它还会被转职预览的临时单位调用，
  挂上去会写脏 `PidStats`）。

### 3.3 位图访问

```c
static u8 *GetLearnedSkillBits(fu8 pid)
{
	struct PidStats *stats = GetPidStats(pid);

	if (stats == NULL)
		return NULL;

	return stats->learned_skills;
}
```

位操作直接用 `include/hacks/klib.h` 的 `check_bit()` / `set_bit()` / `clear_bit()`，
和 `skills_bitfile` 同一套。

### 3.4 `external_skills[6]`（常驻技能，不进学池）

`PidStats` 的 0x30..0x3B 还有 6 个 `u16` 槽，存「绕过学池、直接常驻生效」的技能：

```c
	/* 0x10 */ u8 learned_skills[0x100 / 8];
	/* 0x30 */ u16 external_skills[6];
	/* 0x3C */ u8 _free_[4];
	/* 0x40 */
```

- **语义**：写进去就生效，不需要装备，不占 `Unit::skills[4]` 的动态槽；和 P/J 表
  一样属于「不可卸」的固定技能。用来放剧情一次性授予、或者 0x100 位图装不下的技能。
- **生效路径**：`setup_skill_list()`（`SkillList.c`）在动态槽之后追加这 6 项，
  `JudgeSkillFast()`（`SkillTester.iwram.c`）也读它们，所以列表、战斗位图、
  Nihil / 移动 / MP aura 这些 fast 判定看到的是同一集合。
- **写入**：只走 `PidStatsAddExternalSkill(pid, sid)`（去重 + 第一个空槽，槽满返回
  `false`）；查询用 `PidStatsHasExternalSkill(pid, sid)`。6 个槽写满后不会静默覆盖。
- **不可卸**：prep 的 EQUIPPED 列表会显示它们，但卸下动作只清 `unit->skills[]`，
  碰到 external 要走「固定技能」的拒绝分支（灰字 + SE 6C），否则清完下一帧
  `setup_skill_list()` 又把它加回来。
- **缓存**：`SkillList` 的签名只含 `pinfo` / `jinfo` / `level` / `uid`，不含
  `external_skills`。中途授予后要 `ResetSkillList()`，否则状态画面还是旧列表。

## 4. 为什么用「全局池」而不是「每角色一张 256 项表」

每角色一张 `u16 sid[0x100]` = 512 字节，50 个角色 = **25600 字节 ROM**，
换来的是「每个角色可以有自己独立的 256 个可学技能」。但：

- 全游戏技能总数目前 44 个，远小于 256，各角色的可学集合几乎完全重叠；
- 「谁能学什么、几级学」本来就更适合放**学表**（每条 4 字节），而不是靠
  「每角色一张全量 sid 表」表达；
- 全局池只要 512 字节，反查是线性扫描（≤256 次比较），只在升级 / prep UI
  路径上跑，不进战斗热路径。

所以选全局池。退路写在 §9：真的超过 256 个技能时，再按 pid 分池
（每角色 256 项表），`GetLearnSkillIndex()` 的签名不变。

## 5. API

`include/hacks/skill-learn.h`：

```c
#pragma once

#include "prelude.h"
#include "unit.h"

#define MAX_LEARN_SKILL_NUM 0x100

extern u16 const gLearnSkillPool[MAX_LEARN_SKILL_NUM + 1];
extern struct SkillLearnEntry const gSkillLearnTable[];

int GetLearnSkillIndex(u16 sid);		/* 池下标，-1 = 不可学 */
u16 GetLearnSkillSid(int index);		/* 池下标 -> sid，越界/空槽返回 SID_NONE */

bool HasLearnedSkill(fu8 pid, u16 sid);
bool LearnSkill(fu8 pid, u16 sid);		/* false = pid 无效 / sid 不在池 */
bool ForgetSkill(fu8 pid, u16 sid);
int GetLearnedSkillList(fu8 pid, u16 *out, int max);
void RefreshLearnedSkills(struct Unit *unit);
```

实现要点（`SkillLearn.c`）：

```c
int GetLearnSkillIndex(u16 sid)
{
	int i;

	for (i = 0; i < MAX_LEARN_SKILL_NUM; i++) {
		if (gLearnSkillPool[i] == SID_NONE)
			break;

		if (gLearnSkillPool[i] == sid)
			return i;
	}

	return -1;
}

bool LearnSkill(fu8 pid, u16 sid)
{
	u8 *bits = GetLearnedSkillBits(pid);
	int index = GetLearnSkillIndex(sid);

	if (bits == NULL || index < 0)
		return false;

	set_bit(bits, index);

	return true;
}

int GetLearnedSkillList(fu8 pid, u16 *out, int max)
{
	u8 *bits = GetLearnedSkillBits(pid);
	int i, amt = 0;

	if (bits == NULL || max <= 0)
		return 0;

	for (i = 0; i < MAX_LEARN_SKILL_NUM; i++) {
		if (gLearnSkillPool[i] == SID_NONE)
			break;

		if (!check_bit(bits, i))
			continue;

		if (amt >= max)
			break;

		out[amt] = gLearnSkillPool[i];
		amt++;
	}

	return amt;
}
```

`GetLearnedSkillList()` 的输出**按池顺序**，不按习得顺序：池顺序是静态的，
所以同一个存档每次列出来的次序都一样，prep 里的光标位置不会跳。代价是
「最后学的技能」不排在最后——需要按习得顺序时再加一张顺序表，当前不做。

## 6. 什么时候置位

```c
void RefreshLearnedSkills(struct Unit *unit)
{
	int i;

	if (unit == NULL || unit->pinfo == NULL)
		return;

	for (i = 0; gSkillLearnTable[i].pid != 0xFF; i++) {
		const struct SkillLearnEntry *entry = &gSkillLearnTable[i];

		if (entry->pid != (u8)UNIT_PID(unit))
			continue;

		if (entry->level > unit->level)
			continue;

		/* 已经学过的跳过，否则每次 Refresh 都会重复自动装备 */
		if (HasLearnedSkill(UNIT_PID(unit), entry->sid))
			continue;

		if (!LearnSkill(UNIT_PID(unit), entry->sid))
			continue;

		TryAutoEquipLearnedSkill(unit, entry->sid);
	}
}
```

- **幂等**：已经学过的技能在上面就 `continue` 了，不会重复自动装备；
  `TryAutoEquipLearnedSkill()` 自己也会先查 `Unit::skills[]` 里有没有同一 sid。
- **自动装备**：升级当场习得的技能如果还有空槽就直接装上，否则玩家要到 prep
  才能用；这是为了不让「章节中期升级学到的技能」整章都失效。
- **等级门槛比较用绝对等级**，转职不清级，所以不会重复发或漏发。

### 6.1 调用点

| 位置 | 为什么在这 |
|---|---|
| `UpdateUnitFromBattle()` 末尾（`BattleUnit.c`） | 真实单位的 `level` 在这里才从 `bu->unit.level` 同步回来；升级、竞技场、道具战都走它 |
| prep 进入时（`PrepPhase_Init()` 里遍历 `gUnitArrayBlue`） | 旧档迁移：位图全 0 但等级很高时，按等级一次性补发 |
| 事件脚本 / debug | 直接调 `LearnSkill(pid, sid)` |
| testmenu 自检 | 直接调 API |

不要在 `CheckBattleUnitLevelUp()` 里写：那一刻 `bu->unit.level` 已经 +1，但
`GetUnit(bu->unit.id)->level` 还是旧值，`RefreshLearnedSkills()` 会拿错等级。

## 7. 存档

- `learned_skills` 已在 `PidStats` 里（0x10..0x2F），SAV / SUS 各存一份，
  `EMS_SavePidStats` / `EMS_LoadPidStats` 整块 `memcpy`，**不需要改
  `EmsFuncs.c` 的 chunk 表，也不需要改槽大小**。
- **bit 语义依赖池顺序**：`gLearnSkillPool[]` 只允许在**表尾追加**。在中间插入
  或删除会让旧档的「第 i 位」指向另一个技能——比丢进度更糟，因为它是静默的。
- 可选保护：`PidStats` 的 `_free_[0]`（0x3C）存池版本号，`RefreshLearnedSkills()`
  发现版本不符就 `memset(learned_skills, 0, ...)`，然后按等级重新补发一遍。
  反正学表是静态数据，补发结果等价；这比把旧位图当新池解释安全。
  （0x30..0x3B 已分给 `external_skills[6]`，`_free_` 只剩 0x3C..0x3F 四个字节。）
- 旧档兼容：版本号方案 + prep 进入时的 Refresh，一起生效就不需要清档。

## 8. 和 prep skill edit 的接法

`prep-skill-design.md` 里的右列表（LEARNED）就是本设计：

```c
/* 右列表面板每页 21 个，直接问已学列表 */
int amt = GetLearnedSkillList(UNIT_PID(unit), sSkillPoolBuf, ARRAY_COUNT(sSkillPoolBuf));
```

- 装备：把选中的 sid 写进 `unit->skills[]` 的第一个空槽；卸下：该槽清 0。
  技能**留在已学池里**，卸下不删除。
- 右列表要把已装备的项画成绿色（已在 `prep-skill-design.md` §5 定义），
  用 `GetSkillList()` 的固定项 + `unit->skills[]` 比对即可。
- P/J 表的固定技能不出现在右列表里（它们不可卸，也不占动态槽）。

## 9. 风险与边界

1. **0x100 上限**：池满 256 个可学技能后，新学表项无法表达。`_Static_assert`
   在池定义处兜底；真到了那一步，改成「按 pid 分池」，`GetLearnSkillIndex()`
   加 pid 参数即可，位图语义不变。
2. **sid ≥ 0x100 不是问题**：bit 是池下标，`u16 sid` 照旧存完整 skill id。
   现有 `SID_*` 都在 0x40 以内，别被「0x100 bits」误导成「只能学 sid < 0x100」。
3. **pid 索引**：`gPidStats` 用 `pid - 1` 寻址，`pid == 0` 或 affinity 为 0 的
   pid 一律拿不到位图，`LearnSkill()` 返回 `false` 而不是静默失败成随机位。
4. **不要给 `UnitPromote()` 挂钩**：转职预览会对临时单位调用它。
5. **不要在战斗中直接读已学位图**：战斗只认 `BattleUnit::skills_bitfile`。
   已学但没装备的技能不该在战斗中生效，否则等于 4 个槽凭空多出一堆技能。
6. **`learned_skills` 不要当 `skills_bitfile` 用**：前者 32 字节存「会什么」，
   后者 128 字节存「本场生效什么」，容量和生命周期都不同。

## 10. 测试

按仓库约定写成 testmenu 同步自检 case（`Skill → Learned`），
断言写进 `gTestMenuProbe`：

1. **池/学表一致性**：遍历 `gSkillLearnTable[]`，每一项的 `sid` 都必须
   `GetLearnSkillIndex(sid) >= 0`；`pid` 必须能拿到 `GetPidStats()`。
2. **往返**：`LearnSkill(PID_ROY, sid)` → `HasLearnedSkill()` 为真；
   `ForgetSkill()` → 为假。
3. **幂等**：同一 unit 连续 `RefreshLearnedSkills()` 两次，32 字节位图不变。
4. **等级门槛**：把 `unit->level` 调到门槛 -1，Refresh 后位仍为 0；
   调到门槛，位为 1。
5. **敌我隔离**：对 `affinity == 0` 的 pid 调 `LearnSkill()` 返回 `false`，
   且不写任何位。
6. **列表顺序**：`GetLearnedSkillList()` 的输出严格按池下标升序。

## 11. 实施顺序

1. `include/hacks/skill-learn.h` + `src/Core/SkillSys/SkillLearn.c`：API 与位读写，
   先不接任何调用点（可以 `make all` 验证）。
2. 数据表：`gameinfo/skillsys/skill-learn-pool.c`（`GAMEINFO_DATA` + `gpLearnSkillPool`）、
   `gameinfo/skillsys/skill-learn-table.c`（`gpSkillLearnTable`），
   `src/reloc/Reloc.S` 加两个指针（和 `gpSkillPTable` 同构）。
3. 置位：`UpdateUnitFromBattle()` 末尾 + prep 进入时批量 Refresh。
4. testmenu 自检 case（§10）。
5. prep 右列表接 `GetLearnedSkillList()`（与 `prep-skill-design.md` 合流）。

前 4 步不改 UI，第 5 步才动 prepscreen；每一步都能单独 `make all` 通过。

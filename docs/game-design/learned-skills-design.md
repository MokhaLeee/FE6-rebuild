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
> UI 侧接 `docs/game-design/prep-skill-design.md` 的 SKILL EDIT 子屏。

## 1. 它是什么，不是什么

| | 内容 |
|---|---|
| **是** | 两张位图：64 位公共 + 32 位个人；两张对应表：一张全局公共表、每角色一张个人表（都在 ROM），把每一位映射回 skill id |
| **是** | 一套读写 API：`UnitLearnSkill()` / `UnitForgetSkill()` / `UnitHasLearnedSkill()` / `UnitGetLearnedSkillList()` |
| **不是** | 习得条件表。没有 `CharLearnEntry`；升级、武器等级、职业熟练度、道具、对话、村庄各自在自己的流程里调 API |
| **不是** | 生效路径。学会 ≠ 生效，只有进 `Unit::skills[]` 才会进战斗快照 |

```
gPidLearnCommonSkillList[0..63]        ROM：公共表，全体共用
PidStats::learned_skills_common (8B)   存档：学过哪 64 个公共技能
        ┊
gPidLearnPersonalSkillList[pid]        ROM：每角色一张个人表（≤32）
PidStats::learned_skills_personal(4B)  存档：学过哪 32 个个人技能
        │  UnitGetLearnedSkillList()
        ▼
Unit::skills[4]                        存档：本场装备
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
- 一次性、常驻授予的技能走 `external_skills`（见 §2.4），不要硬塞进对应表。
- 表在 `gameinfo/skillsys/skill-learn-table.c`，两个 reloc 单元格（0x88 / 0x8C），
  和 `gSkillPTable` / `gSkillJTable` 同构。

```c
GAMEINFO_DATA u16 const gPidLearnCommonSkillList[MAX_LEARNED_COMMON_SKILLS + 1] = {
	SID_NONE,
};

GAMEINFO_DATA static u16 const sLearnSkill_Roy[] = {
	SID_HpDrain, SID_Vantage, SID_Lifetaker, SID_MpSiphon, SID_NONE,
};

GAMEINFO_DATA u16 const *const gPidLearnPersonalSkillList[PID_STATS_COUNT] = {
	[PID_ROY] = sLearnSkill_Roy,
};
```

### 2.2 两张位图

```c
struct PidStats {
	/* 0x00 */ u32 win_count    : 9;
	/*      */ u32 battle_count : 11;
	/*      */ u32 exp_gained   : 12;
	/* 0x04 */ u8 defeat_chapter;
	/* 0x05 */ u8 loss_count;
	/* 0x06 */ u8 supports[UNIT_SUPPORT_COUNT];
	/* 0x10 */ u8 learned_skills_common[0x40 / 8];		/* 64 slots */
	/* 0x18 */ u8 learned_skills_personal[0x20 / 8];	/* 32 slots */
	/* 0x1C */ u16 external_skills[8];
	/* 0x2C */ u8 _free_[4];
	/* 0x30 */
};
```

- 每个角色 8 + 4 = **12 字节**的学习记录，50 个角色 600 字节（每份存档）。
- `PidStats` 总量仍是 **0x30**，所以**存档排布不变**：SAV 5261 / SUS 9563，
  SRAM 25602（余 7166），4K 装箱也不用动（见 §6）。
- 位操作直接用 `include/hacks/klib.h` 的 `check_bit()` / `set_bit()` / `clear_bit()`；
  bit 下标只来自对应表，不会越界。

### 2.3 和 `Unit::skills[]` 的关系

- 「已学」是知识，「已装备」是出场配置，两者独立存档：位图在 `PidStats`，
  `unit->skills[]` 在单位记录里。
- `UnitLearnSkill()` 学会一个新技能时，如果 `unit->skills[]` 还有空槽就顺手装进去，
  免得「章节中期学会的技能」整章用不上；槽满就只进位图，等 prep 再选。
- `UnitForgetSkill()` 反过来要**同时**清掉 `unit->skills[]` 里对应的那一项，
  否则会出现「忘了但还装着」。

### 2.4 `external_skills[8]`（常驻技能，不进学池）

`PidStats` 的 0x1C..0x2B 是 8 个 `u16`，存「绕过学池、直接常驻生效」的技能：

- 写进去就生效，不需要装备，不占 `Unit::skills[]` 的动态槽；和 P/J 表一样属于
  「不可卸」的固定技能。用于剧情一次性授予、或者两张表都装不下的特例。
- 生效路径：`setup_skill_list()` 在动态槽之后追加，`JudgeSkillFast()` 也读，
  所以列表、战斗位图、Nihil / 移动 / MP aura 这些 fast 判定看到的是同一集合。
- 写入只走 `PidStatsAddExternalSkill(pid, sid)`（去重 + 第一个空槽，槽满返回
  `false`），查询用 `PidStatsHasExternalSkill(pid, sid)`。
- prep 的 EQUIPPED 列表会显示它们，但卸下动作只清 `unit->skills[]`，碰到 external
  要走「固定技能」的拒绝分支（灰字 + SE 6C）。
- `SkillList` 的缓存签名只含 `pinfo` / `jinfo` / `level` / `uid`，不含学习状态；
  中途授予后要 `ResetSkillList()`。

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

```c
int GetCommonLearnSkillIndex(u16 sid);			/* 公共表下标，-1 = 不可学 */
int GetPersonalLearnSkillIndex(fu8 pid, u16 sid);	/* 个人表下标，-1 = 不可学 */

bool UnitHasLearnedSkill(struct Unit *unit, u16 sid);
bool UnitLearnSkill(struct Unit *unit, u16 sid);	/* false = 两张表都没有 */
bool UnitForgetSkill(struct Unit *unit, u16 sid);	/* false = 两张表都没有 */
int UnitGetLearnedSkillList(struct Unit *unit, u16 *out, int max);
```

实现要点（`SkillLearn.c`）：

```c
bool UnitLearnSkill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;
	int index;

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	index = GetCommonLearnSkillIndex(sid);

	if (index >= 0) {
		if (check_bit(stats->learned_skills_common, index))
			return true;

		set_bit(stats->learned_skills_common, index);
		TryEquipLearnedSkill(unit, sid);

		return true;
	}

	index = GetPersonalLearnSkillIndex(UNIT_PID(unit), sid);

	if (index < 0)
		return false;

	if (check_bit(stats->learned_skills_personal, index))
		return true;

	set_bit(stats->learned_skills_personal, index);
	TryEquipLearnedSkill(unit, sid);

	return true;
}
```

- 查找顺序：先公共、后个人。同一个 sid 不应该同时出现在两张表里（测试用例会查）。
- `UnitLearnSkill()` 幂等：已经学过直接返回 `true`，不会重复装备。
- `UnitForgetSkill()` 清位，并把 `unit->skills[]` 里同 sid 的槽清 0。
- `UnitGetLearnedSkillList()` 先按公共表顺序、再按个人表顺序展开，prep 右列表
  直接用；输出顺序静态，光标位置不会因为「最近学了什么」而跳。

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

- `PidStats` 仍是 **0x30**：`learned_skills_common` 8 B + `learned_skills_personal`
  4 B 取代了原来 8 B 的单一掩码，`external_skills` 8 项 + `_free_[4]` 补齐。
- 排布**不变**（50 pid）：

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

- **表顺序即 bit 语义**：公共表只许表尾追加；个人表对每个角色也只许表尾追加。
  中间插入或删除会让旧档的 bit 指向别的技能，且 checksum 不报错。
- 旧档：`PidStats` 尺寸没变，上一版（0x30、64 位单掩码）的存档能读，但位图含义
  变了（原来 64 位现在拆成 64 + 32），开发期清一次档最省事。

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

1. **上限**：公共 64、个人每角色 32。超了要扩位图（公共 128 位 = 16 B），
   但这会改 `PidStats` 尺寸、触发存档重排，尽量别走。
2. **两张表不许重叠**：同一个 sid 同时出现在公共表和个人表会让「学到的到底是哪一个
   bit」产生歧义，测试用例会查。
3. **只许表尾追加**：见 §6。
4. **学不到表外的技能**：`UnitLearnSkill()` 返回 `false`。一次性授予走
   `PidStatsAddExternalSkill()`。
5. **`UnitLearnSkill()` 有副作用**（自动装备），战斗中途调用要确认 `unit` 是真实
   地图单位，不是 `BattleUnit` 副本或转职预览的临时单位。
6. **缓存**：`SkillList` 的签名不含学习状态，授予后要 `ResetSkillList()`。
7. **不要在战斗中直接读位图**：战斗只认 `BattleUnit::skills_bitfile`。

## 9. 测试

按仓库约定写成 testmenu 同步自检 case（`Skill → Learned`），断言写进
`gTestMenuProbe`：

1. **表一致性**：公共表长度 ≤ 64；每个角色的个人表长度 ≤ 32；两张表内部无重复，
   且公共表与个人表**不重叠**。
2. **往返**：`UnitLearnSkill(u, sid)` → `UnitHasLearnedSkill()` 真；
   `UnitForgetSkill()` → 假，且 `unit->skills[]` 里同 sid 也被清掉。
3. **幂等**：连续学同一个技能两次，两张位图都不变、`unit->skills[]` 不出现两份。
4. **表外拒绝**：随便挑一个两张表里都没有的 sid，`UnitLearnSkill()` 返回 `false`
   且位图不变。
5. **敌我隔离**：`affinity == 0` 的 pid 调用返回 `false`（`GetPidStats()` 为 NULL）。
6. **列表顺序**：`UnitGetLearnedSkillList()` 先公共后个人，各自按表顺序。

## 10. 实施顺序

1. `include/hacks/skill-learn.h` + `gameinfo/skillsys/skill-learn-table.c` +
   reloc 单元格 —— **已完成**。
2. `src/Core/SkillSys/SkillLearn.c`（API 与位读写）。
3. testmenu 自检 case（§9）。
4. 习得调用点（升级 / 道具 / 事件……）按 §5 逐个接。
5. prep 右列表接 `UnitGetLearnedSkillList()`（与 `prep-skill-design.md` 合流）。

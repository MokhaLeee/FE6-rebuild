---
name: fe6-port-skill
description: 从 fe8u-cskillsys 把技能移植到 FE6-rebuild，或在本仓库新增一个技能。当要搬一个上游技能、给技能补 SID/文本/图标/gSkillInfo/gSkillExtraInfo、决定效果该挂在哪条 hook（状态 getter / 战前计算 / 战中逐击 / 行动后 / 阶段开始 / 菜单 / 地图光环）、接入分配表或排查"技能不触发/图标错/文本串号"时使用。
---

# 移植一个技能

> 结论先说，三条：
>
> 1. **先定挂点，再补数据。** SID / 文本 / 图标 / `gSkillInfo` /
>    `gSkillExtraInfo` 是死流程（§1），技能行为挂在哪条 hook 才是每个技能
>    不同的地方（§0、§2）。上游文件照着抄，但 hook 的名字和形参经常对不上。
> 2. **SID、文本、学习表都只能 append。** 插在中间会把既有 SID、MSG id、
>    存档里的学习位整体挪走，编译不报错，读档才炸。
> 3. **验证 = `make all` + `msg.h` diff + `nm`。** 游戏内测试（
>    `tools/emu/testmenu-tests.sh`）**必须先问用户**，见 `AGENTS.md` §4。

---

## 0. 先判断挂点

| 技能行为 | 改哪里 | 现有样板 |
|---|---|---|
| 常驻数值（+SKL、+MOV） | `src/Core/UnitHooks/StatusGetter.c` 的 getter 链 | `SID_SklBonus`、`SID_MovBonus` |
| 每回合回复 / 资源再生 | 同文件的 `GetUnitRecovery()` + `GetMpAuraBonus()` | `SID_MpRegenAura`、`SID_MpRegen` |
| 战斗前一次性计算（主动/被动/光环） | `src/SkillEffects/BattleSkills/{Attacker,Defender}Skills.c`、`AuraEffect.c`；由 `src/Core/BattleSys/PreBattleCalc.c` 调用 | `Blow*`、`Wrath`、`Daunt` |
| 战斗中逐击（吸血、吸 MP） | `BattleSkillTester()` + `src/SkillEffects/BattleSkills/*` 或对应 hook | `ManaBurn`、`MpSiphon`、`HpDrain` |
| 行动结束后触发 | `gPostActionFuncs`（`src/Common/action/post-action.c`）+ `src/SkillEffects/PostActionSkills/` | `AlertStance`、`HealAfterAction` |
| 阶段开始触发 | `PrePhaseFuncs`（`src/Common/pre-phase-hook/pre-phase.c`）+ `src/SkillEffects/PrePhaseSkills/` | `ChillSkl` |
| 地图光环（范围折扣/回复） | `src/SkillEffects/MapSkills/MpAura.c` + 调用点 | `MpCostAura*` |
| 菜单主动使用（"特技"菜单） | `gSkillMenuInfos`（`src/Core/SkillSys/SkillMenuData.c`）+ `gSkillActionFuncTable`（`src/Core/SkillSys/SkillActionData.c`）+ `src/SkillEffects/MenuSkills/` | `HealingFocus` |
| 持久减益（pow/skl/spd…） | `SetDuraStatusVal(unit, DURA_STATUS_*, val)`，`TickDuraStatus()` 每回合 -1 | `ChillSkl`（看 §6） |
| 战斗动画图标 | `RegisterActorEfxSkill()` / `RegisterTargetEfxSkill()`（`src/Core/SkillSys/EfxSkkill.c`） | 暂无自动注册，按需手调 |

新 `.c` 放在 `src/SkillEffects/<类别>/` 下即可，Makefile 用 `find` 扫 `src`、
`gamedata`、`gameinfo`，**不需要登记源文件**。

---

## 1. 数据六件套

### 1.1 SID

`include/constants/skills.h` 的 `enum skills` 末尾追加：

```c
	/* Debuff skills: weaken a stat for a while, then fade off. */
	SID_ChillSkl,
```

- **只能追加**：这个 enum 的顺序就是存档、表下标和 `gSkillInfo[]` 的下标。
- 约束：`SID_NONE == 0`；`sid < MAX_SKILL_NUM (0x400)`；
  **实际必须 `sid < 0x100`**，因为 `SKILL_ICON(sid)` 固定用
  `ICON_SHEET_SKILL0`（`include/icon.h:23`），`0x100` 以上会串到别的图标页。
- 选中性判断统一用 `SKILL_IS_VALID(sid)`（`sid != 0`），不要自己写 `!= SID_NONE`。

### 1.2 文本（名称 + 描述）

新建 `texts/skills/Skills_<类别>.txt`，并在 `texts/texts.txt` **末尾** `#include`：

```
# 新文件，放在 texts.txt 最后，别插在中间
#include "skills/Skills_Debuff.txt"
```

文件格式（`[NL]` 换行，`[X]` 结束）：

```
## MSG_SKILL_ChillSkl
ChillSkl:[NL]
Enemy with the highest SKL gets[NL]
SKL-7, fading by 1 each turn.[X]
```

- 不写 `msg_name` 时，技能名由 `GetSkillNameStr()` 从 desc 里第一个 ASCII
  `:` 前截出来（`src/Core/SkillSys/SkillInfo.c`）；要单独给名字就填
  `gSkillInfo[].msg_name`。
- 行宽保持和现有 desc 相当（每行 ≲ 36 个半角字符）；它最终显示在
  `StartHelpBox()` 的帮助框里，写太长会被截断。
- **字符必须有字形**：`fonts/` 下 `fontall.txt` 里没有的字符会渲染成 `?`。
  纯英文描述最安全；要加中文先查 `grep -rF '字' fonts/Glyph/`。
- `make all` 会重新生成 `texts/msg_generated.c`（gitignored）和
  `include/constants/msg.h`（**tracked，diff 应该只有追加 + `MSG_COUNT`**）。
- MSG 表总上限 `MSG_LENGTH = 0x1400`（`tools/texttools/textprocess-chax.py`），
  满了不是加条目的问题，得先压缩旧文本。

### 1.3 图标

1. 源图：`contents/skillsys/SkillIcon/<Name>.png`，**16×16、PNG 索引色（≤16 色）**。
   上游 `~/fe8u-cskillsys-kernel/docs/gfx/SkillIcon_*.png` 一般直接可用，
   `cp` 过来即可。
2. 声明：`gameinfo/skillsys/skillicons.h` 加一行

   ```c
   extern const unsigned char Gfx_SkillIcon_<Name>[];
   ```

3. 数据：`gamedata/skill-sys/skillicon.S` 加

   ```asm
   .align 2, 0
   .global Gfx_SkillIcon_<Name>
   Gfx_SkillIcon_<Name>:
   	.incbin "contents/skillsys/SkillIcon/<Name>.4bpp"
   ```

4. `.4bpp` 不用手写：`make all` 用 `%.4bpp: %.png` 规则（`Makefile`，
   `tools/gbagfx`）生成，128 字节，gitignored。

### 1.4 `gSkillInfo`

`gameinfo/skillsys/skill-info.c` 末尾追加：

```c
	[SID_ChillSkl] = {
		.msg_desc = MSG_SKILL_ChillSkl,
		.icon = Gfx_SkillIcon_ChillSkl,
		/* .msg_name = MSG_SKILL_ChillSkl_NAME,  只有想单独命名时才写 */
	},
```

表大小是 `gSkillInfo[0x400]`，不用改数组尺寸。

### 1.5 `gSkillExtraInfo`（技能参数）

`gameinfo/skillsys/skill-extra.c`：

```c
	/* ChillSkl: EFF0 = SKL taken from the enemy with the highest SKL. */
	[SID_ChillSkl] = {{ 7 }},
```

- 结构是 `i8 priv[4]`，读法 `SKILL_EFF0..3(sid)`（`include/hacks/skill-sys.h`）。
- **不登记就是 0**：如果效果按 EFF0 取数值，记得 `<= 0` 早退
  （`ChillSkills.c` 就是这么做的），否则会出现"动画播了但没效果"。
- 注释里写清每个 EFF 的含义，上一位的下一个改动者会感谢你。

### 1.6 分配与装备（不接就永远不触发）

| 类别 | 位置 | 说明 |
|---|---|---|
| 人物固定 2 项 | `gameinfo/skillsys/skill-ptable.c` | `[PID_*] = {{ sid, sid }}`，常驻 |
| 职业固定 2 项 | `gameinfo/skillsys/skill-jtable.c` | `[JID_*] = {{ sid, sid }}`，常驻 |
| 可学（公共） | `gameinfo/skillsys/skill-learn-table.c` 的 `gPidLearnCommonSkillList` | 64 槽位，**只能 append** |
| 可学（个人） | 同文件的 `sLearnSkill_<Pid>[]` | 32 槽位，**只能 append** |
| 装备 | `Unit::skills[4]` + `SkillDynStat::skills[8]` | prep 里由玩家装入 |

学习表的**下标就是存档位**，中间插一条会让读档把"学过的技能"错认成别的，
所以文件里也写了"entries may only be appended"。分配方案本身见
`docs/game-design/技能分配.md`。

只做 §1、不接分配，`SkillTester()` 对所有人都是 false，技能处于"已接线
未启用"状态——提交前要么在提交信息里写明，要么补一条分配。

---

## 2. 实现效果

### 2.1 三个 tester 别用错

| 宏 | 依赖 | 用途 |
|---|---|---|
| `SkillTester(unit, sid)` | `GetSkillList()`（含 P/J 表、装备、学习后装入的） | 地图逻辑、阶段开始、行动后 |
| `SkillFastTester(unit, sid)` | P/J 表 + `Unit::skills[]`，不建列表 | 战前 / 不想触发列表重建的地方 |
| `BattleSkillTester(bu, sid)` | `BattleUnit::skills_bitfile` 位图 | 战斗内逐击、每个回合都跑的路径 |

地图上新增的技能效果一律先用 `SkillTester()`；战斗内热路径用
`BattleSkillTester()`，它只查位图，列表在 `SetupBattleSkillList()` 时建好。
细节见 `src/Core/SkillSys/README.md`。

### 2.2 hook 的返回值语义

- **行动后**（`gPostActionFuncs`）：函数签名 `bool f(ProcPtr parent)`；
  启动一段演出后 `return true`，hook 链本帧停在这里，演出结束的下一帧
  继续后面的 hook。什么都不做就 `return false`。
- **阶段开始**（`PrePhaseFuncs`）：同上；`SpawnProcLocking()` 会把 hook proc
  锁住，演出不结束，排在后面的 pre-phase hook 都不会跑。
- **战前计算**：直接改 `PreBattleCalc_AttackerSkills()` /
  `PreBattleCalc_DefenderSkills()` 里的 `switch`，或新增函数并在
  `PreBattleCalc.c` 的调用链里插一行（注意顺序，光环在最后）。

### 2.3 proc 与演出

- `SpawnProcLocking(scr, parent)` **会立即执行脚本，直到第一条返回 FALSE 的
  指令**（`src/Common/sys/proc.c`）。如果脚本第一件事就要读"spawn 之后才填"
  的字段，脚本必须以 `PROC_YIELD` 开头：

  ```c
  static const struct ProcScr ProcScr_PrePhaseChill[] = {
  	PROC_YIELD,              /* 字段马上由调用者填好 */
  	PROC_CALL(chill_anim),
  	PROC_YIELD,
  	PROC_CALL(chill_watch_target),
  	PROC_YIELD,
  	PROC_CALL(chill_apply_penalty),
  	PROC_END,
  };
  ```

  这是本仓库最容易踩的坑：没有首帧 `PROC_YIELD` 时，`proc->actor` 还是垃圾
  指针，读出来就是随机崩溃。
- 地图技能发动动画用 `NewMuSkillAnim(unit, sid, parent, cb1, cb2)` 或
  `NewMuSkillAnimOnActiveUnit()`（`src/Core/SkillSys/SkillMapAnim.c`），
  它们 `SpawnProcLocking` 到 `parent`，动画播完才解锁。
  注意它结束时调 `Manim_Finish()` 重设 BG 层，在阶段开始这类非 action
  上下文里一般没问题，但别在它后面假设 BG 还是原样。
- 镜头用 `CameraMoveWatchPosition(proc, x, y)`（`include/bm.h`），它同样锁
  proc，调用后脚本停一帧，到位后继续。
- 演出里改状态的时机放在**镜头到位之后**（ChillSkl 的 `chill_apply_penalty`
  就是这个位置），否则玩家只看到施法者动画，不知道谁中招。

### 2.4 除法 / 取模

仓库不链 newlib 的 `libc.a`/`libgcc.a`，`/` `%` 会生成
`__aeabi_uidiv` 导致链接失败。用 `k_udiv()` / `k_umod()` / `k_udiv10()` /
`k_umod10()`（`include/hacks/klib.h`）；2 的幂常量可以直接写。百分比用现成的
`perc_of()`。改完 `nm | grep '__aeabi_.*div'` 必须为空。

### 2.5 战斗动画图标（可选）

`RegisterActorEfxSkill(round, sid)` / `RegisterTargetEfxSkill(round, sid)`
把某个回合的技能图标登记进 `BattleHit`，回合脚本会用
`MapAnimRoundAnim_DisplaySkillIcon()` 演出来。当前没有"自动注册"策略，需要
哪个回合就手动登记，注意 `round` 从 0 开始。

---

## 3. 上游 → 本仓库对照

| fe8u-cskillsys | FE6-rebuild |
|---|---|
| `include/constants/skills-*.enum.txt` → 自动生成 `skills.h` | 手写 `include/constants/skills.h` |
| `Data/SkillSys/Source/SkillInfo.c` | `gameinfo/skillsys/skill-info.c` |
| `Data/SkillSys/Source/SkillExtraInfo.c` | `gameinfo/skillsys/skill-extra.c` |
| `Contents/Gfx/Sources/SkillIcon/*.png` → 自动 `GFX_SkillIcon_*` | `contents/skillsys/SkillIcon/*.png` + 手写 `skillicons.h` + `skillicon.S` |
| `Contents/Texts/Source/kernel.txt` | `texts/skills/*.txt`（新文件 + `texts.txt` 末尾 include） |
| `Kernel/Wizardry/.../PrePhaseSkills/*.c` + `Common/PrePhaseHook/data.event` | `src/SkillEffects/PrePhaseSkills/*.c` + `src/Common/pre-phase-hook/pre-phase.c` |
| `Kernel/Wizardry/.../PostActionSkills/*.c` + `PostActionHook/data.event` | `src/SkillEffects/PostActionSkills/*.c` + `src/Common/action/post-action.c` |
| `gpStatDebuffInfos` 的 `UNIT_STAT_DEBUFF_*`（战斗中生效，持续到下次行动） | `SetDuraStatusVal()` / `Unit::debuff_*`（持久，每回合 -1，见 §6） |
| `COMMON_SKILL_VALID()` | `SKILL_IS_VALID()` |
| `NewMuSkillAnimOnActiveUnitWithDeamon()` | `NewMuSkillAnimOnActiveUnit()` / `NewMuSkillAnim()` |
| `RegisterActorEfxSkill()` | 同名，`src/Core/SkillSys/EfxSkkill.c` |

---

## 4. 验证清单

```sh
# 仓库根，先 export DEVKITPRO / DEVKITARM
make all

# 1) msg.h 只该追加，外加 MSG_COUNT +1
git diff include/constants/msg.h

# 2) 图标 4bpp 生成（16x16 4bpp = 128 字节）
ls -l contents/skillsys/SkillIcon/<Name>.4bpp

# 3) 符号确实进了 ROM
arm-none-eabi-nm fe6re.elf | grep -E 'Gfx_SkillIcon_<Name>|PrePhaseSkill_<Name>'

# 4) 没有意外引入除法例程
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'   # 必须无输出
```

游戏内测试要用户明确同意后才能跑（`AGENTS.md` §4）：优先
`./tools/emu/testmenu-tests.sh`，被测对象是纯逻辑时写成 testmenu 的同步
自检 case，而不是按键脚本。

---

## 5. 坑清单

1. **SID 插在中间**：存档、`gSkillInfo[]`、分配/学习表全部错位。
2. **文本插在 `texts.txt` 中间**：后面所有 `MSG_*` 的 id 都移一位。
3. **学习表插在中间**：学习位图和存档错位，文件里的注释已经警告过。
4. **SID ≥ 0x100**：`SKILL_ICON` 只覆盖 skill0 图标页，图标会花。
5. **图标 png 不是 16×16 或超过 16 色**：`gbagfx` 转换报错或花屏。
6. **忘记 `skillicons.h` / `skillicon.S`**：链接时报
   `undefined reference to Gfx_SkillIcon_*`。
7. **忘记 `gSkillExtraInfo`**：EFF 全是 0；效果里要 `<= 0` 早退。
8. **`SpawnProcLocking` 后立刻执行**：脚本首帧必须 `PROC_YIELD`，否则读到
   未初始化字段（§2.3）。
9. **战斗热路径用 `SkillTester`**：会触发列表重建；逐击用
   `BattleSkillTester`。
10. **`UNIT_STONED()` 目前恒 false**（`include/hacks/klib.h` 里的 todo），
    别指望它过滤石化单位。
11. **用 `/` `%` 而不是 klib**：链接失败（§2.4）。
12. **文本里出现字体没有的字符**：渲染成 `?`（§1.2）。

---

## 6. 参考实现：ChillSkl

从上游 `Kernel/Wizardry/Misc/SkillEffects/PrePhaseSkills/ChillSkills.c`
移植的完整清单，`366ef6ac` 一次提交：

| 文件 | 改动 |
|---|---|
| `include/constants/skills.h` | 末尾加 `SID_ChillSkl` |
| `texts/skills/Skills_Debuff.txt` | 新文件：名称 + 描述 |
| `texts/texts.txt` | 末尾 include 新文件 |
| `contents/skillsys/SkillIcon/ChillSkl.png` | 16×16 图（从上游 `docs/gfx` 复制） |
| `gamedata/skill-sys/skillicon.S` | `Gfx_SkillIcon_ChillSkl` + incbin |
| `gameinfo/skillsys/skillicons.h` | extern 声明 |
| `gameinfo/skillsys/skill-info.c` | `gSkillInfo[SID_ChillSkl]` |
| `gameinfo/skillsys/skill-extra.c` | `EFF0 = 7` |
| `include/hacks/skill-effects.h` | `PrePhaseSkill_ChillSkl()` 声明 |
| `src/SkillEffects/PrePhaseSkills/ChillSkills.c` | 效果本体 |
| `src/Common/pre-phase-hook/pre-phase.c` | 注册进 `PrePhaseFuncs[]` |
| `include/constants/msg.h` | `make all` 生成，只追加 |

效果实现的关键选择：

- **不抄上游的 stat debuff**，改用 `SetDuraStatusVal(unit, DURA_STATUS_SKL, -7)`：
  `Unit::debuff_skl` 是"剩余回合数"，`TickDuraStatus()` 每回合 -1，所以
  -7 → -6 → … → 0，不需要自己的计时器，也不需要 PostAction 清理钩子。
- 选目标用 `GetUnitSkill()`（有效值，含武器加成与已生效的减益），不是上游的
  裸 `unit->skl`；这样被 chill 的单位会掉到别人后面，下回合技能换人。
- 绿军算中立：只有绿军施法者会 chill 绿军（`is_chill_target()`）。

其余 6 个 Chill（Pow / Mag / Spd / Lck / Def / Res）与它共用 `s_chill_defs[]`
那张表：每个技能一个一行 wrapper，注册进 `PrePhaseFuncs[]`，效果本体只写一次，
所以加第 8 个属性只需要表一行 + wrapper 一行 + 注册一行。

## 7. 可抄的现有实现

| 想做什么 | 抄哪 |
|---|---|
| 阶段开始 + 持久减益 + 演出 | `src/SkillEffects/PrePhaseSkills/ChillSkills.c`（本文） |
| 行动后治疗 + 技能发动动画 | `src/SkillEffects/PostActionSkills/HealAfterAction.c` |
| 行动后 buff + Mu 动作 | `src/SkillEffects/PostActionSkills/AlertStance.c` |
| 战前数值（主动/被动/武器类型） | `src/SkillEffects/BattleSkills/AttackerSkills.c` |
| 范围光环 | `src/SkillEffects/BattleSkills/AuraEffect.c`、`src/SkillEffects/MapSkills/MpAura.c` |
| 菜单技能（可用性 + 执行） | `src/SkillEffects/MenuSkills/HealingFocus.c` + `SkillMenuData.c` / `SkillActionData.c` |
| getter 链挂数值 | `src/Core/UnitHooks/StatusGetter.c` |

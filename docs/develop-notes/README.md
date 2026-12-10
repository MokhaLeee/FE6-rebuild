# docs/develop-notes — 开发记录

这里放**实现层面**的设计与记录：数据结构、接口、调用点、改动方案与测试计划。

和另外两个目录的分工：

| 目录 | 放什么 |
|---|---|
| `docs/game-design/` | 玩法设计：技能数值、职业/人物分配、系统规则（不绑定具体实现） |
| `docs/develop-notes/` | 实现设计：数据布局、API、调用点、改造步骤、测试计划 |
| `docs/reports/` | 日报 / 周报 / 月报 |

留在 `docs/` 根目录的是**查阅类**文档：`memory.md`（地址空间模型）、
`banim-palettes.md` / `map-obj-palettes.md`（调色板布局现状）、`GLOSSARY.md`、
`credits.md`、`upstream-sync.md`（项目流程）、`known-issues.md`（已知但暂不处理的问题）。

## 内容

### 技能系统

- `learned-skills-design.md`：已学技能（`PidStats::learned_skills_*` + 两张学习表 +
  `LearnSkill.c` 的 API 与缓存结构）。
- `prep-skill-design.md`：prep 的 SKILL EDIT 子屏（两块列表、键位、`sub_action` 接线）。
- `battle-damage-calc.md`：伤害计算流程移植方案。
- `mapanim-skill.md`：战斗回合的技能演出（图标 / 光带 / 攻守顺序）。

### 战斗表现（banim / manim）

- `banim-commands.md`：banim 指令（C56/C57 等）的阻塞与放行语义。
- `banim-gauge.md`：banim HP/MP 条每轮资源与当前值模型。
- `banim-hpbar.md`：HP 条四层色的实现与实测颜色。
- `banim-hpcost.md`：`C07Handler_HpCost`（武器 HP 消耗）移植方案。
- `banim-triangle-attack-trim.md`：三角攻击在 banim 侧的裁剪记录。
- `map-heal-flicker.md`：地图治疗动画后单位消失 4–5 帧的排查与修复。

### 系统

- `gaiden-magic-mp.md`：Gaiden Magic 的 MP 池设计与改动记录。
- `level-cap-99-promotion.md`：等级上限 99 + 转职保留等级（方案、实现、测试计划
  已并入同一篇）。
- `unit-max-status-adaptation.md`：`UnitMaxStatus` hook 的适配现状与剩余待办。

### prep / 工具

- `prepscreen-refactor-plan.md`：prepscreen 结构 review 与重构方案。
- `testmenu-roadmap.md`：testmenu / MSS 路线图。

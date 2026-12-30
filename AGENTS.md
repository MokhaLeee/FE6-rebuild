# AGENTS.md — FE6-rebuild 工作约定

本文件对在本仓库（含任意子目录）启动的所有会话生效，与全局 `~/.dsh/AGENTS.md` 叠加；
两者冲突时，以本文件更具体的约定为准。

## 开始任务前查找指南

- 从仓库根目录查找 `agent-guides/*/SKILL.md`，先读每份文件开头的 `name` 和 `description`，按任务目标判断哪些指南适用。用户无需指定指南名。
- 动手前阅读匹配的 `SKILL.md` 并遵循其流程，按需查阅引用的资料和脚本。没有匹配项时按本文件及相关子目录的约定继续。
- 新增指南放在 `agent-guides/<主题>/SKILL.md`，在文件头写明名称和适用场景。每次按目录发现，无需维护固定清单。

## 0. 宪法（最高优先级，覆盖本文件其余条款）

- **除法/取模默认走 klib**：本仓库链接时只带 `libgba` / `libmm`
  （`-lmm -lgba`），**不链接 newlib 的 `libc.a` / `libgcc.a`**，所以
  二进制里没有任何除法例程。devkitARM GCC 为运行期除法/取模生成的
  `__aeabi_uidiv` / `__aeabi_uidivmod` / `__udivsi3` 调用没有实现，
  链接会直接失败。因此 `/` 改用 `k_udiv(a, b)`，`%` 改用 `k_umod(a, b)`
  （声明见 `include/hacks/klib.h`，实现见 `src/Common/klib/math.c`）。
- 唯一例外：除数/模数是 **2 的幂常量**（`/2`、`/4`、`/8`、`%8` 等）时
  可直接写，编译器会生成 `lsr` / `and`，不产生库调用。
  **其他常量除数不算例外**：`/10`、`/100`、`/3` 在 `arm7tdmi` + Thumb 下
  仍会生成 `bl __aeabi_uidiv`；除以 10 用 `k_udiv10` / `k_umod10`，
  其余用 `k_udiv` / `k_umod`。
- 细则：
  - klib 接口是 `u32`：运行期操作数应确认是无符号 32 位；64 位用
    `k_u64div()` / `k_u64mod()`。
  - 有符号数自行处理符号，例如 `-k_udiv(-x, n)`；禁止把负数直接传给无符号接口。
  - 除数/模数为 0 时 klib 返回 0，不要依赖该行为做分支判断。
- 判断口诀：**2 的幂常量 → 直接写；其余一律 k_udiv / k_umod（10 用 k_udiv10）。**
- 自查：改动后确认 `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 无输出。
- 范围：适用于新增代码和改动过的代码；不要求批量重写未触及的既有代码。
- **代码风格采用 Linux kernel style**：以 Linux 内核
  `Documentation/process/coding-style.rst` 为准，重点：
  - 缩进一律用 Tab（8 列），不要用空格缩进；续行也用 Tab 对齐。
  - 大括号 K&R：函数左大括号独占一行；`if` / `for` / `while` / `switch`
    的左大括号与语句同行，`} else {` 写在同一行；`switch` 的 `case`
    与 `switch` 对齐，case 体再缩进一层。
  - 指针星号贴近变量名（`struct Foo *bar`），运算符两侧留空格。
  - 单条语句不加多余大括号；一行只做一件事。行宽不做强制要求，
    长行、长字符串保持原样即可，不要为了 80 列硬折。
  - 注释优先 `/* ... */`；新增内部符号用 `lower_snake_case`，调用既有
    `CamelCase` API 时保持原名。
  - 字符串和代码里不要使用日文全角空格（U+3000）；需要空格时用
    ASCII 空格。
  - 范围：适用于新增代码和改动过的代码；不要求批量重排未触及的既有代码。
  - **要做风格迁移时先看 `agent-guides/style/`**：用 `agent-guides/style/convert.py`
    （配合 `agent-guides/style/.clang-format`）批量转换，它已经处理了初始化表、
    事件脚本、多行调用、属性宏和 `a < b >> c` 被当模板等 clang-format 的坑；
    规则清单与踩坑记录见 `agent-guides/style/SKILL.md`。**不要裸跑 clang-format**。
  - **批量风格改完必须逐行确认**：clang-format / convert.py 都会误伤宏块
    （`FOR_UNITS(..., {` 被拆行）、初始化表、移位表达式、多语句宏等；
    跑完工具后要 `git diff` 逐 hunk 对照 `git show HEAD:<file>` 的原版确认，
    再 `make all` 和回归。**只跑工具不复核的批量格式化视为未完成。**
- **提交署名（Co-Authored-By）**：凡由 AI 代理生成或参与的 commit，都记得加上自己的签名, 让别人知道是你干的活
- **报告归档**：本仓库用 `docs/reports/` 归档日报 / 周报 /
  月报（日报 `daily/YYYY-MM-DD.md`、周报 `weekly/YYYY-Www.md`、月报
  `monthly/YYYY-MM.md`），细则见 `docs/reports/README.md`。
  - 报告必要性由提交决定：**没有提交的日子不需要日报，没有提交的周 / 月不需要
    周报 / 月报**；只有 `docs/reports/` 提交的日子视为没有提交。不要因为「到了
    某一天」就催报告。
  - 报告正文**只在用户明确要求时**更新或补写（“更新日报 / 写周报”等）；
    代理不得擅自新建、改写或补全内容。
  - 每份报告开头写 `覆盖提交: <commit>` + `记录时间:` 两行锚点，记录写报告时
    对应的提交；用 `./tools/reports/stamp.sh <daily|weekly|monthly> <周期>`
    写入（省略 commit 时取当前 HEAD 上最近的非报告提交）。
  - 报告提交只含 `docs/reports/` 下的文件，不要和代码改动混在一个 commit。

## 1. 思考与表达

- 思考、分析、解释、总结一律使用**中文**；代码、路径、命令、日志、标识符保持原文。
- 先给结论，再给必要依据；不复述用户已经知道的内容。

## 2. 提交与版本控制（硬性约束）

- **未经用户明确许可，禁止任何改变历史或远端的操作**，包括但不限于：
  `git commit`、`git commit --amend`、`git push`、`git reset`、`git rebase`、
  `git revert`、`git cherry-pick`、`git tag`、`git stash drop/pop`。
- 用户说“提交 / commit”才算许可；询问、建议、沉默、说“继续做功能”都**不算**许可。
- 需要提交时，先列出准备提交的文件和提交信息，得到明确同意后再执行。
- 只读的 `git status` / `git diff` / `git log` / `git show` 随时可用。

## 3. 改动纪律

- 改代码前先读相关文件和上下文，不凭猜测改。
- 只做被要求的事：不顺手格式化、不重构无关代码、不删除或移动用户文件、不回滚未提交改动。
- 破坏性操作（删除目录、覆盖文件、`git checkout -- .`、批量清理）先确认。
- 不擅自新增依赖或升级工具链，除非用户要求。

## 4. 构建与验证

- 环境需要 `DEVKITPRO` / `DEVKITARM` 已导出；构建入口 `make all`（产物 `fe6re.gba` / `.elf` / `.sym` / `.map`，均被 gitignore）。
- **提交 patch 只做到编译通过为止**：`make all` 成功即视为验证完成，不自行追加运行期验证。
- **未经用户明确要求，禁止开始任何测试**：包括 `tools/emu/testmenu-tests.sh`、
  `tools/emu/legacy/run-tests.sh`、`./tools/emu/build.sh`，以及任何无头模拟器 / GDB 跑测。
  需要测试时先向用户确认，得到指令后再跑；不得用“涉及 ROM 行为”之类的理由自行启动。
- 用户明确要求测试时，优先用新入口 `./tools/emu/testmenu-tests.sh`（debug 构建从 testmenu
  启动；旧套件 `./tools/emu/legacy/run-tests.sh` 仍假设开机直接到标题，正在迁移，不要当作
  新测试的默认入口；首次使用需先 `./tools/emu/build.sh`）。
- **测试形态优先级（2026-12 起，取代旧的「尽量用真实按键」约定）**：
  1. **同步自检 case**：纯逻辑 / 数据 / 战斗计算，直接写进 testmenu 的 case 回调
     （如 `System → Level Cap`、`Combat Art → Self Test`），同步调 API、断言、写
     `gTestMenuProbe`；shell 只负责导航和读 probe，不产生地图操作。
  2. **章节自动事件**：需要地图 / 真实战斗时，把 setup 和断言写进 `CHAPTER_TEST` 的
     turn-1 事件（`src/Test/fixtures/test-chapter.c` 的 `EvtFunc`），用
     `gTestMenuProbe.case_id` 门控；入口选完自动执行，不需要任何按键。
  3. **真实按键脚本**：只用于被测对象本身就是 UI 的情况（菜单、动画、帮助框、目标
     选择手感），并尽量只保留必要按键，断言交给 probe。
  理由：按键脚本依赖光标位置和帧时序（战技测试里 `gKeySt->repeated` 短按不移动光标，
  白耗一轮）；断言写成 C 之后日志里的 `state/flags/value` 就是唯一判定依据。写法见
  `tools/emu/SKILL.md` §2.4，样板见 `tools/emu/testmenu/cases/20-combat-art.sh`。
- 只改文档/脚本、不影响 ROM 时，可以说明未跑构建。
- 汇报时写清楚：跑了什么、结果如何、没跑什么及原因。

## 5. 汇报与收尾

- 完成任务后说明：改了哪些文件、为什么、如何验证；不要自行提交。
- 不修改本文件，除非用户明确要求。

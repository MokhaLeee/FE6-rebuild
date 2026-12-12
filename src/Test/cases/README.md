# src/Test/cases

测试项按领域放这里。第一个领域 `game/` 已经有了；其它领域等确定后再建
`cases/<domain>/`，避免先造一堆空目录。

## 添加一个领域

1. 建 `cases/<domain>/`。
2. `<domain>_cases.c` 里定义：
   - `MenuEntInfo_Test<Domain>[]`
   - `MenuInfo_Test<Domain>`
   - 各 case 回调 `test_<domain>_<case>()`
3. `<domain>_cases.h` 里声明 `MenuInfo_Test<Domain>`（领域本地头可以放在同目录）。
4. 在 `src/Test/testmenu/testmenu_test.c` 的 `MenuInfo_TestRoot` 里加一个类别入口。
5. 在 `include/hacks/test_cases.h` 里加 `TEST_CATEGORY_<DOMAIN>` 和 `TEST_CASE_<DOMAIN>_<CASE>`。
6. 在 `tools/emu/testmenu-tests.sh` 里加对应脚本 case。

可以参考 `cases/game/` 和 `cases/save/` 的实现。

## 约定

- 每个子菜单控制在 8–10 项：`MENU_MAX_ENTRIES = 11`，屏幕也放不下更多。
- case 回调命名：`test_<domain>_<case>`。
- 开章节/放单位/给道具等公共逻辑放 `src/Test/harness/`，不要复制。
- 测试状态只写 `gTestMenuProbe`，不要再新增分散的全局变量。
- 所有实现文件用 `#if CONFIG_TEST_MENU` 包住。
- 涉及地图的测试优先复用 `CHAPTER_TEST` 和同一张测试地图，不按 case 新建章节。
- 准备画面类 case 停在 prep；地图/战斗类 case 从 prep 出撃后继续，由脚本输入区分。
- **优先用测试代码断言**（2026-12 约定）：
  - 纯逻辑 / 数据 / 战斗计算 → 写同步自检 case（回调里直接调 API，`test_probe_*`
    写结果，shell 只导航 + 读 probe），参考 `cases/combatart/` 的 `Self Test` 与
    `cases/system/` 的 `Level Cap`。
  - 需要地图或真实战斗 → 把断言放进 `src/Test/fixtures/test-chapter.c` 的 turn-1
    事件（`EvtFunc`），用 `gTestMenuProbe.case_id` 门控；参考 `TestCombatArtBattle`。
  - 只有被测对象本身就是 UI（菜单、动画、帮助框）时才写按键脚本。
- 地图单位放在 Plains（terrain=1），避免 water/cliff 和同格重叠。
- 新增/改动代码遵循 Linux kernel style（见仓库根 `AGENTS.md` §0）。

## 当前状态

- 顶层：`Start Game` / `Test`
- `Test` 第二层：`Game` / `Save` / `Test Chapter` / `Combat` / `System` / `Free Move` / `Back`
- `Game` 第二层：`Chapter 1` / `Chapter 2` / `Ending` / `Back`
- `Save` 第二层：`Write + Load` / `Write` / `Load` / `Corrupt Check` / `Suspend` / `Back`
- `Test Chapter` 第二层：`Prep` / `Prep 16` / `BM Supply` / `Back`（统一测试章节 `CHAPTER_TEST`）
- `Combat` 第二层：`Combat Art` / `Solo Anim` / `Back`
- `Combat Art` 第三层：`Self Test`（同步自检）/ `Battle Test`（turn-1 事件跑真实战斗）/ `Back`
- `System` 第二层：`Level Cap` / `Back`
- `Free Move` 第二层：`Walk Test` / `Fog Walk` / `Back`（`CHAPTER_TEST` + turn-1 事件打开 `PLAY_FLAG_FREEMOVE`；雾 case 只额外置 `gPlaySt.vision`）
- `cases/prep/`、`cases/battle/` 是旧领域，不在当前测试树里
- 其它领域待定

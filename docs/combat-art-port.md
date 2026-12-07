# Combat art（第一期）

> 状态：第一期已落地（`make all` 通过，未做模拟器验证）。
> 参考：`~/fe8u-cskillsys-kernel` 的 `Kernel/Wizardry/Core/CombatArt/` 与 `docs/CombatArt.md`。
> 相关：`docs/battle-damage-calc.md`（伤害管线）、`include/hacks/combat-art.h`（数据模型）、
> `docs/map-obj-palettes.md`（地图 OBJ 调色板总表，战技名块用了 9 / 6）。

## 0. 结论

fe8u 那套「数据驱动 + 一堆 `switch (cid)` + 重写目标选择」的系统，在 FE6-rebuild 里换成了：

- **数据驱动**：普通 art 只有一行 `struct CombatArtInfo`；
- **状态挂在 `BattleUnit` / `gAction`**，不再有全局单例，也不需要手动 reset；
- **复用现成流程**：art 列表 → 原版 `MapSelect` 目标选择 → 原版战斗预览/实战；表现层留给后续期；
- **表现层暂不复用**：manim/banim 的 art 图标演出、预览里的 art 名与消耗、状态画面都在后续期。

## 1. 第一期范围

| 能力 | 状态 |
|---|---|
| art 信息表 / 武器表 / 角色 / 职业 / 通用等级表 | ✅ |
| 单位 art 列表（按武器种类、等级、耐久过滤，带缓存） | ✅ |
| 单位行动菜单「戦技」命令 + art 列表 | ✅ |
| 战前数值修正（atk/def/hit/avo/crit/dodge） | ✅ |
| 效果（`eff_list`，复用 JList） | ✅ |
| 魔法化（不改 `weapon_attributes`） | ✅ |
| 双击规则（禁 / 按速度 / 强制） | ✅ |
| 每次攻击一次性 MP 消耗（`mp_cost`，主代价） | ✅ |
| 每击武器耐久消耗（`cost`，辅代价，数据全为 1） | ✅ |
| 战后 debuff（耐久型，可选 AoE） | ✅ |
| 特殊 art 钩子（战前 / 每击） | ✅ |
| 射程修正（目标列表 + 战斗射程校验 + 行动范围预览） | ✅ |
| 预览显示 art 名 / 消耗 ×N | ❌ 第三期 |
| 目标选择里 SELECT 切 art（含无战技） | ✅ 第二期 |
| manim/banim art 演出、状态画面 | ❌ 第三期 |

### 1.1 射程展示的口径

art 的射程只在地图上的「可能攻击范围」里出现；具体的 `GetItemMaxRange()` 仍然是
「武器基础射程 + 战斗单位当前 art」（地图单位没有当前 art，所以它读到的是基础射程）。

| 展示 | 是否含 art 射程 | 实现 |
|---|---|---|
| 行动菜单「攻撃」hover | 否 | 普通攻击的射程，保持原版 |
| 「戦技」武器菜单每行 hover | 是（该武器 art 的并集） | 武器射程 ∪ `GetCombatArtReach()` |
| 「戦技」进目标选择的目标表 | 是（武器 ∪ 该武器 art） | `ListWeaponAndArtTargets()` |
| 行动菜单「戦技」hover | 是（所有可用 art 的并集） | `GetUnitCombatArtReach()` |
| art 列表每行 hover | 是（该 art） | `GetCombatArtReach()` |
| 选完 art 进目标选择时的红范围 | 是（该 art） | `GetCombatArtReach()` 建的 mask 留在 `gMapRange` |
| 按 A 选人后的「移动 + 攻击」预览 | 是（并集） | `BuildUnitCompleteAttackRangeExt()` |
| 武器射程字符串 / 物品说明 | 否 | `GetItemMaxRange(item, NULL)`，武器自身属性 |
| 敌方威胁范围 / AI | 否 | 敌人暂不会用 art；AI 仍按武器射程算 |

`GetItemMaxRangeForArt(unit, item, cid)` 是给这些调用方用的显式版本：它基于
「基础射程」加 cid 的加成，避免对已经带着 art 的战斗单位再算一遍而重复叠加。

## 2. 数据模型

`include/hacks/combat-art.h`：

```c
struct CombatArtInfo {
	const u8 *icon;        /* 16x16 4bpp，NULL 时回落到武器种类图标 */
	const u8 *eff_list;    /* 0 结尾的职业 id 列表，NULL = 无特效 */
	const struct CombatArtEffect *effect;

	u16 name, desc;

	i8 range_bonus;
	i8 atk, def, hit, avo, crit, dodge;
	i8 param_a, param_b;   /* effect 钩子的参数，对齐 SKILL_EFF0/1 */

	u8 cost;               /* 每击消耗的武器耐久；1 = 与普攻相同，0 = 不磨损 */
	u8 mp_cost;            /* 每次攻击一次性消耗的 MP；0 = 免费 */
	u8 wtype;              /* ITEM_KIND_*，或 COMBART_WTYPE_ANY */
	u8 double_attack;      /* COMBART_DOUBLE_* */
	u8 magic_attack;

	u8 debuff_type;        /* enum dura_status_type */
	i8 debuff_val;         /* 0 = 无 debuff；负数 = 下降 */
	u8 aoe_debuff;
};
```

- 数据放 `gameinfo/combatart/`，走 `GAMEINFO_DATA` + `src/reloc/Reloc.S` 的 `gpCombatArt*` 单元格。
- 获取来源三种：角色/职业/通用「等级表」（`gCombatArtRankPTable` / `JTable` / `DefaultTable`，按 `[武器种类][等级]` 稀疏填写）、武器表（iid → cid）。
- 技能授予 art 暂未接入：FE6 每单位只有 8 个技能槽，把 art 塞进技能会挤占真实技能；后续要做的话是给列表再加一个 provider，不影响现有结构。

### 2.1 代价：MP 为主，耐久为辅

**2026-12 改版**：战技的主代价从「每击几点耐久」换成「每次攻击一次 MP」，
完整设计见 `docs/game-design/combat-art-mp.md`。要点：

- `mp_cost` 在**真实战斗入口**（`BattleGenerateRealInternal()`，紧接
  `battle_take_actor_art()`）一次性扣除，扣在 `gBattleUnitA.unit.mp` 上，
  由已有的 `battle_to_unit_hook()` 写回真单位。**不按 hit 计**，所以强制双击 /
  勇者 / 追击都不会翻倍；预览（simulation）不付。
- 价格唯一入口是 `GetCombatArtMpCost()`，内部走 gaiden 的减费阀门
  `GetUnitMpCostReduction()`（自身 `MpCostDown` + 3/2/1 格阶梯光环，
  上限 3、最低 1），所以物理职业吃法师光环的减费。
- `cost`（耐久）保留，但数据全部回到 1，即「用战技和普攻一样磨损一刀」。
  `GetCombatArtWeaponCost()` 一行未改，`ITEM_ATTR_UNBREAKABLE` 仍然免费。
- 付不起的 art 在**五处**被过滤：行动菜单「戦技」是否显示、远目标判定、
  武器菜单行、进目标选择的自动选档、SELECT 切换环。MP 在地图侧才会变，
  所以「选的时候付得起 = 打的时候付得起」。
- 目标选择的名块右侧显示**实际价格**（蓝色数字，已算减费）。

## 3. 状态与生命周期

| 状态 | 位置 | 谁清 |
|---|---|---|
| 待使用的 art | `gAction.combat_art`（原 0x17 空字节，结构体大小不变，随中断存档） | 实战入口消费后清；取消目标选择时清 |
| 本次战斗的 art | `BattleUnit.combat_art`（追加在 0xFE 后，结构体仍是 0x100） | `InitBattleUnit()` |
| 单位 art 列表 | `sCombatArtList`（EWRAM，单槽） | 签名不匹配时重建；签名含 pinfo/jinfo/level/id/items/wexp |

没有 fe8u 的 `gCombatArtStatus`、`sSelectedComatArtIndex`，也没有 6 处手动 `ResetCombatArt*`。

要点：`BattleUnit.combat_art` 必须在 `SetBattleUnitWeapon()` **之前**赋值，因为射程校验（`CanItemReachDistance`）和魔法判定（`IsMagicAttack`）都要读它。

## 4. 战斗接入点

| 位置 | 改动 |
|---|---|
| `BattleGenerate.c` | 实战从 `gAction` 取 art 并清；模拟只读（预览用同一份计算） |
| `UnitHooks/BattleUnit.c` | `InitBattleUnit()` 清 art（包括 `unit == NULL` 的障碍物路径） |
| `PreBattleCalc.c` | `PreBattleCalc_CombatArt()` 数值修正 + `IsCombatArtEffectiveAgainst()` 特效回退 |
| `StrMag/strmag.c` | `IsMagicAttack()` 认 art 的 `magic_attack`，不动 `weapon_attributes` |
| `BattleOrder.c` | `CheckCanTwiceAttackOrder()` 认 `double_attack` |
| `BattleHit.c` | 每击按 `GetCombatArtWeaponCost()` 循环扣耐久（数据已回到 1，机制保留） |
| `BattleDamage.c` | 每击钩子 `CombatArt_OnHit()`（血契类 art） |
| `WeaponRange/range-getter.c` | `GetItemMaxRange()` 加战斗单位的 art 射程；`GetItemMaxRangeForArt()` 是显式 cid 的版本 |
| `WeaponRange/range-display.c` | `BuildUnitCompleteAttackRangeExt()` 让「移动+攻击」预览带上 art 并集射程 |
| `action/post-action.c` | 战后 debuff `PostActionCombatArtDebuff()` |
| `DuraStatus.c` | 修 `DURA_STATUS_DEF` 写错 sign 字段的老 bug（否则 DEF debuff 会改到 RES 的符号） |

## 5. UI

- 单位行动菜单新增「戦技」：条件 = 未行动、至少一个 art（按 art 射程）有目标，且满足其一：
  - 「攻撃」不可用（普攻/弩车都没有目标）——普攻完全够不到时作为替代出现；
  - 或存在**普攻够不到、但某个 art 够得到的目标**（`CombatArt_HasFarTarget()`：把武器射程并集
    摊成 32x32 位图，再检查 art 目标是否落在外面）。
  这样「攻撃」可用、但旁边还有只有战技能打到的敌人时，「戦技」仍会保留；没有这种远处目标时才隐藏。
  **不要**用 `UNIT_ATTR_BALLISTA` 当「正在用弩车」的判断：它是「可以操纵弩车」的职业能力
  （弓手、狙击手都有），拿它过滤会把所有弓系的「戦技」全部隐藏。art 永远用背包武器
  开普通战斗，不会走 `ITEMSLOT_BALLISTA` 分支。
- **「戦技」流程与「攻撃」一致：先选武器，再进目标选择**（`src/Core/CombatArt/combat-art-menu.c`）：
  - 第一层是武器菜单（`sCombatArtWeaponMenuInfo`）：只列「**该武器授予的 art 里至少一个能打到目标**」
    的武器——判定用 art 射程，不看武器自身射程，所以「攻撃」菜单因为普攻打不到而没有目标时，
    「戦技」仍然可用；行是普通武器行，hover 范围 = 武器射程 ∪ 该武器 art 射程；
  - 选中武器 → `UnitEquipItemSlot()` 换到 `INV0` → 用 `ListWeaponAndArtTargets()`（武器 ∪ art）
    建目标表 → 自动把 `gAction.combat_art` 设成**第一个能打到列表头目标的 art** →
    `StartMapSelect(&MapSelectInfo_Attack)`；
  - 目标选择里 SELECT 切 art 环（含「無戦技」）；B 与「攻撃」一致，直接退出目标选择
    （原来 B 回 art 列表的 `CombatArtMenu_ReopenOnCancel()` 已删除）。
  - 同一把武器授予多个 art、或同一 art 由多把武器授予时，玩家都能先选武器
    （旧单级列表永远用第一把授予该 art 的武器）。
- 武器菜单的行就是普通物品行（`DrawItemMenuLine`），R 是物品帮助；art 图标调色板
  `GetCombatArtIconPalette()` 目前没有菜单在用，自检 case 仍覆盖它。
- **目标选择内按 SELECT 切 art**：上下左右键仍然原版在目标之间移动，**只有 SELECT** 用来切
  combat art，且总是沿环「下一个」。**环的最后一档是「无战技」**（普通攻击）：
  切到它就清 `gAction.combat_art`，用装备武器的**基础射程**重建目标表（`ListAttackTargetsForWeapon()`），
  预览回到普通攻击数值；名块仍然保留，名字位置显示「無戦技」，A 提示/SELECT 键帽不消失
  （还能按 SELECT 切回去）。只接受「换过去以后
  还能打到光标所在格」的档位（art 用 `GetCombatArtReach()`，无战技用基础射程），所以光标永远不会跳；
  没有档位满足条件（只有 1 个 art 且无战技射程也不够，或其余 art 射程不够）时，这次 SELECT
  当作没发生。切成功后重建目标表（光标留在原地）、
  重绘红色范围、刷新战斗预览、播放切换音；如果 R 描述框开着，切到无战技时会关掉它（没有 art 描述）。
  逻辑在 `CombatArt_SwitchArtForTarget()`（纯函数，可用测试代码断言；返回值 CID_NONE + `*plain_out`
  才是「切到无战技」，CID_NONE 单独出现表示没有可切的档位），`AttackMapSelect_SwitchArt()` 只做装备槽切换、
  `active_target` 重指、`EndLimitView/StartLimitView` 和预览刷新。
  **普通「攻撃」的目标选择也走同一套**：名块同样显示（无 pending art 时写「無戦技」），
  单位有可用 art 时 SELECT 也能从「無戦技」切进 art 环（所以普通攻击可以临时换成战技，再按 SELECT
  切回普通攻击）——attack 和 combat art 两个入口的 target select 因此完全一致，不需要记录
  “本次目标选择来自哪个入口”的状态。没有可用 art 的单位 SELECT 保持原版。
  `MapSelectInfo` 为此新增 `on_move_input` 钩子：`HandleMapSelectSwitching()` 处理左右键和 SELECT 之前先问它
  （本作钩子只消费 SELECT，左右键返回 0 走原版移动），
  返回非 0 表示按键已被消费（不动光标）；返回 0 或钩子为空时走原版目标移动。
- **目标选择内按 R**：有 `gAction.combat_art` 时显示该 art 的描述面板（描述里已带 +Mt/+Hit/+Crit、
  特效和 debuff 数值）；没有 art 时保持原版的 HP 帮助框。
- **当前 art 名常驻显示**：进入目标选择后，在预览面板没有占用的那一侧显示当前 art 名
  （`CombatArtBox_Show/Redraw/Hide`，`src/Core/CombatArt/combat-art-box.c`）。**分两层画**：
  - 所在侧从 `BattlePreview_GetPanelSide()` 取**反**：预览面板实际在右（目标正好在屏幕正中时
    原版默认也是右）则名块在左，面板在左则名块在右。不要自己再按单位坐标算一遍——面板在
    内容刷新前会保持旧侧，两套判断可能给出同一侧，名块就会和预览面板打架。
  - **BG2**：圆角块本身，画法照抄 promotion 右侧窗口（5 个自绘 tile：实心 + 四角），
    `SetBlendAlpha(8,8)` + targetA=BG2、targetB=BG3+OBJ，让地图和单位从块里透出来；
  - **BG0**：art 名文字。BG0 不在 targetA/targetB 里，所以**完全不参与混合、保持不透明**，
    压在块上清晰可读。
  块每次 switch-in 都重画；文字每次重写。整个窗口的状态只有 **1 字节 EWRAM**（`sBoxState`：宽度 5 bit、
  所在侧 1 bit、原 BG2 使能 1 bit），文字用的 `struct Text` 是局部变量、固定 chr 槽，不再常驻。
  SELECT 切完名字跟着变；切到「无战技」时块仍保留，名字位置显示 `TEXT("無戦技", "No Art")`
  （`CombatArtBox_Show()` 在 `cid` 无效时用它），这样玩家能看出当前是普通攻击档。
  目标选择结束（`AttackMapSelect_End`）时清 BG2、清文字并还原 blend。
  **为什么不用帮助框**：帮助框是 OBJ 精灵盒，而 GBA 的 alpha 混合按整层生效（`BLDCNT` 只能选
  BG0-3/OBJ/backdrop），给 OBJ 开混合会把地图单位、光标、飘字一起变淡；BG2 上只有块和攻击范围
  方块，混合只作用于这两者。
  **BG2 同时承载 LimitView 的攻击范围**（`PutLimitViewSquare(gBg2Tm, ...)`），所以**不能
  `TmFill(gBg2Tm)` 清整层**——切战技时 `AttackMapSelect_SwitchArt()` 里的 `StartLimitView()`
  刚把红范围画进 BG2，接着 `on_switch_in` 的 `Show()` 一清，范围就整个消失（之后只有相机滚动补
  的列/行会重新出现）。现在 `Show()`/`Hide()` 调 `box_repaint_range()`：按当前相机窗口把范围方
  块重画一遍，再把块压在上面；块本身每帧在 `box_button_loop` 里重画，防止相机滚动时
  `RenderMapColumn/Line` 把范围方块盖到块上。混合是整层生效，所以块显示期间范围方块也会跟着
  半透明（8/8），这是同层共用的代价。
  **注意**：战斗预测面板滑动时会 `TmFill` 清掉 BG0/BG1（`BattlePreview_LoopSlideIn/Out`），
  所以滑入结束时调 `CombatArtBox_Redraw()` 把名字补回来，否则面板换边后文字会丢。
- **SELECT 键贴图**：art 名块下面放的是 fe8u prep 的 Select 键帽贴图（`PrepUnit_DrawSMSAndObjs`
  里那颗），不是文字：素材是 `gamedata/ui/combat-art/Img_CombatArtSelectButton.png`
  （4bpp + 16 色 `Pal_MapBattleInfoNum` 调色板，PNG 由 gbagfx 生成 `.4bpp`/`.gbapal`）。
  - 键帽 28×10，放在一块 32×16 的 OBJ 块里（第 3~12 行），用 `Sprite_32x16` 画；
  - **紧贴名字块下边框、右对齐名字块右边缘**：OBJ 块顶 = 名字块底 − 3，键帽第一行正好落在
    名字块底边上，没有空隙；x 右对齐到名字块右边缘；
  - tile 放 OBJ chr `0x300`（第二行在 `0x320`）、调色板用 OBJ pal `9`。**OBJ 的 tile 是 32 个一行
    的 2D 排列**：32×16 精灵的第二行 8px 在 chr+0x20，不在 chr+4（照 chr+4 摆会只显示上半截）；
    `0x300` 这一带地图场景没人用（banim 才用），目标选择期间空闲；
  - 精灵层每帧重建，所以由一个 `PROC_REPEAT` 小 proc（`sProcScr_CombatArtBoxButton`）每帧
    `PutSprite`，位置每帧从 `sBoxState` 重算，名字块换边时键帽跟着走；`Hide()` 里 `Proc_EndEach`；
  - **键帽左边还有一颗 A 键提示**：就是 config 画面 anim=個別 时旁边那颗，用
    `PutSysAButton()` 原样画（config 的 16×16：手 + 星芒 + A 键帽，两帧跳动）。
    调色板用 icon palette 1，但装在 OBJ pal `6`（config 用 pal 2，而 pal 2 在目标
    选择里是战斗预测的倍率箭头，不能动）。注意 `ApplyIconPalette()` 的第二个参数是
    **gPal 组号（0..31）**，写 OBJ 6 要传 `0x10 + 6`；传 6 会落到 BG 6（地图
    tileset 的第一组），既让图标读到旧色、也会把地图染色；
  - 键帽用 OBJ pal `9`、A 提示用 OBJ pal `6`，两个都是 face 槽：`Show()` 第一次
    显示前 `box_save_pals()` 备份，`Hide()` 里 `box_restore_pals()` 还原，离开目标
    选择后不会污染地图调色板；
  - **键帽已接功能**：目标选择里按 SELECT 切到下一个战技（等效右键，见上面 `on_move_input`）。
  R 的描述框锚点从「名字块左下角」下移到「键帽下方」，否则会盖住贴图。
- R 的描述框仍是帮助框：调 `StartHelpBox()` 之前必须 `LoadHelpBoxGfx(NULL, -1)`
  （加载 `Img_HelpBox` 到 OBJ VRAM + `Pal_HelpBox`），否则会用到上一个盒子的 tile/调色板，
  颜色/图案就是错的。
- 战斗预览（BKSEL）的数值本来就按 `gAction.combat_art` 走 `BattleGenerateSimulation()`，切 art 后
  通过 `on_switch_in` 重算；预览面板本身**不显示 art 名**（面板 TSA 没有空行，要做得改 TSA）。

## 6. 验证

- 构建：`bash -lc 'cd ~/FE6-rebuild && make all -j8'`。
- 除法自查：`arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'` 无输出。
- 结构体大小：`gBattleUnitB` 与 `gBattleUnitA` 仍相差 `0x100`。
- 常驻测试（代码驱动，不需要按键）：
  - `Test → Combat Art → Self Test`：同步跑 roster / 过滤 / 射程 / 战前修正 /
    魔法化 / 双击 / 耐久 / MP 定价与扣费 / HP 消耗 / debuff / 图标调色板，
    `fails=0` 即全过。
  - `Test → Combat Art → Battle Test`：选完入口后由 `CHAPTER_TEST` 的 turn-1 事件
    直接调 `BattleGenerateReal()` 打四场真实战斗：4 格外普通弓射不到、战技射得到；
    战技每击扣 1 耐久（46→45），并且**整场只扣一次 5 MP**（30→25）；
    3 格外两者都到、战技多 +1 攻。
  - 跑法：`./tools/emu/testmenu-tests.sh --case 20`（`--list` 看全部）。
- 注意：弓手职业自带 `SID_RangeBonusBow1`（射程 +1），所以铁弓基础是 1..3，
  CurvedShot 是 1..4；写测试时不要按「铁弓 1..2」算。
- 注意：夹具单位的 MP 是 0（`ClearUnit()`）或测试章节写死的值，
  战技改成付 MP 后**必须先给单位配 MP**，否则 art 会在战斗入口被丢掉
  （`docs/game-design/combat-art-mp.md` §12.1）。

建议手测（UI 手感）：

1. 罗伊（剑 E）应出现「戦技」，选 Wrath（5 MP）后目标选择/预览数值 +5 攻 +10 命中，
   名块右侧显示 `5`；
2. Soulblade（Slim Sword 授予）应打 RES，且预览威力随之变化；
3. CurvedShot 应把弓的射程再 +1，并且目标列表里能选到最远格的敌人；
4. SwiftStrikes 应强制双击（预览/实战回合数一致），耐久按每击 1 扣、MP 只扣一次；
5. ShatterSlash 命中后目标 DEF -3（回合开始递减）；
6. MP 不够时「戦技」命令整体消失，普攻不受影响；
7. 目标选择里按 SELECT 只会停在付得起的 art 上；
8. 目标选择按 B 应回到 art 列表，且不残留 art。
9. Wolt（弓 D）现在有 **CurvedShot（射程 +1，1..4）** 和专属 **Long Shot（射程 +2，1..5）**
   两个 art，开局两个都能用（最近的敌人在 4~5 格）：行动菜单「戦技」→ 武器菜单只有铁弓 →
   进入目标选择时自动是 CurvedShot，按 SELECT 切换，名字框会变，预览的射程/数值也会变；
   对着 4 格外的敌人选 CurvedShot 再按 SELECT 切 Long Shot，目标保留（Long Shot 更远），
   再按 SELECT 切回去时 CurvedShot 也打得到 5 格，同样保留。
   继续按 SELECT 会走到环尾的 **「无战技」**：名块框保留、名字位置显示「無戦技」，预览变普通攻击、
   红范围回到武器基础射程；再按 SELECT 又能切回 art。左右键全程都是原版移动目标，光标始终留在原格。
10. 让一个有远射程 art 的弓手对着 4 格外的敌人（铁弓基础 1..3、CurvedShot 1..4）：
   - 行动菜单「攻撃」应没有目标/不可用（原版行为），但「戦技」应出现；
   - 「戦技」→ 武器菜单只列铁弓 → 选中后目标选择自动是 CurvedShot，预览/实战按战技算；
   - 目标选择里 SELECT 可切「無戦技」/别的 art，B 直接退出（与「攻撃」一致）。

## 7. 后续期

- **第二期（已完成，2026-12）**：`MapSelect` 内 **SELECT** 切 art（左右键保持原版移动目标）
  （`CombatArt_SwitchArtForTarget` + `AttackMapSelect_SwitchArt`，经新的
  `MapSelectInfo::on_move_input` 钩子），环尾是「无战技」；只有能打到当前目标的档位才接受，
  打不到就让 SELECT 当作没发生；
  R 显示 art 描述面板。
  **普通「攻撃」入口复用同一套**：名块照常显示（无 art 写「無戦技」），有可用 art 的单位
  SELECT 也能切进 art 环，两个入口的 target select 外观与操作一致。
  **「戦技」入口先选武器再进目标选择**（与「攻撃」一致）：武器菜单按该武器 art 射程过滤
  （`GetCombatArtListForItem()`），`ListWeaponAndArtTargets()` 建目标表，选中武器时自动设第一个
  可达 art；目标选择按 B 直接退出，不再回 art 列表。行动菜单里它不再和「攻撃」重复：
  **「攻撃」不可用，或存在普攻够不到、art 够得到的目标时才显示**；只是普攻能打近敌时隐藏。
  测试：case 20 的 Battle Test 增加段（4 格外只能留在 CurvedShot、3 格内 CurvedShot/Encloser
  互切、无战技档位、钩子的消费与回落、上下键不经过钩子）。无战技档位下名块保留并显示「無戦技」，
  这条只影响 UI，不在同步测试里断言。
  数据上 Encloser 的 `range_bonus` 归 0（CurvedShot 才是 +1 射程的 art），这样两把弓 art 的
  目标表才不同，切换逻辑才有可验证的差异。
- **第三期**：manim/banim 的 art 演出（复用 `RegisterActorEfxSkill` 通道或给 `BattleHit` 加 art 字段）；
  状态画面 art 页；BKSEL 面板里直接显示 art 名 / `mp_cost` / 特效标记（需要改面板 TSA 或加行）。
- **代价改版（已完成，2026-12）**：主代价换成「每次攻击一次性 MP」，耐久降为辅助
  （数据全为 1）。定价、支付点、五处门槛、名块价格见
  `docs/game-design/combat-art-mp.md`；物理职业 MP 上限/回复同时整体上调。
- 已知缺口：预览的「特效」标记仍只看武器；`BATTLE_HIT_MAX = 20` 下强制双击 + 勇者要留意回合上限；
  AI 暂不会用 art。

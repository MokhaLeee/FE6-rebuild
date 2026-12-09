# Max Status Hook：适配现状与剩余待办

> 状态：P0 / P1 已完成（未提交）；P2 / P3 待办。
>
> 相关实现：`src/Core/UnitHooks/UnitMaxStatus.c`、
> `gameinfo/lvup/maxstatus.c`、`include/unit.h`（`struct UnitMaxStatusConfig`）。

> 注：本文提到的 `src/Core/Statscreen/vanilla-screen/` 下的单位 statscreen 文件
> （`page1.c`、`page2.c`、`pageleft.c`、`misc.c` 等）已在
> `2d7915c statscreen: drop the vanilla unit stat screen` 中删除。下面这些条目保留原文作为
> 当时的分析记录，对应改动现在只需要落在 `src/Core/Statscreen/modern-screen/` 和
> `src/Common/unit/`。

---

## 1. 背景

`GetUnitMaxStatusHp/Pow/Mag/Mp/Skl/Spd/Lck/Def/Res/Mov/Con()` 取代了原来的
`UNIT_*_CAP` 宏，在职业上限（`jinfo->max_*` / 固定 20·25·30·15）之上叠加
`gUnitMaxStatusConfigTable[pid]` 的每角色修正，其余属性统一夹到
`UNIT_STATUS_MAX = 120`；MP 例外，夹到 `UNIT_MP_MAX = 99`（SUS 已改成整字节存 MP，
99 是状态栏两位数字的上限）。

`Mp` 是后来补上的：职业上限放在独立数据 `gClassMaxMpConfigTable[jid].mp`，
角色修正放在 `UnitMaxStatusConfig::mp`。MP 只是法力池上限，**没有成长**，
不参与升级判上限（`checkcap.c` 不处理它），也不进 `growth_mag` 之类的成长表。

目前表里只有 Lilina 的修正；其他属性实际上限仍在 20~30，MP 已按职业配到
0~15，代码继续为「上限配到 100+」做好准备。

---

## 2. 已完成的改动

### 2.1 P0：`GetUnitMaxStatusSkl()` 取错字段

`src/Core/UnitHooks/UnitMaxStatus.c`：技师上限加的是
`gpUnitMaxStatusConfigTable[pid].mag`，已改为 `.skl`。

影响：修复前 Lilina 的 `mag +5` 会被算进技上限，而她的 `skl +2` 不生效。

### 2.2 P1：属性条不再写死 30 点满值

两套状态画面的属性条原来按固定 30 点归一化：

```c
if (total > 30)
    total = 30;
...
k_udiv(max * 41, 30)
```

`max` 已经是 hook 返回值，但 `max > 30` 时 `max * 41 / 30` 会把条画到
6 格之外。

改为：

```c
int scale = (max > 30) ? max : 30;
...
if (total > scale)
    total = scale;
...
k_udiv(max * 41, scale)
```

即：上限仍在 20~30 时保持原版的统一 30 尺度（观感不变）；上限被配置抬高
后，该属性改用自身上限作为满条尺度，条长不会溢出。

改动位置：

- `src/Core/Statscreen/vanilla-screen/page1.c`（已删除）：`PutStatScreenStatWithBar()`
- `src/Core/Statscreen/modern-screen/draw-pages.c`：`mss_put_stat()`

### 2.3 P1：升级加减值支持 3 位数

`PutNumberBonus()` / `mss_PutNumberBonus()` 原来只区分 1 位和 2 位
（`number >= 10 ? 2 : 1`），3 位数会盖住 `+` / `-` 号；负数分支还用了
`number >= 10` 判断负数，实际上永远走 1 位偏移。

两个函数现在都按绝对值取位数：

```c
value = (number < 0) ? -number : number;
digits = (value >= 100) ? 3 : (value >= 10) ? 2 : 1;
```

改动位置：

- `src/Core/Statscreen/NegativeStatBoosts/NegativeStatBoosts.c`
- `src/Core/Statscreen/modern-screen/draw-pages.c`

### 2.4 验证

- `make all`：通过（`fe6re.elf` / `fe6re.gba` 均重新生成）。
- `arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'`：无输出。
- 未跑模拟器测试（按仓库约定，未经要求不启动测试）。

---

## 3. 待办：P2（上限超过 99 后的 3 位数显示）

`PutNumber()` 从末位向左写，现有布局普遍按 2 位数预留空间。上限配到
100~120 后，下列位置会覆盖标签或边框。行号仅为当前快照，改动前请按函数名
重新定位。

| 位置 | 冲突点 | 建议 |
| --- | --- | --- |
| `src/Core/Statscreen/vanilla-screen/page1.c`（已删除）：`PutStatScreenStatWithBar()` | 数值右端 `x = 5`，3 位占 3~5，与 `Str` 等 3 字母标签（1~3）重叠 | 数值右端右移，或标签缩到 2 字母 |
| `src/Core/Statscreen/modern-screen/draw-pages.c`：`mss_put_stat()` | 同上 | 同上 |
| `src/Core/Statscreen/modern-screen/draw-pages.c`：`put_upage()` HP | current 右端 `+3`（3 位占 `+1..+3`）撞 HP 图标；max 右端 `+6` 撞 `/`（`+4`） | HP 区整体右移或加宽 |
| `src/Core/Statscreen/vanilla-screen/pageleft.c`（已删除）：HP 行 | max 右端 `x = 7`，3 位占 5~7，撞 `/`（`x = 5`） | 同上 |
| `src/Core/Statscreen/vanilla-screen/page2.c`（已删除）：Atk/Hit/Crit/Avoid | Crit/Avoid 右端 `x = 15`，3 位占 13~15，与 4/5 字母标签尾部重叠 | 数值右移或标签缩写 |
| `src/Core/Statscreen/modern-screen/draw-pages.c`：`put_rpage2()` | Atk 右端 `x = 8`，3 位占 6~8，撞 `Attack` 末字母 | 同上 |
| `src/Common/unit/unitlistscreen.c`：HP 行 | max 右端 26，3 位占 24~26，撞 `/`（24） | 与部队列表其它改动一起处理 |
| `src/Common/unit/unitpanel.c`：`DrawUnitHpText()` | current 右端 32px、max 右端 56px，3 位分别撞 `ＨＰ` 和 `／` | 调整 `Text_InsertDrawNumber*` 的 x |
| `src/Core/BattleSys/Source/battlepreview.c` | 全程 `PutNumberTwoChr()`（只特判 100），HP 120 / 攻击 >100 会画出 2 格窗口 | 新增 3 位绘制或改布局 |
| `src/Core/Lvup/lvupfx-efx.c`：`EkrLvup_InitStatusText()` | `InitText(..., 2)` 只分配 2 格字形，3 位会写进前一个 text 的区域 | 宽度改 3 并调整起点 |
| `src/Common/manim/manim.c`：`PutManimLevelUpStat()` | 数字固定从 `+4` 向左写，3 位撞属性标签 | 调整偏移 |
| `src/Common/map/bmfx.c`：装备信息面板 | Atk/Hit/Crit/Avo 右端 `0x20+4` / `0x50+4`，3 位压到标签 | 调整 x |
| `src/Core/Promotion/PromotionUI.c`：`Promo_DrawStats()` | `PutNumberBonus(deltas[i])` 已支持 3 位，但布局只留 2 格 | 视觉确认即可 |

另外需要确认的产品决策：

- `BATTLE_MAX_DAMAGE = 99`（`include/configs/configs.h`）是否跟随属性上限调整；
  不调的话战斗动画/预测的伤害仍是 2 位，属性值本身才可能 3 位。

---

## 4. 待办：P3（结构与数据风险）

1. **`UNIT_STATUS_MAX` 重名**
   `include/hacks/klib.h` 的 `enum UnitStatusIdxRef` 已经有一个
   `UNIT_STATUS_MAX = 9`；`UnitMaxStatus.c` 又 `#define UNIT_STATUS_MAX 120`。
   `include/hacks/lvup.h` 的 `struct JobGrowthEnt { i8 st[UNIT_STATUS_MAX - 1]; }`
   目前靠 include 顺序才没被改成 119 字节。建议把 120 改名为
   `UNIT_MAX_STATUS_CAP` 之类。

2. **`i8` 余量**
   `struct UnitMaxStatusConfig`、`struct Unit` 的 `max_hp/pow/...`、
   `MsaPackedUnit` 都是 `i8`，120 已接近 127 上限。若要继续提高
   `UNIT_STATUS_MAX`，需要同步扩宽这些字段（并处理存档兼容）。

3. **HP 上限仍写死在 `UNIT_HP_CAP`**
   `include/unit.h` 的 `UNIT_HP_CAP` 仍按阵营 60/80，
   `GetUnitMaxStatusHp()` 只是在其上加 config；`jinfo->max_hp` 没有参与。
   若想按职业配 HP 上限，需要改 hook 本身。

4. **MOV 上限放开会影响地图逻辑**
   `GetUnitMaxStatusMov()` 允许到 120，但 `bonus_mov` 直接参与移动范围计算
   和范围框显示，不只是数值 UI。放开 MOV 上限前要单独检查移动范围绘制。

5. **`bonus_con` / `bonus_mov` 下限**
   `UnitCheckStatOverflow()` 只做了上限夹取；配置表给负修正且低于
   base 时，`bonus_*` 可能变负。是否允许负值需要明确。

6. **3 位数布局的整体方案**
   P2 里逐处挪位置只是打补丁；如果确定要全面支持 100+，建议先定一个
   统一方案（例如所有属性区预留 3 格、或改用更窄的数字字形），再统一改。

---

## 5. 相关文件

- 实现：`src/Core/UnitHooks/UnitMaxStatus.c`
- 数据：`gameinfo/lvup/maxstatus.c`
- 上限夹取：`src/Core/Lvup/checkcap.c`
- 状态画面：`src/Core/Statscreen/vanilla-screen/page1.c`（已删除）、
  `src/Core/Statscreen/modern-screen/draw-pages.c`
- 部队列表：`src/Common/unit/unitlistscreen.c`

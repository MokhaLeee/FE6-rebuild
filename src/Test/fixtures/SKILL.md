---
name: fe6-test-chapter-fixture
description: 往 Test Chapter（src/Test/fixtures/test-chapter.c）里加测试单位、摆测试阵型的流程。当需要在 test chapter 里放角色验证某个战斗/技能/动画机制，或者要查"我加的单位为什么没出现在地图上/没带属性"时使用。
---

# Test Chapter fixture 改动流程

> 结论先说，三条：
>
> 1. **所有测试单位只在 `src/Test/fixtures/test-chapter.c` 一个文件里**，三张 `UnitInfo`
>    表和一段 turn-1 事件脚本。别去 `gameinfo/chapterinfo/` 找，那里只有一个
>    `CHAPTER_TEST` 条目指向这里。
> 2. **优先用静态名单，不要用事件加载**。静态名单里的单位由 `CreateUnit()` 直接
>    落在 `x_move/y_move`，玩家进图就能操作；事件加载要额外写 `EvtLoadUnits` +
>    `EvtMoveWait`，多一层时序，只有"必须在进图后改数值"时才值得。
> 3. **坐标必须程序化验证地形**。肉眼和直觉都会骗人：第一章地图上 `(7,7)` 一带看着
>    是空地，实际是 `TERRAIN_TILE_2E`（不可站立）。

---

## 0. 落点地图

| 内容 | 位置 |
|---|---|
| 单位名单、事件脚本 | `src/Test/fixtures/test-chapter.c` |
| 章节条目（地图、prep、胜利条件） | `gameinfo/chapterinfo/chapterinfo_data.c` 的 `[CHAPTER_TEST]` |
| 进图入口 | `src/Test/cases/battle/battle_cases.c` → `test_scene_start_chapter(CHAPTER_TEST)` |
| 跳过 prep 的开关 | `src/Test/harness/test_scene.c` 的 `gTestSkipPrep` |
| 角色属性（三角攻击、飞行、BOSS…） | `gameinfo/misc/pinfo.c` 的 `.attributes` |
| 职业数据（成长、上限、移动表） | `gameinfo/misc/jinfo.c` 的 `JInfoTable[]` |
| 单位结构体字段 | `include/unit.h` 的 `struct Unit` / `struct UnitInfo` |

`test-chapter.c` 里只有四样东西：

```c
static struct UnitInfo const UnitInfo_TestLevel_Blue[];  /* turn-1 事件加载 */
static struct UnitInfo const UnitInfo_Test_Red[];        /* 红方静态名单，无数量上限 */
struct UnitInfo const UnitInfo_TestPrep_Blue[];          /* 蓝方 prep 名单，长度 = 出战上限 */
static EventScr const EventScr_TestBattle_Opening[];     /* 第 1 回合蓝方事件 */
```

---

## 1. 三张表怎么选

| 表 | 何时用 | 副作用要记住 |
|---|---|---|
| `UnitInfo_TestPrep_Blue` | 要**玩家自己操作**的单位 | 长度就是出战上限，见 §1.1 |
| `UnitInfo_Test_Red` | 敌人、靶子 | 无上限；`ai = { 0 }` 才是原地不动的默认配置 |
| `UnitInfo_TestLevel_Blue` | 必须进图后再改数值（等级、HP、技能） | 走 `EvtLoadUnits`，会和 prep 部署打架 |

### 1.1 蓝方名单长度 = 出战上限

```c
int GetPlayerMaxDeployCount(void)   /* src/Common/event/event.c */
{
	struct UnitInfo const * info = GetDeployUnitInfoList();
	int count = 0;
	while (info->pid != 0) { count++; info++; }
	return count;
}
```

`GetDeployUnitInfoList()` 直接返回 `ChapterEventInfo.units_blue`。所以**加人不用改任何上限**，
名单从 9 条变 12 条，出战上限自动 12。

### 1.2 两条落位路径，取决于 `gTestSkipPrep`

```c
/* src/Common/prepscreen/prepphase.c: PrepPhase_Init() */
if (gTestSkipPrep) { Proc_End(proc); return; }   /* 跳过 prep */
...
if (!(gPlaySt.flags & PLAY_FLAG_PREP)) {
	RearrangeMandatoryDeployUnits();
	InitPlayerDeployUnits();
}
```

- `gTestSkipPrep == true`（testmenu 的 Test Chapter 走这条）：**不调用
  `InitPlayerDeployUnits()`**，单位位置完全来自 `CreateUnit()` →
  `UnitInitFromInfo()` 的 `unit->x = info->x_move; unit->y = info->y_move;`。
- `gTestSkipPrep == false`：先按 `x_move/y_move` 摆好，再由
  `InitPlayerDeployUnits()` 重新按 `info->x_move/y_move` 覆盖一遍。

结论：**`x_load` 和 `x_move` 都填上，并且填成同一个坐标**，两条路径行为才一致。
只填 `x_load` 会让跳过 prep 的路径把单位放到 `(0,0)`。

### 1.3 `UNIT_FLAG_NOT_DEPLOYED` 会让坐标错位

`InitPlayerDeployUnits()` 里：

```c
FOR_UNITS_FACTION(FACTION_BLUE, unit, {
	if (unit->flags & UNIT_FLAG_DEAD) continue;
	if (info->pid == 0) { unit->x = -1; continue; }
	if (unit->flags & UNIT_FLAG_NOT_DEPLOYED) continue;   /* ← 不推进 info */
	unit->x = info->x_move;
	unit->y = info->y_move;
	info++;
})
```

玩家在 prep 里取消部署某人时，`info` 指针不前进，后面所有人的坐标会**整体前移一位**，
可能叠在一起。这是既有行为；测布局相关的功能时，要么在 prep 里全员部署，要么走
`gTestSkipPrep` 的路径。

---

## 2. 坐标必须先验地形

别猜。地图数据是 `contents/maps/ChapterNN/MapTsa_ChN.dmp`，地形 LUT 在
`contents/tileset/MapAssetNN/TsaConf.dmp`：前 8192 字节是 1024 个 metatile 的 4 个
tile 引用，紧随其后 1024 字节是 **每个 metatile 一个 terrain id**。

```bash
cd <repo>
python3 - <<'EOF'
import struct

raw  = open('contents/maps/Chapter01/MapTsa_Ch1.dmp','rb').read()
w, h = raw[0], raw[1]
cells = struct.unpack("<%dH" % (w * h), raw[2:])

lut = open('contents/tileset/MapAsset01/TsaConf.dmp','rb').read()[8192:8192+1024]

name = {0x01:'PLAINS', 0x02:'ROAD', 0x03:'VILLAGE', 0x0C:'FOREST',
        0x11:'MOUNTAIN', 0x15:'SEA', 0x16:'LAKE', 0x26:'CLIFF', 0x2E:'TILE_2E'}

for x, y in [(15,7),(14,7),(15,6),(15,8)]:
    t = lut[cells[y * w + x] >> 2]
    print("(%2d,%2d) 0x%02X %s" % (x, y, t, name.get(t, '?')))
EOF
```

判定口径：

- **可放置**：`PLAINS` / `ROAD` / `FOREST` / `VILLAGE` / `FORT` 等。
- **别放**：`WALL` / `CLIFF` / `SEA` / `LAKE` / `RIVER` / `PEAK`，以及
  `TERRAIN_TILE_2C` / `TERRAIN_TILE_2E`。后两个名字看不出含义，但第一章地图中部
  那片村落/房屋组件就是它们，站在上面等于站在墙里。
- `MOUNTAIN` 对步行单位不可通行，飞行单位能过；放地面单位时避开。
- 地形常量全表在 `include/constants/terrains.h`。

要整张图的可视化预览（输出 PNG，不依赖 ROM）：

```bash
python3 tools/maptools/render_chapter.py \
    --map contents/maps/Chapter01/MapTsa_Ch1.dmp \
    --tileset contents/tileset/MapAsset01 \
    --out /tmp/ch1.png --scale 2
```

> 注意：`render_chapter.py` 画的是**当前 dmp**，不是 `contents/maps/Chapter01/*.png`
> 那些方案评审图。两者可能不是同一版。

---

## 3. 选角色：属性从 `pinfo` 来，职业用 `.jid` 覆盖

`UNIT_ATTRIBUTES(unit)` 是 **`pinfo->attributes | jinfo->attributes`** 的并集：

```c
#define UNIT_ATTRIBUTES(unit) (((unit)->pinfo->attributes) | ((unit)->jinfo->attributes))
```

所以"这个角色有没有三角攻击属性"要看 `gameinfo/misc/pinfo.c`，不是看职业：

```bash
# 列出所有带某个属性的 pid 和默认职业
python3 - <<'EOF'
import io, re
s = io.open('gameinfo/misc/pinfo.c', encoding='utf-8').read()
parts = re.split(r'\n\t\[(PID_[A-Z0-9_]+) - 1\] = \{', s)
for i in range(1, len(parts), 2):
    pid, body = parts[i], parts[i+1]
    if 'TRIANGLE_ATTACK_PEGASI' in body:
        jid = re.search(r'\.jid_default = (JID_[A-Z0-9_]+)', body)
        print(pid, jid.group(1) if jid else '?')
EOF
```

要点：

- `UnitInfo.pid` 决定 pinfo（基础能力、成长、属性、头像、banim 调色板）；
- `UnitInfo.jid` 非 0 时**覆盖职业**，只影响成长/上限/移动表/武器可用性；
- 想让一个原本不合适的角色拥有某个职业，改 `.jid` 比换 pid 更省事，但属性仍来自 pid。

---

## 4. 单位数值是怎么定下来的

```
CreateUnit(info)
 ├ GetFreeUnit(faction)
 ├ UnitInitFromInfo(unit, info)
 │   ├ pinfo = GetPInfo(info->pid)
 │   ├ jinfo = GetJInfo(info->jid ? info->jid : pinfo->jid_default)
 │   ├ unit->level = info->level          /* 5 bit，最大 31 */
 │   ├ unit->x/y   = info->x_move / y_move
 │   ├ 逐件 CreateItem(unit, info->items[i])
 │   └ UnitInitAiFromInfo()
 ├ UnitInitStats(unit, pinfo)             /* 用 pinfo 的 base_hp/base_pow/... */
 └ if (info->autolevel)
       UnitAutolevel(unit)                 /* = UnitAutolevelCore(jid, level - 1) */
```

所以：

- **HP / 力量等基数来自 pinfo 的 `base_*`**，不是职业表。挑靶子时先看 `base_hp`。
- `autolevel = false` 时单位就停在 pinfo 的 base 值，**1 级杂兵通常只有十几 HP**，
  被必杀一击就死。
- `autolevel = true, level = N` → 成长 `N - 1` 次，按 pinfo 的 `growth_*` 百分比判定。
  想让靶子抗揍就把 `level` 拉高，但别忘了一个必杀是 3 倍伤害。

---

## 5. 坑清单（都踩过）

| # | 坑 | 表现 | 处理 |
|---|---|---|---|
| 1 | 复用已有 `pid` | `GetUnitByPid()` 只返回第一个匹配，读到别的单位 | 换一个没用过的 pid |
| 2 | `UNIT_ATTR_BOSS` | 死亡可能触发"击败首领"结算、多出 BOSS 图标、换 BGM | 测试靶子优先挑 `attributes = 0` 的 pid |
| 2b | `UNIT_ATTR_ALT_PINFO` | `CreateUnit()` 末尾的 `func_fe6_08017764()` 会把 pinfo 换成 `GetPInfo(id - 1)`，实际数值和属性都不是你以为的那个 pid | 避开 `*_ALT` / `*_NPC_ALT` 这类 pid，除非确实要用替换形态 |
| 3 | 只填 `x_load` | 跳过 prep 的路径把单位丢到 `(0,0)` | `x_load` 与 `x_move` 都填、且一致 |
| 4 | 坐标落在 `TILE_2C` / `TILE_2E` | 单位看不见、不能移动、事件寻路失败 | §2 的脚本先跑一遍 |
| 5 | 以为名单长度受上限限制 | 加人后不敢加 | 上限就是名单长度，见 §1.1 |
| 6 | 在事件里改数值又想让它静态出现 | 单位出现但不是想要的状态 | 事件路径只用于"进图后改数值"，摆放仍靠名单 |
| 7 | 靶子 AI 设成非 0 | 阵型自己走散 | `ai = { 0 }` |
| 8 | 忘了 `make all` 就直接测 | 跑的是旧 ROM | 改完先 `make all` |
| 9 | 期望看到 banim 演出 | 进了全屏战斗动画却没有该机制的画面 | 先确认这个机制在 banim 侧是否还存在（例如三角攻击的 banim 演出已被裁掉），再确认"动画开关"是开还是关 |

---

## 6. 一次完整流程

```bash
cd <repo>
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
export PATH=/opt/devkitpro/tools/bin:$PATH
```

1. **读现状**：`sed -n '1,120p' src/Test/fixtures/test-chapter.c`，确认三张表各自的角色。
2. **选落点**：按 §1 决定进蓝方名单、红方名单还是事件。
3. **验地形**：按 §2 的脚本把候选格跑一遍，四个方向都要验（阵型需要相邻格）。
4. **查属性**：按 §3 的脚本确认 pid 带不带目标属性。
5. **填 UnitInfo**：`pid` / `jid` / `autolevel` / `level` / `x_load` / `y_load` /
   `x_move` / `y_move` / `items` / `ai`，十项都要有。
6. **写注释**：说明这个阵型是测什么、为什么选这些 pid 和坐标、靶子为什么这么肉。
7. `make all`，只看有没有 `error` / `warning`。
8. **测完不要提交换行**：临时改动和正式 fixture 是两回事，`git diff` 里别混进调试代码。

---

## 7. 检查清单

- [ ] 坐标四格都验过地形，都是可站立地形
- [ ] `x_load` == `x_move`，`y_load` == `y_move`
- [ ] 新增 `pid` 在本章节内唯一
- [ ] 目标属性来自 `pinfo.c` 的 `.attributes`，已用脚本确认
- [ ] 靶子 `ai = { 0 }`，`level` 够高不至于被一轮打死
- [ ] 蓝方名单长度变了之后，prep 能全部署（上限自动跟随）
- [ ] `make all` 通过
- [ ] 注释写清了"测什么"和"为什么这么摆"

---

## 8. 案例：三角攻击测试阵

一次真实改动（`git log` 里 `banim: drop the triangle-attack animation` 之后）：

- 需求：裁掉 banim 侧的三角攻击之后，要能手动验证"判定还在、manim 表现还在"。
- 判定条件（`src/Core/BattleSys/BattleHit.c` 的 `BattleCheckTriangleAttack()`）：
  防守者四邻中，同阵营、非睡眠、带相同 `UNIT_ATTR_TRIANGLE_ATTACK_*` 属性的单位 ≥ 2。
- 阵型：靶子在 `(15,7)`，三个飞马占它的上 / 下 / 左三格 —— 这样无论玩家用哪一个
  去攻击，靶子旁边都还剩两个同伴。
- 选人：`PID_THEA` / `PID_SHANNA` / `PID_JUNO`，因为它们正是
  `gTriangleAttackTalkList`（`src/Common/event/eventinfo_data.c`）里的三条，
  顺带能把三角战斗对话一起测了。
- 落点：三个飞马进 `UnitInfo_TestPrep_Blue` 末尾（长度 9 → 12），靶子进
  `UnitInfo_Test_Red`。不写事件。

```c
	{
		.pid = PID_THEA,
		.jid = JID_PEGASUSKNIGHT,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 15,
		.y_load = 6,
		.x_move = 15,
		.y_move = 6,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
```

> 附带发现的既有实现细节：`BattleCheckTriangleAttack()` 扫的是防守者四邻，而近战
> 攻击者本身就在四邻里、也带三角属性，所以它会被计入 `count`，也可能被写进
> `extra_unit_a`。`count >= 2` 实际含义是"攻击者 + 至少 1 个同伴"。manim 可能因此
> 给攻击者再起一个 Mu，看起来像重影。这是裁剪之前就有的行为，不是 fixture 的问题，
> 排查"画面多了个人"时先想到这里。

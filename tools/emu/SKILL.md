# tools/emu/SKILL —— 怎么给一个具体功能做无头测试

`README.md` 讲的是「工具怎么用」，这份讲的是**遇到一个"我想验证某个机制"的需求时，
从零把测试跑起来的完整思路和踩过的坑**。写于 2026-12-01，来自一次 MP 恢复动画的
排查（`docs/game-design/mp-skills.md`、`PostActionSkill_Mp`）。

先说结论（2026-12 修订）：**能走测试代码的，就让测试代码自己断言**。真实按键只留给
「被测对象本身就是 UI」的场景（菜单、动画、帮助框）。输入驱动的脚本慢、脆，还依赖光标和
时序；把 setup 和断言写进 C，脚本只负责走到入口、等 probe。

历史教训：自制 `SpawnProc` 触发在**事件期间**不可靠（proc 树 / 地图重绘），所以动画类
测试仍然走真实路径；但纯逻辑 / 战斗计算 / 数据表，直接在测试菜单里同步跑最稳。这一版
新增的组合拳是：

1. **菜单同步自检**（首选）：`Test → <领域> → Self Test`，回调里同步调 API、断言、
   写 `gTestMenuProbe`，脚本只导航 + 读 probe。无地图、无输入、无时序。
2. **章节自动事件**（要地图 / 真实战斗时）：把代码放进 `CHAPTER_TEST` 的 turn-1
   事件（`src/Test/fixtures/test-chapter.c`），用 `gTestMenuProbe.case_id` 门控；
   入口选完自动执行，不需要任何地图操作。
3. **少量真实输入**（最后）：只有 UI 行为本身才用按键脚本。

例子：`20-combat-art.sh`。`Self Test` 覆盖 roster / 射程 / 战前修正 / 魔法化 / 双击 /
耐久 / HP 消耗 / debuff / 图标调色板；`Battle Test` 选完入口后由 turn-1 事件直接调用
`BattleGenerateReal()` 打四场真实战斗（含「4 格外普通弓射不到、战技射得到」的射程验证），
脚本只按菜单 + 读 probe。

---

## 0. 一次性准备

```bash
./tools/emu/build.sh          # 首次下 mGBA 核心，2~3 分钟；之后只重编 gbarun
```

- `gbarun.c` 改过之后要重跑 `build.sh`，`.build/gbarun` 不会自己更新。
- 想要图标/画面断言就直接 `--shot`，不用装模拟器、不用 X11。

## 1. 先找一条确定性的入口

现有 case 就是路线图，别重新发明：

| 想要的场景 | 抄哪个 case |
|---|---|
| 开机 → 章节 | `01`、`03` |
| 准备画面 / 出撃 | `07`、`09` |
| 地图上真实战斗 | `17`（Test Chapter → 出撃 → 按键战斗） |
| 纯逻辑自检（无地图、无输入） | `16`（System → Level Cap）、`20`（Combat → Combat Art → Self Test） |
| 地图上跑真实战斗但不想按键 | `20`（Combat → Combat Art → Battle Test，turn-1 事件驱动） |
| 存档往返 | `04`、`05`、`19` |

`--list` 看全部：

```bash
./tools/emu/testmenu-tests.sh --list
```

Test Chapter（`CHAPTER_TEST`）自带一组固定单位：Roy 在 `(7,6)`，相邻敌人 fighter 在
`(8,6)`，所以「打一格」的测试几乎不用改 fixture。

## 2. 把目标状态摆好

三种办法，按侵入性从低到高：

### 2.1 `--press-when`（不改代码，最适合"等某个状态到了再按键"）

```
--press-when "gPlaySt+0xE:8:=46,gPrepMenuItemCnt:8:=0;A;3;30"
```

格式：`条件;按键;按住帧数;重复间隔`，条件之间用逗号表示 AND。

### 2.2 临时改 fixture（要能读到单位状态时）

`src/Test/fixtures/test-chapter.c` 的 `TestLevelCap_SetupBattle()` 在地图事件里跑，
是改单位数值最方便的落点：

```c
	/* TEMP-TEST */
	roy->mp = 3;
```

**测完必须还原**（`cp` 备份 → 还原 → `git diff` 确认空）。

### 2.3 GDB 写内存（不想碰源码时）

```bash
./tools/emu/.build/gbarun ROM --quiet --frames 30000 --sym ROM.sym ... \
    --gdb-at 11900 --out /tmp/out &

# 等 "GDB stub listening" 出现
/opt/devkitpro/devkitARM/bin/arm-none-eabi-gdb -batch \
    -ex "set complaints 0" \
    -ex "target remote 127.0.0.1:2345" \
    -ex "dump binary memory /tmp/out/vram.bin 0x06000000 0x06018000" \
    ROM.elf
pkill -f gbarun
```

## 3. 用真实输入驱动（仅限 UI 本身）

这一节现在是兜底：只有被测对象**就是 UI**（菜单、动画、帮助框、目标选择手感）时才用
按键；逻辑 / 数据 / 战斗计算先看 §2.4 的同步自检或 turn-1 事件。按键脚本尽量只保留
到入口所必需的输入，断言交给 probe。

命令顺序是**只列 available 的项**：Roy 不在压制点，`制圧` 不显示，于是
「攻撃 / 黒魔法 / 杖 …」→ `DOWN` 一次就是 `黒魔法`。

一次能跑通的 gaiden 击杀序列（Test Chapter，地图就绪 ≈12000 帧）：

```bash
--hold 11800:A:6 --hold 11900:A:6 \
--hold 12000:A:6 --hold 12100:DOWN:6 --hold 12200:A:6 \
--hold 12300:A:6 --hold 12360:A:6 \
--hold 12420:RIGHT:6 --hold 12500:A:6 --hold 12600:A:6 \
--hold-every 12700:13400:100:A:6
```

**踩过的坑**：事件期间按键会被吞掉。地图"空闲"要等事件 `EvtEnd` 之后（本例 ≈11700），
所以第一个 `A` 放在 11800 之后；宁可多按几次、用 `--hold-every` 兜底。

### 2.4 首选形态：自检 case 或章节自动事件

要测的东西如果**不是 UI 本身**，就别用按键驱动。两种落点：

**(a) 菜单同步自检**（无地图、无输入）——复制 `16-level-cap` / `20-combat-art` 的
`Self Test`：

```c
static fu8 domain_on_select_self(struct MenuProc *menu, struct MenuEntProc *ent)
{
	test_probe_set_case(TEST_CATEGORY_<DOMAIN>, TEST_CASE_<DOMAIN>_SELF);

	/* 同步跑断言：造单位、调 API、比较 */
	if (!check()) flags++;

	test_probe_set_value(0, observed);
	test_probe_set_flags(fails);
	test_probe_finish(fails == 0);

	return 0; /* 留在子菜单 */
}
```

- 需要单位就 `ClearUnit(&gUnitArrayBlue[0])` + `pinfo/jinfo` + `UnitInitStats()`，
  不需要章节；`GetCombatArtList()` 这类纯查询直接可用。
- 失败计数放 `flags`，第一处失败 id 放 `value[3]`，关键数值放 `value[0..2]`，
  红的时候从日志就能定位。
- shell 只要「导航到入口 + 读 probe」，见 `20-combat-art.sh` 的前半段。

**(b) 章节自动事件**（要地图 / 真实战斗）——把代码放进 `CHAPTER_TEST` 的 turn-1
事件，用 case id 门控：

```c
static EventScr const EventScr_TestBattle_Opening[] = {
	EvtLoadUnits(UnitInfo_TestLevel_Blue)
	EvtMoveWait
	EvtFunc(TestLevelCap_SetupBattle)
	EvtFunc(TestHpBar_SetupDummy)
	EvtFunc(TestCombatArtBattle)   /* 只在 case_id 匹配时干活 */
	EvtClearSkip
	EvtEnd
};

static void TestCombatArtBattle(struct EventProc *proc)
{
	if (gTestMenuProbe.case_id != TEST_CASE_COMBAT_ART_BATTLE)
		return;

	/* 摆单位（改 x/y、wexp、items）→ 直接调 BattleGenerateReal() →
	 * 比较结果 → test_probe_finish()。 */
}
```

- 这是唯一在「章节 restart 之后」还会执行的代码位置；菜单里 `SpawnProc` 会在
  `RestartGameAndChapter` 时被清掉。
- 摆单位不需要按键：`GetUnitByPid()` 拿到部署单位，直接改 `x/y`、`items`、
  `gAction.instigator/combat_art` 再调 `BattleGenerateReal()`；测完把 x/y 改回去。
- 事件里跑真实战斗不会自动播动画，正好只测数值与战斗单元状态。
- shell 端选完入口就等 probe（`20-combat-art.sh` 后半段），不需要任何地图操作、
  也不需要 `--press-when`。

判断口诀：**断言能不能写成 C？能 → 自检 / 事件；只有 UI 表现才用按键。**

## 4. 观测手段：四个角度一起上

### 4.1 数字：`--probe` + `--stats`

```bash
--probe "gUnitArrayBlue+0x33:8"    # Unit::mp（结构体偏移见 include/unit.h）
--stats 13080 --stats 13085 --stats 13090 ...
```

**坑 1**：`--probe` **只在 `--stats` 的帧打印**。想看逐帧曲线就得给很多 `--stats`，
不然只看到一个终值，很容易误判成"没动"。

**坑 2**：`--probe` 是 `符号+偏移:宽度`，宽度只认 8/16，其它当 32 位。
要知道结构体偏移，比如 `Unit::mp` 是 `0x33`（`include/unit.h`）。

### 4.2 画面：`--shot` + 自己数像素

截图是 PNG，用 Python 直接解（仓库环境不一定有 Pillow，手写 zlib 十行就够）：

```python
raw = zlib.decompress(idat)     # 每行开头 1 字节 filter
```

**坑 3**：别用"蓝/绿像素总数"这种粗分类判断有没有画出来——地图本身就有几百个近似色，
结论毫无意义。要**先拿到准确调色板值**（GDB dump `0x05000000`），再按精确 RGB 比对，
并且打印出**坐标分布**，看它是不是正好落在预期的 tile 行上。

### 4.3 内存：GDB dump VRAM / 调色板

```bash
-ex "dump binary memory /tmp/out/vram.bin 0x06000000 0x06018000"
-ex "dump binary memory /tmp/out/pal.bin  0x05000000 0x05000400"
```

然后离线找 BG0 tilemap：本例地图场景的 tilemap 基址是 `0x06006000`，
`tilemap[y*32+x]` 是 `u16`，低 10 位是 tile 号、`bit12-15` 是调色板号。
搜「调色板 5 的连续条目」就能定位到仪表那一行，验证数字/条/标签都在。

### 4.4 活性：`--hash-every`

```bash
--hash-every 40
```

帧哈希在变 = 游戏没死。排查"卡住"时先看这个，再猜代码。

## 5. 回归：和基线比，不要相信"看起来无关"

```bash
./tools/emu/testmenu-tests.sh        # 34 通过 / 7 失败（2026-12-01 的状态）
```

失败了先别改测试，**先证明不是你弄的**：

```bash
mkdir -p /tmp/mine
cp include/xxx.h src/xxx.c /tmp/mine/          # 备份自己的改动
git show HEAD:include/xxx.h > include/xxx.h    # 用 HEAD 版本覆盖（只读命令，安全）
git show HEAD:src/xxx.c     > src/xxx.c
make all && ./tools/emu/testmenu-tests.sh       # 跑基线
cp /tmp/mine/* ...                              # 还原，重新 make
```

**坑 4**：`git stash` / `git checkout --` 属于仓库明令禁止/需确认的操作，别用；
`git show HEAD:path > path` 是只读命令 + 普通写文件，安全得多。

**坑 5**：`.sym` 里没有的符号会让 `--probe` 直接报 `unknown symbol` 并让 case 失败
（当前 `gStatScreenSt`、`.sym` 里的 `gMssSt` 就是这样）。这类失败和你的改动无关，
先 `arm-none-eabi-nm fe6re.elf | grep 符号` 确认。

## 6. 坑清单（都真踩过）

| # | 坑 | 表现 | 处理 |
|---|---|---|---|
| 1 | `make` 报 `recipe commences before first target` | 没导出 `DEVKITPRO`/`DEVKITARM` | `export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM` |
| 2 | `make: gbafix: Not a directory` | `gbafix` 不在 PATH | `export PATH=/opt/devkitpro/tools/bin:$PATH` |
| 3 | 自制触发跑不出真实表现 | 在章节事件里 `SpawnProc` + `StartMapSkillMpAnim`，值改了但动画没跑，或画面被地图重绘吃掉 | 用真实按键；事件里只改数值，不启动动画 |
| 4 | `SpawnProc(..., PROC_TREE_3)` 在空闲地图上不执行 | 设了值、动画永远不走 | 别在事件里挂延时 proc；改用真实输入 |
| 5 | 事件期间按键无效 | 前面的 `A` 全被吞 | 等 `EvtEnd`，或用 `--press-when` 以状态为条件 |
| 6 | 每章开始 MP 置满 + 每回合回蓝干扰 | `roy->mp = 3` 之后读到 5 | 记住 `RecoverUnitMp()` 每阵营 phase 会加；采样窗口算好 |
| 7 | `--probe` 只在 `--stats` 帧打印 | 只看到一个值，误判 | 密排 `--stats` |
| 8 | 粗色分类判断画面 | 地图本身就有近似色，永远"有" | 精确调色板值 + 坐标分布 |
| 9 | gdb 里 `-x foo.py` | `Undefined command: "import"` | 直接 `dump binary memory`，不要依赖脚本 |
| 10 | gdb `detach` | `Can't detach process` | dump 完直接 `pkill -f gbarun` |
| 11 | 端口 2345 被占 | 下一次 `--gdb-at` 连不上 | 每次跑完 `pkill -f gbarun` |
| 12 | 没重编 `gbarun` | 新加的 `--probe`/`--press-when` 行为对不上 | 改过 `gbarun.c` 必跑 `build.sh` |
| 13 | fixture 临时改动忘了还原 | 提交里混进测试补丁 | 测完 `cp` 还原 + `git diff` 确认为空 |
| 14 | `pgrep -f "prep-regress.sh record"` 死等 | 后台 record 两分钟就跑完，等待循环却跑满十分钟 | `pgrep -f` 匹配整条命令行，会命中等待循环自己的 `bash -c`；改记启动时的 `$!` 用 `kill -0`/`wait`，或轮询日志里的「录完」，或 `pgrep -f ... \| grep -v $$` |

## 7. 一次完整流程（照抄即可）

```bash
cd <repo>
export PATH=/opt/devkitpro/tools/bin:$PATH
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM

make all                                   # 先保证 ROM 是新的

# 1) 找到地图就绪的帧：密排 --stats + probe 一个稳定值
./tools/emu/.build/gbarun fe6re.gba --quiet --frames 13000 --sym fe6re.sym \
  --hold 300:DOWN:5 --hold 400:A:5 --hold 500:DOWN:5 --hold 600:DOWN:5 --hold 700:A:5 \
  --hold 800:A:5 \
  --press-when "gPlaySt+0xE:8:=46,gPrepMenuItemCnt:8:=0;A;3;30" \
  --hold 10000:DOWN:5 --hold 10200:DOWN:5 --hold 10400:DOWN:5 \
  --hold 10600:DOWN:5 --hold 10800:A:5 \
  --probe "gUnitArrayBlue+0x33:8" --stats 11700 --stats 11800 --stats 11900 \
  --out /tmp/emu-out

# 2) 加上驱动按键与观测点
# 3) --shot 抽帧 / --gdb-at dump VRAM 核对画面
# 4) 全套回归 +（必要时）基线对比
./tools/emu/testmenu-tests.sh
```

## 8. 经验

- **先证明数值对，再看画面**。数值（probe）跑通了，画面问题就只剩「画在哪 / 用什么
  调色板 / 被谁盖住」，可以直接用 VRAM dump 定死，不用瞎猜。
- **一次只改一个变量**。这次排查里同时动过「MP 应用时机」和「特效种类」，一度分不清
  是哪个引起的，回头用「MP 满 vs 不满」两组对照才定位到真正的 bug。
- **"没变化"本身就是结论**：MP 从 5 涨到 13，说明机制通；MP 一直是 20，说明被 clamp
  了——这正好暴露了"满 MP 还播动画"的问题。

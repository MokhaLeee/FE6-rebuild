# 平台依赖审计

[整体移植方案](README.md) · M0 第一步 · 基线 `668abdf0` · 静态审计

本文保留 A00 审计时的统计和行号。A01 已由 `e42df53b` 实现，A02、A03 已由 `b2fe5ae1` 实现。当前公共硬件入口为 [hal/platform.h](../../include/hal/platform.h)。后续任务见[开发路线图](roadmap.md)。

C03 后，`RunMainFunc` 已从 `sys.c` 移到[共享运行环境](../../src/Common/gameflow/game_runtime.c)。同文件的 `SECTION("ewram_scratch")` 来自原 GBA 入口中的 `gBuf` 定义。按路径比较时会计为新增命中，GBA 链接结果为地址 `0x02034B00`、大小 `0x2000`。

## 1. 构建边界与 A01

- `Makefile:328,370,434,448` 分别指定 ARM7TDMI、Thumb、GBA 链接脚本和设备库。这里决定 GBA 目标。不要根据构建主机的操作系统或 CPU 推断目标，ARM64 手机也走 Native 后端。
- `include/configs/configs.h` 是构建配置入口。`include/config.h` 定义玩家选项和菜单结构，保持不动。`MODERN` 影响编译行为，不能代替平台选择。
- 现有 Makefile 已传入 `CONFIG_PLATFORM_GBA=1`，将来由 Native 目标传入 `CONFIG_PLATFORM_NATIVE=1`。[平台配置头](../../include/configs/configs/platform.h)将未选项归零并校验恰有一个为 1。C 与预处理汇编共用该编译参数。
- A01 的验收范围为现有 GBA 构建、平台配置一致性及无新增除法依赖。暂不引入 SDL、空后端或更改游戏行为。

## 2. 扫描结果

扫描 Git 跟踪的游戏及数据文件共 **1,083** 个，含 src 412、include 189、gamedata 226、gameinfo 120、contents 135、lds 1。另人工检查 Makefile。宿主工具、文档、生成物及二进制内容不计入统计。

每格为**文件数 / 匹配行数**。同一行在同一类别只计一次，类别可重叠。最后一列列出命中行最多的 C 文件，无 C 命中时列出其他文件。扫描包含注释、宏定义和条件编译分支，不展开宏。数字用于定位复核范围，不能直接换算成改动量。

| 类别 | 全部 | 仅 .c | 优先复核样本 |
| --- | ---: | ---: | --- |
| IO 寄存器 | 34 / 712 | 26 / 204 | src/Common/sound/m4a.c |
| 按键寄存器 | 3 / 3 | 1 / 1 | src/Common/sys/input.c |
| 显存和调色板 | 135 / 509 | 121 / 440 | src/Common/manim/manim.c |
| 显存偏移掩码 | 5 / 8 | 3 / 5 | src/Common/menu/savemenu.c |
| 物理地址候选 | 30 / 1375 | 11 / 25 | src/Common/event/eventfunctions.c |
| BIOS 复制与解压 | 79 / 387 | 77 / 370 | src/Common/banim/efxdragon/banim_dragonfx_idunn.c |
| DMA | 7 / 200 | 1 / 18 | src/Common/sound/m4a.c |
| 阻塞等待 | 5 / 5 | 4 / 4 | src/Common/banim/source/banim_ekrbattle.c |
| 中断与扫描线 | 40 / 131 | 32 / 111 | src/Common/sys/sys.c |
| 存档介质 | 15 / 135 | 10 / 101 | src/Core/SaveData/hw-ops/gbaflash.c |
| 音频驱动 | 22 / 133 | 16 / 101 | src/Common/sound/m4a.c |
| 段与覆盖区 | 149 / 706 | 112 / 517 | src/Common/banim/source/banim_ekrmain.c |
| 内联汇编 | 8 / 11 | 7 / 10 | src/Common/banim/source/banim_efxsound.c |
| 32 位转换候选 | 65 / 134 | 55 / 119 | src/Common/sound/m4a.c |
| Proc 与填充 | 87 / 489 | 45 / 137 | src/Common/manim/manim.c |
| 符号字表 | 40 / 30244 | 0 / 0 | gamedata/sounds/AllInstruments/AllInstruments.s |
| 原版 ROM 引用 | 35 / 2437 | 1 / 1 | src/Common/banim/source/banim_ekrgauge.c |
| 调试输出 | 4 / 7 | 2 / 3 | src/Common/crt0/main.c |
| 串行接口 | 5 / 94 | 1 / 1 | src/Common/sio/sio.c |

例如 `eventfunctions.c:2379` 等行是地址注释，`banim_ekrgauge.c:549` 也只是资源来源说明。另有 34 个汇编文件命中原版 ROM 路径。符号字表匹配会漏掉带行内标签的 `pr_PInfoTable: .word PInfoTable`，也会包含非指针符号。需结合数据声明判断。

## 3. 逐项复核与改动边界

以下位置相对于仓库根目录。行号对应审计基线，改动前按函数或符号重新定位。

| 顺序 | 证据 | 建议边界 |
| --- | --- | --- |
| A02 段属性 | `include/attributes.h:6–26` 定义 IWRAM、EWRAM、overlay、裸函数、对齐及打包 | 分开处理段放置和数据布局。Native 可分配独立覆盖区，保留必要的对齐与打包约束。清空裸函数属性无法替代 ARM 指令 |
| A03 公共头 | `include/prelude.h:33–38` 引入配置、GBA 和属性头 | 保持现有公共名称。检查直接包含硬件头的编译单元，避免依赖偶然的包含顺序 |
| B01 输入 | `src/Common/sys/input.c:46–48` 的 `RefreshKeySt` 是 C 中唯一直接读 `REG_KEYINPUT` 的位置 | 仅提取 `HwReadKeys()`，按下为 1，保留掩码和全部连按逻辑。休眠唤醒另行处理 |
| B02/B03 显存 | `include/defines.h:25–47`、`src/Common/prepscreen/prep_utils.c:71–81` 的 `PrepDescText_Init` 和 `src/Common/ui/text.c:479–484` 的 `InitSpriteTextFont` | 同一个指针有两套基址。OBJ 相对偏移 0x6000 得到 0x300，整个 VRAM 相对偏移 0x16000 得到 0xB00。两种换算应分别命名，不能统一套用 OBJ 掩码 |
| B03 其他调用 | `src/Common/menu/savemenu.c:637,644`、`savemenu_2.c:656,663` | 逐处核对目标图层和单位。指针加宽仍无法保证主机地址的低位等于显存偏移 |
| B04 显示 | `src/Common/banim/efxmagic/forblaze.c:691–693` 根据消隐状态修改背景偏移 | 保留普通寄存器读写形式。按扫描线更新状态并核对下一行使用的偏移 |
| B05 BIOS | `src/Common/sys/hardware.c:109–126` 的 `SyncBgsAndPal` 使用 `CpuFastCopy`，底层见 `src/Common/crt0/svc.S` | 保持调用签名，检查宏传入的字节数与底层传输单位 |
| B06 DMA | `src/Common/sound/m4a.c:396–400` 检查并重设 DMA1/2 | 结合音频驱动替换重复传输。检查头文件宏和汇编路径，不能由 C 命中数推断全部 DMA 用途 |
| B07 存档 | `src/Core/SaveData/hw-ops/hw.c:15–30` 已转发读写，`gbaflash.c:10` 定义 Flash 地址 | 保留 SaveHwOps，文件后端按布局转换地址和偏移。当前配置默认 SRAM，先明确其兼容范围 |
| B08 调试 | `src/Common/klib/io.c:9,27–29` 定义模拟器日志地址 | 将原始地址限制在 GBA 输出实现中，保留上层日志调用 |
| C01–C03 启动 | `src/Common/crt0/main.c` 的 `AgbMain`、`src/Common/sys/sys.c:13` 的 `RunMainFunc` | 分离设备初始化和游戏初始化，保持可切换的主函数、随机初始化及软复位顺序 |
| C04 中断 | `src/Common/sys/sys.c:76` 的 `SetOnVBlank`、`SleepUntilKeyCombo:120–133`，`src/Common/sio/sioerror.c:17` 直接写 0x03007FF8 | 保留注册和使能状态。单独处理休眠 SWI、按键唤醒和中断确认 |
| C07 音频 | `src/Common/sound/m4a.c:375` 直接 SWI，同目录含 `m4a_1.S` 与 `m4a_hq_mixer.iwram.S` | 先梳理驱动状态、播放完成条件与设备输出的边界 |
| D02–D04 布局 | `src/Common/sys/proc.c` 的 `ProcDummy`、`include/proc.h` 的 `PROC_HEADER_EXT`、`include/event.h:9` 的 `EventScr` | 检查派生 Proc 容量、填充和对齐。事件字已用 uintptr_t，仍需核对脚本步长和回调类型 |
| D06/D07 资源 | `src/reloc/Reloc.S:6` 的 `pr_PInfoTable` | 以此根表验证 Native 符号定义和嵌套指针。保留 GBA 的四字节单元格，区分原始字节块与地址表 |
| D08 指令 | `src/Common/gameflow/playrank.c:990–993` 的 `FillPlayRankFogsToBG` 是裸汇编函数，`src/Common/banim/source/banim_efxsound.c:187,436–437` 绑定 ARM 寄存器 | 前者需等价实现，后者先核对寄存器约束用途。两者均不能直接交给 x64 编译器 |

### C05 帧等待清单

| 源文件（相对 src/Common） | 函数 | 等待行 |
| --- | --- | ---: |
| gameflow/bm.c | OnMain | 378 |
| banim/source/banim_ekrbattle.c | InBattleMainRoutine | 153 |
| banim/source/banim_ekrutils.c | OnMainBas | 545 |
| sio/sioerror.c | OnMain_SioErrorWait | 33 |

四处都调用 `VBlankIntrWait()`。检查等待前后控制流、`main_loop_ended` 及当前注册的回调。特别是 `sioerror.c:98` 会切换到 `OnVBlank_SioError`。集中调度时避免重复等待或漏掉 Proc Tree 0 的推进。

## 4. 复查方法

在仓库根目录运行以下只读 Python 片段可重算上表。要展开某类命中，可在循环内按 `hits` 的文件名过滤，再用相同正则检索行号。静态扫描无法验证时序、存档互读、资源内部地址或 64 位结构体的实际尺寸，这些留给后续分阶段验证。

```python
import pathlib, subprocess,re,collections
paths=[p for p in subprocess.check_output(['git','ls-files']).decode().splitlines() if p.startswith(('src/','include/','gamedata/','gameinfo/','contents/','lds/')) and p.endswith(('.c','.h','.s','.S','.inc','.lds','.ld','.cc','.cpp'))]
print(collections.Counter(p.split('/')[0] for p in paths))
data={p:pathlib.Path(p).read_text(errors='replace').splitlines() for p in paths}
for name,pat in [
('IO 寄存器',r'\bREG_\w+'),
('按键寄存器',r'\bREG_KEYINPUT\b'),
('显存和调色板',r'\b(?:VRAM\w*|BG_VRAM\w*|OBJ_VRAM\w*|PLTT\w*|OBJ_PLTT\w*|OAM|BG_(?:CHAR|SCREEN|TILE)_ADDR)\b'),
('显存偏移掩码',r'\bVRAM_OFFSET_MASK\b'),
('物理地址候选',r'\b0x0?[23456789Ee][0-9a-fA-F]{6}\b'),
('BIOS 复制与解压',r'\b(?:Cpu\w*|LZ77\w*|HuffUnComp|RLUnComp\w*)\s*\('),
('DMA',r'\b(?:Dma\w*|DMA\w*|REG_DMA\w*)'),
('阻塞等待',r'\bVBlankIntrWait\s*\('),
('中断与扫描线',r'\b(?:SetOn[HV]\w*|SetIrqFunc|REG_VCOUNT|REG_IE|REG_IME|REG_IF)\b'),
('存档介质',r'\b(?:SRAM\w*|FLASH\w*|SaveHw\w*|gSaveHwOps|ReadSave|WriteSave)\b'),
('音频驱动',r'\bm4a\w*'),
('段与覆盖区',r'\b(?:EWRAM_\w+|IWRAM_\w+|SECTION|NAKEDFUNC)\b'),
('内联汇编',r'\b(?:__asm__|__asm|asm)\b'),
('32 位转换候选',r'\(\s*(?:u32|i32|int|unsigned int)\s*\)'),
('Proc 与填充',r'\b(?:PROC_HEADER\w*|STRUCT_PAD)\b'),
('符号字表',r'^\s*\.word\s+[A-Za-z_]'),
('原版 ROM 引用',r'roms/fe6\.gba'),
('调试输出',r'\b(?:dprintf|io_init|REG_MGBA\w*)\b'),
('串行接口',r'\b(?:REG_SIO\w*|REG_RCNT|Sio\w*)\b')]:
 r=re.compile(pat)
 hits={p:sum(bool(r.search(l)) for l in lines) for p,lines in data.items()}
 hits={p:v for p,v in hits.items() if v}
 c={p:v for p,v in hits.items() if p.endswith('.c')}
 top=max(c,key=c.get) if c else max(hits,key=hits.get,default='-')
 print(f'| {name} | {len(hits)} / {sum(hits.values())} | {len(c)} / {sum(c.values())} | {top} |')
```

## 5. A04 持续检查

从仓库根目录运行[只读脚本](../../tools/scripts/native-audit.py)。默认对比 A03 提交 `b2fe5ae1` 和当前工作区，包含暂存、未暂存及未被忽略的新文件。需要本地 Git 历史中存在基线提交。

```sh
python3 tools/scripts/native-audit.py
python3 tools/scripts/native-audit.py --all --backend
python3 tools/scripts/native-audit.py --base HEAD --summary
```

默认列出新增候选的位置、类别和源码，随后给出计数。按文件路径、类别、去掉首尾空白的整行文本及重复次数比较，单纯移动行号不会产生新增。改写或跨文件搬迁可能重新计入。脚本不解析类型或宏，命中只供复查，不会因出现候选而返回失败。

范围包括 include、src（含 src/platform）、gameinfo、gamedata 和 contents 下的 C、头文件、汇编与 inc。默认排除脚本 `BACKENDS` 中列出的 HAL、底层硬件头、启动代码、GBA 平台目录和存档驱动。用 `--backend` 将这些路径也计入并标记来源。以下是默认范围的行数，和 A00 的全量扫描口径不同。

| 规则 | A03 | B03 后 | 人工复核项 |
| --- | ---: | ---: | --- |
| address | 1228 | 1228 | 区分物理地址、资源数值和注释 |
| cast32 | 128 | 118 | 区分地址截断与正常的整数转换 |
| asm | 26 | 26 | 核对 ARM 指令、寄存器绑定及裸函数 |
| header | 7 | 7 | 共享代码优先使用 HAL，核对残留的存档头依赖 |
| layout | 489 | 489 | 检查 Proc 容量、手工填充及固定偏移 |
| attribute | 1022 | 1022 | 区分平台段属性和通用数据布局需求 |
| register | 565 | 564 | 检查读写副作用，尤其是 DMA 和中断 |

### B01–B03 的边界

- 按键由 [HwReadKeys](../../include/hal/input.h) 返回按下为 1 的位图。Native 实现需合并输入来源并限制在 KEY_ANY 范围内。连按和边沿仍交给原输入逻辑。
- [显存接口](../../include/hal/memory.h) 为 Native 声明按 4 字节对齐的字节数组，定义已由 N03 的 src/platform/native/core/video.c 提供。显存区域判定使用指针宽度的无符号差值。
- 图块函数要求传入相应区域内的地址。准备菜单的 OBJ_VRAM0 + 0x6000 对应 OBJ 编号 0x300、VRAM 编号 0xB00。精灵字体和小地图使用 VRAM 基址，OAM 属性使用 OBJ 基址。
- 存档菜单三个槽的标题直接使用图块编号 0xB40、0xB80、0xBC0。地形描述符的 vram_offset 始终是从 VRAM 起算的字节偏移。datamove.h 中的掩码处理数值偏移，保留原行为。

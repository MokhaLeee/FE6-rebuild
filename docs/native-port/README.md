# FE6-rebuild 跨平台原生移植方案

> [开发路线图与进度](roadmap.md) · [平台依赖审计](dependency-audit.md)
>
> M0 与 M1 并行推进。B04 和 N03 已接入 Linux x64 无窗口入口，尚未运行。

## Linux x64 构建

在仓库根目录使用 CMake 3.16 或更高版本和支持 C11 的 64 位编译器。GBA 仍使用原来的 Makefile。两个目标使用独立的输出目录，避免混用 ARM 与 x86-64 对象。

```sh
cmake -S . -B build/native
cmake --build build/native --target fe6_native -j4
```

[CMake](../../CMakeLists.txt) 将共享源码和 Native 视频后端编入静态库 `fe6_native_core`，再将[无窗口入口](../../src/platform/native/main.c)和所需对象链接为 `build/native/fe6_native`。这一步不需要 SDL3、devkitARM 或原版 ROM。完整游戏构建仍有资源依赖。

[共享运行环境](../../src/Common/gameflow/game_runtime.c)提供 `GameInit`、`SetMainFunc` 和 `RunMainFunc`。每次调用 `RunMainFunc` 只执行当前回调一次，回调可为下一次调度更换主函数。外层不追加 VBlank 或等待。

- GBA 入口先设置硬件和中断，再依次初始化按键、存档介质、Proc、精灵动画、移动单位和随机数。随后读取或初始化全局存档、启动音频、注册 VBlank 并进入 TestMenu 或正常游戏。软复位检查仍在主回调返回后。
- Native 入口先清零虚拟显存和显示寄存器，再初始化按键、Proc 和随机数。输入暂时始终为松开，存档和精灵初始化回调未注册。入口安排一次按键刷新和 Proc 树 1 调度，调用一次 SyncDispIo 后退出。此时没有游戏场景或活动 Proc，尚未实现 VBlank、音频、图形和游戏时钟。
- 目标显式选择 `CONFIG_PLATFORM_NATIVE=1`。GCC 和 Clang 将不同宽度的指针与整数互转诊断升级为错误。
- Proc 树编号使用指针宽度，编号 0–7 与实际父指针采用同一判断规则。分配槽保留 16 个指针宽度的数据字。编译期检查基础 Proc 的大小和对齐，GBA 槽保持 0x6C 字节，Linux x64 槽为 0xD0 字节。派生 Proc 仍需逐个核对（D02）。
- 静态库编译第一章脚本、`PInfoTable` 和支援表。当前入口没有引用这些对象，链接器不会将其拉入程序。`pr_PInfoTable` 留给 D06。接入第一章前仍需补齐 `GetGold`、`SetGold`、`IsBorsBlue`、`ApplyAllHardModeBonusLevels` 和 `EventScr_GameOver`。

### B04 / N03 显示存储

[视频后端](../../src/platform/native/core/video.c) 提供 4 字节对齐的 VRAM、Palette、OAM。共享代码可用 `hw_is_video_range(ptr, length)` 检查完整字节范围，起点须位于区域内，范围不得跨区。直接数组访问仍由调用者负责检查。背景屏幕块使用 BG VRAM 基址加字节偏移，要求 0x800 对齐。

[显示同步](../../src/Common/sys/display.c) 从 gDispIo 写入[寄存器](../../include/hal/registers.h)。Native 按传输宽度复制，保留滚动和窗口的成对写入以及混色字节别名，当前要求小端主机。VCOUNT 和 DISPSTAT 通过只读表达式访问，hw_write_dispstat 只更新中断使能及比较值。扫描线状态推进留给 N06，DMA、IRQ 和计时器尚未模拟。

`hardware.c` 已编入静态库。入口尚未调用 SyncBgsAndPal 或 InitBgs，接入前须分别补齐 CpuSet / CpuFastSet 和 TmFill、InitBmBgLayers、InitOam 等依赖。

### 源码位置与构建边界

| 路径 | 职责 |
| --- | --- |
| [src/platform/native/main.c](../../src/platform/native/main.c) | Native 入口及当前无设备输入实现，仅由 CMake 编译 |
| [src/Common/crt0/main.c](../../src/Common/crt0/main.c) | GBA 入口、设备初始化和游戏启动 |
| [include/game_runtime.h](../../include/game_runtime.h) | 两端共用的初始化和主函数调度接口 |
| [src/Common/gameflow/game_runtime.c](../../src/Common/gameflow/game_runtime.c) | 共享实现及 8 KiB 的游戏临时缓冲区 |

新增 Native 专用文件放在 `src/platform/native/` 下，并在 CMake 中显式列出。[GBA Makefile](../../Makefile) 在收集 C、汇编、PNG 和 TSA 文件时跳过该目录。共享实现放在 `src/Common/`，需要 Native 编译时加入 `fe6_native_core`。

## 1. 目标与范围

保留 GBA 构建和现有游戏规则，让同一套 C 源码也能编译为桌面及移动端原生程序。先在 Linux x64 上跑通现有 TestMenu，再推进 Windows、Android 和 iOS。macOS 可复用桌面后端。首个可玩目标是在原始 240 × 160 画面下完成一回合、存档并恢复。

优先保留 Proc、事件、地图、战斗、技能、菜单及动画脚本的调用方式。上层若直接依赖物理地址、固定结构偏移或中断时序，允许局部改造。Native 直接执行目标 CPU 编译出的游戏代码，只实现游戏实际依赖的 GBA 硬件行为。首版暂缓宽屏、高清资源、触摸直控地图和真实联机。

本文中的目录、接口名和里程碑均为建议。现有 GBA 构建仍按[项目说明](../../README.md)准备工具链及原版 ROM。原生执行与摆脱原版资源依赖是两个独立目标。

## 2. 代码分层

```text
共享游戏代码    Proc / Event / Map / Battle / Menu / Animation
                         │
共享接口        hardware.h / gbasvc.h / SaveHwOps / 必要的 HAL
                ┌────────┴────────┐
GBA             │                 │ Native
devkitARM       │                 ├─ core    虚拟内存、BIOS、DMA、IRQ、时钟
真实寄存器与显存 │                 ├─ ppu     背景、精灵、逐行合成
硬件中断与存档   │                 ├─ audio   播放状态、混音
                │                 └─ SDL3    窗口、输入、音频设备、生命周期
                │                            ├─ 桌面
                │                            └─ Android / iOS
```

- **公共层**沿用已有接口。只为缺少边界的操作增加 `include/hal/` 声明。游戏逻辑不包含 SDL 头文件，也不判断操作系统。
- **GBA 层**保留 Makefile、链接脚本、ARM 汇编和现有内存布局。优先在构建时选择实现，热点路径使用宏或内联函数。无需先批量搬动文件。
- **Native 层**建议按 `src/platform/native/{core,ppu,audio,sdl}` 划分。核心只依赖 C 接口，可在无窗口环境推进逻辑。软件 PPU 用 CPU 合成像素，SDL3 负责呈现、采集输入和输出音频。
- **构建层**保留 `make all`。新增独立 CMake 目标，显式区分共享源码、平台源码和生成资源，隔离构建产物。Android 用 NDK、Gradle 和 CMake，iOS 用 Xcode。先确认远程 Linux 主机的工具链和图形环境。

## 3. 从硬件接口到首次 Native 编译

[静态检查](dependency-audit.md#5-a04-持续检查)、按键读取和显存换算已接入，最小 Linux x64 编译目标已纳入共享源码。按编译反馈逐步解决硬件、指针和链接依赖。

| 任务 | 现有入口 | 建议改动 | 保持的行为 |
| --- | --- | --- | --- |
| B01 | [input.c](../../src/Common/sys/input.c) | 从 `RefreshKeySt()` 提取 `u16 HwReadKeys(void)`。GBA 返回 `(~REG_KEYINPUT) & KEY_ANY`，Native 当前返回 0，后续合并键盘、手柄和触摸状态 | 按下为 1，沿用 `RefreshKeyStFromKeys()` 的边沿和连按算法 |
| B02–B03 | [defines.h](../../include/defines.h)、[prep_utils.c](../../src/Common/prepscreen/prep_utils.c) | 分离显存基址和公共偏移，按 VRAM 或 OBJ 基址换算图块编号 | OBJ 显存偏移 0x6000 对应编号 0x300，按 32 字节为单位 |
| N01 | [Proc](../../src/Common/sys/proc.c)、[事件定义](../../include/event.h)、[资源指针表](../../src/reloc/README.md) | 建立最小 Native 编译目标，纳入代表性 Proc、事件表和一个资源根表 | 检查指针截断、对齐、链接符号和结构容量，记录尚未支持的依赖 |
| C01–C03 | [主入口](../../src/Common/crt0/main.c)、[调度入口](../../src/Common/gameflow/game_runtime.c) | 拆开平台初始化、公共初始化和一次主函数调用。先保留 GBA 等待位置 | 启动顺序、软复位组合键、可替换的主函数和中断回调 |

每次改动独立保持 GBA 可构建。M0 的其余任务与 M1 交叉推进。首批无需 SDL 窗口或完整 PPU。

## 4. 硬件接口与帧时序

### 内存、寄存器和 BIOS

GBA 继续用真实地址。Native 提供有明确对齐和边界的 VRAM（96 KiB）、Palette（1 KiB）和 OAM（1 KiB）缓冲区。显存指针转图块编号时先确定所属区域，再减去区域基址。审计直接常量地址、地址掩码、指针转整数和依赖链接脚本的符号。保留需要用于静态初始化的地址表达式。

普通显示寄存器可映射为可读写字段，保留 `REG_BG1HOFS` 等调用形式。DMA 启动、IRQ 写入确认、计时器和扫描线计数有副作用，需要专门的读写或调度实现。不要让写入只停留在普通变量里。

沿用 [gbasvc.h](../../include/gbasvc.h) 的函数签名。按实际调用补齐复制、填充、解压和仿射运算，核对传输宽度、长度单位和定点舍入。即时 DMA 与按 HBlank、VBlank 触发的 DMA 分开处理。

### 帧调度

[游戏主循环](../../src/Common/gameflow/bm.c)中的 `OnMain()` 更新输入、运行 Proc、准备精灵并置位 `main_loop_ended`。`OnVBlank()` 推进游戏时间、运行 Proc Tree 0、同步低段 OAM，并在主循环完成时提交显示状态、背景、调色板、数据搬运及高段 OAM。保留这个条件和先后关系。

1. 用单调时钟按约 59.73 Hz 推进逻辑。屏幕刷新率只影响呈现。暂停恢复后重置累计时间，限制一次追赶的帧数。
2. 由一个调度器管理帧边界。检查 `bm.c`、`banim_ekrbattle.c`、`banim_ekrutils.c`、`sioerror.c` 四处 `VBlankIntrWait()` 的调用与返回路径。若等待后仍有同帧工作，显式保留续执行顺序，不能简单移除等待。
3. 根据当前注册和启用状态派发回调。SIO 错误画面会切换到 `OnVBlank_SioError`，不能硬编码调用 `OnVBlank()`。避免外层限帧和内层等待重复计时。
4. 逐行处理可见区域、HBlank 与 VCount 事件，记录寄存器修改从哪一行生效。按需补充消隐区行为。先保证游戏依赖的事件顺序，暂不追求 CPU 周期级模拟。

### 图形和音频

从 [hardware.c](../../src/Common/sys/hardware.c) 的同步结果和 OAM 读取画面状态。先做文本背景、图块、调色板、滚动、普通精灵、透明色和优先级，让菜单可读。再按场景补齐窗口、混色、仿射、马赛克和逐行特效。选择 [Forblaze](../../src/Common/banim/efxmagic/forblaze.c) 检查扫描线滚动。输出 240 × 160 像素缓冲，SDL3 等比缩放并保留像素边缘。

保留游戏音频控制接口。审计 [m4a.c](../../src/Common/sound/m4a.c) 与 ARM 汇编混音器的分工。早期允许静音，但等待播放完成的流程必须能够退出。后续将播放状态推进与设备取样分开，处理暂停、恢复和设备变化。

## 5. 数据、指针与存档

| 风险 | 处理方式 |
| --- | --- |
| Proc 分配池 | `ProcDummy` 在公共头后只有 16 个 `u32` 的用户区。逐类检查派生 Proc 大小、对齐、手写填充和偏移。用编译期断言保证每个对象能放入槽位，GBA 保持原布局 |
| 事件脚本 | `EventScr` 已是 `uintptr_t`。同步检查脚本生成端、解释器步长、回调类型及硬编码字节偏移。磁盘或 ROM 中的 32 位字段保持原宽度 |
| 资源重定位 | [Reloc.S](../../src/reloc/Reloc.S) 使用 4 字节绝对地址单元格。GBA 保留现有格式，Native 从同一符号清单生成原生类型的指针定义，保留 `pr_*` 消费接口。先用一个根表验证，再处理嵌套指针 |
| 汇编与二进制资源 | 区分 ARM 指令、纯字节块和含地址的表。指令提供 C 实现，纯数据复用现有生成流程，含地址的表按字段重建。构建时检查资源缺失、长度及对齐 |
| 存档 | 复用 [SaveHwOps](../../include/hacks/save-hw.h)，增加文件后端。把存档区域地址转换为有边界检查的字节偏移。根据 `ops_4k` 明确扇区及布局，先支持一种已确认的布局 |

参考[内存模型](../memory.md)和[存档设计](../../src/Core/SaveData/README.md)。文件中只保存规定格式的字节。跨平台互读需核对版本、校验、字节序和字段宽度，并用副本做双向验证。发现不兼容存档时保留原文件，避免初始化流程覆盖。写入时采用临时文件与平台支持的安全替换方式，正常存档时及时落盘。

## 6. 桌面与移动端

- **桌面**先支持键盘、手柄、整数缩放和可配置存档目录。Linux 无显示设备时可先进行核心构建与离屏渲染，窗口及输入仍需在图形环境确认。
- **Android / iOS**首版横屏，虚拟按键使用多点触控，按触点跟踪方向键与动作键组合。按安全区域布置控件，失焦时清空按键。后续如需点击地图，再扩展地图交互层。
- **生命周期**采用可让出控制权的单帧入口，可接入 [SDL3 主循环回调](https://wiki.libsdl.org/SDL3/README-main-functions)。切后台时暂停逻辑和音频、刷新已提交存档，恢复时重置时钟并按需重建显示资源。
- **打包**区分只读应用资源和可写用户存档。尽早做 ARM64 编译检查，正式签名与分发单独安排。参考 [Android 构建说明](https://wiki.libsdl.org/SDL3/README-android)和 [iOS 构建说明](https://wiki.libsdl.org/SDL3/README-ios)。

## 7. 里程碑和验收

以下为后续验收计划。按仓库约定，代码改动先执行 GBA 构建，运行测试须另获明确授权。记录基线提交、构建配置、输入序列、随机种子和首次差异帧，便于定位回归。

| 阶段 | 交付内容 | 验收条件 |
| --- | --- | --- |
| M0 接口准备 | 输入、显存偏移、启动拆分、依赖清单 | 每个 patch 的 `make all` 成功，GBA 无新增未解析除法例程 |
| M1 原生核心 | Linux x64 构建、Proc、事件、资源根表、基本调度 | 能启动最小逻辑路径，指针可往返，Proc 槽位满足尺寸与对齐要求 |
| M2 首屏 | 软件 PPU、SDL3 窗口、输入和必要的资源 | 现有 [TestMenu](../../src/Test/testmenu/testmenu.c) 能显示和导航，按键边沿、连按及 `gTestMenuProbe` 结果与 GBA 基线一致 |
| M3 可玩回合 | 章节事件、地图、移动、战斗计算、文件存档 | 固定输入完成一回合并重启读档，对照单位位置、HP、行动状态和事件标志 |
| M4 桌面完善 | 战斗动画、音频、Windows 构建 | 对照地图、菜单和魔法特效关键帧，检查声音、帧节奏、软复位及存档互读 |
| M5 移动端 | Android、iOS ARM64 包及触控 | 真机完成组合按键、切后台、恢复、重启读档，高刷新率下游戏速度一致 |

分别在 N07 和 N09 实施前确认首个存档布局和资源生成方式。进入 M3 前明确各场景需要的显示模式及音频等待行为。待原版画面与逻辑稳定后，再单独评估宽屏、高清素材与触摸直控。

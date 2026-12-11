# 内存模型与数据隔离

本文定义 fe6-rebuild 的地址空间模型：ROM 里代码、reloc 指针区、内核数据（kdata）
和用户数据（user data）各自占哪一段、哪些大小是强制的、哪些不是。EWRAM / IWRAM /
SRAM 的划分见 §6。

- 开发规范（怎么新增表、怎么写消费者）：`src/reloc/README.md`
- 现状评估与后续工作：`src/reloc/assessment.md`

## 1. 总览

GBA 卡带 ROM 映射在 `0x08000000`–`0x09FFFFFF`（32 MiB）。本作不做 ROM 到 RAM
的覆盖，代码和数据都就地读；运行时可写状态放 EWRAM/IWRAM，不参与本文模型。

```
0x08000000  +--------------------------------+
            | ROM header + .crt0 + .text     |  代码区
            | + .iwram_code LMA              |  大小不强制，上限 0x08100000
0x08100000  +--------------------------------+
            | .reloc                         |  reloc 区
            | fixed as size=0x20000          |  前 0x98 字节是 38 个单元格
0x08120000  +--------------------------------+  __reloc_map_end
            | kdata                          |  内核只读数据
            | .data + .rodata                |  大小不强制
            +--------------------------------+  __rodata_start
            | user data                      |  用户可定制数据
            | .gameinfo_data                 |  大小不强制
            | .content_data                  |
            +--------------------------------+  __rodata_end = ROM 文件尾
```

## 2. 分区

| 区 | 起点 | 大小 | 硬边界 |
|---|---|---|---|
| 代码区 | `0x08000000` | 不强制 | 必须 `<= 0x08100000` |
| reloc 区 | `0x08100000` | 固定 `0x20000` | `0x08120000` |
| kdata | `0x08120000` | 不强制 | 结束于 `__rodata_start` |
| user data | `__rodata_start` | 不强制 | `<= 0x0A000000` |

### 2.1 代码区

- `0x08000000` 是硬件固定的 ROM 头位置，不能挪；头之后是 `.crt0` 和 `.text`。
- `.iwram_code` 的 VMA 在 `0x03000000`，加载镜像（LMA）跟在 `.text` 后面，
  启动时由 `crt0` 拷到 IWRAM；这段 LMA 也算代码区。
- 代码区**不设固定大小**，但不得超过 `0x08100000`。超过就必须改 reloc 基址，
  那是一次 ABI 变更，不能悄悄发生。

### 2.2 reloc 区（固定 `0x20000`）

- 从 `0x08100000` 开始，长度固定 `0x20000`（128 KiB）。
- 前 `0x98` 字节是当前 38 个指针单元格（4 字节/项），其余是保留槽。
- 新增表直接往保留槽追加，不改基址、不移动 kdata。
- 128 KiB 可容纳 32768 个单元格；按现在的增长速度，这个上限不是瓶颈。
- reloc 区是**整块保留**的：即使只填了 `0x98` 字节，`0x08120000` 之前也不放
  任何别的东西。这样 kdata 的起点始终是 `0x08120000`，工具和链接脚本都不需要
  跟着单元格数量调整。
- 目标写法（当前 lds 只填了 `0x98` 字节，剩下的空洞地址上等价，但建议显式 pad）：

  ```ld
  RELOC_BASE = 0x08100000;
  RELOC_SIZE = 0x20000;

  .reloc RELOC_BASE : AT (RELOC_BASE)
  {
      KEEP(*(.rodata.reloc_list))
      . = RELOC_BASE + RELOC_SIZE;
  } >rom = 0xff

  __reloc_map_start = RELOC_BASE;
  __reloc_map_end   = RELOC_BASE + RELOC_SIZE;
  __krodata_start   = __reloc_map_end;
  ```

### 2.3 kdata

- 从 `0x08120000` 开始，收 `*(.data*)` 和 `*(.rodata*)`。
- 大小**不强制**：随内核代码和数据增长，链接器自然往后排。
- 结束位置就是 `__rodata_start`。它是链接期符号，不是固定常量；外部工具
  要读符号表或 reloc 表头，不能硬编码。

### 2.4 user data

- 紧接 kdata，起点 `__rodata_start` 由链接器给出。
- 收 `.gameinfo_data`（`GAMEINFO_DATA`）和 `.content_data`（`CONTENT_DATA`）。
- 大小**不强制**：用户可以继续往 ROM 尾部追加，只要不超过 `0x0A000000`。
- `__rodata_end` 通常就是 ROM 文件尾。二次修改时把新表写在它后面即可，
  不需要扩展现有段。
- 如果将来要对外发布 "内核 ROM + 独立数据包"，才需要把 `__rodata_start`
  固定成常量；那是另一种发布模型，见 5.3。

### 2.5 段归属规则

- 用户可定制的数据必须显式标 `GAMEINFO_DATA` 或 `CONTENT_DATA`；
- 只写 `const` 或 `CONST_DATA` 会落到 kdata，用户无法搬移；
- 代码自带资源（UI 图、技能特效等）应留在 kdata，不要放 `.content_data`，
  否则会制造内核直接引用。

### 2.6 边界必须可检查

设计上要求链接期断言，不能靠人肉记住：

```ld
ASSERT(__text_end <= __reloc_map_start,
       "text overflows reloc area")
ASSERT(__iwram_code_lma_end <= __reloc_map_start,
       "iwram image overflows reloc area")
ASSERT(__reloc_map_size == 0x20000,
       "reloc area must stay 0x20000")
ASSERT(__krodata_start == __reloc_map_end,
       "kdata must start right after reloc area")
ASSERT(__krodata_end == __rodata_start,
       "user data must follow kdata")
ASSERT(__rodata_end <= 0x0A000000,
       "rom overflow")
```

`__reloc_map_size` 不是现成符号，需要先在脚本里定义，例如
`__reloc_map_size = SIZEOF(.reloc);`，或者直接用常量 `RELOC_SIZE`。

## 3. 地址稳定性

| 地址/符号 | 是否 ABI | 说明 |
|---|---|---|
| `0x08000000` ROM 头 | 是（硬件） | GBA 规定 |
| `0x08100000` reloc 基址 | 是 | 工具和代码都按它取单元格 |
| 单元格偏移（`0x00`–`0x94`…） | 是 | 只能追加，不能插入/重排 |
| `0x08120000` kdata 基址 | 是 | 由 reloc 区固定大小推出 |
| kdata 大小、表地址 | 否 | 随构建变化 |
| `__rodata_start` | 否（当前） | 随 kdata 变化；固定基址是另一套发布模型 |
| user data 大小、表地址 | 否 | 用户可改 |

结论：对外部工具而言，**只有 `0x08100000` 和单元格偏移是常量**。
表地址一律从单元格读，`__rodata_start` 一律从符号表或表头读。

## 4. 访问模型

```
内核代码 --(常量 0x08100000 + 偏移)--> 单元格 --(链接期填入)--> 根表 --> 数据
```

- 编译器在代码里常量化的只是**单元格地址**，不是表地址。
- 单元格内容在 ROM 里，二次修改时改这 4 字节即可，不需要改代码。
- 没有 MMU，所谓 "隔离" 是链接期约定 + 检查，不是硬件保护。

## 5. 扩展规则

### 5.1 新增一张可定制表

在 reloc 区末尾追加一个单元格，kdata / user data 的基址都不变。
操作步骤见 `src/reloc/README.md`。

### 5.2 新增一个分区

必须重新定义 ABI：更新本文、更新 `lds`、更新外部工具，并保证
`0x08100000` / `0x08120000` 不变，或接受一次全量工具迁移。
不允许在 reloc 区和 kdata 之间"临时"插一段。

### 5.3 是否固定 user 基址

| 方案 | 优点 | 代价 |
|---|---|---|
| 动态（当前） | 省 ROM，kdata 想长多大就长多大 | `__rodata_start` 每次构建都可能变，工具必须读符号 |
| 固定（例如 `0x08600000`） | 数据包地址稳定，可硬编码 | 中间留洞；kdata 有上限；需要重新划分预算 |

在没有"内核和数据分开发布"的需求前，保持动态即可。

### 5.4 空间预算

2026-11-16 构建实测（仅用于说明量级）：

| 项 | 值 |
|---|---|
| 代码区结束 | `0x08081FB0`（距上限约 500 KiB） |
| reloc 区 | `0x08100000`–`0x08120000`，已用 `0x98` |
| kdata | `0x08120000`–`0x084BC148`，约 3.6 MiB |
| user data | `0x084BC148`–`0x088FD450`，约 4.25 MiB |
| ROM 文件 | 9,426,000 B，距 32 MiB 上限约 23 MiB |

## 6. RAM 划分

ROM 是只读的，运行时状态放在 EWRAM / IWRAM / SRAM 三块里。这一节说它们的划分，
以及新数据该往哪一块放。

### 6.1 总览

| 区域 | 起点 | 容量 | 内容 |
|---|---|---|---|
| EWRAM | `0x02000000` | 256 KiB | 覆盖层区（`0x02000000`–`0x02019440`）+ `.ewdata` 常驻数据（`0x02019440`–`0x02037100`） |
| IWRAM | `0x03000000` | 32 KiB | `.iwram_code`、`.bss`/`iwram_data`、栈、IRQ 标志 |
| SRAM | `0x0E000000` | 32 KiB | 存档槽，见 `src/Core/SaveData/README.md` |

### 6.2 EWRAM（`0x02000000`，256 KiB）

```
0x02000000  ┌────────────────────────────┐
            │ overlay area (ov0..4/wm)   │  0x19440, shared by all six overlays
0x02019440  ├────────────────────────────┤
            │ .ewdata (resident)         │  0x1DC00
0x02037100  ├────────────────────────────┤
            │ free                       │  0x8F00 (35.8 KiB)
0x02040000  └────────────────────────────┘
```

#### 6.2.1 覆盖层区

六个输出段都从 `0x02000000` 开始、`NOLOAD`、**互相覆盖**：同一时刻只有一个在
用，靠「切换场景时显式初始化」保证状态干净，而不是靠清零。

| 段 | 属性 | 谁在用 | 大小 | 结束地址 |
|---|---|---|---|---|
| `.ov0` | `EWRAM_OVERLAY(0)` / `EWRAM_OVERLAY_BMAP` | 地图、prep、状态画面、预言、结局… | `0x16320`（88.8 KiB） | `0x02016320` |
| `.ovw` | `EWRAM_OVERLAY(worldmap)` | 世界地图（`gWmImgBuf`） | `0x9600`（37.5 KiB） | `0x02009600` |
| `.ov1` | `EWRAM_OVERLAY(banim)` / `EWRAM_OVERLAY_ANIM` | 战斗动画、战斗弹窗 | `0x19440`（101.1 KiB） | `0x02019440` |
| `.ov2` | `EWRAM_OVERLAY(savemenu)` / `EWRAM_OVERLAY_ENTR` | 存档菜单（`ENTR` 目前为空） | `0x468`（1.1 KiB） | `0x02000468` |
| `.ov3` | `EWRAM_OVERLAY_TEST` | testmenu（暂空） | 0 | — |
| `.ov4` | `EWRAM_OVERLAY_PROMOTION` | 转职画面 | `0xFF54`（63.8 KiB） | `0x0200FF54` |

覆盖层区的结束地址取六者最大：`0x02019440`（banim）。也就是说整块预留 101 KiB，
实际同时只占其中一块。

命名有两种：数字 `EWRAM_OVERLAY(0..4)`（历史写法，`0` 用得最多），和带名字的
`EWRAM_OVERLAY(worldmap)` / `(banim)` / `(savemenu)`。`lds/gba_cart.lds` 里
`.ov1` / `.ov2` 各出现两次（先收 banim / savemenu，再收数字 `1` / `2`），它们地址
相同，等价于共用。`include/attributes.h` 里的 `EWRAM_OVERLAY_BMAP` / `_ANIM` /
`_ENTR` / `_TEST` / `_PROMOTION` 就是数字别名。

> 读 `nm` 时注意：`__ewram_ov1_end` / `__ewram_ov2_end` / `__ewram_ov3_end` 会被
> 后面那个空的重复定义覆盖成 `0x02000000`，不是真实用量。判断覆盖层区大小用
> `__ewram_overlay_end`，或者 `objdump -h` 看每个 `.ov*` 段。

#### 6.2.2 `.ewdata` 常驻数据

从 `__ewram_overlay_end` 起（对齐 `0x100`，所以 LMA `0x02019440`、VMA `0x02019500`），
收 `EWRAM_DATA` 的常驻全局，末尾是 crt0 的 scratch `gBuf`（`0x2000`，固定在
`0x02035100`）：

```
0x02019500  .ewram* / ewram_data / .ewram_data    resident EWRAM globals
            ...
0x02035100  gBuf                                 0x2000, crt0 / system scratch
0x02037100  __ewram_end
```

- `gBuf` 放在最后是刻意的：它被很多系统当临时缓冲（`setup_skill_list()` 的
  去重表、存档打包、各种加载器），放在低地址会和常驻数据抢空间。
- 用 `EWRAM_DATA` 声明的变量都在这里，跨场景存活。

### 6.3 IWRAM（`0x03000000`，32 KiB）

```
0x03000000  ┌────────────────────────────┐
            │ .iwram_code                │  0x133C (4.8 KiB), copied from ROM at boot
0x0300133C  ├────────────────────────────┤
            │ .bss / iwram_data / COMMON │  0x42DC (16.7 KiB)
0x03005618  ├────────────────────────────┤
            │ free                       │  0x27E8 (10 KiB)
0x03007E00  ├────────────────────────────┤
            │ usr stack (0x1A0)          │
0x03007FA0  ├────────────────────────────┤
            │ irq stack (0x60)           │
0x03008000  └────────────────────────────┘  __iwram_top
```

- `.iwram_code`：`IWRAM_FUNC` 标记的函数，VMA 在 IWRAM、LMA 在 ROM
  （`0x0807F140`），crt0 启动时整段拷进去。只给真正热、且必须零等待的函数
  （中断、逐帧计时、战斗热路径），普通代码留在 ROM 里跑。
- `.bss` 段同时收 `iwram_data` / `.iwram_data` / `COMMON`，`IWRAM_DATA` 的变量
  和普通 `bss` 都在这里。
- 栈：`__sp_usr = 0x03007E00`、`__sp_irq = 0x03007FA0`，`0x03007FF8` 是
  `__irq_flags`。
- 32 KiB 很紧（已用约 22 KiB，其中栈 0.5 KiB），**没有自动溢出检查**：段写超了
  链接器会报错，但运行期栈溢出不会，往 IWRAM 加东西要谨慎。

### 6.4 SRAM（`0x0E000000`，32 KiB）

存档介质，槽布局、4K 分块、校验范围都在 `src/Core/SaveData/README.md`，这里不重复。

### 6.5 新数据放哪

| 情况 | 放哪 |
|---|---|
| 跨场景存活、启动时初始化一次 | `EWRAM_DATA`（`.ewdata`） |
| 只在某个界面 / 某段流程里用的 scratch | `EWRAM_OVERLAY(n)`，并确认该界面独占 |
| 每帧都要跑、且必须零等待的函数 | `IWRAM_FUNC` + `IWRAM_DATA`（省着用） |
| 只读表、文本、图像 | ROM（kdata / 用户区，见 §2） |

覆盖层里的变量**不会自动清零**：进界面时自己 `= 0` / `memset`，退出时不要指望
别人帮你清。共用同一块的模块之间没有隔离检查，命名上说明归属（`gPrep*`、
`gAugury*`…）是唯一的约定。

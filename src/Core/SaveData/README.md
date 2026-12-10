# SaveData 存档系统设计

> 一句话：32KB SRAM 分成 1 个元数据区 + 1 个中断存档槽 + 3 个章节存档槽；数据用
> 「chunk 表 + 打包结构体」逐块读写，4K 扇区模式下 **一个 chunk 不能跨 4K 块**，
> 这是改存档数据结构时最容易踩的坑。
>
> 改存档数据之前，先看 §5（4K 分块规则）和 §8（改动 checklist）。

## 1. 文件与职责

| 文件 | 职责 |
|---|---|
| `include/save.h` | `save_id` 枚举、`SAVE_KIND_*`、magic 常量 |
| `include/save_core.h` | `GlobalSaveInfo` / `SaveBlockInfo` 结构、全局区读写、`Checksum16` |
| `include/savelayout.h` | SRAM / FLASH 两套布局（`ems_format_offset_sram/flash`、`EMS_BLOCK_*`、`struct EmsBlockInfo`）、`struct EmsChunk`、chunk 表声明 |
| `include/save_game.h` | 单位保存数量（52/50/10）、`PlaySt` 相关 API；旧的 `GameSaveBlock` / `SuspendSaveBlock` 已废弃 |
| `include/save_stats.h` | `ChapterStats`、通关记录 API |
| `include/pid-stats.h` | `PidStats`、`DEFEAT_CAUSE_*`、各 pid 统计 API |
| `include/hacks/skill-learn.h` | `SkillDynStat`（已学技能位图 + 8 个装备槽）、学习表与 `LearnSkill` API |
| `include/hacks/save-hw.h` | `struct SaveHwOps`（init / wipe / write / read）+ 后端表声明 |
| `modular-save/GlobalInfo.c` | 元数据区（`GlobalSaveInfo`）的读、写、初始化 |
| `modular-save/BlockInfo.c` | `SaveBlockInfo` 表、槽地址、有效性判定 |
| `modular-save/EmsFuncs.c` | 两张 chunk 表 + 各 chunk 的打包 / 解包函数 |
| `source/save_game.c` | 存档流程（写 / 读 / 复制 / 失效）、ems 读写循环、校验 |
| `source/save_core.c` | 低层工具：`Checksum16`、`SramChecksum32`、地址换算 |
| `source/save_stats.c` | 章节统计的清空 / 累加、通关记录 |
| `src/Common/unit/pid-stats.c` | pid 统计的清空 / 累加（战斗数、胜场、败因等） |
| `src/Core/SkillSys/SkillDyn.c` | `gSkillDynStats` 的取用（按 pid + affinity 过滤）与清空 |
| `hw-ops/hw.c` | 编译期选 `SaveHwOps_Sram` / `SaveHwOps_Flash`（`gSaveHwOps`），`WriteSave()` / `ReadSave()` / `WipeSave()` 全走 ops；`ops_4k` 标志决定写路径 |
| `hw-ops/gbasram*.c` | SRAM 后端（常编）：`SaveHwOps_Sram` 表 + `ReadSramFast` / `WriteAndVerifySramFast` / `WipeSram` |
| `hw-ops/gbaflash*.c` | flash 后端（常编）：`SaveHwOps_Flash` 表 + `flash_init` / `flash_read` / `flash_write` / `flash_reset`，每次写会先擦扇区 |

## 2. 物理布局

存档映射在 `0x0E000000`（`CART_SRAM`）：SRAM 是 32K（`CART_SRAM_SIZE = 0x8000`），
flash 是 64K（`FLASH_SIZE = 0x10000`）。**两种介质用两套布局**（`include/savelayout.h`，枚举名带 `_SRAM` / `_FLASH` 后缀，
互不共用）：

- **SRAM**（`CONFIG_SAVE_USE_FLASH = 0`）：字节可寻址、没有扇区，槽紧挨着排，沿用历史
  偏移；写入时每个槽一段连续写。
- **FLASH**（`CONFIG_SAVE_USE_FLASH = 1`）：按 4K 扇区擦除，每个槽都从 4K 边界开始、
  长度是 4K 的整数倍，擦除才不会波及邻居；写入按 4K 块攒满再写。

```
SRAM (32K)
0x0000  ┌──────────────────────────┬────────┐
        │ meta                     │ 0x0100 │
0x0100  ├──────────────────────────┼────────┤
        │ suspend                  │ 0x2B00 │
0x2C00  ├──────────────────────────┼────────┤
        │ save0                    │ 0x1B00 │
0x4700  ├──────────────────────────┼────────┤
        │ save1                    │ 0x1B00 │
0x6200  ├──────────────────────────┼────────┤
        │ save2                    │ 0x1B00 │
0x7D00  ├──────────────────────────┼────────┤
        │ pad                      │ 0x0300 │
0x8000  └──────────────────────────┴────────┘
```

```
FLASH (64K)
0x00000  ┌──────────────────────────┬────────┐
         │ meta                     │ 0x1000 │
0x01000  ├──────────────────────────┼────────┤
         │ suspend   (4 sectors)    │ 0x4000 │
0x05000  ├──────────────────────────┼────────┤
         │ save0     (2 sectors)    │ 0x2000 │
0x07000  ├──────────────────────────┼────────┤
         │ save1     (2 sectors)    │ 0x2000 │
0x09000  ├──────────────────────────┼────────┤
         │ save2     (2 sectors)    │ 0x2000 │
0x0B000  ├──────────────────────────┼────────┤
         │ free      (5 sectors)    │ 0x5000 │
0x10000  └──────────────────────────┴────────┘
```

SRAM 只有 32K，布局贴着容量排（当前数据 25202 字节，剩 7566）；flash 是 64K，所以那套
放得开：SUS 4 个扇区（4 个全用上）、每个章节存档 2 个扇区（用 2 个），最后还空着 8K。

两套布局各是一张 `struct EmsBlockInfo { u16 offset; u16 size; }` 表
（`gEmsBlockInfoSram` / `gEmsBlockInfoFlash`，见 `modular-save/BlockInfo.c`），编译期用
`gpEmsBlockInfo` 选一套。`GetSaveWriteAddr()`、`WriteSaveBlockInfo()`、
`CopyGameSave()`、`ems_write_loop()` / `ems_read_loop()` 的槽地址和槽大小都从这张表取，
代码里没有散的 `EMS_OFFSET_*` 常量。

- `SAVE_SUSPEND` 和 `SAVE_SUSPEND_ALT` 共用同一个槽（`SAVE_SUSPEND_ALT` 目前没有使用者）
- `SAVE_MULTIARENA` / `SAVE_XMAP` 没有分配槽位，写 `block_info` 时会直接置成无效

### 2.1 对齐与分块

| | SRAM | FLASH |
|---|---|---|
| 槽起点 4K 对齐 | 否（0x0100 / 0x2C00） | 是（0x1000 / 0x5000 ...） |
| 写入方式 | 每槽一段连续写 | 按 4K 扇区攒满再写 |
| 擦除 | 无 | 写前必须擦除整扇区 |
| chunk 能否跨块 | 没有「块」的概念 | 不能 |

两个后端（`gbasram.c` / `gbaflash.c` 及其 `iwram` 部分）都是**无条件编进 ROM** 的，
各自导出一张 ops 表。`configs.h` 里的 `CONFIG_SAVE_USE_FLASH`（0 = SRAM，1 = flash）
只在**两处**编译期起作用：`hw.c` 选默认用哪张 `SaveHwOps`、`BlockInfo.c` 选哪张
`EmsBlockInfo`。其余逻辑全部运行时看 `gSaveHwOps->ops_4k`：

- `save_game.c`：为真走 `ems_write_loop_4k()` / `ems_read_loop_4k()`（按 4K 块攒），
  否则走 `ems_write_loop_flat()` / `ems_read_loop_flat()`（一段连续写）；
- `BlockInfo.c` / `GlobalInfo.c`：为真才做「读 4K → 改 → 写回 4K」；
- `GlobalInfo.c`：存档标记也按它选（`"AGB-FE8"` / `"AGB-FE7"`）。

所以加一个后端只要在 `hw.c` 里挂一张 ops 表、在 `BlockInfo.c` 里挂一张布局表，
写路径和 RMW 都跟着 `ops_4k` 自动走。

`ops_4k` 为真时，`ReadSaveBlockInfo()` / `WriteSaveBlockInfo()` / `WriteGlobalSaveInfo()`
都是「读 4K → 改自己那几个字节 → 写回 4K」：`GlobalSaveInfo` 和 `SaveBlockInfo` 表
同处 0x0000 这个扇区，整扇区重写才能保住对方。否则各自只写自己的字节数。

## 3. 元数据区

### 3.1 GlobalSaveInfo（0x0000，0x20 字节）

| 字段 | 说明 |
|---|---|
| `name[8]` | 固定标记，**兼作布局版本**：SRAM `"AGB-FE7"` / FLASH `"AGB-FE8"`；改名就等于让旧档在启动时被判成无存档并整体清掉 |
| `magic32` / `magic16` | `SAVE_MAGIC32` (0x11217) / `SAVE_MAGIC16` (0x200A) |
| `completed*` | 通关标记 |
| `cleared_playthroughs[12]` | 通关记录 |
| `checksum` | `Checksum16()` 覆盖 `offsetof(checksum)` 之前的字段 |
| `last_game_save_id` | 上次写入的章节存档槽 |
| `last_suspend_slot` | 上次中断存档槽 |

读取判定（`ReadGlobalSaveInfo()`）依次检查：`name` 字符串 → 两个 magic → `checksum`。
初始化（`InitGlobalSaveInfo()`）会先 `WipeSave()` 把整个 SRAM 填 `0xFF`。

### 3.2 SaveBlockInfo 表（0x0020，7 项各 0x10 字节）

| 字段 | 说明 |
|---|---|
| `magic32` / `magic16` | 章节存档 / 中断存档都要求 `SAVE_MAGIC32`；`magic16` 必须是 `SAVE_MAGIC16` |
| `kind` | `SAVE_KIND_GAME` / `SAVE_KIND_SUSPEND` / `SAVE_KIND_INVALID` |
| `offset` | 该槽在 SRAM 中的偏移（由 `GetSaveWriteAddr()` 得出） |
| `size` | `gpEmsBlockInfo[EMS_BLOCK_SAV0 / EMS_BLOCK_SUS].size` |
| `checksum32` | `SramChecksum32(offset, size)` |

有效性判定（`ReadSaveBlockInfo()`）：`magic16` → `magic32` → `VerifySaveBlockChecksum()`。
「失效」（`Invalidate*Save()`）就是把 `kind` 设成 `SAVE_KIND_INVALID`，同时
`magic16 = 0`、`size = 0`、`offset = 0`，于是下一轮读取直接判定无效。

> 这条注只对 FLASH 成立：`WriteSaveBlockInfo()` 是「读 4K → 改这 0x10 字节 → 写回
> 4K」，把同扇区其它内容原样带过去。SRAM 下直接写这 0x10 字节。

## 4. 存档块内容：chunk 表

单位、统计、补给品等不是整块 `memcpy`，而是按「打包结构体」逐字段写，由
`modular-save/EmsFuncs.c` 的两张表驱动：

| 表 | 用途 | 数据源 |
|---|---|---|
| `gMsaChunk` | 章节存档（SAV） | `WriteGameSave()` / `ReadGameSave()` |
| `gMsuChunk` | 中断存档（SUS） | `WriteSuspendSave()` / `ReadSuspendSave()` |

每个 `struct EmsChunk` 是 `{ size, save, load, chunk_idx }`，`save(buf, size)` 负责把
内存数据打包到 `buf`，`load(buf, size)` 反过来；`size` 是这一块要写的**字节数**，
打包函数内部用 `size / sizeof(记录)` 算条数（除法走 `k_udiv`）。

打包结构体（`EmsFuncs.c`）：

| 结构体 | 尺寸 | 用途 | 特点 |
|---|---|---|---|
| `MsaPackedUnit` | 0x30 | SAV 我方单位 | 不存 `hp` / `mp`，读档回满 |
| `MsuPackedUnitAlly` | 0x38 | SUS 我方单位 | 存 `hp`、整字节 `mp`、`torch`、debuff |
| `MsuPackedUnitAI` | 0x3C | SUS 敌军 / 友军 | 额外存 `ai_*` 字段 |

三张结构体都有 `_Static_assert` 锁尺寸；打包入口先 `memset(pack, 0, sizeof(*pack))`，
避免补位字节把栈上垃圾写进存档。

### 4.1 `gMsaChunk`（章节存档，SRAM 槽 0x2C00 / FLASH 槽 0x5000，总量 0x142D = 5165）

SAV 一共 5165 字节，槽内偏移两种介质完全相同，但 **4K 模式下我方单位整块落到块 1**
（`0xACD + 0x960 > 0x1000`，chunk 不能跨块也不拆）。图里标 SRAM 的绝对地址，FLASH 下
整体 +0x2400（0x5000 - 0x2C00）。

```
MSA / SAV0 slot (SRAM): 0x2C00 .. 0x46FF, slot size 0x1B00

block 0  [0x2C00 .. 0x3BFF]  used 0x0ACD, rest 0x533 unused
block 1  [0x3C00 .. 0x46FF]  used 0x0960   (flash: 块 0 0x5000, 块 1 0x6000)

0x2C00  ┌────────────────────────┬────────┐
        │ PlaySt                 │ 0x0020 │
0x2C20  ├────────────────────────┼────────┤
        │ supply 100 x u16       │ 0x00C8 │
0x2CE8  ├────────────────────────┼────────┤
        │ gPidStats[50]          │ 0x03E8 │
0x30D0  ├────────────────────────┼────────┤
        │ gSkillDynStats[50]     │ 0x0578 │
0x3648  ├────────────────────────┼────────┤
        │ gChapterStats[32]      │ 0x0080 │
0x36C8  ├────────────────────────┼────────┤
        │ permanent flags        │ 0x0005 │
0x36CD  ├────────────────────────┼────────┤
        │ ally units 50 x 0x30   │ 0x0960 │
0x402D  └────────────────────────┴────────┘
```

`Slot off` 相对槽起点，`Block` 是 4K 模式下落进哪个块。

| # | Slot off | Size | Block | Contents | Packer |
|---|---|---|---|---|---|
| 0 | 0x0000 | 0x0020 | 0 | `PlaySt` | `EMS_SavePlaySt` / `EMS_LoadPlaySt` |
| 1 | 0x0020 | 0x00C8 | 0 | supply items, 100 x u16 | `EMS_SaveSupplyItem` / `EMS_LoadSupplyItem` |
| 2 | 0x00E8 | 0x03E8 | 0 | `gPidStats[50]` (0x14 each) | `EMS_SavePidStats` / `EMS_LoadPidStats` |
| 3 | 0x04D0 | 0x0578 | 0 | `gSkillDynStats[50]` (0x1C each) | `EMS_SaveDynSkillStats` / `EMS_LoadDynSkillStats` |
| 4 | 0x0A48 | 0x0080 | 0 | `gChapterStats[32]` | `EMS_SaveChapterStats` / `EMS_LoadChapterStats` |
| 5 | 0x0AC8 | 0x0005 | 0 | permanent flags | `EMS_SavePermanentFlags` / `EMS_LoadPermanentFlags` |
| 6 | 0x0ACD | 0x0960 | 1 | ally units, 50 x `MsaPackedUnit` (0x30) | `Msa_SaveUnit_Ally` / `Msa_LoadUnit_Ally` |
| - | 0x142D | - | - | end (absolute 0x402D) | - |

### 4.2 `gMsuChunk`（中断存档，SRAM 槽 0x0100 / FLASH 槽 0x1000，总量 0x24EB = 9451）

SUS 两种介质的写法不同，所以给两张图。

**SRAM：一段连续写，0x0100 一路排到 0x25EB**

```
0x0100  ┌────────────────────────┬────────┐
        │ PlaySt                 │ 0x0020 │
0x0120  ├────────────────────────┼────────┤
        │ gPidStats[50]          │ 0x03E8 │
0x0508  ├────────────────────────┼────────┤
        │ gSkillDynStats[50]     │ 0x0578 │
0x0A80  ├────────────────────────┼────────┤
        │ ally units 50 x 0x38   │ 0x0AF0 │
0x1570  ├────────────────────────┼────────┤
        │ red units 50 x 0x3C    │ 0x0BB8 │
0x2128  ├────────────────────────┼────────┤
        │ green units 10 x 0x3C  │ 0x0258 │
0x2380  ├────────────────────────┼────────┤
        │ traps 32 x 0x8         │ 0x0100 │
0x2480  ├────────────────────────┼────────┤
        │ supply 100 x u16       │ 0x00C8 │
0x2548  ├────────────────────────┼────────┤
        │ gChapterStats[32]      │ 0x0080 │
0x25C8  ├────────────────────────┼────────┤
        │ chapter flags          │ 0x0004 │
0x25CC  ├────────────────────────┼────────┤
        │ permanent flags        │ 0x0005 │
0x25D1  ├────────────────────────┼────────┤
        │ Action + RNG           │ 0x001A │
0x25EB  └────────────────────────┴────────┘
```

**FLASH：按 4K 块攒，槽 0x1000 长 0x4000 = 四个块，现在四块全用上**

```
block 0  [0x1000 .. 0x1FFF]  used 0x980, gap 0x680
0x1000  ┌────────────────────────┬────────┐
        │ PlaySt                 │ 0x0020 │
0x1020  ├────────────────────────┼────────┤
        │ gPidStats[50]          │ 0x03E8 │
0x1408  ├────────────────────────┼────────┤
        │ gSkillDynStats[50]     │ 0x0578 │
0x1980  └────────────────────────┴────────┘

block 1  [0x2000 .. 0x2FFF]  used 0xAF0, gap 0x510
0x2000  ┌────────────────────────┬────────┐
        │ ally units 50 x 0x38   │ 0x0AF0 │
0x2AF0  └────────────────────────┴────────┘

block 2  [0x3000 .. 0x3FFF]  used 0xFD8, gap 0x028
0x3000  ┌────────────────────────┬────────┐
        │ red units 50 x 0x3C    │ 0x0BB8 │
0x3BB8  ├────────────────────────┼────────┤
        │ green units 10 x 0x3C  │ 0x0258 │
0x3E10  ├────────────────────────┼────────┤
        │ traps 32 x 0x8         │ 0x0100 │
0x3F10  ├────────────────────────┼────────┤
        │ supply 100 x u16       │ 0x00C8 │
0x3FD8  └────────────────────────┴────────┘

block 3  [0x4000 .. 0x4FFF]  used 0x0A3
0x4000  ┌────────────────────────┬────────┐
        │ gChapterStats[32]      │ 0x0080 │
0x4080  ├────────────────────────┼────────┤
        │ chapter flags          │ 0x0004 │
0x4084  ├────────────────────────┼────────┤
        │ permanent flags        │ 0x0005 │
0x4089  ├────────────────────────┼────────┤
        │ Action + RNG           │ 0x001A │
0x40A3  └────────────────────────┴────────┘
```

块内用量 0x980 / 0xAF0 / 0xFD8 / 0x0A3（合计 9451），flash 下块间留下 0x680 / 0x510 /
0x28 的空洞；SRAM 没有块，也就没有空洞。

| # | Contents | Size | Packer |
|---|---|---|---|
| 0 | `PlaySt` | 0x0020 | `EMS_SavePlaySt` / `EMS_LoadPlaySt` |
| 1 | `gPidStats[50]` (0x14 each) | 0x03E8 | `EMS_SavePidStats` / `EMS_LoadPidStats` |
| 2 | `gSkillDynStats[50]` (0x1C each) | 0x0578 | `EMS_SaveDynSkillStats` / `EMS_LoadDynSkillStats` |
| 3 | ally units, 50 x `MsuPackedUnitAlly` (0x38) | 0x0AF0 | `Msu_SaveUnit_Ally` / `Msu_LoadUnit_Ally` |
| 4 | red units, 50 x `MsuPackedUnitAI` (0x3C) | 0x0BB8 | `Msu_SaveUnit_Enemy` / `Msu_LoadUnit_Enemy` |
| 5 | green units, 10 x `MsuPackedUnitAI` (0x3C) | 0x0258 | `Msu_SaveUnit_Npc` / `Msu_LoadUnit_Npc` |
| 6 | traps, 32 x `Trap` (0x8) | 0x0100 | `Msa_SaveTrap` / `Msa_LoadTrap` |
| 7 | supply items, 100 x u16 | 0x00C8 | `EMS_SaveSupplyItem` / `EMS_LoadSupplyItem` |
| 8 | `gChapterStats[32]` | 0x0080 | `EMS_SaveChapterStats` / `EMS_LoadChapterStats` |
| 9 | chapter flags | 0x0004 | `MSU_SaveChapterFlags` / `MSU_LoadChapterFlags` |
| 10 | permanent flags | 0x0005 | `EMS_SavePermanentFlags` / `EMS_LoadPermanentFlags` |
| 11 | `Action` (+ RNG state) | 0x001A | `MSU_SaveActionRand` / `MSU_LoadActionRnad` |
| - | end | 0x24EB | - |

## 5. 4K 分块规则（只对 FLASH，改数据前必读）

`ops_4k` 为真时，`ems_write_loop_4k()` / `ems_read_loop_4k()` 不是从槽起点顺序写，
而是先攒满一个 4K 块再 `WriteSave()` 出去。块边界是 `槽起点 + k * 4096`；flash 布局的
槽起点本身就是 4K 边界，所以块边界就是物理扇区边界。

对 SUS 槽（flash 0x1000，长 0x4000）来说：

| 块 | 地址范围 | 容量 | 用途 |
|---|---|---|---|
| 块 0 | 0x1000 – 0x1FFF | 4096 | PlaySt + PidStats |
| 块 1 | 0x2000 – 0x2FFF | 4096 | 我方单位 |
| 块 2 | 0x3000 – 0x3FFF | 4096 | 敌军 + 友军 + 陷阱 + 补给品 |
| 块 3 | 0x4000 – 0x4FFF | 4096 | 章节统计 + flags + Action |

四块都用上了，SUS 槽没有余量了。SAV 槽 0x5000 长 0x2000，5165 字节占两块（块 0 用
0x0ACD，我方单位整块落到块 1 的 0x0960）。

SRAM 不分块：`ems_*_loop()` 走 `#else` 分支，每个槽一段连续写，下面这些约束对它
不成立（但 chunk 的 `size` 仍然不能超过 `gBuf`，见 §5.4）。

### 5.1 三条硬约束

1. **一个 chunk 不能跨块，也不能被拆分。** chunk 的 `save()` 只认「起始地址 + 字节
   数」，没有「接着上一块继续写」的语义，所以 `(offset + chunk->size) > 4096` 时
   整个 chunk 会被挪到下一块。
2. **最后一块的终点就是槽尾。** flash 布局下三级块都是完整 4096，暂时不存在「被槽尾
   截断」的情况；但如果把 SUS 槽改小或把 chunk 撑大，最后一块会提前结束，越界写就落到
   下一个槽的扇区，把那里的 checksum 冲掉（见 §5.3 的历史教训）。
3. **`PlaySt` 必须是第一个 chunk。** `ReadGameSavePlaySt()` / `ReadSuspendSavePlaySt()`
   直接从槽起点读 `struct PlaySt`，不查 chunk 表。

### 5.2 当前布局（已排好，勿随手调）

```
块 0  PlaySt 0x20 + PidStats 0x3E8 + SkillDynStats 0x578            = 0x980
块 1  我方单位 0xAF0                                                = 0xAF0
块 2  敌军 0xBB8 + 友军 0x258 + 陷阱 0x100 + 补给品 0xC8            = 0xFD8
块 3  章节统计 0x80 + 章节 flag 0x4 + 永久 flag 0x5 + Action 0x1A    = 0xA3
```

`gMsuChunk` 的注释里写了这段算术；顺序就是按这个排的（PidStats + SkillDynStats 之后，
我方单位不能再和它们挤在块 0，往后挪到块 1）。

### 5.3 越界是怎么发生的（真实教训）

> 下面这段是当时「SRAM 也按 4K 分块、SUS 槽 0x2B00」的布局，地址和现在不同，教训一样。

`MsuPackedUnitAlly` 从 0x34 扩到 0x38 后，SUS 总长 8101 → 8309 越过了 8192。按老顺序
（`... traps, 友军, 敌军`）敌军 3000 字节被挤到块 2，而块 2 只有 2816：

```
块 2: 0x2100 + 3000 -> ends 0x2CB8, 槽尾 0x2C00  => 越界 0xB8 字节
```

结果是每写一次中断存档就把 SAV0 的前 184 字节（`PlaySt` + 76 个补给品）冲掉。
**只看「chunk 总和 < 槽大小」是不够的，必须按 4K 块做装箱。**

### 5.4 断言兜底

`save_game.c` 的循环里带 `Assert()`（失败会 `hang()`，不是静默写坏）：

```c
Assert(chunk->size <= SIZE_4K);                              /* 单 chunk 不跨块 */
Assert((u32)(offset + chunk->size) <= sizeof(gBuf));         /* 不撑爆 gBuf */
Assert(sector * SIZE_4K + offset + chunk->size <= slot_size); /* 不越过槽尾 */
```

另外有一条编译期检查 `_Static_assert(SIZE_4K <= sizeof(gBuf))`，`gBuf` 被改小会直接
编译失败。`gBuf` 是 `0x2000` 的共享缓冲：4K 模式下一个块只用前 4096 字节；整块模式
（`CONFIG_SAVE_USE_FLASH = 0`）每次只放单个 chunk，所以单个 chunk 必须
≤ 0x2000。

## 6. 读写流程

```
WriteGameSave(save_id)
  ├─ InvalidateSuspendSave(SAVE_SUSPEND)     使旧中断存档失效
  ├─ gPlaySt.time_saved = GetGameTime()
  ├─ ems_write_loop(gMsaChunk, save_id, gpEmsBlockInfo[EMS_BLOCK_SAV0].size)
  ├─ WriteSaveBlockInfo(kind = GAME)         写元数据（含 checksum32）
  └─ WriteLastGameSaveId(save_id)            更新 GlobalSaveInfo

ReadGameSave(save_id)
  ├─ InvalidateSuspendSave() / InitUnits()
  ├─ ems_read_loop(gMsaChunk, save_id, gpEmsBlockInfo[EMS_BLOCK_SAV0].size)
  └─ 恢复时间戳、save_id、last_game_save_id

WriteSuspendSave(SAVE_SUSPEND)   ← src/Common/menu/suspend_ui.c
  ├─ 教学关不写；IsSaveWorking() 为假不写
  ├─ ems_write_loop(gMsuChunk, save_id, gpEmsBlockInfo[EMS_BLOCK_SUS].size)
  └─ WriteSaveBlockInfo(kind = SUSPEND)

ReadSuspendSave(SAVE_SUSPEND)    ← 存档菜单「继续」
  ├─ InitUnits()
  └─ ems_read_loop(gMsuChunk, save_id, gpEmsBlockInfo[EMS_BLOCK_SUS].size)
```

`CopyGameSave()` 按 0x1000 字节一段搬运：SRAM 的 SAV 槽 0x1B00 是两段（最后一段
0x0B00），flash 的 0x1000 正好一段；搬完重写 block info。

## 7. 校验和

| 位置 | 函数 | 覆盖范围 |
|---|---|---|
| `GlobalSaveInfo.checksum` | `Checksum16()` | `name` 到 `last_game_save_id` 之前（0x1C 字节） |
| `SaveBlockInfo.checksum32` | `SramChecksum32()` → `Checksum32()` | `offset` 起 `size` 字节 |

`Checksum32`（`src/Common/armfunc/armfunc-asm.iwram.S`）：按 u16 累加 + 异或累加，
返回 `(add & 0xFFFF) + (xor << 16)`。

**注意 `SramChecksum32()` 内部把 size 截到 0x1000**：

```c
if (size > 0x1000)
    size = 0x1000;
```

也就是说：

- SAV：SRAM 槽 0x1B00、FLASH 槽 0x2000，都截到 0x1000。数据 5165 字节已经越过 4K，
  **只有前 4096 字节（`0xACD` 之后的 0x533 字节，约 28 个我方单位）在校验范围内**，
  剩下的单位没有保护。
- SUS：SRAM 槽 0x2B00、FLASH 槽 0x4000，都只校验前 4K（`PlaySt` + `PidStats` +
  `gSkillDynStats` 共 0x980 之后余下的 0x680 字节，约 29 个我方单位开头），
  **敌军 / 友军 / 陷阱 / 补给品 / 章节统计 / `Action` 没有校验**。

所以「SUS 越界写坏 SAV0」能被 SAV0 的 checksum 抓到；但「SUS 后半段被写坏」不会报错，
只会表现为读档后敌军/友军数据异常。

## 8. 改动 checklist

改存档相关的结构之前：

1. **改打包结构体** → 同时改 `_Static_assert` 的期望尺寸；检查 `MsaPackedUnit` /
   `MsuPackedUnitAlly` / `MsuPackedUnitAI` 是否还有补位字节可用，尽量别让记录变长。
2. **算容量** → SRAM 只要总量 ≤ 槽大小；FLASH 还要按 §5 的 4K 块做装箱（SUS 四块各
   4096、SAV 两块），chunk 不可拆分，`PlaySt` 必须排第一。
3. **改 chunk 表顺序** → 同步 `gMsuChunk` 上方的布局注释和 `docs/develop-notes/gaiden-magic-mp.md`
   里记录的尺寸表。
4. **考虑旧存档** → 目前没有版本号，任何布局变化（记录尺寸、顺序、字段增删）都会让
   旧存档读错。SAV 会显示损坏（checksum 失败）；SUS 因为没有校验可能悄悄读错，
   所以改完记得在游戏里清一次中断存档。要长期开发的话，值得给 `SaveBlockInfo` 或
   `GlobalSaveInfo` 加个版本号字段（TODO）。
5. **除法** → chunk 打包里的「条数」用 `k_udiv()`，不要写 `/`（见仓库根 `AGENTS.md`
   的宪法条目）。
6. **验证** →
   - `make all` 必须过（`_Static_assert` 和编译期检查都在这里生效）；
   - 跑一遍 testmenu 的存档用例：`./tools/emu/testmenu-tests.sh --case 4`（写 + 读）、
     `--case 5`（跨进程）、`--case 15`（人为破坏数据，验证 checksum 能抓到）；
   - 运行时断言若被触发会 `hang()`，说明布局算错了。

## 9. 已知限制 / TODO

- **没有独立的版本号字段**：布局一变旧档全废，目前靠改 `sSaveMarker`
  （`"AGB-FE7"` / `"AGB-FE8"`）让旧档在启动时被判成无存档；SUS 没有校验，坏了也不报错。
- **flash 后端能构建但没验证过**：`SaveHwOps_Flash` 走 `flash_init(FLASH_SIZE_AUTO)` /
  `flash_reset()` / `flash_read()` / `flash_write()`，两个后端都常编，切
  `CONFIG_SAVE_USE_FLASH = 1` 能直接 `make all`。但 flash 擦写没在实机/模拟器上跑过，
  「写一个槽会擦掉同物理扇区的别的槽」只靠布局 4K 对齐来避免（见 §2.1），仍需要真机
  验证。
- **`SramChecksum32` 只校验前 4K**（见 §7）：SAV 现已占两块，只有块 0 被校验；SUS 四块
  只校验块 0，块 1 / 块 2 / 块 3 没有完整性保护。
- **两套布局要一起维护**：改 chunk 尺寸时 SRAM（紧凑）和 FLASH（4K 对齐）都要重算。
- **`SAVE_SUSPEND_ALT` / `SAVE_MULTIARENA` / `SAVE_XMAP` 没有实现**，只留了 id 和分支。
- `include/save_game.h` 里还有一批旧 API 声明（`WriteGameSavePackedUnit()`、
  `EncodeSuspendSavePackedUnit()`、`WriteTraps()` 等）已经没有任何实现，属于死声明。

## 10. 快速定位

| 想知道什么 | 看哪里 |
|---|---|
| 槽在哪、多大 | `include/savelayout.h` 的 `EMS_BLOCK_*` + `BlockInfo.c` 的 `gEmsBlockInfoSram/Flash` |
| 这次写的数据包含哪些字段 | `modular-save/EmsFuncs.c` 的 chunk 表 + 对应的 `pack_*` |
| 存档何时触发 | `source/save_game.c` 的 `Write*Save()`，调用方在 `src/Common/menu/` |
| 为什么存档显示损坏 | `ReadSaveBlockInfo()` → magic / checksum 三连 |
| 为什么写坏了相邻槽 | §5 的 4K 装箱（大概率是块 2 越界） |

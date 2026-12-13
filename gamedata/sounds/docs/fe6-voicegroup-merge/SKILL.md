---
name: fe6-voicegroup-merge
description: FE6 反编译仓库音色表（data/sounds）的槽位模型、"全乐器集"合并结论、复现脚本与踩坑记录。
whenToUse: 继续合并或整理 FE6 音色、生成 voicegroup_all、给 wav_* 采样命名、判断某个槽位冲突，或在改动 data/sounds 下 songs.s / voicegroups.s 之前。
---

# FE6 voicegroup 分析与"全乐器集"合并

写于 2026-12-14，来自对 `song 0x01–0x49` 全部 70 首曲子的逐槽解析（仓库 `~/fe6`）。
先说结论：**按原槽位直接叠加，拼不成一个 voicegroup**（49 个占用槽里 31 个冲突）；
**重新编号后可以做出 58 槽的全乐器集**。

## 0. 环境

| 项 | 值 |
|---|---|
| 仓库 | `~/fe6`（`mokha@192.168.0.115`，分支 `main`） |
| 硬约束 | `fe6.gba` 的 sha1 必须保持 `a57095da867de4d585c33d4394712986245fe6ca`，曲谱/音色数据是 ROM 的镜像，**不能为了好维护去改** |
| 音色数据 | `data/sounds/{songs.s, voicegroups.s, song_table.s, direct_sounds.s, programmable_waves.s, keysplit_tables.s}` |
| 引擎源码 | `src/m4a.c`、`src/sound.c` |
| 宏定义 | `include/asm_music_voice.inc`（`voice_*` 宏）、`include/MPlayDef.s` |
| Windows 本地副本 | `E:\agents\common\.ssh-tools\fe6-sounds`（可直接用本地 Python 跑，不必来回 scp） |
| 免交互登录封装 | `E:\agents\common\.ssh-tools\rsh.ps1 -Command "..."`（已在 `~/fe6` 下执行） |

SSH 凭据向用户索取，**不要**把密码写进仓库或本文件。构建需要 `DEVKITPRO`/`DEVKITARM` 环境变量。

## 1. 数据模型（必须先懂）

- voicegroup 就是一段 ToneData 数组，**每条 12 字节**；播放时 `VOICE n` 直接取第 n 条
  → **最多 128 槽（0x00–0x7F）**，槽号就是乐器编号。
- 空槽固定写 `voice_square_1 0, 2, 0, 0, 15, 0`。全仓库的非空条目只有
  `directsound` / `directsound_no_resample` / `keysplit_all` 三类，用这个字符串判空是安全的。
- 首字节定类型：`0/8/16` directsound（带 `wav_*`），`0x40/0x80` keysplit，`1/9/2/10` square，
  `3/11` programmable wave，`4/12` noise。
- **表长不一定是 128**：有 10 个组比 128 短（如 `voicegroup_08383654` 只有 49 条）。
  短的组后面紧接着下一张表，m4a 不查越界，读到就是下一组的内容。
- `song_table.s` 的 `gSongTable` 第 0 项是 `dummy_song`，所以表索引 N 对应 `song_NNN`
  （0x01 = `song_001`）。
- `songs.s` 的组织是 **先 track 数据、后 header**：`song_001_track0..6` 出现在 `song_001:`
  之前；只有 header 里才有 `.word voicegroup_XXX @ tone`。

## 2. 结论与数字（0x01–0x49）

| 指标 | 值 |
|---|---|
| 曲目 | 70（0x1D / 0x2F / 0x30 是 dummy） |
| voicegroup | 69 个（0x40/0x41 共用 `08394E20`）+ 4 套鼓组 |
| 非空条目累计 | 453 |
| 去重后 | 143 条 = 139 条旋律 + 4 个 `keysplit_all` |
| 旋律采样 | 54 个 `wav_*` |
| 鼓组 | 4 套：`083931AC`(12 采样)、`083933EC`(8)、`08393548`(12)、`08393650`(19)，并集 39 |
| 采样并集 | 85 |
| 槽位 | 49/128 占用，**31 冲突**，18 干净，79 空 |

冲突最重的槽位（`槽: 条目/采样/曲目`）：

```
0x01 22/17/46    0x02 15/12/21    0x30 10/3/56    0x31 8/3/22
0x3C  9/4 /31    0x3A  7/2/33    0x34  7/3/15    0x49 8/2/10
```

规律：

- **公共声部槽**（0x30/0x31/0x2D/0x3A/0x3C/0x49）：多首共用，冲突多数是同一采样的
  不同 ADSR（如 `wav_0839A844` 的 release = 0x59/0x00/0x7F）；
- **主奏槽**（0x01/0x02）：几乎每首自带不同采样（0x01 上并排 17 个采样），无法共享；
- **鼓组槽**（0x7E/0x7F）：50 首落在 0x7F（4 套鼓组），3 首在 0x7E。

因为 `VOICE n` 是硬索引，统一槽位就得改曲谱 → 破坏 sha1。所以：

- 按槽位合并：**不可行**；
- 按"每槽取多数票"强行合并：453 条里只有 193 条（42.6%）能对上。

## 3. 可行的"全乐器集"

- **方案 A（推荐）**：54 个旋律采样各 1 槽 + 4 套鼓组各 1 槽 = **58 槽**，余量 70 槽。
- **方案 B**：保留全部 143 条包络变体 → 超出 128 槽 15 条，必须先定取舍规则
  （优先丢只出现 1 次的变体）。

生成规则：所有条目必须落在 0x00–0x7F；鼓组写
`voice_keysplit_all voicegroup_XXXXXXXX`；其余槽写空行
`voice_square_1 0, 2, 0, 0, 15, 0` 占位。

## 4. 复现

本 skill 自带 `scripts/analyze.py`（只依赖 Python 3 标准库，不写任何文件）：

```bash
python3 scripts/analyze.py ~/fe6          # 0x01-0x49
python3 scripts/analyze.py ~/fe6 0x4A     # 扩到 0x4A
```

输出：曲目 → voicegroup → 槽位、VOICE 越界检查、逐槽冲突表、采样清单、汇总。
Windows 侧可直接跑本地副本：`python <skill>\scripts\analyze.py E:\agents\common\.ssh-tools\fe6-sounds`。

完整的逐槽/逐变体表格见 `references/analysis.md`。

## 5. 坑

| 坑 | 表现 | 处理 |
|---|---|---|
| `^song_\w+:` 会匹配到 track 标签 | `song_001_track0:` 被当成 header，VOICE 归错曲子 | 用 `^song_\w+:\s*$` |
| 假定所有 voicegroup 都是 128 条 | 解析出的条目数与相邻 label 距离对不上 | 用 label 地址差 ÷12 校验表长 |
| 把"表长 49"当成 dump 缺失 | 以为数据被截断 | 它是真的变长表，后面接下一组 |
| 直接按槽位叠加 | 后写的静默覆盖先写的，音乐变成别人的音色 | 先跑冲突表，别覆盖 |
| 为了统一槽位改 songs.s | sha1 变化，decomp 失效 | 曲谱是 ROM 镜像，只读 |

## 6. 已知异常（别当成自己的 bug）

- `song_03B` 的 `voicegroup_08392FFC` 只有 36 条，但曲子用了 `VOICE 45/48/60/71`，
  越界读进紧随其后的鼓组 `083931AC` 的第 9/12/24/35 条。ROM 原样如此。
- 0x4A 用 `08397538`；0x5A/0x5B/0x5C 共用 `083977FC`；另有 5 个组
  （`08397BF8`、`08398018`、`08398570`、`0839887C`、`08398E40`）没有被 0x01–0x49 引用。

## 7. 下一步（尚未做）

1. 生成 `data/sounds/voicegroups_all.s`（方案 A），供试听/复用；
2. 给 54 个旋律采样 + 39 个鼓采样起名，替换 `wav_XXXXXXXX`；
3. 需要试听时写一首"每槽弹一遍"的测试曲，用模拟器跑。

改完先 `make` 确认 sha1 仍是 `a57095da...`；提交必须经用户明确同意。

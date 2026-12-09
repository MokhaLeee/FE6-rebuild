# 裁剪 banim 侧三角攻击

> 状态：2026-12-02 已落地，`make all` 通过，未提交。
>
> 结论先说：三角攻击（triangle attack）在**战斗计算**和**地图快速战斗（manim）**
> 两层都要保留，只有**全屏战斗动画（banim）**里的那段专属演出被删除。
> 收益是 **OBJ 调色板 8 / 10 两个槽彻底空出**、ROM 约 **−33.6 KB**、EWRAM **−16 B**；
> **VRAM 一点也省不下来** —— 三角攻击的图全部租用魔法特效的 scratch 区，
> 那块地是魔法和必杀 cutin 撑起来的，三角攻击只是又一个租客。
>
> 相关文档：`docs/banim-palettes.md`（调色板布局，OBJ 8 / 10 已同步改为「空闲」）、
> `docs/develop-notes/banim-hpcost.md`（同样走 C07 / SpellFx 那一套）。

---

## 0. 结论摘要

1. **判定和表现是分开的**。`BattleGenerateHitTriangleAttack()` 只负责给这一击打上
   `BATTLE_HIT_ATTR_TRIANGLE_ATTACK` 并把命中/必杀抬到 100；消费方各取所需。
   manim 读它摆 4 个 actor，banim 读它播专属演出，`eventinfo.c` 读它触发三角
   战斗对话。**砍 banim 的那个消费方，其余两个不受影响。**

2. **能省的调色板只有 2 个**：OBJ 8（`OBPAL_EFX_SPARE_L`）和 OBJ 10
   （`OBPAL_EFX_SPARE_R`）。飞马系那条路径用的是 BG 1 + OBJ 2，
   那两个是魔法背景/魔法前景的公共槽，删了三角攻击也不会空。

3. **VRAM 收益为零**。飞马系走 `SpellFx_RegisterBgGfx(..., 0x2000)` 写
   BG `0x2000..0x3FFF`、`SpellFx_RegisterObjGfx(..., 0x1000)` 写 OBJ
   `0x800..0x17FF`；重甲系自己写 OBJ `0x800..0x17FF`。这两块都是魔法
   /职业变更/必杀 cutin 共用的 scratch，尺寸由别的调用方决定。

4. **顺带修掉一个隐患**：`gpBanimTriAtkPalettes[]` 在绝大多数场合是 `NULL`
   （`GetBanimTriangleAttackPalette()` 只对球车 `BANIM_67` 返回非 NULL），
   但 `UpdateBanimFrame()` 每轮都无条件 `CpuFastCopy(gpBanimTriAtkPalettes[pos], ...)`。
   这次一并删掉。

---

## 1. 三角攻击在代码里的完整链路

### 1.1 战斗计算层（保留）

`src/Core/BattleSys/BattleHit.c`：

```
BattleGenerateHit()
 └ BattleGenerateHitTriangleAttack()
    ├ 前置检查：职业带 UNIT_ATTR_TRIANGLE_ATTACK_*、range == 1、
    │           是本轮首击（HIT_INFO_BEGIN）、非狂乱、非斗技场
    ├ BattleCheckTriangleAttack()
    │   扫防守者四邻，找同阵营、非睡眠、同三角属性的同伴，
    │   凑够 2 个就写 gBattleSt.extra_unit_a / extra_unit_b
    └ gBattleHitIt->attributes |= BATTLE_HIT_ATTR_TRIANGLE_ATTACK;
       gBattleSt.crit = 100;  gBattleSt.hit = 100;
```

`src/Core/BattleSys/Source/battle.c` 的 `BattleIsTriangleAttack()` 只是读
`gBattleHits[0].attributes`，供对话系统使用。

### 1.2 banim 层（本次删除）

```
_SetupBanim()                            banim_setup.c
 ├ [删] gpBanimTriAtkPalettes[pos] = GetBanimTriangleAttackPalette(...)
 └ ParseBattleHitToBanimCmd()            banim_ekrcmd.c
    └ [删] 命中三角 attr → gpEkrTriangleUnits[0/1] = extra_unit_a/b

UpdateBanimFrame()                       hacks/AutoLeftOam.c，每轮刷新
 ├ [删] CpuFastCopy(gpBanimTriAtkPalettes[pos], PAL_OBJ(8/10), 0x20)
 └ [删] /* triangle*/ 块：按同伴职业查 banim pal / chara pal

EkrBattleSetUnitFlashing()               banim_ekrbattle.c
 └ [改] 原来接 EkrBattleExecTriangleAtk，现在直接接 EkrBattleTriggerNewRoundStart
        └ [删] EkrBattleExecTriangleAtk() → NewEkrTriangle()
               └ [删] EkrBattleWaitTriangleIdle() 轮询 gEkrTriangleInvalid

NewEkrTriangle() → EkrTriangle_Loop()    banim_ekrtriangle.c，整文件删除
 ├ 重甲系 → NewEkrTriArmorKnight()       OBJ_VRAM0+0x800 两个半区，PAL_OBJ(8) / PAL_OBJ(10)
 │           + NewEfxTriangleQUAKE()     震屏
 └ 飞马系 → NewEkrTriPegasusKnight()
             ├ ...OBJ()  SpellFx_RegisterObjPal → OBJ 2（公共）
             │           SpellFx_RegisterObjGfx → OBJ VRAM 0x800
             └ ...BG()   SpellFx_RegisterBgPal  → BG 1（公共）
                         SpellFx_RegisterBgGfx  → BG VRAM 0x2000
                         SpellFx_WriteBgMap     → gBg1Tm 30×20
```

### 1.3 manim 层（保留）

`src/Common/manim/manim.c`：`InitManimActors()` 在三角攻击时额外启动 actor 2 / 3
（两个同伴的 Mu），`InitManimActorFacings()` / `SortManimMuLayers()` /
`Manim_ShiftAttacker*` 也各有三角分支。这些读的都是同一个 hit 属性和
`gBattleSt.extra_unit_a/b`，与 banim 无关。

---

## 2. 资源占用的实测

### 2.1 调色板

| 槽 | 常量 | 三角攻击用法 | 是否专属 |
|---|---|---|---|
| OBJ 8 | `OBPAL_EFX_SPARE_L` | 左同伴调色板，`AutoLeftOam.c` + `banim_ekrtriangle.c:497` | **是** |
| OBJ 10 | `OBPAL_EFX_SPARE_R` | 右同伴调色板，同上 | **是** |
| BG 1 | `BGPAL_EFX_SPELL_BG` | 飞马系全屏背景（`SpellFx_RegisterBgPal`） | 否，魔法背景/升级框共用 |
| OBJ 2 | `OBPAL_EFX_SPELL_OBJ` | 飞马系前景 OBJ（`SpellFx_RegisterObjPal`） | 否，魔法前景共用 |

删掉后 OBJ 8 / 10 在 banim 侧**没有资产引用**（OAM 资产里没有 palette 8/10），
可以自由分配给新的 HP/MP 条或图标。唯一残留的写入是
`banim_dragonfx_fae.c` 的 `EkrFae_StartTransfer()`：神龙变身时把龙形调色板
写进本侧 SPARE 槽，写进去没人读，用这两个槽时把那两行删掉即可。
（`docs/banim-palettes.md` 已同步更新。）

### 2.2 VRAM

| 区域 | 大小 | 三角攻击的写入方式 | 谁是真正的地主 |
|---|---|---|---|
| BG `0x2000..0x3FFF` | 8 KB | `SpellFx_RegisterBgGfx(Img_Tri*BG, 0x2000)` | `SpellFx_RegisterBgGfx()` 的尺寸常量由 `Img_EfxElfireBG`（`32*8*CHR_SIZE`）、`Img_EfxClasschgFIN`、`EfxCritCutin` 等决定 |
| OBJ `0x800..0x17FF` | 4 KB | 飞马系 `SpellFx_RegisterObjGfx(..., 0x1000)`；重甲系 `RegisterDataMove(gBuf_Banim, OBJ_VRAM0 + 0x800, 0x1000)` | `VRAMOFF_BANIM_SPELL_OBJ`，魔法对象（`Img_TeonoOBJ` 等）共用 |

两块都是「法术特效临时区」，三角攻击播的时候整块覆盖，播完 `SpellFx_ClearBG1()`
清掉。**删掉三角攻击，这两块既不会缩小也不会空出**，因为魔法和必杀 cutin
仍然按原来的尺寸使用它们。

如果确实要从这里挤 VRAM，那唯一的办法是把全屏 BG 类特效整体缩小或换渲染
方式（例如改成小尺寸 OBJ），那是重构魔法特效，不是裁三角攻击。

### 2.3 ROM / RAM / 时间

| 项 | 量 | 依据 |
|---|---|---|
| 素材（压缩后） | 27,356 B | 14 个 `.4bpp.lz` 实测相加，含 3 张 BG、7 张 OBJ、6 个 `.tsa.lz` |
| 动画脚本 | 4,368 B | `banim_ekrtriangle_data.s` 汇编后 `.data` 段（289 条 `ANIM_SPRITE`、126 条 `ANIMSCR_`） |
| 代码 | ≈ 2,700 B | `banim_ekrtriangle.c` 的 `.text` + `.data` + `.rodata` |
| **ROM 合计** | **≈ 33.6 KB** | 上三项相加 |
| EWRAM | 16 B | `gpEkrTriangleUnits[2]`（8 B）+ `gpBanimTriAtkPalettes[2]`（8 B） |
| 每轮 CPU | 2 × 32 B `CpuFastCopy` | `UpdateBanimFrame()` 两个位置 |
| 演出帧数 | 重甲 `0x78` = 120 帧；飞马 `0x43` = 67 帧 | 各自的 `Proc` 计时器 |

---

## 3. 裁剪方案

原则：**只摘掉 banim 的表现，判定和 manim 一概不动。**

保留清单（明确不要动）：

- `BATTLE_HIT_ATTR_TRIANGLE_ATTACK`（`include/battle.h`）—— manim 和对话系统都读它；
- `BattleCheckTriangleAttack()` / `BattleGenerateHitTriangleAttack()`——
  100% 命中和 100% 必杀的效果来自这里；
- `gBattleSt.extra_unit_a` / `extra_unit_b`（`include/battle.h`）；
- `BattleIsTriangleAttack()` + `gTriangleAttackTalkList`（`eventinfo.c` 的三角战斗对话）；
- `gameinfo/misc/pinfo.c` 里 8 个职业的 `UNIT_ATTR_TRIANGLE_ATTACK_*`；
- `Pal_08113F98` / `Pal_08113FB8` / `Pal_08113FD8` 三个球车调色板标签——
  它们在 `gamedata/banim-data/misc/rodata_banim_08112380.s` 的连续 blob 中间，
  删标签不缩 ROM，删数据会打乱后续偏移。

行为变化：进入全屏战斗动画后，三角攻击不再有专属演出（同伴冲入、震屏、
飞马全屏背景），直接从普通攻击轮开始。地图上（关动画或 manim）完全不变。

---

## 4. 实际改动清单

### 4.1 `src/Common/banim/source/banim_ekrbattle.c`

- 删 `EWRAM_DATA struct Unit *gpEkrTriangleUnits[2] = {};`
- 删 `EWRAM_DATA const u16 *gpBanimTriAtkPalettes[2] = {};`
- 删 `EkrBattleExecTriangleAtk()`、`EkrBattleWaitTriangleIdle()`
- `EkrBattleSetUnitFlashing()` 末尾改为直连下一轮：

```c
	NewEfxHpBarColorChange(MAIN_ANIM_FRONT(POS_L));
	proc->proc_repeat_func = (ProcFunc)EkrBattleTriggerNewRoundStart;
}
```

### 4.2 `src/Common/banim/source/banim_ekrcmd.c`

- `ParseBattleHitToBanimCmd()`：删开头的 `gpEkrTriangleUnits` 清空；
- 删循环里 `hit->attributes & BATTLE_HIT_ATTR_TRIANGLE_ATTACK` 的赋值块；
- 删 `GetBanimTriangleAttackPalette()`（唯一调用方在 `banim_setup.c`）。

### 4.3 `src/Common/banim/hacks/AutoLeftOam.c`

- `UpdateBanimFrame()` 左右各删一行：

```c
		CpuFastCopy(gpBanimTriAtkPalettes[POS_L], PAL_OBJ(OBPAL_EFX_SPARE_L), 0x20);
		CpuFastCopy(gpBanimTriAtkPalettes[POS_R], PAL_OBJ(OBPAL_EFX_SPARE_R), 0x20);
```

- 删函数末尾整个 `/* triangle*/` 块（20 行）。

### 4.4 `src/Common/banim/source/banim_setup.c`

- `_SetupBanim()` 里删两行：

```c
	if (valid_l) gpBanimTriAtkPalettes[POS_L] = GetBanimTriangleAttackPalette(gBanimIdx[POS_L], bu1->weapon_before);
	if (valid_r) gpBanimTriAtkPalettes[POS_R] = GetBanimTriangleAttackPalette(gBanimIdx[POS_R], bu2->weapon_before);
```

### 4.5 删除的文件

| 路径 | 内容 |
|---|---|
| `src/Common/banim/source/banim_ekrtriangle.c` | 732 行，全部三角 proc 与循环 |
| `src/Common/banim/source/banim_ekrtriangle_data.s` | 289 条 `ANIM_SPRITE`、126 条 `ANIMSCR_` |
| `src/Common/banim/source/banim_ekrtriangle_img.s` | 20 个 `.incbin` 引用 |
| `gamedata/banim-data/triangle/` | 26 个文件（14 PNG + 6 TSA + 6 `_ref.png`） |

`Makefile` 用 `find-src` 收源码、用 `find` 收 PNG/TSA，删文件自动移出构建，
不需要改 Makefile。

### 4.6 `include/banim.h` + `include/banim_ekrbattle.h`

删掉的声明：

- `gpEkrTriangleUnits`、`gpBanimTriAtkPalettes`、`GetBanimTriangleAttackPalette`；
- `enum ekrtriangle_types`（`EKR_TRI_JTYPE_*` / `EKR_TRI_WTYPE_*`）；
- `struct ProcEkrTriClass`、`gEkrTriangleInvalid`；
- 19 个三角函数声明（`CheckEkrTriangleInvalid` 到 `EfxTriangleQUAKE_Loop`）；
- 9 个 `ProcScr_EkrTri*` / `ProcScr_EfxTriangleQUAKE` / `TsaArray_EkrTriPegagusBG`；
- 10 个 `AnimScr_Tri*`；
- 14 个 `Img_Tri*`；
- 2 个 `FrameArray_EkrTriPegagusBG*` + 6 个 `Tsa_EkrTriPegagusBG*`；
- `banim_ekrbattle.h` 的 `EkrBattleExecTriangleAtk` / `EkrBattleWaitTriangleIdle`。

### 4.7 `docs/banim-palettes.md`

- §0 摘要第 3、5 条改写：OBJ 8 / 10 标为空闲；
- §3 OBJ 表第 8、10 行改为「**空闲**（原三角攻击同伴调色板）」；
- §6 结论改为「优先用 OBJ 8 / 10，次选 BG 图层，不要抢 15」。

---

## 5. 验证

```
make all                                         # 通过，"ROM fixed!"
arm-none-eabi-nm fe6re.elf | grep -E "Triangle|TriAtk|TriPeg|TriKnight|TriGenerial"
```

符号检查结果（全部为保留项）：

```
08009198 T BattleApplyWeaponTriangleEffect     # 武器相克，无关
08009800 T BattleIsTriangleAttack              # 对话系统使用，保留
0812b0c8 R gTriangleAttackTalkList             # 三角战斗对话，保留
081201b4 r sWeaponTriangleRules                # 武器相克表，无关
```

`__rodata_end = 0x088FA200`，`fe6re.gba` 与 `__rodata_end` 尾部对齐无空洞，
说明删掉的段确实让镜像前移，不是被对齐吃掉。

未跑任何运行期测试（按 `AGENTS.md` §4：提交 patch 只做到 `make all` 通过）。

---

## 6. 后续

1. **OBJ 8 / 10 现在是首选的新素材槽**。给战斗加 HP/MP 条、新图标、
   新特效时优先用它们；`EfxAnimNumber` 飘字和 C07 技能框文字仍然抢 OBJ 15，
   不要去挤。
2. **回滚方式**：`git revert` 本文对应的提交即可，改动是自包含的——
   四个 `.c` 的删除段、两个头文件、三个源文件、一个素材目录，
   没有跨模块的状态迁移。
3. **如果只想恢复演出而不恢复调色板占用**：可以把 `NewEkrTriangle()` 的调用
   接回去，但把 `AutoLeftOam.c` 里那两行 `CpuFastCopy` 和 `/* triangle*/` 块
   留空，代价是同伴调色板会串成当前单位颜色。不建议。

---

## 7. 文件索引

| 内容 | 位置 |
|---|---|
| 三角判定 | `src/Core/BattleSys/BattleHit.c` 的 `BattleCheckTriangleAttack()` / `BattleGenerateHitTriangleAttack()` |
| hit 属性位 | `include/battle.h` 的 `BATTLE_HIT_ATTR_TRIANGLE_ATTACK` |
| 职业三角属性 | `include/unit.h` 的 `UNIT_ATTR_TRIANGLE_ATTACK_*`，配置在 `gameinfo/misc/pinfo.c` |
| banim 轮数据 | `src/Common/banim/source/banim_ekrcmd.c` 的 `ParseBattleHitToBanimCmd()` |
| banim 每轮刷新 | `src/Common/banim/hacks/AutoLeftOam.c` 的 `UpdateBanimFrame()` |
| banim 战斗流程 | `src/Common/banim/source/banim_ekrbattle.c` 的 `EkrBattleSetUnitFlashing()` |
| 法术特效 scratch | `src/Common/banim/source/banim_ekrutils.c` 的 `SpellFx_Register*` |
| 三角战斗对话 | `src/Common/event/eventinfo.c` + `eventinfo_data.c` 的 `gTriangleAttackTalkList` |
| manim 三角表现 | `src/Common/manim/manim.c` 的 `InitManimActors()` / `InitManimActorFacings()` |
| 调色板布局 | `docs/banim-palettes.md` |

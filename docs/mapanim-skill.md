# Mapanim skill anim：战斗回合的技能图标

> 状态：已实施，`make all` 通过（未做模拟器验证）。
> 范围：`src/Core/SkillSys/SkillMapAnim.c`（图标 / 光带 / 阻塞）
> 与 `src/Common/manim/manim.c`（`ProcScr_BattleManim` 的回合挂点）。
> 参考：`~/fe8u-cskillsys-kernel`
> - `Kernel/Wizardry/Common/MapAnimBattleHook/Source/PreHit.c`（回合前置 hook）
> - `Kernel/Wizardry/Core/SkillSys/SkillMapAnim/MapAnimSkill.c`（图标与光带）
>
> 相关文档：`src/Common/manim/README.md`、`src/Core/SkillSys/README.md`、
> `docs/banim-gauge.md`（banim 侧的同类模型）。

---

## 0. 结论摘要

1. 每回合在「命中已准备、回合脚本尚未开播」之间插入一步
   `StartManimRoundSkillAnim()`（`PROC_CALL`）：有技能登记就弹信息窗两侧的
   技能图标、在对应单位身上闪一道光带，并阻塞 20 帧。
2. 回合号取 `gManimSt.hit_it - 1`：`Manim_NextHit()` 在准备命中时**已经**
   前进过迭代器，直接用 `hit_it` 会拿到下一回合。
3. 特效 id 仍由 `gBattleHits[round].sid_actor / sid_target` 承载
   （`EfxSkkill.c`）。仓库里目前还没有技能调用
   `RegisterActorEfxSkill()`，所以默认看不到效果；把
   `CONFIG_DEBUG_EFXSKILL` 置 1 可强制每回合显示，用来调图形。
4. fe8u 的技能音效 `0x3D1` 在 FE6 越界（FE6 声音表止于 `0x26C`），
   统一换成表内存在的 `SONG_269`。

---

## 1. 为什么需要这个挂点

`SkillMapAnim.c` 里的 `MapAnimRoundAnim_DisplaySkillIcon()` 是早期从 kernel
整体搬过来的，但**没有任何调用方**：banim 侧有 `C07` 在脚本里触发，
manim 侧没有对应位置，所以战斗地图动画从来只播回合演出，不显示技能。

kernel 的做法是整段替换 `MapAnim_PrepareNextBattleRound`，在
`MapAnimDisplayRoundAnim` 之前跑一组 hook
（`gPreMapAnimBattleRoundHooks`，见 `MapAnimBattleHook.event`）。
FE6 的回合流程更短：

```c
PROC_LABEL(0),
    PROC_REPEAT(Manim_NextHit),      /* 准备命中；命中列表到尾则转 EndManim */
    PROC_CALL(Manim_HitAnim),        /* 播本回合脚本 */
    ...
```

`Manim_NextHit()` 就是 kernel 的 `MapAnim_PrepareNextBattleRound()`，
所以不需要替换脚本，插一步就够：

```c
PROC_LABEL(0),
    PROC_REPEAT(Manim_NextHit),
    PROC_CALL(StartManimRoundSkillAnim),   /* 本文 */
    PROC_CALL(Manim_HitAnim),
```

`StartManimRoundSkillAnim()` 只是 `bool` 版 API 的 `PROC_CALL` 外壳，
副作用与返回值无关。

---

## 2. 回合号：`hit_it - 1`

```c
round = GetBattleHitRound(gManimSt.hit_it) - 1;
```

`Manim_NextHit()` 先查 `BATTLE_HIT_INFO_END`，再 `PrepareManimHit()`——
后者读完本回合的 `info / attributes / damage` 之后把 `hit_it++`。
因此挂点处 `hit_it` 指向**下一条**命中，正在播的是它前一条。

banim 侧同样是这个约定：`NewEkrSkill()` 用 `anim->nextRoundId - 1`
（`src/Common/banim/C07/c07.c`）。`round < 0` 直接返回，不弹图标、不阻塞。

---

## 3. 表现与时序

```
Manim_NextHit           准备本回合命中（hit_it++）
StartManimRoundSkillAnim
  ├─ 找 ProcScr_ManimInfoWindow（单角色 / 非战斗 manim 没有这个 proc → 直接返回）
  ├─ 取 sid_actor / sid_def，都没有 → 直接返回（不阻塞）
  ├─ SpawnProc(ProcScr_MapAnimSkillfx, info)       左 / 右各一个图标
  ├─ Decompress(Img_MapAnimSKILL)                  光带图，落在 OBCHR_MANIM_HITFX
  ├─ StartSpriteAnimProc(Ap_ManimMissTag, ...)     借 MISS 标签的 OAM 帧播光带
  ├─ PlaySeSpacial(MAPANIM_SKILL_SONG, ...)
  └─ SpawnProcLocking(ProcScr_SkillMapAnimDeamon, parent)   阻塞 20 帧
Manim_HitAnim           回合脚本（此时图标还挂在信息窗 proc 下继续显示 0x44 帧）
```

- 图标是 `PROC_REPEAT` 每帧 `PutSprite()` 画的，proc 结束就消失；
  它们挂在信息窗 proc 下，`EndManimInfoWindow()` 会一起收掉。
- 图标字形用 `PutIconObjImg()`（延迟到下一帧的 data move），
  chr 落在 `0x19C / 0x19E` + `0x1BC / 0x1BE`（2D object mapping），
  调色板是 OBJ 4（`0x10 + MAPANIMFX_PAL`）。三个位置都在 manim 段内
  （`OBCHR_MANIM_HITFX = 0x180`、`OBCHR_MANIM_EFFECT = 0x1C0` 之间），
  与 MISS / 无伤标签、特效段都不重叠。
- 光带与 MISS 标签共用 `OBCHR_MANIM_HITFX`：同回合先弹技能图标再打 MISS
  时，后者会把图覆盖成 MISS，与 kernel 行为一致（牺牲同一帧内的复用）。

---

## 4. 音效：`0x3D1` → `SONG_269`

fe8u 在 `MapAnimSkillfx` / `SkillMapAnimMini` 里都写死 `0x3D1`
（FE8 声音表 `song977_btl_skill1`）。FE6 的声音表**只到 `0x26C`**
（`gamedata/sounds/songtable.c` 共 621 项），`PlaySeSpacial()` 会先
`gpSongTable[song]` 再拿 `.ms` 去索引 `gMusicPlayerTable`，越界读 ROM
之后可能拿到任意 player，属于崩溃风险。

FE6 的表是 FE8 表的前缀（末 150 项逐项比对一致率 98.7%，名字沿用 FE8 的
`se_*` 命名），表尾 `0x269 ~ 0x26C` 正是战场地图光效那一组：

| FE6 | FE8 中的名字 |
|---|---|
| `0x269` | `se_bmp_map25_saint_light1` |
| `0x26A` | `se_bmp_map25_shake1_1` |
| `0x26B` | `se_bmp_map21_flash1_1` |
| `0x26C` | `se_bmp_small_flash1` |

取 `SONG_269`（圣光）作为技能发动音。要换音只需改
`SkillMapAnim.c` 顶部的 `MAPANIM_SKILL_SONG`。

---

## 5. 怎么让它出现

技能在**掷命中**时登记本回合的特效 id：

```c
RegisterActorEfxSkill(GetBattleHitRound(gBattleHitIt), SID_xxx);   /* 攻方 */
RegisterTargetEfxSkill(GetBattleHitRound(gBattleHitIt), SID_yyy);  /* 守方 */
```

登记点参考 `~/fe8u-cskillsys-kernel` 的
`Misc/SkillEffects/BattleDamage/AttackerSkills.c`（Luna / Flare / Aether 等），
本仓库对应的位置是 `src/Core/BattleSys/BattleDamage.c` 的
`battle_damage_calc_hook()`（目前为空）。

`GetEfxSkillPriority()` 现在一律返回 0，也就是**后登记的覆盖先登记的**。

想只看图形、不等技能实现：把 `include/configs/configs/config-debug.h` 的
`CONFIG_DEBUG_EFXSKILL` 置 1，`SkillMapAnim.c` 会强制填
`SID_PowBonus / SID_MagBonus`（与 `C07` 的 banim 调试开关同一套）。

---

## 6. 自检

```sh
make all
arm-none-eabi-nm fe6re.elf | grep -E 'StartManimRoundSkillAnim|MapAnimRoundAnim_DisplaySkillIcon'
arm-none-eabi-nm fe6re.elf | grep '__aeabi_.*div'     # 应无输出
```

图像层面的确认（图标位置、光带帧）需要在模拟器里跑一场带
`CONFIG_DEBUG_EFXSKILL=1` 的战斗，本次未做。

---

## 7. 未做 / 待定

1. **还没有任何技能登记 efx**，战斗里默认不弹图标（见 §5）。
2. **没有做 fe8u 的 `MapAnimRoundAnim_DisplayHpCost` 那一档**：
   HP cost 目前只在 banim 里掉血条（`docs/banim-gauge.md`），manim 不插
   cost 死亡演出。
3. **没有做 kernel `PreHit.c` 的相机回中**（`EnsureCameraOntoPosition`）：
   FE6 的回合脚本自己管镜头，且技能图标挂在信息窗上，不依赖相机；
   真正的代价是远距离攻击时光带可能落在画面外（与 vanilla MISS 标签同样）。
4. **图标字形尺寸未在模拟器里核对**：`Img_MapAnimSKILL` 是 3 帧 32×8，
   借用 `Ap_ManimMissTag` 的 OAM 帧（FE6 的 manim MISS 标签动画），
   对应 fe8u 借用 `Obj_MapAnimMISS` 的做法；若帧尺寸不一致，光带会缺角。

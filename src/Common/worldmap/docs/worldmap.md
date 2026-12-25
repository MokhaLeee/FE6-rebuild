# 世界地图流程（worldmap.c / worldmapfx.c）

源码：`src/Common/worldmap/worldmap.c`（视图层）、`worldmapfx.c`（精灵层）、
`worldmap_eventscr.c`（脚本数据）
头文件：`include/worldmap.h`、`include/constants/worldmap.h`

> 约定：用函数 / 结构 / 宏的名字定位，不写「文件:行号」。

---

## 0. 一页纸

- 世界地图**不是地图**：是一张 256 色 bitmap（GBA mode 4）+ 一个背景仿射矩阵，
  「放大」用的是四张预生成的象限放大图拼出来的第二页。
- 「地图上有什么」全由事件脚本决定：`EvtWm*` 命令逐条调本模块的 API，
  贴精灵、开对话框、缩放、高亮。
- 进入点只有一个：事件里的 `EvtWmStart`（→ `StartWorldMap()` + 精灵层 + 入场缩放 + BGM）。
- 退出也由脚本负责：`EvtWmEnd` 淡黑 → 脚本末尾 `EvtFunc(EndWmSprite)` 把整层 proc
  一起砍掉（`PROC_MARK_WMSTUFF`）。
- 本模块**自己不结束**：`WorldMap_Loop` 是空函数，主 proc 停在 `PROC_REPEAT` 上待机。

---

## 1. 文件、资源与常量

| 文件 | 职责 |
|---|---|
| `include/worldmap.h` | 全部结构（`ProcWorldMap` / `ProcWmSprite` / `WmArrowSt` / `ProcWmZoom` / `ProcWmMapText` / `ProcWmHighLight` / `ProcWmDebug`）与 API |
| `include/constants/worldmap.h` | `WM_MAPTEXT_LOC_*`（地名位置 0..0x22）、`WM_HIGHLIGHT_NATION_*`（国家 0..6） |
| `worldmap.c` | bitmap/仿射视图、缩放 proc、箭头点链动画、`ProcScr_WorldMap` |
| `worldmapfx.c` | 精灵层（`ProcWmSprite` 槽位）、箭头/点缀/旗标/地名/高亮 proc、入场转场、对话框、调试入口 |
| `worldmap_eventscr.c` | 40 段 `EventScr_Wm_ChN`（每章开场演出） |

### 1.1 关键常量

| 名字 | 值/含义 |
|---|---|
| `WM_VIEW_FULL` / `_ZOOM_NW/NE/SW/SE` | 五套地图图（全景 + 四象限放大图） |
| `WM_GFX_IMG` / `WM_GFX_PAL` | 取图 / 取调色板 |
| `WM_ZOOM_FRAMES = 0x20` | 缩放细化帧数 |
| `WM_ZOOM_FLICKER_FRAMES = 8` | 双页闪烁过渡帧数 |
| `BG_WM_BITMAP_FRAME1` | `BG_VRAM + 0xA000`：第 1 页（拼图目标） |
| `WorldMapGfxTable[10]` | `{img, pal}` 成对的五套资源 |
| `gWmImgBuf[]` | EWRAM overlay 的整屏解压缓冲（`DISPLAY_WIDTH * DISPLAY_HEIGHT` 字节） |
| `Config_WmHighlight[7]` | 国家高亮：图 + 精灵 + 屏幕坐标 |
| `Config_WmMapText[0x23]` | 地名贴图：每个位置两张图（`img1` / `img2`，`img2 == Img_DefaultMapText` 表示没有第二张） |
| `gWmArrowSt[3]` | 箭头槽位（最多 3 条） |
| `gWmArrowConf[]` | 箭头折线配置（`id → 点表`） |
| `SpriteConf_WmMapTextDisp[]` | 地名贴图的 8x8 拼板方向（4 种） |

### 1.2 页面与调色板

- mode 4 有**两页** bitmap：第 0 页是全景（`BG_VRAM`），第 1 页是 `BG_VRAM + 0xA000`；
  `gDispIo.disp_ct.bitmap_frame` 决定显示哪页。
- 世界地图用 **BG2 的仿射寄存器**（`bg2pa..bg2pd` + `bg2x/bg2y`）做旋转/缩放。
- 精灵层用 OBJ，调色板在 `OBPAL_WM_SPRITES` 起；地名/高亮/国旗有各自的 OBPAL。

---

## 2. 进入点

### 2.1 正常路径：章节前的世界地图事件

```
GameController（章节前）
  PROC_START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)
      PROC_SLEEP(1)
      PROC_CALL(StartWmEvent)
          StartEvent(gpChapterAssets[chapterinfo->asset_event_info_wm])
      PROC_WHILE(IsEventRunning)
```

- `StartWmEvent()` 取该章的 `asset_event_info_wm` 指向的 `EventScr_Wm_ChN`；
  没有该资产（或为 0）则直接返回（不播世界地图）。
- 事件脚本的第一条几乎都是 `EvtWmStart`，它才真正 `StartWorldMap()`。
- 宿主事件 proc 用 `StartEvent()`（不加锁调用者），所以章节脚本不会被世界地图锁死；
  同步靠 `ProcScr_WorldMapIntroEvent` 的 `PROC_WHILE(IsEventRunning)`。

### 2.2 调试入口

`StartWmDebug()`（`worldmapfx.c`）起 `ProcScr_WmDebug`：UP/DOWN ±1、RIGHT/LEFT ±10、
R/L ±100 调章号（钳在 0–38），A 键 `SpawnProc(ProcScr_WorldMapIntroEvent)` 跑当前章的开场，
SELECT 退出；事件播放中（`IsEventRunning()`）不响应输入。

### 2.3 直接 `StartWorldMap()`

`StartWorldMap()` 只 `SpawnProc(ProcScr_WorldMap, PROC_TREE_3)`，**不带精灵层和转场**。
直接调用会看到「静止的全景」，没有 BGM/精灵；一般只在调试或特殊演出里用。

---

## 3. 显示原理

### 3.1 `WorldMap_Init()`

```
gDispIo.disp_ct.mode = 4;
SetDispEnable(0, 0, 1, 0, 1);        // BG2 + OBJ
bg0..bg3 priority = 0..3;
gDispIo.disp_ct.bitmap_frame = 0;    // 显示第 0 页

scroll_x = scroll_y = 0;
pivot_x = 0x3C00; pivot_y = 0x2800;
angle = 0; scale_x = scale_y = 0x100;
WmZoomCore(...);                     // 写 BG2 仿射寄存器

ApplyWmPalette(WM_VIEW_FULL, WM_GFX_PAL);
Decompress(GetWmGfx(WM_VIEW_FULL, WM_GFX_IMG), BG_VRAM);   // 全景 → 第 0 页
ResetWmArrowSt();
```

### 3.2 仿射矩阵 `WmZoomCore(scroll_x, scroll_y, pivot_x, pivot_y, angle, scale_x, scale_y)`

输入都是 Q8.8（除以 256 得到像素），`angle` 以 1/32 圈为步进查正弦表：

```
r5 = Div(angle, 0x20)             // BIOS 除法
r4 = Div(r5, 2)
r7 = sin(angle)（r5 偶数步进）/ 两步平均（奇数）
r5 = cos(angle)（同上）

scroll/pivot 右移 8 位 → 像素

bg2pa = ((k_udiv(0x10000, scale_x) * r5) / 0x100) >> 7;
bg2pb = ((k_udiv(0x10000, scale_x) * r7) / 0x100) >> 7;
bg2pc = -(((k_udiv(0x10000, scale_y) * r7) / 0x100) >> 7);
bg2pd = ((k_udiv(0x10000, scale_y) * r5) / 0x100) >> 7;
bg2x  = pa * (scroll_x - pivot_x) + pb * (scroll_y - pivot_y) + pivot_x * 0x100;
bg2y  = pc * (scroll_x - pivot_x) + pd * (scroll_y - pivot_y) + pivot_y * 0x100;
```

- 语义：以 `(pivot_x, pivot_y)` 为旋转/缩放中心；
- `scroll_x/scroll_y` 是「看哪里」（Q8.8 的相机位置）；
- `Div()` 是 GBA BIOS 软中断；其余除法是 `/0x100`（2 的幂）或 `k_udiv`，
  符合仓库「不引入 `__aeabi_*div`」的约定。
- 想改镜头行为（例如加平移/缩放速度）一般改调用方的 `scale_*/pivot_*`，不要动公式本身。

### 3.3 四象限拼图 `DrawWmZoomedView(x, y)`

放大后的画面不是把全景拉大，而是**拼四张预生成的放大图**到第 1 页：

```
x = (x >> 8) - 屏宽/2;  y = (y >> 8) - 屏高/2;
w1 = 屏宽 - x;  h1 = 屏高 - y;

NW 图 → 第 1 页左上 (0,0)-(w1,h1)
NE 图 → 右上 (w1,0)-(屏宽,h1)
SW 图 → 左下 (0,h1)-(w1,屏高)
SE 图 → 右下 (w1,h1)-(屏宽,屏高)
```

每张图先 `Decompress()` 到 `gWmImgBuf`，再逐行 `CpuCopy32`。拼完由 `WmZoomCore`
用 2x 仿射显示。这样「放大」不糊，但要预生成四张图（gfx 资源）。

### 3.4 精灵层坐标

- 脚本里写的是**全景坐标**（与 `Config_WmHighlight` / `Config_WmMapText` 同一坐标系）；
- `ModifyWmSpritePosition()`：放大状态（`scaling_down`）下把坐标右移 1 位；
- `func_fe6_0809347C(x, y)`：进入放大时记 `x_off = x - 0x78`、`y_off = y - 0x50`、
  `scaling_down = true`；`ResetWmSpriteState()` 回到全景时清零；
- 所以缩放前后精灵「贴在地图上的位置」不变。

---

## 4. proc 一览

| proc | 位置 | 生命周期 | 职责 |
|---|---|---|---|
| `ProcScr_WorldMap` | `worldmap.c` | 主 proc；停在自己的 `PROC_REPEAT`，由外部 `EndWmSprite` 砍掉 | `LockBmDisplay` → `WorldMap_Init` → 起 `WmRotIntro` → 空转 |
| `ProcScr_WmRotIntro` | `worldmapfx.c` | 40 帧 | 圆形窗口揭幕 + 亮度渐显 |
| `ProcScr_WmZoomIntro` | `worldmapfx.c` | 40 帧，`SpawnProcLocking`（`EvtWmStart` 用） | 入场：角度 0x8000→0、缩放 4x→1x |
| `ProcScr_WmZoomTo` | `worldmap.c` | 1 + 0x20 + 8 帧 | 放大到某点（拼图 → 缩放 → 双页闪烁） |
| `ProcScr_WmZoomBack` | `worldmap.c` | 8 + 0x20 帧 | 放大退回全景 |
| `ProcScr_WmSprite` | `worldmapfx.c` | `PROC_BLOCK`，常驻 | 精灵层「容器」：保存四类槽位指针 |
| `ProcScr_WmSpriteDisp` | `worldmapfx.c` | 常驻 | 精灵层调色板「呼吸」动画（56 项表循环） |
| `ProcScr_WmArrow` | `worldmap.c` | 直到箭头到达/被结束 | 箭头点链动画（最多 3 条） |
| `ProcScr_WmWait` | `worldmap.c` | n 帧 | 通用等待（`StartWmWait`，当前无调用点） |
| `ProcScr_WorldMapRmBorder` | `worldmapfx.c` | 直到淡出 | 国家高亮（7 国配置） |
| `ProcScr_WmMapTextDisp` | `worldmapfx.c` | 淡入 16 + 保持（`end_ctrl`）+ 淡出 16 | 地名贴图 |
| `ProcScr_WmEventShowFace` / `HideFace` / `MoveFace` | `event.c` | 事件用 | 世界地图头像（64x72，槽 0..3） |
| `ProcScr_TalkAdvance` | `worldmapfx.c` | 16 帧 | 精灵文字逐行上滚（`talk.c` 换行时用） |
| `ProcScr_WmDebug` | `worldmapfx.c` | 直到 SELECT | 调试章节选择器 |

### 4.1 收起：`EndWmSprite()`

```c
Proc_EndEachMarked(PROC_MARK_WMSTUFF);   // 主 proc + 箭头/缩放/等待/高亮/地名/转场 一起砍
EndEachSpriteAnimProc();
EndPutTalkSpriteText();
Proc_EndEach(ProcScr_WmSprite);
```

- 它**不会**被自动调用：每个 `EventScr_Wm_*` 的末尾都有 `EvtFunc(EndWmSprite)`；
  新写的脚本漏了它，世界地图 proc 和精灵会一直留在场上。
- `ProcScr_WorldMap` 的尾部（`StartMidFadeToBlack` → `UnlockBmDisplay` → `UnlockGame`）
  在当前实现里**走不到**：`WorldMap_Loop` 是空函数、从不 `Proc_Break`。别指望它清锁；
  跳过路径里的 `UnlockBmDisplay()`（`FadeFromBg_ClearScreen`）是另一条来源。
  移植时如果动这里，先确认 `gBmSt.lock_display` 的平衡。

---

## 5. 转场

### 5.1 揭幕 `ProcScr_WmRotIntro`

名字叫 Rot，实际是**从中心扩散的圆形窗口 + 亮度渐显**：

- `Init`：`InitScanlineEffect()`、`StartScanlineWindowEffect()`（开 Win0 + HBlank 回调，
  `src/Common/sys/scanline.c`）、混合目标全开、`SetBlendBrighten(0)`；
- `Loop`：每帧 `UpdateMapAnimScanline(0x78, 0x50, Interpolate(RCUBIC, 1, 200, t, 45))`
  重算 HBlank 窗口表（半径 1→200），`SetBlendBrighten(Interpolate(LINEAR, 0x10, 0, t, 40))`，
  40 帧后 `Break`；
- `End`：`SetBlendNone()`、关 HBlank、关窗口。

### 5.2 入场缩放 `ProcScr_WmZoomIntro`

```
val1 = Interpolate(RCUBIC, 0x8000, 0,    t, 35);   // 角度：半圈 → 正
val2 = Interpolate(RCUBIC, 0x0400, 0x100, t, 35);  // 缩放：4x → 1x
WmZoomCore(0, 0, 0x7800, 0x5000, val1, val2, val2);
```

`EvtCmd_WmStart` 用 `StartWmZoomIntro(proc)`（加锁）拉起，所以开场演出期间事件在等它。

### 5.3 放大 `WmZoomTo` / 退回 `WmZoomBack`

`EvtCmd_WmZoomTo(x, y)`：坐标是**屏幕中心为原点**（命令里加 `DISPLAY_WIDTH/2`）。

| 状态 | 帧数 | 行为 |
|---|---|---|
| 0 | 1 | `DrawWmZoomedView(camera)`：把目标区域拼到第 1 页 |
| 1 | `WM_ZOOM_FRAMES` | `Interpolate(RCUBIC, 0x100, 0x200)`：1x→2x，pivot 移到相机 |
| 2 | `WM_ZOOM_FLICKER_FRAMES` | 每帧交替两页：奇数帧第 1 页（拼图，1x，pivot 回全景中心），偶数帧第 0 页（全景，2x，pivot 在相机）；靠闪烁掩盖分辨率差 |

`WmZoomBack`：先 8 帧闪烁换回全景，再 32 帧 2x→1x。

事件侧用 `on_idle = EventWmZoomWait` 等 `WmZoomExists()` 变假；跳过时 `EndWmZoom()`。

---

## 6. 精灵层

### 6.1 `ProcWmSprite`：槽位表

```c
struct ProcWmSprite {
	PROC_HEADER;
	u16 x_off, y_off;        // 缩放偏移
	u8 scaling_down;         // 是否放大状态
	ProcPtr flag_procs[4];   // 旗标（最多 4）
	ProcPtr dot_procs[2];    // 点缀（最多 2）
	ProcPtr highlight_procs[2]; // 高亮（左右各 1）
	ProcPtr text_procs[2];   // 地名（最多 2）
};
```

- `StartWmSprite()`：装 `Img_WmSprites` + 调色板 → spawn `ProcScr_WmSprite`
  （`CALL(StartWmSpriteDisp)` + `PROC_BLOCK`）→ 后者 spawn `ProcScr_WmSpriteDisp`
  做调色板呼吸。
- 槽位读写：`Set/GetWmFlag|Dot|Highlight|MapText`（内部 `FindProc(ProcScr_WmSprite)`），
  **固定上限**：旗标 4、点缀 2、高亮 2、地名 2。超了会互相覆盖。

### 6.2 箭头（点链动画）

- `StartWmArrow(id, color, x, y, speed, spacing)`：从 `gWmArrowSt[3]` 取空槽
  （`GetFreeWmArrowSt`），满 3 条直接放弃；
- `WmArrow_Init`：按 `gWmArrowConf[id]` 的折线算总长、每段 `Sqrt`/`ArcTan2`、
  点数量 `dot_count = length / spacing + 1`，每点有速度/距离/状态；
- `WmArrow_Loop`：点按 `SEGMENT_START → MOVING → ARRIVED` 推进；
- `PutWmArrowSpriteExt`：点用 8x8 精灵；末点用 `Sprite_WmArrowHead` +
  `DrawWmArrowCore` 做仿射朝向；
- `DisplayWmArrow(id, color)`（`EvtWmPutArrow` 调）：按 `gWmArrowConf` 的坐标减去
  `x_off/y_off`，放大状态减半，再起箭头。

### 6.3 点缀 / 旗标

`StartWmDot` / `StartWmFlag`：按 id 找槽；有就改位置/调色板，没有就
`StartSpriteAnimProc(ApInfo_WmDot, …)`；`EndWMDot` / `EndWmFlag` 反向。
区别：`animid`（点缀 1 / 旗标 0）与 OAM 层号（`0xA` / `0x7`）。

### 6.4 地名

`StartWmMapText(x, y, nation, type_a, type_b, id)`：

1. 按 `Config_WmMapText[nation]` 取两张图；
2. `PutWmMapTextGfx()` 把图块解压进 OBJ VRAM 的 `id 0/1` 两个槽；
3. proc 三段：淡入 16 帧 → 保持（`EvtWmRemoveMapText` 置 `end_ctrl`）→ 淡出 16 帧 →
   `ONEND` 清槽 + `SetWmMapText(id, NULL)`。

`DrawWmMapTextCore()` 按 `SpriteConf_WmMapTextDisp[e]` 的拼板方向，把 8x8 精灵沿
`x1/y1` 步进排成地名，再叠 `sprite_anim`（`x2/y2`）。`e` 是朝向（0..3），
`f` 是长度（×2 后循环）。

### 6.5 国家高亮

`StartWmHighlight(nation, id)`：按 `Config_WmHighlight[nation]` 取图/精灵/坐标，
spawn `ProcScr_WorldMapRmBorder`，登记进 `highlight_procs[id]`。
`WmHighlight_Init` 装图 + 设置混合目标；`WmHighlight_Loop` 每帧做正弦透明度呼吸；
`WmHighlightFadeOut(id)` 只置 `ctrl = true`，Loop 检测到 `sin == 2` 时清混合并结束；
`EvtWmRemoveHighlight` / `EvtWmRemoveBothHighlights` 用 `WmHighlightExists` /
`WmHighlightAllSideExists` 挂 `on_idle` 等待。

### 6.6 对话框与文字

- 世界地图**不用常规窗口**：`EvtWmTalkBoxTop/Bottom` 调 `SetupWmTalkBoxGfx()` +
  `StartPutTalkSpriteText()`（顶部 `cmd_short = 0`、底部 `14` 行偏移）；
- `EvtWmTalk` 用 `InitSpriteTalk` + `StartTalkMsg`，设 `TALK_FLAG_SPRITE | NOSKIP`；
- `EvtWmTalkBoxRemove` → `EndPutTalkSpriteText()`；
- `StartTalkAdvance()` 是「精灵文字向上滚一行」的 16 帧 proc（`talk.c` 换行时调用）。

---

## 7. 事件命令 → API 映射

| 命令 | 调用的 API | 跳过时 | 等待 |
|---|---|---|---|
| `EvtWmStart` | `StartWorldMap()` + `SetFaceConfig(gWmEventFaceConfig)` + `StartWmSprite()` + `StartWmZoomIntro(proc)` + `PlayWmIntroBGM()` | `CONTINUE` | 缩放 intro 加锁 |
| `EvtWmEnd` | `StartSlowLockingFadeToBlack(proc)`、`no_map = TRUE` | `YIELD` | 淡出加锁 |
| `EvtWmZoomTo` | `StartWmZoomTo()` + `func_fe6_0809347C()` | `CONTINUE` | `EventWmZoomWait` |
| `EvtWmZoomBack` | `StartWmZoomBack()` + `ResetWmSpriteState()` | `CONTINUE` | `EventWmZoomWait` |
| `EvtWmPutFace` | `ProcScr_WmEventShowFace`（`FACE_64x72`，槽 0..3） | `CONTINUE` | — |
| `EvtWmRemoveFace` | `ProcScr_WmEventHideFace` | `CONTINUE` | — |
| `EvtWmMoveFace` | `ProcScr_WmEventMoveFace` | `CONTINUE` | — |
| `EvtWmTalk` | `InitSpriteTalk` + `StartTalkMsg` | `CONTINUE` | `EventTalkWait` |
| `EvtWmTalkBoxTop/Bottom` | `SetupWmTalkBoxGfx` + `StartPutTalkSpriteText` | `CONTINUE` | — |
| `EvtWmTalkBoxRemove` | `EndPutTalkSpriteText` | `CONTINUE` | — |
| `EvtWmPutArrow` | `DisplayWmArrow(id, color)` | `CONTINUE` | — |
| `EvtWmPutHighlight` | `StartWmHighlight(nation, id)` | `CONTINUE` | — |
| `EvtWmRemoveHighlight` | `WmHighlightFadeOut(id)` | `CONTINUE` | `EventWmRemoveHighlightWait` |
| `EvtWmRemoveBothHighlights` | `WmHighlightFadeOut(0/1)` | `CONTINUE` | `EventWmRemoveHighlightsWait` |
| `EvtStartWmDot` | `StartWmDot(x, y, pal, id)` | `CONTINUE` | — |
| `EvtWmRemoveDot` | `EndWMDot(id)` | `CONTINUE` | — |
| `EvtWmPutFlag` | `StartWmFlag(x, y, pal, id)` | `CONTINUE` | — |
| `EvtWmRemoveFlag` | `EndWmFlag(id)` | `CONTINUE` | — |
| `EvtWmPutMapText` | `StartWmMapText(...)` | `CONTINUE` | — |
| `EvtWmRemoveMapText` | `EndWmMapText(id)`（只置 `end_ctrl`，自然淡出） | `CONTINUE` | — |
| `EvtWmNop54/55` | 空（占位） | `CONTINUE` | — |

> 跳过世界地图 = 什么都不放：这些命令在 `EVENT_FLAG_SKIPPED` 下几乎全是 `CONTINUE`，
> 只有 `EvtWmEnd` 仍 `YIELD`。所以按 START 跳过开场时不会残留精灵（`EvtWmStart` 也没执行）。

---

## 8. 脚本组织

### 8.1 数据接线

```
ChapterInfo.asset_event_info_wm  (PLIST_CHn_EVENTWM)
  → gpChapterAssets[...] → EventScr_Wm_ChN
  → StartWmEvent() → StartEvent()
```

40 段脚本在 `worldmap_eventscr.c`，命名 `EventScr_Wm_Tutorial`、`EventScr_Wm_Ch1`…
按章节顺序排列；每段的结构几乎一样：

```
EvtNoSkipNoTextSkip
EvtFuncOnSkip(某个淡出 BGM 的函数)
EvtWmStart
EvtSleep(N)               // 等入场缩放
EvtYesSkip
  （地图上有面：地名、旗标/点缀、高亮、头像）
EvtWmZoomTo / EvtWmZoomBack
EvtWmTalk / EvtWmTalkBoxTop|Bottom
EvtFadeBgmOut(4)
EvtWmEnd
EvtSleep(0)
EvtFunc(EndWmSprite)      // 必须
EvtEnd
```

### 8.2 常见组合

| 想做的事 | 命令序列 |
|---|---|
| 高亮一个国家 | `EvtWmPutHighlight(id, WM_HIGHLIGHT_NATION_x)`，之后 `EvtWmRemoveHighlight(id)` 或 `EvtWmRemoveBothHighlights` |
| 标一个地点 | `EvtStartWmDot(id, x, y, pal)` + `EvtWmPutMapText(id, x, y, WM_MAPTEXT_LOC_xx, style, color)` |
| 打开地图上的地名 | `EvtWmPutMapText`（`style` 决定朝向 0..3，`color` 决定调色板） |
| 镜头聚焦到某地 | `EvtWmZoomTo(dx, dy)`（相对屏幕中心），说完再 `EvtWmZoomBack` |
| 头像对话 | `EvtWmPutFace(slot, x, y, fid)` + `EvtWmTalk(MSG)` + `EvtWmRemoveFace(slot)` |
| 地图上画一条行军路线 | `EvtWmPutArrow(id, color)`（折线数据在 `gWmArrowConf`） |

---

## 9. 扩展指南

### 9.1 加一个新的世界地图元素

1. 资源：准备图/精灵/调色板，写进 `gfx` 与 `ApInfo`；
2. 数据：在 `worldmapfx.c` 加配置表（参考 `Config_WmMapText` / `Config_WmHighlight`）；
3. proc：写三件套 `Init`（装资源）/`Loop`（每帧显示/动画）/`End`（清槽）；
4. 槽位：在 `ProcWmSprite` 里加数组并调 `Set/Get...`；注意 `EndWmSprite` 的
   `Proc_EndEachMarked(PROC_MARK_WMSTUFF)` 要求你的 proc 带 mark；
5. 事件命令：加 `EvtWm...`（`eventscript.h` 宏 + `event.h` 的命令表 + `event.c` 实现）；
6. 脚本：在需要的 `EventScr_Wm_ChN` 里插入命令。

### 9.2 加一个地名/国家

- 地名：`WM_MAPTEXT_LOC_*` 加枚举、`Config_WmMapText[]` 加两张图；
- 国家高亮：`WM_HIGHLIGHT_NATION_*` 加枚举、`Config_WmHighlight[]` 加一项
  （图/精灵/坐标）；
- 注意数组长度（`Config_WmMapText[0x23]` / `Config_WmHighlight[7]`）与脚本里的索引。

### 9.3 改转场

- 入场：`ProcScr_WmRotIntro`（窗口/亮度）与 `ProcScr_WmZoomIntro`（角度/缩放）；
- 放大：`WmZoomTo_Loop` 的 state 机（帧数、闪烁、pivot）；
- 注意 `EvtWmStart` 加锁的是 ZoomIntro，改它的帧数会改变事件等待时间。

### 9.4 改精灵坐标/缩放

- 统一在 `ModifyWmSpritePosition` 与 `func_fe6_0809347C` 里；
- 屏幕中心常量 `0x78/0x50`、全景 pivot `0x7800/0x5000` 在多处出现
  （`WorldMap_Init`、`WmZoomIntro`、`WmZoomTo/Back`），改一处要全改。

---

## 10. 排错手册

| 症状 | 优先检查 |
|---|---|
| 世界地图不出现 | `asset_event_info_wm` 是否为 0；`StartWmEvent` 是否被调用；`EvtWmStart` 是否在脚本里 |
| 地图出现但黑屏/花屏 | `WorldMap_Init` 是否执行（`ProcScr_WorldMap` 是否被 `EndWmSprite` 提前砍）；第 0 页图是否被覆盖（有人直接往 `BG_VRAM` 写） |
| 放大后精灵位置偏 | `func_fe6_0809347C` 的偏移是否与命令里的坐标一致；`scaling_down` 状态是否残留 |
| 精灵不消失 | 脚本是否漏了 `EvtFunc(EndWmSprite)`；对应 `EvtWmRemove*` 是否执行；槽位是否被覆盖导致找不到原 proc |
| 地名只出现一半 | `Config_WmMapText` 的 `img2 == Img_DefaultMapText` 分支（只有一张图）；`id` 是否 0/1 冲突 |
| 高亮不淡出 | `WmHighlightFadeOut` 只置 `ctrl`，需要 Loop 继续跑（proc 未被砍） |
| 对话不显示 | `EvtWmTalkBoxTop/Bottom` 是否执行（`SetupWmTalkBoxGfx`）；`TALK_FLAG_SPRITE` 是否被别的 talk 覆盖 |
| 跳过开场后残留/卡住 | `EvtWmEnd` 的 `YIELD`；脚本末尾 `EndWmSprite`；`no_map` 状态 |
| 相机/缩放卡住 | `EventWmZoomWait` 等 `WmZoomExists()`；跳过后 `EndWmZoom()` 是否执行 |
| 地图层一直锁定 | `gBmSt.lock_display` 的平衡（见 §4.1） |

---

## 11. 已知问题与备注

1. **`ProcScr_WorldMap` 尾部不可达**：`WorldMap_Loop` 空转，`StartMidFadeToBlack` /
   `UnlockBmDisplay` / `UnlockGame` 永远不执行；收尾靠 `EndWmSprite`。
2. **`StartWmWait` / `ProcScr_WmWait` 无调用点**（早年版本可能用过）。
3. **`ProcScr_WmSprite` 用 `PROC_BLOCK`**：它不结束，靠 `EndWmSprite` 统一砍。
4. **箭头最多 3 条**、旗标 4、点缀 2、高亮 2、地名 2：脚本里同时开太多会静默失败/覆盖。
5. **`WmZoomCore` 的缩放是 2x 上限**：更大的放大需要另生成图（`WM_VIEW_ZOOM_*`）。
6. **双页机制**：往 `BG_VRAM` 写图会覆盖第 0 页全景；第 1 页是 `0xA000` 起。

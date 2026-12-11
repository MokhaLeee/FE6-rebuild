# 世界地图流程（worldmap.c / worldmapfx.c）

源码：`src/Common/worldmap/worldmap.c`（视图层）、`worldmapfx.c`（精灵层）、
`worldmap_eventscr.c`（40 段开场脚本）
头文件：`include/worldmap.h`、`include/constants/worldmap.h`

一句话：**世界地图不是「地图」，而是一张 bitmap 位图 + 背景仿射矩阵**；
「地图内容」全靠事件脚本一条条 `EvtWm*` 命令贴上去，脚本演完由 `EvtFunc(EndWmSprite)`
把整层 proc 砍掉。

---

## 1. 显示原理（worldmap.c）

### 1.1 模式与初始状态

`WorldMap_Init()`（`worldmap.c`）：

```c
gDispIo.disp_ct.mode = 4;               // GBA bitmap mode 4（256 色、双页）
SetDispEnable(0, 0, 1, 0, 1);           // 只开 BG2 + OBJ
bg0/1/2/3 priority = 0..3;
gDispIo.disp_ct.bitmap_frame = 0;       // 显示第 0 页

proc->scroll_x = 0; proc->scroll_y = 0;
proc->pivot_x  = 0x3C00; proc->pivot_y = 0x2800;
proc->angle = 0; proc->scale_x = proc->scale_y = 0x100;
WmZoomCore(...);                        // 写 BG2PA..PD / BG2X / BG2Y

ApplyWmPalette(WM_VIEW_FULL, WM_GFX_PAL);
Decompress(GetWmGfx(WM_VIEW_FULL, WM_GFX_IMG), (void *)BG_VRAM);  // 全景画到第 0 页
ResetWmArrowSt();
```

- `WorldMapGfxTable[10]`（`worldmap.c`）= 五套 `{img, pal}`：全景 + 四个象限放大图
  （`WM_VIEW_FULL` / `WM_VIEW_ZOOM_NW/NE/SW/SE`）。
- 第 1 页缓冲是 `BG_WM_BITMAP_FRAME1`（`BG_VRAM + 0xA000`，`include/worldmap.h`），
  缩放时把四张放大图**拼**进去（见 1.3）。
- `WorldMap_Loop()`（`worldmap.c`）是**空函数**——世界地图自己不做事，
  所有变化都来自别的 proc。

### 1.2 仿射矩阵 `WmZoomCore`（`worldmap.c`）

```c
r5 = Div(angle, 0x20);            // 1/32 角度单位 → 正弦表步进
r4 = Div(r5, 2);
r7 = sin(...)；r5 = sin(...+0x100)；        // 奇偶步进做线性插值
scroll/pivot 都右移 8 位（Q8.8 → 像素）

bg2pa = ((k_udiv(0x10000, scale_x) * r5) / 0x100) >> 7;
bg2pb = ((k_udiv(0x10000, scale_x) * r7) / 0x100) >> 7;
bg2pc = -(((k_udiv(0x10000, scale_y) * r7) / 0x100) >> 7);
bg2pd = ((k_udiv(0x10000, scale_y) * r5) / 0x100) >> 7;
bg2x = pa * (scroll_x - pivot_x) + pb * (scroll_y - pivot_y) + pivot_x * 0x100;
bg2y = pc * (scroll_x - pivot_x) + pd * (scroll_y - pivot_y) + pivot_y * 0x100;
```

即「以 `(pivot_x, pivot_y)` 为旋转/缩放中心，按 `angle` 旋转、按 `scale_x/y` 缩放」。
这里的 `Div()` 是 GBA BIOS 的软件中断（`include/gbasvc.h`），其余除法是 `/0x100`（2 的幂）
或 klib 的 `k_udiv` —— 符合仓库「链接里没有 `__aeabi_*div`」的约定。

### 1.3 四象限拼图 `DrawWmZoomedView`（`worldmap.c`）

放大后的画面**不是**把全景图拉大，而是用四张预先生成好的象限放大图拼出来：按当前相机位置
把 NW / NE / SW / SE 四张分别解压到 `gWmImgBuf`，再逐行 `CpuCopy32` 拼到
`BG_WM_BITMAP_FRAME1` 的对应位置：

```
        x 方向切分 w1 = 屏宽 - (cam_x - 屏宽/2)
   ┌──────────────┬──────────────┐
   │  NW 图的一角  │  NE 图的一角  │   h1 = 屏高 - (cam_y - 屏高/2)
   ├──────────────┼──────────────┤
   │  SW 图的一角  │  SE 图的一角  │
   └──────────────┴──────────────┘
```

拼完再由 `WmZoomCore` 用 BG2 的仿射参数放大 2 倍显示 —— 这就是「放大地图」的全部实现。

## 2. 主 proc 的生命周期

`ProcScr_WorldMap`（`worldmap.c`）：

```c
PROC_MARK(PROC_MARK_WMSTUFF),
PROC_CALL(LockBmDisplay),                     // 冻结地图层（截图式）
PROC_YIELD,
PROC_CALL(WorldMap_Init),
PROC_START_CHILD_LOCKING(ProcScr_WmRotIntro), // 圆形窗口揭幕（40 帧）
PROC_REPEAT(WorldMap_Loop),                   // 空函数：进入待机
PROC_CALL(StartMidFadeToBlack),               // ↓ 以下三条在当前实现里走不到
PROC_REPEAT(WhileFadeExists),
PROC_CALL(UnlockBmDisplay),
PROC_CALL(UnlockGame),
PROC_END,
```

**尾部三条命令不可达**：`WorldMap_Loop()` 是空的、从不 `Proc_Break`，所以脚本永远停在
`PROC_REPEAT`；实际的收尾是事件脚本末尾的 `EvtFunc(EndWmSprite)` ——
`EndWmSprite()`（`worldmapfx.c`）：

```c
Proc_EndEachMarked(PROC_MARK_WMSTUFF);   // 世界地图 proc + 箭头/缩放/等待/精灵 proc 一起砍
EndEachSpriteAnimProc();
EndPutTalkSpriteText();
Proc_EndEach(ProcScr_WmSprite);
```

代码里世界地图自己**不**做 `UnlockBmDisplay()`：唯一的配对调用就在上面那条不可达的尾巴里。
地图层此后由后续的 `InitBmDisplay()` / 章节重建流程接管（跳过路径里
`FadeFromBg_ClearScreen()`，`event.c`，也会调一次 `UnlockBmDisplay()`）。
移植时如果要动这里，先确认 `gBmSt.lock_display` 的平衡关系。

## 3. 两段转场

### 3.1 揭幕：`ProcScr_WmRotIntro`（`worldmapfx.c`）

名字叫 Rot，实际效果是**从中心扩散的圆形窗口 + 亮度渐显**：

- `WmRotIntro_Init`：`InitScanlineEffect()`、`func_fe6_08069C74()`
  （打开 Win0 + HBlank 回调，见 `src/Common/sys/scanline.c`）、
  混合目标全开、`SetBlendBrighten(0)`；
- `WmRotIntro_Loop`：每帧
  `func_fe6_08069DA4(0x78, 0x50, Interpolate(RCUBIC, 1, 200, t, 45))` 重算 HBlank 窗口表
  （半径 1→200），`SetBlendBrighten(Interpolate(LINEAR, 0x10, 0, t, 40))` 从暗到亮，
  40 帧后 `Proc_Break`；
- `WmRotIntro_End`：`SetBlendNone()`、关 HBlank、关窗口。

### 3.2 入场缩放：`ProcScr_WmZoomIntro`（`worldmapfx.c`）

由 `EvtCmd_WmStart` 用 `StartWmZoomIntro(proc)`（**加锁**）拉起，40 帧：

```c
val1 = Interpolate(RCUBIC, 0x8000, 0,      t, 35);   // 角度 0x8000 → 0（转半圈回正）
val2 = Interpolate(RCUBIC, 0x0400, 0x100,  t, 35);   // 缩放 4x → 1x
WmZoomCore(0, 0, 0x7800, 0x5000, val1, val2, val2);
```

所以开场观感是「地图带着倾斜从近处拉到全景」。

### 3.3 事件里的放大/回退：`WmZoomTo` / `WmZoomBack`

`EvtWmZoomTo`（`event.c`）→ `StartWmZoomTo(x, y, proc)`（`worldmap.c`），
目标坐标以**屏幕中心为原点**（`DISPLAY_WIDTH/2 + x`），proc 里存 `wmproc` 指针：

| 状态 | 帧数 | 干什么 |
|---|---|---|
| 0 | 1 | `DrawWmZoomedView(camera)`：先把目标区域拼到第 1 页 |
| 1 | `WM_ZOOM_FRAMES = 0x20` | `Interpolate(RCUBIC, 0x100, 0x200)`：缩放 1x→2x，pivot 移到相机位置 |
| 2 | `WM_ZOOM_FLICKER_FRAMES = 8` | 每帧交替两页：奇数帧显示第 1 页（四象限拼图，1x，pivot 回到全景中心），偶数帧显示第 0 页（全景图，2x，pivot 在相机位置）。两页看起来是同一处放大，靠闪烁掩盖分辨率差 |

`WmZoomBack`（`worldmap.c`）是逆过程：先 8 帧闪烁换回全景，再 32 帧 2x→1x。

事件侧用 `on_idle = EventWmZoomWait`（`event.c`）等 `WmZoomExists()` 变假
（`WmZoomExists`，`worldmap.c`）。`EndWmZoom()` 在跳过时强制收掉。

## 4. 精灵层（worldmapfx.c）

位图层上的所有「点」都是**独立 proc + OAM 精灵**，由一个中心 proc 统一管理槽位：

```c
struct ProcWmSprite {          // 定义见 include/worldmap.h
	PROC_HEADER;
	/* 2A */ u16 x_off, y_off;      // 平移偏移
	/* 2E */ u8 scaling_down;       // 是否处于放大状态（坐标要减半）
	/* 30 */ ProcPtr flag_procs[4];
	/* 40 */ ProcPtr dot_procs[2];
	/* 48 */ ProcPtr highlight_procs[2];
	/* 50 */ ProcPtr text_procs[2];
};
```

`StartWmSprite()` 装载 `Img_WmSprites` + 调色板，spawn `ProcScr_WmSprite`
（：`CALL(StartWmSpriteDisp)` + `PROC_BLOCK`），后者再 spawn
`ProcScr_WmSpriteDisp` 做**调色板呼吸动画**：`WmSpriteDisp_Loop` 按函数内的
`pal_table[]`（56 项，末项 `-1` 回到 0）循环切换两组精灵调色板。

槽位读写用 `Set/GetWmFlag|Dot|Highlight|MapText`（都是
`FindProc(ProcScr_WmSprite)` + 索引）。**槽位是固定上限**：旗标 4、点缀 2、高亮 2、地名 2；
脚本里同时超过这个数会互相覆盖。

### 4.1 坐标换算

- `ModifyWmSpritePosition(&vec)`：放大状态（`scaling_down`）下坐标右移 1 位；
- `func_fe6_0809347C(x, y)`：进入放大时记录 `x_off = x - 0x78`、`y_off = y - 0x50`
  （屏幕中心偏移），`scaling_down = true`；
- `ResetWmSpriteState()`：回到全景时清零。

所有贴图 API 内部都先 `ModifyWmSpritePosition`，所以脚本里写的是**全景坐标**，缩放后
精灵不会飘。

### 4.2 箭头（点链动画，worldmap.c）

`StartWmArrow(id, color, x, y, speed, spacing)`：
从 `gWmArrowSt[3]` 取一个空槽（`GetFreeWmArrowSt`），记录起点/速度/间距，
然后 `ProcScr_WmArrow` 每帧跑 `WmArrow_Loop`。

`WmArrow_Init` 按 `gWmArrowConf[id]` 的折线点算出总长、每段 `Sqrt`/`ArcTan2`、
点数量 `dot_count = length / spacing + 1`，每个点有自己的速度/距离/状态
（`WM_ARROW_DOT_SEGMENT_START` → `MOVING` → `ARRIVED`）。`PutWmArrowSpriteExt`
画点（8x8）和箭头（末点，用 `DrawWmArrowCore` 做仿射朝向）。

最多 3 条同时存在（`WM_ARROW_MAX`），满了 `StartWmArrow` 直接放弃。

### 4.3 点缀 / 旗标

`StartWmDot`/ `StartWmFlag` 都是「按 id 找槽，有就改参数，没有就
`StartSpriteAnimProc(ApInfo_WmDot, …)`」；`EndWMDot` / `EndWmFlag` 反向。
区别只在 `StartSpriteAnimProc()` 的 `animid`（点缀 1 / 旗标 0）与 OAM 层号（`0xA` / `0x7`）。

### 4.4 地名（`ProcWmMapTextDisp`）

`StartWmMapText(x, y, nation, type_a, type_b, id)`：

1. 按 `Config_WmMapText[nation]`（表长 0x23，对应 `WM_MAPTEXT_LOC_00`..`LOC_22`）取两张图；
2. `PutWmMapTextGfx()` 把字母图块解压进 OBJ VRAM 的两个槽（`id 0/1` 各一块）；
3. proc 三段：`Loop1` 淡入 16 帧 → `Loop2` 保持，直到 `end_ctrl` →
   `Loop3` 淡出 16 帧 → `ONEND` 清槽。

`EvtWmRemoveMapText` 只是把 `end_ctrl = true`（`EndWmMapText`），让淡出自然发生；
`RemoveWmMapText` 则是硬删。

### 4.5 国家高亮（`ProcScr_WorldMapRmBorder`）

`StartWmHighlight(nation, id)`：从 `Config_WmHighlight[7]`（，
`WM_HIGHLIGHT_NATION_0..6`）取图与坐标，spawn 一个带 `PROC_MARK_WMSTUFF` 的 proc，
把它登记到 `ProcWmSprite.highlight_procs[id]`。

淡出用 `WmHighlightFadeOut(index)`，`WmHighlightExists`/
`WmHighlightAllSideExists` 供 `EvtWmRemoveHighlight` / `EvtWmRemoveBothHighlights`
挂 `on_idle` 等待。

### 4.6 对话框与文字

世界地图**不用常规窗口**，而是把文字画成精灵：

- `EvtWmTalkBoxTop/Bottom` → `SetupWmTalkBoxGfx()`+ `StartPutTalkSpriteText()`
  （顶部 `cmd_short = 0`、底部 `cmd_short = 14` 行偏移）；
- `EvtWmTalk` → `InitSpriteTalk(...)` + `StartTalkMsg()`，并设 `TALK_FLAG_SPRITE | NOSKIP`；
- `EndPutTalkSpriteText()` 收掉。

`StartTalkAdvance()` 是「精灵文字向上滚动一行」的小 proc（16 帧），
由 `talk.c` 的 `TalkSpritePrepNextChar_Step1()` 在换行时调用。

### 4.7 调试入口

`StartWmDebug()` 起 `ProcScr_WmDebug`：UP/DOWN ±1、RIGHT/LEFT ±10、R/L ±100
调整章号（钳在 0–38），A 键 `SpawnProc(ProcScr_WorldMapIntroEvent)` 跑当前章的世界地图开场，
SELECT 退出。事件播放期间（`IsEventRunning()`）不响应输入。

## 5. 事件命令 → WM API 映射

| 事件命令（`event.c`） | 调用的 API | 等待 |
|---|---|---|
| `EvtWmStart` | `StartWorldMap()` + `SetFaceConfig(gWmEventFaceConfig)` + `StartWmSprite()` + `StartWmZoomIntro(proc)` + `PlayWmIntroBGM()` | 缩放 intro 加锁 |
| `EvtWmEnd` | `StartSlowLockingFadeToBlack(proc)`、`no_map = TRUE` | 淡出加锁 |
| `EvtWmZoomTo` | `StartWmZoomTo()` + `func_fe6_0809347C()` | `EventWmZoomWait` |
| `EvtWmZoomBack` | `StartWmZoomBack()` + `ResetWmSpriteState()` | `EventWmZoomWait` |
| `EvtWmPutFace` | `ProcScr_WmEventShowFace`（`event.c`，`FACE_64x72`；槽位 0..3，VRAM 配置见 `gWmEventFaceConfig`，`event.c`） | — |
| `EvtWmRemoveFace` | `ProcScr_WmEventHideFace` | — |
| `EvtWmMoveFace` | `ProcScr_WmEventMoveFace` | — |
| `EvtWmTalk` | `InitSpriteTalk` + `StartTalkMsg`（sprite 对话框） | `EventTalkWait` |
| `EvtWmTalkBoxTop`/`Bottom`/`Remove` | `SetupWmTalkBoxGfx` / `StartPutTalkSpriteText` / `EndPutTalkSpriteText` | — |
| `EvtWmPutArrow` | `DisplayWmArrow(id, color)`（按 `gWmArrowConf` 的坐标） | — |
| `EvtWmPutHighlight` | `StartWmHighlight(nation, id)` | — |
| `EvtWmRemoveHighlight`/`RemoveBoth` | `WmHighlightFadeOut()` | `EventWmRemoveHighlight(s)Wait` |
| `EvtStartWmDot`/`EvtWmRemoveDot` | `StartWmDot` / `EndWMDot` | — |
| `EvtWmPutFlag`/`EvtWmRemoveFlag` | `StartWmFlag` / `EndWmFlag` | — |
| `EvtWmPutMapText`/`EvtWmRemoveMapText` | `StartWmMapText` / `EndWmMapText` | — |
| `EvtWmNop54/55` | 空 | — |

## 6. 数据接线与一段脚本长什么样

```
ChapterInfo.asset_event_info_wm  (e.g. PLIST_CH1_EVENTWM)
  → gpChapterAssets[...] → EventScr_Wm_Ch1
  → StartWmEvent() → StartEvent()
```

`worldmap_eventscr.c` 里有 40 段脚本（`EventScr_Wm_Tutorial`、`EventScr_Wm_Ch1` …），
结构都一样，以 `EvtWm_Tutorial` 为例：

```c
EvtNoSkipNoTextSkip
EvtFuncOnSkip(func_fe6_08093120)        // 跳过时淡出 BGM
EvtWmStart                              // 起世界地图 + 缩放入场
EvtSleep(42)
EvtYesSkip
EvtWmTalkBoxTop
EvtWmPutMapText(0, 0xC8, 0xB4, WM_MAPTEXT_LOC_02, 0, 0)
EvtWmPutHighlight(1, WM_HIGHLIGHT_NATION_3)
EvtWmTalk(MSG_B6B)
EvtWmRemoveBothHighlights
EvtWmRemoveMapText(0)
EvtWmZoomTo(0xB4, 0x96)                 // 放大到某地
EvtStartWmDot(0, 0x14A, 0xDE, 1)
EvtWmPutFace(0, 0x28, 0x2C, FID_02)
EvtWmTalk(MSG_B6C)
...
EvtFadeBgmOut(4)
EvtWmEnd
EvtSleep(0)
EvtFunc(EndWmSprite)                    // ← 必须：收掉所有 WM proc
EvtEnd
```

## 7. 注意点

1. **必须由脚本收尾**：`EndWmSprite()` 不会自动被调；新写的 WM 脚本漏了 `EvtFunc(EndWmSprite)`
   就会把世界地图 proc / 精灵层留在场上（`PROC_MARK_WMSTUFF` 队列）。
2. **`ProcScr_WorldMap` 尾部命令是死代码**：`WorldMap_Loop` 空转，`UnlockBmDisplay` /
   `UnlockGame` 那条尾巴永远不执行，别指望它清锁。
3. **跳过 = 全不放**：`EvtWm*` 在 `EVENT_FLAG_SKIPPED` 下基本都是 `CONTINUE`，
   所以按 START 跳过开场时，地图、对话、缩放都直接消失；只有 `EvtWmEnd` 跳过时仍 `YIELD`。
4. **槽位上限**：旗标 4、点缀 2、高亮 2、地名 2、箭头 3；脚本里同时开太多会覆盖/失败。
5. **坐标是「全景坐标」**：缩放后由 `ModifyWmSpritePosition` 自动折算，
   脚本里不要自己乘 0.5。
6. **半个地图 + 双重缓冲**：`BG_WM_BITMAP_FRAME1`（0xA000）是第 1 页；任何直接往
   `BG_VRAM` 写图的代码都会覆盖第 0 页全景，改描画时要分清两页。
7. **BGM**：入场 BGM 是 `GetChapterInfo(chapter)->song_intro_bgm`（`PlayWmIntroBGM`），
   不是章节战斗 BGM；`EvtWmEnd` 之后由事件脚本自己 `EvtFadeBgmOut`。

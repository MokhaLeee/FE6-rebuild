# 世界地图文档

`src/Common/worldmap/` 是章节开场那段**世界地图演出**：一张 mode 4 位图 + 背景仿射矩阵，
配一层 OAM 精灵（箭头/旗标/点缀/地名/高亮/头像/对话框）。整段演出由事件脚本驱动。

| 文档 | 覆盖 | 什么时候看 |
|---|---|---|
| [worldmap.md](worldmap.md) | 显示原理（仿射/双页/四象限拼图）、proc 一览、转场、精灵层、`EvtWm*` 映射、脚本结构、扩展与排错 | 要改世界地图演出/精灵/镜头，或排查黑屏、精灵残留 |
| 本文件 | 文件职责、进入点、常量索引、术语、FAQ | 第一次接触 |

外部：事件引擎见 [../../event/docs/README.md](../../event/docs/README.md)；
章节前的调度见 [../../gameflow/docs/gamecontroller.md](../../gameflow/docs/gamecontroller.md) §5.5。

> 约定：本文档用**函数 / 结构 / 宏的名字**定位，不写「文件:行号」——代码一改行号就漂。

---

## 1. 三句话

1. **世界地图不是地图**：一张 256 色位图 + BG2 仿射参数；「放大」是把四张预生成的
   象限图拼到第 1 页再 2x 显示。
2. **内容全是精灵**：箭头、旗标、点缀、地名、高亮、头像都是独立 proc + OAM，
   由 `ProcWmSprite` 的槽位表统一管理（旗标 4、点缀 2、高亮 2、地名 2、箭头 3）。
3. **进出都靠事件**：进 → `EvtWmStart`（→ `StartWorldMap` + 精灵层 + 入场缩放 + BGM）；
   出 → `EvtWmEnd` 淡黑 + 脚本末尾 `EvtFunc(EndWmSprite)` 砍掉整层 proc。

---

## 2. 文件职责

| 文件 | 职责 |
|---|---|
| `include/worldmap.h` | 全部结构（`ProcWorldMap` / `ProcWmSprite` / `WmArrowSt` / `ProcWmZoom` / `ProcWmMapText` / `ProcWmHighLight` / `ProcWmDebug`）与 API |
| `include/constants/worldmap.h` | `WM_MAPTEXT_LOC_*`（地名位置 0..0x22）、`WM_HIGHLIGHT_NATION_*`（国家 0..6） |
| `src/Common/worldmap/worldmap.c` | **视图层**：bitmap/仿射（`WmZoomCore`）、缩放 proc、箭头点链、`ProcScr_WorldMap` |
| `src/Common/worldmap/worldmapfx.c` | **精灵层**：`ProcWmSprite` 槽位、箭头/点缀/旗标/地名/高亮/对话框 proc、入场转场、调试入口 |
| `src/Common/worldmap/worldmap_eventscr.c` | **数据**：40 段 `EventScr_Wm_ChN`（每章开场） |

相关但不在本目录：`Src/Common/sys/scanline.c`（圆形窗口的 HBlank 效果）、
`src/Common/talk/talk.c`（精灵文字）、`gamedata/scenes/opanim6.s`（标题/序章，不是世界地图，
但同属「开场演出」链路）。

---

## 3. 进入点

```
GameController（章节前）
  PROC_START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)
      PROC_SLEEP(1)
      PROC_CALL(StartWmEvent)
          StartEvent(gpChapterAssets[chapterinfo->asset_event_info_wm])
      PROC_WHILE(IsEventRunning)
```

- `StartWmEvent()` 取该章的 `asset_event_info_wm`；为 0 就直接返回（跳过世界地图）。
- 脚本第一条几乎都是 `EvtWmStart`：`StartWorldMap()` + `SetFaceConfig` + `StartWmSprite()`
  + `StartWmZoomIntro(proc)`（加锁）+ `PlayWmIntroBGM()`。
- 调试入口：`StartWmDebug()`（方向键选章、A 播放、SELECT 退出）。
- 直接 `StartWorldMap()` 只起视图层（无精灵/转场/BGM），一般只用于调试。

---

## 4. 常量与结构索引

| 名字 | 含义 |
|---|---|
| `WM_VIEW_FULL` / `_ZOOM_NW/NE/SW/SE` | 五套地图图：全景 + 四象限放大 |
| `WM_GFX_IMG` / `WM_GFX_PAL` | 取图 / 取调色板 |
| `WM_ZOOM_FRAMES = 0x20` / `WM_ZOOM_FLICKER_FRAMES = 8` | 缩放 32 帧 / 双页闪烁 8 帧 |
| `BG_WM_BITMAP_FRAME1` | `BG_VRAM + 0xA000`：第 1 页（拼图目标） |
| `WorldMapGfxTable[10]` | `{img, pal}` 成对的五套资源 |
| `gWmImgBuf[]` | EWRAM overlay 的整屏解压缓冲 |
| `Config_WmHighlight[7]` | 国家高亮：图 + 精灵 + 屏幕坐标 |
| `Config_WmMapText[0x23]` | 地名贴图：每个位置两张图（第二张可为 `Img_DefaultMapText`） |
| `gWmArrowSt[3]` / `gWmArrowConf[]` | 箭头槽位 / 折线配置 |
| `SpriteConf_WmMapTextDisp[]` | 地名 8x8 拼板方向（0..3） |
| `ProcWmSprite` | 精灵层容器：`x_off/y_off`、`scaling_down`、四类槽位数组 |

---

## 5. 与事件命令的边界

事件侧只做「翻译」：`EvtWm*` 命令解析参数后调本模块 API，需要等待的挂 `on_idle`。
两条会影响体验的规则：

1. **跳过（START）时几乎所有 `EvtWm*` 直接 `CONTINUE`**——跳过世界地图 = 什么都不放；
2. **收尾靠脚本里显式的 `EvtFunc(EndWmSprite)`**——它
   `Proc_EndEachMarked(PROC_MARK_WMSTUFF)` 把世界地图 proc、箭头/缩放/等待/精灵 proc
   一起砍掉；漏了它，世界地图会留在场上。

映射全表见 [worldmap.md](worldmap.md) §7。

---

## 6. 术语表

| 术语 | 含义 |
|---|---|
| 全景 / 第 0 页 | `WM_VIEW_FULL`，解压到 `BG_VRAM`；`bitmap_frame = 0` 时显示 |
| 放大页 / 第 1 页 | 四象限拼图，`BG_VRAM + 0xA000`；`bitmap_frame = true` 时显示 |
| 仿射 | `bg2pa..bg2pd` + `bg2x/bg2y`，由 `WmZoomCore` 写入 |
| pivot | 旋转/缩放中心（Q8.8） |
| 转场 | 揭幕（圆形窗口）/ 入场缩放 / 放大·回退（含双页闪烁） |
| `WM_MAPTEXT_LOC_*` | 地名资源编号（不是坐标） |
| `WM_HIGHLIGHT_NATION_*` | 国家高亮配置编号 |
| 精灵层槽位 | `ProcWmSprite` 里四类 `ProcPtr` 数组，固定上限 |

---

## 7. 常见问题（按症状找文档）

| 问题 | 去看 |
|---|---|
| 世界地图不出现 / 黑屏 | `worldmap.md` §2（进入点）、§10（排错） |
| 放大后精灵位置偏 | `worldmap.md` §3.4（坐标折算） |
| 精灵残留 / 不消失 | `worldmap.md` §4.1（`EndWmSprite`）、§10 |
| 想加地图元素/地名/高亮 | `worldmap.md` §9（扩展指南） |
| 想改镜头/转场 | `worldmap.md` §3.2、§5 |
| 事件脚本里怎么用这些命令 | `worldmap.md` §7、§8 |
| 地图层锁一直不释放 | `worldmap.md` §4.1（尾部不可达 + `lock_display`） |

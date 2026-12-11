# 世界地图文档

`src/Common/worldmap/` 是章节开场那段**世界地图演出**的实现：一张全景位图 + 四个象限的
放大图，用 GBA 的 bitmap 模式（mode 4）+ 背景仿射变换做「旋转入画 → 缩放 → 对话 → 拉回」。

| 文档 | 覆盖 |
|---|---|
| [worldmap.md](worldmap.md) | 显示原理、proc 生命周期、转场、精灵层（箭头/旗标/点缀/地名/高亮）、事件命令映射 |
| 本文件 | 文件职责、进入点、与事件系统的关系、数据/常量索引 |

外部相关：事件引擎见 [../../event/docs/README.md](../../event/docs/README.md)，
主状态机在章节前起 `ProcScr_WorldMapIntroEvent` 的地方见
[../../gameflow/docs/gamecontroller.md](../../gameflow/docs/gamecontroller.md) §5.5。

> 约定：本文档用**函数 / 结构 / 宏的名字**定位，不写「文件:行号」——代码一改行号就漂，
> 找符号比找行可靠。文件名只用来指目录归属。

---

## 1. 文件职责

| 文件 | 职责 |
|---|---|
| `include/worldmap.h` | 全部结构（`ProcWorldMap` / `ProcWmSprite` / `WmArrowSt` / `ProcWmZoom` / `ProcWmMapText` / `ProcWmHighLight` …）与 API |
| `include/constants/worldmap.h` | `WM_MAPTEXT_LOC_*`（地名位置 0x00–0x22）、`WM_HIGHLIGHT_NATION_*`（国家 0–6） |
| `src/Common/worldmap/worldmap.c` | **视图层**：bitmap 背景、仿射矩阵（`WmZoomCore`）、缩放 proc、箭头（点链动画）、`ProcScr_WorldMap` 主 proc |
| `src/Common/worldmap/worldmapfx.c` | **精灵层**：`ProcWmSprite` 槽位表、箭头/点缀/旗标/地名/高亮的 proc、入画转场（旋转/缩放）、对话框、调试入口 |
| `src/Common/worldmap/worldmap_eventscr.c` | **数据**：40 个 `EventScr_Wm_ChN`（每章一段开场演出脚本） |

## 2. 进入点

世界地图**只能由事件脚本拉起**，没有独立菜单入口：

```
GameController（章节前）
  PROC_START_CHILD_LOCKING(ProcScr_WorldMapIntroEvent)          gamecontroller.c 的 ProcScr_GameController
      PROC_SLEEP(1)
      PROC_CALL(StartWmEvent)                                    worldmapfx.c 的 StartWmEvent()
          StartEvent(gpChapterAssets[chapterinfo->asset_event_info_wm])
      PROC_WHILE(IsEventRunning)
```

`StartWmEvent()`（`worldmapfx.c`）取的脚本就是 `EventScr_Wm_ChN`
（`chapterinfo_assets.c` 里的 `[PLIST_CHn_EVENTWM]`），脚本第一条几乎都是 `EvtWmStart`，
它才真正 `StartWorldMap()`。

宿主事件 proc 用 `StartEvent()`（不是 `StartEventLocking`），所以章节脚本不会被世界地图锁死；
真正的同步靠 `ProcScr_WorldMapIntroEvent` 的 `PROC_WHILE(IsEventRunning)`。

## 3. 常量与数据结构索引

| 名字 | 位置 | 含义 |
|---|---|---|
| `WM_VIEW_FULL` / `_ZOOM_NW/NE/SW/SE` | `include/worldmap.h` | 五套地图图：全景 + 四个象限放大图 |
| `WM_GFX_IMG` / `WM_GFX_PAL` | `include/worldmap.h` | 取图 / 取调色板 |
| `WM_ZOOM_FRAMES = 0x20` / `WM_ZOOM_FLICKER_FRAMES = 8` | `include/worldmap.h` | 缩放 32 帧、换图闪烁 8 帧 |
| `BG_WM_BITMAP_FRAME1` | `include/worldmap.h` | `BG_VRAM + 0xA000`，拼图目标缓冲 |
| `WorldMapGfxTable[10]` | `worldmap.c` | `{img, pal}` 成对的五套资源 |
| `gWmImgBuf[]` | `worldmap.c` | EWRAM overlay 的整屏解压缓冲 |
| `Config_WmHighlight[7]` | `worldmapfx.c` | 国家高亮：图 + 精灵 + 屏幕坐标 |
| `Config_WmMapText[0x23]` | `worldmapfx.c` | 地名贴图：每个位置两张图（小字/大字） |
| `gWmArrowSt[3]` | `include/worldmap.h` | 箭头槽位（最多 3 条同时跑） |
| `gWmArrowConf[]` / `gUnk_WmArrow_Buf*` | `include/worldmap.h` /  | 箭头折线配置 |

## 4. 与事件命令的边界

事件侧只做「翻译」：`EvtWm*` 命令（`event.c`）解析参数后调用本模块的 API，
并把需要等待的动作用 `on_idle` 挂住。对应关系见 [worldmap.md](worldmap.md) §5。

注意两条会影响体验的规则：

- **跳过（START）时几乎所有 `EvtWm*` 直接 `CONTINUE`**，所以跳过世界地图 = 什么都不放；
- **收尾靠脚本里显式的 `EvtFunc(EndWmSprite)`**（40 个脚本里每个都有），它
  `Proc_EndEachMarked(PROC_MARK_WMSTUFF)` 把世界地图 proc、箭头/缩放/等待/精灵 proc 一起砍掉。

## 5. 相关文件之外的东西

| 资源 / 工具 | 说明 |
|---|---|
| `Img_WorldMap` / `Pal_WorldMap` / `Img_WorldMapZoom*` | 全景与四象限图（`WorldMapGfxTable`） |
| `Img_WmSprites` / `Pal_WmSprites` / `Img_WmDialogueBox` | 精灵层与对话框 |
| `ApInfo_WmDot` / `ApInfo_WmMapTextDisp` / `ApInfo_WmHighlight_Nation*` | 精灵动画表 |
| `gWmArrowConf` + `gUnk_WmArrow_Buf1..7` | 箭头折线（按地形路径预先描好的点） |
| `StartWmDebug()`（`worldmapfx.c`） | 调试用章节选择器：方向键选章、A 起 `ProcScr_WorldMapIntroEvent` |

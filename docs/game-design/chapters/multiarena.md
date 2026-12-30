# 通信竞技场 · 通信对战场地

[章节总览](README.md) · [原始底图](images/multiarena-map.png) · `CHAPTER_MULTIARENA` · 15×10

**目标**　按通信对战规则

**去向**　独立模式

## 推进与取舍

15×10 的小场地，按双方进入对战后的相对位置阅读。没有普通章节的主队与城门推进关系。

不从空事件表推断无敌人。修改时在通信模式核对双方落位、对称性和可接敌距离。

## 地形与部署

![地形白模及部署](images/multiarena-grid.png)

仅展示通信场地底图的地形分类。

**底图地形**　WALL × 70、FLOOR_17 × 64、PLAINS × 9、STAIRS × 7。

## 源码定位

底图 `MapTsa_MultiArena`，地形 `MapAsset03_TsaConf`，变化表 `无`。

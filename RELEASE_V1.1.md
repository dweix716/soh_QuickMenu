# QuickMenu V1.1

[English](#english) · [简体中文](#简体中文)

## English

This source update targets **Center Scroll** in both the English and Chinese editions. The input repeat interval, selection order, scroll duration and final slot positions stay the same.

- **Continuous scrolling** — All items on the active axis use one scroll position per rendered frame. During a steady hold, QuickMenu uses elapsed time between render submissions to compensate for irregular game ticks. Corrections are bounded and stop at the selected item.
- **Center zoom** — Icons ease into and out of their largest or smallest size at the center. Adjacent icons keep the configured gap throughout the transition.
- **Item badges** — C-button and D-pad bindings, ammo counts and equipped markers share the icon’s position and scale. Classic Cross retains its existing badge sizes.
- **Wraparound** — After several laps, resetting the internal position counter preserves each item’s animation history in both directions.
- **Map diagnostics** — Normal play no longer writes the map trace to disk. Define `QUICKMENU_MAP_TRACE` when compiling to enable diagnostic logging.

Build from `main` using [EN 9.3.2](https://github.com/dweix716/soh_QuickMenu/actions/workflows/build-en.yml) or [CN 9.2.3-cn-rc2](https://github.com/dweix716/soh_QuickMenu/actions/workflows/build.yml). The [V1.0 downloads](https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.0) remain unchanged.

## 简体中文

本次更新针对中英文版的**中心滚动模式**。按键重复间隔、道具选择顺序、单次滚动时长和最终停靠位置保持原样。

- **连续滚动** — 横排或竖排滚动时，整排道具共用同一个移动进度。持续推动摇杆或长按方向键时，根据相邻两次提交画面的时间差修正位置，减轻逻辑帧间隔波动引起的忽快忽慢。修正幅度有限制，滚动不会越过已选道具。
- **中心缩放** — 图标接近中心和离开中心时，缩放速度平缓变化。整个过程中，相邻道具保持设定的间距。
- **角标缩放** — C 键与十字键绑定图标、剩余数量和装备标记与道具共用同一套位置和缩放计算，减少角标在缩放时的错位和跳动。经典十字模式保留原有角标尺寸。
- **循环滚动** — 修复长按滚动多圈后，内部位置计数归位时可能丢失图标上一帧位置记录的问题，正反两个方向均已处理。
- **地牢地图日志** — 默认关闭地图绘制过程中的调试日志写入。需要排查问题时可在编译时定义 `QUICKMENU_MAP_TRACE`。

从 `main` 分支编译 [中文版 9.2.3-cn-rc2](https://github.com/dweix716/soh_QuickMenu/actions/workflows/build.yml) 或 [英文版 9.3.2](https://github.com/dweix716/soh_QuickMenu/actions/workflows/build-en.yml)。[V1.0 下载包](https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.0) 保持不变。

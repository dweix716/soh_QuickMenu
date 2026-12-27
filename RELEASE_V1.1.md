# QuickMenu V1.1

[English](#english) · [简体中文](#简体中文)

## English

This update targets **Center Scroll** in both the English and Chinese editions. The input repeat interval, selection order, scroll duration and final slot positions stay the same.

- **Continuous scrolling** — All items on the active axis use one scroll position per rendered frame. During a steady hold, QuickMenu uses elapsed time between render submissions to compensate for irregular game ticks. Corrections are bounded and stop at the selected item.
- **Center zoom** — Icons ease into and out of their largest or smallest size at the center. Adjacent icons keep the configured gap throughout the transition.
- **Item badges** — C-button and D-pad bindings, ammo counts and equipped markers share the icon’s position and scale. Classic Cross retains its existing badge sizes.
- **Wraparound** — After several laps, resetting the internal position counter preserves each item’s animation history in both directions.
- **Map diagnostics** — Normal play no longer writes the map trace to disk. Define `QUICKMENU_MAP_TRACE` when compiling to enable diagnostic logging.

**Installation** — Choose the ZIP matching your base game, [EN 9.3.2](https://github.com/HarbourMasters/Shipwright/releases/tag/9.3.2) or [CN 9.2.3-cn-rc2](https://github.com/wonderfulnx/Shipwright-CN/releases/tag/9.2.3-cn-rc2). Back up saves and settings. Extract the ZIP beside the original `soh.exe` and run the QuickMenu executable. Keep the matching `soh.o2r`. Game resources are not included.

## 简体中文

本次更新针对中英文版的**中心滚动模式**。按键重复间隔、道具选择顺序、单次滚动时长和最终停靠位置保持原样。

- **连续滚动** — 横排或竖排滚动时，整排道具共用同一个移动进度。持续推动摇杆或长按方向键时，根据相邻两次提交画面的时间差修正位置，减轻逻辑帧间隔波动引起的忽快忽慢。修正幅度有限制，滚动不会越过已选道具。
- **中心缩放** — 图标接近中心和离开中心时，缩放速度平缓变化。整个过程中，相邻道具保持设定的间距。
- **角标缩放** — C 键与十字键绑定图标、剩余数量和装备标记与道具共用同一套位置和缩放计算，减少角标在缩放时的错位和跳动。经典十字模式保留原有角标尺寸。
- **循环滚动** — 修复长按滚动多圈后，内部位置计数归位时可能丢失图标上一帧位置记录的问题，正反两个方向均已处理。
- **地牢地图日志** — 默认关闭地图绘制过程中的调试日志写入。需要排查问题时可在编译时定义 `QUICKMENU_MAP_TRACE`。

**安装方式** — 请按游戏版本下载对应的 Windows x64 压缩包。英文版适配 9.3.2，中文版适配 9.2.3-cn-rc2。备份存档和设置后，解压至原版 `soh.exe` 所在目录，保留对应版本的 `soh.o2r`，运行 QuickMenu 可执行文件。压缩包不含游戏资源。

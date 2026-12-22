# QuickMenu for Ship of Harkinian

[English](#english) | [简体中文](#简体中文)

[![Release](https://img.shields.io/github/v/release/dweix716/soh_QuickMenu)](https://github.com/dweix716/soh_QuickMenu/releases/latest) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-blue)

Quick access to items, equipment and dungeon maps in Ocarina of Time — without opening the original pause menu.

时之笛 PC 版游戏内快捷菜单：快速切换道具、装备与地牢地图。

## QuickMenu V1.0 · Latest stable release / 当前正式版

[GitHub Release / 发布页面](https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.0) · [Changelog / 更新说明](RELEASE_V1.0.md) · [Previous releases / 历史版本](https://github.com/dweix716/soh_QuickMenu/releases)

| Edition / 版本 | Required base / 对应游戏版本 | Windows x64 |
| --- | --- | --- |
| English | Dewey Charlie 9.3.2 | [Download EN](https://github.com/dweix716/soh_QuickMenu/releases/download/v1.0/soh_QuickMenu_V1.0_EN_9.3.2_Windows_x64.zip) |
| 简体中文 | Shipwright-CN 9.2.3-cn-rc2 | [下载中文版](https://github.com/dweix716/soh_QuickMenu/releases/download/v1.0/soh_QuickMenu_V1.0_CN_Windows_x64.zip) |

Keep the original game resources. Both ZIPs contain only the EXE and `BUILD_INFO.txt`.  
请沿用对应原版的游戏资源。两个压缩包均只含 EXE 和 `BUILD_INFO.txt`。

## V1.0 highlights / 更新亮点

**Center Scroll remembers both axes.** The gold circle shows the item you left on the other axis. Switch back to it or move straight to the next item. Classic Cross keeps its familiar controls.

**中心滚动现在分别记住横向和纵向的选择。** 金色圆框显示另一排上次选中的道具。换方向时可以召回它，也可以直接选下一件。经典十字模式保留原有操作。

| Current axis / 当前方向 | Recall / 召回圆框道具 | Advance / 直接选下一件 |
| --- | --- | --- |
| Horizontal / 横向 | ↑ Upper right / 右上 | ↓ Vertical / 纵向 |
| Vertical / 纵向 | ← Lower left / 左下 | → Horizontal / 横向 |

- Smoother transitions for scrolling, reversals, the selection frame and the floating circle. The configured scroll duration and repeat interval are unchanged.
- Under **Enhancements → Items → Equipment**, enable **Equipment Toggle** to remove a shield or return to the default tunic or boots with A. Use **Sword Toggle Options → Both Ages** to allow sword removal at either age.
- Fixed missing current-room highlights on remapped floors in the Fire and Water Temples.

- 改善连续滚动、快速反向、选择框和圆框的动画衔接，保留原有滚动时长和按键重复间隔。
- 在 **Enhancements → Items → Equipment** 开启 **Equipment Toggle** 后，对已装备物品再按 A 可卸盾或换回默认衣靴。将 **Sword Toggle Options** 设为 **Both Ages**，少年和成年林克都可卸剑。
- 修复火之神殿、水之神殿部分跨层区域不闪烁的问题。

## Screenshots / 实机截图

<a href="https://github.com/user-attachments/assets/71aa61bd-2681-471d-b1d2-7d589bdd9d11"><img src="https://github.com/user-attachments/assets/71aa61bd-2681-471d-b1d2-7d589bdd9d11" width="49%" alt="QuickMenu screenshot 1" /></a>
<a href="https://github.com/user-attachments/assets/4f7fa5f0-48f8-4894-b64f-a065022b5461"><img src="https://github.com/user-attachments/assets/4f7fa5f0-48f8-4894-b64f-a065022b5461" width="49%" alt="QuickMenu screenshot 2" /></a>
<a href="https://github.com/user-attachments/assets/7e1c9ed9-a560-4970-856b-6381c09180b3"><img src="https://github.com/user-attachments/assets/7e1c9ed9-a560-4970-856b-6381c09180b3" width="49%" alt="QuickMenu screenshot 3" /></a>
<a href="https://github.com/user-attachments/assets/28342d67-7b11-4eeb-9349-946ae3c8bbf2"><img src="https://github.com/user-attachments/assets/28342d67-7b11-4eeb-9349-946ae3c8bbf2" width="49%" alt="QuickMenu screenshot 4" /></a>

## English

QuickMenu is an unofficial quality-of-life modification for Ship of Harkinian. It adds a customizable in-game menu while retaining the visual style of the original game.

### Features

- Quick access to items and equipment, item assignment, quantity and equipment indicators.
- Classic Cross and Center Scroll layouts with smooth opening, closing and scrolling animations.
- Native-style dungeon maps, floor selection, Link and boss markers, and animated current-room highlighting.
- Switching between foreground items and the dungeon map, with adjustable blur, transparency, map background opacity and rear map opacity.
- Customizable controller and keyboard bindings through the native controller configuration.

### Installation

1. Install [official English Dewey Charlie 9.3.2](https://github.com/HarbourMasters/Shipwright/releases/tag/9.3.2) or [Shipwright-CN 9.2.3-cn-rc2](https://github.com/wonderfulnx/Shipwright-CN/releases/tag/9.2.3-cn-rc2) in separate folders.
2. Set up the game with your own legally acquired game resources. Back up your saves and settings.
3. Confirm that the original `soh.exe` starts. Copy only the matching QuickMenu EXE into the same folder. Keep the original executable and resources.
4. Launch QuickMenu from the game folder. Both build workflows distribute the EXE and `BUILD_INFO.txt` only. If you have an older ZIP that includes `soh.o2r`, leave that file in the ZIP.

If startup reports `soh.o2r is outdated`, check the launcher's working directory and use the original `soh.o2r` for that edition. The English and Chinese files share a name but require different game versions. This check does not require regenerating `oot.o2r` or deleting saves.

### Controls and configuration

| Default | Action |
| --- | --- |
| R3 (right stick click) | Open / close QuickMenu |
| L3 (left stick click) | Switch item / dungeon map focus while QuickMenu is open |

Since V0.9, you can navigate while returning from the map. Wait until items are in front before pressing A, C or the D-pad to equip or change bindings. Earlier presses are discarded.

- Settings: **Enhancements → Items → QuickMenu**
- Bindings: **Settings → Controls → Configure Controller → QuickMenu**

Avoid assigning the same physical button to conflicting game actions.

## 简体中文

QuickMenu 是为《塞尔达传说：时之笛》PC 移植版 Ship of Harkinian 开发的非官方功能增强 MOD，在保留原版游戏视觉风格的同时提供可自定义的游戏内快捷菜单。

### 主要功能

- 快速选择道具及装备，支持快捷键绑定、道具数量及装备状态显示。
- 经典十字与中心滚动两种布局，支持平滑的开启、关闭及滚动动画。
- 原版风格地牢地图、楼层选择、林克头像、BOSS 骷髅标记及当前房间动态高亮。
- 道具与地图前后排切换，支持背景虚化、透明度、地图黑底浓度及后排地图透明度调节。
- 通过游戏原生控制器设置自定义手柄及键盘按键。

### 安装方法

1. 安装 [Shipwright-CN 中文版 9.2.3-cn-rc2](https://github.com/wonderfulnx/Shipwright-CN/releases/tag/9.2.3-cn-rc2) 或 [英文原版 Dewey Charlie 9.3.2](https://github.com/HarbourMasters/Shipwright/releases/tag/9.3.2)。中英文版请分目录安装。
2. 使用自己合法取得的游戏资源完成游戏配置，备份存档和设置。
3. 先确认原版 `soh.exe` 可以启动，再把对应的 QuickMenu EXE 放到它旁边。保留原版 EXE 和游戏资源。
4. 直接从游戏目录启动 QuickMenu。中英文构建包均只提供 EXE 和 `BUILD_INFO.txt`。若旧版压缩包中含有 `soh.o2r`，请勿解压覆盖。

若提示 `soh.o2r is outdated`，请检查快捷方式的“起始位置”，并使用对应原版自带的 `soh.o2r`。中英文资源同名，所需游戏版本不同。此报错无需重新生成 `oot.o2r` 或删除存档。

### 默认操作与设置

| 按键 | 功能 |
| --- | --- |
| R3（右摇杆按下） | 打开 / 关闭快捷菜单 |
| L3（左摇杆按下） | 菜单开启时切换道具与地牢地图焦点 |

自 V0.9 起，从地图切回道具时可以提前移动摇杆。等道具回到前景后，再按 A、C 键或十字键装备或更改绑定。提前按下的确认键不会延后执行。

- 功能设置：Enhancements → Items → QuickMenu
- 按键设置：Settings → Controls → Configure Controller → QuickMenu

请避免与其他游戏功能重复绑定同一个物理按键。

## Build / 编译

The repository contains source patches and separate Windows build workflows for CN and EN. See [development notes](README.txt) for historical build details. Follow the installation instructions above for the released version.

## Feedback / 问题反馈

[GitHub Issues](https://github.com/dweix716/soh_QuickMenu/issues) — Please include the QuickMenu version, base-game edition, graphics backend and steps to reproduce the issue. / 请附上 MOD 版本、游戏版本、渲染后端及复现步骤。

The English build has passed initial gameplay testing; not all hardware, texture packs or configurations have been tested. / 英文版已通过初步实机测试，尚未覆盖所有硬件、材质包及配置。

## Credits / 特别感谢

- [Shipwright](https://github.com/HarbourMasters/Shipwright)
- [Shipwright-CN](https://github.com/wonderfulnx/Shipwright)
- [libultraship](https://github.com/kenix3/libultraship)
- [Torch](https://github.com/HarbourMasters/Torch)
- [Ocarina of Time Decompilation Project](https://github.com/zeldaret/oot)

## Disclaimer / 声明

QuickMenu is an unofficial fan modification, not affiliated with Nintendo or Harbour Masters. No original game ROMs are provided. Upstream code and assets remain subject to their respective rights and terms; this notice is not a grant of redistribution rights.

本项目为非官方玩家自制 MOD，与任天堂及 Harbour Masters 无官方关联，不提供原版游戏 ROM。上游代码及资源遵循各自权利与许可条款，本声明不构成再分发授权。

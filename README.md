# QuickMenu for Ship of Harkinian

[English](#english) | [简体中文](#简体中文)

[![Release v1.0](https://img.shields.io/badge/release-v1.0-blue)](https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.0) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-blue)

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

## V1.0 vs V0.9.1 · 正式版更新说明

### 1. Center Scroll / 中心滚动

Each axis remembers its last selection. When you switch axes, the previous item leaves the central diamond and appears in a gold circle pointing back at it. The circle is a shortcut to that item. Classic Cross controls are unchanged.

横排和竖排分别记住上次选中的道具。切换方向时，原来占据中心菱形框的道具会移到旁边的金色圆框里，尖角朝向中心。可以直接召回它，也可以跳过它。经典十字模式的操作保持不变。

| Current axis / 当前道具行 | Remembered item / 圆框位置 | Recall / 召回 | Skip / 跳过并切换 |
| --- | --- | --- | --- |
| Horizontal / 横向 | Upper right · 右上，竖排道具 | ↑ | ↓ Next vertical item / 竖排下一件 |
| Vertical / 纵向 | Lower left · 左下，横排道具 | ← | → Next horizontal item / 横排下一件 |

### 2. Floating item / 圆框候选道具

- The remembered icon settles near the diamond at 80% of normal candidate size. The 64-segment outline smooths the circle while keeping a sharp pointer.
- The circle expands out of the diamond with a slight stretch and retracts into it on recall. Both transitions follow the item switch duration.
- A continuous two-second drift toward the center and back runs independently. Scrolling along the active axis does not restart it.

- 圆框靠近中心菱形框，停稳后的道具图标为普通候选图标的 80%。轮廓用 64 段绘制，圆弧更平滑，同时保留指向中心的尖角。
- 切换道具行时，圆框从中心向外鼓起、轻微拉伸后展开。召回时，圆框缩回中心。出现与收回都和道具切换动画同步。
- 圆框以 2 秒为一个周期，持续小幅向中心靠近再退回。横排滚动时右上圆框继续浮动，竖排滚动时左下圆框也不会停顿或重新起步。

### 3. Scrolling and selection / 滚动与选择框

- Item movement, frame movement and resizing, and floating item transitions use intermediate render positions and scales. Continuous scrolling carries velocity forward where possible. Sudden reversals are bounded to avoid overshooting the target.
- Scroll duration and repeat interval stay the same. The interpolation tests simulate 30, 60, 90, 120, 144, 165 and 240 FPS. These are test inputs, not measured in-game frame rates.

- 优化道具滚动、选择框移动与缩放，以及圆框候选道具进出时的位置和大小变化。连续滚动时尽量承接上一段的速度，快速反向时限制位移，避免图标越过目标位置再弹回。
- 保留原有滚动时长和按键重复间隔。不同帧率共用同一套插值逻辑。测试用例模拟 30、60、90、120、144、165、240 FPS，这些数值仅代表模拟条件，不代表实机帧率。

### 4. Equipment / 装备卸载

Under **Enhancements → Items → Equipment**, enable **Equipment Toggle**. Press **A** again on equipped gear in QuickMenu. With the toggle off, confirming the same item keeps it equipped.

在 **Enhancements → Items → Equipment** 中开启 **Equipment Toggle**，然后在快捷菜单中选中已装备的物品，再按一次 **A**。关闭该选项时，再次确认会保持当前装备。

| Gear / 装备 | Result / 再次确认的效果 |
| --- | --- |
| Shield / 盾牌 | Unequip the shield / 卸下盾牌 |
| Tunic or boots / 衣服、靴子 | Return to the corresponding Kokiri gear / 换回默认绿衣或普通靴子 |
| Sword / 剑 | **Sword Toggle Options** controls who can unequip. Child only restricts removal to young Link. **Both Ages** allows either age. / 卸剑受年龄选项限制。仅儿童模式下只有少年林克可卸剑，选择 **Both Ages** 后少年和成年林克都可以卸剑。 |
| Biggoron’s Sword / 大咕隆剑 | If removal is disallowed for the current age and you own the Master Sword, switch back to it. / 当前年龄不允许卸剑时，若已拥有大师剑，则切回大师剑。 |

### 5. Dungeon maps / 地牢地图

Some rooms use a different map index when they span floors. QuickMenu now follows the native tracked room index even when the remapped value exceeds 31. This restores the current-room color pulse in affected Fire Temple and Water Temple areas.

修复火之神殿、水之神殿部分跨层区域在原版地图会变色闪烁、在快捷菜单里却始终显示为普通蓝色的问题。快捷菜单现在按原版地图追踪当前区域，跨层映射后的编号即使超过 31 也能正确处理。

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

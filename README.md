# QuickMenu for Ship of Harkinian

[English](#english) | [简体中文](#简体中文)

[![Release v1.0](https://img.shields.io/badge/release-v1.0-blue)](https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.0) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-blue)

An in-game quick menu for Ocarina of Time on PC. Quickly select items and equipment, assign shortcuts and browse dungeon maps.

《塞尔达传说：时之笛》PC 版快捷菜单 MOD，支持快速切换道具及装备、绑定快捷键和查看地牢地图。

## Downloads / 下载

| Edition / 版本 | Required game / 对应游戏版本 | Windows x64 |
| --- | --- | --- |
| English | [Dewey Charlie 9.3.2](https://github.com/HarbourMasters/Shipwright/releases/tag/9.3.2) | [Download EN](https://github.com/dweix716/soh_QuickMenu/releases/download/v1.0/soh_QuickMenu_V1.0_EN_9.3.2_Windows_x64.zip) |
| 简体中文 | [Shipwright-CN 9.2.3-cn-rc2](https://github.com/wonderfulnx/Shipwright-CN/releases/tag/9.2.3-cn-rc2) | [下载中文版](https://github.com/dweix716/soh_QuickMenu/releases/download/v1.0/soh_QuickMenu_V1.0_CN_Windows_x64.zip) |

[V1.0 Release / 正式发布](https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.0) · [Full changelog / 完整更新说明](RELEASE_V1.0.md) · [All releases / 历史版本](https://github.com/dweix716/soh_QuickMenu/releases)

## Screenshots / 实机截图

<a href="https://github.com/user-attachments/assets/71aa61bd-2681-471d-b1d2-7d589bdd9d11"><img src="https://github.com/user-attachments/assets/71aa61bd-2681-471d-b1d2-7d589bdd9d11" width="49%" alt="QuickMenu screenshot 1" /></a>
<a href="https://github.com/user-attachments/assets/4f7fa5f0-48f8-4894-b64f-a065022b5461"><img src="https://github.com/user-attachments/assets/4f7fa5f0-48f8-4894-b64f-a065022b5461" width="49%" alt="QuickMenu screenshot 2" /></a>
<a href="docs/screenshots/1.0-1.webp"><img src="docs/screenshots/1.0-1.webp" width="49%" alt="QuickMenu V1.0 screenshot 3" /></a>
<a href="https://github.com/user-attachments/assets/28342d67-7b11-4eeb-9349-946ae3c8bbf2"><img src="https://github.com/user-attachments/assets/28342d67-7b11-4eeb-9349-946ae3c8bbf2" width="49%" alt="QuickMenu screenshot 4" /></a>

## English

### Features

- Classic Cross and Center Scroll layouts with customizable icons, spacing and bindings.
- Quick item and equipment selection, shortcut assignment and quantity indicators.
- Native-style dungeon maps with floor navigation, room highlights, and adjustable opacity and background blur.

### Installation

1. Install the matching base game and configure your own game resources.
2. Back up your saves and settings. Extract the QuickMenu EXE next to the original `soh.exe`.
3. Run the QuickMenu EXE from that folder. Keep the original `soh.o2r`; neither ZIP includes O2R or ROM files. If an outdated O2R error appears, check the base version and working directory.

## 简体中文

### 主要功能

- 经典十字与中心滚动布局，支持自定义图标、间距和按键。
- 快速切换道具及装备、绑定快捷键、显示道具数量。
- 原版风格地牢地图，支持楼层切换、当前区域高亮、透明度及背景虚化调节。

### 安装

1. 安装对应版本的原版游戏，并配置自己的游戏资源。
2. 备份存档和设置，将 QuickMenu 的 EXE 解压至原版 `soh.exe` 所在目录。
3. 在该目录运行 QuickMenu EXE，保留原版 `soh.o2r`。两个压缩包均不含 O2R 或 ROM。如提示 O2R 过期，请检查原版版本及程序起始目录。

## Controls / 操作

| Default / 默认按键 | Action / 功能 |
| --- | --- |
| R3 | Open or close QuickMenu / 打开或关闭快捷菜单 |
| L3 | Switch items and dungeon map / 切换道具与地牢地图 |
| Stick / 摇杆 | Navigate / 选择道具或地图 |
| A | Confirm when items are in front / 道具回到前景后确认 |

- QuickMenu settings / 功能设置 — **Enhancements → Items → QuickMenu**
- Controller bindings / 按键设置 — **Settings → Controls → Configure Controller → QuickMenu**
- Equipment removal / 装备卸载 — **Enhancements → Items → Equipment**

## What's new in V1.0 / V1.0 更新内容

- **Axis memory / 双轴道具记忆** — Independent horizontal and vertical selection memory. Use ↑ or ← to recall the floating item, ↓ or → to select the next item on the other axis. / 横竖道具行独立记忆，向上或向左召回圆框道具，向下或向右直接切换另一轴的下一件道具。
- **Floating item / 圆框候选道具** — Smaller icon, smoother circle with a pointer, synchronized pop-out and retract animations, and continuous floating during scrolling. / 更小的图标、圆润带尖角的圆框、同步弹出与缩回动画，滚动时持续浮动。
- **Animation / 动画优化** — Smoother scrolling, frame movement and resizing, and floating-item transitions across frame rates. Timing remains unchanged. / 优化不同帧率下的滚动、选择框移动与缩放及圆框动画，改善连续滚动和反向时的衔接，保持原有速度。
- **Equipment / 装备卸载** — Follows native equipment and sword removal settings, including age restrictions. / 遵循原生剑盾卸载、衣靴复原及年龄限制设置。
- **Dungeon maps / 地牢地图** — Restored current-room color pulses in the Fire and Water Temples. / 修复火之神殿和水之神殿部分区域的当前房间闪烁。

[Full V1.0 changelog / 完整更新说明](RELEASE_V1.0.md)

## Build & feedback / 编译与反馈

- [GitHub Actions](https://github.com/dweix716/soh_QuickMenu/actions) — Separate EN and CN Windows builds / 中英文独立编译。
- [Development history / 开发记录](docs/DEVELOPMENT_HISTORY.txt)
- [GitHub Issues](https://github.com/dweix716/soh_QuickMenu/issues) — Include version, game edition, graphics backend and reproduction steps / 请附版本、游戏版本、渲染后端及复现步骤。

## Credits / 特别感谢

- [Shipwright](https://github.com/HarbourMasters/Shipwright)
- [Shipwright-CN](https://github.com/wonderfulnx/Shipwright)
- [libultraship](https://github.com/kenix3/libultraship)
- [Torch](https://github.com/HarbourMasters/Torch)
- [Ocarina of Time Decompilation Project](https://github.com/zeldaret/oot)

## Disclaimer / 声明

Unofficial fan modification. No original game ROMs are provided. Upstream code and assets remain subject to their respective rights and terms.

非官方玩家自制 MOD，不提供原版游戏 ROM。上游代码及资源遵循各自权利与许可条款。

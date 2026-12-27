# QuickMenu for Ship of Harkinian

[English](#english) | [简体中文](#简体中文)

[![Source v1.8](https://img.shields.io/badge/source-v1.8-16845b)](#controls--操作) [![Release v1.1](https://img.shields.io/badge/release-v1.1-blue)](https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.1) ![Platform](https://img.shields.io/badge/platform-Windows%20x64-blue)

An in-game quick menu for Ocarina of Time on PC. Quickly select items and equipment, assign shortcuts and browse dungeon maps.

《塞尔达传说：时之笛》PC 版快捷菜单 MOD，支持快速切换道具及装备、绑定快捷键和查看地牢地图。

**[V1.1 release notes / V1.1 更新说明](RELEASE_V1.1.md)** · [Build feature/v1.8 / 编译 feature/v1.8](https://github.com/dweix716/soh_QuickMenu/actions)

## V1.8 development branch / V1.8 开发分支

Select **feature/v1.8** in Run workflow for the [CN build](https://github.com/dweix716/soh_QuickMenu/actions/workflows/build.yml) or [EN build](https://github.com/dweix716/soh_QuickMenu/actions/workflows/build-en.yml). The downloads below are the previous stable release.

在对应的中文或英文编译工作流中选择 **feature/v1.8**。下方下载链接为上一版正式版。测试存储前请备份存档。

- **Pages / 页面** — Items open first. L2 toggles the dungeon map, R2 toggles songs, with background pages shown behind the active page and a 180 ms zoom and fade. The map is available only in eligible dungeons. / 默认道具页，地牢地图和乐谱在后方虚化，L2 与 R2 分别切换地图和乐谱，各自再次按下返回道具页，切换使用 180 ms 缩放渐变。地图仅在符合条件的地牢出现。
- **Songs / 乐谱** — Select a learned song to see the button sequence. Play follows the native playback staff and locks menu input until playback ends. / 选中已学曲目后横向显示按键。播放时跟随游戏音频进度逐个显示，结束后回到选曲。
- **Save / 存储** — B opens a frameless confirmation prompt. No or Return cancels back to the previous page. Only confirming Yes calls the game’s save routine. Disable this option to restore B to Return. / 绿键呼出无边框、无标题、无底部提示的保存确认界面。“否”或返回回到之前的页面，只有确认“是”才写入存档。关闭该功能后 B 恢复返回。
- **HUD** — Skulltulas and the total number of heart pieces use fixed positions beside rupees. The heart shows progress toward the next group of four. / 卢比右侧固定显示黄金骷髅和心之碎片累计数，心形图标显示当前组进度。可在设置关闭。

## V1.1 Windows downloads / V1.1 Windows 下载

| Edition / 版本 | Required game / 对应游戏版本 | Windows x64 |
| --- | --- | --- |
| English | [Dewey Charlie 9.3.2](https://github.com/HarbourMasters/Shipwright/releases/tag/9.3.2) | [Download EN](https://github.com/dweix716/soh_QuickMenu/releases/download/v1.1/soh_QuickMenu_V1.1_EN_9.3.2_Windows_x64.zip) |
| 简体中文 | [Shipwright-CN 9.2.3-cn-rc2](https://github.com/wonderfulnx/Shipwright-CN/releases/tag/9.2.3-cn-rc2) | [下载中文版](https://github.com/dweix716/soh_QuickMenu/releases/download/v1.1/soh_QuickMenu_V1.1_CN_Windows_x64.zip) |

[V1.1 Release / 正式发布](https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.1) · [Full changelog / 完整更新说明](RELEASE_V1.1.md) · [All releases / 历史版本](https://github.com/dweix716/soh_QuickMenu/releases)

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
| L2 | Toggle dungeon map / 切换地牢地图 |
| R2 | Toggle songs / 切换乐谱 |
| Stick / 摇杆 | Navigate / 选择道具、楼层、曲目或存储选项 |
| B | Save prompt or cancel / 存储菜单或取消 |
| A | Confirm, return from map or play / 确认、地图返回或播放 |

- QuickMenu settings / 功能设置 — **Enhancements → Items → QuickMenu**
- Controller bindings / 按键设置 — **Settings → Controls → Configure Controller → QuickMenu**

## What's new in V1.1 / V1.1 更新内容

### English

- **Center Scroll** — Items on the active axis now move together. Holding a direction uses elapsed render time to reduce uneven motion when game ticks vary in length.
- **Center zoom** — Icons ease into and out of the center size while keeping the configured gap between neighbors.
- **Item badges** — Button prompts, ammo counts and equipped markers move and scale with the icon. Classic Cross retains its existing badge sizes.
- **Wraparound** — Long scrolls in either direction keep each icon’s animation history across repeated laps.

### 简体中文

- **连续滚动** — 横排或竖排滚动时，整排道具共用同一个进度。长按方向键或持续推动摇杆时，根据渲染帧间隔修正位置，减轻游戏逻辑帧间隔波动引起的忽快忽慢。
- **中心缩放** — 道具进入选中位置时逐渐放大，离开后平滑缩小，相邻道具保持设定的间距。
- **角标缩放** — 绑定按键、剩余数量和装备标记随道具同步移动和缩放。经典十字模式保留原有角标尺寸。
- **循环滚动** — 修复连续滚动多圈后，图标可能丢失上一帧位置记录而产生跳动的问题。

[Full V1.1 notes / V1.1 完整说明](RELEASE_V1.1.md)

## What's new in V1.0 / V1.0 更新内容

### English

- **Minigame timer fix** — The countdown pauses while QuickMenu is open during a minigame.
- **Horse stamina HUD fix** — The stamina gauge is hidden while QuickMenu is open on horseback, preventing visual interference.
- **Axis memory (Scroll mode)** — Horizontal and vertical selections are remembered independently. With the horizontal row active, ↑ recalls the upper-right vertical item and ↓ advances to the next vertical item. With the vertical row active, ← recalls the lower-left horizontal item and → advances to the next horizontal item. Classic Cross controls remain unchanged.
- **Floating item** — The icon settles at 80% of normal candidate size. A 64-segment circular outline retains its pointer toward the center. Expansion and retraction follow the item-switch animation, and the bubble continues its two-second floating cycle during scrolling.
- **Animation** — Refined item scrolling, selection-frame movement and scaling, and floating-item transitions across frame rates. Continuous scrolling and rapid reversals transition more smoothly while the original timing and input-repeat interval remain unchanged.
- **Equipment** — Fixed unequipping with **Equipment Toggle** enabled. Press **A** again on equipped gear. Shields unequip, tunics and boots return to Kokiri gear, and sword removal follows **Sword Toggle Options** and age restrictions.
- **Dungeon maps** — Restored the native current-room color pulse in affected areas of the Fire and Water Temples, including multi-floor rooms.
- **Button prompts** — Fixed the green weapon and blue equipment-confirmation labels retaining gameplay prompts when QuickMenu opens.

### 简体中文

- **小游戏计时修复** — 小游戏中打开快捷菜单时，倒计时会暂停。
- **马匹体力 HUD 修复** — 骑马时打开快捷菜单会隐藏马匹体力槽，避免与菜单发生视觉错乱。
- **双轴道具记忆（滚动模式）** — 横竖道具行独立记忆。操作横排时，↑ 召回右上的竖排道具，↓ 切换至竖排下一件。操作竖排时，← 召回左下的横排道具，→ 切换至横排下一件。经典十字模式操作保持不变。
- **圆框候选道具** — 图标停稳后为普通候选图标的 80%。圆框采用 64 段轮廓，保留指向中心的尖角。展开与缩回同步道具切换动画，滚动时持续以 2 秒为周期浮动。
- **动画优化** — 优化不同帧率下的道具滚动、选择框移动与缩放及圆框过渡，改善连续滚动和快速反向时的衔接，保持原有滚动时长和按键重复间隔。
- **装备卸载** — 开启 **Equipment Toggle** 后，再次按 **A** 可卸载已装备物品。盾牌可卸下，衣服和靴子恢复为默认绿衣或普通靴子。卸剑遵循 **Sword Toggle Options** 及年龄限制。
- **地牢地图闪烁** — 修复火之神殿和水之神殿部分区域（含跨层房间）的当前房间变色闪烁。
- **绿键与蓝键提示修复** — 修复呼出快捷菜单后，绿色武器键与蓝色装备确认键的功能文字提示未更新的问题。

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

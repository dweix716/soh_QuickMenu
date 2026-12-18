# QuickMenu V0.9.1

## What's new / 更新内容

V0.9.1 is a maintenance update to V0.9.

- Hide the horse stamina (carrot) HUD and horseback archery score while QuickMenu pauses gameplay.
- Prevent native HUD timer updates, including the guarded respawn timer state, while QuickMenu pauses gameplay.
- Prevent Time Sync from advancing in-game time while QuickMenu pauses gameplay.
- Retains all V0.9 features and fixes.

V0.9.1 为 V0.9 的维护更新：

- 快捷菜单暂停游戏时隐藏骑马加速胡萝卜和骑射小游戏分数 HUD。
- 暂停期间阻止相关原版 HUD 计时器更新，包括受保护的重生计时状态。
- 暂停期间阻止 Time Sync 推进游戏时间。
- 保留 V0.9 的全部功能和修复。

## Downloads / 下载

| Edition | Required base game | ZIP |
| --- | --- | --- |
| English | [Dewey Charlie 9.3.2](https://github.com/HarbourMasters/Shipwright/releases/tag/9.3.2) | [soh_QuickMenu_V0.9.1_EN_9.3.2_Windows_x64.zip](https://github.com/dweix716/soh_QuickMenu/releases/download/v0.9.1/soh_QuickMenu_V0.9.1_EN_9.3.2_Windows_x64.zip) |
| 简体中文 | [Shipwright-CN 9.2.3-cn-rc2](https://github.com/wonderfulnx/Shipwright-CN/releases/tag/9.2.3-cn-rc2) | [soh_QuickMenu_V0.9.1_CN_Windows_x64.zip](https://github.com/dweix716/soh_QuickMenu/releases/download/v0.9.1/soh_QuickMenu_V0.9.1_CN_Windows_x64.zip) |

## Installation / 安装

Each ZIP contains only the QuickMenu EXE and BUILD_INFO.txt. No O2R files or ROMs are included. Copy the matching EXE alongside the original working soh.exe and launch it from that folder. Keep the original resources, saves and configuration; do not mix EN and CN editions. Back up saves before updating.

两个 ZIP 均仅包含对应的 QuickMenu EXE 与 BUILD_INFO.txt，不包含 O2R 文件或 ROM。将对应 EXE 放到原版 soh.exe 同目录并运行；保留原版资源、存档和设置，中英文不要混用。更新前建议备份存档。

Default controls / 默认按键：R3 opens/closes QuickMenu（打开/关闭快捷菜单）；L3 switches item/map focus（切换道具/地图）。

## Build verification / 构建验证

- Source / 编译源码：`aea83dfd6ffe9a387d58a7be976985c266500ba2`
- [English build](https://github.com/dweix716/soh_QuickMenu/actions/runs/49096110763) · [Chinese build](https://github.com/dweix716/soh_QuickMenu/actions/runs/49096126536)
- Both Windows CI builds succeeded; both archive and executable SHA-256 hashes were verified. Full gameplay/hardware regression coverage is not claimed. / 两个 Windows CI 均成功，压缩包及 EXE SHA-256 已核对；不代表所有实机配置均已完成回归测试。

[Project documentation / 项目说明](https://github.com/dweix716/soh_QuickMenu) · [Report issues / 问题反馈](https://github.com/dweix716/soh_QuickMenu/issues) · [V0.9 changelog / 上一版更新说明](https://github.com/dweix716/soh_QuickMenu/releases/tag/v0.9)

# QuickMenu V0.9

English | 简体中文

## Screenshots / 实机截图

<table>
  <tr>
    <td width="50%"><a href="https://github.com/user-attachments/assets/71aa61bd-2681-471d-b1d2-7d589bdd9d11"><img src="https://github.com/user-attachments/assets/71aa61bd-2681-471d-b1d2-7d589bdd9d11" width="100%" alt="QuickMenu screenshot 1" /></a></td>
    <td width="50%"><a href="https://github.com/user-attachments/assets/4f7fa5f0-48f8-4894-b64f-a065022b5461"><img src="https://github.com/user-attachments/assets/4f7fa5f0-48f8-4894-b64f-a065022b5461" width="100%" alt="QuickMenu screenshot 2" /></a></td>
  </tr>
  <tr>
    <td width="50%"><a href="https://github.com/user-attachments/assets/7e1c9ed9-a560-4970-856b-6381c09180b3"><img src="https://github.com/user-attachments/assets/7e1c9ed9-a560-4970-856b-6381c09180b3" width="100%" alt="QuickMenu screenshot 3" /></a></td>
    <td width="50%"><a href="https://github.com/user-attachments/assets/28342d67-7b11-4eeb-9349-946ae3c8bbf2"><img src="https://github.com/user-attachments/assets/28342d67-7b11-4eeb-9349-946ae3c8bbf2" width="100%" alt="QuickMenu screenshot 4" /></a></td>
  </tr>
</table>

## What's new

- Retains the dungeon map current-room highlighting fix from v0.8.5.8, including protection of transparent map pixels.
- Corrects dungeon chest markers: opened chests are hidden in normal dungeon rooms; all chest markers are hidden in boss rooms while the boss marker remains.
- Fixes the Classic Cross rear item snapshot so the blurred background reflects the selected item page.
- Corrects the broken Giant's Knife icon.
- Prevents QuickMenu from opening while GameInteractor's NoUI effect is active, and safely closes an open menu when the effect begins.
- Allows stick navigation while returning from the map, but ignores early equip/bind inputs until items are in the foreground.

## Downloads and installation

| Edition | Required base game | ZIP |
| --- | --- | --- |
| English | [Dewey Charlie 9.3.2](https://github.com/HarbourMasters/Shipwright/releases/tag/9.3.2) | `soh_QuickMenu_V0.9_EN_9.3.2_Windows_x64.zip` |
| 简体中文 | [Shipwright-CN 9.2.3-cn-rc2](https://github.com/wonderfulnx/Shipwright-CN/releases/tag/9.2.3-cn-rc2) | `soh_QuickMenu_V0.9_CN_Windows_x64.zip` |

Each ZIP contains only the matching QuickMenu executable and BUILD_INFO.txt. Copy the EXE alongside the original working soh.exe. Keep the original soh.o2r, game resources, saves and configuration. Do not mix English and Chinese base releases. Back up your saves before updating.

**Default controls:** R3 opens/closes QuickMenu; L3 switches item/map focus.

## V0.9 更新内容

- 保留 v0.8.5.8 的当前房间闪烁修复及透明背景索引保护。
- 修复地牢宝箱标记：普通地牢隐藏已开启的宝箱；BOSS 房间隐藏全部宝箱标记，保留 BOSS 标记。
- 修复经典十字布局的后排虚化道具缓存，使其与当前道具页保持一致。
- 修复折断的巨人刀图标。
- 修复 GameInteractor NoUI 效果期间的菜单输入与退出行为。
- 从地图切回道具时允许摇杆提前移动；道具回到前景前的装备、绑定操作会被忽略。

## 安装方法

下载对应版本，将 ZIP 内的 QuickMenu EXE 放在原版 soh.exe 同目录并启动。两种压缩包均只包含 EXE 和 BUILD_INFO.txt，不包含 soh.o2r 或 ROM。请保留对应原版资源、存档和设置，中英文版不要混用。更新前建议备份存档。

默认 R3 呼出/关闭快捷菜单，L3 切换道具与地图焦点。

## Build provenance / 构建记录

- Game code built from `1642ebd6ebfba018b4ba938cd7c8cefc3e2de3af`.
- Packaging-only source revision: `0c730e09e74d092ff8b0b1c153d9cb694d5dd0ed`.
- [EN build](https://github.com/dweix716/soh_QuickMenu/actions/runs/49072608353) · [CN build](https://github.com/dweix716/soh_QuickMenu/actions/runs/49072605616).
- Both Windows CI builds succeeded. Full hardware, texture-pack and gameplay regression coverage is not claimed.

[Report issues / 问题反馈](https://github.com/dweix716/soh_QuickMenu/issues) · [Project documentation / 项目说明](https://github.com/dweix716/soh_QuickMenu)

Unofficial fan modification. No original game ROMs are distributed. / 非官方玩家自制 MOD，不提供游戏 ROM。

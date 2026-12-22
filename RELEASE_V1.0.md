# QuickMenu V1.0

## What's new / 更新内容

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

## Windows x64

| Edition / 版本 | Required base / 对应游戏版本 | ZIP |
| --- | --- | --- |
| English | SoH Dewey Charlie 9.3.2 | `soh_QuickMenu_V1.0_EN_9.3.2_Windows_x64.zip` |
| 简体中文 | Shipwright-CN 9.2.3-cn-rc2 | `soh_QuickMenu_V1.0_CN_Windows_x64.zip` |

Download the matching ZIP under **Assets**. Copy the QuickMenu EXE next to the original `soh.exe` and launch it. Keep your original resources and saves. Press **R3** to open QuickMenu and **L3** to switch to the dungeon map.

在 **Assets** 下载对应版本的 ZIP，把 QuickMenu 的 EXE 放到原版 `soh.exe` 旁边，运行 QuickMenu 的 EXE。保留原版资源和存档。按 **R3** 打开快捷菜单，按 **L3** 切换地牢地图。

Each package contains only the EXE and `BUILD_INFO.txt`. 两个安装包均不含 O2R 或 ROM。

## SHA-256 / 压缩包校验

- EN `2efc4ead6e4ec71e788d191fbd16e5d15a8c0037f8efd74faab48a94d9927d85`
- CN `dd9860cf3a3ba93e9496a161b11999cbc8cab7e84959fbdd0d39192e7a9ed100`

[Source / 构建源码](https://github.com/dweix716/soh_QuickMenu/commit/1f8e00f272d3897e49996f13c8f0bbec4c9ded79) · [Changes since V0.9.1 / 完整变更](https://github.com/dweix716/soh_QuickMenu/compare/v0.9.1...v1.0)

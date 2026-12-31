# QuickMenu V1.0

## What's new in V1.0 / V1.0 更新内容

### Minigame timer fix / 小游戏计时修复

Opening QuickMenu during a minigame now pauses the countdown.

修复了小游戏中呼出快捷菜单后计时器仍然倒数的问题。

### Horse stamina HUD fix / 马匹体力 HUD 修复

The horse stamina gauge is hidden while QuickMenu is open on horseback, resolving the visual conflict with the menu.

修复骑马时呼出快捷菜单后马匹体力槽与菜单的视觉错乱。菜单打开期间会隐藏马匹体力槽。

### Center Scroll and axis memory / 中心滚动与双轴道具记忆

Each axis remembers its last selection. When you switch axes, the previous item leaves the central diamond and appears in a gold circle pointing back at it. The circle is a shortcut to that item. Classic Cross controls are unchanged.

横排和竖排分别记住上次选中的道具。切换方向时，原来占据中心菱形框的道具会移到旁边的金色圆框里，尖角朝向中心。可以直接召回它，也可以跳过它。经典十字模式的操作保持不变。

| Current axis / 当前道具行 | Remembered item / 圆框位置 | Recall / 召回 | Skip / 跳过并切换 |
| --- | --- | --- | --- |
| Horizontal / 横向 | Upper right · 右上，竖排道具 | ↑ | ↓ Next vertical item / 竖排下一件 |
| Vertical / 纵向 | Lower left · 左下，横排道具 | ← | → Next horizontal item / 横排下一件 |

### Floating item / 圆框候选道具

- The remembered icon settles near the diamond at 80% of normal candidate size. The 64-segment outline smooths the circle while keeping a sharp pointer.
- The circle expands out of the diamond with a slight stretch and retracts into it on recall. Both transitions follow the item switch duration.
- A continuous two-second drift toward the center and back runs independently. Scrolling along the active axis does not restart it.

- 圆框靠近中心菱形框，停稳后的道具图标为普通候选图标的 80%。轮廓用 64 段绘制，圆弧更平滑，同时保留指向中心的尖角。
- 切换道具行时，圆框从中心向外鼓起、轻微拉伸后展开。召回时，圆框缩回中心。出现与收回都和道具切换动画同步。
- 圆框以 2 秒为一个周期，持续小幅向中心靠近再退回。横排滚动时右上圆框继续浮动，竖排滚动时左下圆框也不会停顿或重新起步。

### Scrolling and selection / 滚动与选择框

- Item movement, frame movement and resizing, and floating item transitions use intermediate render positions and scales. Continuous scrolling carries velocity forward where possible. Sudden reversals are bounded to avoid overshooting the target.
- Scroll duration and repeat interval stay the same. The interpolation tests simulate 30, 60, 90, 120, 144, 165 and 240 FPS. These are test inputs, not measured in-game frame rates.

- 优化道具滚动、选择框移动与缩放，以及圆框候选道具进出时的位置和大小变化。连续滚动时尽量承接上一段的速度，快速反向时限制位移，避免图标越过目标位置再弹回。
- 保留原有滚动时长和按键重复间隔。不同帧率共用同一套插值逻辑。测试用例模拟 30、60、90、120、144、165、240 FPS，这些数值仅代表模拟条件，不代表实机帧率。

### Equipment / 装备卸载

Under **Enhancements → Items → Equipment**, enable **Equipment Toggle**. Press **A** again on equipped gear in QuickMenu. With the toggle off, confirming the same item keeps it equipped.

在 **Enhancements → Items → Equipment** 中开启 **Equipment Toggle**，然后在快捷菜单中选中已装备的物品，再按一次 **A**。关闭该选项时，再次确认会保持当前装备。

| Gear / 装备 | Result / 再次确认的效果 |
| --- | --- |
| Shield / 盾牌 | Unequip the shield / 卸下盾牌 |
| Tunic or boots / 衣服、靴子 | Return to the corresponding Kokiri gear / 换回默认绿衣或普通靴子 |
| Sword / 剑 | **Sword Toggle Options** controls who can unequip. Child only restricts removal to young Link. **Both Ages** allows either age. / 卸剑受年龄选项限制。仅儿童模式下只有少年林克可卸剑，选择 **Both Ages** 后少年和成年林克都可以卸剑。 |
| Biggoron’s Sword / 大咕隆剑 | If removal is disallowed for the current age and you own the Master Sword, switch back to it. / 当前年龄不允许卸剑时，若已拥有大师剑，则切回大师剑。 |

### Dungeon maps / 地牢地图

Some rooms use a different map index when they span floors. QuickMenu now follows the native tracked room index even when the remapped value exceeds 31. This restores the current-room color pulse in affected Fire Temple and Water Temple areas.

修复火之神殿、水之神殿部分跨层区域在原版地图会变色闪烁、在快捷菜单里却始终显示为普通蓝色的问题。快捷菜单现在按原版地图追踪当前区域，跨层映射后的编号即使超过 31 也能正确处理。

### Green and blue button prompts / 绿键与蓝键提示修复

Fixed the green weapon and blue equipment-confirmation buttons retaining their gameplay labels when QuickMenu opens. Their prompts now update to reflect the menu context.

修复呼出快捷菜单后，绿色武器键与蓝色装备确认键仍显示游戏场景功能文字的问题。提示现在会随菜单状态更新。

## Windows x64

| Edition / 版本 | Required base / 对应游戏版本 | ZIP |
| --- | --- | --- |
| English | SoH Dewey Charlie 9.3.2 | `soh_QuickMenu_V1.0_EN_9.3.2_Windows_x64.zip` |
| 简体中文 | Shipwright-CN 9.2.3-cn-rc2 | `soh_QuickMenu_V1.0_CN_Windows_x64.zip` |

Download the matching ZIP under **Assets**. Copy the QuickMenu EXE next to the original `soh.exe` and launch it. Keep your original resources and saves. Press **R3** to open QuickMenu and **L3** to switch to the dungeon map.

在 **Assets** 下载对应版本的 ZIP，把 QuickMenu 的 EXE 放到原版 `soh.exe` 旁边，运行 QuickMenu 的 EXE。保留原版资源和存档。按 **R3** 打开快捷菜单，按 **L3** 切换地牢地图。

Each package contains only the EXE and `BUILD_INFO.txt`. 两个安装包均不含 O2R 或 ROM。

## SHA-256 / 压缩包校验

- EN `eb7de50048261b0f4dd77eff96fe4e278a6ce5880ea5697b4c004b4ef1113c28`
- CN `84901ecaa72e705c8c09ff727172017b4fed6f2a4118a4382a700cc93537e983`

[Source / 构建源码](https://github.com/dweix716/soh_QuickMenu/commit/1f8e00f272d3897e49996f13c8f0bbec4c9ded79) · [Changes since V0.9.1 / 完整变更](https://github.com/dweix716/soh_QuickMenu/compare/v0.9.1...v1.0)

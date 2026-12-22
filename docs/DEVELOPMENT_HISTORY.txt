QuickMenu V1.0 — EN 9.3.2 / CN 9.2.3-cn-rc2
Official release / 正式版 https://github.com/dweix716/soh_QuickMenu/releases/tag/v1.0

连续滚动、快速反向、选择框与圆框的动画衔接更平滑，滚动时长和重复间隔保持不变。
V1.0 vs V0.9.1 · 正式版更新说明

1. Center Scroll / 中心滚动

Each axis remembers its last selection. When you switch axes, the previous item leaves the central diamond and appears in a gold circle pointing back at it. The circle is a shortcut to that item. Classic Cross controls are unchanged.

横排和竖排分别记住上次选中的道具。切换方向时，原来占据中心菱形框的道具会移到旁边的金色圆框里，尖角朝向中心。可以直接召回它，也可以跳过它。经典十字模式的操作保持不变。

| Current axis / 当前道具行 | Remembered item / 圆框位置 | Recall / 召回 | Skip / 跳过并切换 |

| Horizontal / 横向 | Upper right · 右上，竖排道具 | ↑ | ↓ Next vertical item / 竖排下一件 |
| Vertical / 纵向 | Lower left · 左下，横排道具 | ← | → Next horizontal item / 横排下一件 |

2. Floating item / 圆框候选道具

- The remembered icon settles near the diamond at 80% of normal candidate size. The 64-segment outline smooths the circle while keeping a sharp pointer.
- The circle expands out of the diamond with a slight stretch and retracts into it on recall. Both transitions follow the item switch duration.
- A continuous two-second drift toward the center and back runs independently. Scrolling along the active axis does not restart it.

- 圆框靠近中心菱形框，停稳后的道具图标为普通候选图标的 80%。轮廓用 64 段绘制，圆弧更平滑，同时保留指向中心的尖角。
- 切换道具行时，圆框从中心向外鼓起、轻微拉伸后展开。召回时，圆框缩回中心。出现与收回都和道具切换动画同步。
- 圆框以 2 秒为一个周期，持续小幅向中心靠近再退回。横排滚动时右上圆框继续浮动，竖排滚动时左下圆框也不会停顿或重新起步。

3. Scrolling and selection / 滚动与选择框

- Item movement, frame movement and resizing, and floating item transitions use intermediate render positions and scales. Continuous scrolling carries velocity forward where possible. Sudden reversals are bounded to avoid overshooting the target.
- Scroll duration and repeat interval stay the same. The interpolation tests simulate 30, 60, 90, 120, 144, 165 and 240 FPS. These are test inputs, not measured in-game frame rates.

- 优化道具滚动、选择框移动与缩放，以及圆框候选道具进出时的位置和大小变化。连续滚动时尽量承接上一段的速度，快速反向时限制位移，避免图标越过目标位置再弹回。
- 保留原有滚动时长和按键重复间隔。不同帧率共用同一套插值逻辑。测试用例模拟 30、60、90、120、144、165、240 FPS，这些数值仅代表模拟条件，不代表实机帧率。

4. Equipment / 装备卸载

Under Enhancements → Items → Equipment, enable Equipment Toggle. Press A again on equipped gear in QuickMenu. With the toggle off, confirming the same item keeps it equipped.

在 Enhancements → Items → Equipment 中开启 Equipment Toggle，然后在快捷菜单中选中已装备的物品，再按一次 A。关闭该选项时，再次确认会保持当前装备。

| Gear / 装备 | Result / 再次确认的效果 |

| Shield / 盾牌 | Unequip the shield / 卸下盾牌 |
| Tunic or boots / 衣服、靴子 | Return to the corresponding Kokiri gear / 换回默认绿衣或普通靴子 |
| Sword / 剑 | Sword Toggle Options controls who can unequip. Child only restricts removal to young Link. Both Ages allows either age. / 卸剑受年龄选项限制。仅儿童模式下只有少年林克可卸剑，选择 Both Ages 后少年和成年林克都可以卸剑。 |
| Biggoron’s Sword / 大咕隆剑 | If removal is disallowed for the current age and you own the Master Sword, switch back to it. / 当前年龄不允许卸剑时，若已拥有大师剑，则切回大师剑。 |

5. Dungeon maps / 地牢地图

Some rooms use a different map index when they span floors. QuickMenu now follows the native tracked room index even when the remapped value exceeds 31. This restores the current-room color pulse in affected Fire Temple and Water Temple areas.

修复火之神殿、水之神殿部分跨层区域在原版地图会变色闪烁、在快捷菜单里却始终显示为普通蓝色的问题。快捷菜单现在按原版地图追踪当前区域，跨层映射后的编号即使超过 31 也能正确处理。

实机检查建议
1. 横竖反复切换，测试短推、长推、快速反向、循环开关、只有一件装备及空轴。确认没有重复图标。
2. 地图进出和返回道具时检查圆框位置、缓存与同步。确认经典十字模式导航未改变。
3. 对照原生菜单测试儿童与成人的卸剑选项、盾牌和默认衣靴。
4. 对照原生地图测试火之神殿 2F、4F、5F 及水之神殿 B1、1F、2F 的当前区域。

以下为历史记录。

QuickMenu V0.9.1 — EN 9.3.2 / CN 9.2.3-cn-rc2

V0.9.1 基于 V0.9，修复快捷菜单暂停期间的骑马胡萝卜和骑射分数 HUD、相关原版 HUD 计时器及 Time Sync 更新。两版 Windows CI 均已成功，正式 ZIP 和 EXE SHA256 均已验证。
中文输出 soh_QuickMenu_V0.9.1.exe，英文输出 soh_QuickMenu_V0.9.1_EN_9.3.2.exe；两个 ZIP 均只含对应 EXE 与 BUILD_INFO.txt，不包含任何 O2R 或 ROM。安装时保留对应原版资源。
源码构建提交 aea83dfd6ffe9a387d58a7be976985c266500ba2。
正式发布：https://github.com/dweix716/soh_QuickMenu/releases/tag/v0.9.1
实机回归建议：骑马时打开菜单、骑射小游戏中打开菜单、相关计时器与 Time Sync 打开/关闭时检查暂停与恢复；保留之前版本的回归项目。CI 编译成功不等于全部实机回归完成。

以下为历史 V0.9 及更早开发记录。

QuickMenu V0.9 — EN 9.3.2 / CN 9.2.3-cn-rc2

本版基于 v0.8.5.8，保留当前房间闪烁修复。中英文构建沿用各自的上游提交和 GitHub Actions 工作流。
中文输出 soh_QuickMenu_V0.9.exe，英文输出 soh_QuickMenu_V0.9_EN_9.3.2.exe。
中英文下载包均只含对应 EXE 和 BUILD_INFO.txt。编译期间生成的 soh.o2r 留在构建目录。
安装时只复制 EXE，保留对应原版的 soh.o2r。中英文版请分目录安装。

实机回归步骤
1. 持有指南针时，在普通地牢确认已开宝箱隐藏、未开宝箱可见。进入 Boss 房间后切换楼层，应隐藏全部宝箱并保留 Boss 标记。
2. 经典十字模式下，让右侧道具滚动到下一页，向下选中衣服并停稳。快速向右再向下，按 L3，确认虚化背景右侧与刚才的道具排列一致。
3. 对比完好的巨人刀、折断的巨人刀和大鼓隆剑。菜单图标应与确认后的 B 键图标一致。
4. GameInteractor 的 NoUI 效果期间按 R3，游戏应继续运行。菜单开启时触发 NoUI 应退出菜单、恢复声音，效果结束后松开再按 R3 可重开。
5. 从地图切回时立即按住 A、C 键或启用绑定的十字键。道具进入前景前的按键应被忽略，松开再按才生效。摇杆、B 和 R3 仍可使用。

以下是历史开发记录，版本号和安装说明仅适用于各自版本。

QuickMenu v0.8.5.7 — EN 9.3.2 / CN shared source compatibility test package

适配目标：英文官方 Dewey Charlie 9.3.2 (682e2695c1e6d52cec35a6ff558f5361957fdaec)；中文版保持 9749ffb8a31b5cd61f754f3aea564192e52565c6。
不再提供英文 9.2.3 编译目标。QuickMenu 功能版本保持 v0.8.5.7。

安装：将 ZIP 内九个文件按路径覆盖到原 QuickMenu 仓库，包括 .github/workflows/ 下的两个工作流。不要创建额外的英文 9.2.3 工作流。
中文版 Actions -> Build SoH QuickMenu -> Run workflow；原 build.yml 和 build-cn.ps1 不变，保留原有增量缓存。产物 soh_QuickMenu_v0.8.5.7.exe。
英文版 Actions -> Build SoH QuickMenu EN -> Run workflow；采用官方 9.3.2 CI 的 Ninja + x64 MSVC 构建方式，锁定 Git 提交，递归检出 libultraship/Torch 子模块。工作目录 work-en-9.3.2，输出 output-en，不恢复中文缓存；英文工作流默认完整编译。产物 soh_QuickMenu_v0.8.5.7_EN_9.3.2.exe、同版本 soh.o2r、BUILD_INFO.txt（记录 EXE 与资源 SHA256、提交和游戏版本）。本地执行 build-en.ps1 需要 x64 MSVC 开发者终端、Ninja、CMake、Python、Git 和网络。

英文适配：原版 Audio_PlaySoundGeneral 已改名 Audio_PlaySfxGeneral；控制器编辑器改用 Ship::Context::GetRawInstance()。apply.py 根据上游实际源码接口调整注入文本，中文版生成的补丁保持不变。英文标题资源四种语言，中文五种；40 项英文标题纹理名称均在资源头文件中存在。quickmenu.inc、draw.inc、r3.inc 保持上一双语包逐字节不变。
9.3.2 使用 Torch 资源工具，英文脚本生成本版本 soh.o2r。测试请使用独立完整的官方 9.3.2 游戏目录，备份存档及配置，放入新 EXE 与配套 soh.o2r；若提示 ROM 资源不兼容，使用 9.3.2 原版内置提取功能和自己持有的 ROM 重新生成 oot.o2r/oot-mq.o2r。不要混用 9.2.3 或 CN 资源。

已验证：EN/CN 游戏侧各 8 个文件所有补丁锚点；中文版 8 个生成文件与上一双语版本逐字节一致；英文音效及控制器 API 注入替换；40 个英文标题纹理名称；Python 语法、两份 YAML 解析及 ZIP 完整性。未验证：libultraship 渲染器补丁锚点、Torch 资源构建、Windows 完整编译、实机输入/地图/动画与性能。上传的官方源码 ZIP 内两个子模块目录均为空，本环境无法联网 git 克隆。构建时 apply.py 仍会严格检查后端补丁锚点，遇到不匹配则停止；不跳过必需后端补丁。此包是源码适配测试版，不是已编译稳定版。
重点回归：R3/L3 与重绑定、原版和快捷地图交替及切楼层、当前房间闪烁、楼层布局、虚化、前后排及淡入淡出、DX11/OpenGL。已取消的动态虚化退出方案不恢复。

历史版本说明（以下为原有开发记录）：

QuickMenu V0.8.5.7 — compact floor column
基线 v0.8.5.6。仅调整左侧整体横坐标 mapX-52*floorScale 为 mapX-45*floorScale，即向右移动7个原版坐标单位。位置依据截图归一化估算，需实机确认。前后排共用此坐标；其余绘制、输入、闪烁、虚化、缓存与动画不变。尚未Windows编译或实机验证。
覆盖六个同名文件，沿用原build.yml。产物 soh_QuickMenu_v0.8.5.7.exe。

QuickMenu V0.8.5.6 — native floor focus and room pulse
基线 v0.8.5.5。保留该版原版楼层焦点几何、绘制顺序及原版地图注册清理。新增当前房间原版40阶段整数颜色渐变。
采用独立40组静态TLUT地址，直接更新原始CI4当前房间索引的颜色，而非复制原版可变纹理或修改原版暂停菜单状态。仅底层地图数据改变时重建调色板并使用原有缓存失效机制，闪烁阶段切换不清空全局纹理缓存。
前排地图每次逻辑绘制推进一个原版阶段；后排保持静态虚化快照，采用首阶段颜色，不新增动态虚化或帧缓冲更新。非当前楼层无闪烁。原版非CI4替代材质、实际渲染器缓存兼容性与频率需实测。
覆盖六个同名文件，沿用原build.yml。产物 soh_QuickMenu_v0.8.5.6.exe。尚未Windows编译或实机验证。

QuickMenu V0.8.5.5 — native floor focus geometry
基线：v0.8.5.4。仅修复楼层选中图标。取消后排道具动态虚化退出方案；沿用原静态缓存和退出行为。
原版参考：z_kaleido_map_PAL.c 的 KaleidoScope_DrawDungeonMap 选中顶点调整及 z_kaleido_scope_PAL.c 的原版楼层顶点/游标规则。
原版楼层图标24×16，获得楼层焦点时左/上各扩2，右/下各扩4，成为30×22；纹理仍为24×16。选框保持以未放大顶点为锚点，选中楼层后绘制，保持原版覆盖顺序。仅在前排楼层获得焦点时放大；后排和右侧道具焦点保持原尺寸。
保留原版地图纹理注册清理机制及所有现有设置、虚化、动画、输入逻辑；不增加新的渲染通道。尚未进行Windows编译及实机验证。
安装：覆盖仓库根目录六个同名文件，沿用现有 build.yml，增量编译即可。产物 soh_QuickMenu_v0.8.5.5.exe。
优先实测：楼层切换、右侧焦点、前后排、原版地图交替、罗盘骷髅和林克头像；验证无原版地图冲突。

历史说明：
QuickMenu V0.8.5.4 — native floor art and native map registration lifecycle
基线：QuickMenu_v0.8.5.3_map_fade_r3.zip（最后生成的 v0.8.5.3 源码包）。
原版参考：Shipwright-CN 9749ffb8a31b5cd61f754f3aea564192e52565c6（用户上传的原版源码）。
本次仅修改地图楼层绘制及原版地图注册生命周期；不改道具、输入、虚化、前后排动画、地图黑底/后排浓度设置、原有默认值或帧缓冲后端补丁。
1. 删除手绘矩形楼层框，移植 KaleidoScope_UpdateCursorSize 原版楼层分支的 -6/+5、19/7、16x16 四角参数及 KaleidoScope_DrawCursor 的原版纹理与混色命令。使用独立顶点及 QuickMenu alpha，不直接调用整个暂停菜单。
2. 原版楼层固定纵向步长14，不再压紧已访问楼层；原版林克头像、罗盘条件和 skullFloorIconY 数据决定骷髅位置。恢复 gDungeonMapSkullTex。楼层组整体平移缩放，保留原地图视口位置及原版相对间距，避免骷髅挤进地图。地图内标记及右侧道具不改。
3. 原版地图加载新楼层前注销上一次原版注册的混合纹理及对应缓存，避免旧指针仍绑定在资源路径；原版两条正常退出路径同样清理。QuickMenu 入口仍有防御性清理。原版加载函数继续自行注册当前纹理，快捷菜单使用独立 TLUT、选择状态、绘制顶点及既有缓存刷新逻辑。不是两个渲染器完全独立的纹理命名空间；共用只读原版资源路径，仍需实测 HD/MQ 和两地图交替切换。
4. 已检查：8个 SoH 游戏侧文件补丁锚点全部通过；14项静态一致性/源码检查通过；8个有骷髅的地牢楼层位置与原版数据一致，另外2个地牢不显示骷髅；Python语法通过。上传源码ZIP不包含 libultraship 子模块内容，无法完成该子模块锚点核对和 Windows C/C++ 编译。尚未进行实机验证，不应视作已确认修复。
5. 安装：覆盖 GitHub 仓库根目录六个同名文件，沿用原动态 build.yml，可先复用缓存（clean 不勾选）；产物 soh_QuickMenu_v0.8.5.4.exe。BUILD_INFO Revision=native-floor-art-native-map-registration-lifecycle。保存旧版本便于回退。
6. 优先实测：原版地图→切换楼层→关闭→快捷菜单；反向操作；反复交替；罗盘获得前后；不同地牢；HD、MQ、DX11/OpenGL；前排/后排地图淡入淡出、虚化和浓度设置。确认无原版地图破坏、快捷菜单贴图错误、骷髅缺失或选框异常后再认定稳定。

以下为 v0.8.5.3 及更早历史说明（历史功能描述可能已由本版修正）：
QuickMenu V0.8.5.3 — map fade r3
基线：V0.8.5.3_floor_frame_r2（保留其楼层选框、输入绑定及地图纹理修复）。
- 地图处于后层时，不再绘制尚未虚化的临时地图。确认原始快照和世界虚化缓存后立即准备地图后层缓存，不再等待道具全部到位。地图快照以完整强度绘制，后层最终显示通过缓存混合实现；不在淡入淡出中重复九点采样。
- 后层地图首次显示由实际缓存就绪时刻开始平滑淡入，通常在300ms入场参数结束时达到目标。如果缓存迟到，至少给50ms平滑淡入，宁可延后完成也不闪现清晰图。缓存失效期间不显示未经虚化的地图；正常入场完成后，换楼层或L3返回不重复执行入场淡入。
- 关闭时前层和后层都采用200ms smoothstep 淡出。前层始终保持清晰，后层始终采用已确认的虚化缓存。前层淡出不使用后层浓度；后层淡出从当前动画强度开始。保留原有道具分批出场，因此最后一个道具离场时刻可能晚于200ms，地图淡出按固定的Exit duration计算。
- 新设置 QuickMenu Rear map opacity，0–100%，步进1%，默认48%，位于 Map background opacity 下方。仅改变虚化地图后层的混合强度，0为隐藏后层地图，100为完整后层合成强度；不改变前层地图、黑底浓度或后层缓存键。由于地图缓存含场景，混合过程中场景虚化的过渡强度也可能略有变化。L3现有200ms前后层切换函数、道具进出场和内部滚动均不变；冷缓存时不再使用未虚化地图作为后备图。
- 独立 C 测试覆盖实际淡出函数、缓存不同就绪时刻、0–100%浓度、入场中途关闭，1,897,833个采样检查通过；旧道具动画、L3切换函数、原底层渲染补丁及输入辅助文件对比不变。Python语法通过。原版游戏侧补丁锚点检查运行到缺失的libultraship解释器文件处停止，因此未完成整个补丁检查或Windows编译。实际显示、DX11/OpenGL及GPU性能仍待实机验证。
- 安装：覆盖六个根目录文件，沿用原build.yml，不勾选clean。产物soh_QuickMenu_v0.8.5.3.exe，BUILD_INFO Revision=native-controls-fixed-settings-map-cache-repair-floor-frame-r2-map-fade-r3。

以下是之前版本说明：
楼层选框 r2：仅替换楼层选框可见几何，宽为按钮136%，高为150%，四角黑白实心几何不依赖原版纹理透明留白。保留原版按钮与头像、地图和右侧物品选框。绘制仍在所有楼层按钮之后。未进行Windows编译及实机显示验证。

QuickMenu V0.8.5.3 — revised stable-baseline build / floor-frame r2 (2026-12-07)
基线：V0.8.5.2（用户已通过27/30项实机测试，另外3项尚未测试）。此包替代此前包含新队列动画的 V0.8.5.3，后者作废。本版保留旧动画算法、滚动算法及 V0.8.5.2 的 OpenGL/DX11 与精确帧缓冲几何补丁。

固定参数：Entry 300ms；Exit 200ms；Stagger 40ms；Outer deceleration 65%；Blur 1；Candidates 8；Dungeon map size 110；Map X 160；Map Y 120。旧 CVar 即使还在 JSON 中也不再读取，不主动删除用户配置文件。背景浓度重新开放，默认48，范围0–100、步进与原版滑块一致；现有用户保存的 MapOpacity 优先于默认48。标题去除空括号。地牢地图开关及背景浓度位于 QuickMenu 设置区域顶部；Binding icon size 位于 Ammo size 正下方，默认值保持12。

地图楼层：复用原版 KaleidoScope_UpdateCursorSize 的楼层参数（24×16 按钮几何、14 纵向步长、四角 16×16 纹理、左上偏移 -6/+5、角间偏移19/7），统一缩放到现有地图区域。绘制全部按钮和头像、地图及标记后再绘制楼层选框；选框不被相邻按钮遮挡。不显示楼层旁的BOSS骷髅，保留林克头像、地图内BOSS/宝箱标记及原有迷宫完成标记。这里移植的是原版几何/素材，不调用整个原版暂停菜单。

地图故障：原版 KaleidoScope_LoadDungeonMap 注册的混合纹理与快捷菜单使用同一资源路径。新版本记录原版实际注册的68张候选地图中的相关资源；当快捷菜单接管地图时解除这些原版混合纹理注册并使相关缓存失效，原版下次进入时仍由其原生加载函数重新注册。切换楼层或调色板变化时在显示列表中清理纹理缓存，随后加载自己的CI4调色板，不修改原版地图缓冲区或 pauseCtx。保留原始资源名/高清材质/MQ解析路径。原版暂停菜单仍处于渲染或结束过渡状态时拒绝捕获快捷菜单快照；新会话主动使旧帧缓冲缓存失效，防止旧地图画面进入新快照。不是在每帧重建虚化，不改已验证的底层渲染算法。此修复针对已确认的资源共享风险；实际地图错误及重复标题是否完全消失仍需实测。

原生按键：使用游戏原生 ControlDeck 的两个独立自定义逻辑按键 0x01000000、0x02000000；原生控制器配置窗口（Configure Controller，Port 1）新增 QuickMenu 区域。用原生 + 按钮录入手柄、键盘及原生支持的轴/扳机等输入；同一功能可拥有多个映射。默认按用户现有原生 JSON 格式初始化 R3/L3，键盘默认未绑定；旧 QuickMenu 下拉配置不迁移。可用原生编辑/删除操作，Restore QuickMenu defaults 清除这两个功能的映射并在重启后恢复 R3/L3，不影响其他动作。重复物理键绑定时界面提示；两个快捷功能同时触发时呼出/关闭优先；快捷菜单实际处理动作时不执行该帧普通 Play_Update。仍需避免与其他原生动作共用键（原生编辑器不会强制拒绝重复；特殊状态、菜单关闭时按键仍可能执行原有游戏功能）。全新空配置首次初始化顺序及各设备实际绑定范围待实机确认，如默认未出现，请在原生配置中手动添加 R3/L3。没有继续使用 SDL 全局按键轮询。

安装：将本包六个根目录文件覆盖 GitHub 仓库对应文件，现有动态 build.yml 不用替换。建议本次使用已有缓存（clean 不勾选），apply.py 对每个目标文件验证唯一锚点并从原始备份重做补丁；不叠加旧补丁。输出 soh_QuickMenu_v0.8.5.3.exe 与 BUILD_INFO.txt，Revision=native-controls-fixed-settings-map-cache-repair-floor-frame-r2。请保留 V0.8.5.2 的源码、EXE 及配置备份，并区别旧废弃同版本号的源码包。

实际完成检查：原始 Shipwright-CN 快照中游戏侧新增及已有补丁锚点均通过；68张原版地图资源顺序与快捷菜单一致；9项固定参数无旧CVar读写；设置排序、原版楼层选框末尾绘制、原生逻辑键注册与清理路径静态核对；旧动画公式、道具内部绘制/滚动主体和已有底层帧缓冲补丁逐段对比一致。Python语法和ZIP完整性检查通过。缺失：锁定版 libultraship 完整子模块及 Windows编译环境，因此未声称完整补丁在实际子模块重新应用、完整C/C++编译、输入设备绑定或渲染修复实测通过。

重点实测：同一地牢内原版地图切换3F/2F/1F后退出，再打开快捷菜单并逐层浏览；多次交替两套地图，检查地图不重复、不变形、无双标题；地图透明度0/48/87/100；普通/MQ、HD材质开关、DX11/OpenGL；未获取地图/指南针及获取后的BOSS/宝箱；原生控制器编辑器默认键、键盘/手柄并行、解除及重绑、重启持久化、冲突提示与恢复默认；原版选框四角完整在前景；旧配置中的固定参数不再生效。其余功能按V0.8.5.2回归。

以下为 V0.8.5.2 及更早历史记录，仅用于参考：
QuickMenu V0.8.5.2 — precise framebuffer geometry
基线：用户实测通过大部分功能的 V0.8.5.1。仅处理快捷菜单背景伸缩，不改原版菜单、地图选框、音频、布局、缓存策略或 OpenGL 后端已有补丁。
原版全屏 framebuffer 绘制使用 floor/ceil 整像素扩边，16:9 时理论宽度 426.6667 变为 428，单次绘制可能产生 0.3125% 放大；缓存多次合成可能累积。不是已实测确认的唯一原因。
本版所有快捷菜单快照、缓存及九点采样统一使用 FB_QuickMenuDraw/FB_QuickMenuTap。若实际锁定的渲染库含已知唯一矩形坐标锚点与有符号16位解码路径，启用专用矩形标记，直接在解释器中将横向边界映射为 -1/+1，偏移采样只平移，不缩放；其它正常矩形不受影响。若实际源码锚点不同，自动使用对称的四分之一像素舍入（不是静默忽略错误；构建日志明确显示 fallback），不发送专用标记。纵向维持 0..240，九点权重、半径、缓存和切换淡入淡出保持不变。
构建日志：QuickMenu framebuffer geometry: exact normalized viewport 或 quarter-pixel fallback (renderer anchor differs)。请保留该行，便于判断是否走精确路径。
安装：覆盖六个根目录文件，现有 build.yml 不变，不勾选 clean，Run workflow。输出 soh_QuickMenu_v0.8.5.2.exe。保留 V0.8.5.1。
验证：原游戏源码可检查，锁定 libultraship 完整子模块仍不在本地；精确路径及回退路径仅可做独立几何/补丁片段测试，未完整 Windows 编译或实机验证。若仍伸缩，需对比虚化 0 与 2、确认构建日志路径并记录画面；不可提前保证所有视觉变化消除。

历史说明（以下旧版本安装/验证说明仅供参考）：
QuickMenu V0.8.5.1 — fixed-native-sampling-dual-rear-cache
热修复说明：V0.8.5 的 glReadBuffer(GL_BACK) 相邻行锚点在实际子模块中不匹配；本版不修改原版读取缓冲区选择，保留其他 OpenGL、虚化、选框补丁。新增失败锚点上下文和子模块提交号诊断；不静默忽略其他锚点。实际子模块完整源码及 Windows 编译仍未验证。

基线：V0.8.4 完整源码；游戏基线仍为 Shipwright-CN 9749ffb8a31b5cd61f754f3aea564192e52565c6。

本次修复：
1. 楼层选择框：由 22×14 改为 21.25×12，补偿按钮纹理底部阴影及留白，四角尺寸 5.25；右侧道具框改为 22×22。保留原生选择框纹理，地图设置尺寸仍同步缩放。实际 HD 材质的最终贴合度需要实机验证。
2. 性能：单个后层缓存改为独立地图后层/道具后层缓存，并增加共同的固定世界快照及世界虚化缓存。后层内容改变时只重建对应缓存，L3 切换本身不会使缓存失效。正常稳定时绘制一次缓存，已完成预热的切换过程最多两次全屏缓存混合。首次打开、缓存预热、楼层/道具内容变化、分辨率/MSAA/相关设置变化仍可能短时增加开销。保持全分辨率九点采样，增加显存占用。冷缓存未准备好时临时绘制淡化后层，随后自动恢复真正的虚化后层；不会为切换动画逐帧重新九点采样。
3. 背景拉伸：所有采样保持固定源图尺寸和固定目标矩形宽高，只平移采样位置；虚化强度不随前后层变化。移除地图切换时的 94%–100% 额外缩放。200ms 层切换和原版音效保留，过渡方式改为通过共同世界虚化背景淡出/淡入。
4. OpenGL：在构建时直接补丁 libultraship OpenGL 后端及 framebuffer 纹理解释器，而非禁用虚化。修正 framebuffer 纹理元数据及绑定、MSAA 拷贝判断、真实 GL framebuffer ID 恢复（保留原版读取附件选择）；隔离先前普通纹理的缓存与 HD mask 状态。所有缓存使用原版 copy 指令并等待渲染器确认再读取。确认标志表示解释器完成拷贝调用，并不等于驱动已经验证画面正确。兼容性修复尚未在 Windows/OpenGL 实机运行。
5. 保留 V0.8.4 原版音频控制 func_800F64E0、原有配置键、道具排序、装备和绑定逻辑、地图功能和存档兼容性。未修改用户游戏配置文件。

安装：将 ZIP 六个根目录文件覆盖 GitHub 仓库同名文件。已有动态版本 build.yml 不需修改。本次涉及渲染子模块，本次锚点热修复可复用缓存（clean 不勾选）；输出 soh_QuickMenu_v0.8.5.1.exe 和 BUILD_INFO.txt。保留 V0.8.4 exe。若编译失败，提供完整失败步骤日志；补丁遇到上游锚点不一致会停止，不会静默跳过。

验证范围：Python 语法检查、五个完整原游戏文件的补丁应用、两处 libultraship 文件的本地片段夹具应用（不是实际完整子模块）、七个补丁文件的重复应用和时间戳检查；真实 C 缓存函数独立模拟测试（1000稳定帧、1000切换帧、两个后层独立失效、分辨率、虚化关闭/打开、关闭重开）。并非完整游戏/渲染器编译。原游戏 ZIP 缺少 libultraship 完整子模块，线上代码可以查看但本地下载失败；GitHub Actions 将获取实际锁定的子模块并验证所有锚点。本地没有实际 Windows GPU/手柄环境，不能保证 OpenGL 灰屏、GPU 百分比、选框贴合或背景视觉效果已经完全解决。

实机验收：保留同一渲染分辨率、FPS、MSAA，虚化=2。先验证 OpenGL 正常显示背景，再测试连续 L3 切换、楼层选择、前景道具滚动及关闭/重开。对比 DX11，观察稳定与切换 GPU 占用、背景固定比例、选择框和音效。缓存预热后再对比稳定及切换占用；初次预热可能有短时峰值。

以下为历史版本说明（安装以上 V0.8.5.1 为准）：
QuickMenu V0.8.3 — inventory-slot-fix
补入右侧 SLOT_BOOMERANG（童年）及 SLOT_BOMBCHU（两年龄），沿用原版年龄判断、持有判断、绑定和弹药显示。其余 V0.8.1 行为不变。

QuickMenu V0.8.1 — frameless-map-native-cursor-menu-only-switch
基于 V0.8：取消地图外围底板、边框及右侧物品底框；原生标题和黄金蜘蛛完成标志移至地图上方两角；原生四角选择纹理，楼层图标不放大；新增 MapOpacity（0–100%，默认20%），仅影响地图底色。沿用原版 GET_GS_FLAGS 与 gAreaGsFlags 的完成判断。全部旧设置及默认值保留。L3 仅在菜单打开后切换，重新打开始终为道具层。闪烁未复现，虚化流程未改。
本版验证以实际补丁应用和静态检查为限，完整 Windows 编译及实机效果待验证。

以下为 V0.8 基线说明：
QuickMenu V0.8 — classic-scroll-dungeon-map
基线：V0.7.1 linked-scroll-range-readout / Shipwright-CN 9749ffb8a31b5cd61f754f3aea564192e52565c6。

改动：
- Classic Cross：滚动窗口独立连续时间动画，菱形框独立平滑移动；候选容量不受箭头影响；完整图标边界判断，窗口切换时边缘图标渐入渐出，过渡中可能暂时少显示一个图标。平滑时间与选择间隔继续联动。
- Center Scroll：保持 V0.7.1 的双轴、循环/非循环、装备反馈与绑定反馈。
- 童年交易槽：从 ITEM_WEIRD_EGG 到 ITEM_MASK_TRUTH（排除售罄占位符）；成年交易槽：从 ITEM_POCKET_EGG 到 ITEM_CLAIM_CHECK。只显示当前持有且符合游戏年龄条件的实际交易道具。童年左、成年右。
- Dungeon Map：复用原生十个具有楼层地图资源的地牢、对应八个 BOSS 场景的数据，世界地图及不具备原生楼层图资源的区域不显示。原生楼层纹理、语言标题、楼层按钮、林克头像、指南针/地图/BOSS钥匙、原版或 MQ 的地图标记；地图及指南针解锁条件读取当前存档。独立地图浏览状态，不改动原版暂停菜单选择状态、真实楼层或 R_MAP_TEX_INDEX。HD 纹理的调色板/替代资源效果仍需实机验证。
- 地图与道具双层：后层先合成到场景并使用原有九点 framebuffer blur，随后绘制正常 HUD 和清晰的前层。200ms 层级切换，使用原版页面切换音效。地图在背景时略微缩小及变淡，焦点切换时道具选择状态保留。地图获得焦点后禁用装备、绑定，左摇杆只操作地图。地图开关关闭或场景不支持时地图快捷键不触发地图功能。地图快捷键仅在快捷菜单已打开时切换图层；每次呼出默认道具层。
- 新增六个设置项：Dungeon map (On), Map size (80%, 40–120%), Map X (160, 110–210), Map Y (120, 85–155), open/close shortcut (R3), map layer switch (L3)。快捷键通过现有 SDL 控制器按键读取，另支持游戏映射的 Z。L/R 为肩键，Back/Select 为独立按钮；如果两个快捷键设置相同，设置回调将另一个改为不同的默认键；手动编辑配置造成相同值时，运行时禁用地图键避免双触发。自定义按键可能占用原有游戏功能，建议优先 R3/L3。
- 原有 V0.7.1 设置与配置键保留。滚动时间 2×选择间隔，显示范围 100–1000ms。地图设置独立。

验证：
- 使用本地提供的 Shipwright-CN 源码压缩包检查补丁锚点和实际应用。
- 独立 C 测试：经典滚动轨迹910组（选择间隔50–500ms、逻辑帧相位、反向与释放）；地图楼层资格、焦点过渡、场景和开关逻辑测试。不是完整游戏编译。
- 68个地图半幅纹理、50个语言标题、17个楼层纹理及3个物品纹理均核对原生头文件。
- Windows 完整编译、真实手柄、实际渲染、高清材质/MQ 和 framebuffer 层切换仍待验证。地图房间高亮采用独立 CI4 调色板，与原暂停菜单的 HD 混合纹理实现不完全相同。

安装：将本包六个文件上传到 GitHub 仓库根目录覆盖同名文件。将 现有动态版本识别 build.yml 内容替换 .github/workflows/build.yml（若已使用 V0.7.1 动态产物校验工作流，内容相同，可继续使用）。提交后使用 Run workflow 启动 main 分支的新任务，默认不勾选 clean。产物 soh_QuickMenu_v0.8.1.exe 与 BUILD_INFO.txt，工作流按实际版本自动命名并校验文件大小、SHA256 和提交号。保留 V0.7.1、原 soh.exe 与存档备份。

V0.8.3 排序调整：回旋镖紧随弹弓，炸弹鼠紧随炸弹。其他功能不变。

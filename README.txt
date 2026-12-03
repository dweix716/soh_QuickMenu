QuickMenu V0.3 developer preview / 源码测试版
基于已上传的 Shipwright-CN 9.2.3 源码及 V0.2 集成包。
将 apply.py、quickmenu.inc、draw.inc、r3.inc、build-cn.ps1、README.txt 上传覆盖 GitHub 仓库同名文件。保留现有 .github/workflows 文件。提交后从 Actions 新建运行，不要重跑旧提交。
增强菜单 Enhancements > Items > QuickMenu：候选数量 3–8，图标尺寸、间距、中心位置和尺寸、弹药位置和尺寸、透明度、摇杆重复速度。
R3 开关，左摇杆导航，B 装备，C 左下右及启用 DpadEquips 后的十字键绑定。重复绑定解除，换键清除旧槽。关闭不自动装备。初次打开中心为空，选择后同步显示，返回中心保留最后物品。候选数量受屏幕容量限制，滚动为逐格切换而非平滑动画。
保留年龄限制；右侧暂不包含瓶子、交易物品及元素箭。真实面具仅在实际持有时出现。冻结游戏更新的策略及装备状态需实机验证。SDL R3 暂使用首个已连接控制器。
已验证中文版四处源码补丁锚点并实际应用到临时副本；未进行 Windows 编译、链接、实机测试。官方版需匹配源码单独运行 apply.py --check 并编译，不保证兼容。不要覆盖原 soh.exe，先复制游戏目录并备份存档测试。
build-cn.ps1 修正 EXE 查找范围为整个工作目录。当前仍为全量编译，尚未加入缓存。现有工作流无需更改（前提是调用 build-cn.ps1 并上传 output-cn）。

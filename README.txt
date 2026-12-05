QuickMenu V0.7.1 — linked-scroll-range-readout

基于 V0.7，保留经典十字模式和中心滚动模式，以及原有装备/绑定、动画、位置记忆、循环、箭头与编译缓存机制。

新增与修改：
- Scroll repeat interval (ms) 50–500，步长5，默认125。中心滚动模式的单次动画时长自动使用该值的两倍（默认250ms，范围100–1000ms，等效步长10ms）。设置中实时显示自动计算的动画时长（只读，仅中心滚动模式可见），不再提供第二个独立滑块。连续同向输入使用独立的连续时间轨迹，重复选择不重新启动缓出动画；松开时停靠在已确认的逻辑目标。输入仍受原游戏逻辑更新频率限制，严重卡顿时不会越过已确认的选择。
- 删除独立 Smooth scroll duration、Inactive opacity、Ammo X/Y、Binding icon X/Y inset 共6项。未选中图标固定不透明度255（动画渐显/渐隐仍保留），弹药偏移0/0，绑定角标偏移0/2。旧对应配置键不再读取。
- Ammo size 默认6，仍可调；Binding icon size 仍可调。保留 Item stagger 85ms 和 Outer deceleration 65% 调节项。所有保留的设置名称标注源码默认值；用户最新 JSON 尚未提供，其余默认值沿用 V0.7，已保存的配置不会被覆盖。
- 中心滚动默认开启、循环默认关闭。循环时不显示箭头，非循环只在外侧显示箭头。经典模式保留四方向选择与自适应箭头。
- 版本号 v0.7.1，Revision=linked-scroll-range-readout。

安装：将本包六个文件上传到 GitHub 仓库根目录，覆盖同名文件；另将 build_v0.7.1.yml 内容替换 .github/workflows/build.yml。提交后使用 Run workflow 启动 main 分支的新任务，默认不勾选 clean。产物 soh_QuickMenu_v0.7.1.exe 与 BUILD_INFO.txt。保留旧 EXE 与存档备份，不覆盖 soh.exe。

构建：固定 Shipwright-CN 上游提交 9749ffb8a31b5cd61f754f3aea564192e52565c6，Windows x64 VS2022；增量缓存沿用原机制。若缓存基线不匹配可勾选 clean 重试。
验证：本地独立 C 逻辑测试、补丁锚点及应用、版本匹配、YAML 解析；未进行 Windows 完整编译和游戏实际渲染测试。

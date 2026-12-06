# 源码结构

`src/client/RuntimePlugin.cpp` 负责插件启动/停止、原生调用点适配与运行状态；`src/core/BuffSupportConfig.h` 是技能开关及内部依赖配置。

`src/client/ui/` 负责原生面板、拖放与事件队列。`src/ui/RegistrationPanelLayout.h` 定义稳定控件ID及24个可编辑槽位，`resources/BuffRegistration.xui` 提供布局和技能图标引用。UI成功操作由本地存储原子保存，施放读取已保存方案。

`src/storage/` 管理按角色保存的方案、版本与写入冲突。存档槽位编号保持稳定，已移除的界面位置不应靠重排枚举回收编号。

`src/client/inventory/` 负责姆Q式装备特征匹配、快照、属性和装备来源读取。登记缺失或无法匹配时逐槽回退到实际穿戴。

`src/client/Native*`、`Win32*`、`Buff38*` 等文件负责版本相关的身份、原生计算对象、装备事件和生命周期。部分内部名称沿用最初接入技能，当前功能由技能键和配置表选择。

技能改造保持“手动穿Buff装释放后换回输出装”的等价表现；对要求持续穿戴的原生动作沿用穿戴条件过滤。其他技能继续读取实际穿戴，已经开始的施放使用开始时的快照。

适配新客户端时应核对原生地址、指令签名、虚表和GameNative API，不应仅跳过版本检查。外部模块由使用者单独提供，本工程只使用Windows SDK和标准C++来编译。

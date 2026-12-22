# 开发依赖与来源

本项目插件源码采用 GPL-3.0-or-later。开发依赖遵循各自许可；不要将微软 SDK、编译器或整个 deps 目录作为插件发行内容。

- KenshiLib 预编译库与头文件：[KenshiLib_Examples_deps](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps)，本地提交 `b566d74bf3d74629cc2fb632a97595b8202993f1`。KenshiLib 为 GPLv3；Ogre、Boost、MyGUI 等依赖各有许可。
- 入口与最小加载方式参考 [官方 HelloWorld](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples/tree/master/HelloWorld)。空 MOD 标记来自该示例，仅用于让启动器识别插件目录。
- Visual C++ 2010 和 Windows SDK 7.1 来自[微软官方 SDK ISO 页面](https://www.microsoft.com/en-us/download/details.aspx?id=8442)，文件名 `GRMSDKX_EN_DVD.iso`。本机使用 MSI 管理提取方式展开到项目 toolchain 目录，没有运行 SDK 的整套安装程序。提取前已核对所用四个 MSI 的微软数字签名有效。
- 当前编译器版本为 `16.00.30319.01`，64 位（v100 RTM）；本轮先验证最小插件，不宣称已经完成所有 KenshiLib 接口的兼容性验证。

工具目录与编译产物被 .gitignore 排除。首次发行具有实际游戏功能的插件前，需要补齐所有随包文件的许可文本。

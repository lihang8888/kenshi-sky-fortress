# 开发依赖与来源

本项目插件源码采用 GPL-3.0-or-later。开发依赖遵循各自许可；不要将微软 SDK、编译器或整个 deps 目录作为插件发行内容。

- KenshiLib 预编译库与头文件：[KenshiLib_Examples_deps](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps)，本地提交 `b566d74bf3d74629cc2fb632a97595b8202993f1`。KenshiLib 为 GPLv3；Ogre、Boost、MyGUI 等依赖各有许可。
- 入口与最小加载方式参考 [官方 HelloWorld](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples/tree/master/HelloWorld)。空 MOD 标记来自该示例，仅用于让启动器识别插件目录。
- 平移实验的 UI 创建时机参考[官方 KillButton 示例](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples/tree/master/KillButton)；场景节点平移、位置赋值与 notifyChange 顺序参考 [LocDog47Fr 的 BuildingMover](https://github.com/LocDog47Fr/kenshi-building-mover)（GPLv3）。本实验没有直接加入其家具搜索、内存偏移或物品物理重建实现。
- Visual C++ 2010 和 Windows SDK 7.1 来自[微软官方 SDK ISO 页面](https://www.microsoft.com/en-us/download/details.aspx?id=8442)，文件名 `GRMSDKX_EN_DVD.iso`。本机使用 MSI 管理提取方式展开到项目 toolchain 目录，没有运行 SDK 的整套安装程序。提取前已核对所用四个 MSI 的微软数字签名有效。
- 当前编译器版本为 `16.00.30319.01`，64 位（v100 RTM）；本轮先验证最小插件，不宣称已经完成所有 KenshiLib 接口的兼容性验证。

工具目录与编译产物被 .gitignore 排除。首次发行具有实际游戏功能的插件前，需要补齐所有随包文件的许可文本。

0.0.5 的 build.ps1 会在 build/include 中生成 NavMesh.h 语法兼容覆盖：给依赖类型 MessageQueue<T>::Node 的四个指针声明添加 typename。不更改原依赖、类布局或引擎二进制。

0.0.8 的 Platoon.h 构建覆盖去除与 Building.h 完全重复的 BuildingDesignation 枚举，并把相对包含路径改为 kenshi/ 前缀；源文件先包含 Building.h，未改变类型、字段或二进制布局。


0.0.36 构建工具使用 [kenshi-modkit](https://github.com/LucasSKrewer/kenshi-modkit) 的 `kenshimod.py` 二进制读写器（MIT），固定提交 `ea212fef07f8de06c47b68f3952ba5c0327973ac`；来源与 SHA256 在 `deps/kenshi-modkit/UPSTREAM.json`，许可在同目录 `LICENSE`。它只在构建机读取本机原版数据并生成独立 MOD，插件运行时不依赖 Python。两条新建筑记录引用本机原版模型、材质和碰撞；发行包没有附带原版模型或贴图。MOD 包含 MIT 许可副本 `licenses/kenshi-modkit-MIT.txt`。

0.0.42 的原生碰撞适配器依据 Kenshi 自身 `UtilityT::boxTrace` 的实际调用和 PhysX 2.8.4 SDK 的声明顺序进行 ABI 核对。研究参考来自 [q4a/physx-sdk2.8.4-win](https://github.com/q4a/physx-sdk2.8.4-win)，固定提交 `ccd730fd80c75ae43710ec13192a7111c6c2f347`；引用文件及SHA256记入 `build/research/interfaces-0042/abi-reference.json`。SDK文件只保存在本机研究目录，不编译进插件，也不随MOD包分发。运行时使用本机游戏已有的PhysX／OIS／MyGUI，不重新分发这些引擎。适配器中的最小数据布局与调用代码由本项目编写。

# 第三方依赖与许可说明 / Third-Party Notices

本项目插件源码与打包脚本采用 GNU GPL-3.0-or-later 协议（完整文本见同目录 `LICENSE`）。
发行包不包含微软编译器、Windows SDK、游戏本体二进制或开发者本地调试产物。

- **KenshiLib**：预编译头文件与原生符号交互库来自 [KenshiLib_Examples_deps](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps)（提交 `b566d74bf3d74629cc2fb632a97595b8202993f1`），基于 GPLv3 协议使用；附带 Ogre、Boost、MyGUI 头文件遵循各自上游许可。
- **RE_Kenshi 插件加载规范**：插件入口 `startPlugin`、`RE_Kenshi.json` 及部分原生交互思路参考自官方示例仓库 [KenshiLib_Examples](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples) 与 [LocDog47Fr/kenshi-building-mover](https://github.com/LocDog47Fr/kenshi-building-mover)（GPLv3）。
- **kenshi-modkit**：MOD `.mod` 记录生成脚本使用了 [LucasSKrewer/kenshi-modkit](https://github.com/LucasSKrewer/kenshi-modkit)（MIT 协议，提交 `ea212fef07f8de06c47b68f3952ba5c0327973ac`），随包附带 MIT 许可副本 `licenses/kenshi-modkit-MIT.txt`。仅在构建期读取游戏原版索引以生成独立建筑记录，运行时不依赖 Python。
- **运行时环境**：插件运行于《Kenshi》游戏进程内，直接调用玩家本机已有的 Ogre / PhysX 2.8.4 / Havok / MyGUI 运行时接口，不随 MOD 重新分发上述引擎或 SDK 二进制文件。

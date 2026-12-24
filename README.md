**简体中文** | [English](README.en.md)

# Kenshi 巨型浮空基地 / Sky Fortress (`FloatingBaseMovementLab`)

![巨型浮空基地 Sky Fortress](release/steam/preview_1024.jpg)

适用于 **Steam 版《Kenshi》1.0.65（64 位）** 的**可建造、可居住、可全地形自由飞行移动空中堡垒** Mod 与 `RE_Kenshi` 原生 C++ 引擎插件。

与只能静态停泊的建筑不同，本项目内建**独立甲板寻路网**与**实时运动同步系统**：飞艇在平移、升降、转向、停泊或跨区块巡航时，船上的房屋、工作台、床铺、储物箱、炮台与探照灯都会严格随船体同步；全体船员可正常行走、上下双层楼梯、生产、休息、射击地面目标与上下舷梯，并且**无需额外指定驾驶员**。

- [Steam 创意工坊](https://steamcommunity.com/sharedfiles/filedetails/?id=3861495070) · [0.0.46.204 更新说明与旧存档注意事项](release/steam/CHANGELOG_0.0.46.204_ZH.txt)
- **GitHub 历史发行包** [**v0.0.46.189**](https://github.com/lihang8888/kenshi-sky-fortress/releases/tag/v0.0.46.189)
- **直接下载整合包**：[FloatingBaseMovementLab-0.0.46.189.zip](https://github.com/lihang8888/kenshi-sky-fortress/releases/download/v0.0.46.189/FloatingBaseMovementLab-0.0.46.189.zip)

---

## 目录

- [一、前置依赖与安装步骤](#一前置依赖与安装步骤)
- [二、包含建筑与舰载设施](#二包含建筑与舰载设施)
- [三、驾驶界面与操作指南](#三驾驶界面与操作指南)
- [四、存档、读档与排查建议](#四存档读档与排查建议)
- [五、从源码构建与打包](#五从源码构建与打包)
- [六、仓库目录结构](#六仓库目录结构)
- [七、开源协议与致谢](#七开源协议与致谢)

---

## 一、前置依赖与安装步骤

### 1. 运行环境要求

- **游戏本体**：Steam 正版《Kenshi》**1.0.65（64 位）**
- **硬性前置**：[**RE_Kenshi 0.3.5**](https://www.nexusmods.com/kenshi/mods/847)（内含 `KenshiLib 0.5.0`）
  - 本 Mod 包含原生 C++ 引擎插件（`FloatingBaseMovementLab.dll`），必须通过 `RE_Kenshi` 注入加载。请**先安装 `RE_Kenshi 0.3.5`** 并确认主菜单右下角能正常显示 RE_Kenshi 版本号。

### 2. 安装步骤

1. 从 [Releases 页面](https://github.com/lihang8888/kenshi-sky-fortress/releases/tag/v0.0.46.189) 下载 `FloatingBaseMovementLab-0.0.46.189.zip`。
2. 解压后将内部的 `FloatingBaseMovementLab/` 文件夹完整放入游戏目录的 `<Kenshi>\mods\` 下，保证目录结构如下：
   ```text
   <Kenshi>\mods\FloatingBaseMovementLab\
     ├── FloatingBaseMovementLab.dll
     ├── FloatingBaseMovementLab.mod
     ├── RE_Kenshi.json
     ├── settings.ini
     ├── buildings\SkyFortress\...
     └── ...
   ```
3. 打开《Kenshi》启动器，在 Mods 列表中勾选 **`FloatingBaseMovementLab.mod`** 并点击保存配置。
4. 启动游戏即可。`RE_Kenshi` 会自动读取目录内的 `RE_Kenshi.json` 并加载 `FloatingBaseMovementLab.dll`。

> [!IMPORTANT]
> - **切勿修改文件夹名称或 `FloatingBaseMovementLab.mod` 文件名**，所有舰载建筑记录均绑定了固定 StringID（如 `100005-FloatingBaseMovementLab.mod`）。
> - **安全软件提示**：由于插件包含原生编译 `.dll`，Windows 智能应用控制（Smart App Control）或部分杀毒软件可能触发误报拦截；若游戏内顶部没有出现飞艇控制栏，请检查杀软隔离区以及游戏根目录下的 `RE_Kenshi_log.txt`。

---

## 二、包含建筑与舰载设施

安装后在游戏建造栏的 **「浮空载具」** 分类中解锁以下全部 5 种专属建筑（当前版本保留开局科技即可建造与较低建材消耗，方便快速体验完整空艇玩法）：

| 建筑名称 | 建材消耗 | 核心规格与功能说明 |
| :--- | :--- | :--- |
| **巨型浮空基地** (`SkyFortress`) | 10 建材 | `80m × 96m` 主甲板 + 船尾下层工程平台 + 双侧通道楼梯；自动生成在占地最高地形上方 2m 处。内置 **28 处舰载专用挂点**，包括 **8 个悬挑炮台挂点**（船首、船尾各 4 个，每处平台可装两座。沿内嵌楼梯可到达船首炮位，船尾炮位位于下层工程平台）与 **20 个向下探照灯挂点**（船底斜腹 16 + 尾底 4，夜间光照随船实时移动并照亮地面）。可在甲板自由建造房屋、工作台、农田、箱子与防御建筑。 |
| **舷梯绞盘台** (`GangwayWinch`) | 2 建材 | 可建在甲板边缘或气囊旁。飞艇停泊后点击「放下舷梯」会展开 54° 伸缩舷梯并自动桥接甲板与地面寻路网，让己方角色与外部 NPC 自由上下船；起飞时会自动收起。 |
| **舰载轮机动力舱** (`PowerCore`) | 6 建材 | 500 燃料大容量，持续输出 **5000 电力**；自带旋转飞轮、活塞连杆与蒸汽排空动态特效。 |
| **舰载主电容阵列** (`BatteryBay`) | 6 建材 | **12000 储电**、**4000 输出**，免人员值守。 |
| **舰载储水抽水站** (`WaterPump`) | 6 建材 | **1000 储水**；高空飞行时自动集雨补充水量，在地面或水域上方系泊停驻时自动放下软管抽水补满。 |

---

## 三、驾驶界面与操作指南

### 1. 快捷键（支持自定义）

可在 `mods\FloatingBaseMovementLab\settings.ini` 的 `[Hotkeys]` 段修改默认按键（支持 `Ctrl+`、`Shift+`、`Alt+` 组合键）：

| 默认快捷键 | 配置项 | 作用 |
| :--- | :--- | :--- |
| **`G`** | `ToggleDrive` | 接入当前已停靠/悬停的自有飞艇，并在 **【飞艇指令模式】** 与 **【队伍指令模式】** 之间切换。 |
| **`Ctrl + G`** | `FocusShip` | 将镜头立即拉回飞艇中心（不会传送角色）。 |

### 2. 顶部常驻驾驶栏

接入飞艇后屏幕上方会显示紧凑控制栏，采用 **4 栏固定宽度仪表盘**，避免文字抖动或遮挡高度：

- **模式切换按钮**：切换 `操控飞艇` / `队伍指令`（接管飞艇模式时，右键场景/地图指挥船只；队伍模式时，右键保留原版队伍交互）。
- **实时遥测 4 栏显示**：
  1. **航速 / 停驻状态**（原生 `mph` 单位，与角色面板速度同口径，如 `8.9mph` / 倒挡 `-4.5mph`；开启停驻发电时显示 `供电` 或 `锁定`）
  2. **航向**（`000°`～`359°`，正北/+Z 为 `000°`）
  3. **升降趋势固定箭头**（上升 `↑`、下降 `↓`、平飞 `—`，固定占位不挤占右侧宽度）
  4. **船底离地高度**（单位 `m`，并根据净空自动切换安全绿 / 警戒黄 / 危险红配色）
- **控制按钮**：
  - **升空 / 降落**：停泊态点击「升空」会自动先收回舷梯或退出停驻发电再起飞；空中点击「降落」会自动探测下方地形并平滑落地，8 条锚定支腿至少 3 条跨前后左右触地即判定稳固停泊；停泊后该栏位自动切换为「放下 / 收回舷梯」。
  - **航速下拉选档**：提供 **慢速 `4.5 mph`** / **巡航 `8.9 mph`** / **全速 `16.8 mph`** 三档（分别对应每游戏秒 `20 / 40 / 75` 游戏单位）。
  - **高度下拉选档**：提供 **低空 `30m`** / **中空 `55m`** / **高空 `90m`**（停泊时为低/中/高系泊高度）及 **`-5m` / `+5m`** 快捷微调。
  - **刹车 / 镜头 / 回中**：随时平滑减速刹停、切换镜头模式（自由镜头 / 活动跟随 / 固定尾随）及视角回中。

### 3. 航点飞行与 3D 信标

- 切入 **【飞艇指令模式】** 后，**右键点击 3D 世界地面或大地图** 即可下达航点（大地图上 `◆` 为飞艇当前位置，`◇` 为目标航点）。
- 3D 场景目标点会贴合地形/水面表面生成一个带竖直高空光柱的 **3D 地面信标**，飞近 8m 自动渐隐；航行中随时再次右键可无缝改道，短距离倒车会自动挂倒挡接近。

### 4. 展开驾驶面板（`更多 ▾`）

- **左侧四向微调舵 + 刹车**：支持鼠标长按微调，也支持在接管飞艇状态下用键盘 **`W` / `S`（前进/倒挡）、`A` / `D`（转向，倒挡遵循现实汽车直觉转向）、`Shift` / `Ctrl`（升空/下降）** 手动驾驶。
- **右侧功能区**：
  - **随地（地形随动）**：巡航时自动提前采样前方山体与山谷，保持安全净空爬坡或缓降，必要时主动降速防撞。
  - **停驻发电**：降落系泊后开启，将舰体四台大型侧旋翼切换至迎风发电姿态，提供最高 **2000 电力**（启动后锁定航行，点「升空」会自动退出并起飞）。
  - **拔高脱困 / 船员脱困**：遇到极端峡谷地形或少数乘员掉落船底时一键脱困。
  - **精确离地高度输入**：直接输入目标米数并点「执行高度」。
  - **视角锁高 / 重置镜头 / 多船切换 / 重建导航 / 退出操控 / 诊断 / 拆解**：
    - 在甲板上**新建、建造完成或拆除房屋/设施**后，可点击 **「重建导航」** 刷新独立甲板可行走网格；
    - 点击 **「诊断」** 可打开独立滚动窗口 **【船体状态与异常诊断】**（异常时折叠态自动提示 `⚠`，不影响日常视线），查看缺楼明细、未接入碰撞的装饰件或导航采样缺口，并内置开发者调试窗口开关。

---

## 四、存档、读档与排查建议

> [!WARNING]
> **载入含有飞艇的存档时，切勿勾选「重置小队位置（Reset Squad Positions）」！**
> 读档进入世界后请让游戏以 1 倍速运行数秒，等待甲板导航同步与乘员位置自动恢复完成后再操作起飞或移动。

- **跨区块读档保护**：当飞艇恰好停在多个地图区块（Zone）交界处保存时，插件会提前扫描对应区块存档、统一接管 `mounted` 与 `isInsideBuilding` 句柄重映射，并覆盖未完工蓝图与晚到区块自动对账。
- **自动日志与安全备份**：
  - 运行日志写入插件同目录的 `movement-check.txt`（超过 8 MB 自动轮转为 `movement-check.prev.txt`）；
  - 读档检测到异常时会在 `deck-recovery/` 目录自动保留原始区块快照以防损档；
  - `settings.ini` 默认配置 `Diagnostics=0`（只展示正常驾驶面板）。

---

## 五、从源码构建与打包

编译原生插件需要以下本地环境（因版权与体积限制，仓库不包含专有编译工具链与第三方二进制库，请置于受 `.gitignore` 屏蔽的 `toolchain/` 与 `deps/` 目录）：

- **编译器与 SDK**：Visual Studio 2010（`v100`）x64 工具链 + Windows SDK 7.1
- **依赖库**：匹配 Steam 1.0.65 ABI 的 `KenshiLib`、`OgreMain_x64`、`MyGUIEngine_x64`、`Boost 1.60.0` 及 `PhysX 2.8.4` 头文件
- **辅助脚本环境**：Python 3（用于 `.mod` 记录构建与发行包校验）

```powershell
# 编译 FloatingBaseMovementLab.dll 并执行全部离线 C++ 单元测试
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Target MovementLab -RunTests

# 校验 .mod 二进制记录，输出纯净发行目录 release/FloatingBaseMovementLab/ 与分发压缩包
powershell -ExecutionPolicy Bypass -File .\build\stage_steam_release.ps1 -Mode Stage
```

---

## 六、仓库目录结构

- [`src/`](src/) — 原生 C++ 插件主源码、Kenshi 引擎函数 Detour Hook、独立甲板导航桥接、驾驶 HUD 与物理跟随算法
- [`tests/`](tests/) — 离线 C++ 单元测试、回归测试套件及二进制 `.zone` / 存档测试夹具
- [`mod/FloatingBaseMovementLab/`](mod/FloatingBaseMovementLab/) — `.mod` 数据文件、船体与设施 `.mesh`/`.dds`/`_COL.xml` 模型资产、配置与随包说明
- [`build/`](build/) — 程序化船壳/甲板/设施网格生成脚本、`.mod` 构建器（`build_vehicle_records.py`）、封面渲染脚本与发行打包脚本（`stage_steam_release.ps1`）
- [`release/steam/`](release/steam/) — Steam 创意工坊封面图、商店页 BBCode 文案、安全上传指南与文件清单
- [`docs/`](docs/) — 引擎机制调研记录、开发设计方案与阶段验证笔记

---

## 七、开源协议与致谢

- 本插件源码与构建脚本采用 [**GNU GPL-3.0-or-later**](LICENSE) 开源协议发布。
- 本项目构建与链接依赖 [**KenshiLib**](https://github.com/BFrizzleFoShizzle/KenshiLib)（`GPLv3`）、[**RE_Kenshi**](https://github.com/BFrizzleFoShizzle/RE_Kenshi) 与 [**kenshi-modkit**](mod/FloatingBaseMovementLab/licenses/kenshi-modkit-MIT.txt)（`MIT`）。
- 完整第三方开源许可与署名声明请参阅 [`THIRD_PARTY.md`](THIRD_PARTY.md)。

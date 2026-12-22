# Steam 创意工坊商店页文案 / Steam Workshop Copy

> 注意：**请勿修改本地文件夹名与 `.mod` 文件名**（必须保留 `FloatingBaseMovementLab`），但在 FCS 的 Steam Workshop 界面中，**展示标题（Title）可以自由使用下面的中英文正式标题**。

---

## 一、推荐基础设置（FCS 上传表单）

- **标题（Title）建议**：
  - `[RE_Kenshi] 巨型浮空基地 / Sky Fortress Airship`
  - 或：`Sky Fortress - Drivable Airship Base / 巨型浮空基地 [RE_Kenshi]`
- **标签（Tags）建议**：勾选 `Buildings`、`Gameplay`
- **预览封面（Preview Image）**：选择本目录下的 [`preview_1024.jpg`](preview_1024.jpg)（`1024×1024` 像素 JPEG，约 198 KB；如你另行截取了游戏内带建筑、探照灯或悬崖停泊实拍图，也可直接替换，保持正方形 `.jpg` 且小于 `1 MB` 即可）
- **可见性建议**：首次上传建议先设为 `Hidden` 或 `Friends-Only`，在取消勾选本地 `mods\FloatingBaseMovementLab` 后通过自己订阅创意工坊做一次实测验证，确认无误再切换为 `Public`。

---

## 二、中文商店简介（直接复制到 Steam 描述栏）

```bbcode
[h1]【巨型浮空基地 / Sky Fortress】可建造、可居住、可全地形自由飞行的移动空中堡垒[/h1]

[b][color=#ff5555]★ 重要前置要求（必看）★[/color][/b]
本 Mod 包含原生 C++ 引擎插件（[code]FloatingBaseMovementLab.dll[/code]），[b]必须依赖 RE_Kenshi 才能生效[/b]。Steam 创意工坊无法自动安装 RE_Kenshi，请在订阅后务必先安装前置：
[list]
[*][b]游戏版本[/b]：Steam 版 《Kenshi》 1.0.65（64 位）
[*][b]硬性前置[/b]：[b]RE_Kenshi 0.3.5[/b]（需从 Nexus Mods 或 GitHub 手动安装；内含 KenshiLib 0.5.0）
[*][b]安装方式[/b]：装好 RE_Kenshi 后，订阅本 Mod 并在启动器勾选 [code]FloatingBaseMovementLab.mod[/code] 即可。RE_Kenshi 会自动读取目录内的 [code]RE_Kenshi.json[/code] 加载插件，[b]切勿重命名 Mod 文件夹或 .mod 文件[/b]。
[*][b]安全软件提示[/b]：因含原生 [code].dll[/code] 插件，Windows 智能应用控制（Smart App Control）或部分杀毒软件可能触发误报拦截；如未生效请检查杀软隔离区或游戏目录 [code]RE_Kenshi_log.txt[/code]。
[/list]

[h1]核心特性[/h1]
[list]
[*][b]真正的空中移动基地[/b]：建造类别 [b]「浮空载具」[/b] 下的 [b]巨型浮空基地[/b]（80m × 96m 纯平甲板 + 船尾下层工程平台 + 双侧通道楼梯），可在上面自由建造房屋、工作台、储物箱、农田与防御炮台。
[*][b]独立甲板导航与随船生活[/b]：内建独立甲板寻路系统。航行、升降或原地转向时，船上队员可正常走动、上下楼梯、操作工作台、睡觉与战斗，无需额外指定驾驶员（全员也可随时离船）。
[*][b]42 处专用舰载挂点[/b]：船体周圈配备 [b]22 个外缘炮台挂点[/b]（主甲板 18 + 尾平台 4，具备向下射界）与 [b]20 个向下探照灯挂点[/b]（船底斜腹 16 + 尾底 4，夜间探照灯光照随船实时移动并照亮下方地面）。
[*][b]全套舰载专属设施[/b]：
  [list]
  [*][b]舷梯绞盘台[/b]：停泊后放下 / 收回 54° 伸缩舷梯，自动连接甲板与地面寻路，支持己方队员与 NPC 自由登船 / 下船。
  [*][b]舰载轮机动力舱[/b]：500 燃料大容量，持续输出 5000 电力，带飞轮、活塞与蒸汽效果。
  [*][b]舰载主电容阵列[/b]：储电 12000、输出 4000，无需人员值守。
  [*][b]舰载储水抽水站[/b]：储水 1000，飞行途中自动集雨，系泊地面/水面时放下软管自动抽水补满。
  [/list]
[*][b]多方式直观驾驶[/b]：顶部驾驶栏（固定分栏实时显示 mph 航速、航向、[code]↑/↓/—[/code] 升降趋势箭头与离地高度）+ 展开面板；支持大地图 / 3D 场景右键航点飞行（含地面 3D 信标指示）、3 档巡航速度下拉选档（4.5 / 8.9 / 16.8 mph，与原版人物同口径）、3 档高度与地形随动、键盘 WASD 接管手动舵与四向微调、8 支腿自动着陆、停泊侧旋翼迎风发电（最高 2000 电力）、独立船体异常诊断窗及多船切换。
[/list]

[h1]基础操作指南[/h1]
[list]
[*][b]接入与切换模式[/b]：按 [code]G[/code]（或点击顶部 [code]接管飞艇[/code]）在【飞艇指令模式】与【队伍指令模式】之间切换。按 [code]Ctrl+G[/code] 将镜头快速拉回飞艇（可在 Mod 目录 [code]settings.ini[/code] 自定义快捷键）。
[*][b]航点飞行[/b]：在飞艇指令模式下，右键点击 3D 场景或大地图设置目标点，地图上 [code]◆[/code] 为当前飞艇位置，[code]◇[/code] 为目标航点；升空前需先收回舷梯。
[*][b]手动操控与微调[/b]：展开控制面板（[code]更多 ▾[/code]）可使用左侧四向微调按钮或键盘 [code]W/S[/code]（前进/倒挡）、[code]A/D[/code]（转向，倒挡按汽车直觉方向）、[code]Shift/Ctrl[/code]（升/降）。
[*][b]停泊与发电[/b]：点击 [code]降落[/code] 自动探测地形并着陆；停泊稳固后可在面板开启 [code]停驻发电[/code] 利用船侧旋翼发电。
[/list]

[h1]读档、建造与注意事项[/h1]
[list]
[*][b]读档切勿勾选「重置小队位置（Reset Squad Positions）」[/b]！读档后请等待数秒，待甲板导航同步和船员位置恢复完成后再起飞。
[*][b]当前版本造价设置[/b]：为方便玩家快速搭建与体验完整功能，当前版本保留开局科技即可建造且较低建材消耗。
[*][b]舰上增改建筑后[/b]：如需立即刷新行走网格，可在展开面板点击 [code]重建导航[/code]。
[*][b]运行日志与恢复备份[/b]：插件会在 Mod 目录写入轻量运行日志 [code]movement-check.txt[/code]（满 8 MB 自动轮转）及 [code]deck-recovery/[/code] 安全恢复快照。
[/list]

[h1]开源协议与源码 / Open Source License[/h1]
本插件源码基于 [b]GNU GPL-3.0-or-later[/b] 开源（附随包 [code]LICENSE[/code] 与 [code]THIRD_PARTY.md[/code]）。
对应版本源码地址：https://github.com/lihang8888/kenshi-sky-fortress
```

---

## 三、English Store Description (Paste below or alongside Chinese)

```bbcode
[h1]Sky Fortress (FloatingBaseMovementLab) — Drivable Mobile Airship Base[/h1]

[b][color=#ff5555]★ HARD REQUIREMENTS — READ BEFORE SUBSCRIBING ★[/color][/b]
This mod includes a native C++ engine plugin ([code]FloatingBaseMovementLab.dll[/code]) loaded through [b]RE_Kenshi[/b]. Steam Workshop cannot bundle RE_Kenshi automatically:
[list]
[*][b]Game Version[/b]: Steam Kenshi 1.0.65 (64-bit) ONLY.
[*][b]Required Framework[/b]: [b]RE_Kenshi 0.3.5[/b] (with KenshiLib 0.5.0), installed manually from Nexus Mods or GitHub.
[*][b]Important[/b]: Do NOT rename the mod folder or [code]FloatingBaseMovementLab.mod[/code] — building StringIDs depend on the exact filename.
[*][b]Antivirus / Smart App Control Note[/b]: Native [code].dll[/code] plugins may trigger false positives in Windows Smart App Control or antivirus software. Whitelist/check [code]RE_Kenshi_log.txt[/code] if the plugin HUD does not appear in-game.
[/list]

[h1]Main Features[/h1]
[list]
[*][b]True Mobile Airship Base[/b]: Build the [b]Sky Fortress[/b] (80m x 96m flat main deck + lower stern gallery + twin stairs, found under build category [b]浮空载具[/b]) and place houses, workbenches, beds, storage, and turrets right on deck.
[*][b]Live On-Deck Crew & Stairs[/b]: Powered by an independent synchronized deck navmesh. Crew walk, climb/descend building stairs, work, sleep, and fight seamlessly while the ship is flying, turning, climbing, or moored. No dedicated pilot is needed.
[*][b]42 Hull Mounts[/b]: 22 edge-flush turret mounts (clear downward firing arc) and 20 downward hull/belly searchlight mounts (light beams move and rotate dynamically with the ship at night).
[*][b]Ship Facilities[/b]: Retractable 54° Boarding Gangway Winch (connects deck & ground navmesh for crew/NPCs), Turbine Power Core (500 fuel, 5000 power), Maintenance-free Battery Bay (12000 storage / 4000 output), and Water Pump & Tank (collects rain in flight, drops hoses when moored).
[*][b]Intuitive Flight Controls[/b]: Fixed-column bridge bar (mph speed, heading, fixed-slot [code]↑/↓/—[/code] climb/descend indicator, ground clearance), right-click 3D world or map waypoint flight (with 3D ground beacon), 3-tier speed dropdown (4.5 / 8.9 / 16.8 mph, matching Kenshi's native mph scale), altitude presets (30m/55m/90m + ±5m trim) with terrain following, 4-way fine-control D-pad, keyboard manual helm (W/S/A/D/Shift/Ctrl), 8-leg automatic landing, moored wind-rotor power generation (up to 2000 power), dedicated ship diagnostics window, and multi-ship switching.
[/list]

[h1]Quick Controls[/h1]
[list]
[*][b]G[/b] (customizable in [code]settings.ini[/code]): Attach to your ship & toggle Ship Command Mode vs. Squad Command Mode.
[*][b]Ctrl+G[/b]: Center camera on the bound airship.
[*][b]Ship Mode[/b]: Right-click 3D world or Map (`◆` ship, `◇` waypoint) to fly. Retract gangway before takeoff.
[*][b]Save/Load Rule[/b]: NEVER check "Reset Squad Positions" when loading saves with an airship; wait a few seconds after load for deck navigation recovery to finish.
[/list]

[h1]License & Source[/h1]
Licensed under [b]GNU GPL-3.0-or-later[/b] (see [code]LICENSE[/code] and [code]THIRD_PARTY.md[/code]).
Source repository: https://github.com/lihang8888/kenshi-sky-fortress
```

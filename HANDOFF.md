# Kenshi 浮空基地开发交接

2026-12-14 15:38（北京时间） · Steam 1.0.65 x64 · FloatingBaseMovementLab 0.0.46.36

**接手先保护 15:13 的玩家进度，再查原生读档为什么没有返回。** 同一个插件已成功载入对照档并完成六人恢复。两份较新的修复档都没有记录原生读档返回，根因仍未确认。

> **同名存档警告**　游戏存档目录里的 `SkyFortress_Rescue_4637` 已被玩家在 15:13 保存的新进度替换。工作区 `build/SkyFortress_Rescue_4637` 仍是 15:02 载入未返回的旧副本。不要用后者覆盖前者。4637 是档名尾号，插件仍是 0.0.46.36。

继续开发前先读 [AGENTS.md](AGENTS.md) 和 [载具驾驶整体计划](docs/载具驾驶整体计划.md)。用户亲自完成游戏内测试，不启动或操作游戏及桌面 UI。可以检查源码和日志、构建及备份。安装前确认游戏已关闭。后续需求和阶段结果同步回主计划。

## 1. 先分清存档

游戏存档位于 `%LOCALAPPDATA%\kenshi\save`。下表链接指向工作区留存的副本。时间均为 12 月 14 日北京时间，插件日志以 UTC 记时，需加 8 小时。

| 档名与时间 | 来源和用途 | 已知结果 |
|---|---|---|
| [Rescue_4637，15:13 玩家进度](./build/backups/MovementLab-0.0.46.36-handoff-20261214-1536/SkyFortress_Rescue_4637) | 从 Control_4635 进入，飞行、停驻并开启发电后另存。54 个文件 | 保存完成，副本与当前游戏目录逐文件哈希一致。未见保存后再次读入的记录 |
| [Control_4635，15:04 对照档](./build/SkyFortress_Rescue_4635) | 完整档名 `SkyFortress_Control_4635`，复制自 14:03 曾成功进入的早期版本，56 个文件 | 当前插件下成功载入，适合复现对照。此档进度早于最新档 |
| [Rescue_4637，15:02 旧副本](./build/SkyFortress_Rescue_4637) | 由 14:07 原档整体向 X 负方向平移 1280，归入 31.37，改为选中队员，49 个文件 | 原生载入未记录返回。离线测试中的 4637 指这份 |
| [Rescue_4636，14:51 失败副本](./build/SkyFortress_Rescue_4636) | 由 14:07 原档拆为 31.37 和 32.37，50 个文件 | 原生载入未记录返回。[当时日志](./build/backups/MovementLab-0.0.46.36-load-20261214-1454) |
| [Rescue_4635，14:07 玩家原档](./build/backups/MovementLab-0.0.46.35-gangway-20261214-1414/SkyFortress_Rescue_4635) | 两份失败副本的共同来源，48 个文件 | 与游戏目录同名原档核对一致。与 Control_4635 内容不同 |

快速辨别两份 4637 可用 `Get-FileHash` 查看各自的 `quick.save`。15:13 玩家档的 SHA256 以 `73D9CEF2EDA80175` 开头，15:02 旧副本以 `8FE6AD2BF5D42955` 开头。历史 [部署清单](build/MovementLab/release/deployment.json) 中的 `rescueSlot` 只记录路径，`rescueSource` 只适用于当时发布的修复档。

## 2. 载入停滞的证据

以下行号对应交接时封存的 [movement-check.txt](./build/backups/MovementLab-0.0.46.36-handoff-20261214-1536/movement-check.txt)、[save.log](./build/backups/MovementLab-0.0.46.36-handoff-20261214-1536/save.log) 和 [kenshi_info.log](./build/backups/MovementLab-0.0.46.36-handoff-20261214-1536/kenshi_info.log)。后续启动会改变游戏目录里的日志。

| 时间 | 现场证据 | 能确认的范围 |
|---|---|---|
| 14:51:09、15:02:43 | 插件日志 244019–244020、244098–244099 行，均到 `DECK_LOAD_NATIVE_BEGIN reset=0 prefetched=1` | 两次都未见配对的 `DECK_LOAD_NATIVE_END`。尚未进入返回后的恢复队列。单区域副本同样复现，不能把跨区拆分当成唯一原因 |
| 15:04:38–49 | 244177–244181、244240–244243、244378 行，对照档 `result=0 elapsedMs=859`，`passengers=6 skipped=0 unloaded=0 timedOut=0`，随后 `VEHICLE_REMOTE_READY` | 对照档恢复成功。另有 `samples=23 missing=2`，需单独核对甲板可达性 |
| 15:07–15:12 | 两次 `VEHICLE_SKY_MOORED` 分别接地 5、7 条支腿。三次 `VEHICLE_GANGWAY_DEPLOY`，多次 `VEHICLE_GANGWAY_QUEUE_DONE` | 停驻与舷梯逻辑执行过。队列结束不能证明每个角色都顺利走完 |
| 15:13:08–13 | save.log 2746、2838 行；插件日志 250224、250235–250236、250283 行记录发电保存、5/5 室内关联、区域提交和额定供电 1000 | 保存完成。额定值不能证明实际发电量，保存后同一局的恢复也不能代替重新读档 |

### 最新进度的独立风险

15:13 的 [插件状态文件](./build/backups/MovementLab-0.0.46.36-handoff-20261214-1536/SkyFortress_Rescue_4637/floating-base-movement-lab.state) 记录平台 `48525-zone25.34-INGAME`，位置约为 `(-20997.91, 690.25, 30489.49)`。有 6 名乘员、29 个导航采样点、两栋房屋、5 张床，保存了 `MOORED`、`STATION`、`REMOTE` 和 `DRIVE 75 200 1 1 0 0 0`。

- 解析原生数据确认，平台、7 个附属实例及 6 名乘员按水平坐标都落在 **27.38**。建筑数据仍写入 **30.37**，插件 `HOME 30 37`，容器为 2399，`quick.save` 的区域表未登记 27.38。运行时空间网格和原生保存归属需要分开追踪。
- `kenshi_info.log` 提示 23.35 和 29.37 是额外区域文件。两份文件的建筑清单为空，成功对照档也出现过 23.35 警告。保留原文件，尚无证据证明警告导致卡死。
- 这份新进度产生于两次载入失败之后。上述差异是下一次读档的风险，不能反推前两次卡死的原因。

## 3. 下一步排查顺序

1. **用已封存的材料比对。** 保持插件版本一致，比较成功的 Control_4635 与两份失败副本的 `quick.save`、区域索引、城镇登记、选中对象及队伍引用。两份失败副本都来自 14:07 原档，也都把旧 `PILOT` 改成了 `REMOTE`。对照档保留 `PILOT`。一次只变一个因素，候选档另起新名。
2. **定位原生调用期间的停点。** 从 [LoadGameHook](src/FloatingBaseMovementLab.cpp#L5675) 的 `g_loadGameOriginal` 前后追踪。若要补日志，优先在 [ResetHook](src/FloatingBaseMovementLab.cpp#L6827)、[房屋恢复](src/DeckRoomLoadRuntime.inc) 和 [原生建筑创建回调](src/VehicleLevelRuntime.inc) 留下成对的进入、退出、线程和耗时记录。避免在回调内重入游戏存档文件系统。现有日志不足以区分原生等待、回调阻塞或数据问题。
3. **按返回结果分流。** 若有 `NATIVE_END` 且 `result=0`，再查 `METADATA → QUEUED → BOUND → COVERAGE_RESULT → COMPLETE → VEHICLE_REMOTE_READY`，入口在 [UpdateLoadRecovery](src/FloatingBaseMovementLab.cpp#L5909)。未返回时调整后续恢复超时无法覆盖这段等待。
4. **单独验证新进度。** 请用户在独立副本上关闭「重置位置」测试。若读取成功，检查平台唯一、全员位置、两栋房屋、5 张床可用性、停驻与发电状态。另存并重读后再确认持久化。若需要区域修复，先核对原生索引、容器、门、父子双向关系、城镇和插件记录。[4637 专用脚本](build/repair_flight_4637.py) 只适用于 14:07 的源档，不能用来修复 15:13 的进度。

## 4. 玩法约定与剩余验证

| 主题 | 本版实现与用户偏好 | 尚待确认 |
|---|---|---|
| 无人驾驶 | F6 接入飞艇或切换航行、队伍指令。F7 聚焦已载入的飞艇。旧驾驶员不再被锁定 | 全员远离、无人存读档与区块卸载后的行为 |
| 操控 | 航行模式右键场景或大地图设航点，短距离可倒航。三档 20、40、75。座舱 W/S 前后、A/D 转向、Shift 升、Ctrl 降 | 倍速、自动脱困和停船后配置恢复 |
| 净空与降落 | 首要目标是避免地形、障碍侵入可用甲板。用户偏好通用、稳定、低开销，允许附件局部穿插。气囊仅六点辅助取高，最多加 32。降落速度上限 30，近地减速 | 坡地成功率、手动升空前右键指令应保持停驻 |
| 舷梯 | 详板放梯，选人点「走上船」或「走下船」。两端原生寻路，中段引导行走。保存收梯并就近安置梯上角色 | 普通 AI 工作路径尚不跨梯。复测多人、梯中存档、通行后地面自由移动 |
| 风机与外形 | 落地非发电时停转，发电时迎风，按风速和朝向折算。起飞前退出发电并收梯。圆截面纵骨旧帆布气囊，外覆不规则多材质补板 | 风向与实际电网输出、视觉效果由用户确认。[巡航](build/airship-preview-36/cruise.png)及[放梯](build/airship-preview-36/moored.png)为离线预览 |

## 5. 代码与复核入口

- 主工程位于 `D:\workspace\kenshi platform`。插件安装目录为 `E:\steam\steamapps\common\Kenshi\mods\FloatingBaseMovementLab`。插件日志在该目录，游戏日志在上两级 Kenshi 根目录。
- [保存入口](src/FloatingBaseMovementLab.cpp#L5572)、[插件存档格式](src/DeckSave.h)、[原生区域检查](src/DeckZoneSaveRuntime.inc)、[区域解析](src/DeckZoneSave.h)、[空间网格更新](src/VehicleStreamingRuntime.inc)。当前保存检查可以核对关联并有条件清理孤立旧记录，尚无通用跨区自动迁移。
- [驾驶与聚焦](src/VehicleHelmRuntime.inc)、[高度和停驻](src/VehicleAltitudeRuntime.inc)、[舷梯](src/VehicleGangwayRuntime.inc)、[电网](src/VehicleStationRuntime.inc)、[模型动画](src/VehicleVisualsRuntime.inc)。玩家操作见 [操作说明](mod/FloatingBaseMovementLab/操作说明.txt)。
- 已核对部署清单中 25 个文件的 SHA256 均与安装目录一致。DLL SHA256 为 `1376C55A1ED00917F32E0D144F1E2CF3250D6539FC0A24707A3A620CD995D6FB`。[上版安装备份](build/backups/MovementLab-0.0.46.35-before-0.0.46.36-20261214-144946)与[本次现场快照](./build/backups/MovementLab-0.0.46.36-handoff-20261214-1536)分开保存。

在项目根目录运行以下命令可重新构建工作区发布包并进行离线检查。脚本默认目标为 Probe，需显式指定 MovementLab。使用项目内置 VS2010 和 Windows SDK 7.1，含中文的源码保留 UTF-8 BOM。

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Target MovementLab -RunTests
python build/research/verify_station_4636.py
python build/build_sky_hull_mesh.py --check
python build/sky_canvas.py --check
```

上一轮构建记录为 58 组离线测试通过。[DeckZoneSaveTests](tests/DeckZoneSaveTests.cpp) 的历史档回放需额外传入样本路径。默认无参运行不会覆盖这些样本。15:13 的新进度还没有加入该回放。

本次交接仅做日志分析、存档只读核对、备份和文档更新，未重编译、部署、改写游戏存档或启动游戏。详见 [旧交接归档](docs/交接历史-20261214-1459.md)。

# Steam 创意工坊安全上传流程清单

> **核心原则**：绝不把开发者本地游戏目录里带有个人存档（`deck-recovery/`）与 `movement-check.txt` 的目录直接上传到 Steam！使用脚本白名单自动隔离与恢复。

---

## 第一步：生成并校验纯净发布包（已完成／可随时重跑）

在项目根目录执行：

```powershell
powershell -ExecutionPolicy Bypass -File .\build\stage_steam_release.ps1 -Mode Stage
```

该脚本会自动完成：
1. 校验 `python build\build_vehicle_records.py --check`（确认 `.mod` 二进制记录、42 处挂点及资产存在性一致）；
2. 将最新编译好的 `FloatingBaseMovementLab.dll` 与白名单资产汇总至 [`release/FloatingBaseMovementLab/`](../FloatingBaseMovementLab/)；
3. 使用 `dumpbin` 校验 DLL 为 `x64 (8664)` 且导出 `?startPlugin@@YAXXZ`，并与编译产物 SHA-256 完全一致；
4. 校验 `RE_Kenshi.json` 合法、`settings.ini` 默认关闭 `Diagnostics=0`、`preview_1024.jpg` 为正方形 `< 1 MB` JPEG；
5. **硬拦截检查**：若发布目录存在 `movement-check*`、`deck-recovery`、`*.log`、`*.bak`、`*.bin`、`FlatDeck` 等任何脏文件则直接报错终止；
6. 输出清单 [`RELEASE_MANIFEST.json`](RELEASE_MANIFEST.json)。

---

## 第二步：上传前切换干净目录到游戏 `mods/`（备份你本地存档与日志）

**先确保已关闭 `kenshi_x64.exe` 与 `forgotten construction set.exe`**，然后执行：

```powershell
powershell -ExecutionPolicy Bypass -File .\build\stage_steam_release.ps1 -Mode PrepareFcsUpload
```

它会自动：
- 把 `E:\steam\steamapps\common\Kenshi\mods\FloatingBaseMovementLab\` 当前全量内容（含 `deck-recovery/` 和 `movement-check.txt`）备份到 `build\backups\PreSteamUpload-<时间戳>\`；
- 将干净的 `release\FloatingBaseMovementLab\` 放入 `E:\steam\steamapps\common\Kenshi\mods\FloatingBaseMovementLab\`。

---

## 第三步：通过 Steam 启动 FCS 上传创意工坊

1. **必须从 Steam 客户端库中启动**《Kenshi》（直接双击 exe 无法连接 Steam Workshop API）→ 选择 **「Launch modding tool」（开启模组制作工具 / FCS）**。
2. 在启动 Mod 勾选窗口中，勾选 **`FloatingBaseMovementLab.mod`**（并确保 Active 状态 / 点击 Done）。
3. 进入 FCS 后，点击左上角的 **Steam Workshop** 按钮打开上传界面：
   - **Title（标题）**：从 [`STEAM_WORKSHOP_COPY.md`](STEAM_WORKSHOP_COPY.md) 复制。
   - **Tags（标签）**：勾选 `Buildings`、`Gameplay`。
   - **Description（介绍）**：从 [`STEAM_WORKSHOP_COPY.md`](STEAM_WORKSHOP_COPY.md) 复制 BBCode 正文（记得把 `<你的 GitHub 仓库链接>` 填上实际公开源码链接以符合 GPLv3）。
   - **Visibility（可见性）**：**建议首次选 `Hidden`（隐藏）或 `Friends-Only`（仅好友）**，自己实测订阅通过后再改为 `Public`。
   - **Load Preview Image**：点击选择 [`release\steam\preview_1024.jpg`](preview_1024.jpg)（或你自备的正方形 `< 1 MB` `.jpg` 实机截图）。
4. 点击 **Upload / Submit** 等待上传完成。上传成功后关闭 FCS。

---

## 第四步：保存 Workshop ID 并恢复本地运行目录

立刻执行：

```powershell
powershell -ExecutionPolicy Bypass -File .\build\stage_steam_release.ps1 -Mode RestoreDevBackup
```

它会自动：
- 把 FCS 刚刚生成的 `_FloatingBaseMovementLab.info` 与 `_FloatingBaseMovementLab.img` 自动备份到 `release\steam\`（后续更新同一创意工坊条目全靠这个 `.info` 里的 `<id>`！）；
- 将你原来的 `deck-recovery/`、`movement-check.txt`、`movement-check.prev.txt` 从 `PreSteamUpload-*` 备份原样放回游戏目录。

---

## 第五步：发布后自测（强烈建议）

1. 在本地暂时取消勾选/移走 `Kenshi\mods\FloatingBaseMovementLab`（保留备份即可）。
2. 打开你刚上传的 Steam 创意工坊页面并 **点击「订阅」**，等 Steam 下载完成到 `E:\steam\steamapps\workshop\content\233860\<你的ModID>\`。
3. 检查该下载目录里是否包含 `FloatingBaseMovementLab.dll`、`FloatingBaseMovementLab.mod`、`RE_Kenshi.json` 及 `buildings\SkyFortress\`。
4. 在 Kenshi 启动器勾选订阅的 Mod 进游戏（开着 `RE_Kenshi_log.txt` 确认出现 `RE_Kenshi: FloatingBaseMovementLab -> FloatingBaseMovementLab.dll`），确认飞艇、HUD、灯光、舷梯全部正常后，把创意工坊可见性改为 **Public（公开）**！

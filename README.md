# Kenshi Sky Fortress / 巨型浮空基地 (`FloatingBaseMovementLab`)

![Kenshi Sky Fortress](release/steam/preview_1024.jpg)

A drivable, buildable, live-crew mobile airship base mod & native C++ `RE_Kenshi` plugin for Steam **Kenshi** (1.0.65 x64).

适用于 Steam 版《Kenshi》（1.0.65 64 位）的**可建造、可居住、全地形自由飞行移动空中堡垒** Mod 与 `RE_Kenshi` 原生 C++ 插件。

- **Latest Release / 最新版本**: [**v0.0.46.189**](https://github.com/lihang8888/kenshi-sky-fortress/releases/tag/v0.0.46.189)
- **Direct Download / 整合包下载**: [FloatingBaseMovementLab-0.0.46.189.zip](https://github.com/lihang8888/kenshi-sky-fortress/releases/download/v0.0.46.189/FloatingBaseMovementLab-0.0.46.189.zip)

---

## Requirements & Installation / 前置依赖与安装

1. **Game Version / 游戏本体**: Steam *Kenshi* **1.0.65 (64-bit / 64位)**
2. **Hard Dependency / 硬性前置**: [**RE_Kenshi 0.3.5**](https://www.nexusmods.com/kenshi/mods/847) (includes `KenshiLib 0.5.0`)
   - Please install `RE_Kenshi` first. Standalone/Workshop mod packages cannot bundle the core `RE_Kenshi` loader.
   - 请先自行安装 `RE_Kenshi 0.3.5`，再启用本 Mod。
3. **Install / 安装方法**:
   - Download `FloatingBaseMovementLab-0.0.46.189.zip` from Releases and extract the `FloatingBaseMovementLab/` folder into `<Kenshi>\mods\`.
   - Enable `FloatingBaseMovementLab.mod` in the Kenshi launcher. Keep `RE_Kenshi.json` and `FloatingBaseMovementLab.dll` in the same folder.
   - **Do NOT rename** the `FloatingBaseMovementLab` folder or `FloatingBaseMovementLab.mod` (internal building StringIDs bind to the exact filename).
4. **Windows Smart App Control / 杀毒软件提示**:
   - Because this mod loads a compiled native C++ `.dll` plugin via `RE_Kenshi`, Windows Smart App Control or antivirus software may show a false positive. Whitelist or check `RE_Kenshi_log.txt` if the HUD does not appear in-game.

---

## Core Features / 核心特性

- **Sky Fortress Mobile Airship Base (`巨型浮空基地`)**
  - `80m × 96m` flat main deck + lower stern engineering gallery + twin walkways & stairs (under build category **浮空载具**).
  - Build houses, workbenches, beds, storage, farms, and turrets freely on deck. Automatically spawns raised 2m above the highest terrain under its footprint.
- **42 Hull Mounts (`42 处舰载专用挂点`)**
  - **22 edge-flush turret mounts** (18 main deck + 4 lower stern) with downward firing arcs.
  - **20 downward hull searchlight mounts** (16 sloped belly + 4 lower stern) whose dynamic light beams move and rotate with the ship at night.
- **Independent Synchronized Deck Navmesh (`独立甲板寻路与随船生活`)**
  - Crew walk, climb/descend stairs, work, sleep, and fight smoothly while flying, turning, climbing, or moored — **no dedicated pilot needed** (the entire squad may stay onboard or disembark at any time).
- **Dedicated Ship Facilities (`全套舰载专属设施`)**
  - **Gangway Winch (`舷梯绞盘台`)**: Deploy/retract a `54°` boarding ramp bridging the deck and ground navmeshes when moored so crew and NPCs can board/disembark freely.
  - **Turbine Power Core (`舰载轮机动力舱`)**: `500` fuel capacity, `5000` continuous power, animated flywheel, pistons, and steam effect.
  - **Main Battery Bay (`舰载主电容阵列`)**: `12000` power storage, `4000` output, zero-crew maintenance.
  - **Water Pump & Tank (`舰载储水抽水站`)**: `1000` water capacity; collects rain automatically in flight and drops hoses to refill when moored over land or water.
- **Bridge HUD, 3D Waypoint Flight & Diagnostics (`驾驶台、3D 航点与异常诊断`)**
  - Fixed-column bridge bar displaying Kenshi-native `mph` speed, heading (`000°`), fixed-slot climb/descend/level arrow (`↑/↓/—`), and ground clearance (`m`).
  - **3-tier `mph` speed dropdown** (`4.5 / 8.9 / 16.8 mph`) + **3-tier altitude dropdown** (`30m / 55m / 90m` + `±5m` trim) + automatic terrain following.
  - Right-click the 3D world or world map (`◆` ship, `◇` destination) with a terrain-anchored 3D waypoint beacon.
  - Secondary drawer with 4-way fine-control D-pad (`W/S/A/D/Shift/Ctrl` manual helm, car-like reverse steering), **8-leg automatic landing**, **moored wind-rotor power generation** (up to `2000` power), multi-ship switching, and a dedicated **Ship Status & Abnormal Diagnostics** window.
  - Hardened cross-zone save/load recovery for deck buildings, interiors, unfinished blueprints, turrets, and searchlights.

---

## Quick Controls / 快捷操作

Hotkeys can be customized in `settings.ini` under `[Hotkeys]`:

- **`G`** (`ToggleDrive`): Attach to your ship and toggle between **Ship Command Mode** and **Squad Command Mode**.
- **`Ctrl+G`** (`FocusShip`): Center camera on your airship.
- **Manual Helm**: `W` / `S` forward & reverse, `A` / `D` turn, `Shift` / `Ctrl` climb & descend (or use the drawer's 4-way buttons).
- **Save / Load Rule**: **NEVER check "Reset Squad Positions"** when loading a save with a docked or airborne ship. Wait a few seconds after load for deck navigation recovery to complete before taking off.

---

## Building from Source / 从源码构建

Building the native DLL requires the **Visual Studio 2010 (`v100`) x64** toolset + **Windows SDK 7.1**, `KenshiLib` (`0.5.0` ABI for Steam Kenshi 1.0.65), Ogre/MyGUI headers & libs, Boost `1.60.0`, and `PhysX 2.8.4` SDK headers (placed under git-ignored `toolchain/` and `deps/`).

```powershell
# Compile FloatingBaseMovementLab.dll and run all C++ unit tests
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Target MovementLab -RunTests

# Verify .mod records and package clean release + zip archive
powershell -ExecutionPolicy Bypass -File .\build\stage_steam_release.ps1 -Mode Stage
```

---

## Repository Structure / 目录结构

- [`src/`](src/) — Native C++ plugin source, detour hooks, independent navmesh integration, HUD & flight math headers
- [`tests/`](tests/) — Offline C++ unit/regression test suites and binary `.zone` / save fixtures
- [`mod/FloatingBaseMovementLab/`](mod/FloatingBaseMovementLab/) — Mod definition (`.mod`), meshes/textures/collision assets, config, and bundled docs
- [`build/`](build/) — Procedural hull/facility mesh generators, `.mod` builder (`build_vehicle_records.py`), preview renderer, and Steam/zip staging scripts
- [`release/steam/`](release/steam/) — Steam Workshop preview image, store BBCode descriptions, upload guide, and release manifest
- [`docs/`](docs/) — Architecture records, reverse-engineering notes, and development logs

---

## License / 开源协议

- Plugin source code and build scripts are licensed under [**GNU GPL-3.0-or-later**](LICENSE).
- Built against **KenshiLib** (`GPLv3`) and **kenshi-modkit** (`MIT`, see [`mod/FloatingBaseMovementLab/licenses/kenshi-modkit-MIT.txt`](mod/FloatingBaseMovementLab/licenses/kenshi-modkit-MIT.txt)).
- Full third-party attributions and notices are listed in [`THIRD_PARTY.md`](THIRD_PARTY.md).

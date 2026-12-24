[简体中文](README.md) | **English**

# Kenshi Sky Fortress (`FloatingBaseMovementLab`)

![Kenshi Sky Fortress](release/steam/preview_1024.jpg)

A buildable, live-crew, all-terrain drivable mobile airship base mod and native C++ `RE_Kenshi` plugin for Steam **Kenshi** (1.0.65 x64).

Powered by an **independent synchronized deck navmesh** and real-time actor/building motion sync, the Sky Fortress lets your squad walk, use multi-floor stairs, operate workbenches, sleep, fire turrets at ground targets, and board or disembark freely while the airship is flying, climbing, turning, or moored — **with no dedicated pilot required**.

- [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3861495070) · [0.0.46.204 changes and save compatibility](release/steam/CHANGELOG_0.0.46.204_EN.txt)
- **Earlier GitHub release** [**v0.0.46.189**](https://github.com/lihang8888/kenshi-sky-fortress/releases/tag/v0.0.46.189)
- **Direct Archive Download**: [FloatingBaseMovementLab-0.0.46.189.zip](https://github.com/lihang8888/kenshi-sky-fortress/releases/download/v0.0.46.189/FloatingBaseMovementLab-0.0.46.189.zip)

---

## Requirements & Installation

1. **Game Version**: Steam *Kenshi* **1.0.65 (64-bit)**
2. **Hard Dependency**: [**RE_Kenshi 0.3.5**](https://www.nexusmods.com/kenshi/mods/847) (includes `KenshiLib 0.5.0`)
   - This mod loads a compiled native C++ engine plugin (`FloatingBaseMovementLab.dll`) through `RE_Kenshi`. Install `RE_Kenshi` manually first.
3. **Installation Steps**:
   - Download `FloatingBaseMovementLab-0.0.46.189.zip` from [Releases](https://github.com/lihang8888/kenshi-sky-fortress/releases/tag/v0.0.46.189).
   - Extract the `FloatingBaseMovementLab/` folder into `<Kenshi>\mods\`:
     ```text
     <Kenshi>\mods\FloatingBaseMovementLab\
       ├── FloatingBaseMovementLab.dll
       ├── FloatingBaseMovementLab.mod
       ├── RE_Kenshi.json
       ├── settings.ini
       ├── buildings\SkyFortress\...
       └── ...
     ```
   - Enable **`FloatingBaseMovementLab.mod`** in the Kenshi launcher and save your mod list. `RE_Kenshi` automatically loads the DLL via `RE_Kenshi.json`.

> [!IMPORTANT]
> - **Do NOT rename** the `FloatingBaseMovementLab` folder or `FloatingBaseMovementLab.mod`. Internal building StringIDs bind strictly to the exact `.mod` filename.
> - **Smart App Control / Antivirus Notice**: Because the plugin loads a native `.dll`, Windows Smart App Control or antivirus tools may trigger a false positive. Whitelist the DLL or check `RE_Kenshi_log.txt` if the flight HUD does not appear in-game.

---

## Included Content (Build Category: `浮空载具`)

All 5 ship structures are unlocked on starting tech with low material costs so you can build and test right away:

| Structure | Cost | Specifications & Capabilities |
| :--- | :--- | :--- |
| **Sky Fortress** (`巨型浮空基地`) | 10 Building Materials | `80m × 96m` main deck + lower stern engineering gallery + twin walkways/stairs; automatically spawns raised 2m above the highest footprint terrain. Includes **28 hull mounts** with **8 outboard turret mounts** (four down the recessed bow stairs and four on the lower stern gallery, two per platform) and **20 downward searchlight mounts** (16 sloped belly + 4 lower stern, dynamic beams move and rotate with the ship at night). Build houses, crafting stations, storage, farms, and turrets freely on deck. |
| **Gangway Winch** (`舷梯绞盘台`) | 2 Building Materials | Place near any deck edge or hull envelope. When moored, deploys/retracts a `54°` boarding ramp bridging the deck and ground navmeshes for both squad members and NPCs; retracts automatically before takeoff. |
| **Turbine Power Core** (`舰载轮机动力舱`) | 6 Building Materials | `500` fuel capacity, **`5000` continuous power**, animated flywheel, pistons, and steam effect. |
| **Main Battery Bay** (`舰载主电容阵列`) | 6 Building Materials | **`12000` power storage**, **`4000` output**, passive maintenance-free operation. |
| **Water Pump & Tank** (`舰载储水抽水站`) | 6 Building Materials | **`1000` water storage**; collects rainwater automatically while airborne and drops hoses to refill when moored over terrain or water. |

---

## Controls & Flight Guide

### Hotkeys (`settings.ini` -> `[Hotkeys]`)

- **`G`** (`ToggleDrive`): Attach to your ship and toggle between **Ship Command Mode** and **Squad Command Mode**.
- **`Ctrl + G`** (`FocusShip`): Center the camera on your airship without teleporting crew.

### Top Bridge Pill

- **Mode Toggle**: Switch between piloting/waypoint orders and normal squad RTS right-click orders.
- **Fixed-Column Telemetry**: Four fixed-width slots separated by thin dividers so changing text never clips ground clearance:
  1. Speed in Kenshi-native **`mph`** (or `供电` / `锁定` when moored wind-power generation is active; negative speed when reversing)
  2. Heading (`000°`–`359°`)
  3. Fixed-slot vertical trend indicator (`↑` climb, `↓` descend, `—` level)
  4. Hull-bottom ground clearance in meters (`m`) with safe/caution/danger coloring
- **Actions & Dropdowns**:
  - **Takeoff / Landing (`升空` / `降落`)**: Automatically retracts the gangway / exits moored generation before lifting off; landing probes terrain and settles smoothly onto 8 mooring legs (stable once >= 3 opposing legs contact terrain). Shows gangway deploy/retract controls when docked.
  - **3-Tier Speed Dropdown**: `Slow 4.5 mph` / `Cruise 8.9 mph` / `Fast 16.8 mph` (20 / 40 / 75 game units/sec).
  - **3-Tier Altitude Dropdown**: `Low 30m` / `Mid 55m` / `High 90m` (or moored presets) plus `-5m` / `+5m` trim.
  - **Brake / Camera Follow / Center**.

### 3D Waypoint Flight & Secondary Drawer (`更多 ▾`)

- **Waypoint Flight**: In Ship Command Mode, right-click anywhere in the 3D world or world map (`◆` ship, `◇` destination). A terrain-anchored 3D beacon marks the destination; right-click again anytime to reroute. Short reverse approaches engage reverse gear automatically.
- **Secondary Drawer**:
  - **Left 4-Way D-Pad + Stop**: Mouse pulse controls or keyboard manual helm (**`W`/`S`** forward/reverse, **`A`/`D`** turn with car-like reverse steering, **`Shift`/`Ctrl`** climb/descend).
  - **Right Controls**: Terrain Following (`随地`), Moored Wind-Rotor Power Generation (`停驻发电`, up to `2000` power), Vertical Escape (`拔高脱困`), Crew Rescue (`船员脱困`), exact target altitude input, Camera Height Lock, Reset Camera, Multi-Ship Selector, **Rebake Deck Navmesh** (`重建导航`, use after adding/removing buildings on deck), Detach, **Ship Status & Abnormal Diagnostics** (`诊断` window), and Dismantle.

---

## Save / Load & Troubleshooting

> [!WARNING]
> **NEVER check "Reset Squad Positions"** when loading a save containing a docked or airborne airship. Allow a few active seconds at 1x speed after load for deck navigation and crew sync to finish before taking off.

- **Cross-Zone Load Protection**: Pre-scans zone files for ships parked across zone boundaries, handles native `mounted` and `isInsideBuilding` rebinding (including unfinished blueprints), and reconciles late-streaming zones automatically.
- **Logs & Backups**: Writes `movement-check.txt` (auto-rotates at 8 MB to `movement-check.prev.txt`) and keeps recovery zone snapshots under `deck-recovery/` if a load issue occurs. `settings.ini` ships with `Diagnostics=0`.

---

## Building from Source

Building the native DLL requires a local **Visual Studio 2010 (`v100`) x64** toolset + **Windows SDK 7.1**, `KenshiLib` (`0.5.0` ABI for Steam Kenshi 1.0.65), `OgreMain_x64` / `MyGUIEngine_x64`, `Boost 1.60.0`, and `PhysX 2.8.4` headers under git-ignored `toolchain/` and `deps/`:

```powershell
# Build FloatingBaseMovementLab.dll and run all C++ unit tests
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Target MovementLab -RunTests

# Verify .mod binary records and package clean release + zip archive
powershell -ExecutionPolicy Bypass -File .\build\stage_steam_release.ps1 -Mode Stage
```

---

## Repository Layout

- [`src/`](src/) — Native C++ plugin implementation, detour hooks, independent deck navmesh integration, HUD, and flight math headers
- [`tests/`](tests/) — Offline C++ unit/regression test suites and `.zone` / save fixtures
- [`mod/FloatingBaseMovementLab/`](mod/FloatingBaseMovementLab/) — `.mod` records, Sky Fortress & facility meshes/textures/colliders, config, and bundled docs
- [`build/`](build/) — Procedural mesh/facility generators, `.mod` builder (`build_vehicle_records.py`), preview renderer, and release staging script
- [`release/steam/`](release/steam/) — Steam Workshop cover art, BBCode store descriptions, upload guide, and manifest
- [`docs/`](docs/) — Engine reverse-engineering notes, design plans, and verification logs

---

## License & Attribution

- Plugin source code and build scripts are licensed under [**GNU GPL-3.0-or-later**](LICENSE).
- Built with [**KenshiLib**](https://github.com/BFrizzleFoShizzle/KenshiLib) (`GPLv3`), [**RE_Kenshi**](https://github.com/BFrizzleFoShizzle/RE_Kenshi), and [**kenshi-modkit**](mod/FloatingBaseMovementLab/licenses/kenshi-modkit-MIT.txt) (`MIT`).
- See [`THIRD_PARTY.md`](THIRD_PARTY.md) for complete third-party notices.

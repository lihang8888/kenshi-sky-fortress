FloatingBaseMovementLab (Sky Fortress / 浮空基地) 0.0.46.239
For Steam Kenshi 1.0.65 (64-bit) + RE_Kenshi 0.3.5

========================================================================
1. REQUIREMENTS & INSTALLATION
========================================================================
- Required game version: Steam Kenshi 1.0.65 (x64).
- HARD REQUIREMENT: RE_Kenshi 0.3.5 (includes KenshiLib 0.5.0).
  Steam Workshop mods cannot bundle the core RE_Kenshi loader. You MUST
  install RE_Kenshi from Nexus Mods / GitHub before playing.
- Do NOT rename the mod folder or FloatingBaseMovementLab.mod. Internal
  building StringIDs (100005-FloatingBaseMovementLab.mod, etc.) depend
  on the exact filename.
- Enable FloatingBaseMovementLab in the Kenshi launcher Mod list. Keep
  RE_Kenshi.json in the same folder as FloatingBaseMovementLab.dll so
  RE_Kenshi loads the native plugin automatically at startup.
- Antivirus / Windows Smart App Control notice: Because this mod loads
  a compiled native C++ plugin (.dll) via RE_Kenshi, Windows Smart App
  Control or third-party antivirus software may flag it as a false
  positive. Check/whitelist the DLL if it fails to load.

========================================================================
2. INCLUDED CONTENT (Build Category: 浮空载具)
========================================================================
All items are unlocked on starting tech with low build-material costs so
you can build and test right away:
- Sky Fortress (巨型浮空基地, 10 materials): 80m x 96m main deck with a
  lower stern gallery, twin walkways/stairs, 20 downward hull searchlight
  mounts (16 sloped belly + 4 lower stern), and eight standard turret mounts.
  Take the recessed bow stairs down to the four forward mounts.
  Four face aft on the lower gallery. Each platform has two standard mounts.
  Bow rails are decorative. Keep the stair entrances clear.
  Older saves may need two bow lights and any buildings over the stairs moved.
  For standard turrets, aim at the outer lip and wait for the preview to snap before confirming.
  All eight mounts tilt 15 degrees down and out. Leave the approach
  behind each mount clear. Rebuild existing level guns to use the tilt.
  The ship spawns 2m above the highest terrain under its footprint.
  Load older saves in a separate slot. Turrets on retired mounts
  may need to be dismantled and rebuilt.
- Six-barrel harpoon turret: In 浮空载具, select 六管鱼叉炮·主甲板 for the
  main deck or 六管鱼叉炮·前后平台 for the bow and stern platforms.
  Place and rotate it freely on the matching deck without snapping to a mount.
  Avoid stairs and edges. Leave room behind the base for the gunner and access.
  Supply power and assign a gunner to engage targets below the ship.
- Gangway Winch (舷梯绞盘台, 2 materials): Place near any deck edge or
  hull envelope to deploy/retract a 54-deg boarding ramp bridging deck
  and terrain.
- Turbine Power Core (舰载轮机动力舱, 6 materials): 500 fuel capacity,
  5000 power output, animated flywheel, pistons, and steam effect.
- Main Battery Bay (舰载主电容阵列, 6 materials): 12000 power storage,
  4000 output, passive maintenance-free operation.
- Water Pump & Tank (舰载储水抽水站, 6 materials): 1000 water storage;
  collects rainwater while flying and deploys hoses to refill when moored.

========================================================================
3. CONTROLS & FLIGHT GUIDE
========================================================================
Hotkeys (customizable in settings.ini under [Hotkeys]):
- G (ToggleDrive): Switch between Ship Command Mode and normal Squad
  Command Mode. No pilot is needed; crew can walk anywhere or leave.
- Ctrl+G (FocusShip): Center camera on the currently bound airship.

Ship Command Mode & Bridge Pill (top-center bar):
- Waypoint flight: In Ship Command Mode, right-click anywhere in the 3D
  world or world map (diamond = ship, hollow diamond = destination).
  A 3D ground beacon marks the projected destination. Right-click again
  to reroute. If the route ahead is still loading, the ship waits and
  resumes automatically once safe. Brake to cancel the current waypoint.
- Bridge Bar controls:
  * Takeoff / Landing (升空 / 降落): Retract gangway before takeoff;
    landing settles on 8 mooring legs (requires >= 3 legs grounded).
  * Speed presets: 4.5 / 8.9 / 16.8 mph dropdown (matching Kenshi's native
    mph scale); fixed-column top telemetry shows speed, heading,
    vertical trend (^ climbing, v descending, - level), and ground clearance.
  * Altitude presets: Low 30m / Mid 55m / High 90m plus -5m / +5m trim.
  * Brake (刹车), Camera Follow / Free (自由镜头 / 跟随), Center (回中).
- Secondary Drawer (更多 ▾):
  * Left 4-way D-pad + Center Stop: Fine forward/reverse/yaw pulses
    (keyboard manual helm: W/S forward/reverse, A/D turn with car-like
    reverse steering, Shift/Ctrl climb/descend).
  * Row 1: Terrain Following (随地), Moor & Generate Power (停驻发电 —
    rotates the 4 hull rotors into the wind for up to 2000 power),
    Vertical Escape (拔高脱困), Crew Rescue (船员脱困), exact altitude.
  * Row 2: Camera Height Lock, Reset Camera, Multi-Ship Selector,
    Rebake Deck Navmesh (重建导航), Detach Ship, Diagnostics (dedicated
    Ship Status & Abnormal Diagnostics window with advanced debug toggle), Dismantle.

========================================================================
4. SAVE / LOAD & RUNTIME NOTES
========================================================================
- NEVER check "Reset Squad Positions" when loading a save with a docked
  or airborne ship. Allow deck navigation sync to finish after load.
- For Import Game, enable Import Buildings. Keep your squad and leave
  Reset Squad Positions unchecked to restore crew to the deck. Run at
  normal speed while distant zones load. Check the hull, buildings and
  crew before saving to a new slot. Keep the original save.
- Runtime logs are written next to the DLL as movement-check.txt and
  automatically rotate to movement-check.prev.txt at 8 MB. Safety
  zone backups during deck recovery are written under deck-recovery/.
- Set Diagnostics=1 in settings.ini only if you need verbose debug telemetry.

========================================================================
5. LICENSE & SOURCE CODE
========================================================================
- Plugin source and build scripts are licensed under GPL-3.0-or-later
  (see LICENSE). Built against KenshiLib (GPLv3) and kenshi-modkit (MIT,
  see licenses/kenshi-modkit-MIT.txt). Full attribution is in THIRD_PARTY.md.

# Shree Trainer — GTA IV: The Complete Edition (`1.2.0.43`)

A lightweight, **offline single-player only** C++ ASI menu trainer for **Grand Theft Auto IV: The Complete Edition**, built on Aru's `ScriptHook.dll` (v0.5.1) + LMS's `aCompleteEditionHook.asi`.

- **No original game files patched or edited.**
- **No D3D9 hooking** — renders via GTA IV natives (`DRAW_RECT` + `DISPLAY_TEXT_WITH_LITERAL_STRING`), avoiding conflicts with FusionFix, DXVK, or `ExtendVidMem`.
- **Automated native-hash audit** — all **111** native hashes in `src/SafeNatives.h` are verified against `ScriptHook/ScriptingNatives.h` via `tools/audit_hashes.py`.

---

## Supported Game Version

| Component | Version |
| :--- | :--- |
| **Grand Theft Auto IV: The Complete Edition (`GTAIV.exe`)** | **`1.2.0.43`** |
| **Architecture** | PE32 (`x86` / 32-bit) |
| **Multiplayer** | **Disabled** (offline single-player only; automatically suspends in online/network sessions) |

> **Important:** `Shree Trainer` reads `VS_FIXEDFILEINFO` directly from `GTAIV.exe` on load and **refuses to run** on any version other than **`1.2.0.43`**. If your game is on another Complete Edition patch (e.g., `1.2.0.59`) or downgraded (`1.0.7.0` / `1.0.8.0`), it will log a mismatch in `LibertyTrainer.log` and stay inert instead of risking a crash.
>
> **How to check your version:** Right-click `GTAIV.exe` → **Properties** → **Details** → **File version**.

---

## Installation Guide (Step-by-Step)

### 1. Back Up Your Save Games First
Always back up your GTA IV saves before installing any mod. Common save locations:
- **Rockstar/Steam:** `%USERPROFILE%\Documents\Rockstar Games\GTA IV\savegames\`
- **Goldberg/Offline emulator:** `%APPDATA%\Goldberg SocialClub Emu Saves\GTA IV\`
- **Settings:** `%LOCALAPPDATA%\Rockstar Games\GTA IV\Settings\`

### 2. Required Dependencies
Download these into a temporary folder first:
1. **ASI Loader** — [ThirteenAG/Ultimate-ASI-Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases) (32-bit `dinput8.dll` or `dsound.dll`).
   - *Note:* If your game already has an ASI loader (for example, `dsound.dll` or FusionFix's `dinput8.dll`), **do not install a second loader and do not overwrite existing DLLs**.
2. **Aru's C++ ScriptHook v0.5.1 (`ScriptHook.dll`)** — archive mirror: [FoulPlay/GTAIVScriptHook_0.5.1_Redist](https://github.com/FoulPlay/GTAIVScriptHook_0.5.1_Redist).
   - Keep `ScriptHook-LICENSE.txt` with `ScriptHook.dll`.
3. **LMS's Compatibility Patch for GTA IV: Complete Edition (`aCompleteEditionHook.asi`)** — [LCPDFR — Compatibility Patch for GTA IV: Complete Edition](https://www.lcpdfr.com/downloads/gta4mods/g17media/26726-compatibility-patch-for-gta-iv-complete-edition/).
   - For this C++ ASI trainer, copy **only `aCompleteEditionHook.asi`**. You do **not** need `AdvancedHook.dll`, `AdvancedHookInit.asi`, or `ScriptHookDotNet.asi`.
4. **`LibertyTrainer.asi`** — compiled from this repository (see [Building from Source](#building-from-source)).
5. **Windows Runtime:** Microsoft Visual C++ Redistributable (`x86`, 2015–2022) is required by `aCompleteEditionHook.asi` (`msvcp140.dll`, `vcruntime140.dll`).

### 3. Copy Files Into Your GTA IV Root Folder
Place these files in the **same folder as `GTAIV.exe`**:

```text
Grand Theft Auto IV - The Complete Edition\
├── GTAIV.exe                 (untouched original v1.2.0.43)
├── dsound.dll                (existing Ultimate ASI Loader x86 — do not overwrite)
├── aCompleteEditionHook.asi  (from LMS Compatibility Patch)
├── ScriptHook.dll            (Aru's v0.5.1)
├── ScriptHook-LICENSE.txt    (required license file for ScriptHook.dll)
└── LibertyTrainer.asi        (Shree Trainer)
```

> **Tip:** If you use `ExtendVidMem` (`dinput8.dll`), leave it untouched — `dsound.dll` loads `.asi` files independently.

### 4. Launch & Verify
1. Launch **`GTAIV.exe`** (not `GTAIV.exe.original`).
2. Load a single-player save. You should see: **`Shree Trainer loaded. Press F5.`**
3. Press **`F5`** to open the menu.
4. Check `LibertyTrainer.log` and `ScriptHook.log` beside `GTAIV.exe` if anything fails to load.

---

## Controls

| Key | Action |
| :--- | :--- |
| **`F5`** | Open / Close menu |
| **`Up` / `Down`** (or Num `8` / `2`) | Move selection |
| **`Enter` / `Right`** (or Num `5` / `6`) | Select / Toggle / Spawn |
| **`Backspace` / `Left`** (or Num `0` / `4`) | Back / Close |
| **`Insert`** (or **Numpad `+`**) | Add / Remove **Favorite** |
| **Search mode typing** | `A–Z`, `0–9`, `Space`, `_` filter live; `Backspace` deletes; `Esc` exits |

---

## Features

- **Favorites (Persistent):** Pin any vehicle or trainer feature/toggle directly to `Favorites` (saved in `ShreeTrainer_Favorites.ini`, max 40).
- **Live Vehicle Search:** Instantly filter all **179 vehicles** parsed from Base IV, TLAD, and TBoGT `vehicles.ide` files.
- **Vehicles:**
  - Spawn by category (`Cars`, `Bikes`, `Boats`, `Helicopters`, `Trains`) with 1s cooldown, 6s streaming timeout, and max-5 FIFO cap (won't delete a vehicle you're sitting inside).
  - Episode-only TLAD/TBoGT models safely report unavailable when playing Base IV instead of hanging.
  - `Warp Into Spawned` toggle (starts `OFF`).
  - `Delete Last Spawned`.
  - `Repair & Flip Vehicle` (fixes body/engine, cleans dirt, flips upright keeping heading).
  - `Vehicle God Mode` (no damage, no visible deformation, full proofs, unbreakable tyres, auto-heals health & engine; restores cleanly on `OFF`/`Reset All`).
  - `Top Cars/Bikes Boost` (`Sport` / `Race` / `Hyper` — smooth low/mid-end pickup tapering cleanly to top speed, grounded/upright/roll safety gates, subtle downforce; whitelisted top cars & bikes only; bikes tuned with lower top speed).
  - `Extreme Boost` + `Extreme Power (1–5)` (separate controllable fun mode; grounded/upright gated so cars never launch mid-air).
- **Player:** `God Mode`, `Full Health & Armour`, `Never Wanted`, `Clear Wanted Level`.
- **Weapons:** `Give All Weapons` (full base arsenal), `Infinite Ammo`.
- **World:** `Time` (`+1h`, `-1h`, `Noon`, `Midnight`), `Weather` (8 GTA IV weathers + `Release Weather`), `Save Position`, `Teleport to Saved Pos`, `Teleport to Waypoint` (non-blocking ground-Z probe with safe fallback).
- **Safety & Reset All:** Every toggle starts `OFF`, auto-resets on death, arrest, episode change, save reload, screen fade-in, online detection, and exit. Per-feature auto-disable after 3 consecutive errors.

---

## Building from Source

Requires **Visual Studio Build Tools / Community (MSVC x86)**, **Windows 10 SDK**, and **Python 3**.

1. Place Aru's ScriptHook SDK headers in:
   `deps/sdk/gtaiv-scripthook-sdk-main/ScriptHook/`
2. Place Aru's `ScriptHook.dll` (v0.5.1) in:
   `deps/redist/GTAIVScriptHook_0.5.1_Redist-main/ScriptHook.dll`
3. Generate the exact v0.5.1 import library from `ScriptHook.dll` exports:
   ```powershell
   python tools/gen_lib.py
   ```
4. *(Optional)* Regenerate `src/VehicleList.h` from your own game's `vehicles.ide` files (update `GAME_DIR` in `tools/gen_vehicles.py` if needed):
   ```powershell
   python tools/gen_vehicles.py
   ```
5. Build `build\LibertyTrainer.asi` (x86 Release, static `/MT` CRT, `/W4`):
   ```cmd
   build_full.bat
   ```
6. Verify all 111 native hashes match `ScriptingNatives.h`:
   ```powershell
   python tools/audit_hashes.py
   ```

---

## Uninstall

Close GTA IV and delete only these added files from your game folder (no original game files were modified):
- `LibertyTrainer.asi`
- `LibertyTrainer.log`
- `ShreeTrainer_Favorites.ini`
- `ScriptHook.dll`
- `ScriptHook-LICENSE.txt`
- `ScriptHook.log`
- `aCompleteEditionHook.asi`

See [`RESTORE_AND_UNINSTALL.md`](RESTORE_AND_UNINSTALL.md) for save-restore instructions.

---

## Credits

- **Aru** — GTA IV C++ ScriptHook v0.5.1
- **LMS (G17 Media)** — `aCompleteEditionHook.asi` (Compatibility Patch for GTA IV: Complete Edition)
- **ThirteenAG** — Ultimate ASI Loader

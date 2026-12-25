# Shree Trainer — Agent & Maintainer Instructions

This file documents everything built, verified, fixed, and tuned in **Shree Trainer** so any future developer or AI agent can safely modify or rebuild the project without repeating earlier mistakes.

## 1. Environment & Target Game Facts

- **Game:** `Grand Theft Auto IV: The Complete Edition`
- **Install path:** `D:\Games\Grand Theft Auto IV - The Complete Edition`
- **Target `GTAIV.exe`:** PE32 (`x86`), version **`1.2.0.43`**, `17,422,976` bytes
  - SHA-256: `F2139278A370493CC99993B6BAD4E033FE161DFB3A1B65E11BB87DA4F188242D`
  - **NEVER patch `GTAIV.exe` or edit any original game file (`handling.dat`, `vehicles.ide`, `.img`, `.rpf`, etc.).**
- **Pre-existing game-folder DLLs/ASIs (DO NOT overwrite or delete):**
  - `dsound.dll` (`2,160,128` B) — **Ultimate ASI Loader x86** (v1.0.0.0) — loads `.asi` files from root & `plugins/`.
  - `dinput8.dll` (`40,960` B) — **NOT an ASI loader!** It is **`ExtendVidMem`** (writes `ExtendVidMem.log`).
  - `plugins\GTAIV.EFLC.FusionFix.asi` + `.ini` — **FusionFix v1.21**.
  - `GTAIV.exe.original`, `binkw32.dll.original`, `socialclub.dll`, `orig_socialclub.dll`, `launc.dll`, `MTLX.dll`.
- **Save game locations (offline/Goldberg):**
  - Saves: `C:\Users\Shree\AppData\Roaming\Goldberg SocialClub Emu Saves\GTA IV\0F74F4C4\` (`ControlMap.dat`, `ProfileSettings`, `SGTA400`, `SGTA412`)
  - Settings: `C:\Users\Shree\AppData\Local\Rockstar Games\GTA IV\Settings\` (`Limits.dat`, `SETTINGS.CFG`, `XString.dat`)
- **Installed trainer runtime files in game root:**
  - `aCompleteEditionHook.asi` (`20,480` B, LMS Compatibility Patch, SHA-256 `D2D2A2F1...`)
  - `ScriptHook.dll` (`336,384` B, Aru v0.5.1, SHA-256 `2B10866A...`)
  - `ScriptHook-LICENSE.txt` (`3,318` B)
  - `LibertyTrainer.asi` (`206,336` B, Shree Trainer v1.0 final build, SHA-256 `E4330C74...`)
  - Runtime-created: `LibertyTrainer.log`, `ScriptHook.log`, `ShreeTrainer_Favorites.ini`

## 2. Why C++ ASI Instead of ScriptHookDotNet (C#)

- Original HazardX `ScriptHookDotNet` (`1.7.1.7`) only supports `1.0.1.0–1.0.7.0` / EFLC `1.1.2.0`.
- Official `IV-SDK .NET` targets `1.0.7.0 / 1.0.8.0`.
- C++ ASI using Aru's `ScriptHook.dll` (v0.5.1) + LMS's `aCompleteEditionHook.asi` has no CLR hosting layer inside GTA IV, compiles cleanly to a single x86 `.asi` with static CRT (`/MT`), and only depends on `ScriptHook.dll`, `USER32.dll`, and `KERNEL32.dll`.
- `aCompleteEditionHook.asi` loads alphabetically before `LibertyTrainer.asi` and dynamically patches `ScriptHook.dll` at runtime (`GameVersionDynamic`).

## 3. Source Layout

```text
src/
├── Main.cpp             # DllMain (loader-lock-safe 1.2.0.43 version check) + ScriptThread fiber loop
├── VersionCheck.h       # Reads VS_FIXEDFILEINFO directly from mapped GTAIV.exe resource
├── SafeNatives.h        # Hash-based native invoker (NO USE_SPEEDY_INVOKE, SEH-guarded, logs missing once)
├── Logger.h/.cpp        # Thread-safe timestamped append logger -> LibertyTrainer.log
├── TrainerState.h       # Central state, toggles (all start OFF), state-transition auto-reset, 3-error disable
├── Favorites.h/.cpp     # Persistent Favorites list -> ShreeTrainer_Favorites.ini (max 40)
├── VehicleList.h        # AUTO-GENERATED from Base + TLAD + TBoGT vehicles.ide (179 unique vehicles)
├── VehicleFeatures.h/.cpp # Non-blocking spawn state machine, FIFO cap 5, repair/flip, god mode, speed boost
├── Features.h/.cpp      # Player (god/heal/wanted), Weapons (all/inf ammo), World (time/weather/teleport)
└── Menu.h/.cpp          # Native HUD menu (DrawRect + DisplayTextWithLiteralString), Search & Favorites UI

tools/
├── gen_lib.py           # Generates ScriptHook_051.lib from dumpbin /EXPORTS ScriptHook.dll (154 exports)
├── gen_vehicles.py      # Parses common/TLAD/TBoGT vehicles.ide -> src/VehicleList.h
└── audit_hashes.py      # Verifies EVERY H_* hash in src/SafeNatives.h matches ScriptingNatives.h

build_full.bat           # Compiles build\LibertyTrainer.asi (MSVC x86 /O2 /MT /EHsc /W4)
```

## 4. Build & Verify Checklist (Always Run After Changes)

1. Build: `build_full.bat` (must exit 0 with zero errors; ignore only legacy C5208 warnings from `ScriptingTypes.h`).
2. Audit **every** native hash: `python tools/audit_hashes.py` (must report `ALL <N> HASHES MATCH ScriptingNatives.h`).
3. Verify imports: `dumpbin /DEPENDENTS build\LibertyTrainer.asi` (must ONLY list `ScriptHook.dll`, `USER32.dll`, `KERNEL32.dll`).
4. Copy `build\LibertyTrainer.asi` to the game root (never rename to a second `.asi`, or both will load).
5. Test in-game and inspect `LibertyTrainer.log` + `ScriptHook.log`.

## 5. Critical Pitfalls Already Solved (Do Not Regress!)

1. **Never use `USE_SPEEDY_INVOKE`** from the old 0.4.0 SDK `NativeInvoke.h` — `SafeNatives.h` uses `Game::GetNativeAddressFromHash` with SEH protection (`CallWithSeh`).
2. **Always generate `ScriptHook_051.lib` from `ScriptHook.dll` v0.5.1 exports** (`tools/gen_lib.py`) — do not link against an older 0.4.0 `.lib`.
3. **Model streaming MUST be non-blocking in `RunScript()` using `ScriptThread::Wait(0)`** (`PendingSpawn` state machine). Calling `ScriptingHelpers::Wait(0)` inside a menu callback caused every non-cached car to time out at 3s. With `PendingSpawn` + `LOAD_ALL_OBJECTS_NOW()` fallback at 750ms, base vehicles spawn in `0–62 ms` (`0–4` frames).
4. **Never hand-type native hashes or enum values** — always run `tools/audit_hashes.py`. Earlier manual typos broke `GET_CAR_HEADING` (`0x9b5a6955` -> `0x94b9a4ef`) and `IS_CHAR_IN_CAR` (`0x0f0f4a50` -> `0xd60a5a37`).
5. **Menu text alignment:** Do NOT use `SetTextRightJustify(true)` with a narrow `SetTextWrap(0.0f, x)` — GTA IV wraps multi-token tags vertically over adjacent rows. Keep a fixed left-aligned `rightColX`. Use dark text with `dropShadow = false` on the selected white highlight row.
6. **Vehicle God Mode:** `SetCarCanBeDamaged(false)` + `SetCarProofs(...)` alone still allowed visible dents/wear. Add `SetCarCanBeVisiblyDamaged(false)` + auto-heal (`FixCar` + `SetCarHealth(1000)` + `SetEngineHealth(1000.0f)`) when health dips below `1000`, and restore `SetCarCanBeVisiblyDamaged(true)` on `OFF`/exit/`Reset All`.
7. **Speed Boost stability gates:** Telemetry proved `IsCarInAirProper`, `IsCarUpright`, `IsVehicleOnAllWheels`, and `GetCarRoll` report accurately on `1.2.0.43`. **NEVER** call `SetCarForwardSpeed` while `inAir == true` or `!upright`, or vehicles launch sky-high over bumps. Keep boost focused on low/mid-range basic pickup with quadratic taper `(1 - speed/targetMax)^2` to avoid runaway surging.
8. **Bikes tuning:** Keep top bike speeds lower than hypercars (`40–48 m/s` Sport base) with crisp launch pickup and allow up to `35°` roll for normal leaning.
9. **Save-file/state safety:** `ResetAllToggles()` runs automatically on death, arrest, episode change, `gameTimer` regression, screen fade-in, online/network detection, and `OnKill()`.
10. **Loader lock safety:** `VersionCheck::ReadMainExeVersion()` reads `RT_VERSION` directly from `GetModuleHandleA(NULL)` via `FindResourceA`/`LoadResource`/`LockResource` inside `DllMain` — zero `version.dll` calls or disk I/O inside `DllMain`.
11. **Do NOT commit game files or third-party SDK zips to Git** — `.gitignore` excludes `deps/`, `build/`, `ready_to_install/`, `*.asi`, `*.dll`, `*.log`, and `ShreeTrainer_Favorites.ini`.

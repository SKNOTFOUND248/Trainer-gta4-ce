# Backup, Restore & Uninstall Guide — LibertyTrainer (GTA IV: CE 1.2.0.43)

> **Original game files modified:** **NONE.** `GTAIV.exe`, `dsound.dll`, `dinput8.dll` (`ExtendVidMem`), `plugins\GTAIV.EFLC.FusionFix.asi`, and all `.ide`/`.img`/`.rpf` files are left untouched.

---

## 1. Save Game & Settings Backup Created

Backup folder:
`D:\Games\Grand Theft Auto IV - The Complete Edition\_TrainerBackup\saves_20261225\`

### Backed-up files
| Backup Subfolder | Original Location | Files |
| :--- | :--- | :--- |
| `GTA_IV_0F74F4C4\` | `C:\Users\Shree\AppData\Roaming\Goldberg SocialClub Emu Saves\GTA IV\0F74F4C4\` | `ControlMap.dat` (756 B), `ProfileSettings` (1,032 B), `SGTA400` (1,982,878 B), `SGTA412` (1,982,878 B) |
| `Local_Settings\` | `C:\Users\Shree\AppData\Local\Rockstar Games\GTA IV\Settings\` | `Limits.dat` (246 B), `SETTINGS.CFG` (1,469 B), `XString.dat` (1,590 B) |

### Reference Hashes of Existing Game Binaries (Unchanged)
| File | Size (bytes) | SHA-256 |
| :--- | ---: | :--- |
| `GTAIV.exe` (`1.2.0.43`) | 17,422,976 | `F2139278A370493CC99993B6BAD4E033FE161DFB3A1B65E11BB87DA4F188242D` |
| `GTAIV.exe.original` | 17,422,976 | `B5A5F574209031DE7AAFD3B9944784C22AE3EC3031B283927FEA1917ED558FAB` |
| `dsound.dll` (Ultimate ASI Loader x86) | 2,160,128 | `6130a20e8298f81e77b35cb8ac1af70c32a693e241ccc579b09212accbaa13d0` |
| `dinput8.dll` (`ExtendVidMem`) | 40,960 | `da42d72c8b69e5586e86405559b6b1b1d275300b3c87e29e78a1d2f21494517e` |
| `plugins\GTAIV.EFLC.FusionFix.asi` | 257,536 | `997628044e28db40b17fe02f1e0a923c1ebdc9c74c42196be58c01698078ab5b` |

---

## 2. How to Restore Your Save Games

Close GTA IV completely, then run in PowerShell:

```powershell
Copy-Item -Path 'D:\Games\Grand Theft Auto IV - The Complete Edition\_TrainerBackup\saves_20261225\GTA_IV_0F74F4C4\*' -Destination 'C:\Users\Shree\AppData\Roaming\Goldberg SocialClub Emu Saves\GTA IV\0F74F4C4' -Force
Copy-Item -Path 'D:\Games\Grand Theft Auto IV - The Complete Edition\_TrainerBackup\saves_20261225\Local_Settings\*' -Destination 'C:\Users\Shree\AppData\Local\Rockstar Games\GTA IV\Settings' -Force
```

---

## 3. How to Uninstall Completely (Return Game to Original State)

Close GTA IV completely, then **delete only these added files** from `D:\Games\Grand Theft Auto IV - The Complete Edition\`:

- `ScriptHook.dll`
- `ScriptHook-LICENSE.txt` (if copied)
- `aCompleteEditionHook.asi`
- `LibertyTrainer.asi`
- `LibertyTrainer.log`
- `ShreeTrainer_Favorites.ini` (if created)
- `ScriptHook.log` (if created by ScriptHook)
- `_TrainerSource\` (optional — source code and build output only)
- `_TrainerBackup\` (optional — delete only when you no longer need your save backup)

**Do NOT delete:** `GTAIV.exe`, `GTAIV.exe.original`, `dsound.dll`, `dinput8.dll`, `plugins\GTAIV.EFLC.FusionFix.asi`, `plugins\GTAIV.EFLC.FusionFix.ini`, `binkw32.dll`, `socialclub.dll`, `orig_socialclub.dll`, `launc.dll`, `MTLX.dll`.

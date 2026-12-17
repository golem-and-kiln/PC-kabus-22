# Kabus 22 — 100% Portability & `User Data` Architecture Guide

## Overview

Both `Vanilla\` and `Modded\` inside **`<path/to/Kabus-22>`** are **100% portable and self-contained**:
- **Zero Host File Pollution:** Nothing is ever written to `%APPDATA%`, `%LOCALAPPDATA%`, `%USERPROFILE%\Documents`, `Saved Games`, or `<path/to/System32>` / `SysWOW64`.
- **Zero Registry Pollution:** Vanilla `K22.exe` only *reads* `HKLM\Software\Microsoft\Direct3D` (`RegOpenKeyA` / `RegQueryValueExA`), and our binary patch #1 on `Modded\kabus_rpc.dll` neutralizes `Discord_Register` / `Discord_RegisterSteamGame` so `HKCU\Software\Classes\discord-1082092401759367168` is never created on the host PC.
- **Zero Legacy Codec Installers Required:** Vanilla Kabus 22 required registering Intel Indeo 5 (`ir50_32.dll`) and `OggDS0995.exe` in `System32` to play AVI cutscenes. Patch 1.8.5 replaces all cutscenes under `_data\video\` and `_data\language\*\video\` with native Windows Media (`WMV9` / `ASF`) streams that decode out-of-the-box on clean Windows 10/11 machines.

---

## Portable ISO Extraction Details (`Vanilla\`)

`Vanilla\` was extracted directly from `backups\installers\pm-kab22.iso` (`K22_setup.exe` + `K22_setup-1a/1b/1c.bin`, Inno Setup 5.1.10) without executing any host installer:
1. Applied exact English (`Languages: "en"`) file mappings from `install_script.iss`:
   - `mdc,3.k22` -> `Vanilla\mdc.k22` (`000`)
   - `msc,3.k22` -> `Vanilla\msc.k22` (`000`)
   - `Kabus 22 Mode\ygm,1.k22` -> `Vanilla\Kabus 22 Mode\ygm.k22` (`000`)
2. Preserved `ir50_32.dll`, `OggDS0995.exe`, and `install_script.iss` strictly for archival reference inside `backups\installers\iso_redist\`.

---

## `Modded\User Data\` Redirection & Bridging Map

Every runtime file generated or updated by `Modded\K22_4GB.exe` is isolated inside `Modded\User Data\` via NTFS junctions, hardlinks, and post-exit sweeps in [`utilities/run-modded.cmd`](../run-modded.cmd) and [`utilities/apply_patches.ps1`](../apply_patches.ps1):

| Runtime Path (Engine View) | Bridged `User Data\` Path | Mechanism | Included in `mods\`? |
| :--- | :--- | :--- | :---: |
| `Modded\_data\saves\kysd.sav` & `kayit*.sav` | `Modded\User Data\Save\` | Directory Junction (`mklink /J`) | Empty `_data\saves\` dir only |
| `Modded\ftz.k22` *(total playtime)* | `Modded\User Data\Save\ftz.k22` | Hardlink + Post-exit copy | **No** (runtime player state) |
| `Modded\K22.ini` *(display mode & res)* | `Modded\User Data\Configs\K22.ini` | Hardlink (`mklink /H`) | **Yes** (Borderless Fullscreen default) |
| `Modded\options.k22` *(32-byte settings)* | `Modded\User Data\Configs\options.k22` | Hardlink (`mklink /H`) | **Yes** (32-bit color, English, dynamic res) |
| `Modded\rmo.k22` *(brightness state)* | `Modded\User Data\Configs\rmo.k22` | Hardlink + Post-exit copy | **No** (runtime state) |
| `Modded\acklog.txt` *(engine diagnostics)* | `Modded\User Data\Logs\acklog.txt` | Hardlink (`mklink /H`) | **No** (runtime log) |
| `Modded\shot_*` *(F6 screenshots)* | `Modded\User Data\Screenshots\` | Post-exit move | **No** (user media) |

---

## Why `options.k22` Was Re-Engineered (31 Bytes -> 32 Bytes)

Patch 1.8.5's `readme.txt` instructs users to *"delete the `options.k22` file"* because:
1. Vanilla's `options.k22` is **31 bytes** and begins with byte `0x02` (`GA_Cozunurluk = 2`, `1024x768`), which breaks Patch 1.8.5's dynamic widescreen UI scaling (`GA_Cozunurluk` **must** be `0`), and lacks byte `31` (`DD_Dil`, language index).
2. However, deleting `options.k22` entirely causes `GenelAyarlar.wdl` to fall back to `GA_RenkKalitesi = 0` (**16-bit color**, `16 + 0*16`), low light quality, and disabled anisotropic filtering on first boot.
3. `apply_patches.ps1` generates a clean **32-byte Patch 1.8.5 `options.k22`** (`GA_Cozunurluk = 0`, `GA_RenkKalitesi = 1` [32-bit color], max graphics quality flags, and `DD_Dil = 1` [English]) in both `mods\options.k22` and `Modded\User Data\Configs\options.k22`. Copying `mods\*` onto `Vanilla\` therefore overwrites `Vanilla\options.k22` cleanly in one step while maintaining 1:1 `Vanilla/ + mods/ == Modded/` parity.

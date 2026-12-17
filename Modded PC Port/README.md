# Kabus 22 — Portable Edition & Modding Workspace

A 100% portable, self-contained installation and modding workspace for **Kabus 22** (Son Isik, 2006 — Conitec Acknex A6.31 Engine), pre-integrated with **Multi-Version Patch v1.8.5** (`iseeeva`) and hardened for zero-host-pollution Windows 11 compatibility.

---

## Folder Guide

| Folder | Role |
| :--- | :--- |
| **`Vanilla/`** | **1) The Source (`READ-ONLY`)** — Pristine portable extraction from `pm-kab22.iso` (including the bonus *Kabus 22 Mode: Demolition Day* v1.5 arcade mode). |
| **`mods/`** | **2) The Mod Itself** — Pure 1:1 relative delta (`438` files). Copying `mods/*` over a fresh copy of `Vanilla/` produces `Modded/`. |
| **`Modded/`** | **3) The Mod Applied** — Active playable build (`K22_4GB.exe`) with all saves, configs, logs, and screenshots isolated inside `Modded/User Data/`. |
| **`backups/`** | Baseline `.bak` snapshots plus the preserved original ISO (`backups/installers/pm-kab22.iso`) and untouched `Kabus_22_Multi_Version_Patch_1.8.5/` package. |
| **`utilities/`** | Deterministic patcher (`apply_patches.ps1`), parity tools (`sync_mods.ps1`, `verify_mods_parity.ps1`), WRS unpacker (`unpack_wrs.ps1`), unpacked `.wdl` scripts & C++ plugin source (`reference_src/`), and [`utilities/docs/`](utilities/docs/k22_engine_architecture.md). |
| **`decompilation/`** | Isolated technical ledger ([`KABUS_22_TECHNICAL_NOTES.md`](decompilation/KABUS_22_TECHNICAL_NOTES.md)) and binary reverse-engineering workspace. |

---

## Included Hotfix & Portability Enhancements

- **Multi-Version Patch v1.8.5 Installed:**
  - Native widescreen & dynamic HUD scaling up to `3840x2160` (`4K`), configured to launch in **DPI-aware Borderless Fullscreen** at native monitor resolution (`K22.ini`).
  - **4GB Large-Address-Aware** executable (`K22_4GB.exe`).
  - **6-Language Support** (English, Deutsch, Turkish, Spanish, Polish, Russian — pre-configured to **English** & **32-bit color** out-of-the-box via a clean 32-byte `options.k22`).
  - **Windows 11 Native Cutscenes:** Replaces legacy Intel Indeo 5 (`ir50_32.dll`) AVI cutscenes with native `WMV9`/`ASF` video streams requiring zero system codec installs.
  - **First-Person Camera & Debug Hotkeys:**
    - `F5` — Toggle First-Person (FPS) camera for Demir & Ebru (RMB Aim / LMB Shoot enabled automatically in FPS mode)
    - `F1` — Toggle engine debug info
    - `F6` — Grant all weapons
    - `F7` — Restore max health & mana
- **Zero-Registry Discord RPC Hardening:** `kabus_rpc.dll` is binary-patched so `Discord_Register` never writes `HKCU\Software\Classes\discord-*` keys to the Windows Registry while keeping Discord Rich Presence functional.

---

## Launching & Rebuilding

- **Play Modded (Recommended):** Double-click **`Kabus-22.cmd`**
- **Play Vanilla Reference:** Double-click **`Kabus-22 (Vanilla).cmd`**
- **Rebuild & Verify Parity:** Double-click **`build.cmd`** (or run `.\utilities\verify_mods_parity.ps1`)

# Kabus 22 — Engine Architecture & Codebase Map

**Developer:** Son Isik Ltd. (2006–2008)  
**Engine:** Conitec **3D GameStudio / Acknex A6.31** (Direct3D 9.0c, DirectInput 8, DirectSound, C-Script `.wdl`)  
**Modded Hotfix Baseline:** **Kabus 22 Multi-Version Patch v1.8.5** by `iseeeva` + Zero-Registry Portability Hardening

---

## 1. Binary & Plugin Architecture

| Binary | Location | Size / Info | Role |
| :--- | :--- | :--- | :--- |
| **`K22_4GB.exe`** | `Modded\K22_4GB.exe` | `2,539,520` B (`LAA = True`) | **Primary Modded Executable.** Acknex A6.31 runtime patched for 4GB Large-Address-Aware virtual memory, up to `3840x2160` 4K resolution, WRS protection bypass (`0x004139BB`), and startup script `K22Widescreen`. |
| **`K22.exe`** | `Modded\K22.exe` (`Vanilla\K22.exe`) | `2,539,520` B (`2,347,008` B Vanilla) | Non-LAA Patch 1.8.5 executable (`Vanilla\K22.exe` SHA-256: `CC193C6B60419118E97F614D310FDF4D2EBB847819CEDB6E4B4F93F2FFCC4EBD`). |
| **`Kabus22.exe`** | `Vanilla\Kabus22.exe` | `1,244,972` B | Legacy 4:3 splash launcher (plays `Menu_sound\menu_fon.ogg`, invokes `K22.exe`). Bypassed by `Kabus-22.cmd` in favor of direct `K22_4GB.exe` boot. |
| **`kabus_dll.dll`** | `Modded\kabus_dll.dll` | `1,247,232` B | Acknex A6 plugin (`A6_DLLAPI`, source in `utilities\reference_src\iseeeva_kabus22\kabus_vs\`). Exposes `INI_GetVariable` / `INI_SetVariable` (`K22.ini`) and `DiscordRPC_*` functions to C-Script. |
| **`kabus_rpc.dll`** | `Modded\kabus_rpc.dll` | `307,720` B | Discord Rich Presence IPC client. Patched in `apply_patches.ps1` (`0x2183: EB 20`, `0x69B0: C3`, `0x6A30: C3`) so `Discord_Register` never writes `HKCU\Software\Classes\discord-*` keys to the host Registry. |
| **`RenkAyar.dll`** | `Vanilla\RenkAyar.dll` | `49,152` B | Original Acknex plugin (`dl_PaKaGa`, `dl_Reset`) controlling hardware/D3D brightness, contrast, and gamma ramps. |
| **`Kabus 22 Mode\`** | `Vanilla\Kabus 22 Mode\` | v1.5 Bonus Mode | Official standalone arcade survival bonus mode (*Demolition Day* / *Yikim Gunu*) included on the retail DVD (`K22_mode.exe` + `acknex.dll` + `K22_mode.wrs`). |

---

## 2. Resource Archives (`WRS2`) & Loose-File Override System

Acknex A6 packages scripts, 3D models (`.mdl`), BSP levels (`.wmb`), textures (`.pcx`, `.bmp`, `.tga`), and audio (`.wav`, `.ogg`) inside **`WRS2`** archives (filenames XOR-obfuscated with `0xA5` + LZSS payload compression):

1. **`K22Widescreen.wrs`** (`2.19 MB` — Modded Startup Archive):
   - Loaded first by `K22_4GB.exe` (`0x00221243` -> `"K22Widescreen"`).
   - Contains all **190 C-Script `.wdl` gameplay, AI, UI, camera, puzzle, weapon, and level scripts** (`K22Widescreen.wdl`, `GenelAyarlar.wdl`, `oyuncu2.wdl`, `cam.wdl`, `silah.wdl`, `LV_*.wdl`, etc.).
   - Already unpacked for instant clean-room inspection at `utilities\reference_src\wrs_unpacked\patch_185\`.
2. **`K22.wrs`** (`862 KB` — Vanilla Script Archive):
   - Mounted via `resource "k22.wrs";` on line 1 of `K22Widescreen.wdl`.
   - Unpacked for reference diffing at `utilities\reference_src\wrs_unpacked\vanilla_k22\` (182 `.wdl` files).
3. **`Kaynak.k22`** (`976 MB` — Master Game Asset Archive):
   - Mounted via `resource "kaynak.k22";` on line 2 of `K22Widescreen.wdl`.
   - Houses compiled `.wmb` level geometry, `.mdl` character/enemy/weapon models, `.tga`/`.pcx`/`.bmp` textures, and sound effects.
   - Can be extracted on demand using `utilities\unpack_wrs.ps1`.
4. **`_data\` Loose-File Hierarchy (Patch 1.8.5)**:
   - `_data\language\<lang>\{sound,subtitle,texture,video}\`: Loose `.ogg` voice lines, `.txt` subtitles (`general.txt`, `item_name.txt`, `item_subtitle1/2.txt`), `.pcx`/`.tga` localized UI graphics, and `.k22` localized WMV cutscenes for 6 languages (`english`, `deutsch`, `turkish`, `spanish`, `polish`, `russian`).
   - `_data\language\_resource\texture\{bmp,pcx}\`: Bitmap fonts (`*Font0..3.pcx`, `*DocFont0..3.bmp`).
   - `_data\video\`: Shared WMV9/ASF video streams (`kn_arg.k22`, `vkt.k22`) replacing Vanilla's legacy Intel Indeo 5 (`IV50`) `.avi` streams.
   - `_data\saves\`: Campaign save slots (`kysd.sav` index + `kayit*.sav` slots), bridged via NTFS junction to `Modded\User Data\Save\`.

### Loose-File Development Mode (`K22_NoWRS_4GB.exe`)
- `utilities\reference_src\iseeeva_kabus22\exe\K22_NoWRS_4GB.exe` runs unpacked `.wdl` scripts directly from the game root without requiring `K22Widescreen.wrs` repacking during rapid iteration.
- For production/packaged builds in `Modded\` and `mods\`, repack modified `.wdl` scripts into `K22Widescreen.wrs` using `utilities\reference_src\iseeeva_kabus22\kabus_tools\`.

---

## 3. C-Script (`.wdl`) Subsystem Map

| Script File(s) | Subsystem Responsibility |
| :--- | :--- |
| `K22Widescreen.wdl` | Entrypoint (`main`), `kabus_dll.dll` / `RenkAyar.dll` binding, `K22.ini` screen/borderless initialization (`dbg_screen_reset`), dynamic HUD/panel scaling. |
| `k22_dbg.wdl` | Built-in debug hotkeys (`F1` debug overlay, `F5` 1st-person FPS camera toggle for Demir/Ebru, `F6` grant all weapons, `F7` max health/mana). |
| `GenelAyarlar.wdl` | Input scancode/gamepad polling (`Tuslari_Esitle`), `options.k22` 32-byte binary settings serializer, save-count & playtime loader. |
| `oyuncu2.wdl` / `oyuncu2_ebru.wdl` / `koruyucu.wdl` | Playable character state machines, movement, animations, and combat for **Demir**, **Ebru**, and **Inzar**. |
| `cam.wdl` | Fixed survival-horror cameras, dynamic follow cameras, and Patch 1.8.5 FPS camera mode (`fps_cam_enabled`). |
| `silah.wdl` / `koru_buyuler.wdl` | Firearms, ammo, aiming, reload logic, and Inzar's supernatural abilities/mana powers. |
| `ari_yara.wdl`, `atilgan_yara.wdl`, `babayaro_yara.wdl`, `cino_yara.wdl`, `duma_yara.wdl`, `klasik_yara.wdl`, `zipleyen_yara.wdl`, `boss.wdl`, `seytan.wdl` | Creature & boss AI behaviors, hitboxes, damage tables, and sound cues. |
| `BUL_*.wdl` (`Board`, `Kordinat`, `Renkler`, `Saat`, `Salter`, `Tahta`) | Interactive survival-horror puzzle mini-games. |
| `Yeni_Oyun_Deger.wdl` & `YukleMenu.wdl` | Save/load serializer (`_data\saves\kayit*.sav` & `kysd.sav`) and level state persistence. |
| `LV_*.wdl` & `LevelYonetim.wdl` | Per-room entity spawners, triggers, camera zone handoffs, and level transitions. |

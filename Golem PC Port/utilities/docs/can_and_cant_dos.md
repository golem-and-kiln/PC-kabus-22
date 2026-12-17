# Kabus 22 — Modding Can & Can't Dos (Technical Boundaries Guide)

This guide categorizes modding vectors for **Kabus 22 (Acknex A6.31 + Patch v1.8.5)** using a practical traffic-light system.

---

## 🟢 GREEN LIGHT (100% Full Control / Plaintext & Loose Assets)

1. **All Gameplay, Camera, Combat, Weapon, Enemy AI & UI Logic (`190` `.wdl` C-Scripts)**:
   - Unlike compiled C++ engines where gameplay rules are locked inside stripped binaries, **100% of Kabus 22's game logic is plaintext Acknex C-Script (`.wdl`)** inside `K22Widescreen.wrs` (already unpacked in `utilities\reference_src\wrs_unpacked\patch_185\`).
   - Player speed, FPS vs. fixed horror cameras (`cam.wdl`), weapon damage/ammo/fire rates (`silah.wdl`), enemy HP/aggression (`*_yara.wdl`), inventory UI (`Envantermenu.wdl`), puzzles (`BUL_*.wdl`), and level entity spawns (`LV_*.wdl`) can all be edited in plain text and tested directly with `K22_NoWRS_4GB.exe` or repacked into `K22Widescreen.wrs`.
2. **Display Mode & Native Widescreen Resolution (`K22.ini`)**:
   - Windowed (`0`), Exclusive Fullscreen (`1`), and Borderless Fullscreen (`2`) plus custom or native monitor resolutions up to `3840x2160` are controlled directly via `K22.ini`.
3. **Subtitles, Item Descriptions, Fonts, Localized UI Textures & Voice Audio (`_data\language\`)**:
   - Plaintext `.txt` files (`general.txt`, `item_name.txt`, `item_subtitle1.txt`, `item_subtitle2.txt`), loose `.ogg` dialogue audio, `.tga`/`.pcx` menu textures, and `.bmp`/`.pcx` bitmap fonts under `_data\language\` load directly from loose folders without archive repacking.
4. **Cutscene Videos (`_data\video\` & `_data\language\<lang>\video\`)**:
   - Standard ASF/WMV9 video streams renamed to `.k22` play natively via Windows Media / DirectShow.
5. **Custom C++ Engine Extensions (`kabus_dll.dll` / Acknex `adll.h` SDK)**:
   - Complete Visual Studio C++ plugin source and Acknex A6.31 SDK headers/libs (`adll.h`, `adll.lib`) live in `utilities\reference_src\iseeeva_kabus22\kabus_vs\`. New native Win32/C++ functions can be exported with `KABUS_API` and declared via `dllfunction` in `.wdl` scripts.

---

## 🟡 YELLOW LIGHT (Doable, Requires Archive Repacking or Binary/3D Tooling)

1. **Replacing 3D Models (`.mdl`), Textures, & Sounds Inside `Kaynak.k22` (`976 MB` WRS2)**:
   - Unpacking `Kaynak.k22` works out-of-the-box via `utilities\unpack_wrs.ps1` (`gamestudio.bms`).
   - Acknex `.mdl` (MDL7) models require 3D GameStudio MED or Blender MDL7 import/export scripts to edit skeletal meshes/animations cleanly, and loose overrides or `kabus_tools` WRS repacking to deploy.
2. **DirectX 9 Post-Processing / Modern Shaders (DXVK / D3D9 Hooking)**:
   - Acknex A6.31 uses fixed-function Direct3D 9 (`Direct3DCreate9`) plus early shader effects. Injecting modern ambient occlusion, bloom, or custom post-FX requires either a `d3d9.dll` wrapper (DXVK / ReShade) or a MinHook D3D9 `EndScene`/`Present` hook inside `kabus_dll.dll`.
3. **Acknex C-Script Language Constraints**:
   - Acknex A6 C-Script (`.wdl`) is **not** full ANSI C or Lite-C: variables use fixed-point `var` (`22.10` fixed-point math, range roughly `-2,097,152` to `+2,097,151` with `0.001` precision!), arrays are flat 1D `var` arrays, and blocking loops require `wait(1);` to yield back to the Acknex scheduler each frame.

---

## 🔴 RED LIGHT (Hard Engine Boundaries / Impractical)

1. **Modifying Pre-Compiled `.wmb` BSP Level Geometry & Lightmaps Without Original `.wmp` Map Sources**:
   - Compiled `.wmb` BSP levels inside `Kaynak.k22` bake static collision hulls, PVS visibility portals, and static lightmaps. While entity placement (`LV_*.wdl`) and runtime `ent_create` props are 100% scriptable (🟢 Green), carving new rooms or rebuilding static BSP lightmaps without Son Isik's original WED `.wmp` source files is impractical.
2. **64-Bit Executable Porting**:
   - Acknex A6.31 (`K22_4GB.exe`, `RenkAyar.dll`, `adll.lib`) is strictly 32-bit x86 using 32-bit `var` fixed-point pointers in C-Script. With `IMAGE_FILE_LARGE_ADDRESS_AWARE` (`K22_4GB.exe`) providing a full 4 GB address space on 64-bit Windows, x64 recompilation is both impossible without Conitec's proprietary A6 engine source and unnecessary.
3. **Resolutions Below `1280x720` on Patch 1.8.5**:
   - `K22Widescreen.wdl` (`dbg_screen_reset`) intentionally enforces a `1280x720` minimum (`Widescreen fix does not support below 1280x720`) because HUD and font panels scale relative to HD widescreen baselines.

---

## Quick-Reference Summary Checklist

| Modding Target | Status | Primary Mechanism / File |
| :--- | :---: | :--- |
| Camera modes (Fixed vs. OTS vs. FPS) | 🟢 **GREEN** | `cam.wdl` + `F5` toggle (`K22Widescreen.wrs`) |
| Player movement, combat, weapons & magic | 🟢 **GREEN** | `oyuncu2*.wdl`, `koruyucu.wdl`, `silah.wdl`, `koru_buyuler.wdl` |
| Enemy & boss AI, health & damage | 🟢 **GREEN** | `*_yara.wdl`, `boss.wdl`, `seytan.wdl` |
| Level entity spawns, items & puzzles | 🟢 **GREEN** | `LV_*.wdl`, `Nesneler.wdl`, `BUL_*.wdl` |
| Subtitles, UI strings, fonts & dubbing | 🟢 **GREEN** | `_data\language\<lang>\` (loose `.txt`, `.ogg`, `.tga`, `.pcx`) |
| New native C++ functions / Win32 APIs | 🟢 **GREEN** | `kabus_dll.dll` (`adll.h` plugin SDK) |
| Character / weapon `.mdl` mesh swaps | 🟡 **YELLOW** | Unpack `Kaynak.k22` + Acknex MDL7 tooling |
| Custom D3D9 post-FX / Vulkan translation | 🟡 **YELLOW** | DXVK `d3d9.dll` or MinHook `Present` hook |
| Rebuilding static `.wmb` BSP room geometry | 🔴 **RED** | Baked BSP/PVS/lightmaps (use `ent_create` props in `LV_*.wdl` instead) |

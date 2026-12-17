<div align="center">
  <h1>Kabus 22 (PC)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src="Kiln%20Decomp/docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="Kiln%20Decomp/docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="Kiln%20Decomp/docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

---

**`kabus22pc`** splits the clean vanilla decompilation and the native PC port / mods into two unmistakable top-level folders for **Kabus 22** (PC):

| Folder | Purpose |
|---|---|
| **[`Kiln Decomp/`](Kiln%20Decomp/)** | Clean-room vanilla semantic C99 decompilation (`src/`, `include/`, `config/`, `docs/`, `bridge/`) &mdash; kept strictly separate from PC port changes and mods so researchers can inspect or appraise the vanilla decomp directly. |
| **[`Golem PC Port/`](Golem%20PC%20Port/)** | Native PC port source, HAL, patches, CMake build configuration, and siloed `mods/` built with **Kiln** for **Golem**. |

Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and hardware documentation live under **`Kiln Decomp/`**, while the native PC port source and mods live under **`Golem PC Port/`**.

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- **C99 Source Units:** `121` clean files (`67,205` lines, `0` lint findings)
- **Functions & Symbols:** `1,585` semantic C99 functions / `5,841` named symbols
- **Recovered Types:** `975` structs / `7,418` named fields / `2,028` named globals

## Subsystem Map (`Kiln Decomp/src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`Kiln Decomp/src/game/app/`](Kiln%20Decomp/src/game/app/) | 7 | Application entry point, windowing, and platform loop |
| [`Kiln Decomp/src/game/audio/`](Kiln%20Decomp/src/game/audio/) | 6 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`Kiln Decomp/src/game/collision/`](Kiln%20Decomp/src/game/collision/) | 11 | Collision subsystem routines and state |
| [`Kiln Decomp/src/game/core/`](Kiln%20Decomp/src/game/core/) | 14 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`Kiln Decomp/src/game/entity/`](Kiln%20Decomp/src/game/entity/) | 14 | Entity subsystem routines and state |
| [`Kiln Decomp/src/game/math/`](Kiln%20Decomp/src/game/math/) | 6 | Vector, matrix, interpolation, and math helpers |
| [`Kiln Decomp/src/game/network/`](Kiln%20Decomp/src/game/network/) | 3 | Network subsystem routines and state |
| [`Kiln Decomp/src/game/physics/`](Kiln%20Decomp/src/game/physics/) | 19 | Physics subsystem routines and state |
| [`Kiln Decomp/src/game/render/`](Kiln%20Decomp/src/game/render/) | 18 | Scene rendering, particle emitters, lighting, and draw queues |
| [`Kiln Decomp/src/game/script/`](Kiln%20Decomp/src/game/script/) | 11 | Event scripts, stage triggers, and object state controllers |
| [`Kiln Decomp/src/game/vfs/`](Kiln%20Decomp/src/game/vfs/) | 12 | Vfs subsystem routines and state |

## Golem PC Port Contents (`Golem PC Port/`)

Portable Edition scripts (utilities/*.ps1, utilities/*.cmd), engine architecture notes (utilities/docs/), and patcher setup for **Kabus 22** (Win32).

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.

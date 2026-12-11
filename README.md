<div align="center">
  <h1>Kabus 22 (PC) — Golem Project</h1>
  <p>
    <img src="docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
</div>

---

**`kabus22-golem`** is the Golem repository for **Kabus 22** — Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and Acknex engine notes for **Kabus 22** (Win32).

> **Start Here:** New to this codebase? Read the plain-English **[Explorer's Guide (`docs/GUIDE.md`)](docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Current Progress

- **C99 Source Units:** `121` clean files (`67,205` lines, `0` lint findings)
- **Functions & Symbols:** `1,585` semantic C99 functions / `5,820` named symbols
- **Recovered Types:** `975` structs / `7,418` named fields / `2,028` named globals

## Subsystem Map (`src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`src/game/app/`](src/game/app/) | 7 | App subsystem routines and state |
| [`src/game/audio/`](src/game/audio/) | 6 | Sound banks, DirectSound / PC audio mixer channels, voice streams, and music playback |
| [`src/game/collision/`](src/game/collision/) | 11 | Collision subsystem routines and state |
| [`src/game/core/`](src/game/core/) | 14 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`src/game/entity/`](src/game/entity/) | 14 | Entity subsystem routines and state |
| [`src/game/math/`](src/game/math/) | 6 | Vector, matrix, interpolation, and 3D vector/matrix math helpers |
| [`src/game/network/`](src/game/network/) | 3 | Network subsystem routines and state |
| [`src/game/physics/`](src/game/physics/) | 19 | Physics subsystem routines and state |
| [`src/game/render/`](src/game/render/) | 18 | Scene rendering, particle emitters, lighting, and draw queues |
| [`src/game/script/`](src/game/script/) | 11 | Event scripts, stage triggers, and object state controllers |
| [`src/game/vfs/`](src/game/vfs/) | 12 | Vfs subsystem routines and state |

## Repository Structure

- `src/game/` — Clean-room semantic C99 source units organized by subsystem
- `include/` — Game, engine, and subsystem header files
- `config/` — Symbol tables (`symbol_addrs.txt`), function catalogs, and override manifests
- `docs/` — Explorer's Guide (`GUIDE.md`), architecture notes, hardware atlases, and progress badges
- `bridge/` — Auto-generated ABI glue connecting C99 units to a local recompiler (no manual editing needed)

## PC Port & Golem Play

This initial publication contains the clean-room semantic C99 decompilation only; standalone Golem mods / wrapper enhancements for **Kabus 22** and **Golem Play** releases will be added separately.

## Legal & Clean-Room Notice

This is an unofficial clean-room project and is not affiliated with or endorsed by the original publisher or rights holders.

This repository contains **no copyrighted game assets, retail binaries, raw disassembly, or proprietary SDK files**.

Supply your own legally owned Windows copy of **Kabus 22** to run locally.

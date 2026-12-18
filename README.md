<div align="center">
  <h1>Kabus 22 (PC)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src=".github/badges/badge-decomp.svg" alt="Decomp Status" />
    <img src=".github/badges/badge-pc-port.svg" alt="PC Port Status" />
    <br />
    <img src=".github/badges/badge-playable.svg" alt="Playable" />
    <img src=".github/badges/badge-finished.svg" alt="Finished" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><img src="https://raw.githubusercontent.com/Golem-and-Kiln/golem/main/src/Assets/golem-logo.png" alt="Golem Logo" width="80" /></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

> [!IMPORTANT]
> **Not a Vanilla Recomp:** This is a **heavily modded PC port** built to the personal standards of [SheeshFr](https://github.com/sheeshfr), the author of all these projects. **Do not come looking for a vanilla experience.** If this game doesn't have a vanilla recomp yet and you want one, I am not going to make a vanilla PC port for you — use **[Kiln](https://github.com/Golem-and-Kiln/kiln)** to make it yourself.

---

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`kiln_decomp/docs/GUIDE.md`)](kiln_decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- 121 files totaling 67,205 lines of code
- 1,585 functions with 5,841 symbols named
- 975 structs, 7,418 fields, 2,028 globals

| Folder | Files | Purpose |
|---|---:|---|
| [`kiln_decomp/src/game/app/`](kiln_decomp/src/game/app/) | 7 | Application entry point, windowing, and platform loop |
| [`kiln_decomp/src/game/audio/`](kiln_decomp/src/game/audio/) | 6 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`kiln_decomp/src/game/collision/`](kiln_decomp/src/game/collision/) | 11 | Collision subsystem routines and state |
| [`kiln_decomp/src/game/core/`](kiln_decomp/src/game/core/) | 14 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`kiln_decomp/src/game/entity/`](kiln_decomp/src/game/entity/) | 14 | Entity subsystem routines and state |
| [`kiln_decomp/src/game/math/`](kiln_decomp/src/game/math/) | 6 | Vector, matrix, interpolation, and math helpers |
| [`kiln_decomp/src/game/network/`](kiln_decomp/src/game/network/) | 3 | Network subsystem routines and state |
| [`kiln_decomp/src/game/physics/`](kiln_decomp/src/game/physics/) | 19 | Physics subsystem routines and state |
| [`kiln_decomp/src/game/render/`](kiln_decomp/src/game/render/) | 18 | Scene rendering, particle emitters, lighting, and draw queues |
| [`kiln_decomp/src/game/script/`](kiln_decomp/src/game/script/) | 11 | Event scripts, stage triggers, and object state controllers |
| [`kiln_decomp/src/game/vfs/`](kiln_decomp/src/game/vfs/) | 12 | Vfs subsystem routines and state |

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.

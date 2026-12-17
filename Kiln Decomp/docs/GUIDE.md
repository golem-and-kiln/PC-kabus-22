# Kabus 22 â€” Explorer's Guide

A plain-English map of the **Kabus 22** semantic C99 codebase for researchers, modders, and contributors.

## Quick Stats

- **Source Units:** `121` C99 files (`67,205` lines, `0` readability lint findings)
- **Functions & Symbols:** `1,585` lifted functions / `5,820` named symbols
- **Recovered Types:** `975` structs, `7,418` named fields, `2,028` named globals

## Where to Find Things (`src/game/`)

| Subsystem | Files | What It Controls | Example Entry Points |
|---|---:|---|---|
| [`app/`](../src/game/app/) | 7 | App subsystem routines and state | `CAcknexApp_EndD3DScene`, `CAcknexApp_GetD3DFormatBytesPerPixel`, `CAcknexApp_GetD3DFormatChannelBits` |
| [`audio/`](../src/game/audio/) | 6 | Sound banks, SPU2 channels, voice streams, and music playback | `Acknex_CdTrackImpl`, `Acknex_CdStartImpl`, `Acknex_ProcessDirectShowEvents` |
| [`collision/`](../src/game/collision/) | 11 | Collision subsystem routines and state | `Acknex_ResetBaseCollisionObjectVTable`, `Acknex_UpdateTraceCollisionMargin`, `Acknex_InitCollisionAABBProxy` |
| [`core/`](../src/game/core/) | 14 | Core engine tasks, draw slots, overlays, and mesh submission | `Acknex_AllocateObjectHeader`, `Acknex_RegisterBitmapSymbol`, `Acknex_RegisterSkillSymbol` |
| [`entity/`](../src/game/entity/) | 14 | Entity subsystem routines and state | `Acknex_IsClientNetworkSendReady`, `Acknex_GetContactVectorElementCount`, `Acknex_SelectActiveEntityMeshFrame` |
| [`math/`](../src/game/math/) | 6 | Vector, matrix, interpolation, and VU0 math helpers | `AcknexApi_Vector3Length`, `AcknexApi_Sinv`, `AcknexApi_Cosv` |
| [`network/`](../src/game/network/) | 3 | Network subsystem routines and state | `CDPlayNetMgr_ResetVtblForDtor`, `CDPlayNetMgr_InitVtbl`, `CDPlayNetMgr_ConstructBaseComObject` |
| [`physics/`](../src/game/physics/) | 19 | Physics subsystem routines and state | `CPhysicsOde_GetColliderHeaderConstant21`, `CPhysicsOde_CatchReserveColliderVector`, `CPhysicsOde_UnwindSphereTreeNodeBuffer` |
| [`render/`](../src/game/render/) | 18 | Scene rendering, particle emitters, lighting, and draw queues | `Acknex_GetTotalMaterialsBufferSize`, `Acknex_ComputeMeshVertexAddress`, `Acknex_PackFixedPointRgbColor` |
| [`script/`](../src/game/script/) | 11 | Event scripts, stage triggers, and object state controllers | `CCScriptVM_NoOpStub`, `CCScriptVM_FindMaterialByLinkHandle`, `CCScriptVM_PopulateNodeVectorList` |
| [`vfs/`](../src/game/vfs/) | 12 | Vfs subsystem routines and state | `AcknexApi_FileVarRead`, `AcknexApi_FileVarWrite`, `Acknex_SeekSaveBufferOffset` |

## Repository Layout Explained

- **`src/game/`** â€” The readable C99 game code, organized by subsystem folder. Every file is standard C99 with named functions, structs, and fields.
- **`include/`** â€” Header files (`*.h`) defining recovered game structs, constants, and function prototypes, mirroring `src/game/`.
- **`config/symbol_addrs.txt`** â€” Master address-to-name map (`Symbol = 0xADDR;`) for every function and global variable. Ideal for importing into Ghidra or Binary Ninja.
- **`bridge/`** â€” Auto-generated ABI glue (`semantic_bridge.c` / `.h`) that connects these C99 functions to a local static recompiler. You do **not** need to read or edit these files to understand the game.
- **`docs/`** â€” Progress telemetry (`progress/`), hardware/memory documentation, and this guide.

## Browsing & Local Syntax Check

- **Search a function or global address:** look up any name in `config/symbol_addrs.txt` (or `config/functions_catalog.json`).
- **Compile-check any C file locally** (requires Clang):

```sh
clang -std=gnu99 -fsyntax-only -Wall -Wextra -Werror -Iinclude -Isrc/game src/game/<subsystem>/<file>.c
```


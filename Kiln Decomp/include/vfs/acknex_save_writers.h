#ifndef K22_VFS_ACKNEX_SAVE_WRITERS_H
#define K22_VFS_ACKNEX_SAVE_WRITERS_H

/* =========================================================================
 * Save-Game Section Writers (Post-free SerializeFullGameSaveState Helpers)
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/acknex_save_io_ext.h"

#define K22_BSP_REGION_ELEM_A_BYTES  36
#define K22_BSP_REGION_ELEM_B_BYTES  24

#pragma pack(push, 4)

typedef struct K22BspCollisionRegion {
    u8  pad_0x00[0x18];
    s32 count_a;
    u8  pad_0x1C[0x0C];
    s32 count_b;
    u8  payload[1];
} K22BspCollisionRegion;

typedef struct K22BspCollisionState {
    u8                     pad_0x00[0x20];
    s32                    region_count;
    K22BspCollisionRegion *regions_base;
} K22BspCollisionState;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22BspCollisionRegion, count_a) == 0x18, "K22BspCollisionRegion.count_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspCollisionRegion, count_b) == 0x28, "K22BspCollisionRegion.count_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspCollisionRegion, payload) == 0x2C, "K22BspCollisionRegion.payload mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspCollisionState, region_count) == 0x20, "K22BspCollisionState.region_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspCollisionState, regions_base) == 0x24, "K22BspCollisionState.regions_base mismatch");

/* Module functions (matching prototypes in vfs/acknex_save_io_ext.h) */
void Acknex_SaveMaterialsToSaveGame(void);
void Acknex_SerializePersistentVariables(void);
void Acknex_WriteSavegamePointerFixups(void);
void Acknex_SaveObjectPositions(void);
void Acknex_SaveAllScriptVariables(void);
void Acknex_SaveScriptEventCallbacks(void);
void Acknex_SaveViewsPanelsAndTexts(u32 save_flags);
void Acknex_SaveInputAndViewState(void);
void Acknex_WriteViewsToSaveBuffer(void);
void CCollisionBsp_SaveBspCollisionState(void);

#endif /* K22_VFS_ACKNEX_SAVE_WRITERS_H */

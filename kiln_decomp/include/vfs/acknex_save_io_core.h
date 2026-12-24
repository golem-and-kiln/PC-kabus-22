#ifndef K22_VFS_ACKNEX_SAVE_IO_CORE_H
#define K22_VFS_ACKNEX_SAVE_IO_CORE_H

/* =========================================================================
 * Save-Game Buffer Primitives, Size Calculators, File Hashing & Loaders
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/save_lzss.h"

#define K22_VAR_SAVE_FLAG            0x01000000U
#define K22_VAR_INDEX_MASK           0x000FFFFFU
#define K22_SYM_SKILL_SAVED_MASK     0x000000C0U
#define K22_SYM_SKIP_SAVE_MASK       0x00000008U
#define K22_SYM_SKIP_POS_MASK        0x00000044U
#define K22_STR_SAVE_ACTIVE_MASK     0x00000001
#define K22_STR_SKIP_SAVE_MASK       0x00000020
#define K22_SAVED_VIEW_RECORD_SIZE   0x7C
#define K22_SAVED_MATERIAL_BYTES     0xF0U
#define K22_VALIDATION_BLOCK_COUNT   0x1000
#define K22_VALIDATION_NIBBLE_MASK   0x1FU
#define K22_VALIDATION_HI_BITS_MASK  0x07U
#define K22_VALIDATION_MID1_MASK     0xE0U
#define K22_VALIDATION_MID2_MASK     0x1C0U
#define K22_VALIDATION_MID3_MASK     0x38U
#define K22_APP_NAME_COPY_LEN        0x14U

#pragma pack(push, 4)

typedef struct K22ScriptVar {
    u32                  flags_and_id;
    struct K22ScriptVar *next;
    char                *name;
    var                  count_var;
    var                  data[1];
} K22ScriptVar;

typedef struct K22ScriptSymbol {
    char                   *name;
    var                     vec[3];
    struct K22ScriptSymbol *next;
    u32                     flags;
} K22ScriptSymbol;

typedef struct K22MeshSubNode {
    struct K22MeshSubNode *next;
} K22MeshSubNode;

typedef struct K22MeshOwner {
    AcknexTypesC_LINK          link;
    K22MeshSubNode *sub_head;
    u32             reserved_10;
    u32             reserved_14;
    s32             num_verts;
    u32             mesh_state;
    s32             num_tris;
} K22MeshOwner;

typedef struct K22MeshStateEntry {
    struct K22MeshStateEntry *next;
    K22MeshOwner             *owner;
    u32                       state_flags;
    K22MeshSubNode           *sub_node;
    K22MeshSubNode           *sub_next;
    AcknexTypesENTITY                   *entity_a;
    AcknexTypesENTITY                   *entity_b;
    u32                       vert_slots[4];
    u32                       tri_data[1];
} K22MeshStateEntry;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptVar, count_var) == 0x0C, "K22ScriptVar.count_var mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptVar, data) == 0x10, "K22ScriptVar.data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptSymbol, next) == 0x10, "K22ScriptSymbol.next mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptSymbol, flags) == 0x14, "K22ScriptSymbol.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshOwner, sub_head) == 0x0C, "K22MeshOwner.sub_head mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshOwner, num_verts) == 0x18, "K22MeshOwner.num_verts mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshOwner, num_tris) == 0x20, "K22MeshOwner.num_tris mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshStateEntry, tri_data) == 0x2C, "K22MeshStateEntry.tri_data mismatch");

extern K22View *g_view_list_head;

s32 Acknex_ValidateEngineLicenseSignature(void);

void Acknex_SeekSaveBufferOffset(s32 offset);
u8  *Acknex_AdvanceSaveBufferPointer(s32 offset);
void Acknex_UnloadDynamicLibrary(void);
s32  Acknex_CalcSavedScriptStructuresBufferSize(void);
s32  Acknex_CalcSavedVarArraysBufferSize(void);
s32  Acknex_CalcSavedBmapsBufferSize(void);
void Acknex_ReadFromSaveBuffer(void *dst, u32 byte_count);
s32  Acknex_CalcSavedObjectPositionsBufferSize(void);
s32  Acknex_CalcSavedStringsBufferSize(void);
s32  Acknex_GetFileLengthByPath(const char *filepath);
s32  Acknex_VerifyEngineFileIntegrity(s32 skip_check);
u32  Acknex_FindFileInSearchPaths(const char *filename, void *find_data);
s32  Acknex_ComputeFileChecksum(const char *filepath);
s32  Acknex_CalculateEntityMeshSaveBufferSize(void);
u32  Acknex_ComputeFileValidationKey(const u8 *header_buf, u32 file_size);
void Acknex_FreeSaveBuffer(void);
u32  Acknex_LoadMaterialsFromSaveGame(void);
u32  Acknex_LoadSavedObjectPositions(void);

#endif /* K22_VFS_ACKNEX_SAVE_IO_CORE_H */

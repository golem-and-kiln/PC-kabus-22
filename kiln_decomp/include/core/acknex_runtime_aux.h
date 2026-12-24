#ifndef K22_CORE_ACKNEX_RUNTIME_AUX_H
#define K22_CORE_ACKNEX_RUNTIME_AUX_H

/* =========================================================================
 * Auxiliary Core Acknex Runtime: Object Headers, Symbols, Paths & Bone Blend
 * ========================================================================= */

#include "engine_globals.h"
#include "core/acknex_runtime_core.h"
#include "core/acknex_runtime_extra.h"
#include "vfs/model_loader.h"

#ifndef K22_COM_CALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif
#endif

/* Symbol & object allocation constants */
#define K22_AUX_SYM_TYPE_SKILL           9
#define K22_AUX_SYM_TYPE_ACTION          12
#define K22_AUX_OBJ_HDR_STATE_INIT       2U
#define K22_AUX_OBJ_HANDLE_ID_MASK       0x000FFFFFU
#define K22_AUX_ACTION_ALLOC_BYTES       0x18U
#define K22_AUX_ACTION_DEFAULT_TYPE      99U

/* Search path / resource folder constants */
#define K22_AUX_PATH_SLOT_MAX            30

/* Model bone animation interpolation constants */
#define K22_MODEL_BONE_FLAG_MASK         0xA0U
#define K22_MODEL_BONE_MATRIX_FLOATS     16
#define K22_MODEL_ASSET_UPDATED_BIT      0x00000400U
#define K22_ENTITY_ANIM_DIRTY_BIT        0x04000000U

#pragma pack(push, 4)

typedef struct K22RuntimeObjHeader {
    u32                         handle_id;
    struct K22RuntimeObjHeader *next;
    const char                 *name;
} K22RuntimeObjHeader;

typedef struct K22ActionScriptObj {
    struct K22ActionScriptObj *next;
    u32                        action_type;
    const char                *name;
    u32                        reserved_0c;
    void                      *entry_ptr;
    u32                        reserved_14;
} K22ActionScriptObj;

typedef struct K22ModelAssetHeader {
    u32  reserved_00[8];
    u32  flags;
    u32  reserved_24[3];
    u32 *model_data;
} K22ModelAssetHeader;

typedef struct K22ModelBoneState {
    u32 reserved_00;
    s32 dirty_flag;
    u32 reserved_08[3];
    f32 mat_prev[K22_MODEL_BONE_MATRIX_FLOATS];
    f32 mat_cur[K22_MODEL_BONE_MATRIX_FLOATS];
} K22ModelBoneState;

typedef struct K22AnimEntity {
    u8                   pad_0x0000[0x0488];
    K22ModelAssetHeader *model_asset;
    u8                   pad_0x048C[0x00F8];
    u32                  anim_flags;
    u32                  reserved_0588[2];
    void                *bone_slot_base;
} K22AnimEntity;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ActionScriptObj) == 0x18, "K22ActionScriptObj must be 24 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelAssetHeader, flags) == 0x20, "K22ModelAssetHeader.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelAssetHeader, model_data) == 0x30, "K22ModelAssetHeader.model_data mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ModelBoneState) == 0x94, "K22ModelBoneState must be 148 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelBoneState, mat_prev) == 0x14, "K22ModelBoneState.mat_prev mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelBoneState, mat_cur) == 0x54, "K22ModelBoneState.mat_cur mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimEntity, model_asset) == 0x488, "K22AnimEntity.model_asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimEntity, anim_flags) == 0x584, "K22AnimEntity.anim_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimEntity, bone_slot_base) == 0x590, "K22AnimEntity.bone_slot_base mismatch");

/* Cross-module engine prototypes present in symbol_addrs.txt */
K22ModelBoneState *CWorldEntityMgr_GetOrBuildEntityBoneBuffer(K22AnimEntity *entity);
f32 *K22_COM_CALL  mw_proc_0047d309(f32 *out_mat, const f32 *mat_a, const f32 *mat_b);

/* Module functions */
AcknexTypesVIEW *Acknex_AllocateObjectHeader(
    const char *name,
    s32 sym_type,
    u32 type_tag,
    u32 struct_size,
    void **list_head);
s32   Acknex_RegisterBitmapSymbol(const char *name);
s32   Acknex_RegisterSkillSymbol(const char *name);
u32   Acknex_AddFolderOrAddResource(const char *path, s32 is_resource);
void  Acknex_InterpolateModelFrameVertices(
    K22AnimEntity *entity,
    const K22ModelAnimFrame *cur_frame,
    const K22ModelAnimFrame *next_frame,
    f32 frame_frac,
    f32 blend_weight,
    s32 additive_flag);

#endif /* K22_CORE_ACKNEX_RUNTIME_AUX_H */

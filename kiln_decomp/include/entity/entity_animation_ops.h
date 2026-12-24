#ifndef K22_ENTITY_ENTITY_ANIMATION_OPS_H
#define K22_ENTITY_ENTITY_ANIMATION_OPS_H

/* =========================================================================
 * Model / Terrain Skin Selection, Detail Texture & D3D Texture Upload Ops
 * ========================================================================= */

#include "engine_globals.h"

#define K22_OPS_ASSET_FLAG_SPRITE          0x00000040U
#define K22_OPS_ASSET_FLAG_TERRAIN         0x00000080U
#define K22_OPS_BSP_CAPS_MULTITEX_OK       0x00000010U
#define K22_OPS_ENTITY_SKIN_NO_ALPHA       0x00001000U

#pragma pack(push, 4)

typedef struct K22OpsBmap {
    u32   id_or_invalid;
    u32   pad_0x0004;
    void *owner_asset;
    s32   width;
    s32   height;
    s32   bytespp;
    void *ptr;
    u8   *pixels;
    u32   flags;
    void *d3dtex;
    u8    pad_0x0028[0x38];
} K22OpsBmap;

typedef struct K22OpsSpriteSet {
    s32         asset_type;
    s32         frame_width;
    s32         frame_height;
    s32         frame_count;
    K22OpsBmap *frames[1];
} K22OpsSpriteSet;

typedef struct K22OpsModelMetrics {
    s32 pad_0x0000[12];
    s32 num_skins;
} K22OpsModelMetrics;

typedef struct K22OpsModelData {
    s32 metrics_offset;
    s32 first_frame_offset;
    s32 num_frames;
    s32 frame_stride;
    s32 first_bone_frame_offset;
    s32 num_bone_frames;
    s32 bones_offset;
    s32 num_bones;
    s32 skins_offset;
    s32 num_skins;
} K22OpsModelData;

typedef struct K22OpsAssetDesc {
    char  name[32];
    u32   flags;
    u8    pad_0x0024[0x0C];
    void *data;
} K22OpsAssetDesc;

typedef struct K22OpsEntity {
    AcknexTypesENTITY           base;
    u8               pad_0x0258[0x238];
    K22OpsAssetDesc *skin_override;
    u8               pad_0x0494[0xF0];
    u32              internal_flags;
} K22OpsEntity;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22OpsBmap) == 0x60, "K22OpsBmap must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsBmap, width) == 0x0C, "K22OpsBmap.width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsBmap, d3dtex) == 0x24, "K22OpsBmap.d3dtex mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsSpriteSet, frame_count) == 0x0C, "K22OpsSpriteSet.frame_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsSpriteSet, frames) == 0x10, "K22OpsSpriteSet.frames mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsModelMetrics, num_skins) == 0x30, "K22OpsModelMetrics.num_skins mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsModelData, skins_offset) == 0x20, "K22OpsModelData.skins_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsModelData, num_skins) == 0x24, "K22OpsModelData.num_skins mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsAssetDesc, flags) == 0x20, "K22OpsAssetDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsAssetDesc, data) == 0x30, "K22OpsAssetDesc.data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsEntity, skin_override) == 0x490, "K22OpsEntity.skin_override mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OpsEntity, internal_flags) == 0x584, "K22OpsEntity.internal_flags mismatch");

/* Cross-module engine prototypes (verified in config/symbol_addrs.txt) */
void CAssetLoader_UploadSpriteFrameTextureToD3D(K22OpsAssetDesc *asset, K22OpsBmap *bmap);
void CAssetLoader_UploadModelSkinTexturesToD3D(K22OpsAssetDesc *asset, s32 force_no_alpha_flag);

/* Module function (entity/entity_animation_ops) */
void CWorldEntityMgr_ComputeMeshKeyframes(void);

#endif /* K22_ENTITY_ENTITY_ANIMATION_OPS_H */

#ifndef K22_ENTITY_ENTITY_LIFECYCLE_OPS_H
#define K22_ENTITY_ENTITY_LIFECYCLE_OPS_H

/* =========================================================================
 * WMB Lightmap Atlas Rectangle Allocation & Texture Mipmap Upload Operations
 * ========================================================================= */

#include "engine_globals.h"

#define K22_LMAP_ATLAS_SIZE            256
#define K22_LMAP_MAX_PAGES             64
#define K22_LMAP_SKYLINE_CELLS         (K22_LMAP_ATLAS_SIZE * K22_LMAP_MAX_PAGES)
#define K22_ERR_LIGHTMAP_OR_TEX_ALLOC  0x0452

#define K22_WMB_MIP_LEVEL_COUNT        4
#define K22_WMB_MIP_BASE_FLAGS         0x00080003U
#define K22_WMB_MIP_ENABLE_FLAG        0x00000040U
#define K22_WMB_MIP_ALPHA_FLAG         0x00000200U
#define K22_WMB_TEX_ALPHA_FLAG         0x00000100U
#define K22_WMB_TEX_SHIFT_MASK         0x1FU

#pragma pack(push, 4)

typedef struct K22WmbMipTexture {
    char                     name[16];
    s32                      width;
    s32                      height;
    s32                      bytespp;
    u32                      flags;
    s32                      mip_start;
    s32                      mip_offsets[4];
    void                    *mip_d3dtex[4];
    s32                      anim_total;
    s32                      anim_min;
    s32                      anim_max;
    s32                      reserved_0x50;
    struct K22WmbMipTexture *anim_next;
    s32                      reserved_0x58;
    AcknexTypesMATERIAL                *material;
} K22WmbMipTexture;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22WmbMipTexture) == 0x60, "K22WmbMipTexture must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbMipTexture, mip_start) == 0x20, "K22WmbMipTexture.mip_start mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbMipTexture, mip_offsets) == 0x24, "K22WmbMipTexture.mip_offsets mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbMipTexture, mip_d3dtex) == 0x34, "K22WmbMipTexture.mip_d3dtex mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbMipTexture, material) == 0x5C, "K22WmbMipTexture.material mismatch");

/* Module functions */
s32  CWorldEntityMgr_AllocateLightmapRect(s32 width, s32 height, s32 *out_x, s32 *out_y);
void CWorldEntityMgr_CreateTextureMipmaps(K22WmbMipTexture *tex);

/* Cross-module engine prototypes */
void CRenderEngine_AllocManagedTextureAndTrackBytes(
    void **d3dtex_out,
    const u8 *pixels,
    s32 width,
    s32 height,
    s32 bpp_bits,
    s32 unused_zero,
    u32 flags
);

#endif /* K22_ENTITY_ENTITY_LIFECYCLE_OPS_H */

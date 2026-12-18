#ifndef K22_RENDER_RENDER_PIPELINE_OPS_H
#define K22_RENDER_RENDER_PIPELINE_OPS_H

/* =========================================================================
 * Render Pipeline State Machine, Matrices, Frustum AABB & Scratch Allocator
 * ========================================================================= */

#include "render/render_pipeline_core.h"

/* Direct3D 9 render state identifiers */
#define K22_D3DRS_ZENABLE                    7U
#define K22_D3DRS_ZWRITEENABLE               14U
#define K22_D3DRS_ALPHATESTENABLE            15U
#define K22_D3DRS_LASTPIXEL                  16U
#define K22_D3DRS_SRCBLEND                   19U
#define K22_D3DRS_DESTBLEND                  20U
#define K22_D3DRS_CULLMODE                   22U
#define K22_D3DRS_ZFUNC                      23U
#define K22_D3DRS_ALPHAREF                   24U
#define K22_D3DRS_ALPHAFUNC                  25U
#define K22_D3DRS_ALPHABLENDENABLE           27U
#define K22_D3DRS_FOGENABLE                  28U
#define K22_D3DRS_SPECULARENABLE             29U
#define K22_D3DRS_TEXTUREFACTOR              60U
#define K22_D3DRS_LIGHTING                   137U
#define K22_D3DRS_AMBIENT                    139U
#define K22_D3DRS_COLORVERTEX                141U
#define K22_D3DRS_LOCALVIEWER                142U
#define K22_D3DRS_NORMALIZENORMALS           143U
#define K22_D3DRS_DIFFUSEMATERIALSOURCE      145U
#define K22_D3DRS_SPECULARMATERIALSOURCE     146U
#define K22_D3DRS_AMBIENTMATERIALSOURCE      147U
#define K22_D3DRS_EMISSIVEMATERIALSOURCE     148U

/* Direct3D 9 texture stage state identifiers */
#define K22_D3DTSS_COLOROP                   1U
#define K22_D3DTSS_COLORARG1                 2U
#define K22_D3DTSS_COLORARG2                 3U
#define K22_D3DTSS_ALPHAOP                   4U
#define K22_D3DTSS_ALPHAARG1                 5U
#define K22_D3DTSS_ALPHAARG2                 6U
#define K22_D3DTSS_BUMPENVMAT00              7U
#define K22_D3DTSS_BUMPENVMAT01              8U
#define K22_D3DTSS_BUMPENVMAT10              9U
#define K22_D3DTSS_BUMPENVMAT11              10U
#define K22_D3DTSS_TEXCOORDINDEX             11U

/* Direct3D 9 sampler state identifiers */
#define K22_D3DSAMP_ADDRESSU                 1U
#define K22_D3DSAMP_ADDRESSV                 2U
#define K22_D3DSAMP_MAGFILTER                5U
#define K22_D3DSAMP_MINFILTER                6U
#define K22_D3DSAMP_MAXANISOTROPY            10U

/* Direct3D 9 texture ops, arguments, blend modes, compare funcs & filters */
#define K22_D3DTOP_DISABLE                   1U
#define K22_D3DTOP_SELECTARG1                2U
#define K22_D3DTOP_SELECTARG2                3U
#define K22_D3DTOP_MODULATE                  4U
#define K22_D3DTOP_MODULATE2X                5U

#define K22_D3DTA_DIFFUSE                    0U
#define K22_D3DTA_CURRENT                    1U
#define K22_D3DTA_TEXTURE                    2U
#define K22_D3DTA_TFACTOR                    3U

#define K22_D3DBLEND_ZERO                    1U
#define K22_D3DBLEND_ONE                     2U
#define K22_D3DBLEND_SRCALPHA                5U
#define K22_D3DBLEND_INVSRCALPHA             6U
#define K22_D3DBLEND_DESTCOLOR               9U
#define K22_D3DBLEND_INVDESTCOLOR            10U

#define K22_D3DCMP_LESSEQUAL                 4U
#define K22_D3DCMP_GREATEREQUAL              7U

#define K22_D3DTADDRESS_WRAP                 1U
#define K22_D3DTEXF_POINT                    1U
#define K22_D3DTEXF_LINEAR                   2U
#define K22_D3DTEXF_ANISOTROPIC              3U

#define K22_D3DCULL_NONE                     1U
#define K22_D3D_ALPHAREF_DEFAULT             7U
#define K22_D3D_TFACTOR_WHITE                0xFFFFFFFFU
#define K22_D3D_FLOAT_ONE_BITS               0x3F800000U
#define K22_D3D_STATE_CACHE_UNSET            0xFFFFFFFFU
#define K22_D3D_TSS_CACHE_UNSET              0xFFFFFFFEU
#define K22_D3DERR_UNSUPPORTEDCOLOROP        ((s32)0x88760819)

/* Blend & depth mode dispatch values */
#define K22_BLEND_MODE_OPAQUE                0U
#define K22_BLEND_MODE_ALPHA                 2U
#define K22_BLEND_MODE_ADDITIVE_ALPHA        3U
#define K22_BLEND_MODE_DESTCOLOR_INV         4U
#define K22_BLEND_MODE_ADDITIVE_ONE          9U
#define K22_BLEND_MODE_MAX                   9U

#define K22_DEPTH_MODE_OFF                   0
#define K22_DEPTH_MODE_READ_WRITE            1
#define K22_DEPTH_MODE_READ_ONLY             2

/* Capabilities & misc pipeline constants */
#define K22_RGB_CHANNEL_MAX                  255
#define K22_RENDER_FLAG_INVSRCALPHA_ADD      0x08U
#define K22_RENDER_FLAG_NO_GAMMA             0x20U
#define K22_RENDER_FLAG_MODULATE2X_OK        0x20U
#define K22_RENDER_FLAG_ANISOTROPY_OK        0x200U

#define K22_FRUSTUM_PLANE_COUNT              4
#define K22_WORLD_DEG_TO_RAD_NEG             (-0.017453292f)
#define K22_WORLD_DEG_TO_RAD_POS             0.017453292f
#define K22_WORLD_MAT_INIT_BIT               0x01U

#define K22_TEMP_MEM_ALIGN_MASK              0x0FU
#define K22_TEMP_MEM_HEADER_BYTES            8U
#define K22_TEMP_MEM_MAGIC                   0xAFFEAFFEU
#define K22_ERR_TEMP_ALLOC_OOM               0x4B1

/* Extended D3D9 device vtable for render/stage/sampler state & ValidateDevice */
typedef struct K22RenderOpsD3dDevice9 K22RenderOpsD3dDevice9;
typedef struct K22RenderOpsD3dDevice9Vtbl {
    void *pad_0x0000[57];
    s32  (K22_COM_CALL *SetRenderState)(K22RenderOpsD3dDevice9 *self, u32 state, u32 value);
    void *pad_0x00E8[9];
    s32  (K22_COM_CALL *SetTextureStageState)(K22RenderOpsD3dDevice9 *self, u32 stage, u32 type, u32 value);
    void *pad_0x0110;
    s32  (K22_COM_CALL *SetSamplerState)(K22RenderOpsD3dDevice9 *self, u32 sampler, u32 type, u32 value);
    s32  (K22_COM_CALL *ValidateDevice)(K22RenderOpsD3dDevice9 *self, u32 *num_passes);
} K22RenderOpsD3dDevice9Vtbl;
struct K22RenderOpsD3dDevice9 {
    const K22RenderOpsD3dDevice9Vtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22FrustumPlaneEntry {
    K22Vec3f normal;
    f32      dist;
    u32      signbits_pad[2];
} K22FrustumPlaneEntry;

typedef struct K22FrustumAabbCorners {
    u32 idx[6];
} K22FrustumAabbCorners;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22RenderOpsD3dDevice9Vtbl, SetRenderState) == 0xE4, "SetRenderState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderOpsD3dDevice9Vtbl, SetTextureStageState) == 0x10C, "SetTextureStageState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderOpsD3dDevice9Vtbl, SetSamplerState) == 0x114, "SetSamplerState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderOpsD3dDevice9Vtbl, ValidateDevice) == 0x118, "ValidateDevice vtbl mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22FrustumPlaneEntry) == 0x18, "K22FrustumPlaneEntry must be 0x18 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22FrustumAabbCorners) == 0x18, "K22FrustumAabbCorners must be 0x18 bytes");

/* Cross-module engine & D3DX9 middleware prototypes (all in symbol_addrs.txt) */
void  Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);
void  CRenderEngine_ReleaseDefaultPoolTextures(void);
u32   CCScriptVM_ExecuteFunction(u32 func_ptr);
void  K22_FASTCALL CRenderEngine_ApplyMipmapLodBias(var mipmapping, var mip_sprites);

f32 *K22_COM_CALL mw_proc_0047d309(f32 *out_mat, const f32 *mat_a, const f32 *mat_b);
f32 *K22_COM_CALL mw_proc_0047dbef(f32 *out_mat, f32 sx, f32 sy, f32 sz);
f32 *K22_COM_CALL mw_proc_0047dc83(f32 *out_mat, f32 tx, f32 ty, f32 tz);
f32 *K22_COM_CALL mw_proc_0047dd17(f32 *out_mat, f32 angle_rad);
f32 *K22_COM_CALL mw_proc_0047ddb9(f32 *out_mat, f32 angle_rad);
f32 *K22_COM_CALL mw_proc_0047de5c(f32 *out_mat, f32 angle_rad);

/* Module functions (18) */
void       CRenderEngine_TransformPointByMatrix(const K22Vec3f *src_vec, K22Vec3f *dst_vec);
u32        K22_FASTCALL CRenderEngine_PackGammaRgbColor(s32 red, s32 green, s32 blue, s32 apply_gamma);
void       CRenderEngine_ComputeFrustumAabbCornerIndices(void);
void       CRenderEngine_SetOpaqueNoZWriteRenderState(void);
void       K22_FASTCALL CRenderEngine_ApplySamplerFilterState(u32 filter_mode);
void       CRenderEngine_SetWireframeRenderState(void);
void       K22_FASTCALL CRenderEngine_SetBlendAndDepthStates(u32 blend_mode, s32 depth_mode);
K22Mat4x4 *CRenderEngine_BuildWorldMatrixFromPosAnglesScale(
    const K22Vec3f *pos,
    const K22Vec3f *angles,
    const K22Vec3f *scale,
    s32 unused_flags);
void       CRenderEngine_SetupModulatedSingleTexStates(void);
void       CRenderEngine_SetupOverbrightModulate2xStates(void);
void       CRenderEngine_InitDefaultD3DRenderStates(void);
void       CRenderEngine_UpdateCollisionBoundingBox(const K22Vec3f *angles_deg);
void       CRenderEngine_FreeDynamicBuffer(void);
void      *CRenderEngine_AllocRenderScratchBuffer(u32 size_bytes);
void       CRenderEngine_FreeRenderQueues(void);
s32        CRenderEngine_OnD3DDeviceLost(CAcknexApp *self);
void      *CRenderEngine_AllocTempMemory(s32 size_bytes);
void       CRenderEngine_SetupTransparentRenderState(void);

#endif /* K22_RENDER_RENDER_PIPELINE_OPS_H */

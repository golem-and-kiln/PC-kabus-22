#ifndef K22_RENDER_RENDER_PIPELINE_EXT_H
#define K22_RENDER_RENDER_PIPELINE_EXT_H

/* =========================================================================
 * Render Pipeline Extensions: Scene End, Transforms, Ray Dispatch & Pool
 * ========================================================================= */

#include "engine_globals.h"
#include "types/math.h"
#include "app/d3d9_device_core.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif

/* Direct3D 9 render, texture stage & sampler state constants */
#define K22_D3DTS_WORLD                          256U

#define K22_D3DRS_ZENABLE                        7U
#define K22_D3DRS_ZWRITEENABLE                   14U
#define K22_D3DRS_CULLMODE                       22U
#define K22_D3DRS_ALPHABLENDENABLE               27U
#define K22_D3DRS_FOGENABLE                      28U
#define K22_D3DRS_SPECULARENABLE                 29U

#define K22_D3DCULL_NONE                         1U

#define K22_D3DTSS_COLOROP                       1U
#define K22_D3DTSS_COLORARG1                     2U
#define K22_D3DTSS_ALPHAOP                       4U
#define K22_D3DTSS_ALPHAARG1                     5U

#define K22_D3DTOP_DISABLE                       1U
#define K22_D3DTOP_SELECTARG1                    2U
#define K22_D3DTOP_MODULATE                      4U

#define K22_D3DTA_TEXTURE                        2U

#define K22_D3DSAMP_ADDRESSU                     1U
#define K22_D3DSAMP_ADDRESSV                     2U
#define K22_D3DTADDRESS_CLAMP                    3U

/* Engine transform, entity, tracing & level memory pool constants */
#define K22_PIPE_ENT_FLAG_ROT_DIRTY              0x00000020U
#define K22_PIPE_ASSET_FLAG_VIEW_ALIGNED         0x00000080U
#define K22_PIPE_TRACE_FLOOR_FAST_LIMIT          0x00000400

#define K22_PIPE_LEVEL_POOL_MAGIC                0xAFFEAB00U
#define K22_PIPE_LEVEL_ALLOC_MAGIC               0xAFFEAFFEU
#define K22_PIPE_ALIGN16_MASK                    0xFFFFFFF0U
#define K22_PIPE_FOG_DISABLED_SENTINEL           0xFFFFFFFFU
#define K22_PIPE_ERR_LEVEL_MEM_OVERFLOW          0x04B1

#define K22_PIPE_FRUSTUM_VIEW_PLANE_COUNT        4
#define K22_PIPE_FRUSTUM_WORLD_PLANE_COUNT       6

#define K22_PIPE_MAT_MODE_PROJECTED_BILLBOARD    1
#define K22_PIPE_MAT_MODE_OBJECT_WORLD           2
#define K22_PIPE_MAT_MODE_ROTATION_ONLY          3
#define K22_PIPE_MAT_MODE_D3D_WORLD_DIRECT       4

/* Minimal Direct3D 9 device COM vtable for render_pipeline_ext */
typedef struct K22PipeD3dDevice9 K22PipeD3dDevice9;
typedef struct K22PipeD3dDevice9Vtbl {
    void *reserved_0x00[44];
    s32  (K22_COM_CALL *SetTransform)(K22PipeD3dDevice9 *self, u32 state, const K22Mat4x4 *matrix);
    void *reserved_0xB4[12];
    s32  (K22_COM_CALL *SetRenderState)(K22PipeD3dDevice9 *self, u32 state, u32 value);
    void *reserved_0xE8[7];
    s32  (K22_COM_CALL *SetTexture)(K22PipeD3dDevice9 *self, u32 stage, void *texture);
    void *reserved_0x108;
    s32  (K22_COM_CALL *SetTextureStageState)(K22PipeD3dDevice9 *self, u32 stage, u32 type, u32 value);
    void *reserved_0x110;
    s32  (K22_COM_CALL *SetSamplerState)(K22PipeD3dDevice9 *self, u32 sampler, u32 type, u32 value);
} K22PipeD3dDevice9Vtbl;
struct K22PipeD3dDevice9 {
    const K22PipeD3dDevice9Vtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22PipeViewFrustumDir {
    K22Vec3f dir;
    f32      pad_0x0C[2];
} K22PipeViewFrustumDir;

typedef struct K22PipeWorldFrustumPlane {
    K22Vec3f                        normal;
    f32                             dist;
    struct K22PipeWorldFrustumPlane *next;
    u32                             pad_0x14;
} K22PipeWorldFrustumPlane;

typedef struct K22PipeEntityDesc {
    u8        pad_0x000[0x494];
    K22Vec3f  world_pos;
    K22Vec3f  angles_deg;
    K22Vec3f  scale;
    K22Mat3x3 rot_matrix;
    u8        pad_0x4DC[0x80];
    f32       shadow_z;
    f32       shadow_slope_x;
    f32       shadow_slope_y;
    u8        pad_0x568[0x1C];
    u32       render_flags;
} K22PipeEntityDesc;

typedef struct K22PipeAssetDesc {
    u8  pad_0x00[0x20];
    u32 flags;
} K22PipeAssetDesc;

typedef struct K22PipeRenderEngineExt {
    u8  pad_0x000[0x10C];
    f32 shadow_sun_height;
    u8  pad_0x110[0x10];
    f32 shadow_sun_dir_x;
    f32 shadow_sun_dir_y;
} K22PipeRenderEngineExt;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22PipeD3dDevice9Vtbl, SetTransform) == 0xB0, "SetTransform offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeD3dDevice9Vtbl, SetRenderState) == 0xE4, "SetRenderState offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeD3dDevice9Vtbl, SetTexture) == 0x104, "SetTexture offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeD3dDevice9Vtbl, SetTextureStageState) == 0x10C, "SetTextureStageState offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeD3dDevice9Vtbl, SetSamplerState) == 0x114, "SetSamplerState offset mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PipeViewFrustumDir) == 0x14, "K22PipeViewFrustumDir size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PipeWorldFrustumPlane) == 0x18, "K22PipeWorldFrustumPlane size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeEntityDesc, world_pos) == 0x494, "K22PipeEntityDesc.world_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeEntityDesc, angles_deg) == 0x4A0, "K22PipeEntityDesc.angles_deg mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeEntityDesc, scale) == 0x4AC, "K22PipeEntityDesc.scale mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeEntityDesc, rot_matrix) == 0x4B8, "K22PipeEntityDesc.rot_matrix mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeEntityDesc, shadow_z) == 0x55C, "K22PipeEntityDesc.shadow_z mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeEntityDesc, render_flags) == 0x584, "K22PipeEntityDesc.render_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeRenderEngineExt, shadow_sun_height) == 0x10C, "K22PipeRenderEngineExt.shadow_sun_height mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeRenderEngineExt, shadow_sun_dir_x) == 0x120, "K22PipeRenderEngineExt.shadow_sun_dir_x mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PipeRenderEngineExt, shadow_sun_dir_y) == 0x124, "K22PipeRenderEngineExt.shadow_sun_dir_y mismatch");

/* Cross-module globals & prototypes from symbol_addrs.txt */
extern s32 g_portal_pass_active;

void       CAcknexApp_EndD3DScene(void);
void K22_FASTCALL CRenderEngine_ApplySamplerFilterState(u32 filter_mode);
void       K22_COM_CALL CRenderEngine_ComputeDepthScaleCoefficients(f32 depth_arg);
void       CRenderEngine_ReleaseD3DTexture(void *tex_desc);
u32        Acknex_StrForNumImpl(void *block);
void      *Acknex_EngineAllocAligned(u32 size_bytes);
void       CMath_VecNormalize(K22Vec3f *vec);
void       CBspCollisionTree_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
void       Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);
void       CWorldEntityMgr_CopyMatrix3x3(const K22Mat3x3 *src, K22Mat3x3 *dst);
void       CMath_MultiplyMatrix3x4(const K22Mat4x3 *lhs, const K22Mat4x3 *rhs, K22Mat4x3 *out_mat);
K22Mat4x4 *CRenderEngine_BuildWorldMatrixFromPosAnglesScale(
    const K22Vec3f *pos,
    const K22Vec3f *angles,
    const K22Vec3f *scale,
    s32 unused_flags);
var        AcknexApi_Trace(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos);
var        Acknex_CTraceImpl(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos, var trace_mode);

/* Module functions (11) */
void  CRenderEngine_FinishD3DScenePass(void);
void  CRenderEngine_SetupPointSampledTexStates(void);
void  CRenderEngine_TransformFrustumPlanesToWorldSpace(void);
void  CRenderEngine_SetupEntityWorldTransformMatrix(s32 mode);
void  CRenderEngine_RestoreDefaultRenderStates(void);
f32   K22_FASTCALL CRenderEngine_ScreenToWorldPoint(f32 *out_u, f32 *out_v, f32 screen_x, f32 screen_y);
void  CRenderEngine_ReleaseSharedIndexBuffer(void);
void  CRenderEngine_ReleaseDynamicBuffers(void);
var   K22_FASTCALL CRenderEngine_DispatchTraceRay(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos, var trace_mode);
void  CRenderEngine_InitLevelMemoryPool(s32 size_bytes);
void *CRenderEngine_AllocLevelMemory(u32 size_bytes);

#endif /* K22_RENDER_RENDER_PIPELINE_EXT_H */

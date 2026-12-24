#ifndef K22_RENDER_LIGHTING_SHADOWS_OPS_H
#define K22_RENDER_LIGHTING_SHADOWS_OPS_H

/* =========================================================================
 * Kabus 22 Scene Light Sync, Entity Shading & Lightmapped BSP Surface Draw
 * ========================================================================= */

#include "render/lighting_shadows_core.h"

/* D3D9 render states, stage ops, blend/FVF/primitive constants */
#define K22_D3DRS_ZENABLE                    7U
#define K22_D3DRS_ZWRITEENABLE               14U
#define K22_D3DRS_ALPHATESTENABLE            15U
#define K22_D3DRS_SRCBLEND                   19U
#define K22_D3DRS_DESTBLEND                  20U
#define K22_D3DRS_ALPHABLENDENABLE           27U
#define K22_D3DRS_AMBIENT                    139U

#define K22_D3DTSS_COLOROP                   1U
#define K22_D3DTSS_ALPHAOP                   4U

#define K22_D3DTOP_DISABLE                   1U
#define K22_D3DTOP_SELECTARG1                2U
#define K22_D3DTOP_SELECTARG2                3U
#define K22_D3DTOP_MODULATE                  4U
#define K22_D3DTOP_MODULATE2X                5U
#define K22_D3DTOP_MODULATEALPHA_ADDCOLOR    7U

#define K22_D3DBLEND_SRCALPHA                5U
#define K22_D3DBLEND_INVSRCALPHA             6U
#define K22_D3DPT_LINESTRIP                  3U
#define K22_D3DPT_TRIANGLEFAN                6U
#define K22_D3DFVF_BSP_MESH                  0x00100312U
#define K22_D3DERR_UNSUPPORTEDCOLOROP        ((s32)0x88760819)
#define K22_D3DERR_UNSUPPORTEDALPHAOP        ((s32)0x8876081B)

#define K22_SURF_FLAG_TURB_RIPPLE            0x00000010U
#define K22_SURF_FLAG_SKIP_SHADOW            0x00000200U
#define K22_SURF_FLAG_SKIP_PASS_MASK         0x00000440U
#define K22_SURF_FLAG_UNLIT_SURFACE          0x00000100U
#define K22_SURF_FLAG_LIGHT_DIRTY            0x00020000U
#define K22_SURF_FLAG_CENTER_FAN             0x00040000U
#define K22_TEXINFO_FLAG_TRANSLUCENT         0x00002000U
#define K22_TEXDESC_FLAG_HAS_ALPHA           0x00000010U
#define K22_ENTITY_FLAG_TANGENT_NORMALS      0x00010000U
#define K22_RENDENT_FLAG_ALPHA_OVERRIDE      0x00000400U
#define K22_VIEW_FLAG_WIREFRAME_OVERLAY      0x00080000U
#define K22_PARTICLE_FLAG_INVISIBLE          0x01000000U

#define K22_SW_SHADE_SCALE_F                 0.03
#define K22_HW_SHADE_SCALE_F                 0.02
#define K22_SW_SHADE_MAX_TOTAL               280
#define K22_HW_SHADE_MAX_TOTAL               226
#define K22_HW_AMBIENT_SOFT_LIMIT            0x7F
#define K22_HW_AMBIENT_HARD_LIMIT            0xA0
#define K22_SPECULAR_ATTEN_FACTOR            0.66
#define K22_MIRROR_ALPHA_ENT_SCALE           0.051
#define K22_MIRROR_ALPHA_BSP_SCALE           2.55
#define K22_TURB_AMP_SCALE                   0.05
#define K22_TURB_TWO_PI                      6.28318
#define K22_WIREFRAME_DEBUG_COLOR            0x00FF0000U
#define K22_BSP_CORNER_STRIDE_DWORDS         8
#define K22_DEFAULT_SURFACE_LIGHT_INTENSITY  0x80
#define K22_D3D_LIGHT_SLOT_BYTES             0x9CU

#pragma pack(push, 4)

typedef struct K22BspTexHeader {
    char             name[16];
    s32              width;
    s32              height;
    s32              bytespp;
    u32              flags;
    s32              mip_start;
    s32              mip_offsets[4];
    void            *d3d_tex_descs[4];
    s32              anim_total;
    s32              anim_min;
    s32              anim_max;
    u32              turb_stamp;
    struct K22BspTexHeader *anim_next;
    u32              pad_0x58;
    AcknexTypesMATERIAL        *material;
} K22BspTexHeader;

typedef struct K22BspTexDesc {
    void *d3d_texture;
    s32   width;
    s32   height;
    void *src_pixels;
    void *palette_ptr;
    s32   src_width;
    s32   src_height;
    s32   src_pitch_pixels;
    s32   bpp;
    u32   flags;
} K22BspTexDesc;

typedef struct K22BspMaterial {
    AcknexTypesMATERIAL  base;
    f32       d3d_material_floats[17];
    u8        pad_0x154[0x18];
    void     *d3dx_effect;
} K22BspMaterial;

typedef struct K22BspMeshVertex {
    K22Vec3f pos;
    K22Vec3f normal;
    f32      u0;
    f32      v0;
    f32      u1;
    f32      v1;
    K22Vec3f tangent;
} K22BspMeshVertex;

typedef struct K22BspCornerVertex {
    K22Vec3f pos;
    f32      extra[5];
} K22BspCornerVertex;

typedef struct K22BspLevelPtrs {
    u8                    pad_0x00[0x50];
    K22LightBspNode      *bsp_nodes;
    u8                    pad_0x54[0x0C];
    K22LightmappedSurface *surfaces;
} K22BspLevelPtrs;

#pragma pack(pop)

/* COM vtables for D3D9 device and ID3DXEffect used by BSP surface drawing */
typedef struct K22BspD3dDevice9 K22BspD3dDevice9;
typedef struct K22BspD3dDevice9Vtbl {
    void *reserved_0x00_to_0xc0[49];
    s32  (K22_COM_CALL *SetMaterial)(K22BspD3dDevice9 *self, const void *material);
    void *reserved_0xc8_to_0xe0[7];
    s32  (K22_COM_CALL *SetRenderState)(K22BspD3dDevice9 *self, u32 state, u32 value);
    void *reserved_0xe8_to_0x100[7];
    s32  (K22_COM_CALL *SetTexture)(K22BspD3dDevice9 *self, u32 stage, void *texture);
    void *reserved_0x108;
    s32  (K22_COM_CALL *SetTextureStageState)(K22BspD3dDevice9 *self, u32 stage, u32 type, u32 value);
    void *reserved_0x110_to_0x114[2];
    s32  (K22_COM_CALL *ValidateDevice)(K22BspD3dDevice9 *self, u32 *num_passes);
    void *reserved_0x11c_to_0x148[12];
    s32  (K22_COM_CALL *DrawPrimitiveUP)(
        K22BspD3dDevice9 *self,
        u32 prim_type,
        u32 prim_count,
        const void *vert_data,
        u32 vert_stride);
    void *reserved_0x150_to_0x160[5];
    s32  (K22_COM_CALL *SetFVF)(K22BspD3dDevice9 *self, u32 fvf);
} K22BspD3dDevice9Vtbl;
struct K22BspD3dDevice9 {
    const K22BspD3dDevice9Vtbl *lpVtbl;
};

typedef struct K22BspD3dxEffect K22BspD3dxEffect;
typedef struct K22BspD3dxEffectVtbl {
    void *reserved_0x00_to_0x100[65];
    s32  (K22_COM_CALL *Begin)(K22BspD3dxEffect *self, u32 *out_passes, u32 flags);
    s32  (K22_COM_CALL *BeginPass)(K22BspD3dxEffect *self, u32 pass_index);
    void *reserved_0x10c;
    s32  (K22_COM_CALL *EndPass)(K22BspD3dxEffect *self);
    s32  (K22_COM_CALL *End)(K22BspD3dxEffect *self);
} K22BspD3dxEffectVtbl;
struct K22BspD3dxEffect {
    const K22BspD3dxEffectVtbl *lpVtbl;
};

K22_ASSERT_X86_LAYOUT(offsetof(K22BspTexHeader, d3d_tex_descs) == 0x34, "K22BspTexHeader.d3d_tex_descs mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTexHeader, turb_stamp) == 0x50, "K22BspTexHeader.turb_stamp mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTexHeader, material) == 0x5C, "K22BspTexHeader.material mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTexDesc, src_width) == 0x14, "K22BspTexDesc.src_width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTexDesc, flags) == 0x24, "K22BspTexDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspMaterial, d3d_material_floats) == 0x110, "K22BspMaterial.d3d_material_floats mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspMaterial, d3dx_effect) == 0x16C, "K22BspMaterial.d3dx_effect mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspMeshVertex) == 0x34, "K22BspMeshVertex must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspCornerVertex) == 0x20, "K22BspCornerVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspLevelPtrs, bsp_nodes) == 0x50, "K22BspLevelPtrs.bsp_nodes mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspLevelPtrs, surfaces) == 0x60, "K22BspLevelPtrs.surfaces mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dDevice9Vtbl, SetMaterial) == 0xC4, "SetMaterial vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dDevice9Vtbl, SetRenderState) == 0xE4, "SetRenderState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dDevice9Vtbl, SetTexture) == 0x104, "SetTexture vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dDevice9Vtbl, SetTextureStageState) == 0x10C, "SetTextureStageState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dDevice9Vtbl, ValidateDevice) == 0x118, "ValidateDevice vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dDevice9Vtbl, DrawPrimitiveUP) == 0x14C, "DrawPrimitiveUP vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dDevice9Vtbl, SetFVF) == 0x164, "SetFVF vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dxEffectVtbl, Begin) == 0x104, "Effect Begin vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dxEffectVtbl, BeginPass) == 0x108, "Effect BeginPass vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dxEffectVtbl, EndPass) == 0x110, "Effect EndPass vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspD3dxEffectVtbl, End) == 0x114, "Effect End vtbl mismatch");

/* Shared globals declared in render/view_render.h */
extern K22View *g_active_view;
extern f64      g_sim_clock_seconds;

/* Module functions (5) */
s32  CRenderEngine_ComputeEntityShadingAndLightVectors(void);
void CRenderEngine_RenderDynamicSceneLights(void);
void CRenderEngine_SyncSceneLightsToD3DDevice(void);
void CRenderEngine_RenderLightmappedBspSurface(void);
s32  CRenderEngine_ComputeEntityAmbientBrightness(void);

/* Cross-module engine prototypes */
void             CMath_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
void             CMath_TransformVectorToViewSpace(const K22Vec3f *world_vec, K22Vec3f *view_vec);
s32              CMath_CalcLog2(s32 value);
f32              CMath_MathCos(f32 angle_rad);

LightingShadowsCoreK22LightSlot    *CWorldEntityMgr_FindOrAllocEntityMaterialSlot(AcknexTypesENTITY *entity);
void             CWorldEntityMgr_ReleaseEntityRenderSlot(AcknexTypesENTITY *entity);
void             CWorldEntityMgr_CreateTextureMipmaps(K22BspTexHeader *tex);

void             CCollisionBsp_TestPickRayPolygonFan(const K22BspMeshVertex *verts, s32 tri_count);

void             Acknex_NoOpPortalHook(f32 *clip_a, f32 *clip_b);

void             CRenderEngine_RestoreDefaultRenderStates(void);
void K22_THISCALL CRenderEngine_RenderParticleOrBeamQuad(AcknexTypesPARTICLE *particle);
void             CRenderEngine_CalculateMaterialTextureUVOffsets(void);
void K22_FASTCALL CRenderEngine_ApplySamplerFilterState(u32 filter_mode);
u32              CRenderEngine_ApplyMaterialTextureFilterState(void);
u32              CRenderEngine_SetTextureFilterMode(s32 fog_index);
void K22_FASTCALL CRenderEngine_SetFogEnableState(s32 fog_color);
K22BspTexHeader *CRenderEngine_SelectTextureVariationFrame(void *anim_node);
void K22_FASTCALL CRenderEngine_ApplyMipmapLodBias(var mipmapping, var lod_bias);
u8              *CRenderEngine_LockTextureLevel(K22BspTexDesc *tex_desc, u32 level);
void             CRenderEngine_ResetRenderTargetSurface(K22BspTexDesc *tex_desc);
K22BspTexDesc   *CRenderEngine_EnsureBmapD3DTextureAndAlpha(K22BspTexDesc *tex_desc, s32 alpha_mode);
AcknexTypesMATERIAL *K22_FASTCALL CRenderEngine_NullRenderStateHook(const void *surface_tex, AcknexTypesMATERIAL *fallback_mat);
void K22_FASTCALL CRenderEngine_SetTextureStage0Ops(s32 color_arg1, s32 alpha_arg1);
void K22_FASTCALL CRenderEngine_SetCachedTextureStage(s32 stage, K22BspTexDesc *tex_desc);
void             CRenderEngine_ValidateDirect3DDevice(void);
void            *CRenderEngine_AllocLevelMemory(u32 size_bytes);
void             CRenderEngine_ComputePolygonVertexNormals(K22BspMeshVertex *verts, u32 vert_count);
s32              CRenderEngine_BindD3DXEffectSkinsAndConstants(K22BspTexDesc *ent_skin1, K22BspTexDesc *ent_skin2);
void             CRenderEngine_SetOpaqueNoZWriteRenderState(void);

#endif /* K22_RENDER_LIGHTING_SHADOWS_OPS_H */

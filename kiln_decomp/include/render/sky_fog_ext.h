#ifndef K22_RENDER_SKY_FOG_EXT_H
#define K22_RENDER_SKY_FOG_EXT_H

/* =========================================================================
 * Sky & Fog Extensions: Sky Layer Dispatch, Cloud Dome, Sky/Portal BSP Surfaces
 * ========================================================================= */

#include "engine_globals.h"
#include "types/math.h"
#include "app/d3d9_device_core.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif

/* Direct3D 9 render, texture stage & primitive constants */
#define K22_D3DRS_ZENABLE                        7U
#define K22_D3DRS_ZWRITEENABLE                   14U
#define K22_D3DRS_ALPHATESTENABLE                15U
#define K22_D3DRS_SRCBLEND                       19U
#define K22_D3DRS_DESTBLEND                      20U
#define K22_D3DRS_ALPHABLENDENABLE               27U
#define K22_D3DRS_FOGENABLE                      28U

#define K22_D3DBLEND_ONE                         1U
#define K22_D3DBLEND_SRCALPHA                    5U
#define K22_D3DBLEND_INVSRCALPHA                 6U
#define K22_D3DBLEND_DESTCOLOR                   9U
#define K22_D3DBLEND_INVDESTCOLOR                10U

#define K22_D3DTSS_COLOROP                       1U
#define K22_D3DTSS_ALPHAOP                       4U

#define K22_D3DTOP_DISABLE                       1U
#define K22_D3DTOP_SELECTARG1                    2U
#define K22_D3DTOP_SELECTARG2                    3U
#define K22_D3DTOP_MODULATE                      4U
#define K22_D3DTOP_MODULATE2X                    5U
#define K22_D3DTOP_ADDSIGNED                     7U

#define K22_D3DPT_LINESTRIP                      3U
#define K22_D3DPT_TRIANGLELIST                   4U
#define K22_D3DPT_TRIANGLEFAN                    6U

#define K22_D3DFVF_TLVERTEX_TEX1                 0x2C4U
#define K22_D3D_VERTEX_STRIDE                    0x28U

#define K22_D3DERR_UNSUPPORTEDCOLOROP_VAL        ((s32)0x88760819)
#define K22_D3DERR_UNSUPPORTEDALPHAOP_VAL        ((s32)0x8876081BU)
#define K22_D3DERR_CONFLICTINGALPHA_VAL          ((s32)0x8876081BU)

/* BSP face, texinfo, entity & sky layer flags */
#define K22_BSP_FACE_FLAG_SKY                    0x00000004U
#define K22_BSP_FACE_FLAG_TURB                   0x00000010U
#define K22_BSP_FACE_FLAG_FLAT_MIP               0x00000100U
#define K22_BSP_FACE_FLAG_INVISIBLE              0x00000200U
#define K22_BSP_FACE_FLAG_SKIP_MASK              0x00000440U
#define K22_BSP_FACE_FLAG_AMBIENT_BIT            0x00010000U
#define K22_BSP_FACE_FLAG_SCROLL_DIRTY           0x00020000U

#define K22_BSP_TEXINFO_FLAG_ALPHA               0x00000100U
#define K22_BSP_TEXINFO_FLAG_PORTAL              0x00002000U

#define K22_BSP_RENDER_CAP_LIGHTMAP_BIT          0x00000001U
#define K22_BSP_RENDER_CAP_DARKLIGHTMAP_BIT      0x00000008U
#define K22_BSP_RENDER_CAP_MODULATE2X_BIT        0x00000020U

#define K22_SKY_ENT_FLAG_PASSABLE                0x00000001U
#define K22_SKY_ENT_FLAG_NO_LIGHT                0x00000002U
#define K22_SKY_ENT_FLAG_INVISIBLE               0x00000100U
#define K22_SKY_ENT_FLAG_TRANSLUCENT             0x00000400U
#define K22_SKY_ENT_FLAG_OVERLAY                 0x00001000U
#define K22_SKY_ENT_FLAG_UNFILTERED              0x00000001U
#define K22_SKY_ENT_FLAG_ALPHA_CLEAR_MASK        0x00009400U
#define K22_SKY_ENT_FLAG_LIGHT_SPEC_BIT          0x00040000U

#define K22_SKY_EFLAG2_SKY                       0x00010000U
#define K22_SKY_EFLAG2_SCENE                     0x00020000U
#define K22_SKY_EFLAG2_DOME                      0x00040000U
#define K22_SKY_EFLAG2_DOME_CURVED               0x00080000U
#define K22_SKY_EFLAG2_CUBE                      0x00100000U
#define K22_SKY_EFLAG2_CYLINDER                  0x00200000U
#define K22_SKY_EFLAG2_SKY_LAYER_MASK            0x00280000U

#define K22_SKY_ASSET_FLAG_SKY                   0x00000002U
#define K22_SKY_ASSET_FLAG_MODEL                 0x00000020U
#define K22_SKY_ASSET_FLAG_SPRITE_OR_SKY         0x00000040U

#define K22_SKY_TEX_FLAG_UPLOADED                0x00000010U
#define K22_SKY_BMAP_PRELOAD_CLOUDS              0x00000018

#define K22_SKY_FOG_DISABLED_SENTINEL            0xFFFFFFFFU
#define K22_SKY_LAYER_SENTINEL_UNSET             ((s32)0xFFF0BDC1)
#define K22_SKY_COLOR_WHITE_OPAQUE               0xFFFFFFFFU
#define K22_SKY_COLOR_WIREFRAME_RED              0xFFFF0000U
#define K22_SKY_COLOR_RGB_INVERT_MASK            0x00FFFFFFU
#define K22_SKY_PICK_DEPTH_SCALE                 2147483648.0f
#define K22_SKY_WIREFRAME_Z_BIAS                 0.0004882887006942855
#define K22_SKY_TURB_TWO_PI                      6.28318
#define K22_SKY_PORTAL_AXIS_THRESH               0.9f
#define K22_SKY_DETAIL_DEFAULT_SCALE             8.0f
#define K22_SKY_MAX_ARC_FIXED                    0x0005A000
#define K22_SKY_MIN_ARC_FIXED                    0x00000400
#define K22_SKY_SHIFT_MASK_5BIT                  0x1FU

/* Minimal Direct3D 9 device COM vtable for sky_fog_ext */
typedef struct K22SkyExtD3dDevice9 K22SkyExtD3dDevice9;
typedef struct K22SkyExtD3dDevice9Vtbl {
    void *reserved_0x00[57];
    s32  (K22_COM_CALL *SetRenderState)(K22SkyExtD3dDevice9 *self, u32 state, u32 value);
    void *reserved_0xE8[7];
    s32  (K22_COM_CALL *SetTexture)(K22SkyExtD3dDevice9 *self, u32 stage, void *texture);
    void *reserved_0x108;
    s32  (K22_COM_CALL *SetTextureStageState)(K22SkyExtD3dDevice9 *self, u32 stage, u32 type, u32 value);
    void *reserved_0x110;
    s32  (K22_COM_CALL *SetSamplerState)(K22SkyExtD3dDevice9 *self, u32 sampler, u32 type, u32 value);
    s32  (K22_COM_CALL *ValidateDevice)(K22SkyExtD3dDevice9 *self, u32 *num_passes);
    void *reserved_0x11C[12];
    s32  (K22_COM_CALL *DrawPrimitiveUP)(
        K22SkyExtD3dDevice9 *self,
        u32 prim_type,
        u32 prim_count,
        const void *vert_data,
        u32 vert_stride);
    void *reserved_0x150[5];
    s32  (K22_COM_CALL *SetFVF)(K22SkyExtD3dDevice9 *self, u32 fvf);
} K22SkyExtD3dDevice9Vtbl;
struct K22SkyExtD3dDevice9 {
    const K22SkyExtD3dDevice9Vtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22SkyExtTexDesc {
    void *d3d_tex;
    s32   width;
    s32   height;
    u8    pad_0x0C[0x08];
    s32   mip_width;
    s32   mip_height;
    u8    pad_0x1C[0x08];
    u32   flags;
} K22SkyExtTexDesc;

typedef struct K22SkyExtTexAsset {
    u8                        pad_0x00[0x10];
    s32                       width;
    s32                       height;
    s32                       bytes_per_pixel;
    u32                       pad_0x1C;
    s32                       min_mip_level;
    s32                       mip_offsets[4];
    K22SkyExtTexDesc         *mip_descs[4];
    u8                        pad_0x44[0x0C];
    u32                       turb_frame_stamp;
} K22SkyExtTexAsset;

typedef struct K22SkyExtBspTexInfo {
    f32                u_axis[4];
    f32                v_axis[4];
    f32                lod_scale;
    K22SkyExtTexAsset *tex_anim;
    u32                flags;
    s32                alpha_or_fog;
} K22SkyExtBspTexInfo;

typedef struct K22SkyExtBspFace {
    K22SkyExtBspTexInfo *tex_info;
    u32                  pad_0x04;
    u32                  light_group;
    u32                  light_mask;
    u32                  flags;
    const K22Plane      *plane;
    u32                  pad_0x18[2];
    s32                  u_extent;
    s32                  v_extent;
    u32                  pad_0x28[2];
    s32                  u_min;
    s32                  v_min;
    u32                  pad_0x38[2];
    u8                   detail_index;
    u8                   pad_0x41[3];
    K22SkyExtTexDesc    *lightmap_tex;
} K22SkyExtBspFace;

typedef struct K22SkyExtBspVert {
    K22Vec3f pos;
    f32      sx;
    f32      sy;
    f32      u;
    f32      v;
    f32      rhw;
} K22SkyExtBspVert;

typedef struct K22SkyExtD3dVertex {
    f32 sx;
    f32 sy;
    f32 sz;
    f32 rhw;
    u32 diffuse;
    u32 specular;
    f32 tu0;
    f32 tv0;
    f32 tu1;
    f32 tv1;
} K22SkyExtD3dVertex;

typedef struct K22SkyExtView {
    u8  pad_0x00[0x84];
    s32 clip_far;
    u8  pad_0x88[0x0C];
    s32 portal_left;
    s32 portal_top;
    s32 portal_right;
    s32 portal_bottom;
    u32 portal_axis;
    f32 portal_dist;
} K22SkyExtView;

typedef struct K22SkyExtBmap {
    u8  pad_0x00[0x0C];
    s32 width;
    s32 height;
} K22SkyExtBmap;

typedef struct K22SkyExtSkinTable {
    u8            pad_0x00[0x10];
    K22SkyExtBmap *layers[1];
} K22SkyExtSkinTable;

typedef struct K22SkyExtAsset {
    u8                  pad_0x00[0x20];
    u32                 flags;
    u8                  pad_0x24[0x0C];
    K22SkyExtSkinTable *skin_table;
    s32                 layer_count;
} K22SkyExtAsset;

typedef struct K22SkyExtEntity {
    u8              pad_0x00[0x1C];
    s32             pan;
    s32             tilt;
    s32             roll;
    s32             scale_x;
    u8              pad_0x2C[0x08];
    u32             flags_dw;
    u8              pad_0x38[0x14];
    s32             alpha;
    u8              pad_0x50[0x04];
    s32             blue;
    s32             green;
    s32             red;
    u8              pad_0x60[0x1C8];
    void           *material;
    s32             u_speed;
    s32             v_speed;
    u8              pad_0x234[0x04];
    u32             flags2;
    u8              pad_0x23C[0x24C];
    K22SkyExtAsset *asset;
    u8              pad_0x48C[0x08];
    K22Vec3f        world_pos;
    K22Vec3f        angles_deg;
    f32             scale_vec_x;
    f32             scale_vec_y;
    f32             scale_vec_z;
    u8              pad_0x4B8[0x89];
    u8              fog_color_index;
    u8              alpha_byte;
    u8              alpha_byte_2;
    u8              pad_0x544[0x40];
    u32             render_flags;
    u8              pad_0x588[0x04];
} K22SkyExtEntity;

typedef struct K22SkyExtRenderEngineExt {
    u8  pad_0x000[0x6F8];
    f32 sky_lod_table_primary[3];
    u8  pad_0x704[0x48];
    f32 sky_lod_table_secondary[3];
} K22SkyExtRenderEngineExt;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtTexDesc, flags) == 0x24, "K22SkyExtTexDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtTexAsset, width) == 0x10, "K22SkyExtTexAsset.width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtTexAsset, mip_offsets) == 0x24, "K22SkyExtTexAsset.mip_offsets mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtTexAsset, mip_descs) == 0x34, "K22SkyExtTexAsset.mip_descs mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtTexAsset, turb_frame_stamp) == 0x50, "K22SkyExtTexAsset.turb_frame_stamp mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtBspTexInfo, lod_scale) == 0x20, "K22SkyExtBspTexInfo.lod_scale mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtBspTexInfo, tex_anim) == 0x24, "K22SkyExtBspTexInfo.tex_anim mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtBspTexInfo, flags) == 0x28, "K22SkyExtBspTexInfo.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtBspFace, lightmap_tex) == 0x44, "K22SkyExtBspFace.lightmap_tex mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkyExtBspVert) == 0x20, "K22SkyExtBspVert size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkyExtD3dVertex) == 0x28, "K22SkyExtD3dVertex size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtView, portal_left) == 0x94, "K22SkyExtView.portal_left mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtView, portal_dist) == 0xA8, "K22SkyExtView.portal_dist mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtAsset, layer_count) == 0x34, "K22SkyExtAsset.layer_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtEntity, blue) == 0x54, "K22SkyExtEntity.blue mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtEntity, red) == 0x5C, "K22SkyExtEntity.red mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtEntity, flags2) == 0x238, "K22SkyExtEntity.flags2 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtEntity, asset) == 0x488, "K22SkyExtEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtEntity, render_flags) == 0x584, "K22SkyExtEntity.render_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtRenderEngineExt, sky_lod_table_primary) == 0x6F8, "sky_lod_table_primary offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyExtRenderEngineExt, sky_lod_table_secondary) == 0x74C, "sky_lod_table_secondary offset mismatch");

/* Cross-module globals & prototypes from symbol_addrs.txt */
extern void *g_active_view;
extern s32   g_portal_pass_active;
extern f32   g_portal_clip_plane[6];
extern s32   g_view_cursor_hover_active;
extern s32   g_view_cursor_x;
extern s32   g_view_cursor_y;
extern s32   g_mouse_pick_handle;
extern s32   g_tex_filter_flags;
extern s32   g_renderer_mode;
extern f64   g_sim_clock_seconds;

void               CRenderEngine_AccumulateSkySurfaceBounds(s32 vertex_count, const void *verts);
void               CRenderEngine_RenderLightmappedBspSurface(void);
s32  K22_FASTCALL  CRenderEngine_IsPolygonConvex2D(const f32 *first_xy, s32 vert_stride_bytes, s32 vert_count);
void               CRenderEngine_CalculateBspPlaneProjectionGradients(const K22Plane *plane);
void               CMath_TransformVectorToViewSpace(const K22Vec3f *world_vec, K22Vec3f *view_vec);
void               CRenderEngine_CalculateMaterialTextureUVOffsets(void);
s32                CRenderEngine_GetEffectiveAmbientLight(void);
void K22_FASTCALL  CRenderEngine_ApplySamplerFilterState(u32 filter_mode);
u32                CRenderEngine_SetTextureFilterMode(s32 fog_index);
u32                CRenderEngine_ApplyMaterialTextureFilterState(void);
void K22_FASTCALL  CRenderEngine_SetFogEnableState(s32 fog_color);
void              *CRenderEngine_SelectTextureVariationFrame(void *anim_node);
void               CWorldEntityMgr_CreateTextureMipmaps(void *tex);
u32  K22_THISCALL  CRenderEngine_SelectLodIndex(const f32 *lod_thresholds, f32 distance);
void K22_FASTCALL  CRenderEngine_ApplyMipmapLodBias(s32 mipmapping_mode, s32 lod_bias_fixed);
s32                CMath_CalcLog2(s32 value);
f32                CMath_MathCos(f32 angle_rad);
u8                *CRenderEngine_LockTextureLevel(void *tex_desc, u32 level);
void               CRenderEngine_ResetRenderTargetSurface(void *tex_desc);
void              *CRenderEngine_EnsureBmapD3DTextureAndAlpha(void *tex_desc, s32 alpha_mode);
s32 K22_FASTCALL   CRenderEngine_ComputeAmbientLightIntensity(const void *tex_info, const void *plane_normal, s32 extra_flag);
void K22_FASTCALL  CRenderEngine_SetTextureStage0Ops(s32 color_arg1, s32 alpha_arg1);
void K22_FASTCALL  CRenderEngine_SetCachedTextureStage(s32 stage, void *tex_desc);
void               CRenderEngine_ValidateDirect3DDevice(void);
void K22_FASTCALL  CRenderEngine_AccumulateDynamicPointLightsAtPos(const K22Vec3f *pos_xyz, u32 light_mask);
u32  K22_FASTCALL  CRenderEngine_ComputeVertexLightingColor(s32 ambient, s32 apply_gamma);
void K22_COM_CALL  CRenderEngine_ComputeDepthScaleCoefficients(f32 depth_arg);
void               CRenderEngine_Set2DVertexFVFAndResetBuffer(void);
f32                CRenderEngine_AppendScreenProjectedVertex(f32 sx, f32 sy, s32 alpha);
void               CRenderEngine_SetupOverbrightModulate2xStates(void);
void *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(void *bmap, s32 flags);
u32  K22_FASTCALL  CRenderEngine_PackGammaRgbColor(s32 red, s32 green, s32 blue, s32 apply_gamma);
void               CWorldEntityMgr_SnapshotEntityState(AcknexTypesENTITY *entity);
u32  K22_THISCALL  CWorldEntityMgr_GetEntityRenderTechnique(const void *entity);
void               CRenderEngine_CalculateViewViewportRect(K22View *view);
void               CWorldEntityMgr_SetActiveView(K22View *view);
void               CRenderEngine_SetupCameraViewAndProjection(void);
void               CRenderEngine_ClearViewBuffers(u32 clear_flags);
void               CRenderEngine_ApplyViewportMode(s32 mode);
void               CRenderEngine_OrientClipAndRenderSpriteEntity(void);
void               CWorldEntityMgr_UpdateEntityAmbientJitter(void);
u8                 CRenderEngine_PrepareModelFrameBoundsAndLOD(void);
void               CWorldEntityMgr_RenderModelEntity(void);
void               CRenderEngine_RenderSkyBackdropEntity(AcknexTypesENTITY *entity);
void               CRenderEngine_SetD3DUserClipPlane3(s32 far_mode);
void               CRenderEngine_RenderModelMeshWithTransform(
    s32 face_index,
    f32 pan_deg,
    f32 tilt_deg,
    f32 roll_deg,
    f32 offset_x,
    f32 offset_y,
    f32 offset_z);

/* Module functions (4) */
void CRenderEngine_RenderSpecialOrSkyBspSurface(void);
void CRenderEngine_RenderCurvedSkyDomeLayer(s32 alpha);
void CRenderEngine_RenderSkyEntityLayers(AcknexTypesENTITY *sky_entity, var layer);
void CRenderEngine_RenderScrollingSkyCloudLayer(AcknexTypesENTITY *entity, s32 layer_idx);

#endif /* K22_RENDER_SKY_FOG_EXT_H */

#ifndef K22_RENDER_SKY_FOG_CORE_H
#define K22_RENDER_SKY_FOG_CORE_H

/* =========================================================================
 * Sky & Fog Core: D3D Fog States, Frustum Clipping, Sky Projection & Polygons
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
#define K22_D3DTS_PROJECTION                     3U

#define K22_D3DRS_ZENABLE                        7U
#define K22_D3DRS_ZWRITEENABLE                   14U
#define K22_D3DRS_ALPHATESTENABLE                15U
#define K22_D3DRS_SRCBLEND                       19U
#define K22_D3DRS_DESTBLEND                      20U
#define K22_D3DRS_DITHERENABLE                   26U
#define K22_D3DRS_ALPHABLENDENABLE               27U
#define K22_D3DRS_FOGENABLE                      28U
#define K22_D3DRS_SPECULARENABLE                 29U
#define K22_D3DRS_FOGCOLOR                       34U
#define K22_D3DRS_FOGTABLEMODE                   35U
#define K22_D3DRS_FOGSTART                       36U
#define K22_D3DRS_FOGEND                         37U
#define K22_D3DRS_RANGEFOGENABLE                 48U
#define K22_D3DRS_FOGVERTEXMODE                  140U

#define K22_D3DBLEND_SRCALPHA                    5U
#define K22_D3DBLEND_INVSRCALPHA                 6U

#define K22_D3DFOG_NONE                          0U
#define K22_D3DFOG_LINEAR                        3U

#define K22_D3DTSS_COLORARG1                     2U
#define K22_D3DTSS_ALPHAOP                       4U
#define K22_D3DTSS_ALPHAARG1                     5U

#define K22_D3DTOP_SELECTARG1                    2U
#define K22_D3DTOP_SELECTARG2                    3U
#define K22_D3DTOP_MODULATE                      4U
#define K22_D3DTOP_MODULATE2X                    5U

#define K22_D3DTA_TEXTURE                        2U

#define K22_D3DSAMP_ADDRESSU                     1U
#define K22_D3DSAMP_ADDRESSV                     2U
#define K22_D3DTADDRESS_WRAP                     1U
#define K22_D3DTADDRESS_CLAMP                    3U

#define K22_D3DPT_TRIANGLEFAN                    6U
#define K22_D3DFVF_TLVERTEX_TEX1                 0x2C4U
#define K22_D3D_VERTEX_STRIDE                    0x28U
#define K22_D3DERR_UNSUPPORTEDALPHAOP_VAL        ((s32)0x8876081BU)

/* Outcode, entity, texture & sky/fog engine constants */
#define K22_CLIP_OUT_LEFT                        0x01U
#define K22_CLIP_OUT_RIGHT                       0x02U
#define K22_CLIP_OUT_TOP                         0x04U
#define K22_CLIP_OUT_BOTTOM                      0x08U

#define K22_SKY_FOG_DISABLED_SENTINEL            0xFFFFFFFFU
#define K22_SKY_FOG_OFF_SENTINEL                 0x000000DF
#define K22_SKY_FOG_VAR_MASK                     0x000003FF
#define K22_SKY_FOG_HW_ENABLE_BIT                0x00000080U
#define K22_SKY_PORTAL_CLIP_VIEW_BIT             0x00200000U

#define K22_SKY_ENT_FLAG_PASSABLE                0x00000001U
#define K22_SKY_ENT_FLAG_INVISIBLE_OR_NOFOG      0x00100002U
#define K22_SKY_ENT_FLAG_NO_SHADOW_LIGHT         0x00000002U
#define K22_SKY_ENT_FLAG_ROT_DIRTY               0x00000020U
#define K22_SKY_ENT_FLAG_TRANSLUCENT             0x00000400U
#define K22_SKY_ENT_FLAG_OVERLAY                 0x00001000U
#define K22_SKY_ENT_FLAG_NO_ZBIAS                0x00004000U
#define K22_SKY_ENT_FLAG_ALPHA_8400              0x00008400U
#define K22_SKY_ENT_FLAG_BRIGHT                  0x00200000U
#define K22_SKY_ENT_FLAG_UNLIT_ZMODE             0x00020000U
#define K22_SKY_ENT_FLAG_NOFILTER                0x00000001U
#define K22_SKY_ENT_FLAG_TRANSLUCENT_SHIFT       8
#define K22_SKY_ENT_FLAG_SIGN_ALPHA_MASK         0x8000U
#define K22_SKY_ENT_FLAG_SUB_ALPHA_MASK          0x8400U

#define K22_SKY_TEX_FLAG_UPLOADED                0x00000010U
#define K22_SKY_TEX_FLAG_NO_ALPHATEST            0x00000020U
#define K22_SKY_BMAP_FLAG_ALPHA_BLEND            0x00000100U

#define K22_SKY_PICK_DEPTH_SCALE                 2147483648.0f
#define K22_SKY_DEG_TO_RAD                       0.01745329238474369f
#define K22_SKY_TURN_TO_FIXED16                  182.04444444444445
#define K22_SKY_FIXED16_TO_DEG                   0.0054931640625
#define K22_SKY_FRUSTUM_VERT_BIAS                1.005
#define K22_SKY_PLANE_TYPE_VIEW                  5U
#define K22_SKY_ALPHA_OPAQUE_MASK                0xFF000000U
#define K22_SKY_MIP_FILTER_BIAS_SHIFT            0x7FU
#define K22_SKY_TURB_STEP_SHIFT                  5

/* Minimal Direct3D 9 device COM vtable for sky_fog_core */
typedef struct K22SkyCoreD3dDevice9 K22SkyCoreD3dDevice9;
typedef struct K22SkyCoreD3dDevice9Vtbl {
    void *reserved_0x00[44];
    s32  (K22_COM_CALL *SetTransform)(K22SkyCoreD3dDevice9 *self, u32 state, const K22Mat4x4 *matrix);
    void *reserved_0xB4[12];
    s32  (K22_COM_CALL *SetRenderState)(K22SkyCoreD3dDevice9 *self, u32 state, u32 value);
    void *reserved_0xE8[7];
    s32  (K22_COM_CALL *SetTexture)(K22SkyCoreD3dDevice9 *self, u32 stage, void *texture);
    void *reserved_0x108;
    s32  (K22_COM_CALL *SetTextureStageState)(K22SkyCoreD3dDevice9 *self, u32 stage, u32 type, u32 value);
    void *reserved_0x110;
    s32  (K22_COM_CALL *SetSamplerState)(K22SkyCoreD3dDevice9 *self, u32 sampler, u32 type, u32 value);
    s32  (K22_COM_CALL *ValidateDevice)(K22SkyCoreD3dDevice9 *self, u32 *num_passes);
    void *reserved_0x11C[12];
    s32  (K22_COM_CALL *DrawPrimitiveUP)(
        K22SkyCoreD3dDevice9 *self,
        u32 prim_type,
        u32 prim_count,
        const void *vert_data,
        u32 vert_stride);
    void *reserved_0x150[5];
    s32  (K22_COM_CALL *SetFVF)(K22SkyCoreD3dDevice9 *self, u32 fvf);
} K22SkyCoreD3dDevice9Vtbl;
struct K22SkyCoreD3dDevice9 {
    const K22SkyCoreD3dDevice9Vtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22SkyScreenVert {
    f32 x;
    f32 y;
    f32 z;
    f32 sx;
    f32 sy;
    f32 u;
    f32 v;
    f32 rhw;
} K22SkyScreenVert;

typedef struct K22SkyD3dVertex {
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
} K22SkyD3dVertex;

typedef struct K22SkyBmap {
    u8  pad_0x00[0x0C];
    s32 width;
    s32 height;
    u8  pad_0x14[0x0C];
    u32 flags;
} K22SkyBmap;

typedef struct K22SkyTexDesc {
    void *d3d_tex;
    s32   width;
    s32   height;
    u8    pad_0x0C[0x18];
    u32   flags;
} K22SkyTexDesc;

typedef struct K22SkySpriteAsset {
    u8          pad_0x00[0x30];
    K22SkyBmap **bmap_list;
} K22SkySpriteAsset;

typedef struct K22SkyEntity {
    u8                  pad_0x00[0x34];
    u32                 flags_dw;
    u8                  pad_0x38[0x14];
    s32                 alpha;
    u8                  pad_0x50[0x04];
    s32                 blue;
    s32                 green;
    s32                 red;
    u8                  pad_0x60[0x1CC];
    s32                 u_speed;
    s32                 v_speed;
    u8                  pad_0x234[0x04];
    u32                 inner_flags;
    u8                  pad_0x23C[0x24C];
    K22SkySpriteAsset  *asset;
    u8                  pad_0x48C[0x08];
    K22Vec3f            world_pos;
    K22Vec3f            angles_deg;
    u8                  pad_0x4AC[0x0C];
    K22Mat3x3           rot_matrix;
    u8                  pad_0x4DC[0x65];
    u8                  fog_color_index;
    u8                  alpha_byte;
    u8                  pad_0x543[0x41];
    u32                 render_flags;
    u8                  pad_0x588[0x04];
} K22SkyEntity;

typedef struct K22SkyFogView {
    u8  pad_0x00[0x1C];
    u32 flags;
    u8  pad_0x20[0x38];
    s32 fog_start;
    s32 fog_end;
    u8  pad_0x60[0x20];
    s32 clip_near;
    s32 clip_far;
} K22SkyFogView;

typedef struct K22SkyViewFrustumDir {
    K22Vec3f dir;
    u32      plane_type;
    f32      pad_0x10;
} K22SkyViewFrustumDir;

typedef struct K22SkyCoreRenderEngineExt {
    u8  pad_0x000[0x6F8];
    f32 sky_lod_table_primary[3];
    u8  pad_0x704[0x48];
    f32 sky_lod_table_secondary[3];
} K22SkyCoreRenderEngineExt;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22SkyScreenVert) == 0x20, "K22SkyScreenVert size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkyD3dVertex) == 0x28, "K22SkyD3dVertex size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyBmap, width) == 0x0C, "K22SkyBmap.width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyBmap, height) == 0x10, "K22SkyBmap.height mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyBmap, flags) == 0x20, "K22SkyBmap.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyTexDesc, flags) == 0x24, "K22SkyTexDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, flags_dw) == 0x34, "K22SkyEntity.flags_dw mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, alpha) == 0x4C, "K22SkyEntity.alpha mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, blue) == 0x54, "K22SkyEntity.blue mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, red) == 0x5C, "K22SkyEntity.red mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, inner_flags) == 0x238, "K22SkyEntity.inner_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, asset) == 0x488, "K22SkyEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, fog_color_index) == 0x541, "K22SkyEntity.fog_color_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, alpha_byte) == 0x542, "K22SkyEntity.alpha_byte mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyEntity, render_flags) == 0x584, "K22SkyEntity.render_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyFogView, flags) == 0x1C, "K22SkyFogView.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyFogView, fog_start) == 0x58, "K22SkyFogView.fog_start mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyFogView, fog_end) == 0x5C, "K22SkyFogView.fog_end mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyFogView, clip_near) == 0x80, "K22SkyFogView.clip_near mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyFogView, clip_far) == 0x84, "K22SkyFogView.clip_far mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkyViewFrustumDir) == 0x14, "K22SkyViewFrustumDir size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyCoreRenderEngineExt, sky_lod_table_primary) == 0x6F8, "sky_lod_table_primary offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyCoreRenderEngineExt, sky_lod_table_secondary) == 0x74C, "sky_lod_table_secondary offset mismatch");

/* Cross-module globals & prototypes from symbol_addrs.txt */
extern void *g_active_view;
extern s32   g_portal_viewport_x;
extern f32   g_portal_viewport_y;
extern s32   g_view_viewport_left;
extern s32   g_view_viewport_top;
extern s32   g_view_viewport_right;
extern s32   g_view_viewport_bottom;
extern s32   g_view_scissor_left;
extern s32   g_view_scissor_top;
extern s32   g_view_scissor_right;
extern s32   g_view_scissor_bottom;
extern s32   g_view_cursor_hover_active;
extern s32   g_mouse_pick_handle;
extern s32   g_tex_filter_flags;
extern f64   g_sim_clock_seconds;
extern s32   g_view_eye_dir[3];

K22Mat4x4 *K22_COM_CALL mw_proc_0047e9c9(K22Mat4x4 *out, f32 fov_y, f32 aspect, f32 z_near, f32 z_far);
void       CRenderEngine_InitDefaultD3DRenderStates(void);
void K22_FASTCALL CRenderEngine_ApplyMipmapLodBias(s32 mipmapping_mode, s32 lod_bias_fixed);
void       K22_COM_CALL CRenderEngine_ComputeDepthScaleCoefficients(f32 depth_arg);
void K22_FASTCALL CRenderEngine_ApplySamplerFilterState(u32 filter_mode);
void       CRenderEngine_SetupOverbrightModulate2xStates(void);
void       CRenderEngine_SetupTransparentRenderState(void);
void       CRenderEngine_UpdateSceneLightingParameters(void);
void       CRenderEngine_CalculateMaterialTextureUVOffsets(void);
s32        CRenderEngine_GetEffectiveAmbientLight(void);
u32        CRenderEngine_SetTextureFilterMode(s32 fog_index);
void       K22_FASTCALL CRenderEngine_AccumulateDynamicPointLightsAtPos(const K22Vec3f *pos_xyz, u32 light_mask);
u32        K22_FASTCALL CRenderEngine_ComputeVertexLightingColor(s32 ambient, s32 apply_gamma);
u32        K22_FASTCALL CRenderEngine_PackGammaRgbColor(s32 red, s32 green, s32 blue, s32 apply_gamma);
void       K22_FASTCALL CRenderEngine_SetTextureFilteringState(s32 stage, s32 color_op, s32 alpha_op);
void       K22_FASTCALL CRenderEngine_SetAlphaOrAdditiveBlendState(s32 is_bright);
void       K22_FASTCALL CRenderEngine_SetBlendAndDepthStates(u32 blend_mode, s32 depth_mode);
void *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(void *bmap, s32 unused_flags);
void      *CRenderEngine_EnsureBmapD3DTextureAndAlpha(void *tex_desc, s32 alpha_mode);
s32        K22_FASTCALL CRenderEngine_IsPolygonConvex2D(const f32 *first_xy, s32 vert_stride_bytes, s32 vert_count);
void       Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);
void       CWorldEntityMgr_CopyMatrix3x3(const K22Mat3x3 *src, K22Mat3x3 *dst);
void       CMath_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
void       CMath_VecNormalize(K22Vec3f *vec);
void       CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale);
f32        CMath_GetRandomSignedAngleDeg(f32 angle_deg);
K22Mat4x4 *CRenderEngine_BuildWorldMatrixFromPosAnglesScale(
    const K22Vec3f *pos,
    const K22Vec3f *angles,
    const K22Vec3f *scale,
    s32 unused_flags);
void       CRenderEngine_RenderPanoramicSkyBackdrop(K22SkyBmap *bmap, s32 alpha);

/* Module functions (16) */
void K22_FASTCALL CRenderEngine_SetFogEnableState(s32 fog_color);
void              CRenderEngine_SetD3DUserClipPlane3(s32 far_mode);
u32  K22_COM_CALL CRenderEngine_ComputeClipRectOutcode(f32 pos_x, f32 pos_y);
s32               CRenderEngine_TestPointAgainstClipPlane(const K22Vec3f *point);
void              CRenderEngine_AccumulateSkySurfaceBounds(s32 vertex_count, const K22SkyScreenVert *verts);
u32               CRenderEngine_UpdateViewFogState(void);
void              CRenderEngine_SetupMirrorReflectionClipPlane(void);
u8   K22_FASTCALL CRenderEngine_Clip2DLineSegmentToViewport(f32 *start_x, f32 *start_y, f32 *end_x, f32 *end_y);
void              CRenderEngine_SetupSceneViewAndFogStates(void);
void              CRenderEngine_InitViewSkyProjectionBounds(void);
void              CRenderEngine_ComputeViewClipPlanesAndGuardBand(void);
void              CRenderEngine_ComputeSkyPanoramaUvBasis(const K22SkyBmap *bmap);
void              CRenderEngine_BuildViewFrustumClipPlanes(void);
void              CRenderEngine_RenderSkyBackdropEntity(AcknexTypesENTITY *entity);
void              CRenderEngine_UpdateViewMipLodAndFogParameters(void);
void              CRenderEngine_RenderClippedSpritePolygon(void);

#endif /* K22_RENDER_SKY_FOG_CORE_H */

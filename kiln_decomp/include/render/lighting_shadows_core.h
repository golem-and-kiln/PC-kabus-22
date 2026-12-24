#ifndef K22_RENDER_LIGHTING_SHADOWS_CORE_H
#define K22_RENDER_LIGHTING_SHADOWS_CORE_H

/* =========================================================================
 * Kabus 22 Dynamic Lighting, Shadows, Ambient/Specular & Decal State Core
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL  __stdcall
#define K22_THISCALL  __thiscall
#define K22_FASTCALL  __fastcall
#else
#define K22_COM_CALL
#define K22_THISCALL
#define K22_FASTCALL
#endif

/* Entity internal render flags (+0x584) */
#define K22_RENDENT_FLAG_UNLIT_DYNAMIC   0x00000002U
#define K22_RENDENT_FLAG_FLOOR_TINT      0x00000004U
#define K22_RENDENT_FLAG_HAS_FLOOR_HIT   0x00000010U
#define K22_RENDENT_FLAG_TRACE_FLOOR     0x00000040U
#define K22_RENDENT_FLAG_STATIC_LIT      0x00020000U
#define K22_RENDENT_FLAG_CAST_STENCIL    0x00040000U
#define K22_RENDENT_FLAG_DYNAMIC_TINT    0x00080000U
#define K22_RENDENT_FLAG_BRIGHT_AMBIENT  0x00200000U
#define K22_RENDENT_FLAG_SPECULAR_MASK   0x00400000U
#define K22_RENDENT_FLAG_FOG_ACTIVE      0x00100000U
#define K22_RENDENT_FLAG_FOG_OR_UNLIT    0x00100002U
#define K22_RENDENT_FLAG_TINT_MASK       0x00080004U

/* Entity public flags & flags2 */
#define K22_ENT_SHADOW_CAST_MASK         0x00040000U
#define K22_ENT_SHADOW_SKIP_MASK         0x00060000U
#define K22_ENT_SHADOW_SKIP_UNLIT        0x00020000U
#define K22_ENT_FLAG2_SPOTLIGHT          0x00000002U
#define K22_ENT_FLAG2_UNLIT_NOLIGHT      0x00020000U

/* Dynamic light slot flags & D3DLIGHT9 constants */
#define K22_LIGHT_SLOT_ENABLED           0x00000001U
#define K22_LIGHT_SLOT_ACTIVE_BIT        0x00000002U
#define K22_LIGHT_TYPE_POINT             1
#define K22_LIGHT_TYPE_SPOT              2
#define K22_LIGHT_TYPE_DIRECTIONAL       3

/* BSP surface / node / shadow constants */
#define K22_SURF_MIRROR_OR_FLIP          0x00010000U
#define K22_BSP_STENCIL_SHADOW_FLAG      0x00001000U
#define K22_BSP_HARDWARE_LIGHT_FLAG      0x00000020U
#define K22_TRACE_FLOOR_BASE_FLAGS       0x44000000U
#define K22_TRACE_FLOOR_SHADOW_PASS      0x00000200U
#define K22_TRACE_FLOOR_LIGHT_PASS       0x00000218U
#define K22_TRACE_FLOOR_BOTH_PASSES      0x00060000U
#define K22_STENCIL_SHADOW_RESET_OFF     0x00080000U

/* Scalar / math / color constants */
#define K22_AMBIENT_BRIGHT_BOOST         0x7F
#define K22_AMBIENT_BASE_BIAS            0x80
#define K22_DEFAULT_UNLIT_AMBIENT        0x40
#define K22_ALPHA_OPAQUE                 0xFF
#define K22_ALPHA_SHIFT                  24U
#define K22_BYTE_MASK                    0xFFU
#define K22_DEFAULT_FLOOR_AMBIENT        0x32U
#define K22_INV_255_F                    0.00392156886f
#define K22_LIGHT_MONO_WEIGHT            0.3300000131f
#define K22_DEG_TO_RAD_F                 0.01745329238f
#define K22_SUN_COLOR_SCALE_F            0.02f
#define K22_SHADOW_RANGE_SCALE_F         0.01f
#define K22_SPOT_RANGE_PADDING_F         200.0f
#define K22_PORTAL_DEPTH_BIAS_EPS        3.051757812e-05f
#define K22_FOG_NEAR_ZERO_THRESHOLD      0.001
#define K22_FOG_NEAR_CLAMP_FACTOR        2.43e+09f
#define K22_FOG_LOW_THRESHOLD            10.0
#define K22_FOG_LOW_NUMERATOR            2430000.0
#define K22_FOG_HIGH_BASE                100.0
#define K22_FOG_HIGH_SCALE               30.0
#define K22_SUN_SHADOW_HEIGHT_NUM        0.75
#define K22_SUN_TAN_MIN                  0.01f
#define K22_MIN_LIGHT_DIST_SQ            1.0f
#define K22_MAX_LIGHT_SEARCH_DIST_SQ     1000000.0f
#define K22_LIGHT_INTENSITY_BIAS         100
#define K22_LIGHT_SLOT_STRIDE_DWORDS     0x27U
#define K22_FALLBACK_COLOR_DEFAULT       (-127)
#define K22_FALLBACK_COLOR_MAX           127
#define K22_FOG_INDEX_MIN                0
#define K22_FOG_INDEX_MAX                4
#define K22_TEXINFO_MAX_FOG_INDEX        5
#define K22_SPECULAR_ALBEDO_THRESHOLD    50
#define K22_SPECULAR_POWER_STEP_F        0.5f
#define K22_SPECULAR_POWER_BASE_F        2.0f
#define K22_LIGHT_BIT_SHIFT_MASK         31U
#define K22_TRACE_RAY_Z_FAILURE          (-1024)

#pragma pack(push, 4)

typedef struct K22D3DLight9 {
    s32      type;
    f32      diffuse_r;
    f32      diffuse_g;
    f32      diffuse_b;
    f32      diffuse_a;
    f32      specular_r;
    f32      specular_g;
    f32      specular_b;
    f32      specular_a;
    f32      ambient_r;
    f32      ambient_g;
    f32      ambient_b;
    f32      ambient_a;
    K22Vec3f position;
    K22Vec3f direction;
    f32      range;
    f32      falloff;
    f32      attenuation0;
    f32      attenuation1;
    f32      attenuation2;
    f32      theta;
    f32      phi;
} K22D3DLight9;

typedef struct LightingShadowsCoreK22LightSlot {
    AcknexTypesENTITY       *entity;
    f32           range;
    f32           range_sq;
    f32           timestamp;
    f32           color_b;
    f32           color_g;
    f32           color_r;
    f32           color_sum;
    u32           flags;
    K22D3DLight9  d3d_light;
    K22Vec4f      cached_pos_and_range;
} LightingShadowsCoreK22LightSlot;

typedef struct K22StencilShadowState {
    u8  pad_0x00[0x80000];
    u32 edge_count;
} K22StencilShadowState;

typedef struct K22RenderEntity {
    AcknexTypesENTITY   base;
    u8       pad_0x258[0x230];
    void    *asset;
    u32      render_slot[2];
    K22Vec3f world_pos;
    K22Vec3f world_angles;
    K22Vec3f world_scale;
    u8       pad_0x4B8[0x24];
    f32      camera_dist_sq;
    u8       pad_0x4E0[0x61];
    u8       fog_color_idx;
    u8       packed_alpha;
    u8       packed_albedo;
    u8       tint_blue;
    u8       tint_green;
    u8       tint_red;
    u8       pad_0x547;
    s16      floor_light;
    s16      light_blue;
    s16      light_green;
    s16      light_red;
    u8       pad_0x550[4];
    s16      effective_ambient;
    s16      packed_ambient;
    u8       pad_0x558[4];
    f32      shadow_floor_z;
    K22Vec3f shadow_floor_normal;
    u8       pad_0x56C[0x18];
    u32      internal_flags;
    u16      internal_flags_hi;
    u8       pad_0x58A[2];
} K22RenderEntity;

typedef struct K22SurfaceTexInfo {
    f32   vecs[2][4];
    f32   mip_scale;
    void *texture;
    u32   flags;
    s32   anim_a;
    s32   anim_b;
} K22SurfaceTexInfo;

typedef struct K22LightBspPlane {
    K22Vec3f normal;
    f32      dist;
} K22LightBspPlane;

typedef struct K22LightBspNode {
    s32                     contents;
    u8                      pad_0x04[0x20];
    K22LightBspPlane       *plane;
    struct K22LightBspNode *children[2];
    s32                     firstface;
    s32                     numfaces;
} K22LightBspNode;

typedef struct K22LightmappedSurface {
    K22SurfaceTexInfo *texinfo;
    u32                pad_0x04;
    u32                light_frame_tag;
    u32                dynamic_light_mask;
    u32                flags;
    K22LightBspPlane  *plane;
    s32                firstedge;
    s32                numedges;
    s32                tex_mins[2];
    s32                extents[2];
    u32                lightmap_x;
    u32                lightmap_y;
    u8                *samples;
    u8                *lightmap_pixels;
    u8                 lightmap_shift;
    u8                 pad_0x41[3];
    void              *lightmap_d3dtex;
    void              *mesh_verts;
} K22LightmappedSurface;

typedef struct K22SoftwareVertex {
    f32 sx;
    f32 sy;
    f32 fog;
    f32 rhw;
    u32 color;
    u32 specular;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
} K22SoftwareVertex;

typedef struct K22LightProjectedVertex {
    f32 sx;
    f32 sy;
    f32 rhw;
    u32 specular;
    u32 diffuse;
    f32 fog;
    u32 clip_flags;
    u32 pad_0x1C;
} K22LightProjectedVertex;

typedef struct K22RenderLightingState {
    AcknexTypesENTITY       *entity_list_head;
    u8            pad_0x004[0x90];
    K22D3DLight9 *active_sun_d3dlight_ptr;
    f32           entity_diffuse_scale;
    f32           stencil_shadow_range_sq;
    K22Vec3f      entity_light_dir;
    u32           sun_packed_color;
    f32           entity_specular_power;
    f32           sun_color_scale;
    u32           pad_0x0B8;
    K22Vec3f      sun_dir;
    f32           fog_factor;
    K22Vec3f      entity_light_dir_world;
    u32           light_frame_counter;
    s32           accum_light_green;
    s32           ambient_light_level;
    u32           entity_fog_mode;
    s32           shadow_threshold;
    s32           accum_light_red;
    u32           active_sw_light_mask;
    s32           current_fog_mode;
    LightingShadowsCoreK22LightSlot *nearest_dyn_light;
    f32           entity_specular_intensity;
    K22Vec3f      entity_specular_half_dir;
    f32           shadow_offset;
    K22Vec3f      sun_pos_temp;
    s32           accum_light_blue;
    K22Vec3f      sun_shadow_offset_dir;
    s32           entity_ambient_bias;
    u32           pad_0x130;
    s32           global_fog_color_idx;
    u32           pad_0x138;
    s32           hw_point_or_spot_active;
    s32           force_reenable_d3d_lights;
    LightingShadowsCoreK22LightSlot *sun_light_slot;
    K22Vec4f      default_light_color;
    K22Vec4f      sun_pos_and_range;
    K22Vec4f      sun_dir_packed;
    K22Vec4f      nearest_light_vec;
    u32           nearest_light_flags;
    u8            pad_0x18C[0x0C];
    K22Vec3f      particle_axis_u;
    K22Vec3f      particle_axis_v;
    u32           pad_0x1B0;
    K22Vec3f      sun_target_pos;
    u8            pad_0x1C0[0x3E4];
    f32           lmap_atlas_tile_w;
    f32           lmap_atlas_tile_h;
    f32           lmap_atlas_tile_d;
    u8            pad_0x5B0[0x0C];
    K22Vec3f      camera_view_pos;
    u8            pad_0x5C8[0x08];
    void         *current_tex_desc;
    u8            pad_0x5D4[0x40];
    s32           vertex_alpha_override_enabled;
    u32           vertex_ambient_argb;
    f32           detail_uv_scale;
    u8            pad_0x620[0x08];
    f32           tex_uv_offset_u;
    f32           tex_uv_offset_v;
    u8            pad_0x630[0x1C];
    f32           lmap_uv_bias[5];
    f32           lmap_uv_scale[5];
    f32           lmap_uv_trim[5];
    u8            pad_0x688[0x04];
    s32           cached_alpha_blend_mode;
    s32           cached_z_mode;
    s32           cached_alpha_test;
    u8            pad_0x698[0x18];
    s32           cached_tss0_colorop;
    s32           cached_tss1_colorop;
    s32           cached_tss0_alphaop;
    s32           cached_tss1_alphaop;
    u32           cached_ambient_color;
    void         *active_effect;
    void         *active_d3d_material;
    u32           effect_pass_count;
    u8            pad_0x6D0[0x10];
    s32           decal_max_u;
    u8            pad_0x6E4[0x0C];
    AcknexTypesENTITY       *last_uv_entity;
    s32           decal_max_v;
    u8            pad_0x6F8[0x14];
    s32           decal_min_u;
    u32           pad_0x710;
    f32           decal_tex_height;
    u8            pad_0x718[0x0C];
    s32           decal_min_v;
    u32           pad_0x728;
    f32           decal_origin_u;
    f32           decal_origin_v;
    f32           decal_depth_bias;
    u8            pad_0x738[0x10];
    K22SoftwareVertex *lightmap_vb_cursor;
    u8            pad_0x74C[0x0C];
    u32           validate_device_passes;
    u32           pad_0x75C;
    void         *d3d_device;
    u8            pad_0x764[0x0C];
    void         *cached_stage_textures[8];
    u8            pad_0x790[0x1D0];
    K22Mat3x3     entity_rot_mat;
    u8            pad_0x984[0xBC];
    s32           unlit_override_flag;
} K22RenderLightingState;

#pragma pack(pop)

/* D3D9 device COM vtable for light setup (SetLight @ +0xCC, LightEnable @ +0xD4) */
typedef struct K22LightD3dDevice9 K22LightD3dDevice9;
typedef struct K22LightD3dDevice9Vtbl {
    void *reserved_0x00_to_0xc8[51];
    s32  (K22_COM_CALL *SetLight)(K22LightD3dDevice9 *self, u32 index, const K22D3DLight9 *light);
    void *reserved_0xd0;
    s32  (K22_COM_CALL *LightEnable)(K22LightD3dDevice9 *self, u32 index, s32 enable);
} K22LightD3dDevice9Vtbl;
struct K22LightD3dDevice9 {
    const K22LightD3dDevice9Vtbl *lpVtbl;
};

/* Layout assertions matching K22.exe x86-32 ABI */
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DLight9) == 0x68, "K22D3DLight9 must be 0x68 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(LightingShadowsCoreK22LightSlot) == 0x9C, "K22LightSlot must be 0x9C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(LightingShadowsCoreK22LightSlot, d3d_light) == 0x24, "K22LightSlot.d3d_light mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(LightingShadowsCoreK22LightSlot, cached_pos_and_range) == 0x8C, "K22LightSlot.cached_pos_and_range mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntity, world_pos) == 0x494, "K22RenderEntity.world_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntity, camera_dist_sq) == 0x4DC, "K22RenderEntity.camera_dist_sq mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntity, floor_light) == 0x548, "K22RenderEntity.floor_light mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntity, effective_ambient) == 0x554, "K22RenderEntity.effective_ambient mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntity, shadow_floor_z) == 0x55C, "K22RenderEntity.shadow_floor_z mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntity, internal_flags) == 0x584, "K22RenderEntity.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SurfaceTexInfo) == 0x34, "K22SurfaceTexInfo must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22LightmappedSurface) == 0x4C, "K22LightmappedSurface must be 0x4C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22SoftwareVertex) == 0x28, "K22SoftwareVertex must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22LightProjectedVertex) == 0x20, "K22LightProjectedVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, active_sun_d3dlight_ptr) == 0x094, "K22RenderLightingState.active_sun_d3dlight_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, sun_dir) == 0x0BC, "K22RenderLightingState.sun_dir mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, entity_ambient_bias) == 0x12C, "K22RenderLightingState.entity_ambient_bias mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, sun_light_slot) == 0x144, "K22RenderLightingState.sun_light_slot mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, particle_axis_u) == 0x198, "K22RenderLightingState.particle_axis_u mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, sun_target_pos) == 0x1B4, "K22RenderLightingState.sun_target_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, lmap_atlas_tile_w) == 0x5A4, "K22RenderLightingState.lmap_atlas_tile_w mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, active_effect) == 0x6C4, "K22RenderLightingState.active_effect mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, lightmap_vb_cursor) == 0x748, "K22RenderLightingState.lightmap_vb_cursor mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, d3d_device) == 0x760, "K22RenderLightingState.d3d_device mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, entity_rot_mat) == 0x960, "K22RenderLightingState.entity_rot_mat mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderLightingState, unlit_override_flag) == 0xA40, "K22RenderLightingState.unlit_override_flag mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22LightD3dDevice9Vtbl, SetLight) == 0xCC, "SetLight vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22LightD3dDevice9Vtbl, LightEnable) == 0xD4, "LightEnable vtbl mismatch");

/* Cross-module globals not yet in engine_globals.h (from K22.exe .data/.bss) */
extern var *g_ack_floor_range;  /* VA 0x00665DC0: Acknex FLOOR_RANGE ENGINE_VAR */
extern s32  g_portal_pass_active;

/* Module functions (18) */
s32             CRenderEngine_GetEffectiveAmbientLight(void);
const K22Vec4f *K22_FASTCALL CRenderEngine_GetDynamicLightColor(s32 light_index);
void            CRenderEngine_ClearAllDynamicLights(void);
void            CRenderEngine_SetupDecalDepthBiasAndLighting(void);
void            CRenderEngine_AppendLightmappedVertex(
                    f32 screen_x,
                    f32 screen_y,
                    f32 rhw,
                    f32 fog_val,
                    f32 u,
                    f32 v,
                    u32 specular,
                    u32 diffuse);
void K22_THISCALL CRenderEngine_SetupLightColorFromEntity(LightingShadowsCoreK22LightSlot *slot);
void            CRenderEngine_UpdateSceneLightingParameters(void);
s32  K22_FASTCALL CRenderEngine_ComputeAmbientLightIntensity(
                    const K22SurfaceTexInfo *texinfo,
                    const K22Vec3f *normal,
                    s32 negate_normal);
void K22_FASTCALL CRenderEngine_TagBspSurfacesInLightRadius(
                    const LightingShadowsCoreK22LightSlot *slot,
                    u32 light_bitmask,
                    const K22LightBspNode *node,
                    K22LightmappedSurface *surfaces);
void K22_FASTCALL CRenderEngine_UpdateActiveD3DLight(s32 tex_ambient, s32 surface_intensity);
void K22_THISCALL CRenderEngine_SetupLightAttenuationAndRange(LightingShadowsCoreK22LightSlot *slot);
void K22_FASTCALL CRenderEngine_AccumulateDynamicPointLightsAtPos(const f32 *pos_xyz, u32 light_mask);
const K22Vec4f *K22_THISCALL CRenderEngine_FindNearestDynamicLightVector(const K22Vec3f *pos);
u32  K22_FASTCALL CRenderEngine_ComputeVertexLightingColor(s32 base_intensity, s32 apply_gamma);
void            CRenderEngine_TraceEntityFloorHeightAndLight(void);
void            CRenderEngine_RenderModelStencilShadowVolume(
                    void *d3d_dev,
                    void *mesh,
                    const u16 *indices,
                    const K22Vec3f *light_pos);
void            CRenderEngine_CalculateVertexDiffuseAndSpecular(
                    K22LightProjectedVertex *out_vert,
                    const K22Vec3f *normal);
void            CRenderEngine_UpdateSunLightDirectionAndColor(void);

/* Cross-module engine & middleware prototypes */
u32  K22_FASTCALL CRenderEngine_PackGammaRgbColor(s32 red, s32 green, s32 blue, s32 apply_gamma);
s32  K22_FASTCALL CRenderEngine_DispatchTraceRay(const K22Vec3f *start_pos, const K22Vec3f *end_pos, u32 mode_flags);
void CRenderEngine_ResetRenderTargetParams(void *render_slot);

void CWorldEntityMgr_GetEntityBoundingBoxCenter(const K22RenderEntity *entity, K22Vec3f *out_center);
void CWorldEntityMgr_CreateQuadVertexBuffer(void *d3d_device_ptr);
u32  CWorldEntityMgr_BuildMeshSilhouetteShadowEdges(void *shadow_buf, void *mesh, const u16 *indices, K22Vec3f light_dir);
u32  CWorldEntityMgr_RenderStencilShadowVolume(void *shadow_buf, void *d3d_dev);

void CMath_AnglesToDirectionVector(K22Vec3f *out_dir, f32 pan_deg, f32 tilt_deg);
void CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale);
void CMath_VecNormalize(K22Vec3f *vec);
u32  CMath_GenerateRandomDword(const K22Vec3f *color_vec, f32 alpha);
void CMath_GenerateRandomVector(const K22Vec3f *src_vec, var *dst_var_vec);

f32 *K22_COM_CALL mw_proc_0047d82f(f32 *out_mat, f32 *out_det, const f32 *src_mat);

#endif /* K22_RENDER_LIGHTING_SHADOWS_CORE_H */

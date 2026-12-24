#ifndef K22_RENDER_WORLD_GEOMETRY_OPS_H
#define K22_RENDER_WORLD_GEOMETRY_OPS_H

/* =========================================================================
 * Render Engine Particle Quads, BSP Traversal & Hardware/Projected Meshes
 * ========================================================================= */

#include "engine_globals.h"
#include "math/matrix_transform.h"
#include "render/materials_shaders_core.h"
#include "render/particle_pool.h"

/* Direct3D 9 FVF, primitive types, render states & sampler constants */
#define K22_WGO_FVF_2D_SCREEN_TEX2          0x02C4U
#define K22_WGO_FVF_SPRITE_3D               0x00100312U

#define K22_WGO_D3DPT_TRIANGLELIST          4U
#define K22_WGO_D3DPT_TRIANGLEFAN           6U
#define K22_WGO_VERTEX_STRIDE_2D            0x28U
#define K22_WGO_VERTEX_STRIDE_SPRITE        0x34U

#define K22_WGO_D3DRS_ZENABLE               7U
#define K22_WGO_D3DRS_ZWRITEENABLE          14U
#define K22_WGO_D3DRS_ALPHATESTENABLE       15U
#define K22_WGO_D3DRS_CULLMODE              22U
#define K22_WGO_D3DRS_ALPHABLENDENABLE      27U
#define K22_WGO_D3DRS_SPECULARENABLE        29U

#define K22_WGO_D3DCULL_CW                  2U
#define K22_WGO_D3DCULL_CCW                 3U

#define K22_WGO_D3DTSS_COLOROP              1U
#define K22_WGO_D3DTSS_ALPHAOP              4U
#define K22_WGO_D3DTOP_DISABLE              1U
#define K22_WGO_D3DTOP_SELECTARG1           2U
#define K22_WGO_D3DTOP_SELECTARG2           3U
#define K22_WGO_D3DTOP_MODULATE             4U
#define K22_WGO_D3DTOP_MODULATE2X           5U
#define K22_WGO_D3DTOP_ADDSIGNED            8U

#define K22_WGO_D3DSAMP_ADDRESSU            1U
#define K22_WGO_D3DSAMP_ADDRESSV            2U
#define K22_WGO_D3DTADDRESS_WRAP            1U
#define K22_WGO_D3DTADDRESS_CLAMP           3U

#define K22_WGO_D3DERR_UNSUPPORTEDALPHAOP   ((s32)0x8876081B)

/* Particle, entity, texture & BSP clip flags */
#define K22_WGO_PARTICLE_BEAM_MASK          0x00000300U
#define K22_WGO_PARTICLE_BEAM_STRETCH_BIT   0x00000100U
#define K22_WGO_PARTICLE_BEAM_STREAK_BIT    0x00000200U
#define K22_WGO_PARTICLE_ALPHA_OR_BRIGHT    0x00008400U
#define K22_WGO_PARTICLE_HIGH_ALPHA_BIT     0x00008000U
#define K22_WGO_PARTICLE_BRIGHT_BIT         0x00200000U
#define K22_WGO_PARTICLE_COLORED_WORLD_BIT  0x02000000U

#define K22_WGO_TEX_DESC_ALPHA_CHANNEL_BIT  0x20U
#define K22_WGO_TEX_DESC_UPLOADED_BIT       0x10U

#define K22_WGO_ENT_FLAG_ALPHA_BIT          0x00000400U
#define K22_WGO_ENT_FLAG_OVERLAY_BIT        0x00001000U
#define K22_WGO_ENT_FLAG_HIGH_ALPHA_BIT     0x00008000U
#define K22_WGO_ENT_FLAG_NOFILTER_BIT       0x00010000U
#define K22_WGO_ENT_FLAG_SPECULAR_BIT       0x00400000U
#define K22_WGO_ENT_FLAG_DYNAMIC_LIGHT_BIT  0x00080000U
#define K22_WGO_ENT_FLAG_SKIN_ALPHA_BIT     0x00080000U
#define K22_WGO_ENT_FLAG_SPRITE_BLEND_BIT   0x00020000U
#define K22_WGO_ENT_FLAG_TRANSFORM_MASK     0x00001020U
#define K22_WGO_ENT_FLAG_PICK_HIDE_BIT      0x01U

#define K22_WGO_MODEL_DATA_HW_VTX_BIT       0x80U

#define K22_WGO_PROJ_FLAG_CLIP_MASK         0x1FU
#define K22_WGO_PROJ_FLAG_BEHIND_NEAR_BIT   0x00000010U
#define K22_WGO_PROJ_FLAG_CULLED_FAR_BIT    0x00000020U
#define K22_WGO_PROJ_FLAG_LIGHT_FAR_BIT     0x00000100U
#define K22_WGO_OUTCODE_LEFT                0x01U
#define K22_WGO_OUTCODE_TOP                 0x02U
#define K22_WGO_OUTCODE_RIGHT               0x04U
#define K22_WGO_OUTCODE_BOTTOM              0x08U

#define K22_WGO_ALPHA_MODE_OVERLAY          1
#define K22_WGO_ALPHA_MODE_BLEND            16
#define K22_WGO_ALPHA_MODE_BRIGHT           (-10)

#define K22_WGO_FIXED_COLOR_BYTE_MASK       0x0003FC00
#define K22_WGO_FIXED_BLUE_MASK             0x000003FC
#define K22_WGO_FIXED_BLUE_PRE_SHIFT        8
#define K22_WGO_FIXED_BG_POST_SHIFT         2
#define K22_WGO_FIXED_RED_SHIFT             6
#define K22_WGO_SHIFT_BITS_MASK             0x1FU
#define K22_WGO_FIXED_ROUND_BIT             9U
#define K22_WGO_FIXED_SHIFT                 10

#define K22_WGO_BYTE_MAX                    0xFF
#define K22_WGO_ALPHA_SHIFT                 24
#define K22_WGO_OPAQUE_WHITE_RGB            0x00FFFFFFU
#define K22_WGO_OPAQUE_ALPHA_DWORD          0xFF000000U
#define K22_WGO_FIXED_UNIT_F                1024.0f
#define K22_WGO_CLIP_AREA_SCALE_F           (-2.0f)
#define K22_WGO_PARTICLE_SCALE_FIXED_F      32768.0f
#define K22_WGO_BEAM_STEP_MULT_D            6.0
#define K22_WGO_BEAM_LEN_THRESH_D           2.0
#define K22_WGO_TERRAIN_LOD_MARGIN_MULT_F   3.0f
#define K22_WGO_TERRAIN_MIN_W_F             0.1f
#define K22_WGO_TERRAIN_NEG_MIN_W_F         (-0.1f)
#define K22_WGO_TERRAIN_DEFAULT_INV_W_F     10.0f
#define K22_WGO_HALF_D                      0.5
#define K22_WGO_HALF_F                      0.5f

#define K22_WGO_VIS_COUNTER_STEP            0x400
#define K22_WGO_VIS_COUNTER_DOUBLE_STEP     0x800
#define K22_WGO_BSP_CONTENTS_SOLID          (-128)
#define K22_WGO_BSP_PLANE_AXIAL_MAX         3
#define K22_WGO_BSP_FRUSTUM_PLANE_COUNT     4
#define K22_WGO_BSP_FRUSTUM_ALL_MASK        0x0FU
#define K22_WGO_BLEND_MODE_ALPHA_OR_DEPTH   2

#pragma pack(push, 4)

typedef struct K22WgoD3dDevice9 K22WgoD3dDevice9;

typedef struct K22WgoD3dDevice9Vtbl {
    void *reserved_00[57];
    s32 (K22_COM_CALL *SetRenderState)(
        K22WgoD3dDevice9 *self,
        u32 state,
        u32 value);
    void *reserved_e8[7];
    s32 (K22_COM_CALL *SetTexture)(
        K22WgoD3dDevice9 *self,
        u32 stage,
        K22IDirect3DTexture9 *texture);
    void *reserved_108;
    s32 (K22_COM_CALL *SetTextureStageState)(
        K22WgoD3dDevice9 *self,
        u32 stage,
        u32 type,
        u32 value);
    void *reserved_110;
    s32 (K22_COM_CALL *SetSamplerState)(
        K22WgoD3dDevice9 *self,
        u32 sampler,
        u32 type,
        u32 value);
    s32 (K22_COM_CALL *ValidateDevice)(
        K22WgoD3dDevice9 *self,
        u32 *num_passes);
    void *reserved_11c[11];
    s32 (K22_COM_CALL *DrawIndexedPrimitive)(
        K22WgoD3dDevice9 *self,
        u32 prim_type,
        s32 base_vertex_index,
        u32 min_vertex_index,
        u32 num_vertices,
        u32 start_index,
        u32 prim_count);
    s32 (K22_COM_CALL *DrawPrimitiveUP)(
        K22WgoD3dDevice9 *self,
        u32 prim_type,
        u32 prim_count,
        const void *vertex_stream_zero_data,
        u32 vertex_stream_zero_stride);
    void *reserved_150[5];
    s32 (K22_COM_CALL *SetFVF)(
        K22WgoD3dDevice9 *self,
        u32 fvf);
    void *reserved_168[10];
    s32 (K22_COM_CALL *SetStreamSource)(
        K22WgoD3dDevice9 *self,
        u32 stream_number,
        void *stream_data,
        u32 offset_in_bytes,
        u32 stride);
    void *reserved_194[3];
    s32 (K22_COM_CALL *SetIndices)(
        K22WgoD3dDevice9 *self,
        void *index_data);
} K22WgoD3dDevice9Vtbl;

struct K22WgoD3dDevice9 {
    const K22WgoD3dDevice9Vtbl *lpVtbl;
};

typedef struct K22WgoD3dResource K22WgoD3dResource;

typedef struct K22WgoD3dResourceVtbl {
    void *reserved_00[2];
    u32 (K22_COM_CALL *Release)(K22WgoD3dResource *self);
} K22WgoD3dResourceVtbl;

struct K22WgoD3dResource {
    const K22WgoD3dResourceVtbl *lpVtbl;
};

typedef struct K22WgoD3dxMesh K22WgoD3dxMesh;

typedef struct K22WgoD3dxMeshVtbl {
    void *reserved_00[3];
    s32 (K22_COM_CALL *DrawSubset)(K22WgoD3dxMesh *self, u32 attrib_id);
    u32 (K22_COM_CALL *GetNumFaces)(K22WgoD3dxMesh *self);
    u32 (K22_COM_CALL *GetNumVertices)(K22WgoD3dxMesh *self);
    u32 (K22_COM_CALL *GetFVF)(K22WgoD3dxMesh *self);
    void *reserved_1c[6];
    s32 (K22_COM_CALL *GetVertexBuffer)(K22WgoD3dxMesh *self, void **out_vb);
    s32 (K22_COM_CALL *GetIndexBuffer)(K22WgoD3dxMesh *self, void **out_ib);
} K22WgoD3dxMeshVtbl;

struct K22WgoD3dxMesh {
    const K22WgoD3dxMeshVtbl *lpVtbl;
};

typedef struct K22WgoD3dxEffect K22WgoD3dxEffect;

typedef struct K22WgoD3dxEffectVtbl {
    void *reserved_00[65];
    s32 (K22_COM_CALL *Begin)(K22WgoD3dxEffect *self, u32 *passes, u32 flags);
    s32 (K22_COM_CALL *BeginPass)(K22WgoD3dxEffect *self, u32 pass);
    s32 (K22_COM_CALL *CommitChanges)(K22WgoD3dxEffect *self);
    s32 (K22_COM_CALL *EndPass)(K22WgoD3dxEffect *self);
    s32 (K22_COM_CALL *End)(K22WgoD3dxEffect *self);
} K22WgoD3dxEffectVtbl;

struct K22WgoD3dxEffect {
    const K22WgoD3dxEffectVtbl *lpVtbl;
};

typedef struct K22WgoParticleBmap {
    AcknexTypesBMAP  base;
    u8    pad_0x28[0x1C];
    f32   uv_u0;
    f32   uv_v0;
    f32   uv_u1;
    f32   uv_v1;
    u32   pad_0x54[3];
} K22WgoParticleBmap;

typedef struct K22WgoScreenVertex2D {
    f32 x;
    f32 y;
    f32 z;
    f32 rhw;
    u32 diffuse;
    u32 specular;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
} K22WgoScreenVertex2D;

typedef struct K22WgoProjectedVertex {
    f32 x;
    f32 y;
    f32 inv_w;
    f32 pad_0x0C;
    u32 color;
    f32 z;
    u32 clip_flags;
    u32 pad_0x1C;
} K22WgoProjectedVertex;

typedef struct K22WgoModelSourceVert {
    K22Vec3f pos;
    f32      pad_0x0C[4];
} K22WgoModelSourceVert;

typedef struct K22WgoModelMetrics {
    u8  pad_0x00[0x28];
    s32 terrain_verts_x;
    s32 terrain_verts_y;
    u8  pad_0x30[0x0C];
    s32 num_verts;
} K22WgoModelMetrics;

typedef struct K22WgoModelTri {
    u16 vert_indices[3];
    u16 pad_0x06;
    f32 u[3];
    f32 v[3];
} K22WgoModelTri;

typedef struct K22WgoSpriteSrcVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 pad_0x0C[2];
    f32 u;
    f32 v;
    u32 pad_0x1C;
} K22WgoSpriteSrcVertex;

typedef struct K22WgoSpriteHwVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    u32 pad_0x28[3];
} K22WgoSpriteHwVertex;

typedef struct K22WgoEntity {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x230];
    void  *asset;
    u8     pad_0x48C[0x08];
    K22Vec3f pos_f;
    f32    pan_f;
    f32    tilt_f;
    f32    roll_f;
    K22Vec3f scale_f;
    u8     pad_0x4B8[0x98];
    s16    frame;
    u8     pad_0x552[0x32];
    u32    render_flags;
} K22WgoEntity;

typedef struct K22WgoBspPlane {
    K22Vec3f normal;
    f32      dist;
    s8       type;
    u8       pad_0x11[3];
} K22WgoBspPlane;

typedef struct K22WgoBspSurface {
    u32 pad_0x00;
    u32 visframe;
    u8  pad_0x08[0x44];
} K22WgoBspSurface;

typedef struct K22WgoBspNode {
    s32                     contents;
    u32                     visframe;
    f32                     bounds[6];
    struct K22WgoBspNode   *parent;
    union {
        struct {
            K22WgoBspPlane       *plane;
            struct K22WgoBspNode *children[2];
        } branch;
        struct {
            K22WgoBspSurface **first_mark_surface;
            s32                num_mark_surfaces;
            u32                cluster_order;
        } leaf;
    } node_data;
} K22WgoBspNode;

typedef struct K22WgoBspWorldData {
    u8             pad_0x00[0x3C];
    u32            world_flags;
    u8             pad_0x40[0x10];
    K22WgoBspNode *root_node;
} K22WgoBspWorldData;

typedef struct K22WgoBspAssetDesc {
    u8                pad_0x00[0x30];
    K22ParticleBspData *bsp_data;
    s32               frame_count;
} K22WgoBspAssetDesc;

typedef struct K22WgoFrustumPlaneEntry {
    K22Vec3f normal;
    f32      dist;
    u32      signbits_pad[2];
} K22WgoFrustumPlaneEntry;

typedef struct K22WgoFrustumAabbCorners {
    u32 idx[6];
} K22WgoFrustumAabbCorners;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22WgoFrustumPlaneEntry) == 0x18, "K22WgoFrustumPlaneEntry must be 0x18 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WgoFrustumAabbCorners) == 0x18, "K22WgoFrustumAabbCorners must be 0x18 bytes");

K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, SetRenderState) == 0xE4, "SetRenderState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, SetTexture) == 0x104, "SetTexture vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, SetTextureStageState) == 0x10C, "SetTextureStageState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, SetSamplerState) == 0x114, "SetSamplerState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, ValidateDevice) == 0x118, "ValidateDevice vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, DrawIndexedPrimitive) == 0x148, "DrawIndexedPrimitive vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, DrawPrimitiveUP) == 0x14C, "DrawPrimitiveUP vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, SetFVF) == 0x164, "SetFVF vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, SetStreamSource) == 0x190, "SetStreamSource vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dDevice9Vtbl, SetIndices) == 0x1A0, "SetIndices vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dxEffectVtbl, Begin) == 0x104, "ID3DXEffect.Begin mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dxEffectVtbl, BeginPass) == 0x108, "ID3DXEffect.BeginPass mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dxEffectVtbl, EndPass) == 0x110, "ID3DXEffect.EndPass mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoD3dxEffectVtbl, End) == 0x114, "ID3DXEffect.End mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22WgoParticleBmap) == 0x60, "K22WgoParticleBmap must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoParticleBmap, uv_u0) == 0x44, "K22WgoParticleBmap.uv_u0 mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22WgoScreenVertex2D) == 0x28, "K22WgoScreenVertex2D must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WgoProjectedVertex) == 0x20, "K22WgoProjectedVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WgoModelSourceVert) == 0x1C, "K22WgoModelSourceVert must be 0x1C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WgoModelTri) == 0x20, "K22WgoModelTri must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WgoSpriteSrcVertex) == 0x20, "K22WgoSpriteSrcVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WgoSpriteHwVertex) == 0x34, "K22WgoSpriteHwVertex must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoEntity, pos_f) == 0x494, "K22WgoEntity.pos_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoEntity, pan_f) == 0x4A0, "K22WgoEntity.pan_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoEntity, scale_f) == 0x4AC, "K22WgoEntity.scale_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoEntity, frame) == 0x550, "K22WgoEntity.frame mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoEntity, render_flags) == 0x584, "K22WgoEntity.render_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WgoBspNode, node_data) == 0x24, "K22WgoBspNode.node_data mismatch");

/* Cross-module globals (defined in render/view_render.c) */
extern s32 g_level_render_ready;
extern u32 g_tex_filter_flags;
extern s32 g_view_cursor_hover_active;

/* Cross-module prototypes (all verified in symbol_addrs.txt / sibling headers) */
void              Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
s32               CRenderEngine_TestPointAgainstClipPlane(const K22Vec3f *point);
u32 K22_COM_CALL  CRenderEngine_ComputeClipRectOutcode(f32 screen_x, f32 screen_y);
u8  K22_FASTCALL  CRenderEngine_Clip2DLineSegmentToViewport(
                      f32 *x1,
                      f32 *y1,
                      f32 *x2,
                      f32 *y2);
MaterialsShadersCoreK22D3dTexDesc    *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 alpha_mode);
MaterialsShadersCoreK22D3dTexDesc    *CRenderEngine_EnsureBmapD3DTextureAndAlpha(MaterialsShadersCoreK22D3dTexDesc *tex_desc, s32 alpha_mode);
void              CRenderEngine_Set2DVertexFVFAndResetBuffer(void);
void              CRenderEngine_Emit2DQuadVertex(f32 x_pos, f32 y_pos, f32 tex_u, f32 tex_v);
void              CRenderEngine_EmitDegenerateStripVertex(s32 back_count);
void              CRenderEngine_FlushPrimitiveBatchIfFull(void);
void              CRenderEngine_FlushDrawPrimitiveUP(void);
void K22_FASTCALL CRenderEngine_DrawDynamicTriangleStrip(s32 vertex_count, u32 vertex_stride);
f32 K22_FASTCALL  CRenderEngine_ScreenToWorldPoint(f32 *out_u, f32 *out_v, f32 screen_x, f32 screen_y);
void              CRenderEngine_SyncPortalViewPosition(void);
void              CRenderEngine_SetupDecalDepthBiasAndLighting(void);
void K22_COM_CALL CRenderEngine_ComputeDepthScaleCoefficients(f32 depth_arg);
void K22_FASTCALL CRenderEngine_AccumulateDynamicPointLightsAtPos(const f32 *pos_xyz, u32 light_mask);
void              CRenderEngine_CalculateVertexDiffuseAndSpecular(K22WgoProjectedVertex *out_vert, const K22Vec3f *normal);
void              CRenderEngine_RenderSoftwareLitModelMesh(s32 skip_detail_tex);
void              CRenderEngine_SetupAlphaBlendRenderState(void);
void K22_FASTCALL CRenderEngine_SetBlendAndDepthStates(u32 blend_mode, s32 depth_mode);
void              CRenderEngine_ComputeNormalizedTextureUVOffsets(void);
u32               CRenderEngine_UpdateViewFogState(void);
void K22_FASTCALL CRenderEngine_ApplySamplerFilterState(u32 filter_mode);
u32               CRenderEngine_SetupEntityBlendStatesAndAlpha(void);
u32 K22_FASTCALL  CRenderEngine_IsPolygonConvex2D(const void *verts, s32 stride, s32 vert_count);
void              CCollisionBsp_UpdateBspPickHit(const void *tri_xy_invw);
void              CCollisionBsp_TestPickRayIndexedMesh(void *d3dx_mesh);
void              CCollisionBsp_TestPickRayPolygonFan(const void *verts, u32 tri_count);
void K22_FASTCALL CRenderEngine_SetupHardwareMeshMaterialStates(void *skin_or_bmap, u32 render_flags);
s32               CRenderEngine_BindD3DXEffectSkinsAndConstants(void *tex_desc, s32 skin_slot);
void              CRenderEngine_SetupTransparentRenderState(void);
void              CRenderEngine_OrientClipAndRenderSpriteEntity(void);
u32 K22_COM_CALL  mw_proc_00483a1f(u32 fvf);

/* Module functions (9) */
void K22_THISCALL CRenderEngine_RenderParticleOrBeamQuad(AcknexTypesPARTICLE *particle);
f32               CRenderEngine_AppendScreenProjectedVertex(f32 screen_x, f32 screen_y, s32 max_alpha);
void              CRenderEngine_RenderWorldBspSurfaces(void);
void              CRenderEngine_TransformAndRenderTerrainOrMesh(void);
void              CRenderEngine_RenderProjectedMeshTriangles(void);
void              CRenderEngine_RenderHardwareIndexedModelMesh(void);
void              CRenderEngine_RenderHardwareSpriteQuad(void);
void              CRenderEngine_RenderModelMeshWithTransform(
                      s32 frame_idx,
                      f32 pan,
                      f32 tilt,
                      f32 roll,
                      f32 offset_x,
                      f32 offset_y,
                      f32 offset_z);
void K22_FASTCALL CRenderEngine_TraverseAndRenderBspTreeNodes(void *bsp_node, u32 frustum_mask);

#endif /* K22_RENDER_WORLD_GEOMETRY_OPS_H */

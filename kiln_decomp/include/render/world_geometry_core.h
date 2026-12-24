#ifndef K22_RENDER_WORLD_GEOMETRY_CORE_H
#define K22_RENDER_WORLD_GEOMETRY_CORE_H

/* =========================================================================
 * Render Engine Vertex Buffers, Tangent/Normal Calculation, 2D Poly & Models
 * ========================================================================= */

#include "engine_globals.h"
#include "entity/entity_state_ext.h"
#include "math/matrix_transform.h"
#include "render/materials_shaders_core.h"
#include "vfs/model_loader.h"

/* Direct3D 9 & FVF constants */
#define K22_WGC_FVF_2D_SCREEN_TEX2          0x02C4U
#define K22_WGC_D3DPT_TRIANGLELIST          4U
#define K22_WGC_VERTEX_STRIDE_BYTES         0x28U
#define K22_WGC_VERTEX_STRIDE_DWORDS        10U

#define K22_WGC_D3DRS_ALPHATESTENABLE       15U
#define K22_WGC_D3DRS_CULLMODE              22U
#define K22_WGC_D3DCULL_CW                  2U
#define K22_WGC_D3DCULL_CCW                 3U

#define K22_WGC_D3DTSS_COLOROP              1U
#define K22_WGC_D3DTSS_ALPHAOP              4U
#define K22_WGC_D3DTOP_DISABLE              1U
#define K22_WGC_D3DTOP_ADDSIGNED            8U

/* Flags, clip masks, alpha & fixed-point multipliers */
#define K22_WGC_TEX_FLAG_UPLOADED           0x10U
#define K22_WGC_CLIP_FRUSTUM_MASK           0x1FU
#define K22_WGC_CLIP_BACKFACE_BIT           0x20U
#define K22_WGC_CLIP_BEHIND_NEAR_BIT        0x10U
#define K22_WGC_OUTCODE_LEFT                0x01U
#define K22_WGC_OUTCODE_TOP                 0x02U
#define K22_WGC_OUTCODE_RIGHT               0x04U
#define K22_WGC_OUTCODE_BOTTOM              0x08U
#define K22_WGC_OUTCODE_ALL_GUARD           0x0FU

#define K22_WGC_ENT_FLAG_ALPHA_BIT          0x00000400U
#define K22_WGC_ENT_FLAG_OVERLAY_BIT        0x00001000U
#define K22_WGC_ENT_FLAG_HIGH_ALPHA_BIT     0x00008000U
#define K22_WGC_ENT_FLAG_NOFILTER_BIT       0x00010000U

#define K22_WGC_ALPHA_MODE_OVERLAY          1
#define K22_WGC_ALPHA_MODE_BLEND            16
#define K22_WGC_ALPHA_MODE_BRIGHT           (-10)

#define K22_WGC_BYTE_MAX                    0xFFU
#define K22_WGC_ALPHA_SHIFT                 24
#define K22_WGC_OPAQUE_BLACK_ARGB           0xFF000000U
#define K22_WGC_FIXED_UNIT                  1024.0f
#define K22_WGC_VIS_COUNTER_STEP            0x400
#define K22_WGC_VIS_COUNTER_DOUBLE_STEP     0x800
#define K22_WGC_CLIP_AREA_SCALE_F           (-2.0f)
#define K22_WGC_ALPHA_PERCENT_TO_BYTE_F     0.009999999776482582f
#define K22_WGC_TERRAIN_SPAN_EPSILON_D      0.01

#define K22_WGC_POLY_BOUNDS_OUTSIDE         0U
#define K22_WGC_POLY_BOUNDS_INSIDE          1U
#define K22_WGC_POLY_BOUNDS_DEGENERATE      2U

#define K22_WGC_BBOX_CORNER_COUNT           8
#define K22_WGC_BBOX_EDGE_COUNT             12
#define K22_WGC_BBOX_CLIPPED_CAP            20
#define K22_WGC_BBOX_INIT_MIN_Z             999999
#define K22_WGC_SCREEN_RECT_MIN_INIT        0x7FFFFFFF
#define K22_WGC_SCREEN_RECT_MAX_INIT        (-0x80000000)

#pragma pack(push, 4)

typedef struct K22GeomD3dDevice9 K22GeomD3dDevice9;

typedef struct K22GeomD3dDevice9Vtbl {
    void *reserved_00[57];
    s32 (K22_COM_CALL *SetRenderState)(
        K22GeomD3dDevice9 *self,
        u32 state,
        u32 value);
    void *reserved_e8[7];
    s32 (K22_COM_CALL *SetTexture)(
        K22GeomD3dDevice9 *self,
        u32 stage,
        K22IDirect3DTexture9 *texture);
    void *reserved_108;
    s32 (K22_COM_CALL *SetTextureStageState)(
        K22GeomD3dDevice9 *self,
        u32 stage,
        u32 type,
        u32 value);
    void *reserved_110[15];
    s32 (K22_COM_CALL *DrawPrimitiveUP)(
        K22GeomD3dDevice9 *self,
        u32 prim_type,
        u32 prim_count,
        const void *vertex_stream_zero_data,
        u32 vertex_stream_zero_stride);
    void *reserved_150[5];
    s32 (K22_COM_CALL *SetFVF)(
        K22GeomD3dDevice9 *self,
        u32 fvf);
} K22GeomD3dDevice9Vtbl;

struct K22GeomD3dDevice9 {
    const K22GeomD3dDevice9Vtbl *lpVtbl;
};

typedef struct K22GeomHwVertex {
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
} K22GeomHwVertex;

typedef struct K22GeomProjectedVertex {
    f32 x;
    f32 y;
    f32 inv_w;
    f32 pad_0x0C;
    u32 color;
    f32 z;
    u32 clip_flags;
    u32 pad_0x1C;
} K22GeomProjectedVertex;

typedef struct K22GeomModelTriPair {
    u16 tri0_idx[3];
    u16 tri0_pad;
    f32 tri0_u[3];
    f32 tri0_v[3];
    u16 tri1_idx0;
    u16 tri1_idx3;
    u16 tri1_idx2;
    u16 tri1_pad;
    f32 tri1_u0;
    f32 tri1_u3;
    f32 tri1_u2;
    f32 tri1_v0;
    f32 tri1_v3;
    f32 tri1_v2;
} K22GeomModelTriPair;

typedef struct K22GeomBspPlane {
    K22Vec3f normal;
    f32      dist;
    s8       type;
    u8       signbits;
    u8       pad_0x12[2];
} K22GeomBspPlane;

typedef struct K22GeomCoreState38 {
    u8  pad_0x00[0x48];
    s32 alpha;
} K22GeomCoreState38;

typedef struct K22GeomDetailTexDesc {
    void *d3d_tex;
    s32   width;
    s32   height;
    s32   detail_scale_div;
} K22GeomDetailTexDesc;

typedef struct K22GeomEntity {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x230];
    void  *asset;
    u8     pad_0x48C[0x08];
    K22Vec3f light_pos;
    u8       pad_0x4A0[0x08];
    f32    terrain_scale;
    u8     pad_0x4AC[0xA4];
    s16    frame;
    s16    next_frame;
    u8     pad_0x554[0x18];
    f32    min_x;
    u8     pad_0x570[0x08];
    f32    max_x;
    u8     pad_0x57C[0x08];
    u32    render_flags;
} K22GeomEntity;

typedef struct K22GeomAssetDesc {
    u8            pad_0x00[0x30];
    ModelLoaderK22ModelData *model_data;
    s32           frame_count;
} K22GeomAssetDesc;

typedef struct K22GeomFrameExtra {
    u8  pad_0x00[0x40];
    void *shadow_tris;
} K22GeomFrameExtra;

typedef struct K22GeomBboxClippedVert {
    K22Vec3f pos;
    f32      pad_0x0C[4];
} K22GeomBboxClippedVert;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22GeomD3dDevice9Vtbl, SetRenderState) == 0xE4, "SetRenderState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomD3dDevice9Vtbl, SetTexture) == 0x104, "SetTexture vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomD3dDevice9Vtbl, SetTextureStageState) == 0x10C, "SetTextureStageState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomD3dDevice9Vtbl, DrawPrimitiveUP) == 0x14C, "DrawPrimitiveUP vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomD3dDevice9Vtbl, SetFVF) == 0x164, "SetFVF vtbl mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22GeomHwVertex) == 0x28, "K22GeomHwVertex must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22GeomProjectedVertex) == 0x20, "K22GeomProjectedVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22GeomModelTriPair) == 0x40, "K22GeomModelTriPair must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22GeomBspPlane) == 0x14, "K22GeomBspPlane must be 0x14 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomEntity, terrain_scale) == 0x4A8, "K22GeomEntity.terrain_scale mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomEntity, frame) == 0x550, "K22GeomEntity.frame mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomEntity, min_x) == 0x56C, "K22GeomEntity.min_x mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomEntity, max_x) == 0x578, "K22GeomEntity.max_x mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22GeomEntity, render_flags) == 0x584, "K22GeomEntity.render_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22GeomBboxClippedVert) == 0x1C, "K22GeomBboxClippedVert must be 0x1C bytes");

/* Cross-module prototypes (all verified in symbol_addrs.txt / sibling headers) */
void               K22_FASTCALL CRenderEngine_ProjectPoint2DToScreen(f32 *out_x, f32 *out_y, f32 pos_x, f32 pos_y);
s32                K22_FASTCALL CRenderEngine_ClassifyPointToLine2D(const K22Vec2f *origin, const K22Vec2f *pt_a, const K22Vec2f *pt_b);
void               CRenderEngine_SetWireframeRenderState(void);
u32                CRenderEngine_UpdateViewFogState(void);
void               CRenderEngine_SetupAlphaBlendRenderState(void);
u32                CRenderEngine_SetupEntityBlendStatesAndAlpha(void);
void               CRenderEngine_ComputeNormalizedTextureUVOffsets(void);
void               CRenderEngine_FlushPrimitiveBatchIfFull(void);
void K22_FASTCALL  CRenderEngine_ApplySamplerFilterState(u32 enable);
void               CRenderEngine_AppendLightmappedVertex(
                       f32 x_pos,
                       f32 y_pos,
                       f32 inv_w,
                       f32 z_pos,
                       f32 u_coord,
                       f32 v_coord,
                       u32 diffuse_rgb,
                       u32 specular);
void *K22_FASTCALL  Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags);
MaterialsShadersCoreK22D3dTexDesc     *CRenderEngine_EnsureBmapD3DTextureAndAlpha(MaterialsShadersCoreK22D3dTexDesc *tex_desc, s32 alpha_mode);
void              *Acknex_ResolveActiveEntityLODMesh(void);
void               CRenderEngine_SetupEntityWorldTransformMatrix(s32 mode);
void               CRenderEngine_TransformPointByMatrix(const K22Vec3f *src_vec, K22Vec3f *dst_vec);
const K22Vec3f    *K22_THISCALL CRenderEngine_FindNearestDynamicLightVector(const K22Vec3f *pos);
void               CRenderEngine_RenderModelStencilShadowVolume(
                       void *device,
                       u32 flags,
                       void *shadow_tris,
                       const K22Vec3f *light_dir);

/* Module functions (17) */
void              CRenderEngine_ResetRenderTargetSurface(MaterialsShadersCoreK22D3dTexDesc *tex_desc);
void              CRenderEngine_Set2DVertexFVFAndResetBuffer(void);
void              CRenderEngine_EmitDegenerateStripVertex(s32 back_count);
void              CRenderEngine_AppendTransformedVertex2D(s32 x_px, s32 y_px, f32 tex_u, f32 tex_v);
void              CRenderEngine_AppendColoredVertex(f32 x_pos, f32 y_pos, f32 inv_w, f32 z_pos);
void              CRenderEngine_AccumulateVertexTangentFromTriangleUV(
                      K22MeshVertex52 *vert_a,
                      const K22MeshVertex52 *vert_b,
                      const K22MeshVertex52 *vert_c);
u32 K22_FASTCALL  CRenderEngine_TestPointIn2DPolygonBounds(
                      const K22Vec2f *test_pt,
                      const void *verts,
                      s32 stride,
                      s32 vert_count);
void              CRenderEngine_Emit2DQuadVertex(f32 x_pos, f32 y_pos, f32 tex_u, f32 tex_v);
void              CRenderEngine_DrawModelMesh(void);
void              CRenderEngine_AppendTransformedSpriteVertex(
                      f32 pos_x,
                      f32 pos_y_unused,
                      f32 world_x,
                      f32 world_y);
void              CRenderEngine_ComputePolygonVertexNormals(K22MeshVertex52 *verts, u32 vert_count);
void K22_THISCALL CRenderEngine_CalculateBspPlaneProjectionGradients(const K22GeomBspPlane *plane);
u32 K22_FASTCALL  CRenderEngine_IsPolygonConvex2D(const void *verts, s32 stride, s32 vert_count);
void              CRenderEngine_ComputeModelFrameVertexNormals(K22AssetDesc *asset, s32 frame_index);
void              CRenderEngine_RenderModelTrianglesImmediate(void);
void              CRenderEngine_RenderSoftwareLitModelMesh(s32 skip_detail_tex);
u8                CRenderEngine_PrepareModelFrameBoundsAndLOD(void);

#endif /* K22_RENDER_WORLD_GEOMETRY_CORE_H */

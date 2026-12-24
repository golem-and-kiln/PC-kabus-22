#ifndef K22_ENTITY_ENTITY_ANIMATION_CORE_H
#define K22_ENTITY_ENTITY_ANIMATION_CORE_H

/* =========================================================================
 * Entity Skeletal Bone Animation, Model LODs, Stencil Shadows & Scene Pass
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#define K22_THISCALL __thiscall
#define K22_FASTCALL __fastcall
#else
#define K22_COM_CALL
#define K22_THISCALL
#define K22_FASTCALL
#endif

/* Direct3D 9 render state & primitive constants */
#define K22_D3D_OK                         ((s32)0x00000000)
#define K22_E_FAIL                         ((s32)0x80004005)
#define K22_D3DRS_SHADEMODE                9U
#define K22_D3DRS_CULLMODE                 22U
#define K22_D3DRS_STENCILENABLE            52U
#define K22_D3DRS_STENCILFAIL              53U
#define K22_D3DRS_STENCILZFAIL             54U
#define K22_D3DRS_STENCILPASS              55U
#define K22_D3DRS_STENCILFUNC              56U
#define K22_D3DRS_STENCILREF               57U
#define K22_D3DRS_STENCILMASK              58U
#define K22_D3DRS_STENCILWRITEMASK         59U
#define K22_D3DSHADE_FLAT                  1U
#define K22_D3DSHADE_GOURAUD               2U
#define K22_D3DCULL_NONE                   1U
#define K22_D3DCULL_CW                     2U
#define K22_D3DCULL_CCW                    3U
#define K22_D3DSTENCILOP_KEEP              1U
#define K22_D3DSTENCILOP_INCR              7U
#define K22_D3DSTENCILOP_DECR              8U
#define K22_D3DCMP_LESSEQUAL               4U
#define K22_D3DCMP_ALWAYS                  8U
#define K22_D3DPT_TRIANGLELIST             4U
#define K22_D3DPT_TRIANGLESTRIP            5U
#define K22_D3DFVF_XYZ                     0x00000002U
#define K22_D3DFVF_SHADOW_QUAD             0x00000044U
#define K22_SHADOW_MASK_ALL                0xFFFFFFFFU
#define K22_SHADOW_EXTRUDE_SCALE           10.0f
#define K22_SHADOW_ALPHA_SCALE             0.01f
#define K22_SHADOW_ALPHA_SHIFT             24U

/* Bone matrix state machine values */
#define K22_BONE_STATE_IDLE                0
#define K22_BONE_STATE_LOCAL_READY         1
#define K22_BONE_STATE_WORLD_READY         2
#define K22_BONE_STATE_FINALIZED           3
#define K22_BONE_BUFFER_SLOTS              4
#define K22_BONE_MATRIX_FLOATS             16

/* Entity & asset flags */
#define K22_ASSET_FLAG_ALPHA_CHANNEL       0x00000004U
#define K22_ASSET_FLAG_SUBMODEL            0x00000010U
#define K22_ASSET_FLAG_MODEL               0x00000020U
#define K22_ASSET_FLAG_SPRITE              0x00000040U
#define K22_ASSET_FLAG_TERRAIN             0x00000080U
#define K22_ASSET_FLAG_MODEL_OR_TERRAIN    0x000000A0U
#define K22_ASSET_FLAG_DYNAMIC_DIRTY       0x00000400U
#define K22_ASSET_FLAG_TANGENTS_READY      0x00000800U

#define K22_ENTITY_FLAG_ALPHA_SKIN         0x00008000
#define K22_ENTITY_TEMP_HANDLE_TAG         0x14000000
#define K22_ENTITY_LOCAL_HANDLE_TAG        0x05000000U
#define K22_ENTITY_LOAD_MODE_SHIFT         2U
#define K22_ENTITY_LOAD_DEFAULT_BIT        0x00000001U
#define K22_ENTITY_LOD_COUNT               3
#define K22_ASSET_NAME_MAX                 32

#define K22_IFLAG_SKIP_PASS_MASK           0x00000180U
#define K22_IFLAG_UV_PIXEL_SPEED           0x00000800U
#define K22_IFLAG_DEPTH_RANGE_OVERRIDE     0x00004000U
#define K22_IFLAG_ALPHA_OR_PASS_MASK       0x00008400U
#define K22_IFLAG_SHADOW_CAST              0x00040000U
#define K22_IFLAG_OVERLAY_PASS             0x00800000U
#define K22_IFLAG_BONE_DIRTY               0x04000000U

#define K22_VIEW_FLAG_NO_ENTITIES          0x00080000U
#define K22_VIEW_FLAG_NO_LIGHTS            0x00880000U
#define K22_MATERIAL_FLAG_TANGENT          0x00010000U
#define K22_FRUSTUM_CULLED_OUT             0x00000010U
#define K22_BSP_SUBMODEL_TYPE              0x00000010
#define K22_BSP_SOLID_LEAF                 (-0x80)
#define K22_LOD_VIS_DISABLED               ((s8)-1)
#define K22_RENDER_MODE_SHADOW_PASS        1U
#define K22_RENDER_MODE_STENCIL_PASS       2U
#define K22_VIEWPORT_MODE_PRIMARY          0
#define K22_VIEWPORT_MODE_PORTAL           1
#define K22_ENTITY_TRANSFORM_SW            1
#define K22_ENTITY_TRANSFORM_HW            4

/* Projected vertex clip flags & depth limits */
#define K22_PROJ_CLIP_LEFT                 0x00000001U
#define K22_PROJ_CLIP_TOP                  0x00000002U
#define K22_PROJ_CLIP_RIGHT                0x00000004U
#define K22_PROJ_CLIP_BOTTOM               0x00000008U
#define K22_PROJ_CLIP_NEAR                 0x00000010U
#define K22_PROJ_INV_W_CLAMP               10.0f
#define K22_PROJ_MIN_ABS_W                 0.1
#define K22_PROJ_NEAR_W                    1.0

#define K22_STENCIL_SHADOW_MAX_VERTS       0x00008000U
#define K22_STENCIL_SHADOW_MAX_EDGES       0x00008000U
#define K22_ALLOC_SCRATCH_VERTEX_BYTES     0x3CU
#define K22_ALLOC_PROJ_VERTEX_BYTES        0x20U

#pragma pack(push, 4)

typedef struct K22AnimSkeletonBone {
    f32  x;
    f32  y;
    f32  z;
    s32  parent_index;
    char name[20];
} K22AnimSkeletonBone;

typedef struct K22BoneMatrixState {
    struct K22BoneMatrixState *parent;
    s32                        state;
    K22Vec3f                   pivot_offset;
    K22Mat4x4                  world_mat;
    K22Mat4x4                  local_mat;
} K22BoneMatrixState;

typedef struct K22AnimModelVertex {
    f32 x;
    f32 y;
    f32 z;
    u16 normal_idx;
    s16 bone_idx;
    f32 nx;
    f32 ny;
    f32 nz;
    u32 pad_0x001C;
} K22AnimModelVertex;

typedef struct K22AnimUvEntry {
    f32 u;
    f32 v;
    u32 next_dup_idx;
    u32 tri_corner_tag;
} K22AnimUvEntry;

typedef struct K22AnimModelMetrics {
    s32 pad_0x0000[12];
    s32 num_skins;
    s32 primary_skin_width;
    s32 primary_skin_height;
    s32 num_verts;
    s32 num_tris;
    s32 num_frames;
} K22AnimModelMetrics;

typedef struct K22AnimMeshSlot {
    u32           pad_0x0000[3];
    K22ID3DXMesh *d3dx_mesh;
} K22AnimMeshSlot;

typedef struct K22AnimModelData {
    s32              metrics_offset;
    s32              first_frame_offset;
    s32              num_frames;
    s32              frame_stride;
    s32              first_bone_frame_offset;
    s32              num_bone_frames;
    s32              bones_offset;
    s32              num_bones;
    s32              skins_offset;
    s32              num_skins;
    s32              terrain_verts_x;
    s32              terrain_verts_y;
    s32              num_uv_verts;
    s32              tris_offset;
    K22AnimMeshSlot *cached_mesh_slot;
    u16             *uv_remap_indices;
    u16             *orig_indices;
    K22AnimUvEntry  *uv_entries;
    var              cached_frame;
    var              cached_nextframe;
} K22AnimModelData;

typedef struct K22AnimBmap {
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
} K22AnimBmap;

typedef struct K22AnimD3dTexSlot {
    u32 pad_0x0000;
    s32 width;
    s32 height;
    s32 pitch_or_scaled_w;
} K22AnimD3dTexSlot;

typedef struct K22EntityAssetDesc {
    char                      name[K22_ASSET_NAME_MAX];
    u32                       flags;
    struct K22EntityAssetDesc *lod_assets[K22_ENTITY_LOD_COUNT];
    K22AnimModelData         *model_data;
    s32                       num_frames;
    u8                        pad_0x0038[0x18];
    AcknexTypesMATERIAL                 *default_material;
} K22EntityAssetDesc;

typedef struct K22MaterialExt {
    AcknexTypesMATERIAL base;
    u8       pad_0x0110[0x44];
    f32      scale1_f;
    f32      scale2_f;
} K22MaterialExt;

typedef struct K22BspVisNode {
    u8 pad_0x0000[0xBB];
    s8 touched_leaf_count;
} K22BspVisNode;

typedef struct K22EntityAnimState {
    AcknexTypesENTITY              base;
    u8                  pad_0x0258[0x230];
    K22EntityAssetDesc *asset;
    K22EntityAssetDesc *render_asset;
    K22EntityAssetDesc *skin_override;
    u8                  pad_0x0494[0xBC];
    s16                 frame_curr;
    s16                 frame_next;
    u32                 pad_0x0554;
    f32                 frame_frac;
    u8                  pad_0x055C[0x28];
    u32                 internal_flags;
    u32                 pad_0x0588[2];
    K22BoneMatrixState *bone_buffers[K22_BONE_BUFFER_SLOTS];
} K22EntityAnimState;

typedef struct K22SkinnedVertex {
    K22Vec3f pos;
    K22Vec3f normal;
    s32      bone_index;
} K22SkinnedVertex;

typedef struct K22ProjectedVertex {
    f32 sx;
    f32 sy;
    f32 rhw;
    u32 diffuse;
    u32 specular;
    f32 fog;
    u32 clip_flags;
    u32 pad_0x001C;
} K22ProjectedVertex;

typedef struct K22MeshHwVertex {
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
    f32 extra[3];
} K22MeshHwVertex;

typedef struct K22ShadowQuadVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 rhw;
    u32 color;
} K22ShadowQuadVertex;

typedef struct K22SilhouetteEdge {
    u16 v0;
    u16 v1;
} K22SilhouetteEdge;

typedef struct K22StencilShadowBuffer {
    K22Vec3f          vertices[K22_STENCIL_SHADOW_MAX_VERTS];
    K22SilhouetteEdge edges[K22_STENCIL_SHADOW_MAX_EDGES];
    u32               vertex_count;
} K22StencilShadowBuffer;

typedef struct K22ShadowAlphaState {
    u8  pad_0x0000[0x48];
    var shadow_alpha;
} K22ShadowAlphaState;

typedef struct K22BspModelTree K22BspModelTree;
typedef struct K22BspModelTreeVtbl {
    void *pad_0x0000[9];
    void (K22_THISCALL *world_to_local)(K22BspModelTree *self, K22Vec3f *out_local, const K22Vec3f *world_vec);
    void *pad_0x0028[3];
    s32  (K22_THISCALL *get_type)(K22BspModelTree *self);
} K22BspModelTreeVtbl;
struct K22BspModelTree {
    const K22BspModelTreeVtbl *lpVtbl;
};

typedef struct EntityAnimationCoreK22TraceTargetNode {
    u32              pad_0x0000;
    K22BspModelTree *bsp_tree;
} EntityAnimationCoreK22TraceTargetNode;

typedef struct K22RayTraceContext {
    K22EntityAnimState *hit_entity;
    EntityAnimationCoreK22TraceTargetNode *target_node;
    s32                *bsp_leaf;
    u8                  pad_0x000C[0x14];
    K22Vec3f            ray_end;
    u8                  pad_0x002C[0x30];
    K22EntityAssetDesc *hit_asset;
    u8                  pad_0x0060[0x0C];
    K22Vec3f            ray_start;
    K22Vec3f            ray_bounds_ref;
    u8                  pad_0x0084[0x23];
    u8                  trace_active;
    u8                  pad_0x00A8;
    u8                  use_swept_collider;
    u8                  pad_0x00AA[0x16];
    K22Vec3f            ray_origin_offset;
} K22RayTraceContext;

typedef struct EntityAnimationCoreK22SweptTraceWork {
    K22EntityAnimState *hit_entity;
    EntityAnimationCoreK22TraceTargetNode *target_node;
    s32                *bsp_leaf;
    u8                  pad_0x000C[0x14];
    K22Vec3f            ray_end;
    u8                  pad_0x002C[0x14];
    u8                  hit_found;
    u8                  pad_0x0041[0x2B];
    K22Vec3f            ray_start;
    K22Vec3f            ray_bounds_ref;
    u8                  pad_0x0084[0x25];
    u8                  use_entity_hull;
    u8                  pad_0x00AA[0x16];
    K22Vec3f            ray_dir;
    u8                  pad_0x00CC[0x70];
} EntityAnimationCoreK22SweptTraceWork;

/* Direct3D 9 & D3DX9 COM vtable layouts */
typedef struct K22AnimD3dDevice9 K22AnimD3dDevice9;
typedef struct K22AnimD3dDevice9Vtbl {
    void *pad_0x0000[57];
    s32  (K22_COM_CALL *SetRenderState)(K22AnimD3dDevice9 *self, u32 state, u32 value);
    void *pad_0x00E8[23];
    s32  (K22_COM_CALL *DrawPrimitive)(K22AnimD3dDevice9 *self, u32 prim_type, u32 start_vert, u32 prim_count);
    void *pad_0x0148;
    s32  (K22_COM_CALL *DrawPrimitiveUP)(K22AnimD3dDevice9 *self, u32 prim_type, u32 prim_count, const void *verts, u32 stride);
    void *pad_0x0150[5];
    s32  (K22_COM_CALL *SetFVF)(K22AnimD3dDevice9 *self, u32 fvf);
    void *pad_0x0168[10];
    s32  (K22_COM_CALL *SetStreamSource)(K22AnimD3dDevice9 *self, u32 stream, K22IDirect3DVertexBuffer9 *vb, u32 offset_bytes, u32 stride);
} K22AnimD3dDevice9Vtbl;
struct K22AnimD3dDevice9 {
    const K22AnimD3dDevice9Vtbl *lpVtbl;
};

typedef struct K22AnimVertexBuffer9Vtbl {
    void *pad_0x0000[11];
    s32  (K22_COM_CALL *Lock)(K22IDirect3DVertexBuffer9 *self, u32 offset_to_lock, u32 size_to_lock, void **ppb_data, u32 flags);
    s32  (K22_COM_CALL *Unlock)(K22IDirect3DVertexBuffer9 *self);
} K22AnimVertexBuffer9Vtbl;
struct K22IDirect3DVertexBuffer9 {
    const K22AnimVertexBuffer9Vtbl *lpVtbl;
};

typedef struct K22AnimD3dxMeshVtbl {
    void *pad_0x0000[4];
    u32  (K22_COM_CALL *GetNumFaces)(K22ID3DXMesh *self);
    void *pad_0x0014[10];
    s32  (K22_COM_CALL *LockVertexBuffer)(K22ID3DXMesh *self, u32 flags, void **pp_data);
    s32  (K22_COM_CALL *UnlockVertexBuffer)(K22ID3DXMesh *self);
} K22AnimD3dxMeshVtbl;
struct K22ID3DXMesh {
    const K22AnimD3dxMeshVtbl *lpVtbl;
};

#pragma pack(pop)

/* Layout assertions for x86-32 binary parity */
K22_ASSERT_X86_LAYOUT(sizeof(K22AnimSkeletonBone) == 0x24, "K22AnimSkeletonBone must be 0x24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BoneMatrixState) == 0x94, "K22BoneMatrixState must be 0x94 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BoneMatrixState, world_mat) == 0x14, "K22BoneMatrixState.world_mat mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BoneMatrixState, local_mat) == 0x54, "K22BoneMatrixState.local_mat mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22AnimModelVertex) == 0x20, "K22AnimModelVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22AnimUvEntry) == 0x10, "K22AnimUvEntry must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimModelMetrics, num_verts) == 0x3C, "K22AnimModelMetrics.num_verts mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimModelMetrics, num_tris) == 0x40, "K22AnimModelMetrics.num_tris mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimModelData, cached_mesh_slot) == 0x38, "K22AnimModelData.cached_mesh_slot mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimModelData, uv_entries) == 0x44, "K22AnimModelData.uv_entries mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimModelData, cached_frame) == 0x48, "K22AnimModelData.cached_frame mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimModelData, cached_nextframe) == 0x4C, "K22AnimModelData.cached_nextframe mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22AnimBmap) == 0x60, "K22AnimBmap must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAssetDesc, flags) == 0x20, "K22EntityAssetDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAssetDesc, lod_assets) == 0x24, "K22EntityAssetDesc.lod_assets mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAssetDesc, model_data) == 0x30, "K22EntityAssetDesc.model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAssetDesc, default_material) == 0x50, "K22EntityAssetDesc.default_material mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialExt, scale1_f) == 0x154, "K22MaterialExt.scale1_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialExt, scale2_f) == 0x158, "K22MaterialExt.scale2_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspVisNode, touched_leaf_count) == 0xBB, "K22BspVisNode.touched_leaf_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAnimState, asset) == 0x488, "K22EntityAnimState.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAnimState, render_asset) == 0x48C, "K22EntityAnimState.render_asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAnimState, frame_curr) == 0x550, "K22EntityAnimState.frame_curr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAnimState, frame_frac) == 0x558, "K22EntityAnimState.frame_frac mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAnimState, internal_flags) == 0x584, "K22EntityAnimState.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityAnimState, bone_buffers) == 0x590, "K22EntityAnimState.bone_buffers mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkinnedVertex) == 0x1C, "K22SkinnedVertex must be 0x1C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ProjectedVertex) == 0x20, "K22ProjectedVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22MeshHwVertex) == 0x34, "K22MeshHwVertex must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ShadowQuadVertex) == 0x14, "K22ShadowQuadVertex must be 0x14 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22StencilShadowBuffer, edges) == 0x60000, "K22StencilShadowBuffer.edges mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22StencilShadowBuffer, vertex_count) == 0x80000, "K22StencilShadowBuffer.vertex_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RayTraceContext, hit_asset) == 0x5C, "K22RayTraceContext.hit_asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RayTraceContext, trace_active) == 0xA7, "K22RayTraceContext.trace_active mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RayTraceContext, use_swept_collider) == 0xA9, "K22RayTraceContext.use_swept_collider mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RayTraceContext, ray_origin_offset) == 0xC0, "K22RayTraceContext.ray_origin_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(EntityAnimationCoreK22SweptTraceWork, hit_found) == 0x40, "K22SweptTraceWork.hit_found mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(EntityAnimationCoreK22SweptTraceWork, use_entity_hull) == 0xA9, "K22SweptTraceWork.use_entity_hull mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(EntityAnimationCoreK22SweptTraceWork, ray_dir) == 0xC0, "K22SweptTraceWork.ray_dir mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(EntityAnimationCoreK22SweptTraceWork) == 0x13C, "K22SweptTraceWork must be 0x13C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimD3dDevice9Vtbl, SetRenderState) == 0xE4, "SetRenderState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimD3dDevice9Vtbl, DrawPrimitive) == 0x144, "DrawPrimitive vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimD3dDevice9Vtbl, DrawPrimitiveUP) == 0x14C, "DrawPrimitiveUP vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimD3dDevice9Vtbl, SetFVF) == 0x164, "SetFVF vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimD3dDevice9Vtbl, SetStreamSource) == 0x190, "SetStreamSource vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimVertexBuffer9Vtbl, Lock) == 0x2C, "VB.Lock vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimVertexBuffer9Vtbl, Unlock) == 0x30, "VB.Unlock vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimD3dxMeshVtbl, GetNumFaces) == 0x10, "Mesh.GetNumFaces vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimD3dxMeshVtbl, LockVertexBuffer) == 0x3C, "Mesh.LockVertexBuffer vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimD3dxMeshVtbl, UnlockVertexBuffer) == 0x40, "Mesh.UnlockVertexBuffer vtbl mismatch");

/* Shared globals declared in render/view_render.h (missing from engine_globals.h) */
extern K22View *g_active_view;
extern s32      g_level_render_ready;
extern s32      g_portal_pass_active;
extern s32      g_screen_width_px;
extern s32      g_screen_height_px;
extern s32      g_tex_filter_flags;
extern s32      g_view_cursor_hover_active;

/* Cross-module engine prototypes (all verified in config/symbol_addrs.txt) */
AcknexTypesMATERIAL           *Acknex_FindMaterialByName(const char *name);
void                Acknex_Thunk_StrForNumImpl(AcknexTypesENTITY *entity);
s32  K22_FASTCALL   Acknex_EntDispatch_EntAnimate(K22EntityAnimState *entity, s32 slot_mode);
void *K22_FASTCALL  Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags);
void               *Acknex_ResolveActiveEntityLODMesh(void);
f32                 AcknexApi_Vector3Length(const K22Vec3f *vec);

AcknexTypesENTITY             *CCScriptVM_AllocateEntity(s32 entity_id);
u32                 CCScriptVM_ExecuteFunction(u32 func_ptr);

f32                 CMath_NormalizeVector3(K22Vec3f *vec);

void                CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_len);
K22EntityAssetDesc *CAssetLoader_LoadEntityAssetByExtension(K22EntityAssetDesc *asset, const char *filename, u32 load_flags);

void               *CRenderEngine_AllocRenderScratchBuffer(u32 size_bytes);
void K22_COM_CALL   CRenderEngine_ComputeDepthScaleCoefficients(f32 depth_arg);
void                CRenderEngine_ApplyViewportMode(s32 mode);
void                CRenderEngine_CalculateVertexDiffuseAndSpecular(K22ProjectedVertex *out_vert, const K22Vec3f *normal);
void                CRenderEngine_ComputeEntityShadingAndLightVectors(void);
void                CRenderEngine_DrawModelMesh(void);
void                CRenderEngine_InitDefaultD3DRenderStates(void);
void                CRenderEngine_OrientClipAndRenderSpriteEntity(void);
u8                  CRenderEngine_PrepareModelFrameBoundsAndLOD(void);
void                CRenderEngine_RenderDynamicSceneLights(void);
void                CRenderEngine_RenderHardwareIndexedModelMesh(void);
void                CRenderEngine_RenderModelTrianglesImmediate(void);
void                CRenderEngine_RenderProjectedMeshTriangles(void);
void                CRenderEngine_RenderSkyEntityLayers(AcknexTypesENTITY *sky_entity, var layer);
void                CRenderEngine_RenderWorldBspSurfaces(void);
void                CRenderEngine_Set2DOverlayRenderState(void);
void                CRenderEngine_SetupCameraViewAndProjection(void);
void                CRenderEngine_SetupEntityWorldTransformMatrix(s32 mode);
void                CRenderEngine_SetupSceneViewFrustumContext(void);
void                CRenderEngine_TraceEntityFloorHeightAndLight(void);
void                CRenderEngine_TransformAndRenderTerrainOrMesh(void);

void                CWorldEntityMgr_AddOrRemoveSilhouetteEdge(K22SilhouetteEdge *edges, u32 *edge_count, u16 vert_a, u16 vert_b);
K22ID3DXMesh       *CWorldEntityMgr_BuildMeshVertexBuffer(void);
void                CWorldEntityMgr_CalcEntityCameraVector(void);
void                CWorldEntityMgr_ComputeMeshKeyframes(void);
void                CWorldEntityMgr_ComputeMeshVertexNormals(K22ID3DXMesh *mesh, void *verts);
u32                 CWorldEntityMgr_CullEntityFrustum(void);
void                CWorldEntityMgr_ExecuteEntityRenderEvents(void);
K22EntityAssetDesc *CWorldEntityMgr_FindOrRegisterTexture(const char *filename);
void                CWorldEntityMgr_FindTouchedBspLeaves(K22BspVisNode *vis_node, const s32 *bsp_root, const f32 *bounds_min, const f32 *bounds_max);
void               *CWorldEntityMgr_InitFields(EntityAnimationCoreK22SweptTraceWork *dst_work, const K22RayTraceContext *src_trace);
void                CWorldEntityMgr_MarkPvsVisibleEntities(void);
void                CWorldEntityMgr_RegisterObjectHandle(void *handle_table, void *object, u32 handle_id);
void                CWorldEntityMgr_RenderPortalOrMirrorSubView(void);
void                CWorldEntityMgr_RenderPortalViews(void);
void                CWorldEntityMgr_RenderVisibleEntitiesByPass(s32 pass_mode);
u32                 CWorldEntityMgr_TestRayAgainstBspLeafPolygons(K22BspModelTree *bsp_tree, const K22Vec3f *local_point, K22RayTraceContext *trace);
void                CWorldEntityMgr_UpdateEntityAmbientJitter(void);
K22Vec3f           *CWorldEntityMgr_Vec3Subtract(K22Vec3f *out_vec, const K22Vec3f *vec_a, const K22Vec3f *vec_b);

void                CCollisionBsp_CollideSweptTraceAgainstBspPvs(EntityAnimationCoreK22SweptTraceWork *work);
s32                *CCollisionBsp_FindBspLeafForPoint(K22BspModelTree *bsp_tree, const K22Vec3f *local_point, K22RayTraceContext *trace);
s32                *CCollisionBsp_FindBspLeafForPointInModel(const void *point, s32 level_asset);
void                CCollisionBsp_InitMousePickRay(void);
void                CCollisionBsp_SampleBspFaceTextureAtHitPoint(K22RayTraceContext *trace);
void                CCollisionBsp_TestSweptColliderAgainstEntity(EntityAnimationCoreK22SweptTraceWork *work, f32 ray_length, EntityAnimationCoreK22TraceTargetNode *target_node);

void                CPhysicsOde_ResetGlobalTraceHitState(void);
void                CPhysicsOde_ResolveClosestTraceHit(EntityAnimationCoreK22SweptTraceWork *work);

K22Vec3f *K22_COM_CALL mw_proc_0047ca34(K22Vec3f *out_vec, const K22Vec3f *in_vec, const K22Mat4x4 *mat);
K22Vec3f *K22_COM_CALL mw_proc_0047cb47(K22Vec3f *out_vec, const K22Vec3f *in_vec, const K22Mat4x4 *mat);
f32      *K22_COM_CALL mw_proc_0047d309(f32 *out_mat, const f32 *mat_a, const f32 *mat_b);
void                   mw_proc_00585030(void *ode_geom);
void                   mw_proc_0058c4a0(void *ode_ray, f32 px, f32 py, f32 pz, f32 dx, f32 dy, f32 dz);
void                  *mw_proc_0058e300(void *ode_space, f32 length);

/* Module functions (entity/entity_animation_core) */
void                CWorldEntityMgr_ComputeBoneWorldMatrix(K22BoneMatrixState *bone);
u32                 CWorldEntityMgr_RenderStencilShadowVolume(K22StencilShadowBuffer *shadow_buf, K22AnimD3dDevice9 *d3d_dev);
s32                 CWorldEntityMgr_RenderStencilShadowQuad(K22AnimD3dDevice9 *d3d_dev, u32 shadow_color);
void                CWorldEntityMgr_UpdateSkeletonBoneMatrices(void);
u32                 CWorldEntityMgr_BuildMeshSilhouetteShadowEdges(K22StencilShadowBuffer *shadow_buf, K22ID3DXMesh *mesh, const u16 *indices, K22Vec3f light_dir);
void                CWorldEntityMgr_SetEntityLODState(K22BspVisNode *vis_node, const s32 *bsp_root, const f32 *bounds_min, const f32 *bounds_max);
void                CWorldEntityMgr_SetEntityModelAsset(K22EntityAnimState *entity, K22EntityAssetDesc *asset);
void                CWorldEntityMgr_SkinVerticesByBones(K22SkinnedVertex *verts);
void                CWorldEntityMgr_RenderModelEntity(void);
K22EntityAssetDesc *CWorldEntityMgr_LoadModelAssetWithLODs(const char *filename, u32 load_flags);
AcknexTypesENTITY             *CWorldEntityMgr_CreateEntityFromModel(void *asset_desc, s32 is_local);
void                CWorldEntityMgr_RenderShadowAndAlphaEntities(void);
void                CWorldEntityMgr_ProjectAndFogSpriteOrModelVertices(void);
void                CWorldEntityMgr_BuildAndDrawAnimatedModelFrame(void);
void                CWorldEntityMgr_RenderAllViewsAndSceneFrame(void);
void                CWorldEntityMgr_UpdateEntityDynamicShadowAndDecal(K22RayTraceContext *trace, f32 ray_length);
K22BoneMatrixState *CWorldEntityMgr_GetOrBuildEntityBoneBuffer(K22EntityAnimState *entity);
K22BoneMatrixState *CWorldEntityMgr_ComputeBoneHierarchicalOffsets(const K22AnimModelData *model_data);

#endif /* K22_ENTITY_ENTITY_ANIMATION_CORE_H */

#ifndef K22_COLLISION_COLLISION_QUERIES_CORE_H
#define K22_COLLISION_COLLISION_QUERIES_CORE_H

/* =========================================================================
 * Collision AABB, Collider Proxy Geometry, Lightmap & BSP State Queries
 * ========================================================================= */

#include "engine_globals.h"
#include "math/crt_memory.h"
#include "math/matrix_transform.h"
#include "vfs/wmb_loader.h"

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#define K22_FASTCALL __fastcall
#else
#define K22_THISCALL
#define K22_FASTCALL
#endif
#endif

#define K22_COLLISION_PASSABLE_BIT_SHIFT      9U
#define K22_COLLISION_AABB_INF_POS            99999.0f
#define K22_COLLISION_AABB_INF_NEG            (-99999.0f)
#define K22_COLLISION_WORLD_FALLBACK_MIN      (-100000.0f)
#define K22_COLLISION_WORLD_FALLBACK_MAX      100000.0f
#define K22_COLLISION_FLT_MAX                 3.4028235e+38f
#define K22_COLLISION_CONTENTS_PASSABLE       (-126)
#define K22_COLLISION_CONTENTS_EMPTY          (-256)
#define K22_COLLISION_SURF_UNLIT_FLAG         0x00000100U
#define K22_COLLISION_LMAP_ROW_STRIDE         256
#define K22_COLLISION_LMAP_RGB565_R_MASK      0x1FU
#define K22_COLLISION_LMAP_RGB565_G_SHIFT     3U
#define K22_COLLISION_LMAP_RGB565_G_MASK      0xFCU
#define K22_COLLISION_LMAP_RGB565_B_MASK      0xF8U
#define K22_COLLISION_LMAP_SHIFT_MASK         0x1FU
#define K22_COLLISION_BSP_REGION_ELEM_A_BYTES 36
#define K22_COLLISION_BSP_REGION_ELEM_B_BYTES 24

#pragma pack(push, 4)

typedef struct K22CollisionModelData {
    s32 metrics_offset;
    s32 first_frame_offset;
    s32 num_frames;
} K22CollisionModelData;

typedef struct K22CollisionAssetDesc {
    char                   name[32];
    u32                    flags;
    void                  *lod_next[3];
    K22CollisionModelData *model_data;
    s32                    num_frames;
    K22Vec3f               min_bounds;
    K22Vec3f               max_bounds;
} K22CollisionAssetDesc;

typedef struct K22CollisionOwnerEntity {
    AcknexTypesENTITY                 base;
    u8                     pad_0x0258[0x230];
    K22CollisionAssetDesc *asset;
} K22CollisionOwnerEntity;

typedef struct K22PhysicsColliderRecord {
    s32                      entity_handle;
    struct CollisionQueriesCoreK22ColliderProxy *primary_proxy;
    struct CollisionQueriesCoreK22ColliderProxy *secondary_proxy;
    u8                       use_primary_proxy;
    u8                       pad_0x0D[0x17];
    K22CollisionOwnerEntity *resolved_entity;
} K22PhysicsColliderRecord;

typedef struct CollisionQueriesCoreK22ColliderProxy K22ColliderProxy;
typedef struct CollisionQueriesCoreK22ColliderProxyVtbl {
    void                    *(K22_THISCALL *scalar_dtor)(K22ColliderProxy *self, u8 flags);
    void                     (K22_THISCALL *ensure_shape_type)(K22ColliderProxy *self);
    void                     (K22_THISCALL *update_binding)(K22ColliderProxy *self, s32 frame_idx);
    void                     (K22_THISCALL *release_resources)(K22ColliderProxy *self);
    void                     (K22_THISCALL *sync_from_entity)(K22ColliderProxy *self);
    void                     *slot_14;
    void                     (K22_THISCALL *set_primary_transform)(K22ColliderProxy *self, const K22Mat4x3 *rot, const K22Vec3f *pos);
    K22Vec3f                *(K22_THISCALL *get_world_pos)(K22ColliderProxy *self, K22Vec3f *out_pos);
    void                     *slot_20;
    void                     (K22_THISCALL *world_to_local)(K22ColliderProxy *self, K22Vec3f *out_local, const K22Vec3f *world_pos);
    void                     *slot_28;
    void                    *(K22_THISCALL *get_primary_geom)(K22ColliderProxy *self);
    void                    *(K22_THISCALL *get_primary_geom_alt)(K22ColliderProxy *self);
    u32                      (K22_THISCALL *get_asset_type_flags)(K22ColliderProxy *self);
    f32                      (K22_THISCALL *get_bounding_radius)(K22ColliderProxy *self);
    const K22Aabb           *(K22_THISCALL *get_local_aabb)(K22ColliderProxy *self);
    void                     *slot_40;
    void                     (K22_THISCALL *attach_rigid_body)(K22ColliderProxy *self, void *body);
    void                     *slot_48;
    void                     *slot_4c;
    u32                      (K22_THISCALL *test_sphere_overlap)(K22ColliderProxy *self, const K22Vec3f *point, f32 radius);
    const K22Vec3f          *(K22_THISCALL *get_center_offset)(K22ColliderProxy *self);
    void                     (K22_THISCALL *set_center_offset)(K22ColliderProxy *self, const K22Vec3f *offset);
    s32                      (K22_THISCALL *get_shape_type)(K22ColliderProxy *self);
    void                     *slot_60;
    u8                       (K22_THISCALL *is_terrain_collider)(K22ColliderProxy *self);
    u8                       (K22_THISCALL *is_entity_passable)(K22ColliderProxy *self);
    K22CollisionOwnerEntity *(K22_THISCALL *ensure_owner_entity)(K22ColliderProxy *self);
    K22CollisionOwnerEntity *(K22_THISCALL *get_owner_entity)(K22ColliderProxy *self);
    void                     (K22_THISCALL *get_triangle_indices)(K22ColliderProxy *self, s32 tri_idx, s32 *out_indices);
    void                     (K22_THISCALL *compute_scaled_tri_plane)(K22ColliderProxy *self, s32 tri_idx, K22Vec3f *out_normal, f32 *out_dist);
    s32                      (K22_THISCALL *get_vertex_count)(K22ColliderProxy *self);
    s32                      (K22_THISCALL *get_triangle_count)(K22ColliderProxy *self);
    void                     *slot_84;
    void                     *slot_88;
    void                     *slot_8c;
    void                     (K22_THISCALL *compute_bounds_and_radius)(K22ColliderProxy *self);
    void                     (K22_THISCALL *get_entity_scale)(K22ColliderProxy *self, K22Vec3f *out_scale);
    void                     (K22_THISCALL *get_vertex)(K22ColliderProxy *self, s32 vert_idx, K22Vec3f *out_pos);
    void                     *slot_9c;
    void                     *slot_a0;
    void                     *slot_a4;
    void                     *slot_a8;
    void                     *slot_ac;
    void                     *slot_b0;
    void                     *slot_b4;
    void                    *(K22_THISCALL *get_collision_geom)(K22ColliderProxy *self);
} CollisionQueriesCoreK22ColliderProxyVtbl;

struct CollisionQueriesCoreK22ColliderProxy {
    const CollisionQueriesCoreK22ColliderProxyVtbl *lpVtbl;
    void                       *ode_geom_primary;
    void                       *ode_geom_secondary;
    K22PhysicsColliderRecord   *collider_record;
    f32                         bounding_radius;
    K22Aabb                     aabb;
    K22Vec3f                    center_offset;
    u32                         owner_flags;
    void                       *tri_verts_buf;
    u32                        *tri_indices_buf;
    void                       *tri_aux_buf;
    s32                         active_state;
    s32                         shape_type;
    u8                          frame_dirty;
    u8                          pad_0x51[3];
    s32                         frame_index;
    void                       *geom_data;
    void                       *level_or_model_data;
    void                       *aux_geom;
};

typedef struct K22CollisionSweptTrace {
    u8            pad_0x00[0x6C];
    K22Vec3f      ray_start;
    u8            pad_0x78[0x10];
    const AcknexTypesENTITY *source_entity;
    u8            pad_0x8C[0x1A];
    u8            use_sphere_overlap;
    u8            pad_0xA7[0x19];
} K22CollisionSweptTrace;

typedef struct K22CollisionTraceHit {
    u8             pad_0x00[0x08];
    K22WmbBspLeaf *bsp_leaf;
    u8             pad_0x0C[0x14];
    K22Vec3f       hit_pos;
    u8             pad_0x2C[0x10];
    s32            leaf_index;
    u32            pad_0x40;
    s32            light_avg;
    u32            hit_tex_flags;
    u32            pad_0x4C;
    s32            light_r;
    s32            light_g;
    s32            light_b;
    K22WmbTexture *hit_texture;
} K22CollisionTraceHit;

typedef struct K22CollisionBspRegion {
    u8  pad_0x00[0x18];
    s32 count_a;
    u8  pad_0x1C[0x0C];
    s32 count_b;
    u8  payload[1];
} K22CollisionBspRegion;

typedef struct K22CollisionBspState {
    u8                     pad_0x00[0x20];
    s32                    region_count;
    K22CollisionBspRegion *regions_base;
} K22CollisionBspState;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionModelData, num_frames) == 0x08, "K22CollisionModelData.num_frames mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionAssetDesc, model_data) == 0x30, "K22CollisionAssetDesc.model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionAssetDesc, min_bounds) == 0x38, "K22CollisionAssetDesc.min_bounds mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionAssetDesc, max_bounds) == 0x44, "K22CollisionAssetDesc.max_bounds mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionOwnerEntity, asset) == 0x488, "K22CollisionOwnerEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsColliderRecord, use_primary_proxy) == 0x0C, "K22PhysicsColliderRecord.use_primary_proxy mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsColliderRecord, resolved_entity) == 0x24, "K22PhysicsColliderRecord.resolved_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_world_pos) == 0x1C, "K22ColliderProxyVtbl.get_world_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, world_to_local) == 0x24, "K22ColliderProxyVtbl.world_to_local mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_primary_geom) == 0x2C, "K22ColliderProxyVtbl.get_primary_geom mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_bounding_radius) == 0x38, "K22ColliderProxyVtbl.get_bounding_radius mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_local_aabb) == 0x3C, "K22ColliderProxyVtbl.get_local_aabb mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_center_offset) == 0x54, "K22ColliderProxyVtbl.get_center_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, set_center_offset) == 0x58, "K22ColliderProxyVtbl.set_center_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, is_entity_passable) == 0x68, "K22ColliderProxyVtbl.is_entity_passable mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, ensure_owner_entity) == 0x6C, "K22ColliderProxyVtbl.ensure_owner_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_owner_entity) == 0x70, "K22ColliderProxyVtbl.get_owner_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_triangle_indices) == 0x74, "K22ColliderProxyVtbl.get_triangle_indices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_vertex_count) == 0x7C, "K22ColliderProxyVtbl.get_vertex_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_triangle_count) == 0x80, "K22ColliderProxyVtbl.get_triangle_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_entity_scale) == 0x94, "K22ColliderProxyVtbl.get_entity_scale mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_vertex) == 0x98, "K22ColliderProxyVtbl.get_vertex mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CollisionQueriesCoreK22ColliderProxyVtbl, get_collision_geom) == 0xB8, "K22ColliderProxyVtbl.get_collision_geom mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderProxy, frame_dirty) == 0x50, "K22ColliderProxy.frame_dirty mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderProxy, frame_index) == 0x54, "K22ColliderProxy.frame_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderProxy, level_or_model_data) == 0x5C, "K22ColliderProxy.level_or_model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionSweptTrace, ray_start) == 0x6C, "K22CollisionSweptTrace.ray_start mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionSweptTrace, source_entity) == 0x88, "K22CollisionSweptTrace.source_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionSweptTrace, use_sphere_overlap) == 0xA6, "K22CollisionSweptTrace.use_sphere_overlap mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionTraceHit, bsp_leaf) == 0x08, "K22CollisionTraceHit.bsp_leaf mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionTraceHit, hit_pos) == 0x20, "K22CollisionTraceHit.hit_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionTraceHit, leaf_index) == 0x3C, "K22CollisionTraceHit.leaf_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionTraceHit, light_avg) == 0x44, "K22CollisionTraceHit.light_avg mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionTraceHit, hit_tex_flags) == 0x48, "K22CollisionTraceHit.hit_tex_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionTraceHit, light_r) == 0x50, "K22CollisionTraceHit.light_r mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionTraceHit, hit_texture) == 0x5C, "K22CollisionTraceHit.hit_texture mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionBspRegion, count_a) == 0x18, "K22CollisionBspRegion.count_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionBspRegion, count_b) == 0x28, "K22CollisionBspRegion.count_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionBspRegion, payload) == 0x2C, "K22CollisionBspRegion.payload mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionBspState, region_count) == 0x20, "K22CollisionBspState.region_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionBspState, regions_base) == 0x24, "K22CollisionBspState.regions_base mismatch");

/* Cross-module prototypes present in config/symbol_addrs.txt */
void K22_THISCALL CPhysicsOde_TidyPolyVector(K22Uint32Vector *vec);
s32 K22_FASTCALL  CBspCollisionTree_TestPointContents(CBspCollisionTree *tree, s32 node_idx, const K22Vec3f *point);
s32               CWorldEntityMgr_CalcBspCollisionDataSize(void);
u32               CSaveSystem_ReadBufferDword(void);
void              Acknex_ReadFromSaveBuffer(void *dst, u32 byte_count);
void              mw_proc_00585060(void *ode_geom, f32 x, f32 y, f32 z);
void              mw_proc_005850a0(void *ode_geom, const K22Mat4x3 *rot);
const f32        *mw_proc_005850d0(void *ode_geom);
const K22Mat4x3  *mw_proc_005850e0(void *ode_geom);

/* Module functions (18) */
u32               CCollisionBsp_IsEntityPassable(const AcknexTypesENTITY *entity);
u32              *CCollisionBsp_UninitializedCopyDwordVectorRange(const u32 *first, const u32 *last, u32 *dst);
void K22_THISCALL CCollisionBsp_ResetAABBInverted(K22Aabb *bounds);
void K22_THISCALL CCollisionBsp_SetActiveMeshFrameIndex(K22ColliderProxy *self, s32 frame_index);
void K22_THISCALL CCollisionBsp_SetAabbFromCenterAndRadius(K22Aabb *out_bounds, const K22Vec3f *center, f32 radius);
void K22_THISCALL CCollisionBsp_ExpandAABBWithPoint(K22Aabb *bounds, const K22Vec3f *point);
u8   K22_THISCALL CCollisionBsp_IsPointInsideAABB(const K22Aabb *bounds, const K22Vec3f *point);
void *K22_THISCALL CCollisionBsp_SyncProxyGeomTransform(K22ColliderProxy *self);
u32  K22_THISCALL CCollisionBsp_TestSphereOverlap(K22ColliderProxy *self, const K22Vec3f *point, f32 radius);
u8   K22_THISCALL CCollisionBsp_TestAABBOverlap(const K22Aabb *bounds_a, const K22Aabb *bounds_b);
void              CCollisionBsp_GetWorldBspBoundingBox(K22Aabb *out_bounds);
u8                CCollisionBsp_TestEntityBoundingSphereOverlap(const K22CollisionSweptTrace *trace, const AcknexTypesENTITY *target_entity, K22ColliderProxy *proxy);
s32  K22_THISCALL CCollisionBsp_FindClosestMeshVertexIndex(K22ColliderProxy *self, const K22Vec3f *target_pos);
void K22_THISCALL CCollisionBsp_UpdatePrimaryAndSecondaryGeomTransforms(K22ColliderProxy *self, const K22Mat4x3 *rot_mat, const K22Vec3f *pos);
void              CCollisionBsp_SampleBspFaceLightmap(K22CollisionTraceHit *hit_out, const void *bsp_data, const WmbLoaderK22WmbSurface *surface, const K22WmbTexInfo *texinfo, s32 u_coord, s32 v_coord);
void              CCollisionBsp_CatchCopyBspIndexVector(K22Uint32Vector *vec);
bool K22_THISCALL CCollisionBsp_CheckPointBspContentsSolid(K22ColliderProxy *self, const K22Vec3f *world_pos);
s32               CCollisionBsp_LoadBspCollisionState(void);

#endif /* K22_COLLISION_COLLISION_QUERIES_CORE_H */

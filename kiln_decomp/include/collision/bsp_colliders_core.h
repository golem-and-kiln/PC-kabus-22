#ifndef K22_COLLISION_BSP_COLLIDERS_CORE_H
#define K22_COLLISION_BSP_COLLIDERS_CORE_H

/* =========================================================================
 * BSP Leaf Colliders, Collider Proxy Vtable Ops, Opcode TriMeshes & Queries
 * ========================================================================= */

#include "engine_globals.h"
#include "math/crt_memory.h"
#include "vfs/wmb_loader.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#define K22_COM_CALL __stdcall
#else
#define K22_THISCALL
#define K22_COM_CALL
#endif

/* Collider constants, shape flags & bounding sentinels */
#define K22_COLLIDER_AABB_INIT_MIN       99999.0f
#define K22_COLLIDER_AABB_INIT_MAX       (-99999.0f)
#define K22_COLLIDER_SHAPE_UNSET         (-1)
#define K22_COLLIDER_SHAPE_SUBMODEL_BSP  0x10U
#define K22_COLLIDER_VERTEX_STRIDE_BYTES 12
#define K22_COLLIDER_TRI_STRIDE_BYTES    12
#define K22_COLLIDER_HALF_EXTENT_SCALE   0.5f
#define K22_COLLIDER_DEFAULT_HALF_X      1.0f
#define K22_COLLIDER_CORNER_COUNT        8U
#define K22_COLLIDER_DTOR_FREE_BIT       1U
#define K22_ENTITY_FLAG_PASSABLE_BIT     9U
#define K22_ENTITY_FLAG_ORIENTED_BIT     12U
#define K22_ENTITY_FLAG_FACING_BIT       13U
#define K22_ASSET_TYPE_MESH_MASK         0xE0U

#pragma pack(push, 4)

typedef struct K22ColliderProxy K22ColliderProxy;
typedef struct K22ColliderProxyVtbl K22ColliderProxyVtbl;
typedef struct K22RigidBodyProxy K22RigidBodyProxy;
typedef struct K22RigidBodyProxyVtbl K22RigidBodyProxyVtbl;

typedef struct K22ColliderSpriteData {
    u8    pad_0x00[0x10];
    AcknexTypesBMAP *bmap;
} K22ColliderSpriteData;

typedef struct K22ColliderAsset {
    u8    pad_0x00[0x20];
    u32   flags;
    u8    pad_0x24[0x0C];
    void *model_data;
} K22ColliderAsset;

typedef struct K22ColliderEntityView {
    AcknexTypesENTITY            base;
    u8                pad_0x258[0x230];
    K22ColliderAsset *asset;
} K22ColliderEntityView;

typedef struct K22ColliderEntityRef {
    s32                    entity_handle;
    K22ColliderProxy      *collider;
    u8                     pad_0x08[0x1C];
    K22ColliderEntityView *entity;
} K22ColliderEntityRef;

struct K22RigidBodyProxyVtbl {
    void *reserved_00[34];
    void *(K22_THISCALL *get_ode_body)(K22RigidBodyProxy *self);
};

struct K22RigidBodyProxy {
    const K22RigidBodyProxyVtbl *lpVtbl;
};

struct K22ColliderProxyVtbl {
    void            *(K22_THISCALL *scalar_deleting_dtor)(K22ColliderProxy *self, u8 flags);
    void             (K22_THISCALL *ensure_shape_type)(K22ColliderProxy *self, s32 shape_type);
    void            *set_frame_index;
    void             (K22_THISCALL *release_resources)(K22ColliderProxy *self);
    void            *reserved_10[3];
    K22Vec3f        *(K22_THISCALL *get_position)(K22ColliderProxy *self, K22Vec3f *out_pos);
    void            *reserved_20[3];
    void            *(K22_THISCALL *get_ode_geom)(K22ColliderProxy *self);
    void            *(K22_THISCALL *get_ode_geom_alt)(K22ColliderProxy *self);
    u32              (K22_THISCALL *get_asset_type_flags)(K22ColliderProxy *self);
    f32              (K22_THISCALL *get_bounding_radius)(K22ColliderProxy *self);
    const K22Aabb   *(K22_THISCALL *get_bounds)(K22ColliderProxy *self);
    void            *reserved_40;
    void             (K22_THISCALL *attach_to_space)(K22ColliderProxy *self, void *ode_space);
    void            *(K22_THISCALL *get_ode_space)(K22ColliderProxy *self);
    void            *reserved_4c[4];
    s32              (K22_THISCALL *get_shape_type)(K22ColliderProxy *self);
    void            *reserved_60[2];
    u8               (K22_THISCALL *is_passable)(K22ColliderProxy *self);
    AcknexTypesENTITY          *(K22_THISCALL *get_entity_alt)(K22ColliderProxy *self);
    AcknexTypesENTITY          *(K22_THISCALL *get_entity)(K22ColliderProxy *self);
    void            *reserved_74[3];
    s32              (K22_THISCALL *get_tri_count)(K22ColliderProxy *self);
    void            *reserved_84[3];
    void             (K22_THISCALL *compute_bounds)(K22ColliderProxy *self);
    void            *reserved_94[3];
    void             (K22_THISCALL *create_ode_geom)(K22ColliderProxy *self, s32 shape_type);
    void            *reserved_a4[3];
    K22WmbLevelData *(K22_THISCALL *get_level_data)(K22ColliderProxy *self);
};

struct K22ColliderProxy {
    const K22ColliderProxyVtbl *lpVtbl;
    void                       *ode_geom;
    void                       *trimesh_data;
    K22ColliderEntityRef       *entity_ref;
    f32                         bounding_radius;
    K22Aabb                     bounds;
    K22Vec3f                    center_offset;
    void                       *ode_space;
    void                       *vertices;
    void                       *indices;
    void                       *normals;
    void                       *octant_spheres;
    s32                         shape_type;
    u8                          active_flag;
    u8                          pad_0x51[3];
    s32                         frame_index;
};

typedef struct K22TerrainCollider {
    K22ColliderProxy base;
    s32              grid_rows;
    s32              grid_cols;
    u8               pad_0x60[8];
    f32              cell_scale_x;
    f32              cell_scale_y;
    K22Uint32Vector  cell_geoms;
    void            *geom_space;
} K22TerrainCollider;

typedef struct K22BspLeafCollider {
    K22Uint32Vector primary_indices;
    K22Uint32Vector secondary_indices;
    void           *primary_geom;
    void           *secondary_geom;
    K22Vec3f        bmin;
    K22Vec3f        bmax;
} K22BspLeafCollider;

typedef struct K22BspLeafColliderVector {
    u32                 allocator_pad;
    K22BspLeafCollider *first;
    K22BspLeafCollider *last;
    K22BspLeafCollider *end;
} K22BspLeafColliderVector;

typedef struct K22BspLevelAsset {
    u8               pad_0x00[0x30];
    K22WmbLevelData *level_data;
} K22BspLevelAsset;

#pragma pack(pop)

/* Layout assertions for x86-32 binary parity */
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderAsset, flags) == 0x20, "K22ColliderAsset.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderAsset, model_data) == 0x30, "K22ColliderAsset.model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderEntityView, asset) == 0x488, "K22ColliderEntityView.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderEntityRef, entity) == 0x24, "K22ColliderEntityRef.entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RigidBodyProxyVtbl, get_ode_body) == 0x88, "K22RigidBodyProxyVtbl.get_ode_body mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderProxyVtbl, get_ode_geom) == 0x2C, "K22ColliderProxyVtbl.get_ode_geom mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderProxyVtbl, attach_to_space) == 0x44, "K22ColliderProxyVtbl.attach_to_space mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderProxyVtbl, get_entity) == 0x70, "K22ColliderProxyVtbl.get_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderProxyVtbl, get_level_data) == 0xB0, "K22ColliderProxyVtbl.get_level_data mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ColliderProxy) == 0x58, "K22ColliderProxy must be 0x58 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22TerrainCollider, grid_rows) == 0x58, "K22TerrainCollider.grid_rows mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TerrainCollider, grid_cols) == 0x5C, "K22TerrainCollider.grid_cols mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TerrainCollider, cell_scale_x) == 0x68, "K22TerrainCollider.cell_scale_x mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TerrainCollider, cell_geoms) == 0x70, "K22TerrainCollider.cell_geoms mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TerrainCollider, geom_space) == 0x80, "K22TerrainCollider.geom_space mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22TerrainCollider) == 0x84, "K22TerrainCollider must be 0x84 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspLeafCollider) == 0x40, "K22BspLeafCollider must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspLeafColliderVector) == 0x10, "K22BspLeafColliderVector must be 0x10 bytes");

/* Cross-module ODE / SDK quarantined helpers (verified in config/symbol_addrs.txt) */
void  mw_proc_00585030(void *ode_obj);
void  mw_proc_00585040(void *ode_geom, void *data);
void  mw_proc_00585060(void *ode_geom, f32 pos_x, f32 pos_y, f32 pos_z);
void  mw_proc_005850a0(void *ode_geom, const f32 *rot_mat3);
void  mw_proc_00585650(void *ode_geom, void *ode_body);
void  mw_proc_0058aa20(void *trimesh_data, s32 unused_flag, const f64 *transform);
void *mw_proc_0058b250(void);
void  mw_proc_0058b270(
    void *trimesh_data,
    const K22Vec3f *vertices,
    s32 vertex_stride,
    s32 vertex_count,
    const u32 *indices,
    s32 index_count,
    s32 tri_stride);
void *mw_proc_0058b510(
    void *ode_space,
    void *trimesh_data,
    void *tri_callback,
    void *array_callback,
    void *ray_callback);
void  mw_proc_0058b710(void *ode_space, void *ode_geom);
void  mw_proc_0058b720(void *ode_space, void *ode_geom);

/* Module functions (collision/bsp_colliders_core) */
WmbLoaderK22WmbBspNode *CCollisionBsp_GetActiveBspColliderNode(void);
void          *K22_THISCALL CCollisionBsp_GetColliderByIndex(const K22TerrainCollider *self, s32 index);
void          *K22_THISCALL CCollisionBsp_QueryActiveColliderGeometry(K22ColliderProxy *self);
void           K22_THISCALL CCollisionBsp_EnsureColliderShapeTypeMatches(K22ColliderProxy *self, s32 shape_type);
void           K22_THISCALL CCollisionBsp_DestroyBspLeafCollider(K22BspLeafCollider *self);
void           K22_THISCALL CCollisionBsp_ReleaseColliderResources(K22ColliderProxy *self);
void           K22_THISCALL CCollisionBsp_SyncColliderBodyAndCollisionCategory(
    K22ColliderProxy *self,
    K22RigidBodyProxy *body_proxy);
void           K22_THISCALL CCollisionBsp_AttachColliderToRigidBody(K22ColliderProxy *self, void *ode_space);
void           K22_THISCALL CCollisionBsp_ZeroBspColliderState(K22BspLeafCollider *self);
void           CCollisionBsp_CatchConstructBspLeafCollider(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last);
void           CCollisionBsp_CatchFillBspLeafCollider(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last);
s32           *CCollisionBsp_FindBspLeafForPointInModel(const void *point, s32 level_asset);
void           K22_THISCALL CCollisionBsp_SetPrimaryColliderTransform(
    K22ColliderProxy *self,
    const K22Mat4x4 *matrix,
    const K22Vec3f *position);
s32           *K22_THISCALL CCollisionBsp_FindBspLeafForPoint(
    K22ColliderProxy *self,
    const K22Vec3f *point,
    void *unused_trace);
void           CCollisionBsp_BuildBspOpcodeCollisionTriMesh(K22BspLeafCollider *leaf_collider, u8 use_secondary);
void           K22_THISCALL CCollisionBsp_GetSpriteColliderCornerVertex(
    K22ColliderProxy *self,
    u32 corner_index,
    K22Vec3f *out_corner);
void           K22_THISCALL CCollisionBsp_DestructColliderProxyBase(K22ColliderProxy *self);
void          *K22_THISCALL CCollisionBsp_ScalarDeletingDtor_MeshColliderProxy(
    K22ColliderProxy *self,
    u8 dtor_flags);

#endif /* K22_COLLISION_BSP_COLLIDERS_CORE_H */

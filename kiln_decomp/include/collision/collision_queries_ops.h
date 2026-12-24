#ifndef K22_COLLISION_COLLISION_QUERIES_OPS_H
#define K22_COLLISION_COLLISION_QUERIES_OPS_H

/* =========================================================================
 * Collision Mesh Bounds, Hull Transforms, Leaf PVS & Index Vector Ops
 * ========================================================================= */

#include "collision/collision_queries_core.h"

#define K22_COLLISION_EMASK_BSP_CONTACT_BIT 0x40000000U
#define K22_COLLISION_HULL_MODE_MASK        0x00000003U
#define K22_COLLISION_HULL_MODE_NARROW      1U
#define K22_COLLISION_HULL_MODE_FAT         2U
#define K22_COLLISION_SCALAR_DTOR_FREE_FLAG 0x01U
#define K22_COLLISION_PVS_BYTE_SHIFT        3U
#define K22_COLLISION_PVS_BIT_MASK          0x07U
#define K22_COLLISION_TRI_MIN_AREA_NORM     0.01f
#define K22_COLLISION_SURFACE_PLANE_EPSILON 1.0f

#pragma pack(push, 4)

typedef struct K22BspLeafColliderEntry {
    K22Uint32Vector indices_a;
    K22Uint32Vector indices_b;
    void           *trimesh_a;
    void           *trimesh_b;
    K22Aabb         bounds;
} K22BspLeafColliderEntry;

typedef struct K22BspLeafColliderVec {
    u32                      allocator_pad;
    K22BspLeafColliderEntry *first;
    K22BspLeafColliderEntry *last;
    K22BspLeafColliderEntry *end;
} K22BspLeafColliderVec;

typedef struct K22PhysicsRigidBodyObj K22PhysicsRigidBodyObj;
typedef struct K22PhysicsRigidBodyVtbl {
    void *slots_00[8];
    f32  (K22_THISCALL *get_mass)(K22PhysicsRigidBodyObj *self);
    void *slots_24[19];
    u8   (K22_THISCALL *is_enabled)(K22PhysicsRigidBodyObj *self);
} K22PhysicsRigidBodyVtbl;

struct K22PhysicsRigidBodyObj {
    const K22PhysicsRigidBodyVtbl *lpVtbl;
    u8                             pad_0x04[0x2C];
    s32                            entity_id;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22BspLeafColliderEntry) == 0x40, "K22BspLeafColliderEntry must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspLeafColliderEntry, indices_b) == 0x10, "K22BspLeafColliderEntry.indices_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspLeafColliderEntry, trimesh_a) == 0x20, "K22BspLeafColliderEntry.trimesh_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspLeafColliderEntry, bounds) == 0x28, "K22BspLeafColliderEntry.bounds mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspLeafColliderVec, first) == 0x04, "K22BspLeafColliderVec.first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsRigidBodyVtbl, get_mass) == 0x20, "K22PhysicsRigidBodyVtbl.get_mass mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsRigidBodyVtbl, is_enabled) == 0x70, "K22PhysicsRigidBodyVtbl.is_enabled mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsRigidBodyObj, entity_id) == 0x30, "K22PhysicsRigidBodyObj.entity_id mismatch");

/* Cross-module prototypes present in config/symbol_addrs.txt */
void K22_THISCALL               Acknex_CollisionShapeProxyDestructor(K22ColliderProxy *self);
void                           *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
void                           *CCollisionBsp_FindBspLeafForPointInModel(const K22Vec3f *point, s32 level_asset);
const u8                       *CCollisionBsp_Thunk_DecompressLeafPvs(const void *leaf, s32 level_asset);
void                            CCollisionBsp_StaticInit_BspColliders_Atexit(K22BspLeafColliderEntry *leaf_entry, K22PhysicsRigidBodyObj *rigid_body, u32 ode_world, u32 ode_contact_group);
K22PhysicsColliderRecord       *K22_THISCALL CPhysicsOde_LookupRigidBodyByContextId(K22PhysicsRigidBodyObj *rigid_body);
K22Vec3f                       *K22_THISCALL CPhysicsOde_DispatchRigidBodyAction1C(K22PhysicsRigidBodyObj *rigid_body, K22Vec3f *out_pos);
void                            CPhysicsOde_ThrowVectorTooLongLengthError(void);
void K22_THISCALL               CPhysicsOde_InsertDwordVectorRange(K22Uint32Vector *vec, u32 *where, u32 count, const u32 *value_ptr);
u8   K22_THISCALL               CPhysicsOde_InitDwordVectorWithCapacity(K22Uint32Vector *vec, u32 capacity);
void K22_THISCALL               CPhysicsOde_PushBackDwordVector(K22Uint32Vector *vec, const u32 *value_ptr);
void                            CPhysicsOde_RecordCollisionHitResult(K22PhysicsColliderRecord *collider_rec, K22CollisionOwnerEntity *entity, const void *bsp_leaf, u8 is_mesh_hit);
s32                             CPhysicsOde_StaticInit_PhysicsContacts_Atexit(void *ode_geom, K22CollisionSweptTrace *trace_work);

/* Module functions (12) */
void K22_THISCALL               CCollisionBsp_ComputeScaledMeshTrianglePlane(K22ColliderProxy *self, s32 tri_index, K22Vec3f *out_normal, f32 *out_dist);
u8                              CCollisionBsp_SampleBspFaceTextureAtHitPoint(K22CollisionTraceHit *trace);
void K22_THISCALL               CCollisionBsp_ComputeScaledMeshBoundingBoxAndRadius(K22ColliderProxy *self);
void                            CCollisionBsp_ComputeEntityCollisionHullWorldCenter(const AcknexTypesENTITY *entity, K22Vec3f *out_bmin, K22Vec3f *out_bmax, K22Vec3f *out_size, K22Mat4x4 *out_rot_mat, K22Vec3f *out_center, f32 margin_pad);
void *K22_THISCALL              CCollisionBsp_ScalarDeletingDtor_CollisionShapeProxy(K22ColliderProxy *self, u8 flags);
void                            CCollisionBsp_CollideEntityWithBspPvsLeaves(K22PhysicsRigidBodyObj *rigid_body, u32 ode_world, u32 ode_contact_group);
K22Uint32Vector *K22_THISCALL   CCollisionBsp_CopyBspIndexVector(K22Uint32Vector *self, const K22Uint32Vector *src);
void K22_THISCALL               CCollisionBsp_ResizeIndexVector(K22Uint32Vector *self, u32 new_size, u32 fill_value);
K22Uint32Vector *K22_THISCALL   CCollisionBsp_AssignBspIndexVector(K22Uint32Vector *self, const K22Uint32Vector *src);
void K22_THISCALL               CCollisionBsp_AddMeshTriangleIndices(K22ColliderProxy *self, K22Uint32Vector *out_indices, s32 idx0, s32 idx1, s32 idx2);
void                            CCollisionBsp_ValidateAndAppendBspTriangle(K22Uint32Vector *out_indices, s32 idx0, s32 idx1, s32 idx2);
void                            CCollisionBsp_ExecuteEntityMeshSweptTest(K22CollisionSweptTrace *trace_work, K22ColliderProxy *proxy, K22PhysicsColliderRecord *collider_rec);

#endif /* K22_COLLISION_COLLISION_QUERIES_OPS_H */

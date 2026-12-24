#ifndef K22_PHYSICS_ODE_COLLISION_OPS_H
#define K22_PHYSICS_ODE_COLLISION_OPS_H

/* =========================================================================
 * ODE Collision Sphere-Tree Broadphase Operations, Serialization & Bounds
 * ========================================================================= */

#include "physics/ode_collision_core.h"

#define K22_COLLISION_DTOR_FREE_BIT          1U
#define K22_SPHERE_TREE_POOL_MULTIPLIER      4
#define K22_SPHERE_TREE_PRIMARY_RADIUS       65536.0f
#define K22_SPHERE_TREE_PRIMARY_RADIUS_SQ    (65536.0f * 65536.0f)
#define K22_SPHERE_TREE_SECONDARY_RADIUS     16384.0f
#define K22_SPHERE_TREE_SECONDARY_RADIUS_SQ  (16384.0f * 16384.0f)
#define K22_PHYS_WORLD_BBOX_INIT_POS         99999.0f
#define K22_PHYS_WORLD_BBOX_INIT_NEG         (-99999.0f)

/* Cross-module ODE & CRT prototypes verified in symbol_addrs.txt */
void              mw_proc_00583bb0(void *ode_body, f32 fx, f32 fy, f32 fz);
void              mw_proc_00583c30(
    void *ode_body,
    f32 fx,
    f32 fy,
    f32 fz,
    f32 px,
    f32 py,
    f32 pz);
s32               mw_proc_00584380(const void *ode_body);
void              mw_proc_00584390(const void *ode_body, void *out_buf);
void             *mw_proc_00584bf0(void *ode_world);
void              mw_proc_00585040(void *ode_body, void *user_data);
void              mw_proc_0058aa20(void *trimesh_data, s32 param, const f64 *mat4x4);
void             *mw_proc_0058aaa0(void *ode_geom);

/* Cross-module engine prototypes verified in symbol_addrs.txt */
bool              CMath_IsVectorNearlyZero(const K22Vec3f *vec);
f32  K22_THISCALL AcknexApi_Vector3Length(const K22Vec3f *vec);
void K22_THISCALL AcknexApi_SphereTreeAddChildNode(
    K22SphereTreeNode *parent,
    K22SphereTreeNode *child);
void *K22_THISCALL CCollisionBsp_GetColliderByIndex(
    const K22OdeCollisionGeom *terrain_geom,
    s32 index);
void K22_THISCALL CCollisionBsp_SyncColliderBodyAndCollisionCategory(
    K22OdeCollisionGeom *geom,
    K22OdeCollisionBody *body);
void              CCollisionBsp_GetWorldBspBoundingBox(K22Aabb *out_bbox);
void K22_THISCALL CCScriptVM_DestroyEntityColliderAndBroadphaseNode(K22OdeCollider *collider);
void             *CPhysicsOde_GetPhysicsWorldStateField(void);
void K22_THISCALL CPhysicsOde_DispatchRigidBodyAction14(K22OdeCollider *self, u8 sync_flag);
void              CPhysicsOde_UnregisterEntityRigidBody(AcknexTypesENTITY *entity);
void K22_THISCALL CPhysicsOde_DetachSphereTreeNode(K22SphereTreeNode *node);
void K22_THISCALL CPhysicsOde_UpdateSphereTreeNodePosition(
    K22SphereTreeNode *node,
    const K22Vec3f *new_pos);
void              CPhysicsOde_ConvertOdeTransformToMatrix4x4(
    const K22Vec3f *pos,
    const void *rot,
    f64 *out_mat4x4);

/* Module functions (physics/ode_collision_ops, 18 functions) */
void K22_THISCALL CPhysicsOde_SerializePhysicsColliderState(
    const void *self_ptr,
    u8 **stream_cursor);
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_CollisionMeshShape(
    K22OdeCollisionBody *self,
    u8 delete_flags);
void K22_THISCALL CPhysicsOde_PurgeSphereTreeNodeHierarchy(
    K22SphereTreeBroadphase *self,
    K22SphereTreeNode *node);
void K22_THISCALL CPhysicsOde_TransformCollisionShapeExtents(
    K22OdeCollisionBody *self,
    const K22Vec3f *force);
s32               CPhysicsOde_GetTotalCollidersSerializedSize(void);
void K22_THISCALL CPhysicsOde_PhysicsSetBoundingBox(
    K22OdeCollisionBody *self,
    const K22Vec3f *force,
    const K22Vec3f *world_pos);
void              CPhysicsOde_SerializeAllEntityCollidersToStream(u8 **stream_cursor);
void K22_THISCALL CPhysicsOde_EnqueueSphereTreeNodeForUpdate(
    K22SphereTreeBroadphase *self,
    K22SphereTreeNode *node);
void              CPhysicsOde_UnregisterPhysicsEntityCollider(AcknexTypesENTITY *entity);
void K22_THISCALL CPhysicsOde_CreateOdeBodyAndAttachGeom(K22OdeCollisionBody *self);
u8   K22_THISCALL CPhysicsOde_ClampPhysicsBodyWithinWorldBounds(
    K22OdeCollisionBody *self,
    u8 sync_flag);
void K22_THISCALL CPhysicsOde_RemoveSphereTreeNodeChild(
    K22SphereTreeNode *self,
    K22SphereTreeNode *child);
void K22_THISCALL CPhysicsOde_QueueSphereTreeNodeUpdate(
    K22SphereTreeBroadphase *self,
    K22SphereTreeNode *node);
void K22_THISCALL CPhysicsOde_SerializePhysicsBodyAndGeomToBuffer(
    const K22OdeCollisionBody *self,
    u8 **stream_cursor);
void K22_THISCALL CPhysicsOde_QuerySphereTreeRecursive(
    K22SphereTreeNode *self,
    const K22Vec3f *query_center,
    f32 query_radius,
    K22SphereTreeBroadphase *callback,
    s32 check_bounds);
void K22_THISCALL CPhysicsOde_SyncEntityCollisionGeomTransforms(
    K22OdeCollider *self,
    u32 sync_pos,
    u32 sync_rot);
u8   K22_THISCALL CPhysicsOde_RecomputeBoundingSphereCenterAndRadius(
    K22SphereTreeNode *self,
    f32 margin);
K22SphereTreeBroadphase *K22_THISCALL CPhysicsOde_InitSphereTreeBroadphase(
    K22SphereTreeBroadphase *self,
    s32 max_leaf_nodes,
    u32 config_a,
    u32 config_b,
    u32 config_c);

#endif /* K22_PHYSICS_ODE_COLLISION_OPS_H */

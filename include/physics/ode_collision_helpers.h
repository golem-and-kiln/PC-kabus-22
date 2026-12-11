#ifndef K22_PHYSICS_ODE_COLLISION_HELPERS_H
#define K22_PHYSICS_ODE_COLLISION_HELPERS_H

/* =========================================================================
 * ODE Collision Sphere-Tree & Entity Collider Helper Operations
 * ========================================================================= */

#include "physics/ode_collision_ops.h"

#define K22_COLLIDER_SHAPE_AABB_TYPE         3U
#define K22_COLLIDER_SHAPE_SPHERE_TYPE       4U
#define K22_COLLIDER_STREAM_HANDLE_IDX_MASK  0x000FFFFFU

#pragma pack(push, 4)

typedef struct K22ColliderShapeGeom K22ColliderShapeGeom;

typedef struct K22ColliderShapeGeomVtbl {
    void *(K22_THISCALL *scalar_dtor)(K22ColliderShapeGeom *self, u32 delete_flags);
    void  (K22_THISCALL *ensure_shape_type)(K22ColliderShapeGeom *self, u32 shape_type);
} K22ColliderShapeGeomVtbl;

struct K22ColliderShapeGeom {
    const K22ColliderShapeGeomVtbl *lpVtbl;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderShapeGeomVtbl, ensure_shape_type) == 0x04, "K22ColliderShapeGeomVtbl.ensure_shape_type mismatch");

/* Cross-module prototypes verified in config/symbol_addrs.txt */
void K22_THISCALL CPhysicsOde_ProcessPendingSphereTreeUpdates(K22SphereTreeBroadphase *self);
void K22_THISCALL CPhysicsOde_ReinsertColliderIntoSphereTree(K22OdeCollider *self);
void K22_THISCALL CPhysicsOde_DeserializeEntityColliderFromStream(
    K22OdeCollider *self,
    const u8 **stream_cursor);

/* Module functions (physics/ode_collision_helpers, 5 functions) */
void              CPhysicsOde_ProcessSphereTreeUpdatesWrapper(void);
void K22_THISCALL CPhysicsOde_DetachSphereTreeNode(K22SphereTreeNode *self);
u8                CPhysicsOde_DestroyFirstColliderInRange(
    K22OdeCollider **first,
    K22OdeCollider **last,
    u8 result_flag);
void K22_THISCALL CPhysicsOde_SetEntityCollisionShapeType(
    K22OdeCollider *self,
    u32 shape_type);
void              CPhysicsOde_DeserializeAllEntityCollidersFromStream(const u8 **stream_cursor);

#endif /* K22_PHYSICS_ODE_COLLISION_HELPERS_H */

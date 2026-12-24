#ifndef K22_PHYSICS_ODE_CONTAINERS_CORE_H
#define K22_PHYSICS_ODE_CONTAINERS_CORE_H

/* =========================================================================
 * ODE Physics Vector Range Helpers, Refcount & Collision State Core
 * ========================================================================= */

#include "physics/ode_rigidbody_core.h"
#include "entity/entity_state_ops.h"

#define K22_PHYS_STD_STRING_SSO_CAP    16U
#define K22_PHYS_STD_STRING_SSO_INIT   15U
#define K22_PHYS_REFCOUNT_PINNED       0xFFFFFFFFU
#define K22_PHYS_ACTIVE_STATE_FLAG     1U
#define K22_PHYS_HIT_STATE_UPPER_MASK  0xFFFF0000U
#define K22_PHYS_HIT_STATE_ACTIVE_BYTE 0x00000100U

#pragma pack(push, 4)

typedef struct K22Vec3dVector {
    u32       allocator_pad;
    K22Vec3d *first;
    K22Vec3d *last;
    K22Vec3d *end;
} K22Vec3dVector;

typedef struct K22PhysicsStdString {
    u32 allocator_pad;
    union {
        char  inline_buf[K22_PHYS_STD_STRING_SSO_CAP];
        char *heap_ptr;
    } storage;
    u32 size;
    u32 res;
} K22PhysicsStdString;

typedef struct K22LocaleFacetRef {
    const void *vtable;
    u32         ref_count;
} K22LocaleFacetRef;

typedef struct K22CollisionStateObj K22CollisionStateObj;

typedef struct K22CollisionStateVtbl {
    void *reserved_00[21];
    s32  (K22_THISCALL *get_active_state)(K22CollisionStateObj *self);
} K22CollisionStateVtbl;

struct K22CollisionStateObj {
    const K22CollisionStateVtbl *lpVtbl;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22Vec3dVector) == 0x10, "K22Vec3dVector must be 16 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22Vec3dVector, first) == 0x04, "K22Vec3dVector.first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Vec3dVector, last) == 0x08, "K22Vec3dVector.last mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PhysicsStdString) == 0x1C, "K22PhysicsStdString must be 28 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsStdString, size) == 0x14, "K22PhysicsStdString.size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsStdString, res) == 0x18, "K22PhysicsStdString.res mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22LocaleFacetRef, ref_count) == 0x04, "K22LocaleFacetRef.ref_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionStateVtbl, get_active_state) == 0x54, "K22CollisionStateVtbl.get_active_state mismatch");

/* Quarantined CRT prototypes verified in symbol_addrs.txt */
void K22_THISCALL crt_proc_005b6e80(u32 *lock_obj, s32 lock_type);
void K22_THISCALL crt_proc_005b6ea3(u32 *lock_obj);

/* Module functions (physics/ode_containers_core, 18) */
u8                 CPhysicsOde_ReturnTrueStub(void);
void               CPhysicsOde_CatchInsertStruct88Vector(void *allocated_buf);
void               CPhysicsOde_CatchInsertVec3DoubleVector(void *allocated_buf);
u8                 CPhysicsOde_IsCollisionProcessingActive(K22CollisionStateObj *state_obj);
void               CPhysicsOde_FillDwordVectorRange(u32 *first, u32 *last, const u32 *value_ptr);
s32 K22_THISCALL   CPhysicsOde_GetVec3DoubleVectorSize(const K22Vec3dVector *self);
void K22_THISCALL  CPhysicsOde_FreeStdStringStorage(K22PhysicsStdString *self);
void K22_THISCALL  CPhysicsOde_DestroyCollisionMeshProxy(K22PhysicsGeom *self);
void               CPhysicsOde_FillBlock64Range(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, const EntityStateOpsK22Record64 *value);
u32               *CPhysicsOde_FillDwordRange(u32 *dst, u32 count, const u32 *value_ptr);
void               CPhysicsOde_CopyBackwardBlock64Range(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, EntityStateOpsK22Record64 *dst_end);
void               CPhysicsOde_FillNVec3DoubleVectorRange(K22Vec3d *dst, u32 count, const K22Vec3d *value);
void               CPhysicsOde_RecordCollisionHitResult(void *target_node_or_leaf, void *hit_entity, const void *hit_surface, u8 is_passable);
void               CPhysicsOde_CopyVec3DoubleVectorRange(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst);
K22LocaleFacetRef *K22_THISCALL CPhysicsOde_DecrementRefCount(K22LocaleFacetRef *self);
void               CPhysicsOde_FillVec3DoubleVectorRange(K22Vec3d *first, K22Vec3d *last, const K22Vec3d *value);
void               CPhysicsOde_CopyVec3DoubleVectorForward(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst);
void               CPhysicsOde_CopyVec3DoubleVectorBackward(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst_end);

#endif /* K22_PHYSICS_ODE_CONTAINERS_CORE_H */

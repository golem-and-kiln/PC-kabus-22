/* Core ODE physics container range utilities, refcount decrement, and collision state helpers. */

#include "physics/ode_containers_core.h"
#include <stdlib.h>
#include <string.h>

/* Returns 1 to signal successful physics subsystem readiness. */
u8 CPhysicsOde_ReturnTrueStub(void)
{
    return 1U;
}

/* Exception catch handler for 88-byte struct vector insertion: frees temp buffer and rethrows. */
void CPhysicsOde_CatchInsertStruct88Vector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Exception catch handler for K22Vec3d vector insertion: frees temp buffer and rethrows. */
void CPhysicsOde_CatchInsertVec3DoubleVector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Returns non-zero if the state object reports an active count (> 0) and physics collision processing is enabled. */
u8 CPhysicsOde_IsCollisionProcessingActive(K22CollisionStateObj *state_obj)
{
    s32 state_value = state_obj->lpVtbl->get_active_state(state_obj);
    u32 is_positive = (state_value > 0) ? K22_PHYS_ACTIVE_STATE_FLAG : 0U;

    return (u8)(is_positive & g_phys_state_5);
}

/* Fills the dword range [first, last) with *value_ptr. */
void CPhysicsOde_FillDwordVectorRange(u32 *first, u32 *last, const u32 *value_ptr)
{
    for (; first != last; first += 1) {
        *first = *value_ptr;
    }
}

/* Returns the element count of a K22Vec3d vector. */
s32 K22_THISCALL CPhysicsOde_GetVec3DoubleVectorSize(const K22Vec3dVector *self)
{
    if (self->first == NULL) {
        return 0;
    }
    return (s32)(self->last - self->first);
}

/* Releases heap storage of an MSVC std::string if allocated and resets it to empty SSO state. */
void K22_THISCALL CPhysicsOde_FreeStdStringStorage(K22PhysicsStdString *self)
{
    if (self->res >= K22_PHYS_STD_STRING_SSO_CAP) {
        free(self->storage.heap_ptr);
    }
    self->res = K22_PHYS_STD_STRING_SSO_INIT;
    self->size = 0U;
    self->storage.inline_buf[0] = '\0';
}

/* Destroys the ODE collision geom and triangle mesh buffer owned by a mesh proxy. */
void K22_THISCALL CPhysicsOde_DestroyCollisionMeshProxy(K22PhysicsGeom *self)
{
    if (self->ode_space_or_geom != NULL) {
        mw_proc_00585030(self->ode_space_or_geom);
        self->ode_space_or_geom = NULL;
    }
    free(self->tri_mesh_buf);
}

/* Fills the 64-byte record range [first, last) by copying *value into each element. */
void CPhysicsOde_FillBlock64Range(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, const EntityStateOpsK22Record64 *value)
{
    for (; first != last; first += 1) {
        *first = *value;
    }
}

/* Fills count dwords starting at dst with *value_ptr and returns dst + count. */
u32 *CPhysicsOde_FillDwordRange(u32 *dst, u32 count, const u32 *value_ptr)
{
    u32 *cursor = dst;
    u32 remaining = count;

    while (remaining != 0U) {
        *cursor = *value_ptr;
        cursor += 1;
        remaining -= 1U;
    }
    return dst + count;
}

/* Copies 64-byte records backward from [first, last) into storage ending at dst_end. */
void CPhysicsOde_CopyBackwardBlock64Range(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, EntityStateOpsK22Record64 *dst_end)
{
    while (first != last) {
        last -= 1;
        dst_end -= 1;
        memcpy(dst_end, last, sizeof(EntityStateOpsK22Record64));
    }
}

/* Fills count K22Vec3d elements starting at dst with *value. */
void CPhysicsOde_FillNVec3DoubleVectorRange(K22Vec3d *dst, u32 count, const K22Vec3d *value)
{
    u32 remaining = count;

    while (remaining != 0U) {
        if (dst != NULL) {
            *dst = *value;
        }
        dst += 1;
        remaining -= 1U;
    }
}

/* Records the closest trace collision hit target, entity, surface, and passable flag globally. */
void CPhysicsOde_RecordCollisionHitResult(
    void *target_node_or_leaf,
    void *hit_entity,
    const void *hit_surface,
    u8 is_passable)
{
    g_phys_state_9 = (u32)(uintptr_t)target_node_or_leaf;
    g_phys_state_8 = (u32)(uintptr_t)hit_entity;
    g_phys_state_10 = (u32)(uintptr_t)hit_surface;
    g_phys_state_11 = (g_phys_state_11 & K22_PHYS_HIT_STATE_UPPER_MASK) |
                      (u32)is_passable |
                      K22_PHYS_HIT_STATE_ACTIVE_BYTE;
}

/* Copies K22Vec3d elements in [first, last) forward to dst (skipping writes when dst is NULL). */
void CPhysicsOde_CopyVec3DoubleVectorRange(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst)
{
    for (; first != last; first += 1) {
        if (dst != NULL) {
            *dst = *first;
        }
        dst += 1;
    }
}

/* Thread-safely decrements a locale facet refcount and returns self when it reaches zero. */
K22LocaleFacetRef *K22_THISCALL CPhysicsOde_DecrementRefCount(K22LocaleFacetRef *self)
{
    u32 lock_guard = 0U;
    K22LocaleFacetRef *destroy_target;

    crt_proc_005b6e80(&lock_guard, 0);
    if (self->ref_count > 0U && self->ref_count < K22_PHYS_REFCOUNT_PINNED) {
        self->ref_count -= 1U;
    }
    destroy_target = (self->ref_count == 0U) ? self : NULL;
    crt_proc_005b6ea3(&lock_guard);
    return destroy_target;
}

/* Fills K22Vec3d elements in [first, last) with *value. */
void CPhysicsOde_FillVec3DoubleVectorRange(K22Vec3d *first, K22Vec3d *last, const K22Vec3d *value)
{
    for (; first != last; first += 1) {
        *first = *value;
    }
}

/* Copies K22Vec3d elements in [first, last) forward to dst. */
void CPhysicsOde_CopyVec3DoubleVectorForward(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst)
{
    for (; first != last; first += 1) {
        *dst = *first;
        dst += 1;
    }
}

/* Copies K22Vec3d elements in [first, last) backward to storage ending at dst_end. */
void CPhysicsOde_CopyVec3DoubleVectorBackward(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst_end)
{
    while (first != last) {
        last -= 1;
        dst_end -= 1;
        *dst_end = *last;
    }
}

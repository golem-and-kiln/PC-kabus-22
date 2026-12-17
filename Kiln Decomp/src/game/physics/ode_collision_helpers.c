/* Sphere-tree update wrapper, node detachment, collider range cleanup, shape switching, and stream deserialization. */

#include "physics/ode_collision_helpers.h"
#include <stdlib.h>
#include <string.h>

/* Flushes pending sphere-tree recomputations and relinks on the global broadphase tree. */
void CPhysicsOde_ProcessSphereTreeUpdatesWrapper(void)
{
    K22SphereTreeBroadphase *broadphase = (K22SphereTreeBroadphase *)(uintptr_t)g_phys_state_22;
    CPhysicsOde_ProcessPendingSphereTreeUpdates(broadphase);
}

/* Clears queue back-links and detaches a sphere-tree node from its parent. */
void K22_THISCALL CPhysicsOde_DetachSphereTreeNode(K22SphereTreeNode *self)
{
    if (self->fifo_slot != NULL) {
        *self->fifo_slot = NULL;
        self->fifo_slot = NULL;
    }
    if (self->link_slot != NULL) {
        *self->link_slot = NULL;
        self->link_slot = NULL;
    }
    if (self->parent != NULL) {
        CPhysicsOde_RemoveSphereTreeNodeChild(self->parent, self);
    }
    self->parent = NULL;
}

/* Destroys and frees every non-null entity collider in [first, last), returning result_flag. */
u8 CPhysicsOde_DestroyFirstColliderInRange(
    K22OdeCollider **first,
    K22OdeCollider **last,
    u8 result_flag)
{
    K22OdeCollider **cursor;

    for (cursor = first; cursor != last; ++cursor) {
        K22OdeCollider *collider = *cursor;
        if (collider != NULL) {
            CCScriptVM_DestroyEntityColliderAndBroadphaseNode(collider);
            free(collider);
        }
    }
    return result_flag;
}

/* Updates an entity collider's active shape type and reinserts it into the sphere tree. */
void K22_THISCALL CPhysicsOde_SetEntityCollisionShapeType(
    K22OdeCollider *self,
    u32 shape_type)
{
    K22ColliderShapeGeom *primary = (K22ColliderShapeGeom *)self->primary_geom;

    self->shape_type = shape_type;
    primary->lpVtbl->ensure_shape_type(primary, K22_COLLIDER_SHAPE_AABB_TYPE);

    if (shape_type == K22_COLLIDER_SHAPE_AABB_TYPE ||
        shape_type == K22_COLLIDER_SHAPE_SPHERE_TYPE) {
        self->use_primary = 1U;
        CPhysicsOde_ReinsertColliderIntoSphereTree(self);
        return;
    }

    self->use_primary = 0U;
    {
        K22ColliderShapeGeom *secondary = (K22ColliderShapeGeom *)self->secondary_geom;
        secondary->lpVtbl->ensure_shape_type(secondary, shape_type);
    }
    CPhysicsOde_ReinsertColliderIntoSphereTree(self);
}

/* Deserializes collider states from a save stream, matching entries by entity handle index. */
void CPhysicsOde_DeserializeAllEntityCollidersFromStream(const u8 **stream_cursor)
{
    s32 stream_count;
    K22OdeCollider **colliders_begin;
    K22OdeCollider **colliders_end;
    s32 active_count;
    s32 remaining;

    memcpy(&stream_count, *stream_cursor, sizeof(stream_count));
    *stream_cursor += sizeof(stream_count);

    colliders_begin = (K22OdeCollider **)(uintptr_t)g_phys_state_23;
    colliders_end = (K22OdeCollider **)(uintptr_t)g_phys_state_24;
    active_count = (colliders_begin == NULL) ? 0 : (s32)(colliders_end - colliders_begin);

    if (active_count != ((stream_count == 0) ? 1 : 0) && stream_count > 0) {
        remaining = stream_count;
        while (remaining > 0) {
            u32 packed_handle;
            u32 target_index;
            s32 idx;

            memcpy(&packed_handle, *stream_cursor, sizeof(packed_handle));
            target_index = packed_handle & K22_COLLIDER_STREAM_HANDLE_IDX_MASK;

            for (idx = 0; idx < stream_count; ++idx) {
                K22OdeCollider *collider = colliders_begin[idx];
                if (((u32)collider->entity_handle & K22_COLLIDER_STREAM_HANDLE_IDX_MASK) == target_index) {
                    CPhysicsOde_DeserializeEntityColliderFromStream(collider, stream_cursor);
                    break;
                }
            }
            remaining -= 1;
        }
    }
}

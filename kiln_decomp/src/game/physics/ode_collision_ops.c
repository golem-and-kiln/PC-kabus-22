/* ODE collision sphere-tree broadphase operations, collider serialization, and world bounds checks. */

#include "physics/ode_collision_ops.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const K22SphereTreeBroadphaseVtbl s_broadphase_vtable = { 0 };

static K22OdeCollider **get_collider_begin(void)
{
    return (K22OdeCollider **)(uintptr_t)g_phys_state_23;
}

static K22OdeCollisionGeom *select_active_geom(const K22OdeCollider *collider)
{
    return (collider->use_primary == 0U) ? collider->secondary_geom : collider->primary_geom;
}

static void write_stream_bytes(u8 **stream_cursor, const void *src, size_t byte_count)
{
    u8 *cursor = *stream_cursor;

    memcpy(cursor, src, byte_count);
    *stream_cursor = cursor + byte_count;
}

static K22SphereTreeNode **push_sphere_tree_fifo(K22SphereTreeFifo *fifo, K22SphereTreeNode *node)
{
    K22SphereTreeNode **slot = &fifo->entries[fifo->write_idx];

    fifo->count += 1;
    *slot = node;
    fifo->write_idx += 1;
    if (fifo->write_idx == fifo->capacity) {
        fifo->write_idx = 0;
    }
    return slot;
}

static K22SphereTreeFifo *alloc_sphere_tree_fifo(s32 capacity)
{
    K22SphereTreeFifo *fifo = (K22SphereTreeFifo *)crt_operator_new((u32)sizeof(K22SphereTreeFifo));

    if (fifo == NULL) {
        return NULL;
    }
    fifo->count = 0;
    fifo->write_idx = 0;
    fifo->read_idx = 0;
    fifo->capacity = capacity;
    fifo->entries = (K22SphereTreeNode **)crt_operator_new(
        (u32)capacity * (u32)sizeof(K22SphereTreeNode *));
    return fifo;
}

static K22SphereTreeNode *init_broadphase_root_node(
    K22SphereTreeBroadphase *tree,
    f32 radius,
    f32 radius_sq,
    u32 root_flags)
{
    K22SphereTreeNode *root;

    if (tree->pool.free_head == NULL) {
        root = NULL;
    } else {
        CPhysicsOde_AllocSphereTreeLeafNode(&tree->pool);
        root = tree->pool.used_head;
    }

    root->center.x = 0.0f;
    root->center.y = 0.0f;
    root->center.z = 0.0f;
    root->user_data = NULL;
    root->parent = NULL;
    root->next_sibling = NULL;
    root->prev_sibling = NULL;
    root->flags = 0U;
    root->fifo_slot = NULL;
    root->link_slot = NULL;
    root->tree = tree;
    root->radius = radius;
    root->radius_sq = radius_sq;
    root->flags |= root_flags;
    return root;
}

static void sync_trimesh_ode_transform(void *ode_geom)
{
    f64 mat4x4[16];
    const void *rot = mw_proc_005850e0(ode_geom);
    const K22Vec3f *pos = mw_proc_005850d0(ode_geom);

    CPhysicsOde_ConvertOdeTransformToMatrix4x4(pos, rot, mat4x4);
    mw_proc_0058aa20(mw_proc_0058aaa0(ode_geom), 1, mat4x4);
}

/* Serializes the 45-byte physics body/collider state header into the output stream cursor. */
void K22_THISCALL CPhysicsOde_SerializePhysicsColliderState(
    const void *self_ptr,
    u8 **stream_cursor)
{
    const K22OdeCollisionBody *self = (const K22OdeCollisionBody *)self_ptr;

    write_stream_bytes(stream_cursor, &g_phys_state_1, sizeof(g_phys_state_1));
    write_stream_bytes(stream_cursor, &self->object_id, sizeof(self->object_id));
    write_stream_bytes(stream_cursor, &self->collision_group, sizeof(self->collision_group));
    write_stream_bytes(stream_cursor, &self->linear_damping, sizeof(self->linear_damping));
    write_stream_bytes(stream_cursor, &self->angular_damping, sizeof(self->angular_damping));
    write_stream_bytes(stream_cursor, &self->max_linear_speed, sizeof(self->max_linear_speed));
    write_stream_bytes(stream_cursor, &self->max_angular_speed, sizeof(self->max_angular_speed));
    write_stream_bytes(stream_cursor, &self->restitution, sizeof(self->restitution));
    write_stream_bytes(stream_cursor, &self->is_active, sizeof(self->is_active));
    write_stream_bytes(stream_cursor, &self->friction, sizeof(self->friction));
    write_stream_bytes(stream_cursor, &self->flags_2c, sizeof(self->flags_2c));
    write_stream_bytes(stream_cursor, &self->entity_id, sizeof(self->entity_id));
}

/* Scalar deleting destructor for collision mesh shape objects. */
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_CollisionMeshShape(
    K22OdeCollisionBody *self,
    u8 delete_flags)
{
    CPhysicsOde_DestroyCollisionMeshShape(self);
    if ((delete_flags & K22_COLLISION_DTOR_FREE_BIT) != 0U) {
        free(self);
    }
    return self;
}

/* Recursively detaches and frees a sphere-tree node and any linked sub-hierarchy. */
void K22_THISCALL CPhysicsOde_PurgeSphereTreeNodeHierarchy(
    K22SphereTreeBroadphase *self,
    K22SphereTreeNode *node)
{
    u32 flags = node->flags;

    if ((flags & K22_SPHERE_NODE_FLAG_ROOT_LOCK) == 0U) {
        if ((flags & K22_SPHERE_NODE_FLAG_INTERNAL) != 0U &&
            (flags & K22_SPHERE_NODE_FLAG_LEAF_LINK) != 0U) {
            CPhysicsOde_PurgeSphereTreeNodeHierarchy(self, (K22SphereTreeNode *)node->user_data);
        }
        CPhysicsOde_DetachSphereTreeNode(node);
        CPhysicsOde_FreeSphereTreeNode(&self->pool, node);
    }
}

/* Applies a non-zero world-space force vector to the body's underlying ODE body. */
void K22_THISCALL CPhysicsOde_TransformCollisionShapeExtents(
    K22OdeCollisionBody *self,
    const K22Vec3f *force)
{
    if (!CMath_IsVectorNearlyZero(force)) {
        void *ode_body = self->lpVtbl->get_ode_body_88(self);
        mw_proc_00583bb0(ode_body, force->x, force->y, force->z);
    }
}

/* Computes the total serialized byte size of all active colliders plus the 4-byte count. */
s32 CPhysicsOde_GetTotalCollidersSerializedSize(void)
{
    s32 total_bytes = (s32)sizeof(u32);
    u32 i;

    for (i = 0U; g_phys_state_23 != 0U; i += 1U) {
        u32 collider_count = (u32)CPhysicsOde_GetActiveColliderCount();

        if (i >= collider_count) {
            break;
        }
        (void)get_collider_begin()[i];
        total_bytes += CPhysicsOde_GetColliderHeaderConstant21();
    }
    return total_bytes;
}

/* Applies a non-zero world-space force at a given world position on the ODE body. */
void K22_THISCALL CPhysicsOde_PhysicsSetBoundingBox(
    K22OdeCollisionBody *self,
    const K22Vec3f *force,
    const K22Vec3f *world_pos)
{
    if (!CMath_IsVectorNearlyZero(force)) {
        void *ode_body = self->lpVtbl->get_ode_body_88(self);
        mw_proc_00583c30(
            ode_body,
            force->x,
            force->y,
            force->z,
            world_pos->x,
            world_pos->y,
            world_pos->z);
    }
}

/* Serializes the active collider count followed by each collider's 21-byte header record. */
void CPhysicsOde_SerializeAllEntityCollidersToStream(u8 **stream_cursor)
{
    s32 collider_count = CPhysicsOde_GetActiveColliderCount();
    s32 i;

    write_stream_bytes(stream_cursor, &collider_count, sizeof(collider_count));
    for (i = 0; i < collider_count; i += 1) {
        CPhysicsOde_SerializeEntityColliderToStream(get_collider_begin()[i], stream_cursor);
    }
}

/* Links a node under the primary or secondary sphere-tree root and queues it in fifo_a. */
void K22_THISCALL CPhysicsOde_EnqueueSphereTreeNodeForUpdate(
    K22SphereTreeBroadphase *self,
    K22SphereTreeNode *node)
{
    K22SphereTreeNode *parent = ((node->flags & K22_SPHERE_NODE_FLAG_PRIMARY) != 0U)
        ? self->root_primary
        : self->root_secondary;

    AcknexApi_SphereTreeAddChildNode(parent, node);
    node->flags |= K22_SPHERE_NODE_FLAG_IN_LINK_FIFO;
    node->link_slot = push_sphere_tree_fifo(self->fifo_a, node);
}

/* Unregisters and frees both the rigid body and collider associated with an entity. */
void CPhysicsOde_UnregisterPhysicsEntityCollider(AcknexTypesENTITY *entity)
{
    if (*g_ack_enable_polycollision != 0) {
        OdeCollisionCoreK22CollidableEntity *coll_ent = (OdeCollisionCoreK22CollidableEntity *)entity;
        K22OdeCollider *removed;

        if (coll_ent->phys_body_id != 0U) {
            CPhysicsOde_UnregisterEntityRigidBody(entity);
            coll_ent->phys_body_id = 0U;
        }

        removed = CPhysicsOde_UnregisterEntityCollider(coll_ent);
        if (removed != NULL) {
            CCScriptVM_DestroyEntityColliderAndBroadphaseNode(removed);
            free(removed);
        }
        coll_ent->collider_id = 0U;
    }
}

/* Creates an ODE body in the dynamics world, binds user data, and attaches the entity collider geom. */
void K22_THISCALL CPhysicsOde_CreateOdeBodyAndAttachGeom(K22OdeCollisionBody *self)
{
    void *ode_world = CPhysicsOde_GetPhysicsWorldStateField();
    void *ode_body = mw_proc_00584bf0(ode_world);

    self->ode_body = ode_body;
    if (self->lpVtbl->get_ode_body_88(self) != NULL) {
        const K22OdeCollider *collider;
        K22OdeCollisionGeom *geom;

        mw_proc_00585040(self->lpVtbl->get_ode_body_88(self), self);
        collider = CPhysicsOde_FindColliderByEntityId(self->entity_id);
        geom = select_active_geom(collider);
        CCollisionBsp_SyncColliderBodyAndCollisionCategory(geom, self);
    }
}

/* Unlinks a child sphere-tree node and purges its parent if the parent becomes an empty internal node. */
void K22_THISCALL CPhysicsOde_RemoveSphereTreeNodeChild(
    K22SphereTreeNode *self,
    K22SphereTreeNode *child)
{
    K22SphereTreeNode *prev = child->prev_sibling;
    K22SphereTreeNode *next = child->next_sibling;

    if (prev == NULL) {
        self->children = next;
        if (next != NULL) {
            next->prev_sibling = NULL;
        }
    } else {
        prev->next_sibling = next;
        if (next != NULL) {
            next->prev_sibling = prev;
        }
    }

    self->child_count -= 1;
    if (self->child_count == 0 &&
        (self->flags & K22_SPHERE_NODE_FLAG_INTERNAL) != 0U &&
        (self->flags & K22_SPHERE_NODE_FLAG_ROOT_LOCK) == 0U) {
        K22SphereTreeBroadphase *tree = (K22SphereTreeBroadphase *)self->tree;

        if ((self->flags & K22_SPHERE_NODE_FLAG_LEAF_LINK) != 0U) {
            CPhysicsOde_PurgeSphereTreeNodeHierarchy(tree, (K22SphereTreeNode *)self->user_data);
        }
        CPhysicsOde_DetachSphereTreeNode(self);
        CPhysicsOde_FreeSphereTreeNode(&tree->pool, self);
    }
}

/* Queues a non-empty sphere-tree node into fifo_b for bounding-sphere recomputation, or purges empty nodes. */
void K22_THISCALL CPhysicsOde_QueueSphereTreeNodeUpdate(
    K22SphereTreeBroadphase *self,
    K22SphereTreeNode *node)
{
    u32 flags = node->flags;

    if ((flags & K22_SPHERE_NODE_FLAG_IN_UPDATE_FIFO) != 0U) {
        return;
    }

    if (node->child_count != 0) {
        node->flags = flags | K22_SPHERE_NODE_FLAG_IN_UPDATE_FIFO;
        node->fifo_slot = push_sphere_tree_fifo(self->fifo_b, node);
        return;
    }

    if ((flags & K22_SPHERE_NODE_FLAG_ROOT_LOCK) == 0U) {
        if ((flags & K22_SPHERE_NODE_FLAG_INTERNAL) != 0U &&
            (flags & K22_SPHERE_NODE_FLAG_LEAF_LINK) != 0U) {
            CPhysicsOde_PurgeSphereTreeNodeHierarchy(self, (K22SphereTreeNode *)node->user_data);
        }
        CPhysicsOde_DetachSphereTreeNode(node);
        CPhysicsOde_FreeSphereTreeNode(&self->pool, node);
    }
}

/* Serializes the physics collider state, inertia vector, and ODE body binary state to stream_cursor. */
void K22_THISCALL CPhysicsOde_SerializePhysicsBodyAndGeomToBuffer(
    const K22OdeCollisionBody *self,
    u8 **stream_cursor)
{
    s32 inertia_count;
    s32 i;
    const void *ode_body;
    s32 ode_bytes;

    CPhysicsOde_SerializePhysicsColliderState(self, stream_cursor);

    if (self->inertia_begin == NULL) {
        inertia_count = 0;
    } else {
        inertia_count = (s32)(self->inertia_end - self->inertia_begin);
    }

    write_stream_bytes(stream_cursor, &inertia_count, sizeof(inertia_count));
    for (i = 0; i < inertia_count; i += 1) {
        write_stream_bytes(stream_cursor, &self->inertia_begin[i], sizeof(u32));
    }

    ode_body = self->lpVtbl->get_ode_body_84(self);
    mw_proc_00584390(ode_body, *stream_cursor);
    ode_bytes = mw_proc_00584380(self->lpVtbl->get_ode_body_84(self));
    *stream_cursor += ode_bytes;
}

/* Recursively tests a sphere query against the broadphase hierarchy and invokes callback on leaves. */
void K22_THISCALL CPhysicsOde_QuerySphereTreeRecursive(
    K22SphereTreeNode *self,
    const K22Vec3f *query_center,
    f32 query_radius,
    K22SphereTreeBroadphase *callback,
    s32 check_bounds)
{
    s32 local_check = check_bounds;

    if (local_check == 1) {
        K22Vec3f diff;
        f32 dist;

        diff.x = query_center->x - self->center.x;
        diff.y = query_center->y - self->center.y;
        diff.z = query_center->z - self->center.z;
        dist = AcknexApi_Vector3Length(&diff);
        if (dist - query_radius > self->radius) {
            return;
        }
        if (self->radius + dist < query_radius) {
            local_check = 0;
        }
    }

    if ((self->flags & K22_SPHERE_NODE_FLAG_INTERNAL) == 0U) {
        callback->lpVtbl->on_query_hit(callback, query_center, query_radius, self, local_check);
    } else {
        K22SphereTreeNode *child = self->children;

        while (child != NULL) {
            K22SphereTreeNode *sibling = child->next_sibling;

            CPhysicsOde_QuerySphereTreeRecursive(child, query_center, query_radius, callback, local_check);
            child = sibling;
        }
    }
}

/* Syncs entity collider ODE geometry transforms, broadphase sphere position, and trimesh matrices. */
void K22_THISCALL CPhysicsOde_SyncEntityCollisionGeomTransforms(
    K22OdeCollider *self,
    u32 sync_pos,
    u32 sync_rot)
{
    K22OdeCollisionGeom *primary = self->primary_geom;
    K22Vec3f pos_buf;
    K22OdeCollisionGeom *alt_geom;

    primary->lpVtbl->sync_ode_transform(primary, sync_pos, sync_rot);
    CPhysicsOde_UpdateSphereTreeNodePosition(
        self->broadphase_node,
        primary->lpVtbl->get_position(primary, &pos_buf));

    if (primary->lpVtbl->is_terrain_grid(primary) == 0U) {
        void *ode_geom = primary->lpVtbl->get_ode_geom(primary);
        sync_trimesh_ode_transform(ode_geom);
    } else {
        K22OdeCollisionGeom *terrain = self->primary_geom;
        s32 cell_idx = 0;

        for (;;) {
            s32 cell_count = (terrain->cell_geoms_begin == NULL)
                ? 0
                : (s32)(terrain->cell_geoms_end - terrain->cell_geoms_begin);
            void *cell_ode_geom;

            if (cell_idx >= cell_count) {
                break;
            }
            cell_ode_geom = CCollisionBsp_GetColliderByIndex(terrain, cell_idx);
            sync_trimesh_ode_transform(cell_ode_geom);
            cell_idx += 1;
        }
    }

    alt_geom = select_active_geom(self);
    if (alt_geom != self->primary_geom) {
        alt_geom->lpVtbl->sync_ode_transform(alt_geom, sync_pos, sync_rot);
    }
}

/* Validates that a body's position is finite and inside world BSP bounds, zeroing velocities if outside. */
u8 K22_THISCALL CPhysicsOde_ClampPhysicsBodyWithinWorldBounds(
    K22OdeCollisionBody *self,
    u8 sync_flag)
{
    K22OdeCollider *collider = CPhysicsOde_FindColliderByEntityId(self->entity_id);
    K22OdeCollisionGeom *geom = select_active_geom(collider);
    K22Vec3f geom_pos;
    f32 radius;
    K22Aabb world_bbox;
    K22Vec3f zero_vel;

    geom->lpVtbl->get_position(geom, &geom_pos);
    radius = geom->lpVtbl->get_bounding_radius(geom);

    world_bbox.min.x = K22_PHYS_WORLD_BBOX_INIT_POS;
    world_bbox.min.y = K22_PHYS_WORLD_BBOX_INIT_POS;
    world_bbox.min.z = K22_PHYS_WORLD_BBOX_INIT_POS;
    world_bbox.max.x = K22_PHYS_WORLD_BBOX_INIT_NEG;
    world_bbox.max.y = K22_PHYS_WORLD_BBOX_INIT_NEG;
    world_bbox.max.z = K22_PHYS_WORLD_BBOX_INIT_NEG;
    CCollisionBsp_GetWorldBspBoundingBox(&world_bbox);

    if (isfinite((f64)geom_pos.x) && isfinite((f64)geom_pos.y) && isfinite((f64)geom_pos.z) &&
        geom_pos.x >= world_bbox.min.x - radius && geom_pos.x <= world_bbox.max.x + radius &&
        geom_pos.y >= world_bbox.min.y - radius && geom_pos.y <= world_bbox.max.y + radius &&
        geom_pos.z >= world_bbox.min.z - radius && geom_pos.z <= world_bbox.max.z + radius) {
        CPhysicsOde_DispatchRigidBodyAction14(
            CPhysicsOde_FindColliderByEntityId(self->entity_id),
            sync_flag);
        return 1U;
    }

    zero_vel.x = 0.0f;
    zero_vel.y = 0.0f;
    zero_vel.z = 0.0f;
    self->lpVtbl->set_linear_vel(self, &zero_vel);

    zero_vel.x = 0.0f;
    zero_vel.y = 0.0f;
    zero_vel.z = 0.0f;
    self->lpVtbl->set_angular_vel(self, &zero_vel);
    return 0U;
}

/* Recomputes an internal sphere-tree node's centroid and bounding radius over its children. */
u8 K22_THISCALL CPhysicsOde_RecomputeBoundingSphereCenterAndRadius(
    K22SphereTreeNode *self,
    f32 margin)
{
    K22SphereTreeNode *child = self->children;
    K22Vec3f sum;
    s32 count;
    K22SphereTreeNode *cursor;
    K22Vec3f old_center;
    f32 inv_count;
    f32 max_extent;

    if (child == NULL) {
        return 1U;
    }

    if ((self->flags & K22_SPHERE_NODE_FLAG_ROOT_LOCK) == 0U) {
        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 0.0f;
        count = 0;
        cursor = child;
        do {
            K22SphereTreeNode *sibling = cursor->next_sibling;

            count += 1;
            sum.x += cursor->center.x;
            sum.y += cursor->center.y;
            sum.z += cursor->center.z;
            cursor = sibling;
        } while (cursor != NULL);

        if (count != 0) {
            old_center = self->center;
            inv_count = 1.0f / (f32)count;
            self->center.x = sum.x * inv_count;
            self->center.y = sum.y * inv_count;
            self->center.z = sum.z * inv_count;
            max_extent = 0.0f;

            do {
                f32 delta_x = self->center.x - child->center.x;
                f32 delta_y = self->center.y - child->center.y;
                f32 delta_z = self->center.z - child->center.z;
                f32 dist = sqrtf(delta_x * delta_x + delta_y * delta_y + delta_z * delta_z);
                f32 extent = child->radius + dist;
                K22SphereTreeNode *sibling = child->next_sibling;

                if (max_extent < extent) {
                    max_extent = extent;
                    if (!(max_extent + margin < self->radius)) {
                        self->center = old_center;
                        self->flags &= ~K22_SPHERE_NODE_FLAG_IN_UPDATE_FIFO;
                        return 0U;
                    }
                }
                child = sibling;
            } while (child != NULL);

            max_extent += margin;
            self->radius = max_extent;
            self->radius_sq = max_extent * max_extent;

            for (cursor = self->children; cursor != NULL; cursor = cursor->next_sibling) {
                CPhysicsOde_ComputeSphereExpansionMetric(cursor, self);
            }
        }

        self->flags &= ~K22_SPHERE_NODE_FLAG_IN_UPDATE_FIFO;
    }

    return 0U;
}

/* Initializes the sphere-tree broadphase accelerator, FIFOs, node pool, and primary/secondary roots. */
K22SphereTreeBroadphase *K22_THISCALL CPhysicsOde_InitSphereTreeBroadphase(
    K22SphereTreeBroadphase *self,
    s32 max_leaf_nodes,
    u32 config_a,
    u32 config_b,
    u32 config_c)
{
    s32 pool_capacity = max_leaf_nodes * K22_SPHERE_TREE_POOL_MULTIPLIER;

    self->lpVtbl = &s_broadphase_vtable;
    self->pool.used_head = NULL;
    self->pool.free_head = NULL;
    self->pool.nodes = NULL;
    self->pool.cursor_node = NULL;
    self->pool.free_count = 0;
    self->pool.used_count = 0;
    self->config_a = config_a;
    self->config_b = config_b;
    self->config_c = config_c;

    self->fifo_a = alloc_sphere_tree_fifo(pool_capacity);
    self->fifo_b = alloc_sphere_tree_fifo(pool_capacity);
    CPhysicsOde_FreeSphereTreeNodeBuffer(&self->pool, pool_capacity);

    self->root_primary = init_broadphase_root_node(
        self,
        K22_SPHERE_TREE_PRIMARY_RADIUS,
        K22_SPHERE_TREE_PRIMARY_RADIUS_SQ,
        K22_SPHERE_NODE_PRIMARY_ROOT_FLAGS);
    self->root_secondary = init_broadphase_root_node(
        self,
        K22_SPHERE_TREE_SECONDARY_RADIUS,
        K22_SPHERE_TREE_SECONDARY_RADIUS_SQ,
        K22_SPHERE_NODE_SECONDARY_ROOT_FLAGS);

    return self;
}

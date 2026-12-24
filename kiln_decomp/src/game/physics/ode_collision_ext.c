/* Broadphase sphere-tree node insertion/updates, collider lifecycle, vector ops, and ODE pair collision handlers. */

#include "physics/ode_collision_ext.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const void *const s_collider_length_error_vtable[2] = {
    (const void *)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static const void *const s_collider_length_error_throw_info[4] = {
    NULL,
    (const void *)CRT_FreeStdStringStorage,
    NULL,
    NULL
};

static f32 read_broadphase_f32(u32 raw_bits)
{
    f32 result;

    memcpy(&result, &raw_bits, sizeof(result));
    return result;
}

static void clear_sphere_node_queue_and_parent(K22SphereTreeNode *node)
{
    if (node->fifo_slot != NULL) {
        *node->fifo_slot = NULL;
        node->fifo_slot = NULL;
    }
    if (node->link_slot != NULL) {
        *node->link_slot = NULL;
        node->link_slot = NULL;
    }
    if (node->parent != NULL) {
        CPhysicsOde_RemoveSphereTreeNodeChild(node->parent, node);
    }
    node->parent = NULL;
}

static K22SphereTreeNode *pop_nonnull_fifo_entry(K22SphereTreeFifo *fifo)
{
    while (fifo->write_idx != fifo->read_idx) {
        K22SphereTreeNode *node;
        s32 next_idx;

        fifo->count -= 1;
        node = fifo->entries[fifo->read_idx];
        next_idx = fifo->read_idx + 1;
        fifo->read_idx = (next_idx == fifo->capacity) ? 0 : next_idx;
        if (node != NULL) {
            return node;
        }
    }
    return NULL;
}

static K22ExtEntityView *resolve_collider_entity(K22OdeCollider *collider)
{
    if (collider->entity == NULL) {
        collider->entity = CWorldEntityMgr_ResolveEntityHandle(collider->entity_handle);
    }
    return (K22ExtEntityView *)collider->entity;
}

static K22ExtGeomProxy *select_active_collider_geom(const K22OdeCollider *collider)
{
    return (K22ExtGeomProxy *)(collider->use_primary ? collider->primary_geom : collider->secondary_geom);
}

static void write_ack_target_pos(const K22Vec3f *pos)
{
    g_ack_target[0] = (var)(s32)(pos->x * ACKNEX_FIXED_SCALE_F);
    g_ack_target[1] = (var)(s32)(pos->y * ACKNEX_FIXED_SCALE_F);
    g_ack_target[2] = (var)(s32)(pos->z * ACKNEX_FIXED_SCALE_F);
}

static void write_ack_normal_vec(const K22Vec3f *normal)
{
    g_ack_normal[0] = (var)(s32)(normal->x * ACKNEX_FIXED_SCALE_F);
    g_ack_normal[1] = (var)(s32)(normal->y * ACKNEX_FIXED_SCALE_F);
    g_ack_normal[2] = (var)(s32)(normal->z * ACKNEX_FIXED_SCALE_F);
}

static void destroy_collider_geoms(K22OdeCollider *collider)
{
    if (collider->primary_geom != NULL) {
        K22ExtGeomProxy *primary = (K22ExtGeomProxy *)collider->primary_geom;
        primary->lpVtbl->scalar_dtor(primary, K22_COLLIDER_DTOR_FREE_FLAG);
    }
    if (collider->secondary_geom != NULL) {
        K22ExtGeomProxy *secondary = (K22ExtGeomProxy *)collider->secondary_geom;
        secondary->lpVtbl->scalar_dtor(secondary, K22_COLLIDER_DTOR_FREE_FLAG);
    }
}

static void apply_collider_shape_selection(K22OdeCollider *collider, u32 shape_type)
{
    K22ExtGeomProxy *primary = (K22ExtGeomProxy *)collider->primary_geom;

    primary->lpVtbl->ensure_shape_type(primary, K22_COLLIDER_SHAPE_AABB);
    if (shape_type == K22_COLLIDER_SHAPE_AABB || shape_type == K22_COLLIDER_SHAPE_SPHERE) {
        collider->use_primary = 1U;
        return;
    }

    collider->use_primary = 0U;
    {
        K22ExtGeomProxy *secondary = (K22ExtGeomProxy *)collider->secondary_geom;
        secondary->lpVtbl->ensure_shape_type(secondary, shape_type);
    }
}

static f32 vec3_length_sq(const K22Vec3f *vec)
{
    return vec->x * vec->x + vec->y * vec->y + vec->z * vec->z;
}

/* Sets the broadphase query callback context and begins recursive sphere-tree traversal at the primary root. */
void K22_THISCALL CPhysicsOde_BuildSphereTreeRoot(
    K22SphereTreeBroadphase *self,
    const K22Vec3f *query_center,
    f32 query_radius,
    void *callback_ctx)
{
    self->query_callback_ctx = callback_ctx;
    CPhysicsOde_QuerySphereTreeRecursive(
        self->root_primary,
        query_center,
        query_radius,
        (K22SphereTreeBroadphase *)callback_ctx,
        1);
}

/* Allocates a sphere-tree node from the broadphase pool, initializes it, and queues it for insertion. */
K22SphereTreeNode *K22_THISCALL CPhysicsOde_AllocSphereTreeInternalNode(
    K22SphereTreeBroadphase *self,
    const K22Vec3f *center,
    f32 radius,
    void *user_data,
    u8 flags)
{
    K22SphereTreeNode *node = self->pool.free_head;
    K22SphereTreeNode *prev_used;

    if (node == NULL) {
        return NULL;
    }

    self->pool.free_head = node->pool_next;
    prev_used = self->pool.used_head;
    self->pool.used_head = node;
    if (prev_used != NULL) {
        prev_used->pool_prev = node;
    }
    self->pool.used_head->pool_next = prev_used;
    self->pool.used_head->pool_prev = NULL;
    self->pool.used_count += 1;
    self->pool.free_count -= 1;

    CPhysicsOde_InitializeSphereTreeNode(node, self, center, radius, user_data);
    if ((flags & K22_SPHERE_NODE_FLAG_PRIMARY) != 0U) {
        node->flags |= K22_SPHERE_NODE_FLAG_PRIMARY;
    } else {
        node->flags |= K22_SPHERE_NODE_FLAG_LEAF_LINK;
    }
    CPhysicsOde_EnqueueSphereTreeNodeForUpdate(self, node);
    return node;
}

/* Updates a sphere-tree node's position and schedules relinking if it moved past its binding radius. */
void K22_THISCALL CPhysicsOde_UpdateSphereTreeNodePosition(
    K22SphereTreeNode *node,
    const K22Vec3f *new_pos)
{
    K22SphereTreeNode *parent = node->parent;

    node->center = *new_pos;
    if (parent != NULL && (node->flags & K22_SPHERE_NODE_FLAG_IN_LINK_FIFO) == 0U) {
        f32 delta_x = node->center.x - parent->center.x;
        f32 delta_y = node->center.y - parent->center.y;
        f32 delta_z = node->center.z - parent->center.z;
        f32 dist_sq = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;

        if (node->binding_dist <= dist_sq) {
            K22SphereTreeBroadphase *tree = (K22SphereTreeBroadphase *)node->tree;

            if ((parent->flags & K22_SPHERE_NODE_FLAG_IN_UPDATE_FIFO) == 0U) {
                CPhysicsOde_QueueSphereTreeNodeUpdate(tree, parent);
            }
            CPhysicsOde_DetachSphereTreeNode(node);
            CPhysicsOde_EnqueueSphereTreeNodeForUpdate(tree, node);
        }
    }
}

/* Updates a sphere-tree node's position and radius, updating its parent or scheduling a relink. */
void K22_THISCALL CPhysicsOde_UpdateSphereTreeNodePositionAndRadius(
    K22SphereTreeNode *node,
    const K22Vec3f *new_pos,
    f32 new_radius)
{
    K22SphereTreeNode *parent = node->parent;

    node->center = *new_pos;
    if (parent != NULL && (node->flags & K22_SPHERE_NODE_FLAG_IN_LINK_FIFO) == 0U) {
        K22SphereTreeBroadphase *tree = (K22SphereTreeBroadphase *)node->tree;
        f32 delta_x;
        f32 delta_y;
        f32 delta_z;
        f32 dist_sq;

        if (new_radius != node->radius) {
            node->radius = new_radius;
            node->radius_sq = new_radius * new_radius;
            CPhysicsOde_ComputeSphereExpansionMetric(node, parent);
        }

        parent = node->parent;
        delta_x = node->center.x - parent->center.x;
        delta_y = node->center.y - parent->center.y;
        delta_z = node->center.z - parent->center.z;
        dist_sq = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;

        if (node->binding_dist <= dist_sq) {
            if ((parent->flags & K22_SPHERE_NODE_FLAG_IN_UPDATE_FIFO) == 0U) {
                CPhysicsOde_QueueSphereTreeNodeUpdate(tree, parent);
            }
            CPhysicsOde_DetachSphereTreeNode(node);
            CPhysicsOde_EnqueueSphereTreeNodeForUpdate(tree, node);
            return;
        }

        if ((parent->flags & K22_SPHERE_NODE_FLAG_IN_UPDATE_FIFO) == 0U) {
            CPhysicsOde_QueueSphereTreeNodeUpdate(tree, parent);
        }
    }
}

/* Drains the broadphase recompute and relink FIFOs, updating super-spheres and freeing dead groups. */
void K22_THISCALL CPhysicsOde_ProcessPendingSphereTreeUpdates(K22SphereTreeBroadphase *self)
{
    s32 recompute_count = self->fifo_b->count;
    s32 relink_count;
    s32 idx;
    f32 margin = read_broadphase_f32(self->config_c);

    for (idx = 0; idx < recompute_count; ++idx) {
        K22SphereTreeNode *node = pop_nonnull_fifo_entry(self->fifo_b);

        if (node == NULL) {
            break;
        }

        node->fifo_slot = NULL;
        if (CPhysicsOde_RecomputeBoundingSphereCenterAndRadius(node, margin) != 0U &&
            (node->flags & K22_SPHERE_NODE_FLAG_ROOT_LOCK) == 0U) {
            if ((node->flags & K22_SPHERE_NODE_FLAG_INTERNAL) != 0U &&
                (node->flags & K22_SPHERE_NODE_FLAG_LEAF_LINK) != 0U) {
                CPhysicsOde_PurgeSphereTreeNodeHierarchy(self, (K22SphereTreeNode *)node->user_data);
            }
            clear_sphere_node_queue_and_parent(node);
            CPhysicsOde_FreeSphereTreeNode(&self->pool, node);
        }
    }

    relink_count = self->fifo_a->count;
    for (idx = 0; idx < relink_count; ++idx) {
        K22SphereTreeNode *node = pop_nonnull_fifo_entry(self->fifo_a);
        K22SphereTreeNode *target_root;
        f32 leaf_margin;

        if (node == NULL) {
            return;
        }

        node->link_slot = NULL;
        if ((node->flags & K22_SPHERE_NODE_FLAG_PRIMARY) != 0U) {
            target_root = self->root_primary;
            leaf_margin = read_broadphase_f32(self->config_a);
        } else {
            target_root = self->root_secondary;
            leaf_margin = read_broadphase_f32(self->config_b);
        }
        CPhysicsOde_InsertOrRelinkSphereTreeNode(self, node, target_root, leaf_margin);
    }
}

/* Purges a collider's existing sphere-tree node and reinserts it using its primary geom bounds. */
void K22_THISCALL CPhysicsOde_ReinsertColliderIntoSphereTree(K22OdeCollider *self)
{
    K22SphereTreeBroadphase *broadphase;
    K22ExtGeomProxy *primary;
    K22Vec3f center;
    f32 radius;

    if (self->broadphase_node != NULL) {
        broadphase = (K22SphereTreeBroadphase *)CPhysicsOde_GetGlobalPhysicsWorldHandle();
        CPhysicsOde_PurgeSphereTreeNodeHierarchy(broadphase, self->broadphase_node);
    }

    self->broadphase_node = NULL;
    primary = (K22ExtGeomProxy *)self->primary_geom;
    radius = primary->lpVtbl->get_bounding_radius(primary);
    primary->lpVtbl->get_position(primary, &center);

    broadphase = (K22SphereTreeBroadphase *)CPhysicsOde_GetGlobalPhysicsWorldHandle();
    self->broadphase_node = CPhysicsOde_AllocSphereTreeInternalNode(broadphase, &center, radius, self, 4U);
    broadphase = (K22SphereTreeBroadphase *)CPhysicsOde_GetGlobalPhysicsWorldHandle();
    CPhysicsOde_ProcessPendingSphereTreeUpdates(broadphase);
}

/* Constructs the primary and secondary collision shape proxies for an entity collider. */
void K22_THISCALL CPhysicsOde_CreateEntityCollisionShapeProxies(
    K22OdeCollider *self,
    K22ExtEntityView *entity,
    u32 frame_index)
{
    u32 shape_kind = entity->asset->flags & K22_COLLIDER_ASSET_SHAPE_MASK;
    void *primary_mem;
    void *secondary_mem;
    K22ExtGeomProxy *primary;
    K22ExtGeomProxy *secondary;

    self->entity_handle = entity->base.link.index;
    entity->collider_id = self->entity_id;
    self->shape_param = frame_index;

    switch (shape_kind) {
    case K22_COLLIDER_ASSET_SHAPE_BOX:
        primary_mem = crt_operator_new(K22_COLLIDER_PROXY_BOX_SIZE);
        self->primary_geom = (primary_mem == NULL)
            ? NULL
            : (K22OdeCollisionGeom *)Acknex_ConstructBoxCollisionProxy(primary_mem, self);
        secondary_mem = crt_operator_new(K22_COLLIDER_PROXY_BOX_SIZE);
        self->secondary_geom = (secondary_mem == NULL)
            ? NULL
            : (K22OdeCollisionGeom *)Acknex_ConstructBoxCollisionProxy(secondary_mem, self);
        break;

    case K22_COLLIDER_ASSET_SHAPE_SPHERE:
        primary_mem = crt_operator_new(K22_COLLIDER_PROXY_SPHERE_SIZE);
        self->primary_geom = (primary_mem == NULL)
            ? NULL
            : (K22OdeCollisionGeom *)CCollisionBsp_ConstructSphereCollisionProxy(primary_mem, self);
        secondary_mem = crt_operator_new(K22_COLLIDER_PROXY_SPHERE_SIZE);
        self->secondary_geom = (secondary_mem == NULL)
            ? NULL
            : (K22OdeCollisionGeom *)CCollisionBsp_ConstructSphereCollisionProxy(secondary_mem, self);
        break;

    case K22_COLLIDER_ASSET_SHAPE_AABB:
        primary_mem = crt_operator_new(K22_COLLIDER_PROXY_AABB_SIZE);
        self->primary_geom = (primary_mem == NULL)
            ? NULL
            : (K22OdeCollisionGeom *)Acknex_InitCollisionAABBProxy(primary_mem, self);
        secondary_mem = crt_operator_new(K22_COLLIDER_PROXY_AABB_SIZE);
        self->secondary_geom = (secondary_mem == NULL)
            ? NULL
            : (K22OdeCollisionGeom *)Acknex_InitCollisionAABBProxy(secondary_mem, self);
        break;

    case K22_COLLIDER_ASSET_SHAPE_COMPOUND:
        primary_mem = crt_operator_new(K22_COLLIDER_PROXY_COMPOUND_SIZE);
        self->primary_geom = (primary_mem == NULL)
            ? NULL
            : (K22OdeCollisionGeom *)Acknex_InitCompoundCollisionShapeProxy(primary_mem, self);
        secondary_mem = crt_operator_new(K22_COLLIDER_PROXY_COMPOUND_SIZE);
        self->secondary_geom = (secondary_mem == NULL)
            ? NULL
            : (K22OdeCollisionGeom *)Acknex_InitCompoundCollisionShapeProxy(secondary_mem, self);
        break;

    default:
        return;
    }

    primary = (K22ExtGeomProxy *)self->primary_geom;
    secondary = (K22ExtGeomProxy *)self->secondary_geom;
    primary->lpVtbl->set_frame_index(primary, frame_index);
    secondary->lpVtbl->set_frame_index(secondary, frame_index);
}

/* Inserts or relinks a node under an enclosing or minimally expanding super-sphere in root. */
void K22_THISCALL CPhysicsOde_InsertOrRelinkSphereTreeNode(
    K22SphereTreeBroadphase *self,
    K22SphereTreeNode *node,
    K22SphereTreeNode *root,
    f32 max_radius)
{
    K22SphereTreeNode *child = root->children;
    K22SphereTreeNode *best_inside = NULL;
    K22SphereTreeNode *best_expand = NULL;
    f32 best_inside_dist_sq = K22_SPHERE_TREE_BEST_DIST_INIT;
    f32 best_expand_delta = K22_SPHERE_TREE_BEST_DIST_INIT;
    f32 margin = read_broadphase_f32(self->config_c);

    while (child != NULL) {
        K22SphereTreeNode *next_sibling = child->next_sibling;

        if ((child->flags & K22_SPHERE_NODE_FLAG_INTERNAL) != 0U &&
            (child->flags & K22_SPHERE_NODE_FLAG_ROOT_LOCK) == 0U &&
            child->child_count != 0) {
            f32 delta_x = node->center.x - child->center.x;
            f32 delta_y = node->center.y - child->center.y;
            f32 delta_z = node->center.z - child->center.z;
            f32 dist_sq = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;

            if (best_inside != NULL) {
                if (dist_sq < best_inside_dist_sq) {
                    f32 combined_dist = sqrtf(dist_sq) + node->radius;
                    if (combined_dist < child->radius) {
                        best_inside = child;
                        best_inside_dist_sq = dist_sq;
                    }
                }
            } else {
                f32 expand_delta = (sqrtf(dist_sq) + node->radius) - child->radius;
                if (expand_delta < best_expand_delta) {
                    if (expand_delta < 0.0f) {
                        best_inside = child;
                        best_inside_dist_sq = dist_sq;
                    } else {
                        best_expand_delta = expand_delta;
                        best_expand = child;
                    }
                }
            }
        }
        child = next_sibling;
    }

    if (best_inside != NULL) {
        clear_sphere_node_queue_and_parent(node);
        AcknexApi_SphereTreeAddChildNode(best_inside, node);
        CPhysicsOde_ComputeSphereExpansionMetric(node, best_inside);
        CPhysicsOde_RecomputeBoundingSphereCenterAndRadius(best_inside, margin);
        if ((best_inside->flags & K22_SPHERE_NODE_FLAG_LEAF_LINK) != 0U) {
            CPhysicsOde_UpdateSphereTreeNodePositionAndRadius(
                (K22SphereTreeNode *)best_inside->user_data,
                &best_inside->center,
                best_inside->radius);
        }
        node->flags &= K22_SPHERE_TREE_CLEAR_LINK_FIFO_MASK;
        return;
    }

    if (best_expand != NULL) {
        f32 new_radius = best_expand->radius + best_expand_delta + margin;
        if (new_radius < max_radius) {
            CPhysicsOde_DetachSphereTreeNode(node);
            best_expand->radius = new_radius;
            best_expand->radius_sq = new_radius * new_radius;
            AcknexApi_SphereTreeAddChildNode(best_expand, node);
            CPhysicsOde_RecomputeBoundingSphereCenterAndRadius(best_expand, margin);
            CPhysicsOde_ComputeSphereExpansionMetric(node, best_expand);
            if ((best_expand->flags & K22_SPHERE_NODE_FLAG_LEAF_LINK) != 0U) {
                CPhysicsOde_UpdateSphereTreeNodePositionAndRadius(
                    (K22SphereTreeNode *)best_expand->user_data,
                    &best_expand->center,
                    best_expand->radius);
            }
            node->flags &= K22_SPHERE_TREE_CLEAR_LINK_FIFO_MASK;
            return;
        }
    }

    clear_sphere_node_queue_and_parent(node);
    {
        K22SphereTreeNode *super_node = NULL;

        if (self->pool.free_head != NULL) {
            CPhysicsOde_AllocSphereTreeLeafNode(&self->pool);
            super_node = self->pool.used_head;
        }

        CPhysicsOde_InitializeSphereTreeNode(super_node, self, &node->center, node->radius + margin, NULL);
        if ((root->flags & K22_SPHERE_NODE_FLAG_PRIMARY) != 0U) {
            super_node->flags |= K22_SPHERE_NODE_FLAG_PRIMARY;
        } else {
            super_node->flags |= K22_SPHERE_NODE_FLAG_LEAF_LINK;
        }
        super_node->flags |= K22_SPHERE_NODE_FLAG_INTERNAL;

        AcknexApi_SphereTreeAddChildNode(super_node, node);
        AcknexApi_SphereTreeAddChildNode(root, super_node);
        CPhysicsOde_RecomputeBoundingSphereCenterAndRadius(super_node, margin);
        CPhysicsOde_ComputeSphereExpansionMetric(node, super_node);
        if ((super_node->flags & K22_SPHERE_NODE_FLAG_LEAF_LINK) != 0U) {
            super_node->user_data = CPhysicsOde_AllocSphereTreeInternalNode(
                self,
                &super_node->center,
                super_node->radius,
                super_node,
                K22_SPHERE_NODE_FLAG_PRIMARY);
        }
    }

    node->flags &= K22_SPHERE_TREE_CLEAR_LINK_FIFO_MASK;
}

/* Throws MSVC std::length_error("vector<T> too long") on collider pointer vector overflow. */
void CPhysicsOde_ThrowColliderVectorLengthError(void)
{
    K22ExtStdString msg_str;
    K22ExtStdLogicError exc;

    msg_str.res = K22_STD_STRING_SSO_INIT;
    msg_str.size = 0U;
    msg_str.storage.inline_buf[0] = '\0';
    CRT_StringAssignCharBuffer(&msg_str, "vector<T> too long", 18U);
    CRT_ConstructExceptionWithString(&exc, &msg_str);
    exc.vtable = s_collider_length_error_vtable;
    crt_CxxThrowException_8(&exc, (void *)s_collider_length_error_throw_info);
}

/* Deserializes one entity collider record from stream_cursor, rebuilds proxies, and syncs broadphase. */
void K22_THISCALL CPhysicsOde_DeserializeEntityColliderFromStream(
    K22OdeCollider *self,
    const u8 **stream_cursor)
{
    K22ExtEntityView *resolved_entity;

    destroy_collider_geoms(self);

    memcpy(&self->entity_handle, *stream_cursor, sizeof(self->entity_handle));
    *stream_cursor += sizeof(self->entity_handle);
    memcpy(&self->use_primary, *stream_cursor, sizeof(self->use_primary));
    *stream_cursor += sizeof(self->use_primary);
    memcpy(&g_phys_state_4, *stream_cursor, sizeof(g_phys_state_4));
    *stream_cursor += sizeof(g_phys_state_4);
    memcpy(&self->entity_id, *stream_cursor, sizeof(self->entity_id));
    *stream_cursor += sizeof(self->entity_id);
    memcpy(&self->shape_param, *stream_cursor, sizeof(self->shape_param));
    *stream_cursor += sizeof(self->shape_param);
    memcpy(&self->shape_type, *stream_cursor, sizeof(self->shape_type));
    *stream_cursor += sizeof(self->shape_type);

    self->entity = NULL;
    resolved_entity = (K22ExtEntityView *)CWorldEntityMgr_ResolveEntityHandle(self->entity_handle);
    self->entity = (AcknexTypesENTITY *)resolved_entity;

    CPhysicsOde_CreateEntityCollisionShapeProxies(self, resolved_entity, self->shape_param);
    apply_collider_shape_selection(self, self->shape_type);
    CPhysicsOde_ReinsertColliderIntoSphereTree(self);
    CPhysicsOde_SyncEntityCollisionGeomTransforms(self, 1U, 1U);
}

/* Recreates an entity collider's geometry proxies for a new animation frame while preserving attachments. */
void K22_THISCALL CPhysicsOde_RecreateEntityColliderProxies(
    K22OdeCollider *self,
    u32 frame_index)
{
    K22ExtEntityView *entity = resolve_collider_entity(self);
    K22ExtGeomProxy *active_geom = select_active_collider_geom(self);
    u32 prev_shape_type = active_geom->lpVtbl->get_shape_type(active_geom);
    void *script_body;
    void *ode_space;
    u32 target_shape_type;

    self->shape_param = frame_index;
    active_geom = select_active_collider_geom(self);
    script_body = CPhysicsOde_GetScriptTargetByVtbl2C((K22OdeCollisionGeom *)active_geom);
    active_geom = select_active_collider_geom(self);
    ode_space = active_geom->lpVtbl->get_ode_space(active_geom);

    destroy_collider_geoms(self);
    self->primary_geom = NULL;
    self->secondary_geom = NULL;

    CPhysicsOde_CreateEntityCollisionShapeProxies(self, entity, frame_index);
    target_shape_type = ((entity->asset->flags & K22_COLLIDER_ASSET_USE_SPHERE_BIT) != 0U)
        ? K22_COLLIDER_SHAPE_SPHERE
        : prev_shape_type;
    self->shape_type = target_shape_type;

    apply_collider_shape_selection(self, target_shape_type);
    CPhysicsOde_ReinsertColliderIntoSphereTree(self);
    CPhysicsOde_SyncEntityCollisionGeomTransforms(self, 1U, 1U);

    if (ode_space != NULL) {
        active_geom = select_active_collider_geom(self);
        CCollisionBsp_SyncColliderBodyAndCollisionCategory(
            (K22OdeCollisionGeom *)active_geom,
            (K22OdeCollisionBody *)ode_space);
    }
    if (script_body != NULL) {
        active_geom = select_active_collider_geom(self);
        active_geom->lpVtbl->attach_to_space(active_geom, script_body);
    }
}

/* Ensures the collider pointer vector has capacity for at least new_cap elements. */
void K22_THISCALL CPhysicsOde_ReserveColliderVector(
    K22ExtUint32Vector *self,
    u32 new_cap)
{
    u32 current_cap;

    if (new_cap > K22_VEC_MAX_DWORDS) {
        CPhysicsOde_ThrowColliderVectorLengthError();
    }

    current_cap = (self->first == NULL) ? 0U : (u32)(self->end - self->first);
    if (current_cap < new_cap) {
        u32 byte_size = new_cap * (u32)sizeof(u32);
        u32 *new_buf = (u32 *)crt_operator_new(byte_size);
        u32 old_count = 0U;

        CCollisionBsp_UninitializedCopyDwordVectorRange(self->first, self->last, new_buf);
        if (self->first != NULL) {
            old_count = (u32)(self->last - self->first);
            free(self->first);
        }
        self->end = new_buf + new_cap;
        self->last = new_buf + old_count;
        self->first = new_buf;
    }
}

/* Inserts count copies of *fill_val at pos inside a collider pointer vector. */
void K22_THISCALL CPhysicsOde_InsertColliderPtrVectorRange(
    K22ExtUint32Vector *self,
    u32 *pos,
    u32 count,
    const u32 *fill_val)
{
    u32 fill_copy = *fill_val;
    u32 current_cap = (self->first == NULL) ? 0U : (u32)(self->end - self->first);
    u32 current_size;

    if (count == 0U) {
        return;
    }

    current_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);
    if (K22_VEC_MAX_DWORDS - current_size < count) {
        CPhysicsOde_ThrowColliderVectorLengthError();
    }

    current_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);
    if (current_cap < current_size + count) {
        u32 half_cap = current_cap >> 1;
        u32 grown_cap = (K22_VEC_MAX_DWORDS - half_cap < current_cap) ? 0U : (current_cap + half_cap);
        u32 *new_buf;
        size_t prefix_bytes;
        size_t suffix_bytes;
        u32 *write_pos;

        if (grown_cap < current_size + count) {
            grown_cap = current_size + count;
        }
        new_buf = (u32 *)crt_operator_new(grown_cap * (u32)sizeof(u32));
        prefix_bytes = (size_t)((u32)(pos - self->first) * (u32)sizeof(u32));
        write_pos = (u32 *)memmove(new_buf, self->first, prefix_bytes);
        write_pos = CPhysicsOde_FillDwordRange((u32 *)((u8 *)write_pos + prefix_bytes), count, &fill_copy);
        suffix_bytes = (size_t)((u32)(self->last - pos) * (u32)sizeof(u32));
        memmove(write_pos, pos, suffix_bytes);

        if (self->first != NULL) {
            free(self->first);
        }
        self->end = new_buf + grown_cap;
        self->last = new_buf + current_size + count;
        self->first = new_buf;
        return;
    }

    {
        u32 tail_count = (u32)(self->last - pos);

        if (tail_count < count) {
            u32 *new_end;

            CRT_CopyDwordRangeTail(pos, self->last, pos + count);
            CPhysicsOde_FillDwordRange(self->last, count - tail_count, &fill_copy);
            new_end = self->last + count;
            self->last = new_end;
            CPhysicsOde_FillDwordVectorRange(pos, new_end - count, &fill_copy);
            return;
        }

        {
            u32 *old_end = self->last;
            u32 *shift_src = old_end - count;

            self->last = CRT_CopyDwordRangeTail(shift_src, old_end, old_end);
            CRT_CopyDwordRangeBackward(pos, shift_src, old_end);
            CPhysicsOde_FillDwordVectorRange(pos, pos + count, &fill_copy);
        }
    }
}

/* Appends one collider pointer to the end of a pointer vector, growing if necessary. */
void K22_THISCALL CPhysicsOde_PushBackColliderVector(
    K22ExtUint32Vector *self,
    const u32 *item)
{
    u32 *first = self->first;
    u32 size = (first == NULL) ? 0U : (u32)(self->last - first);

    if (first != NULL && size < (u32)(self->end - first)) {
        *self->last = *item;
        self->last += 1;
        return;
    }

    CPhysicsOde_InsertColliderPtrVectorRange(self, self->last, 1U, item);
}

/* Resizes a collider pointer vector to new_size elements, filling growth slots with fill_val. */
void K22_THISCALL CPhysicsOde_ResizeColliderVector(
    K22ExtUint32Vector *self,
    u32 new_size,
    u32 fill_val)
{
    u32 *first = self->first;
    u32 current_size = (first == NULL) ? 0U : (u32)(self->last - first);

    if (current_size < new_size) {
        CPhysicsOde_InsertColliderPtrVectorRange(self, self->last, new_size - current_size, &fill_val);
        return;
    }

    if (first != NULL && new_size < current_size) {
        u32 *erase_pos = first + new_size;
        if (erase_pos != self->last) {
            self->last = (u32 *)memmove(erase_pos, self->last, 0U);
        }
    }
}

/* Registers a new collider record for an entity if polygon collision is enabled. */
void CPhysicsOde_RegisterEntityCollider(K22ExtEntityView *entity)
{
    K22OdeCollider **iter;
    K22OdeCollider **end;
    K22OdeCollider *collider;

    if (*g_ack_enable_polycollision == 0) {
        return;
    }

    iter = (K22OdeCollider **)(uintptr_t)g_phys_state_23;
    end = (K22OdeCollider **)(uintptr_t)g_phys_state_24;
    while (iter != end) {
        resolve_collider_entity(*iter);
        end = (K22OdeCollider **)(uintptr_t)g_phys_state_24;
        iter += 1;
    }

    collider = (K22OdeCollider *)crt_operator_new(K22_COLLIDER_RECORD_SIZE);
    if (collider == NULL) {
        return;
    }

    collider->entity_handle = 0;
    collider->primary_geom = NULL;
    collider->secondary_geom = NULL;
    collider->use_primary = 1U;
    collider->entity_id = g_phys_state_4;
    g_phys_state_4 += 1U;
    collider->broadphase_node = NULL;
    collider->entity = NULL;

    CPhysicsOde_CreateEntityCollisionShapeProxies(collider, entity, 0U);
    if ((u8)g_phys_state_3 != 0U) {
        u32 shape_type = (entity->asset->flags >> K22_COLLIDER_ASSET_FLAG_SHIFT) & K22_COLLIDER_ASSET_FLAG_MASK;
        CPhysicsOde_SetEntityCollisionShapeType(collider, shape_type);
        CPhysicsOde_SyncEntityCollisionGeomTransforms(collider, 1U, 1U);
    }

    {
        u32 *vec_first = (u32 *)(uintptr_t)g_phys_state_23;
        u32 *vec_last = (u32 *)(uintptr_t)g_phys_state_24;
        u32 *vec_end = (u32 *)(uintptr_t)g_phys_state_25;
        u32 collider_val = (u32)(uintptr_t)collider;

        if (vec_first != NULL && (vec_last - vec_first) < (vec_end - vec_first)) {
            *vec_last = collider_val;
            g_phys_state_24 = (u32)(uintptr_t)(vec_last + 1);
            return;
        }

        CPhysicsOde_InsertColliderPtrVectorRange(
            (K22ExtUint32Vector *)&g_physics_and_asset_mgr.colliders_first,
            vec_last,
            1U,
            &collider_val);
    }
}

/* Tests a dynamic rigid body against a static entity collider, dispatching events and clustering contacts. */
void CPhysicsOde_CollideRigidBodyWithStaticEntity(
    K22ExtPhysicsBody *body,
    K22OdeCollider *collider)
{
    K22ExtEntityView *static_entity;
    K22ExtGeomProxy *static_geom;
    K22OdeCollider *body_collider;
    K22ExtGeomProxy *body_geom;
    s32 contact_count;
    f32 friction_mu;
    f32 bounce;
    f32 min_impact_speed;
    u32 surface_mode;
    s32 idx;

    if (body->lpVtbl->get_mass_or_density(body) == 0.0f) {
        return;
    }

    static_entity = resolve_collider_entity(collider);
    if ((static_entity != NULL && (static_entity->base.flags & POLYGON) != 0) ||
        collider->use_primary != 0U) {
        static_geom = (K22ExtGeomProxy *)collider->primary_geom;
    } else {
        static_geom = (K22ExtGeomProxy *)collider->secondary_geom;
    }

    body_collider = CPhysicsOde_LookupRigidBodyByContextId(body);
    body_geom = select_active_collider_geom(body_collider);
    contact_count = body_geom->lpVtbl->collide_proxy(body_geom, static_geom, &g_phys_state_40);
    if (contact_count == 0) {
        return;
    }

    friction_mu = body->lpVtbl->get_friction(body);
    bounce = body->lpVtbl->get_restitution(body);
    min_impact_speed = body->lpVtbl->get_min_impact_speed(body);
    surface_mode = (bounce <= 0.0f) ? K22_CONTACT_MODE_NO_FRICTION : K22_CONTACT_MODE_DEFAULT;

    for (idx = 0; idx < contact_count; ++idx) {
        const K22ExtContactRecord44 *records = (const K22ExtContactRecord44 *)(uintptr_t)g_phys_state_41;
        K22ExtContactEntry104 entry;
        K22Vec3f local_pos;
        K22Vec3f world_scratch;
        K22ExtEntityView *body_entity;

        memset(&entry, 0, sizeof(entry));
        entry.contact = records[idx];
        entry.surface_mode = surface_mode;
        entry.mu = friction_mu;
        entry.mu2 = 0.0f;
        entry.bounce = bounce;
        entry.bounce_vel = min_impact_speed;

        local_pos = entry.contact.pos;
        body->lpVtbl->transform_point_to_world(body, &world_scratch, &local_pos);

        body_collider = CPhysicsOde_LookupRigidBodyByContextId(body);
        body_entity = resolve_collider_entity(body_collider);
        if ((body_entity->base.emask & ENABLE_FRICTION) != 0) {
            K22Vec3f lin_vel;
            body->lpVtbl->get_linear_vel(body, &lin_vel);
            if (min_impact_speed * min_impact_speed < vec3_length_sq(&lin_vel)) {
                write_ack_target_pos(&entry.contact.pos);
                write_ack_normal_vec(&entry.contact.normal);
                *g_ack_ph_cancel_contact = 0;
                static_entity = resolve_collider_entity(collider);
                CCScriptVM_TriggerEntityEventWithContext(
                    body_entity->base.event,
                    &body_entity->base,
                    &static_entity->base,
                    K22_PHYS_EVENT_FRICTION_CODE);
            }
        }

        CPhysicsOde_RegisterAndClusterPhysicsContact(&entry);
    }

    body_collider = CPhysicsOde_LookupRigidBodyByContextId(body);
    {
        K22ExtEntityView *body_entity = resolve_collider_entity(body_collider);
        const K22ExtContactRecord44 *first_contact = (const K22ExtContactRecord44 *)(uintptr_t)g_phys_state_41;

        if ((body_entity->base.emask & ENABLE_ENTITY) != 0) {
            write_ack_target_pos(&first_contact->pos);
            static_entity = resolve_collider_entity(collider);
            CCScriptVM_TriggerEntityEventWithContext(
                body_entity->base.event,
                &body_entity->base,
                &static_entity->base,
                K22_PHYS_EVENT_ENTITY_CODE);
        }

        static_entity = resolve_collider_entity(collider);
        if ((static_entity->base.emask & ENABLE_IMPACT) != 0) {
            write_ack_target_pos(&first_contact->pos);
            body_collider = CPhysicsOde_LookupRigidBodyByContextId(body);
            body_entity = resolve_collider_entity(body_collider);
            CCScriptVM_TriggerEntityEventWithContext(
                static_entity->base.event,
                &static_entity->base,
                &body_entity->base,
                K22_PHYS_EVENT_IMPACT_CODE);
        }
    }
}

/* Tests a pair of dynamic rigid bodies for contact, invokes friction/impact events, and clusters contacts. */
void CPhysicsOde_CollideRigidBodyPair(
    K22ExtPhysicsBody *body_a,
    K22ExtPhysicsBody *body_b)
{
    u32 group_a = body_a->lpVtbl->get_collision_group(body_a);
    u32 group_b = body_b->lpVtbl->get_collision_group(body_b);
    K22OdeCollider *collider_a;
    K22OdeCollider *collider_b;
    K22ExtGeomProxy *geom_a;
    K22ExtGeomProxy *geom_b;
    s32 contact_count;
    f32 friction_mu;
    f32 bounce;
    f32 min_impact_a;
    f32 min_impact_b;
    f32 min_impact_speed;
    s32 idx;

    if (group_a == group_b && body_a->lpVtbl->get_collision_group(body_a) != K22_COLLISION_GROUP_DEFAULT) {
        return;
    }

    collider_a = CPhysicsOde_LookupRigidBodyByContextId(body_a);
    geom_a = select_active_collider_geom(collider_a);
    collider_b = CPhysicsOde_LookupRigidBodyByContextId(body_b);
    geom_b = select_active_collider_geom(collider_b);

    contact_count = geom_a->lpVtbl->collide_proxy(geom_a, geom_b, &g_phys_state_40);
    if (contact_count == 0) {
        return;
    }

    friction_mu = body_a->lpVtbl->get_friction(body_a) * body_b->lpVtbl->get_friction(body_b);
    bounce = body_a->lpVtbl->get_restitution(body_a) * body_b->lpVtbl->get_restitution(body_b);
    min_impact_a = body_a->lpVtbl->get_min_impact_speed(body_a);
    min_impact_b = body_b->lpVtbl->get_min_impact_speed(body_b);
    min_impact_speed = (min_impact_a <= min_impact_b)
        ? body_b->lpVtbl->get_min_impact_speed(body_b)
        : body_a->lpVtbl->get_min_impact_speed(body_a);

    for (idx = 0; idx < contact_count; ++idx) {
        const K22ExtContactRecord44 *records = (const K22ExtContactRecord44 *)(uintptr_t)g_phys_state_41;
        K22ExtContactEntry104 entry;
        void *ode_body_a;
        void *ode_body_b;
        K22ExtEntityView *entity_a;
        K22ExtEntityView *entity_b;

        memset(&entry, 0, sizeof(entry));
        entry.contact = records[idx];
        entry.surface_mode = K22_CONTACT_MODE_DEFAULT;
        entry.mu = friction_mu;
        entry.bounce = bounce;
        entry.bounce_vel = min_impact_speed;

        ode_body_a = mw_proc_00585050(entry.contact.geom_a);
        ode_body_b = mw_proc_00585050(entry.contact.geom_b);
        if (ode_body_a != NULL) {
            K22ExtOdeBodyData *body_data = (K22ExtOdeBodyData *)Acknex_ExecImpl(ode_body_a);
            (void)body_data->lpVtbl->get_mass_or_density(body_data);
        }
        if (ode_body_b != NULL) {
            K22ExtOdeBodyData *body_data = (K22ExtOdeBodyData *)Acknex_ExecImpl(ode_body_b);
            (void)body_data->lpVtbl->get_mass_or_density(body_data);
        }

        collider_a = CPhysicsOde_LookupRigidBodyByContextId(body_a);
        entity_a = resolve_collider_entity(collider_a);
        collider_b = CPhysicsOde_LookupRigidBodyByContextId(body_b);
        entity_b = resolve_collider_entity(collider_b);

        if ((entity_a->base.emask & ENABLE_FRICTION) != 0) {
            K22Vec3f vel_a;
            K22Vec3f vel_b;

            body_a->lpVtbl->get_linear_vel(body_a, &vel_a);
            body_b->lpVtbl->get_linear_vel(body_b, &vel_b);
            if (min_impact_speed * min_impact_speed < vec3_length_sq(&vel_a) + vec3_length_sq(&vel_b)) {
                write_ack_target_pos(&entry.contact.pos);
                write_ack_normal_vec(&entry.contact.normal);
                *g_ack_ph_cancel_contact = 0;
                CCScriptVM_TriggerEntityEventWithContext(
                    entity_a->base.event,
                    &entity_a->base,
                    &entity_b->base,
                    K22_PHYS_EVENT_FRICTION_CODE);
            }
        }

        if ((entity_b->base.emask & ENABLE_FRICTION) != 0) {
            K22Vec3f vel_a;
            K22Vec3f vel_b;

            body_a->lpVtbl->get_linear_vel(body_a, &vel_a);
            body_b->lpVtbl->get_linear_vel(body_b, &vel_b);
            if (min_impact_speed * min_impact_speed < vec3_length_sq(&vel_a) + vec3_length_sq(&vel_b)) {
                write_ack_target_pos(&entry.contact.pos);
                write_ack_normal_vec(&entry.contact.normal);
                *g_ack_ph_cancel_contact = 0;
                CCScriptVM_TriggerEntityEventWithContext(
                    entity_b->base.event,
                    &entity_b->base,
                    &entity_a->base,
                    K22_PHYS_EVENT_FRICTION_CODE);
            }
        }

        CPhysicsOde_RegisterAndClusterPhysicsContact(&entry);
    }

    collider_a = CPhysicsOde_LookupRigidBodyByContextId(body_a);
    {
        K22ExtEntityView *entity_a = resolve_collider_entity(collider_a);
        K22ExtEntityView *entity_b;
        const K22ExtContactRecord44 *first_contact = (const K22ExtContactRecord44 *)(uintptr_t)g_phys_state_41;

        if ((entity_a->base.emask & ENABLE_ENTITY) != 0) {
            write_ack_target_pos(&first_contact->pos);
            collider_b = CPhysicsOde_LookupRigidBodyByContextId(body_b);
            entity_b = resolve_collider_entity(collider_b);
            CCScriptVM_TriggerEntityEventWithContext(
                entity_a->base.event,
                &entity_a->base,
                &entity_b->base,
                K22_PHYS_EVENT_ENTITY_CODE);
        }

        collider_b = CPhysicsOde_LookupRigidBodyByContextId(body_b);
        entity_b = resolve_collider_entity(collider_b);
        if ((entity_b->base.emask & ENABLE_IMPACT) != 0) {
            write_ack_target_pos(&first_contact->pos);
            collider_a = CPhysicsOde_LookupRigidBodyByContextId(body_a);
            entity_a = resolve_collider_entity(collider_a);
            CCScriptVM_TriggerEntityEventWithContext(
                entity_b->base.event,
                &entity_b->base,
                &entity_a->base,
                K22_PHYS_EVENT_IMPACT_CODE);
        }
    }
}

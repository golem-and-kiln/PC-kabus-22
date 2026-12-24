/* ODE collision collider registry, sphere-tree node pool, and collision mesh shape core. */

#include "physics/ode_collision_core.h"
#include <stdlib.h>
#include <string.h>

static const K22SphereTreeBroadphaseVtbl s_sphere_tree_vtable = { 0 };
static const K22OdeCollisionBodyVtbl s_collision_mesh_shape_vtable = { 0 };
static const K22OdeCollisionBodyVtbl s_collision_shape_base_vtable = { 0 };

static K22OdeCollider **get_collider_vector_begin(void)
{
    return (K22OdeCollider **)(uintptr_t)g_phys_state_23;
}

static K22OdeCollider **get_collider_vector_end(void)
{
    return (K22OdeCollider **)(uintptr_t)g_phys_state_24;
}

static void write_stream_bytes(u8 **stream_cursor, const void *src, size_t byte_count)
{
    u8 *cursor = *stream_cursor;

    memcpy(cursor, src, byte_count);
    *stream_cursor = cursor + byte_count;
}

/* Returns the fixed 21-byte serialized size of an entity collider entry. */
s32 CPhysicsOde_GetColliderHeaderConstant21(void)
{
    return K22_COLLIDER_SERIALIZE_FIXED_BYTES;
}

/* Exception cleanup handler for ReserveColliderVector: frees buffer and rethrows. */
void CPhysicsOde_CatchReserveColliderVector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Unwind helper that frees the sphere-tree node pool allocation. */
void K22_THISCALL CPhysicsOde_UnwindSphereTreeNodeBuffer(K22SphereTreePool *self)
{
    free(self->nodes);
}

/* Frees any existing node buffer and allocates/links a new doubly-linked sphere-tree node pool. */
void K22_THISCALL CPhysicsOde_FreeSphereTreeNodeBuffer(K22SphereTreePool *self, s32 node_count)
{
    K22SphereTreeNode *nodes;
    s32 i;

    free(self->nodes);
    self->capacity = node_count;
    nodes = (K22SphereTreeNode *)crt_operator_new((u32)node_count * (u32)sizeof(K22SphereTreeNode));
    if (nodes != NULL && node_count > 0) {
        memset(nodes, 0, (size_t)node_count * sizeof(K22SphereTreeNode));
    }

    self->nodes = nodes;
    self->free_head = nodes;
    self->used_head = NULL;

    if (nodes != NULL && node_count > 0) {
        for (i = 0; i < node_count - 1; i += 1) {
            nodes[i].pool_next = &nodes[i + 1];
            nodes[i].pool_prev = (i == 0) ? NULL : &nodes[i - 1];
        }
        nodes[node_count - 1].pool_next = NULL;
        nodes[node_count - 1].pool_prev = (node_count > 1) ? &nodes[node_count - 2] : NULL;
    }

    self->free_count = node_count;
    self->cursor_node = NULL;
    self->used_count = 0;
}

/* Returns the number of active entity colliders registered in the global collider vector. */
s32 CPhysicsOde_GetActiveColliderCount(void)
{
    if (g_phys_state_23 == 0U) {
        return 0;
    }
    return (s32)((s32)(g_phys_state_24 - g_phys_state_23) >> 2);
}

/* Returns the underlying ODE geometry handle for a collision shape wrapper. */
void *K22_THISCALL CPhysicsOde_GetCollisionShapeTransformValue(K22OdeCollisionGeom *self)
{
    if (self->lpVtbl->has_flag_68(self) != 0U && self->lpVtbl->get_tri_count(self) != 0) {
        return self->lpVtbl->get_ode_geom(self);
    }
    return self->ode_space_or_geom;
}

/* Frees the update FIFOs and sphere-tree node pool owned by the broadphase accelerator. */
void K22_THISCALL CPhysicsOde_DestroySphereTreeBroadphase(K22SphereTreeBroadphase *self)
{
    self->lpVtbl = &s_sphere_tree_vtable;
    if (self->fifo_a != NULL) {
        free(self->fifo_a->entries);
        free(self->fifo_a);
    }
    if (self->fifo_b != NULL) {
        free(self->fifo_b->entries);
        free(self->fifo_b);
    }
    free(self->pool.nodes);
}

/* Searches the global collider vector for the collider matching the given entity ID. */
K22OdeCollider *CPhysicsOde_FindColliderByEntityId(u32 entity_id)
{
    u32 i;

    for (i = 0U; g_phys_state_23 != 0U; i += 1U) {
        u32 collider_count = (u32)CPhysicsOde_GetActiveColliderCount();
        K22OdeCollider *collider;

        if (i >= collider_count) {
            break;
        }
        collider = get_collider_vector_begin()[i];
        if (collider->entity_id == entity_id) {
            return collider;
        }
    }
    return NULL;
}

/* Moves the head node from the pool free list onto the active used list. */
void K22_THISCALL CPhysicsOde_AllocSphereTreeLeafNode(K22SphereTreePool *self)
{
    K22SphereTreeNode *node = self->free_head;
    K22SphereTreeNode *prev_used;

    if (node == NULL) {
        return;
    }

    self->free_head = node->pool_next;
    prev_used = self->used_head;
    self->used_head = node;
    if (prev_used != NULL) {
        prev_used->pool_prev = node;
    }
    node->pool_next = prev_used;
    node->pool_prev = NULL;
    self->used_count += 1;
    self->free_count -= 1;
}

/* Releases ODE body and inertia buffer resources owned by a collision mesh shape. */
void K22_THISCALL CPhysicsOde_DestroyCollisionMeshShape(K22OdeCollisionBody *self)
{
    self->lpVtbl = &s_collision_mesh_shape_vtable;
    self->entity_id = 0U;
    if (self->ode_body != NULL) {
        mw_proc_005846d0(self->ode_body);
    }
    if (self->inertia_begin != NULL) {
        free(self->inertia_begin);
    }
    self->inertia_begin = NULL;
    self->inertia_end = NULL;
    self->inertia_cap = NULL;
    self->lpVtbl = &s_collision_shape_base_vtable;
}

/* Transforms a world-space point into the ODE body's local coordinate frame. */
void K22_THISCALL CPhysicsOde_TransformPhysicsGeomPoint(
    K22OdeCollisionBody *self,
    K22Vec3f *out_point,
    const K22Vec3f *local_point)
{
    K22Vec3f transformed;
    const void *ode_body = self->lpVtbl->get_ode_body_88(self);

    mw_proc_00584ae0(ode_body, local_point->x, local_point->y, local_point->z, &transformed);
    *out_point = transformed;
}

/* Copies position and rotation from the secondary ODE geometry to the primary ODE geometry. */
void K22_THISCALL CPhysicsOde_SyncProxyColliderTransform(K22OdeCollider *self)
{
    if (self->use_primary == 0U) {
        void *primary_ode = self->primary_geom->lpVtbl->get_ode_geom(self->primary_geom);
        const void *secondary_ode = self->secondary_geom->lpVtbl->get_ode_geom(self->secondary_geom);
        const K22Vec3f *pos = mw_proc_005850d0(secondary_ode);
        const void *rot;

        mw_proc_00585060(primary_ode, pos->x, pos->y, pos->z);
        rot = mw_proc_005850e0(secondary_ode);
        mw_proc_005850a0(primary_ode, rot);
    }
}

/* Initializes a sphere-tree node's center, radius, squared radius, owner tree, and user data. */
void K22_THISCALL CPhysicsOde_InitializeSphereTreeNode(
    K22SphereTreeNode *self,
    void *tree,
    const K22Vec3f *center,
    f32 radius,
    void *user_data)
{
    self->user_data = user_data;
    self->tree = tree;
    self->parent = NULL;
    self->next_sibling = NULL;
    self->prev_sibling = NULL;
    self->flags = 0U;
    self->fifo_slot = NULL;
    self->link_slot = NULL;
    self->center = *center;
    self->radius = radius;
    self->radius_sq = radius * radius;
}

/* Computes the squared radial slack metric between a child sphere node and its parent node. */
void K22_THISCALL CPhysicsOde_ComputeSphereExpansionMetric(
    K22SphereTreeNode *self,
    const K22SphereTreeNode *parent_node)
{
    f32 delta = parent_node->radius - self->radius;

    if (!(delta <= 0.0f)) {
        self->binding_dist = delta * delta;
    } else {
        self->binding_dist = 0.0f;
    }
}

/* Builds ODE trimesh collision data from the shape's vertex/index buffers and creates its geom. */
void K22_THISCALL CPhysicsOde_PhysicsCreateTriangleMeshShape(
    K22OdeCollisionGeom *self,
    void **out_geom)
{
    void *trimesh_data = mw_proc_0058b250();
    s32 tri_count = self->lpVtbl->get_tri_count(self);
    s32 vertex_count = self->lpVtbl->get_vertex_count(self);
    void *ode_space;

    mw_proc_0058b2a0(trimesh_data, self->vertices, vertex_count, self->indices, tri_count * 3);
    ode_space = self->lpVtbl->get_ode_space(self);
    *out_geom = mw_proc_0058b510(ode_space, trimesh_data, NULL, NULL, NULL);
}

/* Serializes an entity collider's 21-byte header record into the output stream cursor. */
void K22_THISCALL CPhysicsOde_SerializeEntityColliderToStream(
    const K22OdeCollider *self,
    u8 **stream_cursor)
{
    write_stream_bytes(stream_cursor, &self->entity_handle, sizeof(self->entity_handle));
    write_stream_bytes(stream_cursor, &self->use_primary, sizeof(self->use_primary));
    write_stream_bytes(stream_cursor, &g_phys_state_4, sizeof(g_phys_state_4));
    write_stream_bytes(stream_cursor, &self->entity_id, sizeof(self->entity_id));
    write_stream_bytes(stream_cursor, &self->shape_param, sizeof(self->shape_param));
    write_stream_bytes(stream_cursor, &self->shape_type, sizeof(self->shape_type));
}

/* Unlinks a sphere-tree node from the active used list and returns it to the free list. */
void K22_THISCALL CPhysicsOde_FreeSphereTreeNode(
    K22SphereTreePool *self,
    K22SphereTreeNode *node)
{
    K22SphereTreeNode *next_node;
    K22SphereTreeNode *prev_node;

    if (node == self->cursor_node) {
        self->cursor_node = node->pool_next;
    }

    next_node = node->pool_next;
    prev_node = node->pool_prev;
    if (prev_node == NULL) {
        self->used_head = next_node;
        if (next_node != NULL) {
            next_node->pool_prev = NULL;
        }
    } else {
        prev_node->pool_next = next_node;
        if (next_node != NULL) {
            next_node->pool_prev = prev_node;
        }
    }

    node->pool_next = self->free_head;
    node->pool_prev = NULL;
    self->free_head = node;
    self->used_count -= 1;
    self->free_count += 1;
}

/* Removes and returns the collider matching the entity's collider ID from the global vector. */
K22OdeCollider *CPhysicsOde_UnregisterEntityCollider(const OdeCollisionCoreK22CollidableEntity *entity)
{
    K22OdeCollider **cursor = get_collider_vector_begin();
    K22OdeCollider **end = get_collider_vector_end();

    while (cursor != end) {
        if ((*cursor)->entity_id == entity->collider_id) {
            K22OdeCollider *removed = *cursor;
            size_t tail_bytes = (size_t)((u8 *)end - (u8 *)(cursor + 1));

            memmove(cursor, cursor + 1, tail_bytes);
            g_phys_state_24 -= (u32)sizeof(K22OdeCollider *);
            return removed;
        }
        cursor += 1;
    }
    return NULL;
}

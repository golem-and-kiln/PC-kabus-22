/* BSP leaf collider lifecycle, ODE collision proxy vtable operations, and point-in-BSP queries. */
#include "collision/bsp_colliders_core.h"

#include <stdlib.h>

static const K22ColliderProxyVtbl s_mesh_collider_proxy_vtbl = {
    CCollisionBsp_ScalarDeletingDtor_MeshColliderProxy,
    CCollisionBsp_EnsureColliderShapeTypeMatches,
    NULL,
    CCollisionBsp_ReleaseColliderResources,
    { NULL, NULL, NULL },
    NULL,
    { NULL, NULL, NULL },
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    CCollisionBsp_AttachColliderToRigidBody,
    NULL,
    { NULL, NULL, NULL, NULL },
    NULL,
    { NULL, NULL },
    NULL,
    NULL,
    NULL,
    { NULL, NULL, NULL },
    NULL,
    { NULL, NULL, NULL },
    NULL,
    { NULL, NULL, NULL },
    NULL,
    { NULL, NULL, NULL },
    NULL
};

/* Destroys a range of BSP leaf colliders after an allocation failure and rethrows. */
static void destroy_leaf_collider_range_and_rethrow(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last)
{
    K22BspLeafCollider *cursor = first;

    while (cursor != last) {
        CCollisionBsp_DestroyBspLeafCollider(cursor);
        cursor += 1;
    }
    crt_CxxThrowException_8(NULL, NULL);
}

/* Returns the root BSP collision node of the active level model, or NULL if unloaded. */
WmbLoaderK22WmbBspNode *CCollisionBsp_GetActiveBspColliderNode(void)
{
    const K22WmbLevelData *level_data = (const K22WmbLevelData *)(uintptr_t)g_bsp_state_110;

    if (level_data == NULL) {
        return NULL;
    }
    return level_data->bsp_nodes;
}

/* Returns the ODE geom handle for terrain grid cell index from the collider's cell vector. */
void *K22_THISCALL CCollisionBsp_GetColliderByIndex(const K22TerrainCollider *self, s32 index)
{
    return (void *)(uintptr_t)self->cell_geoms.first[index];
}

/* Returns the active ODE geom handle if the entity is solid and has collision geometry. */
void *K22_THISCALL CCollisionBsp_QueryActiveColliderGeometry(K22ColliderProxy *self)
{
    if (self->lpVtbl->is_passable(self) == 0U && self->lpVtbl->get_tri_count(self) != 0) {
        return self->lpVtbl->get_ode_geom(self);
    }
    return NULL;
}

/* Recomputes collider bounds and recreates the ODE geom when the requested shape type changes. */
void K22_THISCALL CCollisionBsp_EnsureColliderShapeTypeMatches(K22ColliderProxy *self, s32 shape_type)
{
    if (self->lpVtbl->get_shape_type(self) != shape_type) {
        self->lpVtbl->compute_bounds(self);
        self->lpVtbl->create_ode_geom(self, shape_type);
    }
}

/* Releases ODE geom and index buffers owned by a single BSP leaf collider entry. */
void K22_THISCALL CCollisionBsp_DestroyBspLeafCollider(K22BspLeafCollider *self)
{
    if (self->primary_geom != NULL) {
        mw_proc_00585030(self->primary_geom);
    }
    if (self->secondary_indices.first != NULL) {
        free(self->secondary_indices.first);
    }
    self->secondary_indices.first = NULL;
    self->secondary_indices.last = NULL;
    self->secondary_indices.end = NULL;

    if (self->primary_indices.first != NULL) {
        free(self->primary_indices.first);
    }
    self->primary_indices.first = NULL;
    self->primary_indices.last = NULL;
    self->primary_indices.end = NULL;
}

/* Detaches the collider from its ODE space, destroys ODE objects, and frees mesh buffers. */
void K22_THISCALL CCollisionBsp_ReleaseColliderResources(K22ColliderProxy *self)
{
    self->active_flag = 0U;
    self->lpVtbl->attach_to_space(self, NULL);
    self->ode_space = NULL;

    if (self->trimesh_data != NULL) {
        mw_proc_00585030(self->trimesh_data);
        self->trimesh_data = NULL;
    }
    if (self->lpVtbl->get_ode_geom(self) != NULL) {
        mw_proc_00585030(self->ode_geom);
        self->ode_geom = NULL;
    }

    free(self->vertices);
    free(self->indices);
    free(self->normals);
    free(self->octant_spheres);
    self->indices = NULL;
    self->vertices = NULL;
    self->octant_spheres = NULL;
    self->normals = NULL;
    self->shape_type = K22_COLLIDER_SHAPE_UNSET;
}

/* Binds the collider's ODE geom user data and ODE rigid body to the given body proxy. */
void K22_THISCALL CCollisionBsp_SyncColliderBodyAndCollisionCategory(
    K22ColliderProxy *self,
    K22RigidBodyProxy *body_proxy)
{
    void *geom = self->lpVtbl->get_ode_geom(self);
    void *ode_body;

    if (body_proxy != NULL) {
        mw_proc_00585040(geom, body_proxy);
        ode_body = body_proxy->lpVtbl->get_ode_body(body_proxy);
    } else {
        mw_proc_00585040(geom, NULL);
        ode_body = NULL;
    }

    geom = self->lpVtbl->get_ode_geom(self);
    mw_proc_00585650(geom, ode_body);
}

/* Moves the collider's ODE geom from its current ODE space into ode_space. */
void K22_THISCALL CCollisionBsp_AttachColliderToRigidBody(K22ColliderProxy *self, void *ode_space)
{
    if (self->lpVtbl->get_ode_geom(self) == NULL) {
        self->ode_space = ode_space;
        return;
    }

    if (self->lpVtbl->get_ode_space(self) != NULL) {
        void *prev_space = self->lpVtbl->get_ode_space(self);
        void *geom = self->lpVtbl->get_ode_geom(self);
        mw_proc_0058b720(prev_space, geom);
    }

    if (ode_space != NULL) {
        void *geom = self->lpVtbl->get_ode_geom(self);
        mw_proc_0058b710(ode_space, geom);
    }

    self->ode_space = ode_space;
}

/* Initializes a 64-byte BSP leaf collider with empty vectors and inverted bounding box. */
void K22_THISCALL CCollisionBsp_ZeroBspColliderState(K22BspLeafCollider *self)
{
    self->primary_indices.first = NULL;
    self->primary_indices.last = NULL;
    self->primary_indices.end = NULL;
    self->secondary_indices.first = NULL;
    self->secondary_indices.last = NULL;
    self->secondary_indices.end = NULL;
    self->primary_geom = NULL;
    self->secondary_geom = NULL;
    self->bmin.x = K22_COLLIDER_AABB_INIT_MIN;
    self->bmin.y = K22_COLLIDER_AABB_INIT_MIN;
    self->bmin.z = K22_COLLIDER_AABB_INIT_MIN;
    self->bmax.x = K22_COLLIDER_AABB_INIT_MAX;
    self->bmax.y = K22_COLLIDER_AABB_INIT_MAX;
    self->bmax.z = K22_COLLIDER_AABB_INIT_MAX;
}

/* Exception cleanup funclet for ConstructBspLeafColliderRange: destroys constructed entries and rethrows. */
void CCollisionBsp_CatchConstructBspLeafCollider(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last)
{
    destroy_leaf_collider_range_and_rethrow(first, last);
}

/* Exception cleanup funclet for FillConstructBspLeafColliderRange: destroys filled entries and rethrows. */
void CCollisionBsp_CatchFillBspLeafCollider(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last)
{
    destroy_leaf_collider_range_and_rethrow(first, last);
}

/* Traverses a WMB level asset's BSP tree to find the leaf containing point, or leaf 0 if outside bounds. */
s32 *CCollisionBsp_FindBspLeafForPointInModel(const void *point, s32 level_asset)
{
    const f32 *coords = (const f32 *)point;
    const K22BspLevelAsset *asset = (const K22BspLevelAsset *)(uintptr_t)level_asset;
    const K22WmbLevelData *level_data = asset->level_data;
    WmbLoaderK22WmbBspNode *node = level_data->bsp_nodes;
    s32 axis;

    if (node == NULL) {
        return NULL;
    }

    for (axis = 0; axis < 3; ++axis) {
        if (coords[axis] < node->mins[axis] || coords[axis] > node->maxs[axis]) {
            return (s32 *)level_data->leaves_as_nodes;
        }
    }

    while (node->contents >= 0) {
        const K22WmbPlane *plane = node->plane;
        f32 dist = (plane->normal[1] * coords[1] +
                    plane->normal[2] * coords[2] +
                    plane->normal[0] * coords[0]) - plane->dist;

        node = (dist <= 0.0f) ? node->children[1] : node->children[0];
    }

    return (s32 *)node;
}

/* Sets the primary ODE geom position and 3x4 rotation matrix from a 4x4 transform matrix. */
void K22_THISCALL CCollisionBsp_SetPrimaryColliderTransform(
    K22ColliderProxy *self,
    const K22Mat4x4 *matrix,
    const K22Vec3f *position)
{
    f32 ode_rot[12];
    void *geom;

    ode_rot[0] = matrix->m[0][0];
    ode_rot[1] = matrix->m[0][1];
    ode_rot[2] = matrix->m[0][2];
    ode_rot[3] = 0.0f;
    ode_rot[4] = matrix->m[1][0];
    ode_rot[5] = matrix->m[1][1];
    ode_rot[6] = matrix->m[1][2];
    ode_rot[7] = 0.0f;
    ode_rot[8] = matrix->m[2][0];
    ode_rot[9] = matrix->m[2][1];
    ode_rot[10] = matrix->m[2][2];
    ode_rot[11] = 0.0f;

    geom = self->lpVtbl->get_ode_geom(self);
    mw_proc_00585060(geom, position->x, position->y, position->z);

    geom = self->lpVtbl->get_ode_geom(self);
    mw_proc_005850a0(geom, ode_rot);
}

/* Traverses a submodel collider's BSP tree to find the leaf containing point, or NULL if outside bounds. */
s32 *K22_THISCALL CCollisionBsp_FindBspLeafForPoint(
    K22ColliderProxy *self,
    const K22Vec3f *point,
    void *unused_trace)
{
    const K22WmbLevelData *level_data = self->lpVtbl->get_level_data(self);
    WmbLoaderK22WmbBspNode *node = level_data->bsp_nodes;
    s32 axis;

    (void)unused_trace;

    for (axis = 0; axis < 3; ++axis) {
        f32 coord;

        if (axis == 0) {
            coord = point->x;
        } else if (axis == 1) {
            coord = point->y;
        } else {
            coord = point->z;
        }

        if (coord < node->mins[axis] || coord > node->maxs[axis]) {
            return NULL;
        }
    }

    while (node->contents >= 0) {
        const K22WmbPlane *plane = node->plane;
        f32 dist = (point->z * plane->normal[2] +
                    point->y * plane->normal[1] +
                    point->x * plane->normal[0]) - plane->dist;

        node = (dist < 0.0f) ? node->children[1] : node->children[0];
    }

    return (s32 *)node;
}

/* Builds an ODE/OPCODE TriMesh collision geom from a BSP leaf collider's primary or secondary indices. */
void CCollisionBsp_BuildBspOpcodeCollisionTriMesh(K22BspLeafCollider *leaf_collider, u8 use_secondary)
{
    const K22WmbLevelData *level_data = (const K22WmbLevelData *)(uintptr_t)g_bsp_state_110;
    s32 num_vertices = level_data->num_vertices;
    const u32 *indices = leaf_collider->primary_indices.first;
    void **out_geom = &leaf_collider->primary_geom;
    u32 raw_count;
    s32 tri_count;

    raw_count = (indices == NULL) ? 0U : (u32)(leaf_collider->primary_indices.last - indices);
    tri_count = (s32)(raw_count / 3U);

    if (use_secondary != 0U) {
        const u32 *sec_first = leaf_collider->secondary_indices.first;

        raw_count = (sec_first == NULL) ? 0U : (u32)(leaf_collider->secondary_indices.last - sec_first);
        tri_count = (s32)(raw_count / 3U);
        out_geom = &leaf_collider->secondary_geom;
        if (tri_count != 0) {
            indices = sec_first;
        }
    }

    if (tri_count >= 1) {
        const K22Vec3f *vertices = level_data->vertices;
        void *trimesh_data = mw_proc_0058b250();
        f64 identity[16];
        s32 idx;

        mw_proc_0058b270(
            trimesh_data,
            vertices,
            K22_COLLIDER_VERTEX_STRIDE_BYTES,
            num_vertices,
            indices,
            tri_count * 3,
            K22_COLLIDER_TRI_STRIDE_BYTES);
        *out_geom = mw_proc_0058b510(NULL, trimesh_data, NULL, NULL, NULL);

        for (idx = 0; idx < 16; ++idx) {
            identity[idx] = ((idx % 5) == 0) ? 1.0 : 0.0;
        }
        mw_proc_0058aa20(trimesh_data, 1, identity);
    }
}

/* Computes one of the 8 local-space bounding box corner vertices for a sprite collider proxy. */
void K22_THISCALL CCollisionBsp_GetSpriteColliderCornerVertex(
    K22ColliderProxy *self,
    u32 corner_index,
    K22Vec3f *out_corner)
{
    const K22ColliderEntityView *entity = (const K22ColliderEntityView *)self->lpVtbl->get_entity(self);
    const K22ColliderSpriteData *sprite_data = (const K22ColliderSpriteData *)entity->asset->model_data;
    const AcknexTypesBMAP *bmap = sprite_data->bmap;
    f32 half_w = (f32)bmap->width * K22_COLLIDER_HALF_EXTENT_SCALE;
    f32 half_h = (f32)bmap->height * K22_COLLIDER_HALF_EXTENT_SCALE;
    f32 neg_half_w = -half_w;
    f32 neg_half_h = -half_h;
    f32 min_x = -K22_COLLIDER_DEFAULT_HALF_X;
    f32 max_x = K22_COLLIDER_DEFAULT_HALF_X;
    const AcknexTypesENTITY *flags_entity = self->lpVtbl->get_entity(self);
    u32 is_facing = ((u32)flags_entity->flags >> K22_ENTITY_FLAG_FACING_BIT) & 1U;

    if (is_facing == 0U) {
        const AcknexTypesENTITY *orient_entity = self->lpVtbl->get_entity(self);
        u32 is_oriented = ((u32)orient_entity->flags >> K22_ENTITY_FLAG_ORIENTED_BIT) & 1U;

        if (is_oriented == 0U) {
            min_x = neg_half_w;
            max_x = half_w;
        }
    } else {
        const AcknexTypesENTITY *facing_entity = self->lpVtbl->get_entity(self);

        if ((((u32)facing_entity->flags >> K22_ENTITY_FLAG_FACING_BIT) & 1U) != 0U) {
            max_x = (half_w <= half_h) ? half_h : half_w;
            min_x = -max_x;
        }
    }

    switch (corner_index) {
    case 0U:
        out_corner->x = min_x;
        out_corner->y = neg_half_w;
        out_corner->z = neg_half_h;
        break;
    case 1U:
        out_corner->x = min_x;
        out_corner->y = neg_half_w;
        out_corner->z = half_h;
        break;
    case 2U:
        out_corner->x = min_x;
        out_corner->y = half_w;
        out_corner->z = half_h;
        break;
    case 3U:
        out_corner->x = min_x;
        out_corner->y = half_w;
        out_corner->z = neg_half_h;
        break;
    case 4U:
        out_corner->x = max_x;
        out_corner->y = neg_half_w;
        out_corner->z = neg_half_h;
        break;
    case 5U:
        out_corner->x = max_x;
        out_corner->y = neg_half_w;
        out_corner->z = half_h;
        break;
    case 6U:
        out_corner->x = max_x;
        out_corner->y = half_w;
        out_corner->z = half_h;
        break;
    case 7U:
        out_corner->x = max_x;
        out_corner->y = half_w;
        out_corner->z = neg_half_h;
        break;
    default:
        break;
    }
}

/* Resets the collider proxy vtable to MeshColliderProxy and releases all ODE and mesh resources. */
void K22_THISCALL CCollisionBsp_DestructColliderProxyBase(K22ColliderProxy *self)
{
    self->lpVtbl = &s_mesh_collider_proxy_vtbl;
    CCollisionBsp_ReleaseColliderResources(self);
}

/* Scalar deleting destructor for MeshColliderProxy: releases resources and optionally frees self. */
void *K22_THISCALL CCollisionBsp_ScalarDeletingDtor_MeshColliderProxy(
    K22ColliderProxy *self,
    u8 dtor_flags)
{
    self->lpVtbl = &s_mesh_collider_proxy_vtbl;
    CCollisionBsp_ReleaseColliderResources(self);
    if ((dtor_flags & K22_COLLIDER_DTOR_FREE_BIT) != 0U) {
        free(self);
    }
    return self;
}

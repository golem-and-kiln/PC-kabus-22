/* BSP leaf collider range/vector ops, terrain grid overlap queries, and point-contact events. */
#include "collision/bsp_colliders_ops.h"

#include <stdlib.h>
#include <string.h>

static const void *const s_std_length_error_vtable[2] = {
    (const void *)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static const void *const s_length_error_throw_info[4] = {
    NULL,
    (const void *)CRT_FreeStdStringStorage,
    NULL,
    NULL
};

static const K22ColliderProxyVtbl s_sphere_collision_proxy_vtbl = {
    NULL,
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

/* Resolves and caches the entity pointer inside a collider target reference. */
static K22ColliderEntityView *resolve_target_entity(K22ColliderEntityRef *target_ref)
{
    if (target_ref->entity == NULL) {
        target_ref->entity = (K22ColliderEntityView *)CWorldEntityMgr_ResolveEntityHandle(
            target_ref->entity_handle);
    }
    return target_ref->entity;
}

/* Throws MSVC std::length_error("vector<T> too long") for vector overflow. */
static void throw_vector_too_long_error(void)
{
    K22StdString msg_str;
    K22StdLogicError exc;

    msg_str.res = K22_STD_STRING_SSO_INIT;
    msg_str.size = 0U;
    msg_str.storage.inline_buf[0] = '\0';
    CRT_StringAssignCharBuffer(&msg_str, "vector<T> too long", 18U);
    CRT_ConstructExceptionWithString(&exc, &msg_str);
    exc.vtable = s_std_length_error_vtable;
    crt_CxxThrowException_8(&exc, s_length_error_throw_info);
}

/* Clamps a terrain grid index to [0, max_coord] while handling negative max_coord identically to x86. */
static s32 clamp_grid_coord(s32 coord, s32 max_coord)
{
    s32 clamped = (coord <= max_coord) ? coord : max_coord;

    if (clamped < 0) {
        return 0;
    }
    if (coord > max_coord) {
        return max_coord;
    }
    return coord;
}

/* Records a point contact hit on trace and triggers EVENT_SHOOT if enabled. */
static void record_point_contact_and_trigger_event(
    K22BspTraceState *trace,
    K22ColliderProxy *collider,
    K22ColliderEntityView *entity,
    u8 *shoot_triggered,
    u8 mark_triggered)
{
    trace->hit_found = 1U;
    trace->hit_entity = collider->lpVtbl->get_entity_alt(collider);

    if (trace->activate_shoot != 0U &&
        *shoot_triggered == 0U &&
        ((((u32)entity->base.emask >> K22_EVENT_ENABLE_SHOOT_BIT) & 1U) != 0U)) {
        if (mark_triggered != 0U) {
            *shoot_triggered = 1U;
        }
        CCScriptVM_TriggerEntityEventWithContext(
            entity->base.event,
            (s32)(uintptr_t)entity,
            trace->event_context_arg,
            K22_COLLIDER_EVENT_SHOOT_CTX);
    }
}

/* Destroys all 64-byte BSP leaf collider entries in [first, last). */
void K22_COM_CALL CCollisionBsp_DestroyBspCollider64Range(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last)
{
    K22BspLeafCollider *cursor = first;

    while (cursor != last) {
        CCollisionBsp_DestroyBspLeafCollider(cursor);
        cursor += 1;
    }
}

/* Returns the decompressed PVS bitset for leaf, or the default global bitset for leaf 0. */
u8 *CCollisionBsp_Thunk_DecompressLeafPvs(
    const K22WmbBspLeaf *leaf,
    const K22BspLevelAsset *level_asset)
{
    const K22WmbLevelData *level_data = level_asset->level_data;

    if (leaf == level_data->leaves_as_nodes) {
        return (u8 *)(uintptr_t)&g_bsp_state_42;
    }
    return CWorldEntityMgr_DecompressLeafPvs(leaf->vis_ptr, level_asset);
}

/* Destroys every BSP leaf collider in vec, frees the backing buffer, and resets pointers. */
void K22_THISCALL CCollisionBsp_DestroyAllBspLeafColliders(K22BspLeafColliderVector *self)
{
    K22BspLeafCollider *cursor = self->first;

    if (cursor != NULL) {
        K22BspLeafCollider *last = self->last;

        while (cursor != last) {
            CCollisionBsp_DestroyBspLeafCollider(cursor);
            cursor += 1;
        }
        free(self->first);
    }
    self->first = NULL;
    self->last = NULL;
    self->end = NULL;
}

/* Exception cleanup funclet for InsertBspCollider64VectorRange: destroys range, frees buffer, and rethrows. */
void CCollisionBsp_CatchInsertBspCollider64(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last)
{
    CCollisionBsp_DestroyBspCollider64Range(first, last);
    free(first);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Constructs a sphere collision proxy by initializing the AABB base and assigning its vtable. */
K22ColliderProxy *K22_THISCALL CCollisionBsp_ConstructSphereCollisionProxy(
    K22ColliderProxy *self,
    K22ColliderEntityRef *entity_ref)
{
    Acknex_InitCollisionAABBProxy(self, entity_ref);
    self->lpVtbl = &s_sphere_collision_proxy_vtbl;
    return self;
}

/* Exception cleanup funclet for InsertBspCollider64VectorRange: destroys partial range and rethrows. */
void CCollisionBsp_CatchInsertBspCollider64Rethrow(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last)
{
    CCollisionBsp_DestroyBspCollider64Range(first, last);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Releases the global BSP leaf collider vector and clears active level BSP state pointers. */
u8 CCollisionBsp_ReleaseGlobalBspColliders(void)
{
    K22BspLeafColliderVector *colliders = (K22BspLeafColliderVector *)(uintptr_t)g_bsp_state_109;

    g_bsp_state_111 = 0U;
    g_bsp_state_110 = 0U;
    if (colliders != NULL) {
        CCollisionBsp_DestroyAllBspLeafColliders(colliders);
        free(colliders);
    }
    return 1U;
}

/* Returns 1 if the target entity is collidable against terrain/world trace flags, or 0 if skipped. */
u32 CCollisionBsp_CanEntityCollideWithTerrain(
    K22ColliderEntityRef *target_ref,
    const K22BspTraceState *trace)
{
    K22ColliderEntityView *entity;
    u32 asset_type_flags;
    u32 is_passable;

    resolve_target_entity(target_ref);
    entity = resolve_target_entity(target_ref);
    asset_type_flags = entity->asset->flags & K22_ASSET_TYPE_MESH_MASK;
    is_passable = ((u32)entity->base.flags >> K22_ENTITY_FLAG_PASSABLE_BIT) & 1U;

    if (asset_type_flags != 0U && trace->ignore_passents == 0U && is_passable != 0U) {
        return 0U;
    }

    entity = resolve_target_entity(target_ref);
    asset_type_flags = entity->asset->flags & K22_ASSET_TYPE_MESH_MASK;
    if (asset_type_flags == 0U && trace->ignore_passable == 0U && is_passable != 0U) {
        return 0U;
    }

    return 1U;
}

/* Tests whether trace->ray_start lies inside collider (BSP submodel or AABB) and triggers shoot event. */
void CCollisionBsp_TestPointColliderContactAndTriggerEvent(
    K22BspTraceState *trace,
    K22ColliderProxy *collider,
    K22ColliderEntityRef *target_ref,
    u8 *shoot_triggered)
{
    K22ColliderEntityView *entity = resolve_target_entity(target_ref);
    K22Vec3f local_point = trace->ray_start;

    if (collider->lpVtbl->get_asset_type_flags(collider) == K22_COLLIDER_SHAPE_SUBMODEL_BSP) {
        if (CCollisionBsp_CheckPointBspContentsSolid(collider, &local_point) != 0U) {
            record_point_contact_and_trigger_event(trace, collider, entity, shoot_triggered, 1U);
        }
    } else {
        K22Vec3f collider_pos;

        collider->lpVtbl->get_position(collider, &collider_pos);
        local_point.x -= collider_pos.x;
        local_point.y -= collider_pos.y;
        local_point.z -= collider_pos.z;

        if (CCollisionBsp_IsPointInsideAABB(collider->lpVtbl->get_bounds(collider), &local_point) != 0U) {
            record_point_contact_and_trigger_event(trace, collider, entity, shoot_triggered, 0U);
        }
    }
}

/* Throws std::length_error("vector<T> too long") for terrain cell vector overflow. */
void CCollisionBsp_ThrowTerrainCellVectorLengthError(void)
{
    throw_vector_too_long_error();
}

/* Throws std::length_error("vector<T> too long") for BSP collider vector overflow. */
void CCollisionBsp_ThrowBspColliderVectorLengthError(void)
{
    throw_vector_too_long_error();
}

/* Inserts count copies of *value_ptr at position where inside the terrain cell index vector. */
void K22_THISCALL CCollisionBsp_InsertTerrainCellVectorRange(
    K22Uint32Vector *self,
    u32 *where,
    u32 count,
    const u32 *value_ptr)
{
    u32 fill_value = *value_ptr;
    u32 current_cap;
    u32 current_size;

    if (count == 0U) {
        return;
    }

    current_cap = (self->first == NULL) ? 0U : (u32)(self->end - self->first);
    current_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);
    if ((K22_VEC_MAX_DWORDS - current_size) < count) {
        CCollisionBsp_ThrowTerrainCellVectorLengthError();
    }

    current_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);
    if (current_cap < (current_size + count)) {
        u32 half_cap = current_cap >> 1U;
        u32 new_cap = ((K22_VEC_MAX_DWORDS - half_cap) < current_cap)
            ? 0U
            : (current_cap + half_cap);
        u32 *new_buf;
        size_t prefix_count;
        u32 *after_fill;
        size_t suffix_count;
        u32 old_size;

        if (new_cap < (current_size + count)) {
            new_cap = current_size + count;
        }
        new_buf = (u32 *)crt_operator_new(new_cap * (u32)sizeof(u32));
        prefix_count = (size_t)(where - self->first);
        memmove(new_buf, self->first, prefix_count * sizeof(u32));
        after_fill = CPhysicsOde_FillDwordRange(new_buf + prefix_count, count, &fill_value);
        suffix_count = (size_t)(self->last - where);
        memmove(after_fill, where, suffix_count * sizeof(u32));

        old_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);
        if (self->first != NULL) {
            free(self->first);
        }
        self->end = new_buf + new_cap;
        self->last = new_buf + old_size + count;
        self->first = new_buf;
    } else {
        u32 tail_count = (u32)(self->last - where);

        if (tail_count < count) {
            CRT_CopyDwordRangeTail(where, self->last, where + count);
            CPhysicsOde_FillDwordRange(self->last, count - tail_count, &fill_value);
            self->last += count;
            CPhysicsOde_FillDwordVectorRange(where, self->last - count, &fill_value);
        } else {
            u32 *old_last = self->last;
            u32 *split = old_last - count;

            self->last = CRT_CopyDwordRangeTail(split, old_last, old_last);
            CRT_CopyDwordRangeBackward(where, split, old_last);
            CPhysicsOde_FillDwordVectorRange(where, where + count, &fill_value);
        }
    }
}

/* Deep-copies a 64-byte BSP leaf collider (index vectors, geoms, and bounding box) and returns self. */
K22BspLeafCollider *K22_THISCALL CCollisionBsp_CopyBspColliderVector(
    K22BspLeafCollider *self,
    const K22BspLeafCollider *other)
{
    CCollisionBsp_CopyBspIndexVector(&self->primary_indices, &other->primary_indices);
    CCollisionBsp_CopyBspIndexVector(&self->secondary_indices, &other->secondary_indices);
    self->primary_geom = other->primary_geom;
    self->secondary_geom = other->secondary_geom;
    self->bmin = other->bmin;
    self->bmax = other->bmax;
    return self;
}

/* Resizes the terrain cell vector to new_size elements, padding new entries with fill_value. */
void K22_THISCALL CCollisionBsp_ResizeTerrainCellVector(
    K22Uint32Vector *self,
    u32 new_size,
    u32 fill_value)
{
    u32 current_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);

    if (current_size < new_size) {
        CCollisionBsp_InsertTerrainCellVectorRange(
            self,
            self->last,
            new_size - current_size,
            &fill_value);
        return;
    }

    if (self->first != NULL && new_size < current_size) {
        u32 *new_last = self->first + new_size;

        if (new_last != self->last) {
            self->last = (u32 *)memmove(new_last, self->last, 0U);
        }
    }
}

/* Collects all terrain grid cell indices overlapping world_aabb into out_cell_indices. */
u8 K22_THISCALL CCollisionBsp_CollectOverlappingTerrainGridCells(
    K22TerrainCollider *self,
    const K22Aabb *world_aabb,
    K22Uint32Vector *out_cell_indices)
{
    K22ColliderProxy *proxy = &self->base;
    const K22Aabb *local_bounds;
    K22Vec3f terrain_pos;
    f32 terrain_min_z;
    f32 terrain_max_z;
    f32 q_min_x;
    f32 q_min_y;
    f32 q_max_x;
    f32 q_max_y;
    f32 center_x;
    f32 center_y;
    f32 shift_x;
    f32 shift_y;
    s32 cell_stride;
    s32 min_col;
    s32 max_col;
    s32 min_row;
    s32 max_row;
    s32 max_col_limit;
    s32 max_row_limit;
    s32 row;
    s32 col;

    local_bounds = proxy->lpVtbl->get_bounds(proxy);
    proxy->lpVtbl->get_position(proxy, &terrain_pos);
    terrain_min_z = terrain_pos.z + local_bounds->min.z;

    local_bounds = proxy->lpVtbl->get_bounds(proxy);
    proxy->lpVtbl->get_position(proxy, &terrain_pos);
    terrain_max_z = terrain_pos.z + local_bounds->max.z;

    if (world_aabb->min.z > terrain_max_z || world_aabb->max.z < terrain_min_z) {
        return 0U;
    }

    q_min_x = world_aabb->min.x;
    q_min_y = world_aabb->min.y;
    q_max_x = world_aabb->max.x;
    q_max_y = world_aabb->max.y;

    center_y = (q_max_y - q_min_y) / K22_TERRAIN_GRID_HALF_DIV + q_min_y;
    center_x = (q_max_x - q_min_x) / K22_TERRAIN_GRID_HALF_DIV + q_min_x;

    proxy->lpVtbl->get_position(proxy, &terrain_pos);
    local_bounds = proxy->lpVtbl->get_bounds(proxy);
    shift_y = (local_bounds->max.y + (terrain_pos.y - center_y)) * K22_TERRAIN_GRID_NEG_SCALE - center_y;

    local_bounds = proxy->lpVtbl->get_bounds(proxy);
    shift_x = (local_bounds->min.x + (terrain_pos.x - center_x)) * K22_TERRAIN_GRID_NEG_SCALE - center_x;

    q_min_x += shift_x;
    q_min_y += shift_y;
    q_max_x += shift_x;
    q_max_y += shift_y;

    cell_stride = ACK_INT_FROM_VAR(*g_ack_terrain_cell_size);
    min_col = (s32)(q_min_x / self->cell_scale_x) / cell_stride;
    max_col = (s32)(q_max_x / self->cell_scale_x) / cell_stride;
    min_row = (s32)(-(q_min_y / self->cell_scale_y)) / cell_stride;
    max_row = (s32)(-(q_max_y / self->cell_scale_y)) / cell_stride;

    max_col_limit = self->grid_cols - 1;
    min_col = clamp_grid_coord(min_col, max_col_limit);
    max_col = clamp_grid_coord(max_col, max_col_limit);

    max_row_limit = self->grid_rows - 1;
    min_row = clamp_grid_coord(min_row, max_row_limit);
    max_row = clamp_grid_coord(max_row, max_row_limit);

    if (max_col < min_col) {
        s32 swap_col = min_col;
        min_col = max_col;
        max_col = swap_col;
    }
    if (max_row < min_row) {
        s32 swap_row = min_row;
        min_row = max_row;
        max_row = swap_row;
    }

    for (row = min_row; row <= max_row; ++row) {
        for (col = min_col; col <= max_col; ++col) {
            u32 cell_idx = (u32)(self->grid_cols * row + col);
            u32 cur_size = (out_cell_indices->first == NULL)
                ? 0U
                : (u32)(out_cell_indices->last - out_cell_indices->first);

            if (out_cell_indices->first != NULL &&
                cur_size < (u32)(out_cell_indices->end - out_cell_indices->first)) {
                *out_cell_indices->last = cell_idx;
                out_cell_indices->last += 1;
            } else {
                CPhysicsOde_InsertDwordVectorRange(
                    out_cell_indices,
                    out_cell_indices->last,
                    1U,
                    &cell_idx);
            }
        }
    }

    return 1U;
}

/* Destroys all ODE geoms for terrain grid cells, clears the cell vector, and destroys geom_space. */
void K22_THISCALL CCollisionBsp_DestroyTerrainCellGeoms(K22TerrainCollider *self)
{
    s32 cell_index = 0;

    while (1) {
        s32 cell_count = (self->cell_geoms.first == NULL)
            ? 0
            : (s32)(self->cell_geoms.last - self->cell_geoms.first);

        if (cell_index >= cell_count) {
            break;
        }
        mw_proc_00585030((void *)(uintptr_t)self->cell_geoms.first[cell_index]);
        cell_index += 1;
    }

    CCollisionBsp_ResizeTerrainCellVector(&self->cell_geoms, 0U, 0U);
    if (self->geom_space != NULL) {
        mw_proc_00585030(self->geom_space);
        self->geom_space = NULL;
    }
}

/* Copy-constructs count BSP leaf collider entries starting at dst from src. */
void CCollisionBsp_FillConstructBspLeafColliderRange(
    K22BspLeafCollider *dst,
    u32 count,
    const K22BspLeafCollider *src)
{
    K22BspLeafCollider *cursor = dst;
    u32 remaining = count;

    while (remaining > 0U) {
        if (cursor != NULL) {
            CCollisionBsp_CopyBspColliderVector(cursor, src);
        }
        remaining -= 1U;
        cursor += 1;
    }
}

/* Copy-constructs BSP leaf collider entries from [first, last) into dst and returns the new end. */
K22BspLeafCollider *CCollisionBsp_ConstructBspLeafColliderRange(
    const K22BspLeafCollider *first,
    const K22BspLeafCollider *last,
    K22BspLeafCollider *dst)
{
    const K22BspLeafCollider *src = first;
    K22BspLeafCollider *out = dst;

    while (src != last) {
        if (out != NULL) {
            CCollisionBsp_CopyBspColliderVector(out, src);
        }
        out += 1;
        src += 1;
    }
    return out;
}

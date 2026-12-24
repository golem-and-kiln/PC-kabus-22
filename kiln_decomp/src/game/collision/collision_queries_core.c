/* Collision AABB bounds helpers, collider proxy geometry queries, BSP lightmap sampling, and BSP collision state loader. */

#include "collision/collision_queries_core.h"
#include <string.h>

static s32 read_texinfo_ambient_bias(const K22WmbTexInfo *texinfo)
{
    s32 ambient_bias = 0;

    memcpy(&ambient_bias, &texinfo->anim_a, sizeof(ambient_bias));
    return ambient_bias;
}

static u32 read_texinfo_meta_flags(const K22WmbTexInfo *texinfo)
{
    u32 meta_flags = 0U;

    memcpy(&meta_flags, &texinfo->anim_b, sizeof(meta_flags));
    return meta_flags;
}

/* Returns 1 if the entity has the PASSABLE flag set, 0 otherwise. */
u32 CCollisionBsp_IsEntityPassable(const AcknexTypesENTITY *entity)
{
    return ((u32)entity->flags >> K22_COLLISION_PASSABLE_BIT_SHIFT) & 1U;
}

/* Copies a 32-bit element range [first, last) into uninitialized storage at dst. */
u32 *CCollisionBsp_UninitializedCopyDwordVectorRange(const u32 *first, const u32 *last, u32 *dst)
{
    for (; first != last; first += 1) {
        if (dst != NULL) {
            *dst = *first;
        }
        dst += 1;
    }
    return dst;
}

/* Resets an AABB to inverted sentinel bounds before incremental point expansion. */
void K22_THISCALL CCollisionBsp_ResetAABBInverted(K22Aabb *bounds)
{
    bounds->min.x = K22_COLLISION_AABB_INF_POS;
    bounds->min.y = K22_COLLISION_AABB_INF_POS;
    bounds->min.z = K22_COLLISION_AABB_INF_POS;
    bounds->max.x = K22_COLLISION_AABB_INF_NEG;
    bounds->max.y = K22_COLLISION_AABB_INF_NEG;
    bounds->max.z = K22_COLLISION_AABB_INF_NEG;
}

/* Sets and clamps the active mesh animation frame index on a collider proxy. */
void K22_THISCALL CCollisionBsp_SetActiveMeshFrameIndex(K22ColliderProxy *self, s32 frame_index)
{
    K22CollisionOwnerEntity *owner;

    self->lpVtbl->ensure_owner_entity(self);
    self->frame_index = frame_index;
    self->frame_dirty = 1U;
    self->shape_type = -1;
    owner = self->lpVtbl->get_owner_entity(self);
    if (self->frame_index >= owner->asset->model_data->num_frames) {
        owner = self->lpVtbl->get_owner_entity(self);
        self->frame_index = owner->asset->model_data->num_frames - 1;
        return;
    }
    if (self->frame_index < 0) {
        self->frame_index = 0;
    }
}

/* Constructs an axis-aligned bounding box centered at center with half-extent radius. */
void K22_THISCALL CCollisionBsp_SetAabbFromCenterAndRadius(
    K22Aabb *out_bounds,
    const K22Vec3f *center,
    f32 radius)
{
    out_bounds->min.x = center->x - radius;
    out_bounds->min.y = center->y - radius;
    out_bounds->min.z = center->z - radius;
    out_bounds->max.x = center->x + radius;
    out_bounds->max.y = center->y + radius;
    out_bounds->max.z = center->z + radius;
}

/* Expands an AABB in-place to enclose the given 3D point. */
void K22_THISCALL CCollisionBsp_ExpandAABBWithPoint(K22Aabb *bounds, const K22Vec3f *point)
{
    if (bounds->max.x < point->x) {
        bounds->max.x = point->x;
    }
    if (bounds->max.y < point->y) {
        bounds->max.y = point->y;
    }
    if (bounds->max.z < point->z) {
        bounds->max.z = point->z;
    }
    if (point->x < bounds->min.x) {
        bounds->min.x = point->x;
    }
    if (point->y < bounds->min.y) {
        bounds->min.y = point->y;
    }
    if (point->z < bounds->min.z) {
        bounds->min.z = point->z;
    }
}

/* Returns 1 if point lies inclusively inside bounds, 0 otherwise. */
u8 K22_THISCALL CCollisionBsp_IsPointInsideAABB(const K22Aabb *bounds, const K22Vec3f *point)
{
    if (point->x >= bounds->min.x && point->x <= bounds->max.x &&
        point->y >= bounds->min.y && point->y <= bounds->max.y &&
        point->z >= bounds->min.z && point->z <= bounds->max.z) {
        return 1U;
    }
    return 0U;
}

/* Copies position and rotation from the active primary geom to the proxy's secondary ODE geom. */
void *K22_THISCALL CCollisionBsp_SyncProxyGeomTransform(K22ColliderProxy *self)
{
    void *src_geom = NULL;
    const f32 *pos;
    const K22Mat4x3 *rot;

    if (self->lpVtbl->is_entity_passable(self) == 0U &&
        self->lpVtbl->get_triangle_count(self) != 0) {
        src_geom = self->lpVtbl->get_primary_geom(self);
    }
    pos = mw_proc_005850d0(src_geom);
    mw_proc_00585060(self->ode_geom_secondary, pos[0], pos[1], pos[2]);

    src_geom = NULL;
    if (self->lpVtbl->is_entity_passable(self) == 0U &&
        self->lpVtbl->get_triangle_count(self) != 0) {
        src_geom = self->lpVtbl->get_primary_geom(self);
    }
    rot = mw_proc_005850e0(src_geom);
    mw_proc_005850a0(self->ode_geom_secondary, rot);
    return self->ode_geom_secondary;
}

/* Tests whether a sphere at point with radius overlaps the proxy's bounding sphere. */
u32 K22_THISCALL CCollisionBsp_TestSphereOverlap(
    K22ColliderProxy *self,
    const K22Vec3f *point,
    f32 radius)
{
    f32 combined_radius = self->lpVtbl->get_bounding_radius(self) + radius;
    f32 max_dist_sq = combined_radius * combined_radius;
    const f32 *geom_pos = mw_proc_005850d0(self->lpVtbl->get_primary_geom_alt(self));
    f32 delta_x = point->x - geom_pos[0];
    f32 delta_y = point->y - geom_pos[1];
    f32 delta_z = point->z - geom_pos[2];
    f32 dist_sq = (delta_x * delta_x) + (delta_y * delta_y) + (delta_z * delta_z);

    return (dist_sq <= max_dist_sq) ? 1U : 0U;
}

/* Returns 1 if two axis-aligned bounding boxes overlap on all three axes, 0 otherwise. */
u8 K22_THISCALL CCollisionBsp_TestAABBOverlap(const K22Aabb *bounds_a, const K22Aabb *bounds_b)
{
    if ((bounds_b->min.x - bounds_a->max.x) <= 0.0f &&
        (bounds_b->max.x - bounds_a->min.x) >= 0.0f &&
        (bounds_b->min.y - bounds_a->max.y) <= 0.0f &&
        (bounds_b->max.y - bounds_a->min.y) >= 0.0f &&
        (bounds_b->min.z - bounds_a->max.z) <= 0.0f &&
        (bounds_b->max.z - bounds_a->min.z) >= 0.0f) {
        return 1U;
    }
    return 0U;
}

/* Retrieves the active world BSP level bounding box, falling back to +/-100000 when inverted. */
void CCollisionBsp_GetWorldBspBoundingBox(K22Aabb *out_bounds)
{
    const K22CollisionAssetDesc *level_asset = (const K22CollisionAssetDesc *)(uintptr_t)g_bsp_state_111;

    out_bounds->min.x = K22_COLLISION_AABB_INF_POS;
    out_bounds->min.y = K22_COLLISION_AABB_INF_POS;
    out_bounds->min.z = K22_COLLISION_AABB_INF_POS;
    out_bounds->max.x = K22_COLLISION_AABB_INF_NEG;
    out_bounds->max.y = K22_COLLISION_AABB_INF_NEG;
    out_bounds->max.z = K22_COLLISION_AABB_INF_NEG;

    if (level_asset != NULL) {
        out_bounds->max = level_asset->max_bounds;
        out_bounds->min = level_asset->min_bounds;
        if (out_bounds->min.x > out_bounds->max.x &&
            out_bounds->min.y > out_bounds->max.y &&
            out_bounds->min.z > out_bounds->max.z) {
            out_bounds->min.x = K22_COLLISION_WORLD_FALLBACK_MIN;
            out_bounds->min.y = K22_COLLISION_WORLD_FALLBACK_MIN;
            out_bounds->min.z = K22_COLLISION_WORLD_FALLBACK_MIN;
            out_bounds->max.x = K22_COLLISION_WORLD_FALLBACK_MAX;
            out_bounds->max.y = K22_COLLISION_WORLD_FALLBACK_MAX;
            out_bounds->max.z = K22_COLLISION_WORLD_FALLBACK_MAX;
        }
    }
}

/* Checks whether the trace origin and target entity trigger spheres overlap. */
u8 CCollisionBsp_TestEntityBoundingSphereOverlap(
    const K22CollisionSweptTrace *trace,
    const AcknexTypesENTITY *target_entity,
    K22ColliderProxy *proxy)
{
    K22Vec3f world_pos;
    const K22Vec3f *pos_ptr;
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;
    f32 dist_sq;
    f32 src_range;
    f32 dst_range;
    f32 combined_sq;

    if (trace->use_sphere_overlap == 0U) {
        return 0U;
    }
    if ((target_entity->emask & ENABLE_TRIGGER) == 0) {
        return 0U;
    }

    pos_ptr = proxy->lpVtbl->get_world_pos(proxy, &world_pos);
    delta_x = trace->ray_start.x - pos_ptr->x;
    delta_y = trace->ray_start.y - pos_ptr->y;
    delta_z = trace->ray_start.z - pos_ptr->z;
    dist_sq = (delta_x * delta_x) + (delta_y * delta_y) + (delta_z * delta_z);

    src_range = (f32)trace->source_entity->trigger_range / ACKNEX_FIXED_SCALE_F;
    dst_range = (f32)target_entity->trigger_range / ACKNEX_FIXED_SCALE_F;
    combined_sq = (src_range * src_range) + (dst_range * dst_range);

    return (dist_sq < combined_sq) ? 1U : 0U;
}

/* Finds the index of the scaled mesh vertex closest to target_pos. */
s32 K22_THISCALL CCollisionBsp_FindClosestMeshVertexIndex(
    K22ColliderProxy *self,
    const K22Vec3f *target_pos)
{
    K22Vec3f scale;
    s32 best_index = 0;
    f32 best_dist_sq = K22_COLLISION_FLT_MAX;
    s32 vert_count;
    s32 index;

    self->lpVtbl->get_entity_scale(self, &scale);
    vert_count = self->lpVtbl->get_vertex_count(self);
    for (index = 0; index < vert_count; index += 1) {
        K22Vec3f vertex;
        f32 delta_x;
        f32 delta_y;
        f32 delta_z;
        f32 dist_sq;

        self->lpVtbl->get_vertex(self, index, &vertex);
        vertex.x *= scale.x;
        vertex.y *= scale.y;
        vertex.z *= scale.z;

        delta_x = target_pos->x - vertex.x;
        delta_y = target_pos->y - vertex.y;
        delta_z = target_pos->z - vertex.z;
        dist_sq = (delta_x * delta_x) + (delta_y * delta_y) + (delta_z * delta_z);
        if (dist_sq < best_dist_sq) {
            best_dist_sq = dist_sq;
            best_index = index;
        }
    }
    return best_index;
}

/* Applies a 3x3 rotation (padded to ODE 3x4) and position to both primary and collision ODE geoms. */
void K22_THISCALL CCollisionBsp_UpdatePrimaryAndSecondaryGeomTransforms(
    K22ColliderProxy *self,
    const K22Mat4x3 *rot_mat,
    const K22Vec3f *pos)
{
    K22Mat4x3 ode_rot;

    ode_rot.m[0][0] = rot_mat->m[0][0];
    ode_rot.m[0][1] = rot_mat->m[0][1];
    ode_rot.m[0][2] = rot_mat->m[0][2];
    ode_rot.m[0][3] = 0.0f;
    ode_rot.m[1][0] = rot_mat->m[1][0];
    ode_rot.m[1][1] = rot_mat->m[1][1];
    ode_rot.m[1][2] = rot_mat->m[1][2];
    ode_rot.m[1][3] = 0.0f;
    ode_rot.m[2][0] = rot_mat->m[2][0];
    ode_rot.m[2][1] = rot_mat->m[2][1];
    ode_rot.m[2][2] = rot_mat->m[2][2];
    ode_rot.m[2][3] = 0.0f;

    if (self->lpVtbl->get_primary_geom(self) != NULL) {
        mw_proc_00585060(self->lpVtbl->get_primary_geom(self), pos->x, pos->y, pos->z);
        mw_proc_005850a0(self->lpVtbl->get_primary_geom(self), &ode_rot);
    }
    if (self->lpVtbl->get_collision_geom(self) != NULL) {
        mw_proc_00585060(self->lpVtbl->get_collision_geom(self), pos->x, pos->y, pos->z);
        mw_proc_005850a0(self->lpVtbl->get_collision_geom(self), &ode_rot);
    }
}

/* Samples lightmap color and texture metadata at (u_coord, v_coord) on a hit BSP surface. */
void CCollisionBsp_SampleBspFaceLightmap(
    K22CollisionTraceHit *hit_out,
    const void *bsp_data,
    const WmbLoaderK22WmbSurface *surface,
    const K22WmbTexInfo *texinfo,
    s32 u_coord,
    s32 v_coord)
{
    const K22WmbLevelData *level_data = (const K22WmbLevelData *)bsp_data;
    s32 ambient_bias = read_texinfo_ambient_bias(texinfo);
    u32 shift;

    hit_out->hit_tex_flags = read_texinfo_meta_flags(texinfo);
    hit_out->hit_texture = texinfo->texture;

    if ((surface->flags & K22_COLLISION_SURF_UNLIT_FLAG) != 0U) {
        hit_out->light_r = ambient_bias;
        hit_out->light_g = ambient_bias;
        hit_out->light_b = ambient_bias;
        hit_out->light_avg = ambient_bias;
        return;
    }

    if (surface->samples == NULL) {
        hit_out->light_r = 0;
        hit_out->light_g = 0;
        hit_out->light_b = 0;
        hit_out->light_avg = 0;
        return;
    }

    shift = (u32)surface->lightmap_shift & K22_COLLISION_LMAP_SHIFT_MASK;
    if (level_data->lightmap_bytespp == 3) {
        s32 pixel_offset = (((v_coord >> shift) * K22_COLLISION_LMAP_ROW_STRIDE) + (u_coord >> shift)) * 3;
        const u8 *pixel = surface->lightmap_pixels + pixel_offset;

        hit_out->light_r = (s32)pixel[0] + ambient_bias;
        hit_out->light_g = (s32)pixel[1] + ambient_bias;
        hit_out->light_b = (s32)pixel[2] + ambient_bias;
        hit_out->light_avg = ((s32)pixel[0] + (s32)pixel[1] + (s32)pixel[2]) / 3;
        return;
    }

    if (level_data->lightmap_bytespp == 2) {
        s32 pixel_index = ((v_coord >> shift) * K22_COLLISION_LMAP_ROW_STRIDE) + (u_coord >> shift);
        const u16 *pixel16 = ((const u16 *)surface->lightmap_pixels) + pixel_index;
        const u8 *pixel_bytes = (const u8 *)pixel16;
        s32 red_val = (s32)(pixel_bytes[0] & K22_COLLISION_LMAP_RGB565_R_MASK) * 8 + ambient_bias;
        s32 green_val = (s32)((*pixel16 >> K22_COLLISION_LMAP_RGB565_G_SHIFT) & K22_COLLISION_LMAP_RGB565_G_MASK) + ambient_bias;
        s32 blue_val = (s32)(pixel_bytes[1] & K22_COLLISION_LMAP_RGB565_B_MASK) + ambient_bias;

        hit_out->light_r = red_val;
        hit_out->light_g = green_val;
        hit_out->light_b = blue_val;
        hit_out->light_avg = (red_val + blue_val + green_val) / 3;
        return;
    }

    {
        s32 row_stride = (surface->extents[0] >> shift) + 1;
        const u8 *sample_ptr = surface->samples + (row_stride * (v_coord >> shift)) + (u_coord >> shift);
        s32 intensity = (s32)(*sample_ptr) + ambient_bias;

        hit_out->light_r = intensity;
        hit_out->light_g = intensity;
        hit_out->light_b = intensity;
        hit_out->light_avg = intensity;
    }
}

/* EH cleanup funclet for CopyBspIndexVector: releases partially constructed vector and rethrows. */
void CCollisionBsp_CatchCopyBspIndexVector(K22Uint32Vector *vec)
{
    CPhysicsOde_TidyPolyVector(vec);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Tests whether a world-space point falls inside solid BSP contents for a submodel proxy. */
bool K22_THISCALL CCollisionBsp_CheckPointBspContentsSolid(
    K22ColliderProxy *self,
    const K22Vec3f *world_pos)
{
    K22Vec3f local_pos;
    K22WmbLevelData *level_data;
    CBspCollisionTree *bsp_tree;
    s32 contents;

    self->lpVtbl->world_to_local(self, &local_pos, world_pos);
    level_data = (K22WmbLevelData *)self->level_or_model_data;
    bsp_tree = (CBspCollisionTree *)(void *)&level_data->runtime_nodes;
    contents = CBspCollisionTree_TestPointContents(bsp_tree, 0, &local_pos);

    if (self->lpVtbl->is_entity_passable(self) == 0U) {
        return contents == K22_COLLISION_CONTENTS_PASSABLE;
    }
    return contents != K22_COLLISION_CONTENTS_EMPTY;
}

/* Deserializes runtime BSP collision region payloads from the active save buffer. */
s32 CCollisionBsp_LoadBspCollisionState(void)
{
    K22CollisionBspState *bsp = (K22CollisionBspState *)(uintptr_t)g_bsp_state_14;
    K22CollisionBspRegion *region;
    s32 serialized_bytes;
    s32 expected_bytes;
    s32 idx;

    if (bsp == NULL || bsp->region_count == 0) {
        return 0;
    }
    serialized_bytes = (s32)CSaveSystem_ReadBufferDword();
    if (serialized_bytes == 0) {
        return 0;
    }
    expected_bytes = CWorldEntityMgr_CalcBspCollisionDataSize();
    if (expected_bytes != serialized_bytes) {
        return -1;
    }

    region = bsp->regions_base;
    g_bsp_state_15 = 1U;
    for (idx = 0; idx < bsp->region_count; idx += 1) {
        s32 payload_bytes = region->count_a * K22_COLLISION_BSP_REGION_ELEM_A_BYTES +
                            region->count_b * K22_COLLISION_BSP_REGION_ELEM_B_BYTES;
        Acknex_ReadFromSaveBuffer(region->payload, (u32)payload_bytes);
        region = (K22CollisionBspRegion *)(region->payload + payload_bytes);
    }
    return 0;
}

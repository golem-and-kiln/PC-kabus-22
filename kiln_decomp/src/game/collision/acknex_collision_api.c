/* Acknex collision APIs: trace/move dispatch, ODE shape proxy builders, hit var export, and symbol removal. */

#include "collision/acknex_collision_api.h"
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp _stricmp
#else
#include <strings.h>
#define k22_stricmp strcasecmp
#endif

static const K22CollisionShapeProxyVtbl s_base_collision_object_vtbl = { 0 };
static const K22CollisionShapeProxyVtbl s_mesh_collider_proxy_vtbl = { 0 };
static const K22CollisionShapeProxyVtbl s_physics_body_proxy_vtbl = { 0 };
static const K22CollisionShapeProxyVtbl s_terrain_collider_proxy_vtbl = { 0 };
static const K22CollisionShapeProxyVtbl s_shape_proxy_vtbl = { 0 };

static f32 approx_fast_sqrt(f32 input_sq)
{
    u32 bits;
    s32 approx_bits;
    f32 result;

    memcpy(&bits, &input_sq, sizeof(bits));
    approx_bits = ((s32)(bits + K22_COLL_IEEE_NEG_ONE_BITS) >> 1) + (s32)K22_COLL_IEEE_ONE_BITS;
    memcpy(&result, &approx_bits, sizeof(result));
    return result;
}

void K22_THISCALL Acknex_ResetBaseCollisionObjectVTable(K22CollisionShapeProxy *self)
{
    self->vptr = &s_base_collision_object_vtbl;
}

f32 Acknex_UpdateTraceCollisionMargin(f32 value)
{
    return Acknex_VarToFloat((var)(value * ACKNEX_FIXED_SCALE_F));
}

K22CollisionShapeProxy *K22_THISCALL Acknex_InitCollisionAABBProxy(K22CollisionShapeProxy *self, void *collider)
{
    self->collider = collider;
    self->vptr = &s_mesh_collider_proxy_vtbl;
    self->ode_geom_a = NULL;
    self->ode_geom_b = NULL;
    self->bounds.min.x = K22_COLL_AABB_INIT_MAX;
    self->bounds.min.y = K22_COLL_AABB_INIT_MAX;
    self->bounds.min.z = K22_COLL_AABB_INIT_MAX;
    self->bounds.max.x = K22_COLL_AABB_INIT_MIN;
    self->bounds.max.y = K22_COLL_AABB_INIT_MIN;
    self->bounds.max.z = K22_COLL_AABB_INIT_MIN;
    self->ode_space = NULL;
    self->mesh_data_a = NULL;
    self->alloc_40 = 0U;
    self->mesh_data_b = NULL;
    self->alloc_48 = 0U;
    self->reserved_54 = 0U;
    CCollisionBsp_ReleaseColliderResources(self);
    return self;
}

var Acknex_TraceImpl(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos)
{
    K22Vec3f start_f;
    K22Vec3f end_f;

    if (g_level_render_ready == 0) {
        return 0;
    }

    *g_ack_in_solid = 0;
    *g_ack_in_passable = 0;
    *g_ack_on_passable = 0;
    *g_ack_result = 0;
    Acknex_DrawDispatch_DrawLine(from_pos, &start_f);
    Acknex_DrawDispatch_DrawLine(to_pos, &end_f);
    *g_ack_result = (var)CCollisionBsp_ExecuteTraceOrSonarQuery(&start_f, &end_f);
    return *g_ack_result;
}

var Acknex_CSetminmaxImpl(AcknexTypesENTITY *entity)
{
    const K22CollidableEntity *coll_ent = (const K22CollidableEntity *)entity;
    const K22EntityColliderPair *collider;
    K22CollisionShapeProxy *proxy;
    const K22Aabb *bounds;
    const K22Vec3f *center;
    f32 min_x;
    f32 min_y;
    f32 min_z;
    f32 max_x;
    f32 max_y;
    f32 max_z;

    if (coll_ent->collider_id == 0U) {
        return 0;
    }

    collider = CPhysicsOde_FindColliderByEntityId(coll_ent->collider_id);
    proxy = collider->primary_proxy;
    bounds = proxy->vptr->get_bounds(proxy);
    center = proxy->vptr->get_center(proxy);

    min_x = bounds->min.x + center->x;
    min_y = bounds->min.y + center->y;
    min_z = bounds->min.z + center->z;
    max_x = bounds->max.x + center->x;
    max_y = bounds->max.y + center->y;
    max_z = bounds->max.z + center->z;

    entity->bmin.x = (var)(min_x * ACKNEX_FIXED_SCALE_F);
    entity->bmin.y = (var)(min_y * ACKNEX_FIXED_SCALE_F);
    entity->bmin.z = (var)(min_z * ACKNEX_FIXED_SCALE_F);
    entity->bmax.x = (var)(max_x * ACKNEX_FIXED_SCALE_F);
    entity->bmax.y = (var)(max_y * ACKNEX_FIXED_SCALE_F);
    entity->bmax.z = (var)(max_z * ACKNEX_FIXED_SCALE_F);
    return ACK_VAR_FROM_INT(1);
}

void K22_THISCALL Acknex_ExportTraceHitResultToScriptVars(const K22CTraceQuery *query)
{
    g_ack_target[0] = (var)(query->target_pos.x * ACKNEX_FIXED_SCALE_F);
    g_ack_target[1] = (var)(query->target_pos.y * ACKNEX_FIXED_SCALE_F);
    g_ack_target[2] = (var)(query->target_pos.z * ACKNEX_FIXED_SCALE_F);

    g_ack_normal[0] = (var)(query->normal.x * ACKNEX_FIXED_SCALE_F);
    g_ack_normal[1] = (var)(query->normal.y * ACKNEX_FIXED_SCALE_F);
    g_ack_normal[2] = (var)(query->normal.z * ACKNEX_FIXED_SCALE_F);

    g_bsp_state_5 = (u32)(uintptr_t)query->you_entity;
    g_bsp_state_10 = query->surface_flags;
    *g_ack_in_passable = (query->in_passable != 0U) ? ACK_VAR_FROM_INT(1) : 0;
    *g_ack_on_passable = (query->on_passable != 0U && query->in_passable == 0U) ? ACK_VAR_FROM_INT(1) : 0;
    *g_ack_trace_hit = (query->trace_hit_flag != 0U) ? ACK_VAR_FROM_INT(1) : 0;

    if ((query->surface_flags & K22_COLL_TEX_SURFACE_INFO_BIT) != 0U) {
        s32 tex_fog = query->tex_fog << ACK_FIXED_SHIFT;
        s32 tex_light = query->tex_light << ACK_FIXED_SHIFT;
        s32 tex_blue = query->tex_color[0] << ACK_FIXED_SHIFT;
        s32 tex_green = query->tex_color[1] << ACK_FIXED_SHIFT;
        s32 tex_red = query->tex_color[2] << ACK_FIXED_SHIFT;

        *g_ack_tex_fog = (tex_fog > K22_COLL_TEX_COLOR_MAX_VAR) ? K22_COLL_TEX_COLOR_MAX_VAR : tex_fog;
        *g_ack_tex_light = (tex_light > K22_COLL_TEX_COLOR_MAX_VAR) ? K22_COLL_TEX_COLOR_MAX_VAR : tex_light;
        g_ack_tex_color[0] = (tex_blue > K22_COLL_TEX_COLOR_MAX_VAR) ? K22_COLL_TEX_COLOR_MAX_VAR : tex_blue;
        g_ack_tex_color[1] = (tex_green > K22_COLL_TEX_COLOR_MAX_VAR) ? K22_COLL_TEX_COLOR_MAX_VAR : tex_green;
        g_ack_tex_color[2] = (tex_red > K22_COLL_TEX_COLOR_MAX_VAR) ? K22_COLL_TEX_COLOR_MAX_VAR : tex_red;

        if ((query->tex_flags & K22_COLL_TEX_FLAG1_BIT) != 0U) {
            *g_ack_tex_flag1 = ACK_VAR_FROM_INT(1);
        }
        if ((query->tex_flags & K22_COLL_TEX_FLAG2_BIT) != 0U) {
            *g_ack_tex_flag2 = ACK_VAR_FROM_INT(1);
        }
        if ((query->tex_flags & K22_COLL_TEX_FLAG3_BIT) != 0U) {
            *g_ack_tex_flag3 = ACK_VAR_FROM_INT(1);
        }
        if ((query->tex_flags & K22_COLL_TEX_FLAG4_BIT) != 0U) {
            *g_ack_tex_flag4 = ACK_VAR_FROM_INT(1);
        }
        if ((query->tex_flags & K22_COLL_TEX_FLAG5_BIT) != 0U) {
            *g_ack_tex_flag5 = ACK_VAR_FROM_INT(1);
        }
        if ((query->tex_flags & K22_COLL_TEX_FLAG6_BIT) != 0U) {
            *g_ack_tex_flag6 = ACK_VAR_FROM_INT(1);
        }
        if ((query->tex_flags & K22_COLL_TEX_FLAG7_BIT) != 0U) {
            *g_ack_tex_flag7 = ACK_VAR_FROM_INT(1);
        }
        if ((query->tex_flags & K22_COLL_TEX_FLAG8_BIT) != 0U) {
            *g_ack_tex_flag8 = ACK_VAR_FROM_INT(1);
        }

        Acknex_SetStringValue((AcknexTypesSTRING *)(uintptr_t)g_bsp_state_11, query->tex_name);
    }
}

void K22_THISCALL Acknex_CreateOdeCollisionGeomByShapeType(K22CollisionShapeProxy *self, s32 shape_type)
{
    void *new_geom = NULL;

    if (self->ode_geom_a != NULL) {
        mw_proc_00585030(self->ode_geom_a);
        free(self->mesh_data_a);
    }
    if (self->ode_geom_b != NULL) {
        mw_proc_00585030(self->ode_geom_b);
        free(self->mesh_data_b);
    }

    switch (shape_type) {
    case K22_COLL_SHAPE_BOX: {
        K22Vec3f extents;
        const K22Aabb *bounds = self->vptr->get_bounds(self);
        void *ode_space;

        CMath_ComputeAABBExtents(bounds, &extents);
        if (extents.x <= 0.0f) {
            extents.x = K22_COLL_DEFAULT_EXTENT;
        }
        if (extents.y <= 0.0f) {
            extents.y = K22_COLL_DEFAULT_EXTENT;
        }
        if (extents.z <= 0.0f) {
            extents.z = K22_COLL_DEFAULT_EXTENT;
        }
        self->bounding_radius = AcknexApi_Vector3Length(&extents) * K22_COLL_BOX_RADIUS_SCALE;
        ode_space = self->vptr->get_ode_space(self);
        new_geom = mw_proc_0058e270(ode_space, extents.x, extents.y, extents.z);
        break;
    }

    case K22_COLL_SHAPE_SPHERE: {
        f32 radius = self->vptr->get_bounding_radius(self);
        void *ode_space;

        if (radius <= 0.0f) {
            radius = K22_COLL_DEFAULT_EXTENT;
        }
        ode_space = self->vptr->get_ode_space(self);
        new_geom = mw_proc_0058e160(ode_space, radius);
        break;
    }

    case K22_COLL_SHAPE_CYLINDER: {
        K22Vec3f extents;
        f32 max_ext;
        f32 min_ext;
        f32 mid_ext;
        f32 radius_sq;
        void *ode_space;

        CMath_ComputeAABBExtents(&self->bounds, &extents);

        max_ext = (extents.x > extents.y) ? extents.x : extents.y;
        if (extents.z > max_ext) {
            max_ext = extents.z;
        }

        min_ext = (extents.x < extents.y) ? extents.x : extents.y;
        if (extents.z < min_ext) {
            min_ext = extents.z;
        }

        mid_ext = extents.z;
        if (min_ext < extents.x && extents.x < max_ext) {
            mid_ext = extents.x;
        }
        if (min_ext < extents.y && extents.y < max_ext) {
            mid_ext = extents.y;
        }

        if (mid_ext <= 0.0f) {
            mid_ext = K22_COLL_DEFAULT_EXTENT;
        }
        if (max_ext <= 0.0f) {
            max_ext = K22_COLL_DEFAULT_EXTENT;
        }

        radius_sq = max_ext * max_ext * K22_COLL_CYL_LEN_SQ_WEIGHT +
                    mid_ext * mid_ext * K22_COLL_CYL_RAD_SQ_WEIGHT;
        self->bounding_radius = approx_fast_sqrt(radius_sq);
        ode_space = self->vptr->get_ode_space(self);
        new_geom = mw_proc_0058e2c0(ode_space, mid_ext * K22_COLL_BOX_RADIUS_SCALE, max_ext);
        break;
    }

    case K22_COLL_SHAPE_MESH_A:
    case K22_COLL_SHAPE_MESH_B:
        self->vptr->create_trimesh_data(self, &new_geom);
        self->vptr->bind_trimesh_geom(self, &self->ode_geom_b);
        break;

    default:
        break;
    }

    self->shape_type = shape_type;
    self->ode_geom_a = new_geom;
}

K22CollisionBoxProxy *K22_THISCALL Acknex_ConstructBoxCollisionProxy(K22CollisionBoxProxy *self, void *collider)
{
    Acknex_InitCollisionAABBProxy(&self->base, collider);
    self->box_extra[0] = 0U;
    self->box_extra[1] = 0U;
    self->box_extra[2] = 0U;
    self->box_extra[3] = 0U;
    self->base.vptr = &s_physics_body_proxy_vtbl;
    return self;
}

K22CollisionTerrainProxy *K22_THISCALL Acknex_InitCompoundCollisionShapeProxy(K22CollisionTerrainProxy *self, void *collider)
{
    Acknex_InitCollisionAABBProxy(&self->base, collider);
    self->base.vptr = &s_terrain_collider_proxy_vtbl;
    self->terrain_extra[0] = 0U;
    self->terrain_extra[1] = 0U;
    self->terrain_extra[2] = 0U;
    self->terrain_extra[3] = 0U;
    return self;
}

void K22_THISCALL Acknex_CollisionShapeProxyDestructor(K22CollisionShapeProxy *self)
{
    self->vptr = &s_shape_proxy_vtbl;
    CCollisionBsp_ReleaseColliderResources(self);
    CCollisionBsp_DestructColliderProxyBase(self);
}

void Acknex_ResolveIterativeCMoveSlideAndBounce(
    const K22Vec3f *move_delta,
    K22Vec3f *pos_inout,
    AcknexTypesENTITY *entity,
    u32 trace_flags)
{
    K22Vec3f slide_dir = *move_delta;
    K22Vec3f orig_dir = *move_delta;
    f32 step_dist;
    AcknexTypesENTITY *initial_you_entity;
    K22CTraceQuery query;
    f32 min_z = K22_COLL_CMOVE_SENTINEL_Z;
    s32 iter;

    CMath_NormalizeVector3(&orig_dir);
    step_dist = Acknex_UpdateTraceCollisionMargin(CMath_NormalizeVector3(&slide_dir));
    initial_you_entity = (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_5;

    memset(&query, 0, sizeof(query));
    query.hit_distance = K22_COLL_TRACE_SENTINEL_DIST;
    query.target_pos.x = K22_COLL_TRACE_SENTINEL_X;
    query.target_pos.y = K22_COLL_TRACE_SENTINEL_Y;
    query.target_pos.z = K22_COLL_TRACE_SENTINEL_Z;
    query.me_entity = entity;
    query.orig_move_x = move_delta->x;
    query.orig_move_y = move_delta->y;
    query.orig_move_z = move_delta->z;
    query.trace_mode = trace_flags;
    query.move_step_enabled = 1U;
    query.use_cached_pvs = 0U;
    query.step_length = step_dist;

    if (step_dist <= K22_COLL_CMOVE_MIN_DIST) {
        return;
    }

    for (iter = 0; iter < K22_COLL_CMOVE_MAX_ITERS; iter += 1) {
        K22Vec3f target_pos;
        K22Vec3f ent_pos_f;
        K22CMoveCollisionInfo hit_info;

        target_pos.x = pos_inout->x + slide_dir.x * step_dist;
        target_pos.y = pos_inout->y + slide_dir.y * step_dist;
        target_pos.z = pos_inout->z + slide_dir.z * step_dist;

        CCollisionBsp_ExecuteSingleCMoveSweepStep(
            &query,
            pos_inout,
            step_dist,
            &slide_dir,
            initial_you_entity,
            (u8)(iter == 0 ? 1U : 0U),
            1U);

        memset(&hit_info, 0, sizeof(hit_info));
        hit_info.hit_entity = query.hit_entity;
        hit_info.normal = query.normal;
        hit_info.has_hit = query.trace_hit_flag;
        Acknex_DispatchEntityCollisionEvents(&hit_info, entity, move_delta);

        if (query.trace_hit_flag == 0U || (trace_flags & GLIDE) == 0U) {
            pos_inout->x = (f32)entity->x / ACKNEX_FIXED_SCALE_F;
            pos_inout->y = (f32)entity->y / ACKNEX_FIXED_SCALE_F;
            pos_inout->z = (f32)entity->z / ACKNEX_FIXED_SCALE_F;
            return;
        }

        if (min_z == K22_COLL_CMOVE_SENTINEL_Z) {
            const s32 *min_z_var = (const s32 *)(uintptr_t)g_core_state_108;
            min_z = (f32)(*min_z_var) / ACKNEX_FIXED_SCALE_F;
        }

        ent_pos_f.x = (f32)entity->x / ACKNEX_FIXED_SCALE_F;
        ent_pos_f.y = (f32)entity->y / ACKNEX_FIXED_SCALE_F;
        ent_pos_f.z = (f32)entity->z / ACKNEX_FIXED_SCALE_F;
        *pos_inout = ent_pos_f;

        Acknex_CalculateSlideDeflectionVector(pos_inout, &query.normal, &target_pos, min_z, &slide_dir, &step_dist);
        if (orig_dir.x * slide_dir.x + orig_dir.y * slide_dir.y + orig_dir.z * slide_dir.z < 0.0f) {
            step_dist = 0.0f;
        }
        if (step_dist <= K22_COLL_CMOVE_MIN_DIST) {
            return;
        }
    }
}

var Acknex_CMoveImpl(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *rel_dist, const AcknexTypesVECTOR *abs_dist)
{
    const K22CollidableEntity *coll_ent = (const K22CollidableEntity *)entity;
    K22Vec3f orig_pos;
    K22Vec3f cur_pos;
    K22Vec3f move_delta;
    K22Vec3f actual_delta;
    void *collider;
    var dist_moved;

    if (entity == NULL || coll_ent->asset == NULL || g_level_render_ready == 0) {
        return K22_COLL_CMOVE_ERR_FAIL;
    }

    *g_ack_in_passable = 0;
    *g_ack_in_solid = 0;

    Acknex_VarVectorToFloatVector(&orig_pos, (const AcknexTypesVECTOR *)(const void *)&entity->x);
    cur_pos = orig_pos;
    move_delta.x = 0.0f;
    move_delta.y = 0.0f;
    move_delta.z = 0.0f;

    if (abs_dist != NULL) {
        Acknex_VarVectorToFloatVector(&move_delta, abs_dist);
    }

    if (rel_dist != NULL) {
        K22Vec3f angles_deg;
        K22Vec3f rel_vec;
        K22Vec3f rel_world;
        K22Mat3x3 rot_mat;

        Acknex_VarVectorToFloatVector(&angles_deg, (const AcknexTypesVECTOR *)(const void *)&entity->pan);
        CMath_EulerAnglesToMatrix3x3(&rot_mat, angles_deg.x, angles_deg.y, angles_deg.z);
        Acknex_VarVectorToFloatVector(&rel_vec, rel_dist);
        Acknex_Matrix3x3TransformVector(&rel_world, &rot_mat, &rel_vec);
        move_delta.x += rel_world.x;
        move_delta.y += rel_world.y;
        move_delta.z += rel_world.z;
    }

    *g_ack_input_dist = (var)(AcknexApi_Vector3Length(&move_delta) * ACKNEX_FIXED_SCALE_F);

    if (!CMath_IsVectorNearlyZero(&move_delta)) {
        if (CCollisionBsp_IsEntityPassable(entity) == 0U) {
            Acknex_ResolveIterativeCMoveSlideAndBounce(&move_delta, &cur_pos, entity, g_bsp_state_52);
            CMath_GenerateRandomVarVec3(&cur_pos, &entity->x);
        } else {
            s32 contents;

            cur_pos.x += move_delta.x;
            cur_pos.y += move_delta.y;
            cur_pos.z += move_delta.z;
            contents = Acknex_Thunk_TestPointContents(&cur_pos);
            if (contents == K22_COLL_CONTENTS_PASSABLE) {
                *g_ack_in_passable = ACK_VAR_FROM_INT(1);
            } else if (contents == K22_COLL_CONTENTS_SOLID) {
                *g_ack_in_solid = ACK_VAR_FROM_INT(1);
            }
            CMath_GenerateRandomVarVec3(&cur_pos, &entity->x);
        }
    }

    collider = CPhysicsOde_FindColliderByEntityId(coll_ent->collider_id);
    CPhysicsOde_SyncEntityCollisionGeomTransforms(collider, 1U, 1U);

    actual_delta.x = cur_pos.x - orig_pos.x;
    actual_delta.y = cur_pos.y - orig_pos.y;
    actual_delta.z = cur_pos.z - orig_pos.z;
    CMath_GenerateRandomVarVec3(&actual_delta, g_ack_my_speed);

    dist_moved = (var)(AcknexApi_Vector3Length(&actual_delta) * ACKNEX_FIXED_SCALE_F);
    if (dist_moved > 0) {
        CWorldEntityMgr_LinkEntity(entity);
        entity->eflags |= K22_COLL_EFLAG_MOVED;
    }
    return dist_moved;
}

s32 Acknex_RemoveSymbol(const char *name, s32 free_obj)
{
    K22CollisionSymbolEntry **bucket = Acknex_GetSymbolHashBucket(name);

    if (bucket != NULL) {
        while (*bucket != NULL) {
            K22CollisionSymbolEntry *entry = *bucket;
            if (k22_stricmp(entry->name, name) == 0) {
                *bucket = entry->next;
                if (free_obj == 1) {
                    Acknex_StrForNumImpl(entry->obj_ptr);
                }
                Acknex_StrForNumImpl(entry);
                g_core_state_79 -= 1U;
                return 0;
            }
            bucket = &entry->next;
        }
    }
    return -1;
}

var Acknex_CTraceImpl(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos, var trace_mode)
{
    K22CTraceQuery query;
    var saved_move_buffer;
    f32 hit_dist;

    *g_ack_result = 0;
    memset(&query, 0, sizeof(query));
    query.hit_distance = K22_COLL_TRACE_SENTINEL_DIST;
    query.target_pos.x = K22_COLL_TRACE_SENTINEL_X;
    query.target_pos.y = K22_COLL_TRACE_SENTINEL_Y;
    query.target_pos.z = K22_COLL_TRACE_SENTINEL_Z;
    query.start_pos.x = (f32)from_pos->x / ACKNEX_FIXED_SCALE_F;
    query.start_pos.y = (f32)from_pos->y / ACKNEX_FIXED_SCALE_F;
    query.start_pos.z = (f32)from_pos->z / ACKNEX_FIXED_SCALE_F;
    query.end_pos.x = (f32)to_pos->x / ACKNEX_FIXED_SCALE_F;
    query.end_pos.y = (f32)to_pos->y / ACKNEX_FIXED_SCALE_F;
    query.end_pos.z = (f32)to_pos->z / ACKNEX_FIXED_SCALE_F;
    query.trace_mode = (u32)(trace_mode >> ACK_FIXED_SHIFT);
    query.me_entity = (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_4;
    query.you_entity = (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_5;

    saved_move_buffer = *g_ack_move_buffer;
    CCollisionBsp_InitCTraceQueryFlagsAndBounds(&query);
    hit_dist = CCollisionBsp_ExecuteNewCTraceCollisionQuery(&query);
    Acknex_ExportTraceHitResultToScriptVars(&query);
    *g_ack_move_buffer = saved_move_buffer;
    *g_ack_result = (var)(hit_dist * ACKNEX_FIXED_SCALE_F);
    return *g_ack_result;
}

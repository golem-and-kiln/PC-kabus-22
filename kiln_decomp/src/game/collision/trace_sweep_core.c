/* Ray-triangle / mesh mouse picking, trace query execution, sliding collision movement, and swept-trace entity filters. */
#include "collision/bsp_colliders_ext.h"

#include <math.h>
#include <string.h>

static void K22_THISCALL CCollisionBsp_StaticEntitySweepCallback(
    K22StaticEntitySweepCallback *self,
    void                         *unused_1,
    void                         *unused_2,
    K22StaticEntityEntry         *entry,
    void                         *unused_4)
{
    (void)unused_1;
    (void)unused_2;
    (void)unused_4;
    CCollisionBsp_TestSweptColliderAgainstEntity(self->work, self->ray_length, entry->target_node);
}

static const K22StaticEntitySweepCallbackVtbl s_static_entity_sweep_vtbl = {
    CCollisionBsp_StaticEntitySweepCallback
};

static void CCollisionBsp_ResetTraceGlobalVectors(void)
{
    const var *null_vec = g_ack_nullvector;

    g_ack_normal[0] = null_vec[0];
    g_ack_normal[1] = null_vec[1];
    g_ack_normal[2] = null_vec[2];
    g_ack_bounce[0] = null_vec[0];
    g_ack_bounce[1] = null_vec[1];
    g_ack_bounce[2] = null_vec[2];
    g_ack_vglide[0] = null_vec[0];
    g_ack_vglide[1] = null_vec[1];
    g_ack_vglide[2] = null_vec[2];
}

void CCollisionBsp_UpdateBspPickHit(const void *tri_xy_invw)
{
    K22Vec2f            bary_coords;
    K22MousePickBuffer *pick_buf = (K22MousePickBuffer *)(void *)&g_bsp_state_26;
    f32                 inv_w;
    s32                 depth_key;

    bary_coords.x = 0.0f;
    bary_coords.y = 0.0f;
    inv_w = CBspCollisionTree_IntersectRayCollisionTriangle(tri_xy_invw, &pick_buf->screen_pos, &bary_coords);
    if (inv_w <= 0.0f) {
        return;
    }

    depth_key = (s32)(K22_PICK_INVW_SCALE / inv_w);
    if (pick_buf->best_invw < depth_key) {
        pick_buf->best_invw = depth_key;
        g_mouse_pick_handle = g_bsp_state_41;
    }
}

s32 CCollisionBsp_IntersectRayTriangle3D(
    const K22Vec3f *ray_origin,
    const K22Vec3f *ray_dir,
    const K22Vec3f *vert0,
    const K22Vec3f *vert1,
    const K22Vec3f *vert2,
    f32            *out_dist,
    f32            *out_u,
    f32            *out_v)
{
    K22Vec3f edge1;
    K22Vec3f edge2;
    K22Vec3f pvec;
    K22Vec3f tvec;
    K22Vec3f qvec;
    f32      det;
    f32      inv_det;
    f32      bary_u;
    f32      bary_v;

    edge1.x = vert1->x - vert0->x;
    edge1.y = vert1->y - vert0->y;
    edge1.z = vert1->z - vert0->z;

    edge2.x = vert2->x - vert0->x;
    edge2.y = vert2->y - vert0->y;
    edge2.z = vert2->z - vert0->z;

    pvec.x = ray_dir->y * edge2.z - ray_dir->z * edge2.y;
    pvec.y = ray_dir->z * edge2.x - ray_dir->x * edge2.z;
    pvec.z = ray_dir->x * edge2.y - ray_dir->y * edge2.x;

    det = edge1.x * pvec.x + edge1.y * pvec.y + edge1.z * pvec.z;
    if (det > K22_PICK_RAY_EPSILON) {
        tvec.x = ray_origin->x - vert0->x;
        tvec.y = ray_origin->y - vert0->y;
        tvec.z = ray_origin->z - vert0->z;
    } else if (det < -K22_PICK_RAY_EPSILON) {
        tvec.x = vert0->x - ray_origin->x;
        tvec.y = vert0->y - ray_origin->y;
        tvec.z = vert0->z - ray_origin->z;
        det = -det;
    } else {
        return 0;
    }

    bary_u = tvec.x * pvec.x + tvec.y * pvec.y + tvec.z * pvec.z;
    if (bary_u < 0.0f || bary_u > det) {
        return 0;
    }

    qvec.x = tvec.y * edge1.z - tvec.z * edge1.y;
    qvec.y = tvec.z * edge1.x - tvec.x * edge1.z;
    qvec.z = tvec.x * edge1.y - tvec.y * edge1.x;

    bary_v = ray_dir->x * qvec.x + ray_dir->y * qvec.y + ray_dir->z * qvec.z;
    if (bary_v < 0.0f || (bary_u + bary_v) > det) {
        return 0;
    }

    inv_det = 1.0f / det;
    *out_dist = (edge2.x * qvec.x + edge2.y * qvec.y + edge2.z * qvec.z) * inv_det;
    *out_u = bary_u * inv_det;
    *out_v = bary_v * inv_det;
    return 1;
}

void CCollisionBsp_UnprojectScreenPixelToWorldRay(s32 cursor_x, s32 cursor_y)
{
    s32       vp_width = g_view_scissor_right - g_view_scissor_left;
    s32       vp_height = g_view_scissor_bottom - g_view_scissor_top;
    f32       proj_x = g_bsp_state_44;
    f32       proj_y = g_bsp_state_45;
    K22Vec3f  pick_vec;
    K22Mat4x4 inv_view;
    K22Vec3f *ray_dir = (K22Vec3f *)(void *)&g_bsp_state_29;
    K22Vec3f *ray_origin = (K22Vec3f *)(void *)&g_bsp_state_32;

    pick_vec.x = (((f32)(cursor_x - g_view_scissor_left) * 2.0f) / (f32)vp_width - K22_PICK_VIEWPORT_INV_FAR) / proj_x;
    pick_vec.y = -((((f32)(cursor_y - g_view_scissor_top) * 2.0f) / (f32)vp_height - K22_PICK_VIEWPORT_INV_FAR) / proj_y);
    pick_vec.z = K22_PICK_VIEWPORT_INV_FAR;

    mw_proc_0047d82f(&inv_view.m[0][0], NULL, (const f32 *)(const void *)&g_ren_state_522);

    ray_origin->x = inv_view.m[3][0];
    ray_origin->y = inv_view.m[3][1];
    ray_origin->z = inv_view.m[3][2];

    ray_dir->x = pick_vec.x * inv_view.m[0][0] + pick_vec.y * inv_view.m[1][0] + pick_vec.z * inv_view.m[2][0];
    ray_dir->y = pick_vec.x * inv_view.m[0][1] + pick_vec.y * inv_view.m[1][1] + pick_vec.z * inv_view.m[2][1];
    ray_dir->z = pick_vec.x * inv_view.m[0][2] + pick_vec.y * inv_view.m[1][2] + pick_vec.z * inv_view.m[2][2];

    g_ack_mouse_pos3d[0] = (s32)(ray_origin->x * ACKNEX_FIXED_SCALE_F);
    g_ack_mouse_pos3d[1] = (s32)(ray_origin->z * ACKNEX_FIXED_SCALE_F);
    g_ack_mouse_pos3d[2] = (s32)(ray_origin->y * ACKNEX_FIXED_SCALE_F);

    g_ack_mouse_dir3d[0] = (s32)(ray_dir->x * ACKNEX_FIXED_SCALE_F);
    g_ack_mouse_dir3d[1] = (s32)(ray_dir->z * ACKNEX_FIXED_SCALE_F);
    g_ack_mouse_dir3d[2] = (s32)(ray_dir->y * ACKNEX_FIXED_SCALE_F);
}

s32 CCollisionBsp_IntersectRayMeshTriangles(const u16 *indices, const K22PickMeshVertex *vertices, u32 face_count)
{
    K22Mat4x4       inv_world;
    K22Vec3f        local_origin;
    K22Vec3f        local_dir;
    K22MeshPickHit *pick_hits = (K22MeshPickHit *)(void *)&g_bsp_state_20;
    const K22Vec3f *world_dir = (const K22Vec3f *)(const void *)&g_bsp_state_29;
    const K22Vec3f *world_origin = (const K22Vec3f *)(const void *)&g_bsp_state_32;
    u32             face_idx;

    g_bsp_state_24 = 0U;
    mw_proc_0047d82f(&inv_world.m[0][0], NULL, (const f32 *)(const void *)&g_bsp_state_46);
    mw_proc_0047ca34(&local_origin, world_origin, &inv_world.m[0][0]);
    mw_proc_0047cb47(&local_dir, world_dir, &inv_world.m[0][0]);

    for (face_idx = 0U; face_idx < face_count; face_idx++) {
        u16 idx0 = indices[face_idx * 3U];
        u16 idx1 = indices[face_idx * 3U + 1U];
        u16 idx2 = indices[face_idx * 3U + 2U];
        f32 hit_dist = 0.0f;
        f32 hit_u = 0.0f;
        f32 hit_v = 0.0f;

        if (CCollisionBsp_IntersectRayTriangle3D(
                &local_origin,
                &local_dir,
                &vertices[idx0].pos,
                &vertices[idx1].pos,
                &vertices[idx2].pos,
                &hit_dist,
                &hit_u,
                &hit_v) != 0) {
            if (g_bsp_state_1 != 0U) {
                if (g_bsp_state_24 == 0U || hit_dist < pick_hits[0].dist) {
                    pick_hits[0].tri_index = face_idx;
                    pick_hits[0].bary_u = hit_u;
                    pick_hits[0].bary_v = hit_v;
                    pick_hits[0].dist = hit_dist;
                    g_bsp_state_24 = 1U;
                }
            } else {
                u32 slot = g_bsp_state_24;
                pick_hits[slot].tri_index = face_idx;
                pick_hits[slot].bary_u = hit_u;
                pick_hits[slot].bary_v = hit_v;
                pick_hits[slot].dist = hit_dist;
                g_bsp_state_24 = slot + 1U;
                if (g_bsp_state_24 == K22_PICK_MAX_MESH_HITS) {
                    break;
                }
            }
        }
    }

    return (g_bsp_state_24 > 0U) ? 1 : 0;
}

void CCollisionBsp_InitMousePickRay(void)
{
    K22MousePickBuffer *pick_buf = (K22MousePickBuffer *)(void *)&g_bsp_state_26;

    g_mouse_pick_handle = 0U;
    pick_buf->best_invw = 0;
    pick_buf->screen_pos.x = (f32)g_view_cursor_x;
    pick_buf->screen_pos.y = (f32)g_view_cursor_y;
    pick_buf->screen_pos.z = 0.0f;

    if (*g_ack_d3d_transform != 0) {
        f32 *depth_limit = (f32 *)(void *)&g_bsp_state_25;

        CCollisionBsp_UnprojectScreenPixelToWorldRay(g_view_cursor_x, g_view_cursor_y);
        *depth_limit = K22_PICK_DEPTH_MAX_FLOAT;
    }
}

void CCollisionBsp_UpdateClosestMeshPickHit(const u16 *indices, const K22PickMeshVertex *vertices, u32 face_count)
{
    const K22ViewRenderStateFlags *view_flags = (const K22ViewRenderStateFlags *)(const void *)(uintptr_t)g_bsp_state_43;
    const K22MeshPickHit          *pick_hits = (const K22MeshPickHit *)(const void *)&g_bsp_state_20;
    f32                           *best_dist_slot = (f32 *)(void *)&g_bsp_state_25;

    if (g_view_cursor_hover_active == 0U || (view_flags->flags & K22_TRACE_VIEW_RENDER_READY_BIT) != 0U) {
        return;
    }

    if (CCollisionBsp_IntersectRayMeshTriangles(indices, vertices, face_count) == 0) {
        return;
    }

    if (pick_hits[0].dist < *best_dist_slot) {
        *best_dist_slot = pick_hits[0].dist;
        g_mouse_pick_handle = g_bsp_state_41;
    }
}

void CCollisionBsp_TestPickRayPolygonFan(const void *verts, u32 tri_count)
{
    const K22ViewRenderStateFlags *view_flags = (const K22ViewRenderStateFlags *)(const void *)(uintptr_t)g_bsp_state_43;
    u16                           *fan_indices = (u16 *)(void *)&g_bsp_state_35;
    u32                            i;

    if (g_view_cursor_hover_active == 0U || (view_flags->flags & K22_TRACE_VIEW_RENDER_READY_BIT) != 0U) {
        return;
    }

    for (i = 0U; i < tri_count; i++) {
        fan_indices[i * 3U] = 0U;
        fan_indices[i * 3U + 1U] = (u16)(i + 1U);
        fan_indices[i * 3U + 2U] = (u16)(i + 2U);
    }

    CCollisionBsp_UpdateClosestMeshPickHit(fan_indices, (const K22PickMeshVertex *)verts, tri_count);
}

void CCollisionBsp_TestPickRayIndexedMesh(void *d3dx_mesh)
{
    const K22ViewRenderStateFlags *view_flags = (const K22ViewRenderStateFlags *)(const void *)(uintptr_t)g_bsp_state_43;
    K22D3DXBaseMesh               *mesh = (K22D3DXBaseMesh *)d3dx_mesh;
    void                          *index_data = NULL;
    void                          *vertex_data = NULL;
    u32                            face_count;

    if (g_view_cursor_hover_active == 0U || (view_flags->flags & K22_TRACE_VIEW_RENDER_READY_BIT) != 0U) {
        return;
    }

    if (g_view_cursor_x < (s32)g_bsp_state_37 || g_view_cursor_x > (s32)g_bsp_state_39 ||
        g_view_cursor_y < (s32)g_bsp_state_38 || g_view_cursor_y > (s32)g_bsp_state_40) {
        return;
    }

    mesh->lpVtbl->LockIndexBuffer(mesh, K22_TRACE_PICK_LOCK_READONLY, &index_data);
    mesh->lpVtbl->LockVertexBuffer(mesh, K22_TRACE_PICK_LOCK_READONLY, &vertex_data);
    face_count = mesh->lpVtbl->GetNumFaces(mesh);

    CCollisionBsp_UpdateClosestMeshPickHit(
        (const u16 *)index_data,
        (const K22PickMeshVertex *)vertex_data,
        face_count);

    mesh->lpVtbl->UnlockIndexBuffer(mesh);
    mesh->lpVtbl->UnlockVertexBuffer(mesh);
}

void K22_FASTCALL CCollisionBsp_ClampMovementBBoxToLevelBounds(AcknexTypesENTITY *entity, K22Vec3f *bmin_out, K22Vec3f *bmax_out)
{
    K22SpatialEntity          *spatial = (K22SpatialEntity *)entity;
    const K22SpatialAssetDesc *asset;

    Acknex_DrawDispatch_DrawLine(&spatial->base.bmin, bmin_out);
    Acknex_DrawDispatch_DrawLine(&spatial->base.bmax, bmax_out);

    asset = spatial->asset;
    if ((asset->flags & K22_TRACE_ENT_FLAG_IS_WORLD) == 0U) {
        return;
    }

    if (bmin_out->x <= (asset->min_bounds.x - K22_TRACE_DEFAULT_BOX_HALF_EXTENT)) {
        bmin_out->x += K22_TRACE_DEFAULT_BOX_HALF_EXTENT;
    }
    if (bmin_out->y <= (asset->min_bounds.y - K22_TRACE_DEFAULT_BOX_HALF_EXTENT)) {
        bmin_out->y += K22_TRACE_DEFAULT_BOX_HALF_EXTENT;
    }
    if (bmin_out->z <= (asset->min_bounds.z - K22_TRACE_RAY_AABB_FALLBACK_HALF)) {
        bmin_out->z += K22_TRACE_RAY_AABB_FALLBACK_HALF;
    }
    if ((asset->max_bounds.x + K22_TRACE_DEFAULT_BOX_HALF_EXTENT) <= bmax_out->x) {
        bmax_out->x -= K22_TRACE_DEFAULT_BOX_HALF_EXTENT;
    }
    if ((asset->max_bounds.y + K22_TRACE_DEFAULT_BOX_HALF_EXTENT) <= bmax_out->y) {
        bmax_out->y -= K22_TRACE_DEFAULT_BOX_HALF_EXTENT;
    }
    if ((asset->max_bounds.z + K22_TRACE_RAY_AABB_FALLBACK_HALF) <= bmax_out->z) {
        bmax_out->z -= K22_TRACE_RAY_AABB_FALLBACK_HALF;
    }
}

void CCollisionBsp_ApplySurfaceFrictionAndSlide(const K22Vec3f *move_in, const K22Vec3f *normal, K22Vec3f *slide_out)
{
    f32 friction = (f32)(*g_ack_move_friction) / ACKNEX_FIXED_SCALE_F;
    f32 scale = (f32)(1.0 - (f64)friction);
    f32 snap_eps = (f32)((f64)scale * K22_SLIDE_EPSILON_FACTOR);
    f32 proj = (f32)((f64)(move_in->x * normal->x + move_in->y * normal->y + move_in->z * normal->z) *
                     K22_SLIDE_FRICTION_PROJ_SCALE);
    f32 comp_x = (move_in->x - proj * normal->x) * scale;
    f32 comp_y = (move_in->y - proj * normal->y) * scale;
    f32 comp_z = (move_in->z - proj * normal->z) * scale;

    slide_out->x = (comp_x > -snap_eps && comp_x < snap_eps) ? 0.0f : comp_x;
    slide_out->y = (comp_y > -snap_eps && comp_y < snap_eps) ? 0.0f : comp_y;
    slide_out->z = (comp_z > -snap_eps && comp_z < snap_eps) ? 0.0f : comp_z;
}

void CCollisionBsp_SlideAndCollideMovingEntity(
    K22Vec3f       *move_vec,
    K22Vec3f       *pos_vec,
    const K22Vec3f *bmin,
    const K22Vec3f *bmax,
    AcknexTypesENTITY         *entity)
{
    K22SpatialEntity *spatial = (K22SpatialEntity *)entity;
    K22Vec3f          orig_move = *move_vec;
    K22Vec3f          cur_vel = *move_vec;
    K22Vec3f          orig_pos = *pos_vec;
    K22Vec3f          plane_normals[K22_MOVE_SLIDE_MAX_PLANES];
    s32               plane_count = 0;
    f32               remaining_frac = 1.0f;
    u8                triggered_stuck = 0U;
    s32               iter;

    g_bsp_state_51 += 1U;
    CCollisionBsp_ResetTraceGlobalVectors();
    if (spatial != NULL) {
        spatial->base.emask &= (s32)(~K22_EMASK_BLOCKED_STOP_BIT);
    }

    for (iter = 0; iter < K22_MOVE_SLIDE_MAX_ITERS; iter++) {
        K22Vec3f        end_pos;
        K22TraceResult  raw_result;
        K22BoxTraceOutput trace_out;
        K22SpatialEntity *hit_ent;
        K22SpatialEntity *world_ent;

        end_pos.x = pos_vec->x + move_vec->x * remaining_frac;
        end_pos.y = pos_vec->y + move_vec->y * remaining_frac;
        end_pos.z = pos_vec->z + move_vec->z * remaining_frac;

        CMath_GenerateRandomFloatVec3(&end_pos);
        CMath_GenerateRandomFloatVec3(pos_vec);
        CWorldEntityMgr_TraceBox(
            &raw_result,
            pos_vec,
            bmin,
            bmax,
            &end_pos,
            0U,
            (const K22SpatialEntity *)(const void *)entity);
        memcpy(&trace_out, &raw_result, sizeof(trace_out));

        hit_ent = trace_out.hit_entity;
        if (spatial != NULL && hit_ent != NULL &&
            (g_bsp_state_52 & K22_TRACE_MODE_ENABLE_GLIDE) != 0U &&
            hit_ent->base.push < spatial->base.push) {
            if ((hit_ent->base.emask & K22_EMASK_ENABLE_PUSH_BIT) != 0) {
                K22Vec3f push_normal;
                push_normal.x = -trace_out.sample_pos.x;
                push_normal.y = -trace_out.sample_pos.y;
                push_normal.z = -trace_out.sample_pos.z;
                CMath_ComputeReflectionVector(&push_normal, move_vec);
                CCScriptVM_TriggerEntityEventWithContext(
                    hit_ent->base.event,
                    (s32)(uintptr_t)hit_ent,
                    (s32)(uintptr_t)spatial,
                    K22_EVENT_PUSH_CODE);
            }
            ((K22EntitySlideView *)(void *)hit_ent)->last_slide_step = g_bsp_state_51;
            continue;
        }

        *g_ack_in_solid = 0;
        *g_ack_in_passable = ((s32)(s8)trace_out.hit_flags & (s32)K22_TRACE_HIT_MAP_ENTITY) << 4;

        if ((trace_out.hit_flags & K22_TRACE_HIT_START_IN_SOLID) != 0U) {
            world_ent = (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_13;
            if (spatial != NULL && (spatial->base.emask & K22_EMASK_ENABLE_STUCK_BIT) != 0) {
                K22SpatialEntity *stuck_you = (hit_ent == world_ent) ? NULL : hit_ent;
                CCScriptVM_TriggerEntityEventWithContext(
                    spatial->base.event,
                    (s32)(uintptr_t)spatial,
                    (s32)(uintptr_t)stuck_you,
                    K22_EVENT_STUCK_CODE);
                triggered_stuck = 1U;
            }
            CMath_VecScale(move_vec, move_vec, 0.5f);
            if (hit_ent == NULL || hit_ent == world_ent) {
                pos_vec->x = orig_pos.x + move_vec->x;
                pos_vec->y = orig_pos.y + move_vec->y;
                pos_vec->z = orig_pos.z + move_vec->z;
                if (triggered_stuck == 0U && spatial != NULL &&
                    (spatial->base.emask & K22_EMASK_ENABLE_BLOCK_BIT) != 0 &&
                    (spatial->base.emask & K22_EMASK_BLOCKED_STOP_BIT) == 0) {
                    CMath_ComputeReflectionVector(NULL, move_vec);
                    CCScriptVM_TriggerEntityEventWithContext(
                        spatial->base.event,
                        (s32)(uintptr_t)spatial,
                        0,
                        K22_EVENT_BLOCK_CODE);
                    spatial->base.emask |= (s32)K22_EMASK_BLOCKED_STOP_BIT;
                }
                break;
            }
            ((K22EntitySlideView *)(void *)hit_ent)->last_slide_step = g_bsp_state_51;
            if (triggered_stuck == 0U && spatial != NULL &&
                (spatial->base.emask & K22_EMASK_ENABLE_ENTITY_BIT) != 0) {
                CMath_ComputeReflectionVector(NULL, move_vec);
                CCScriptVM_TriggerEntityEventWithContext(
                    spatial->base.event,
                    (s32)(uintptr_t)spatial,
                    (s32)(uintptr_t)hit_ent,
                    K22_EVENT_ENTITY_CODE);
            }
            continue;
        }

        if (trace_out.fraction > 0.0f) {
            cur_vel = *move_vec;
            *pos_vec = trace_out.hit_pos;
            plane_count = 0;
        }
        if (trace_out.fraction == 1.0f) {
            break;
        }

        world_ent = (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_13;
        if (spatial != NULL) {
            K22Vec3f hit_normal = trace_out.sample_pos;

            if (hit_ent == world_ent) {
                CMath_ComputeReflectionVector(&hit_normal, move_vec);
                if ((spatial->base.emask & K22_EMASK_ENABLE_BLOCK_BIT) != 0 &&
                    (spatial->base.emask & K22_EMASK_BLOCKED_STOP_BIT) == 0) {
                    CCScriptVM_TriggerEntityEventWithContext(
                        spatial->base.event,
                        (s32)(uintptr_t)spatial,
                        0,
                        K22_EVENT_BLOCK_CODE);
                    spatial->base.emask |= (s32)K22_EMASK_BLOCKED_STOP_BIT;
                    if ((g_bsp_state_52 & K22_MOVE_MODE_NO_GLIDE_STOP) != 0U) {
                        *move_vec = *(const K22Vec3f *)(const void *)&g_bsp_state_17;
                        break;
                    }
                }
            } else {
                var saved_normal[3];
                var saved_bounce[3];

                CMath_ComputeReflectionVector(&hit_normal, move_vec);
                saved_normal[0] = g_ack_normal[0];
                saved_normal[1] = g_ack_normal[1];
                saved_normal[2] = g_ack_normal[2];
                saved_bounce[0] = g_ack_bounce[0];
                saved_bounce[1] = g_ack_bounce[1];
                saved_bounce[2] = g_ack_bounce[2];

                if ((spatial->base.emask & K22_EMASK_ENABLE_ENTITY_BIT) != 0) {
                    CCScriptVM_TriggerEntityEventWithContext(
                        spatial->base.event,
                        (s32)(uintptr_t)spatial,
                        (s32)(uintptr_t)hit_ent,
                        K22_EVENT_ENTITY_CODE);
                }
                if ((hit_ent->base.emask & K22_EMASK_ENABLE_IMPACT_BIT) != 0) {
                    K22Vec3f neg_normal;
                    neg_normal.x = -hit_normal.x;
                    neg_normal.y = -hit_normal.y;
                    neg_normal.z = -hit_normal.z;
                    CMath_ComputeReflectionVector(&neg_normal, move_vec);
                    CCScriptVM_TriggerEntityEventWithContext(
                        hit_ent->base.event,
                        (s32)(uintptr_t)hit_ent,
                        (s32)(uintptr_t)spatial,
                        K22_EVENT_IMPACT_CODE);
                }
                g_ack_normal[0] = saved_normal[0];
                g_ack_normal[1] = saved_normal[1];
                g_ack_normal[2] = saved_normal[2];
                g_ack_bounce[0] = saved_bounce[0];
                g_ack_bounce[1] = saved_bounce[1];
                g_ack_bounce[2] = saved_bounce[2];

                if ((spatial->base.emask & K22_EMASK_ENABLE_ENTITY_BIT) != 0 &&
                    (g_bsp_state_52 & K22_MOVE_MODE_NO_GLIDE_STOP) != 0U) {
                    *move_vec = *(const K22Vec3f *)(const void *)&g_bsp_state_17;
                    break;
                }
            }

            if ((((u32)spatial->base.link.index) & K22_ENTITY_HANDLE_TYPE_MASK) == K22_ENTITY_HANDLE_WMB_SUBMODEL) {
                *move_vec = *(const K22Vec3f *)(const void *)&g_bsp_state_17;
                break;
            }
        }

        if ((g_bsp_state_52 & K22_MOVE_MODE_GLIDE_ENABLE_BIT) == 0U) {
            *move_vec = *(const K22Vec3f *)(const void *)&g_bsp_state_17;
            break;
        }

        remaining_frac -= trace_out.fraction * remaining_frac;
        if (plane_count < K22_MOVE_SLIDE_MAX_PLANES) {
            K22Vec3f prev_vel = *move_vec;
            K22Vec3f slide_candidate;
            s32      plane_idx;

            plane_normals[plane_count] = trace_out.sample_pos;
            plane_count += 1;

            for (plane_idx = 0; plane_idx < plane_count; plane_idx++) {
                s32 other_idx;
                CCollisionBsp_ApplySurfaceFrictionAndSlide(&cur_vel, &plane_normals[plane_idx], &slide_candidate);
                for (other_idx = 0; other_idx < plane_count; other_idx++) {
                    if (other_idx != plane_idx) {
                        f32 dot_val = slide_candidate.x * plane_normals[other_idx].x +
                                      slide_candidate.y * plane_normals[other_idx].y +
                                      slide_candidate.z * plane_normals[other_idx].z;
                        if (dot_val < 0.0f) {
                            break;
                        }
                    }
                }
                if (other_idx == plane_count) {
                    break;
                }
            }

            if (plane_idx == plane_count) {
                if (plane_count != 2) {
                    *move_vec = *(const K22Vec3f *)(const void *)&g_bsp_state_17;
                    break;
                } else {
                    K22Vec3f crease_dir;
                    f32      crease_proj;

                    CMath_VecCrossProduct(&plane_normals[0], &plane_normals[1], &crease_dir);
                    crease_proj = crease_dir.x * move_vec->x + crease_dir.y * move_vec->y + crease_dir.z * move_vec->z;
                    CMath_VecScale(&crease_dir, move_vec, crease_proj);
                }
            } else {
                *move_vec = slide_candidate;
            }

            if ((orig_move.x * move_vec->x + orig_move.y * move_vec->y + orig_move.z * move_vec->z) < 0.0f) {
                *move_vec = *(const K22Vec3f *)(const void *)&g_bsp_state_17;
                if (spatial != NULL && (spatial->base.emask & K22_EMASK_ENABLE_STUCK_BIT) != 0) {
                    CCScriptVM_TriggerEntityEventWithContext(
                        spatial->base.event,
                        (s32)(uintptr_t)spatial,
                        0,
                        K22_EVENT_STUCK_CODE);
                    return;
                }
                break;
            }

            g_ack_vglide[0] += (s32)((move_vec->x - prev_vel.x) * ACKNEX_FIXED_SCALE_F);
            g_ack_vglide[1] += (s32)((move_vec->y - prev_vel.y) * ACKNEX_FIXED_SCALE_F);
            g_ack_vglide[2] += (s32)((move_vec->z - prev_vel.z) * ACKNEX_FIXED_SCALE_F);
        } else {
            *move_vec = *(const K22Vec3f *)(const void *)&g_bsp_state_17;
            break;
        }
    }

    if (triggered_stuck == 0U && spatial != NULL && (spatial->base.emask & K22_EMASK_ENABLE_STUCK_BIT) != 0) {
        f32 move_l1 = (f32)fabs((f64)orig_move.x) + (f32)fabs((f64)orig_move.y) + (f32)fabs((f64)orig_move.z);
        if (move_l1 > K22_MOVE_STUCK_MIN_LEN) {
            f32 disp_l1 = (f32)fabs((f64)(pos_vec->x - orig_pos.x)) +
                          (f32)fabs((f64)(pos_vec->y - orig_pos.y)) +
                          (f32)fabs((f64)(pos_vec->z - orig_pos.z));
            if (disp_l1 * K22_MOVE_STUCK_PROGRESS_SCALE < move_l1) {
                CCScriptVM_TriggerEntityEventWithContext(
                    spatial->base.event,
                    (s32)(uintptr_t)spatial,
                    0,
                    K22_EVENT_STUCK_CODE);
            }
        }
    }
}

u32 CCollisionBsp_ExecuteTraceOrSonarQuery(const K22Vec3f *start_pos, const K22Vec3f *end_pos)
{
    K22Vec3f           box_bmin = { 0.0f, 0.0f, 0.0f };
    K22Vec3f           box_bmax = { 0.0f, 0.0f, 0.0f };
    K22Vec3f           start_f = *start_pos;
    K22Vec3f           end_f = *end_pos;
    K22SpatialEntity  *caller_entity = (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_4;
    K22TraceResult     raw_result;
    K22BoxTraceOutput  trace_out;
    s32                hit_solid_flag = 0;
    s32                in_solid_flag = 0;
    s32                in_passable_flag = 0;
    s32                dist_fixed = 0;
    K22Vec3f           sonar_normal = { 0.0f, 0.0f, 0.0f };

    if ((g_bsp_state_52 & K22_TRACE_MODE_USE_BOX) != 0U && caller_entity != NULL) {
        CCollisionBsp_ClampMovementBBoxToLevelBounds(&caller_entity->base, &box_bmin, &box_bmax);
    }

    CMath_GenerateRandomFloatVec3(&end_f);
    CMath_GenerateRandomFloatVec3(&start_f);
    CWorldEntityMgr_TraceBox(&raw_result, &start_f, &box_bmin, &box_bmax, &end_f, 4U, caller_entity);
    memcpy(&trace_out, &raw_result, sizeof(trace_out));

    g_bsp_state_5 = 0U;
    if ((g_bsp_state_52 & (K22_TRACE_MODE_SCAN_TEXTURE | K22_TRACE_MODE_IGNORE_CONTENT)) == K22_TRACE_MODE_SCAN_TEXTURE) {
        *g_ack_tex_light = 0x20000;
        *g_ack_tex_fog = 0;
        *g_ack_tex_flag1 = 0;
        *g_ack_tex_flag2 = 0;
        *g_ack_tex_flag3 = 0;
        *g_ack_tex_flag4 = 0;
        *g_ack_tex_flag5 = 0;
        *g_ack_tex_flag6 = 0;
        *g_ack_tex_flag7 = 0;
        *g_ack_tex_flag8 = 0;
        g_ack_tex_color[0] = g_ack_nullvector[0];
        g_ack_tex_color[1] = g_ack_nullvector[1];
        g_ack_tex_color[2] = g_ack_nullvector[2];
        Acknex_SetStringValue((void *)(uintptr_t)g_bsp_state_11, "");
    }

    {
        u32 flags = trace_out.hit_flags;
        K22SpatialEntity *hit_ent = trace_out.hit_entity;

        if ((flags & K22_TRACE_HIT_SOLID_MASK) != 0U) {
            if (hit_ent == NULL || (hit_ent->asset->flags & K22_TRACE_ENT_FLAG_IS_WORLD) == 0U ||
                (hit_ent->base.flags & PASSABLE) != 0) {
                hit_solid_flag = 1024;
            } else {
                in_solid_flag = 1024;
            }
        } else if ((flags & K22_TRACE_HIT_PASSABLE_WORLD_MASK) != 0U) {
            in_solid_flag = 1024;
        }

        if ((flags & K22_TRACE_HIT_MAP_ENTITY) != 0U && (flags & K22_TRACE_HIT_PASSABLE) != 0U) {
            in_passable_flag = 1024;
        } else if ((flags & K22_TRACE_HIT_WORLD_SUB) != 0U && (flags & K22_TRACE_HIT_PASSABLE) != 0U &&
                   hit_ent != NULL && (hit_ent->asset->flags & K22_TRACE_ENT_FLAG_IS_WORLD) != 0U &&
                   (hit_ent->base.flags & PASSABLE) == 0) {
            in_passable_flag = 1024;
        }
    }

    if (hit_solid_flag != 0) {
        CMath_GenerateRandomVector(&start_f, g_ack_target);
        *g_ack_result = K22_TRACE_SONAR_MIN_VALID_Z;
    } else {
        CMath_GenerateRandomVector(&trace_out.hit_pos, g_ack_target);
        if (trace_out.fraction == 1.0f) {
            *g_ack_result = 0;
            return 0U;
        }

        {
            f32 delta_x = trace_out.hit_pos.x - start_f.x;
            f32 delta_y = trace_out.hit_pos.y - start_f.y;
            f32 delta_z = trace_out.hit_pos.z - start_f.z;
            dist_fixed = (s32)(sqrtf(delta_x * delta_x + delta_y * delta_y + delta_z * delta_z) * ACKNEX_FIXED_SCALE_F);
            *g_ack_result = dist_fixed;
        }

        if ((g_bsp_state_52 & K22_TRACE_MODE_SCAN_SONAR) != 0U && caller_entity != NULL) {
            K22Vec3f src_bmin;
            K22Vec3f src_bmax;
            f32      sonar_penetration = 0.0f;
            s32      best_axis = 0;
            f32      best_depth = 0.0f;
            u32      hull_kind = (u32)caller_entity->base.eflags & K22_ENTITY_HULL_TYPE_MASK;
            const var *narrow_min = (const var *)(const void *)(uintptr_t)g_bsp_state_9;
            const var *fat_min = (const var *)(const void *)(uintptr_t)g_bsp_state_8;

            src_bmin = *(const K22Vec3f *)(const void *)&g_bsp_state_17;
            src_bmax = *(const K22Vec3f *)(const void *)&g_bsp_state_17;

            if (trace_out.hit_entity != NULL) {
                u32 hit_flags = trace_out.hit_entity->asset->flags;
                if ((hit_flags & K22_TRACE_ENT_FLAG_IS_WORLD) != 0U) {
                    if (hull_kind == 1U) {
                        Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)(const void *)narrow_min, &src_bmin);
                        Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)(const void *)g_ack_hull_narrowmax, &src_bmax);
                    } else if (hull_kind == 2U || hull_kind == 3U) {
                        Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)(const void *)fat_min, &src_bmin);
                        Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)(const void *)g_ack_hull_fatmax, &src_bmax);
                    }
                } else if ((hit_flags & K22_TRACE_ENT_FLAG_HAS_TERRAIN) != 0U) {
                    if (hull_kind == 1U) {
                        src_bmax.z = (f32)g_ack_hull_narrowmax[2] / ACKNEX_FIXED_SCALE_F;
                        src_bmin.z = (f32)narrow_min[2] / ACKNEX_FIXED_SCALE_F;
                    } else if (hull_kind == 2U || hull_kind == 3U) {
                        src_bmax.z = (f32)g_ack_hull_fatmax[2] / ACKNEX_FIXED_SCALE_F;
                        src_bmin.z = (f32)fat_min[2] / ACKNEX_FIXED_SCALE_F;
                    }
                }
            }

            if (start_f.x - end_f.x > 0.0f) {
                best_depth = start_f.x - end_f.x;
                best_axis = 1;
            } else if (end_f.x - start_f.x > 0.0f) {
                best_depth = end_f.x - start_f.x;
                best_axis = -1;
            }

            if (start_f.y - end_f.y > best_depth) {
                best_depth = start_f.y - end_f.y;
                best_axis = 2;
            } else if (end_f.y - start_f.y > best_depth) {
                best_depth = end_f.y - start_f.y;
                best_axis = -2;
            }

            if (start_f.z - end_f.z > best_depth) {
                best_axis = 3;
            } else if (end_f.z - start_f.z > best_depth) {
                best_axis = -3;
            }

            if (best_axis > 0) {
                f32 delta = (best_axis == 1) ? (start_f.x - end_f.x)
                          : (best_axis == 2) ? (start_f.y - end_f.y)
                                             : (start_f.z - end_f.z);
                f32 bmin_comp = (best_axis == 1) ? src_bmin.x : (best_axis == 2) ? src_bmin.y : src_bmin.z;
                sonar_penetration = delta - bmin_comp;
                if (best_axis == 1) {
                    trace_out.hit_pos.x += delta;
                } else if (best_axis == 2) {
                    trace_out.hit_pos.y += delta;
                } else {
                    trace_out.hit_pos.z += delta;
                }
            } else if (best_axis < 0) {
                s32 neg_axis = -best_axis;
                f32 delta = (neg_axis == 1) ? (end_f.x - start_f.x)
                          : (neg_axis == 2) ? (end_f.y - start_f.y)
                                            : (end_f.z - start_f.z);
                f32 bmax_comp = (neg_axis == 1) ? src_bmax.x : (neg_axis == 2) ? src_bmax.y : src_bmax.z;
                sonar_penetration = delta - bmax_comp;
                if (neg_axis == 1) {
                    trace_out.hit_pos.x -= bmax_comp;
                } else if (neg_axis == 2) {
                    trace_out.hit_pos.y -= bmax_comp;
                } else {
                    trace_out.hit_pos.z -= bmax_comp;
                }
            }

            dist_fixed += (s32)(sonar_penetration * K22_TRACE_SONAR_SCALE_NEG);
            *g_ack_result = dist_fixed;
        }

        CMath_GenerateRandomVector(&trace_out.hit_pos, g_ack_target);
        CMath_GenerateRandomVector((const K22Vec3f *)(const void *)&g_bsp_state_17, g_ack_normal);

        if (trace_out.hit_entity != NULL) {
            g_bsp_state_5 = (u32)(uintptr_t)trace_out.hit_entity;
            if ((trace_out.hit_entity->asset->flags & K22_TRACE_ENT_FLAG_IS_WORLD) != 0U) {
                if (trace_out.hit_surface != NULL && (g_bsp_state_52 & K22_TRACE_MODE_SCAN_TEXTURE) != 0U) {
                    CBspCollisionTree_SampleHitSurfaceTextureAndPixel(
                        trace_out.hit_entity->asset->data,
                        trace_out.hit_surface,
                        &trace_out.sample_pos);
                    if ((g_bsp_state_52 & K22_TRACE_MODE_IGNORE_CONTENT) == 0U) {
                        *g_ack_tex_light = (s32)(g_bsp_state_89 << ACK_FIXED_SHIFT);
                        *g_ack_tex_fog = (s32)(g_bsp_state_57 << ACK_FIXED_SHIFT);
                        if (g_bsp_state_50 != 0U) {
                            const K22WmbTexture *hit_tex = (const K22WmbTexture *)(const void *)(uintptr_t)g_bsp_state_50;
                            Acknex_SetStringValue((void *)(uintptr_t)g_bsp_state_11, hit_tex->name);
                        }
                        {
                            s32 r_val = ((s32)(g_bsp_state_53 & K22_TEX_BYTE_MASK) + (s32)g_bsp_state_48) << ACK_FIXED_SHIFT;
                            s32 g_val = ((s32)((g_bsp_state_53 >> 8) & K22_TEX_BYTE_MASK) + (s32)g_bsp_state_48) << ACK_FIXED_SHIFT;
                            s32 b_val = ((s32)((g_bsp_state_53 >> 16) & K22_TEX_BYTE_MASK) + (s32)g_bsp_state_48) << ACK_FIXED_SHIFT;
                            g_ack_tex_color[0] = (r_val > K22_TRACE_TEX_COLOR_CLAMP_MAX) ? K22_TRACE_TEX_COLOR_CLAMP_MAX : r_val;
                            g_ack_tex_color[1] = (g_val > K22_TRACE_TEX_COLOR_CLAMP_MAX) ? K22_TRACE_TEX_COLOR_CLAMP_MAX : g_val;
                            g_ack_tex_color[2] = (b_val > K22_TRACE_TEX_COLOR_CLAMP_MAX) ? K22_TRACE_TEX_COLOR_CLAMP_MAX : b_val;
                        }
                        if ((g_bsp_state_56 & K22_TRACE_TEX_ALPHA_FLAG) != 0U) {
                            *g_ack_tex_flag1 = ACK_VAR_FROM_INT(1);
                        }
                        if ((g_bsp_state_56 & K22_TRACE_TEX_WATER_FLAG) != 0U) {
                            *g_ack_tex_flag2 = ACK_VAR_FROM_INT(1);
                        }
                    }
                }
            } else {
                sonar_normal.x = start_f.x - trace_out.hit_pos.x;
                sonar_normal.y = start_f.y - trace_out.hit_pos.y;
                sonar_normal.z = 0.0f;
                CMath_VecNormalize(&sonar_normal);
                CMath_GenerateRandomVector(&sonar_normal, g_ack_normal);
                if (trace_out.hit_entity == (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_13) {
                    g_bsp_state_5 = 0U;
                } else {
                    g_ack_normal[0] = -g_ack_normal[0];
                    g_ack_normal[1] = -g_ack_normal[1];
                    g_ack_normal[2] = -g_ack_normal[2];
                    if ((g_bsp_state_52 & K22_TRACE_MODE_ACTIVATE_SHOOT) != 0U &&
                        (trace_out.hit_entity->base.emask & K22_TRACE_MODE_ACTIVATE_SHOOT) != 0) {
                        CCScriptVM_TriggerEntityEventWithContext(
                            trace_out.hit_entity->base.event,
                            (s32)(uintptr_t)trace_out.hit_entity,
                            (s32)(uintptr_t)caller_entity,
                            K22_EVENT_SHOOT_CODE);
                    }
                    if ((g_bsp_state_52 & K22_TRACE_MODE_ACTIVATE_SONAR) != 0U &&
                        (trace_out.hit_entity->base.emask & K22_TRACE_MODE_ACTIVATE_SONAR) != 0) {
                        CCScriptVM_TriggerEntityEventWithContext(
                            trace_out.hit_entity->base.event,
                            (s32)(uintptr_t)trace_out.hit_entity,
                            (s32)(uintptr_t)caller_entity,
                            K22_EVENT_SONAR_CODE);
                    }
                    CMath_GenerateRandomVector(&sonar_normal, g_ack_normal);
                }
            }
        }
    }

    *g_ack_trace_floor = in_passable_flag;
    *g_ack_in_passable = in_solid_flag;
    *g_ack_in_solid = hit_solid_flag;
    return (u32)dist_fixed;
}

void CCollisionBsp_UpdateTraceCollisionExtents(K22SweptTraceWork *work, f32 ray_length)
{
    K22Vec3f center_offset;
    f32      max_extent;

    if (work->use_entity_hull == 0U) {
        work->ode_ray = mw_proc_0058e300(NULL, ray_length);
        mw_proc_0058c4a0(
            work->ode_ray,
            work->ray_start.x,
            work->ray_start.y,
            work->ray_start.z,
            work->ray_dir.x,
            work->ray_dir.y,
            work->ray_dir.z);
        return;
    }

    CCollisionBsp_ComputeEntityCollisionHullWorldCenter(
        work->source_entity,
        &work->box_mins,
        &work->box_maxs,
        &work->hull_extents,
        &work->hull_offset,
        (ray_length == 0.0f) ? g_phys_state_26 : 0U,
        &center_offset);

    work->ray_start.x += center_offset.x;
    work->ray_start.y += center_offset.y;
    work->ray_start.z += center_offset.z;
    work->ray_end.x += center_offset.x;
    work->ray_end.y += center_offset.y;
    work->ray_end.z += center_offset.z;

    max_extent = (work->hull_extents.x > work->hull_extents.y) ? work->hull_extents.x : work->hull_extents.y;
    if (work->hull_extents.z > max_extent) {
        max_extent = work->hull_extents.z;
    }
    work->hull_radius = max_extent * K22_PICK_VIEWPORT_CENTER_SCALE;
}

u8 CCollisionBsp_FilterEntityCollisionForTrace(K22TraceTargetNode *target_node, K22SweptTraceWork *work)
{
    K22SpatialEntity       *entity;
    K22TraceTargetCollider *collider;
    void                   *script_obj;

    if (target_node->resolved_entity == NULL) {
        target_node->resolved_entity = (K22SpatialEntity *)CWorldEntityMgr_ResolveEntityHandle(target_node->entity_handle);
    }
    entity = target_node->resolved_entity;

    if (work->ignore_result_entity == 0U && work->result_entity == entity) {
        return 0U;
    }
    if (work->ignore_me_entity == 0U && work->source_entity == entity) {
        return 0U;
    }

    collider = (target_node->is_static_mesh != 0U) ? target_node->primary_collider : target_node->alt_collider;
    script_obj = CPhysicsOde_GetScriptTargetByVtbl30(collider);
    if (work->push_filter >= 0 && script_obj != NULL) {
        K22TraceTargetCollider *script_collider = (K22TraceTargetCollider *)script_obj;
        if (script_collider->lpVtbl->has_mesh_collider(script_collider) == work->push_filter) {
            return 0U;
        }
    }

    if (target_node->resolved_entity == NULL) {
        target_node->resolved_entity = (K22SpatialEntity *)CWorldEntityMgr_ResolveEntityHandle(target_node->entity_handle);
    }
    entity = target_node->resolved_entity;

    if ((entity->asset->flags & K22_TRACE_ENT_ASSET_MASK) != 0U &&
        work->ignore_passable == 0U &&
        (entity->base.flags & PASSABLE) != 0) {
        return 0U;
    }

    if ((entity->asset->flags & K22_TRACE_ENT_ASSET_MASK) == 0U && work->ignore_passents == 0U) {
        return 0U;
    }

    if ((((u8)entity->asset->flags) & ((u8)work->entity_type_mask) & K22_TRACE_ENT_FILTER_MASK) != 0U) {
        return 1U;
    }
    return 0U;
}

void CCollisionBsp_SyncTraceHitAndBounceVectorsToScriptGlobals(K22Vec3f normal, const K22Vec3f *hit_pos)
{
    f32 dot_scaled;
    f32 bounce_x;
    f32 bounce_y;
    f32 bounce_z;

    if (CMath_IsVectorNearlyZero(&normal)) {
        normal.x = -hit_pos->x;
        normal.y = -hit_pos->y;
        normal.z = -hit_pos->z;
        CMath_NormalizeVector3(&normal);
    }

    dot_scaled = (normal.x * hit_pos->x + normal.y * hit_pos->y + normal.z * hit_pos->z) * -2.0f;
    bounce_x = dot_scaled * normal.x + hit_pos->x;
    bounce_y = dot_scaled * normal.y + hit_pos->y;
    bounce_z = dot_scaled * normal.z + hit_pos->z;

    g_ack_bounce[0] = (s32)((f64)bounce_x * (f64)ACKNEX_FIXED_SCALE_F);
    g_ack_bounce[1] = (s32)((f64)bounce_y * (f64)ACKNEX_FIXED_SCALE_F);
    g_ack_bounce[2] = (s32)((f64)bounce_z * (f64)ACKNEX_FIXED_SCALE_F);

    g_ack_normal[0] = (s32)((f64)normal.x * (f64)ACKNEX_FIXED_SCALE_F);
    g_ack_normal[1] = (s32)((f64)normal.y * (f64)ACKNEX_FIXED_SCALE_F);
    g_ack_normal[2] = (s32)((f64)normal.z * (f64)ACKNEX_FIXED_SCALE_F);
}

void CCollisionBsp_ComputeSweptTraceWorldAABB(K22Aabb *out_aabb, K22SweptTraceWork *work)
{
    K22Aabb local_bounds;

    CCollisionBsp_ResetAABBInverted(&local_bounds);
    CCollisionBsp_ExpandAABBWithPoint(&local_bounds, &work->ray_start);
    CCollisionBsp_ExpandAABBWithPoint(&local_bounds, &work->ray_end);

    if (work->use_entity_hull != 0U) {
        f32      expand_radius = (work->use_cached_pvs != 0U) ? work->hull_radius : (work->hull_radius + work->margin_radius);
        K22Vec3f sample_pt;

        sample_pt.x = work->ray_start.x + expand_radius;
        sample_pt.y = work->ray_start.y + expand_radius;
        sample_pt.z = work->ray_start.z + expand_radius;
        CCollisionBsp_ExpandAABBWithPoint(&local_bounds, &sample_pt);

        sample_pt.x = work->ray_start.x - expand_radius;
        sample_pt.y = work->ray_start.y - expand_radius;
        sample_pt.z = work->ray_start.z - expand_radius;
        CCollisionBsp_ExpandAABBWithPoint(&local_bounds, &sample_pt);

        sample_pt.x = work->ray_end.x + expand_radius;
        sample_pt.y = work->ray_end.y + expand_radius;
        sample_pt.z = work->ray_end.z + expand_radius;
        CCollisionBsp_ExpandAABBWithPoint(&local_bounds, &sample_pt);

        sample_pt.x = work->ray_end.x - expand_radius;
        sample_pt.y = work->ray_end.y - expand_radius;
        sample_pt.z = work->ray_end.z - expand_radius;
        CCollisionBsp_ExpandAABBWithPoint(&local_bounds, &sample_pt);
    }

    *out_aabb = local_bounds;
}

void CCollisionBsp_CollideSweptTraceAgainstDynamicEntities(K22SweptTraceWork *work, f32 ray_length)
{
    void **rigid_first = (void **)(uintptr_t)g_phys_state_42;
    void **rigid_last = (void **)(uintptr_t)g_phys_state_43;
    void **cur;

    for (cur = rigid_first; cur != rigid_last; cur++) {
        K22TraceTargetNode *target_node;

        if (work->entity_type_mask == 0U) {
            break;
        }
        target_node = CPhysicsOde_LookupRigidBodyByContextId(*cur);
        CCollisionBsp_TestSweptColliderAgainstEntity(work, ray_length, target_node);
    }
}

void CCollisionBsp_CollideSweptTraceAgainstStaticEntities(K22SweptTraceWork *work, f32 ray_length)
{
    if (work->use_polygon_bounds == 0U) {
        K22StaticEntitySweepCallback callback;
        void                        *phys_world = CPhysicsOde_GetGlobalPhysicsWorldHandle();
        f32                          sweep_radius = work->hull_radius + work->margin_radius + ray_length;

        callback.lpVtbl = &s_static_entity_sweep_vtbl;
        callback.work = work;
        callback.ray_length = ray_length;

        CPhysicsOde_ProcessPendingSphereTreeUpdates(phys_world);
        CPhysicsOde_BuildSphereTreeRoot(
            CPhysicsOde_GetGlobalPhysicsWorldHandle(),
            &work->ray_start,
            sweep_radius,
            &callback);
    } else {
        K22TraceTargetNode **colliders = (K22TraceTargetNode **)(uintptr_t)g_phys_state_23;
        s32                  collider_idx = 0;

        while (collider_idx < CPhysicsOde_GetActiveColliderCount()) {
            if (work->entity_type_mask == 0U) {
                break;
            }
            CCollisionBsp_TestSweptColliderAgainstEntity(work, ray_length, colliders[collider_idx]);
            collider_idx += 1;
        }
    }
}

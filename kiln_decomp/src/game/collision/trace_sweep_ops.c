/* Collision trace sweep initialization, BSP PVS leaf traversal, single move-sweep step, and triangle extraction. */
#include "collision/trace_sweep_ops.h"

#include <math.h>
#include <stdlib.h>

static f32 CCollisionBsp_AdvanceCoord(f32 start_coord, f32 dir_coord, f32 dist)
{
    return start_coord + dir_coord * dist;
}

void CCollisionBsp_ExecuteSingleCMoveSweepStep(
    K22SweptTraceWork *work,
    const K22Vec3f    *start_pos,
    f32                step_length,
    K22Vec3f          *move_dir,
    K22SpatialEntity  *ignore_entity,
    u8                 export_to_script,
    u8                 commit_entity_pos)
{
    K22Vec3f snapped_start;
    K22Vec3f quantized_end;
    K22Vec3f ray_delta;
    f32      quantized_step;
    f32      hit_dist;
    f32      remaining_dist;

    if ((f32)fabs((f64)move_dir->x) < K22_CMOVE_DIR_AXIS_SNAP_EPS) {
        move_dir->x = 0.0f;
    }
    if ((f32)fabs((f64)move_dir->y) < K22_CMOVE_DIR_AXIS_SNAP_EPS) {
        move_dir->y = 0.0f;
    }
    if ((f32)fabs((f64)move_dir->z) < K22_CMOVE_DIR_AXIS_SNAP_EPS) {
        move_dir->z = 0.0f;
    }
    CMath_NormalizeVector3(move_dir);

    snapped_start.x = Acknex_UpdateTraceCollisionMargin(start_pos->x);
    snapped_start.y = Acknex_UpdateTraceCollisionMargin(start_pos->y);
    snapped_start.z = Acknex_UpdateTraceCollisionMargin(start_pos->z);

    quantized_end.x = Acknex_UpdateTraceCollisionMargin(snapped_start.x + move_dir->x * step_length);
    quantized_end.y = Acknex_UpdateTraceCollisionMargin(snapped_start.y + move_dir->y * step_length);
    quantized_end.z = Acknex_UpdateTraceCollisionMargin(snapped_start.z + move_dir->z * step_length);

    ray_delta.x = quantized_end.x - snapped_start.x;
    ray_delta.y = quantized_end.y - snapped_start.y;
    ray_delta.z = quantized_end.z - snapped_start.z;
    (void)sqrtf(ray_delta.x * ray_delta.x + ray_delta.y * ray_delta.y + ray_delta.z * ray_delta.z);

    quantized_step = Acknex_UpdateTraceCollisionMargin(step_length);
    work->result_entity = ignore_entity;
    work->ray_start = snapped_start;
    work->ray_end.x = CCollisionBsp_AdvanceCoord(snapped_start.x, move_dir->x, quantized_step);
    work->ray_end.y = CCollisionBsp_AdvanceCoord(snapped_start.y, move_dir->y, quantized_step);
    work->ray_end.z = CCollisionBsp_AdvanceCoord(snapped_start.z, move_dir->z, quantized_step);
    CCollisionBsp_InitCTraceQueryFlagsAndBounds(work);

    hit_dist = CCollisionBsp_ExecuteNewCTraceCollisionQuery(work);
    if (Acknex_UpdateTraceCollisionMargin(hit_dist) <= K22_CMOVE_STEP_ZERO_EPS) {
        remaining_dist = 0.0f;
    } else {
        remaining_dist = Acknex_UpdateTraceCollisionMargin(hit_dist - K22_CMOVE_HIT_BACKOFF_EPS);
    }

    if (export_to_script != 0U) {
        Acknex_ExportTraceHitResultToScriptVars(work);
        work->use_cached_pvs = 1U;
    }

    if (work->hit_found == 0U) {
        if (commit_entity_pos != 0U) {
            K22Vec3f final_pos;
            work->hit_pos.x = 0.0f;
            work->hit_pos.y = 0.0f;
            work->hit_pos.z = 0.0f;
            final_pos.x = start_pos->x + move_dir->x * hit_dist;
            final_pos.y = start_pos->y + move_dir->y * hit_dist;
            final_pos.z = start_pos->z + move_dir->z * hit_dist;
            work->source_entity->base.x = (s32)(final_pos.x * ACKNEX_FIXED_SCALE_F);
            work->source_entity->base.y = (s32)(final_pos.y * ACKNEX_FIXED_SCALE_F);
            work->source_entity->base.z = (s32)(final_pos.z * ACKNEX_FIXED_SCALE_F);
        }
    } else if (commit_entity_pos != 0U && remaining_dist > 0.0f) {
        K22Vec3f backed_off_pos;
        backed_off_pos.x = start_pos->x + move_dir->x * remaining_dist;
        backed_off_pos.y = start_pos->y + move_dir->y * remaining_dist;
        backed_off_pos.z = start_pos->z + move_dir->z * remaining_dist;
        CMath_GenerateRandomVarVec3(&backed_off_pos, &work->source_entity->base.x);
    }
}

void CCollisionBsp_CollideTraceAgainstBspLeaf(K22SweptTraceWork *work, s32 leaf_index)
{
    BspCollidersExtK22BspLeafColliderVector *collider_vec = (BspCollidersExtK22BspLeafColliderVector *)(void *)(uintptr_t)g_bsp_state_109;
    K22WmbLevelData          *level_data = (K22WmbLevelData *)(void *)(uintptr_t)g_bsp_state_110;
    BspCollidersExtK22BspLeafCollider       *leaf_collider = &collider_vec->first[leaf_index];
    K22WmbBspLeaf            *bsp_leaf = &level_data->leaves_as_nodes[leaf_index];
    K22SpatialEntity         *world_ent;

    if (leaf_collider->geom_solid != NULL) {
        world_ent = (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_13;
        CPhysicsOde_RecordCollisionHitResult(NULL, world_ent, (WmbLoaderK22WmbSurface *)(void *)bsp_leaf, 0U);
        CPhysicsOde_StaticInit_PhysicsContacts_Atexit(leaf_collider->geom_solid, work);
    }

    if (work->ignore_passable != 0U && leaf_collider->geom_passable != NULL) {
        world_ent = (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_13;
        CPhysicsOde_RecordCollisionHitResult(NULL, world_ent, (WmbLoaderK22WmbSurface *)(void *)bsp_leaf, 1U);
        CPhysicsOde_StaticInit_PhysicsContacts_Atexit(leaf_collider->geom_passable, work);
    }
}

void CCollisionBsp_CollideSweptTraceAgainstTerrain(
    K22SweptTraceWork      *work,
    K22TraceTargetCollider *collider,
    K22TraceTargetNode     *target_node)
{
    K22Aabb                   sweep_aabb;
    K22TerrainGeomIndexVector cell_indices;
    K22TerrainCollider       *terrain = (K22TerrainCollider *)(void *)collider;
    u32                      *cell_iter;

    if (CCollisionBsp_CanEntityCollideWithTerrain(collider, work) == 0U) {
        return;
    }

    CCollisionBsp_ComputeSweptTraceWorldAABB(&sweep_aabb, work);
    cell_indices.reserved_00 = 0U;
    cell_indices.first = NULL;
    cell_indices.last = NULL;
    cell_indices.end = NULL;

    if (CCollisionBsp_CollectOverlappingTerrainGridCells(terrain, &sweep_aabb, &cell_indices) != 0U) {
        if (target_node->resolved_entity == NULL) {
            target_node->resolved_entity = (K22SpatialEntity *)CWorldEntityMgr_ResolveEntityHandle(target_node->entity_handle);
        }
        CPhysicsOde_RecordCollisionHitResult(target_node, target_node->resolved_entity, NULL, 0U);

        for (cell_iter = cell_indices.first; cell_iter != cell_indices.last; cell_iter++) {
            void *cell_geom = terrain->cell_geoms.first[*cell_iter];
            CPhysicsOde_StaticInit_PhysicsContacts_Atexit(cell_geom, work);
        }
    }

    if (cell_indices.first != NULL) {
        free(cell_indices.first);
    }
}

void K22_THISCALL CCollisionBsp_InitCTraceQueryFlagsAndBounds(K22SweptTraceWork *self)
{
    u32 flags = self->trace_flags;
    u8  shoot_bit = (u8)((flags >> 10) & 1U);
    u8  sonar_bit = (u8)((flags >> 11) & 1U);
    u8  poly_bit = (u8)((flags >> 12) & 1U);
    u8  tex_bit = (u8)((flags >> 14) & 1U);
    u8  ignore_content_bit = (u8)((flags >> 16) & 1U);
    u32 mask_models;
    u32 mask_passable;
    u32 mask_static;
    s32 i;

    self->activate_shoot = shoot_bit;
    self->activate_sonar = sonar_bit;
    self->use_polygon_bounds = poly_bit;
    self->ignore_content = ignore_content_bit;
    self->scan_texture = tex_bit;

    if ((flags & K22_CTRACE_FLAG_USE_BOX) != 0U && self->source_entity != NULL) {
        self->use_entity_hull = 1U;
    } else {
        self->use_entity_hull = 0U;
    }

    self->ignore_me_entity = (u8)((~flags) & 1U);
    self->ignore_result_entity = (u8)((~(flags >> 1)) & 1U);
    self->ignore_passable = (u8)((~(flags >> 3)) & 1U);
    self->ignore_passents = (u8)((~(flags >> 2)) & 1U);
    self->enable_push_event = (u8)((flags >> 9) & 1U);

    mask_models = (~(flags >> 1)) & K22_CTRACE_MASK_MODELS_BIT;
    mask_passable = (~(flags >> 3)) & K22_CTRACE_MASK_PASSABLE_BIT;
    mask_static = (~(flags << K22_CTRACE_ENT_MASK_SHIFT_BITS)) & K22_CTRACE_MASK_STATIC_BITS;
    self->entity_type_mask = mask_models | mask_passable | mask_static;

    self->push_filter = -1;
    self->passable_hit_seen = 0U;
    self->start_in_solid = 0U;
    self->surface_id = K22_CTRACE_DEFAULT_SURFACE_MASK;
    for (i = 0; i < K22_CTRACE_SURFACE_INFO_DWORDS; i++) {
        self->pad_0x0048[i] = 0U;
    }

    self->ray_start.x = Acknex_UpdateTraceCollisionMargin(self->ray_start.x);
    self->ray_start.y = Acknex_UpdateTraceCollisionMargin(self->ray_start.y);
    self->ray_start.z = Acknex_UpdateTraceCollisionMargin(self->ray_start.z);

    self->ray_end.x = Acknex_UpdateTraceCollisionMargin(self->ray_end.x);
    self->ray_end.y = Acknex_UpdateTraceCollisionMargin(self->ray_end.y);
    self->ray_end.z = Acknex_UpdateTraceCollisionMargin(self->ray_end.z);

    self->ray_dir.x = self->ray_end.x - self->ray_start.x;
    self->ray_dir.y = self->ray_end.y - self->ray_start.y;
    self->ray_dir.z = self->ray_end.z - self->ray_start.z;
    CMath_NormalizeVector3(&self->ray_dir);

    self->hit_pos.x = 0.0f;
    self->hit_pos.y = 0.0f;
    self->hit_pos.z = 0.0f;
    self->bsp_leaf = NULL;
    self->hit_entity = NULL;
    self->target_node = NULL;
    self->hull_radius = 0.0f;
    self->hull_type = 0U;
    self->hit_found = 0U;
    self->ode_ray = NULL;

    if (self->use_cached_pvs == 0U) {
        CCollisionBsp_ResizeIndexVector((K22BspIndexVector *)(void *)&g_physics_and_asset_mgr.sweep_collider_state, 0U, 0U);
        CPhysicsOde_ResizeColliderVector((K22ColliderNodeVector *)(void *)&g_physics_and_asset_mgr.trace_mesh_cache, 0U, NULL);
    }
}

void CCollisionBsp_CollideTraceAgainstBspLeafIfAABBOverlaps(
    K22SweptTraceWork *work,
    const K22Aabb     *query_bounds,
    s32                leaf_index,
    u8                 track_visited)
{
    BspCollidersExtK22BspLeafColliderVector *collider_vec = (BspCollidersExtK22BspLeafColliderVector *)(void *)(uintptr_t)g_bsp_state_109;
    K22WmbLevelData          *level_data = (K22WmbLevelData *)(void *)(uintptr_t)g_bsp_state_110;
    BspCollidersExtK22BspLeafCollider       *leaf_collider = &collider_vec->first[leaf_index];
    K22WmbBspLeaf            *bsp_leaf = &level_data->leaves_as_nodes[leaf_index];
    u8                        solid_added = 0U;
    u8                        test_passable = work->ignore_passable;
    K22SpatialEntity         *world_ent;

    if (leaf_collider->geom_solid == NULL && leaf_collider->geom_passable == NULL) {
        return;
    }

    if (CCollisionBsp_TestAABBOverlap(&leaf_collider->bounds, query_bounds) == 0U) {
        return;
    }

    if (leaf_collider->geom_solid != NULL) {
        if (track_visited != 0U) {
            CPhysicsOde_PushBackDwordVector((K22BspLeafIdVector *)(void *)&g_physics_and_asset_mgr.sweep_collider_state, &leaf_index);
            solid_added = 1U;
        }
        world_ent = (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_13;
        CPhysicsOde_RecordCollisionHitResult(NULL, world_ent, (WmbLoaderK22WmbSurface *)(void *)bsp_leaf, 0U);
        CPhysicsOde_StaticInit_PhysicsContacts_Atexit(leaf_collider->geom_solid, work);
    }

    if (test_passable != 0U && leaf_collider->geom_passable != NULL) {
        if (track_visited != 0U && solid_added == 0U) {
            CPhysicsOde_PushBackDwordVector((K22BspLeafIdVector *)(void *)&g_physics_and_asset_mgr.sweep_collider_state, &leaf_index);
        }
        world_ent = (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_13;
        CPhysicsOde_RecordCollisionHitResult(NULL, world_ent, (WmbLoaderK22WmbSurface *)(void *)bsp_leaf, 1U);
        CPhysicsOde_StaticInit_PhysicsContacts_Atexit(leaf_collider->geom_passable, work);
    }
}

void CCollisionBsp_CollideSweptTraceAgainstBspPvs(K22SweptTraceWork *work)
{
    K22Aabb          sweep_aabb;
    void            *bsp_model;
    K22WmbLevelData *level_data;
    void            *start_leaf;
    u8              *pvs_bytes;
    s32              pvs_byte_count;
    s32              byte_idx;

    if (work->use_cached_pvs != 0U) {
        const s32 *leaf_first = (const s32 *)(const void *)(uintptr_t)g_bsp_state_105;
        const s32 *leaf_last = (const s32 *)(const void *)(uintptr_t)g_bsp_state_106;

        if (leaf_first != NULL) {
            const s32 *leaf_cur;
            for (leaf_cur = leaf_first; leaf_cur != leaf_last; leaf_cur++) {
                CCollisionBsp_CollideTraceAgainstBspLeaf(work, *leaf_cur);
            }
        }
        return;
    }

    CCollisionBsp_ComputeSweptTraceWorldAABB(&sweep_aabb, work);
    bsp_model = (void *)(uintptr_t)g_bsp_state_111;
    if (bsp_model == NULL) {
        return;
    }

    start_leaf = CCollisionBsp_FindBspLeafForPointInModel(&work->ray_start, bsp_model);
    level_data = (K22WmbLevelData *)(void *)(uintptr_t)g_bsp_state_110;
    if (start_leaf == NULL) {
        start_leaf = level_data->leaves_as_nodes;
    }

    pvs_bytes = CCollisionBsp_Thunk_DecompressLeafPvs(start_leaf, bsp_model);
    pvs_byte_count = (level_data->num_nodes - 1) / K22_BSP_PVS_LEAF_BIT_COUNT + 1;

    for (byte_idx = 0; byte_idx < pvs_byte_count; byte_idx++) {
        u8 mask_byte = (work->ignore_passable != 0U) ? pvs_bytes[byte_idx] : (u8)K22_BSP_PVS_ALL_VISIBLE_BYTE;

        if (mask_byte != 0U) {
            s32 bit_idx;
            s32 base_leaf = byte_idx * K22_BSP_PVS_LEAF_BIT_COUNT + 1;

            for (bit_idx = 0; bit_idx < K22_BSP_PVS_LEAF_BIT_COUNT; bit_idx++) {
                if ((mask_byte & (1U << (u32)bit_idx)) != 0U) {
                    s32 leaf_idx = base_leaf + bit_idx;
                    if (leaf_idx <= level_data->num_nodes) {
                        CCollisionBsp_CollideTraceAgainstBspLeafIfAABBOverlaps(work, &sweep_aabb, leaf_idx, 1U);
                    }
                }
            }
        }
    }
}

f32 CCollisionBsp_ExecuteNewCTraceCollisionQuery(K22SweptTraceWork *work)
{
    K22WmbLevelData *level_data;
    f32              delta_x;
    f32              delta_y;
    f32              delta_z;
    f32              raw_len;
    f32              quantized_len;

    CPhysicsOde_ResetGlobalTraceHitState();
    if (work->ignore_passable != 0U) {
        level_data = (K22WmbLevelData *)(void *)(uintptr_t)g_bsp_state_110;
        if (level_data != NULL) {
            s32 content = CBspCollisionTree_TestPointContents(&level_data->runtime_nodes, 0, &work->ray_start);
            work->start_in_solid = (content == K22_BSP_TEST_POINT_SOLID_CODE) ? 1U : 0U;
        } else {
            work->start_in_solid = 0U;
        }
    }

    delta_x = work->ray_end.x - work->ray_start.x;
    delta_y = work->ray_end.y - work->ray_start.y;
    delta_z = work->ray_end.z - work->ray_start.z;
    raw_len = sqrtf(delta_x * delta_x + delta_y * delta_y + delta_z * delta_z);
    quantized_len = Acknex_UpdateTraceCollisionMargin(raw_len);

    CCollisionBsp_UpdateTraceCollisionExtents(work, quantized_len);
    work->best_dist = quantized_len;

    if (work->use_cached_pvs == 0U) {
        CCollisionBsp_CollideSweptTraceAgainstDynamicEntities(work, quantized_len);
        CCollisionBsp_CollideSweptTraceAgainstStaticEntities(work, quantized_len);
    } else {
        K22TraceTargetNode **node_first = (K22TraceTargetNode **)(void *)(uintptr_t)g_bsp_state_107;
        K22TraceTargetNode **node_last = (K22TraceTargetNode **)(void *)(uintptr_t)g_bsp_state_108;

        if (node_first != NULL) {
            K22TraceTargetNode **node_cur;
            for (node_cur = node_first; node_cur != node_last; node_cur++) {
                CCollisionBsp_TestSweptColliderAgainstEntity(work, quantized_len, *node_cur);
            }
        }
    }

    if ((work->entity_type_mask & K22_CTRACE_MESH_HIT_BIT) != 0U) {
        CCollisionBsp_CollideSweptTraceAgainstBspPvs(work);
    }

    if (work->ode_ray != NULL) {
        mw_proc_00585030(work->ode_ray);
    }

    CPhysicsOde_ResolveClosestTraceHit(work);
    if (work->hit_found == 0U) {
        work->best_dist = quantized_len;
        return raw_len;
    }

    work->hit_found = 1U;
    work->best_dist = Acknex_UpdateTraceCollisionMargin(work->best_dist);
    {
        K22SpatialEntity *world_ent = (K22SpatialEntity *)(void *)(uintptr_t)g_bsp_state_13;

        if (work->hit_entity == world_ent && world_ent != NULL) {
            work->hit_entity = NULL;
            work->result_entity = NULL;
        } else {
            work->result_entity = work->hit_entity;
        }
    }

    CWorldEntityMgr_UpdateEntityDynamicShadowAndDecal(work, quantized_len);
    Acknex_ExportTraceHitResultToScriptVars(work);

    if (work->result_entity != NULL) {
        if (work->scan_texture != 0U) {
            const K22EntitySlideView *slide_view = (const K22EntitySlideView *)(const void *)work->result_entity;
            K22TraceTargetNode       *target_node = CPhysicsOde_FindColliderByEntityId(slide_view->collider_id);
            K22Vec3f                  local_hit;
            s32                       closest_vtx;

            target_node->primary_collider->lpVtbl->world_to_local(
                target_node->primary_collider,
                &local_hit,
                &work->hit_pos);
            closest_vtx = CCollisionBsp_FindClosestMeshVertexIndex(target_node->primary_collider, &local_hit);
            *(var *)(void *)(uintptr_t)g_bsp_state_7 = (var)(closest_vtx << ACK_FIXED_SHIFT);
            Acknex_ExportTraceHitResultToScriptVars(work);
        }

        if (work->activate_shoot != 0U && (work->result_entity->base.emask & K22_CTRACE_FLAG_ACTIVATE_SHOOT) != 0) {
            CCScriptVM_TriggerEntityEventWithContext(
                work->result_entity->base.event,
                (s32)(uintptr_t)work->result_entity,
                (s32)(uintptr_t)work->source_entity,
                K22_EVENT_SHOOT_CODE);
        }

        if (work->activate_sonar != 0U && (work->result_entity->base.emask & K22_CTRACE_FLAG_ACTIVATE_SONAR) != 0) {
            CCScriptVM_TriggerEntityEventWithContext(
                work->result_entity->base.event,
                (s32)(uintptr_t)work->result_entity,
                (s32)(uintptr_t)work->source_entity,
                K22_EVENT_SONAR_CODE);
        }
    }

    return work->best_dist;
}

void CCollisionBsp_ExtractBspFacesIntoTriMeshArrays(
    WmbLoaderK22WmbSurface     **surfaces,
    s32                 surface_count,
    BspCollidersExtK22BspLeafCollider *out_collider,
    s32                 leaf_index)
{
    K22BspIndexVector edge_vertices;
    s32               surf_idx;

    (void)leaf_index;
    if (surface_count < 1) {
        return;
    }

    edge_vertices.reserved_00 = 0U;
    edge_vertices.first = NULL;
    edge_vertices.last = NULL;
    edge_vertices.end = NULL;

    for (surf_idx = 0; surf_idx < surface_count; surf_idx++) {
        WmbLoaderK22WmbSurface   *surface = surfaces[surf_idx];
        u8               is_passable = (u8)((surface->texinfo->flags >> 6) & 1U);
        s32              num_edges = surface->numedges;
        s32              first_edge = surface->firstedge;
        s32              edge_pos;
        s32              fan_pos;

        CCollisionBsp_ResizeIndexVector(&edge_vertices, (u32)num_edges, 0U);
        for (edge_pos = 0; edge_pos < num_edges; edge_pos++) {
            K22WmbLevelData *level_data = (K22WmbLevelData *)(void *)(uintptr_t)g_bsp_state_110;
            s32              edge_signed = level_data->surfedges[first_edge + edge_pos];
            s32              edge_abs = (edge_signed > 0) ? edge_signed : -edge_signed;
            u32              reverse_side = (edge_signed <= 0) ? 1U : 0U;
            u32              vert_idx = level_data->edges[edge_abs].v[reverse_side];
            K22Vec3f         vert_pos = level_data->vertices[vert_idx];

            CCollisionBsp_ExpandAABBWithPoint(&out_collider->bounds, &vert_pos);
            edge_vertices.first[edge_pos] = vert_idx;
        }

        for (fan_pos = 2; fan_pos < num_edges; fan_pos++) {
            K22BspIndexVector *dst_indices = (is_passable == 0U)
                                           ? &out_collider->solid_indices
                                           : &out_collider->passable_indices;
            CCollisionBsp_ValidateAndAppendBspTriangle(
                dst_indices,
                edge_vertices.first[fan_pos],
                edge_vertices.first[fan_pos - 1],
                edge_vertices.first[0]);
        }
    }

    if (out_collider->solid_indices.first != NULL &&
        (out_collider->solid_indices.last - out_collider->solid_indices.first) == 3) {
        CCollisionBsp_ValidateAndAppendBspTriangle(
            &out_collider->solid_indices,
            out_collider->solid_indices.first[0],
            out_collider->solid_indices.first[1],
            out_collider->solid_indices.first[2]);
    }

    if (out_collider->passable_indices.first != NULL &&
        (out_collider->passable_indices.last - out_collider->passable_indices.first) == 3) {
        CCollisionBsp_ValidateAndAppendBspTriangle(
            &out_collider->passable_indices,
            out_collider->passable_indices.first[0],
            out_collider->passable_indices.first[1],
            out_collider->passable_indices.first[2]);
    }

    if (edge_vertices.first != NULL) {
        free(edge_vertices.first);
    }
}

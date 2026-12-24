/* BSP leaf collider containers, terrain grid collider meshes, octant spheres, and entity swept-collider tests. */
#include "collision/bsp_colliders_ext.h"

#include <stdlib.h>
#include <string.h>

static void CCollisionBsp_CleanupGlobalBspColliders(void)
{
    BspCollidersExtK22BspLeafColliderVector *collider_vec = (BspCollidersExtK22BspLeafColliderVector *)(void *)&g_bsp_state_112;

    if (collider_vec->first != NULL) {
        free(collider_vec->first);
    }
    collider_vec->first = NULL;
    collider_vec->last = NULL;
    collider_vec->end = NULL;
}

static const K22TerrainColliderVtbl s_terrain_collider_dtor_vtbl = {
    CCollisionBsp_ScalarDeletingDtor_TerrainCollider,
    NULL,
    NULL,
    CCollisionBsp_DestroyTerrainCellGeoms,
    NULL,
    NULL,
    NULL,
    NULL,
    { NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    NULL,
    { NULL, NULL },
    NULL,
    { NULL, NULL },
    NULL,
    { NULL, NULL, NULL, NULL, NULL, NULL },
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    { NULL, NULL, NULL, NULL },
    NULL,
    NULL
};

void K22_THISCALL CCollisionBsp_BuildCollisionTrimeshFromBspFaces(
    K22BspMeshBuilder *self,
    WmbLoaderK22WmbSurface    **surfaces,
    s32                surface_count,
    K22BspIndexVector *out_indices,
    u8                 passable_flag)
{
    K22BspIndexVector edge_vertices;
    s32               surf_idx;

    if (surface_count < 1) {
        return;
    }

    edge_vertices.reserved_00 = 0U;
    edge_vertices.first = NULL;
    edge_vertices.last = NULL;
    edge_vertices.end = NULL;

    for (surf_idx = 0; surf_idx < surface_count; surf_idx++) {
        WmbLoaderK22WmbSurface *surface = surfaces[surf_idx];
        u32            surf_passable = ((surface->texinfo->flags & K22_BSP_SURFACE_PASSABLE_BIT) != 0U) ? 1U : 0U;
        s32            num_edges;
        s32            first_edge;
        s32            edge_pos;
        s32            fan_pos;
        K22WmbLevelData *level_data;

        if (surf_passable != (u32)passable_flag) {
            continue;
        }

        num_edges = surface->numedges;
        CCollisionBsp_ResizeIndexVector(&edge_vertices, (u32)num_edges, 0U);
        first_edge = surface->firstedge;
        level_data = self->level_data;

        for (edge_pos = 0; edge_pos < num_edges; edge_pos++) {
            s32 edge_signed = level_data->surfedges[first_edge + edge_pos];
            s32 edge_abs = (edge_signed > 0) ? edge_signed : -edge_signed;
            u32 reverse_side = (edge_signed <= 0) ? 1U : 0U;

            edge_vertices.first[edge_pos] = level_data->edges[edge_abs].v[reverse_side];
        }

        for (fan_pos = 2; fan_pos < num_edges; fan_pos++) {
            CCollisionBsp_AddMeshTriangleIndices(
                self,
                out_indices,
                edge_vertices.first[fan_pos],
                edge_vertices.first[fan_pos - 1],
                edge_vertices.first[0]);
        }
    }

    if (edge_vertices.first != NULL) {
        free(edge_vertices.first);
    }
}

void K22_THISCALL CCollisionBsp_GenerateColliderOctantBoundingSpheres(
    K22TraceTargetCollider *self,
    K22ContactVector20     *out_spheres)
{
    K22OctantSphereRecord sphere;
    K22Vec3f              center_buf;
    K22Vec3f              box_extent;
    K22Vec3f              local_offset;
    K22Vec3f              world_offset;
    K22Mat3x3             rot_mat_buf;
    const K22Aabb        *node_aabb;
    const K22Vec3f       *center_vec;
    const K22Mat3x3      *rot_mat;
    f32                   radius;
    f32                   volume;
    s32                   i;

    if (self->lpVtbl->get_collider_shape_type(self) == K22_TERRAIN_SHAPE_SPHERE) {
        radius = self->lpVtbl->get_radius(self);
        center_vec = self->lpVtbl->get_center(self, &center_buf);
        sphere.center = *center_vec;
        sphere.radius = radius;
        sphere.volume = radius * radius * radius * K22_TERRAIN_SPHERE_VOL_FACTOR;
        Acknex_Vector20PushBack(out_spheres, (const K22ContactRecord20 *)(const void *)&sphere);
        return;
    }

    node_aabb = self->lpVtbl->get_local_aabb(self);
    box_extent.x = node_aabb->max.x - node_aabb->min.x;
    box_extent.y = node_aabb->max.y - node_aabb->min.y;
    box_extent.z = node_aabb->max.z - node_aabb->min.z;
    radius = AcknexApi_Vector3Length(&box_extent) * K22_TERRAIN_BOX_OCTANT_SCALE;
    volume = radius * radius * radius * K22_TERRAIN_SPHERE_VOL_FACTOR;
    sphere.radius = radius;
    sphere.volume = volume;

    for (i = 0; i < K22_TERRAIN_OCTANT_COUNT; i++) {
        local_offset.x = ((i & 1) != 0) ? radius : -radius;
        local_offset.y = ((i & 2) != 0) ? radius : -radius;
        local_offset.z = ((i & 4) != 0) ? radius : -radius;
        rot_mat = self->lpVtbl->get_rot_mat3x3(self, &rot_mat_buf);
        Acknex_Matrix3x3TransformVector(&world_offset, rot_mat, &local_offset);
        center_vec = self->lpVtbl->get_center(self, &center_buf);
        sphere.center.x = center_vec->x + world_offset.x;
        sphere.center.y = center_vec->y + world_offset.y;
        sphere.center.z = center_vec->z + world_offset.z;
        Acknex_Vector20PushBack(out_spheres, (const K22ContactRecord20 *)(const void *)&sphere);
    }
}

void K22_THISCALL CCollisionBsp_BuildTerrainColliderOpcodeMeshAndGrid(
    K22TerrainCollider *self,
    void               *unused_arg)
{
    const K22Aabb            *node_aabb;
    f32                       size_x;
    f32                       size_y;
    f32                       size_z;
    s32                       vertex_count;
    s32                       index_count;
    K22Vec3f                  scale_vec;
    K22Vec3f                  raw_pos;
    const K22Vec3f           *pivot_offset;
    K22SpatialEntity         *entity;
    const K22TerrainMeshDesc *mesh_desc;
    s32                       cell_dim;
    s32                       total_cells;
    s32                       row_block;
    s32                       col_block;
    s32                       i;

    (void)unused_arg;
    node_aabb = self->lpVtbl->get_local_aabb(self);
    size_x = node_aabb->max.x - node_aabb->min.x;
    size_y = node_aabb->max.y - node_aabb->min.y;
    size_z = node_aabb->max.z - node_aabb->min.z;

    if (size_x <= 0.0f) {
        size_x = 1.0f;
    }
    if (size_y <= 0.0f) {
        size_y = 1.0f;
    }
    if (size_z <= 0.0f) {
        size_z = 1.0f;
    }

    self->box_geom = mw_proc_0058e270(self->lpVtbl->get_space(self), size_x, size_y, size_z);
    vertex_count = self->lpVtbl->get_vertex_count(self);
    index_count = self->lpVtbl->get_index_count(self);
    if (vertex_count < 3 || index_count < 1) {
        return;
    }

    self->lpVtbl->get_scale(self, &scale_vec);
    self->raw_vertices = (K22TerrainVertex16 *)crt_operator_new((size_t)vertex_count * sizeof(K22TerrainVertex16));

    for (i = 0; i < vertex_count; i++) {
        self->lpVtbl->get_raw_vertex(self, i, &raw_pos);
        raw_pos.x *= scale_vec.x;
        raw_pos.y *= scale_vec.y;
        raw_pos.z *= scale_vec.z;
        pivot_offset = self->lpVtbl->get_pivot_offset(self);
        self->raw_vertices[i].pos.x = raw_pos.x;
        self->raw_vertices[i].pos.y = raw_pos.y;
        self->raw_vertices[i].pos.z = raw_pos.z - pivot_offset->z;
    }

    entity = self->lpVtbl->get_entity(self);
    mesh_desc = (const K22TerrainMeshDesc *)entity->asset->data;
    self->terrain_cols = mesh_desc->vertex_cols - 1;
    self->terrain_rows = mesh_desc->vertex_rows - 1;

    node_aabb = self->lpVtbl->get_local_aabb(self);
    self->cell_step_x = (node_aabb->max.x - node_aabb->min.x) / (f32)self->terrain_cols;
    node_aabb = self->lpVtbl->get_local_aabb(self);
    self->cell_step_y = (node_aabb->max.y - node_aabb->min.y) / (f32)self->terrain_rows;

    cell_dim = (s32)(*g_ack_terrain_cell_size) >> 10;
    self->grid_cols = (self->terrain_cols - 1) / cell_dim + 1;
    self->grid_rows = (self->terrain_rows - 1) / cell_dim + 1;
    total_cells = self->grid_cols * self->grid_rows;
    CCollisionBsp_ResizeTerrainCellVector(&self->cell_geoms, (u32)total_cells, NULL);

    self->cell_scratch_verts = (K22Vec3f *)crt_operator_new((size_t)index_count * sizeof(K22Vec3f));

    for (row_block = 0; row_block < self->grid_rows; row_block++) {
        for (col_block = 0; col_block < self->grid_cols; col_block++) {
            s32       step_dim = (s32)(*g_ack_terrain_cell_size) >> 10;
            K22Vec3f *tri_cursor = self->cell_scratch_verts;
            s32       tri_count = 0;
            s32       local_row;
            s32       local_col;
            s32       cell_flat_idx;
            void     *trimesh_data;
            void     *tri_geom;

            for (local_row = 0; local_row < step_dim; local_row++) {
                for (local_col = 0; local_col < step_dim; local_col++) {
                    s32 quad_col = col_block * step_dim + local_col;
                    if (quad_col < self->terrain_cols) {
                        s32 quad_idx = ((row_block * step_dim + local_row) * self->terrain_cols + quad_col) * 2;
                        if (quad_idx >= 0 && quad_idx < index_count) {
                            self->lpVtbl->write_cell_vertex(self, quad_idx, tri_cursor);
                            tri_cursor += 1;
                            self->lpVtbl->write_cell_vertex(self, quad_idx + 1, tri_cursor);
                            tri_cursor += 1;
                            tri_count += 2;
                        }
                    }
                }
            }

            cell_flat_idx = row_block * self->grid_cols + col_block;
            trimesh_data = mw_proc_0058b250();
            mw_proc_0058b2a0(
                trimesh_data,
                self->raw_vertices,
                self->lpVtbl->get_vertex_count(self),
                self->cell_scratch_verts,
                tri_count * 3);
            tri_geom = mw_proc_0058b510(self->lpVtbl->get_space(self), trimesh_data, NULL, NULL, NULL);
            self->cell_geoms.first[cell_flat_idx] = tri_geom;
        }
    }
}

s32 K22_THISCALL CCollisionBsp_CollideEntityAgainstTerrainGrid(
    K22TerrainCollider     *self,
    K22TraceTargetCollider *other_collider,
    K22OdeContactVector    *out_contacts)
{
    K22Vec3f                  center_buf;
    K22Aabb                   query_aabb;
    K22TerrainGeomIndexVector cell_indices;
    f32                       radius;
    s32                       total_hits = 0;
    u32                      *cell_iter;

    radius = other_collider->lpVtbl->get_radius(other_collider);
    CCollisionBsp_SetAabbFromCenterAndRadius(
        &query_aabb,
        other_collider->lpVtbl->get_center(other_collider, &center_buf),
        radius);

    cell_indices.reserved_00 = 0U;
    cell_indices.first = NULL;
    cell_indices.last = NULL;
    cell_indices.end = NULL;

    if (CCollisionBsp_CollectOverlappingTerrainGridCells(self, &query_aabb, &cell_indices) == 0U) {
        if (cell_indices.first != NULL) {
            free(cell_indices.first);
        }
        return 0;
    }

    for (cell_iter = cell_indices.first; cell_iter != cell_indices.last; cell_iter++) {
        K22OdeContactRecord44 *contact_dst = out_contacts->first + total_hits;
        s32                    capacity = 0;
        s32                    remaining;
        s32                    hit_count;

        if (out_contacts->first != NULL) {
            capacity = (s32)(out_contacts->last - out_contacts->first);
        }
        remaining = (capacity - total_hits) & (s32)K22_ODE_CONTACT_MAX_CAP;
        hit_count = mw_proc_00584db0(
            self->cell_geoms.first[*cell_iter],
            other_collider->lpVtbl->get_ode_geom(other_collider),
            remaining,
            contact_dst,
            (s32)K22_ODE_CONTACT_STRIDE);
        total_hits += hit_count;
    }

    if (cell_indices.first != NULL) {
        free(cell_indices.first);
    }
    return total_hits;
}

void K22_THISCALL CCollisionBsp_ReleaseTerrainCollider(K22TerrainCollider *self)
{
    self->lpVtbl = &s_terrain_collider_dtor_vtbl;
    CCollisionBsp_DestroyTerrainCellGeoms(self);
    if (self->cell_geoms.first != NULL) {
        free(self->cell_geoms.first);
    }
    self->cell_geoms.first = NULL;
    self->cell_geoms.last = NULL;
    self->cell_geoms.end = NULL;
    CCollisionBsp_DestructColliderProxyBase(self);
}

void *K22_THISCALL CCollisionBsp_ScalarDeletingDtor_TerrainCollider(K22TerrainCollider *self, u8 flags)
{
    CCollisionBsp_ReleaseTerrainCollider(self);
    if ((flags & 1U) != 0U) {
        free(self);
    }
    return self;
}

void CCollisionBsp_TestSweptColliderAgainstEntity(
    K22SweptTraceWork  *work,
    f32                 ray_length,
    K22TraceTargetNode *target_node)
{
    u8                      contact_recorded = 0U;
    u8                      scan_triggered = 0U;
    K22TraceTargetCollider *collider;
    K22SpatialEntity       *target_entity;
    f32                     sphere_radius;

    if (target_node->resolved_entity == NULL) {
        target_node->resolved_entity = (K22SpatialEntity *)CWorldEntityMgr_ResolveEntityHandle(target_node->entity_handle);
    }

    collider = target_node->primary_collider;
    target_entity = target_node->resolved_entity;

    if (CCollisionBsp_TestEntityBoundingSphereOverlap(work, target_entity, collider) != 0U) {
        CCScriptVM_TriggerEntityEventWithContext(
            target_entity->base.event,
            (s32)(uintptr_t)target_entity,
            (s32)(uintptr_t)work->source_entity,
            K22_EVENT_SCAN_CODE);
        scan_triggered = 1U;
        if (work->use_cached_pvs == 0U) {
            CPhysicsOde_PushBackColliderVector(&g_physics_and_asset_mgr.trace_mesh_cache, &target_node);
            contact_recorded = 1U;
        }
    }

    if (CCollisionBsp_FilterEntityCollisionForTrace(target_node, work) == 0U) {
        return;
    }

    sphere_radius = work->hull_radius + work->margin_radius + ray_length;
    if (collider->lpVtbl->sphere_overlap_test(collider, &work->ray_start, sphere_radius) == 0U) {
        return;
    }

    if (work->use_cached_pvs == 0U && contact_recorded == 0U) {
        CPhysicsOde_PushBackColliderVector(&g_physics_and_asset_mgr.trace_mesh_cache, &target_node);
    }

    if (collider->lpVtbl->is_terrain_collider(collider) != 0U) {
        CCollisionBsp_CollideSweptTraceAgainstTerrain(work, collider, target_node);
        return;
    }

    if ((work->ignore_passents == 0U || work->start_in_solid == 0U) &&
        (work->use_polygon_bounds == 0U || scan_triggered != 0U || ((target_entity->base.emask & K22_TRACE_MODE_ACTIVATE_SHOOT) == 0))) {
        CCollisionBsp_TestPointColliderContactAndTriggerEvent(work, collider, target_node, &scan_triggered);
    }

    if (collider->lpVtbl->get_geom_kind(collider) == K22_TERRAIN_GEOM_KIND_MESH &&
        work->ignore_passents != 0U) {
        CCollisionBsp_ExecuteEntityMeshSweptTest(work, collider, target_node);
    }

    if (CCollisionBsp_QueryActiveColliderGeometry(collider) == NULL) {
        return;
    }

    if (target_node->resolved_entity == NULL) {
        target_node->resolved_entity = (K22SpatialEntity *)CWorldEntityMgr_ResolveEntityHandle(target_node->entity_handle);
    }
    CPhysicsOde_RecordCollisionHitResult(target_node, target_node->resolved_entity, NULL, 0U);

    if (work->use_entity_hull != 0U && ((target_entity->base.flags & POLYGON) == 0)) {
        CPhysicsOde_StaticInit_PhysicsContacts_Atexit(
            CCollisionBsp_SyncProxyGeomTransform(collider),
            work);
    } else {
        CPhysicsOde_StaticInit_PhysicsContacts_Atexit(
            CCollisionBsp_QueryActiveColliderGeometry(collider),
            work);
    }
}

BspCollidersExtK22BspLeafCollider *CCollisionBsp_CopyBspLeafColliderRangeForward(
    const BspCollidersExtK22BspLeafCollider *first,
    const BspCollidersExtK22BspLeafCollider *last,
    BspCollidersExtK22BspLeafCollider       *dst)
{
    const BspCollidersExtK22BspLeafCollider *src = first;
    BspCollidersExtK22BspLeafCollider       *out = dst;

    while (src != last) {
        CCollisionBsp_AssignBspIndexVector(&out->solid_indices, &src->solid_indices);
        CCollisionBsp_AssignBspIndexVector(&out->passable_indices, &src->passable_indices);
        out->geom_solid = src->geom_solid;
        out->geom_passable = src->geom_passable;
        out->bounds = src->bounds;
        src += 1;
        out += 1;
    }
    return out;
}

BspCollidersExtK22BspLeafCollider *CCollisionBsp_CopyBspLeafColliderRangeBackward(
    const BspCollidersExtK22BspLeafCollider *first,
    const BspCollidersExtK22BspLeafCollider *last,
    BspCollidersExtK22BspLeafCollider       *dst_end)
{
    const BspCollidersExtK22BspLeafCollider *src = last;
    BspCollidersExtK22BspLeafCollider       *out = dst_end;

    while (first != src) {
        src -= 1;
        out -= 1;
        CCollisionBsp_AssignBspIndexVector(&out->solid_indices, &src->solid_indices);
        CCollisionBsp_AssignBspIndexVector(&out->passable_indices, &src->passable_indices);
        out->geom_solid = src->geom_solid;
        out->geom_passable = src->geom_passable;
        out->bounds = src->bounds;
    }
    return out;
}

void CCollisionBsp_StaticInit_BspColliders_Atexit(
    void *leaf_entry,
    void *rigid_body,
    u32   ode_world,
    u32   ode_contact_group)
{
    const K22BspLeafTrimeshEntry *leaf = (const K22BspLeafTrimeshEntry *)leaf_entry;
    K22BspContactBody *body = (K22BspContactBody *)rigid_body;
    K22BspContactBufferVec44 *contact_vec = (K22BspContactBufferVec44 *)(void *)&g_bsp_state_112;
    K22TraceTargetNode *body_node;
    void *body_geom_wrapper;
    void *body_ode_geom;
    s32 contact_count;
    f32 friction_mu;
    f32 bounce;
    f32 min_speed;
    K22SpatialEntity *body_entity;

    (void)ode_world;
    (void)ode_contact_group;

    if ((g_bsp_state_114 & 1U) == 0U) {
        K22OdeContactRecord44 empty_proto;
        g_bsp_state_114 |= 1U;
        memset(&empty_proto, 0, sizeof(empty_proto));
        CPhysicsOde_ConstructVertex44VectorWithPrototype(contact_vec, K22_BSP_CONTACT_POOL_CAP, &empty_proto);
        crt_atexit(CCollisionBsp_CleanupGlobalBspColliders);
    }

    friction_mu = body->lpVtbl->get_friction(body);
    bounce = body->lpVtbl->get_bounce(body);
    min_speed = body->lpVtbl->get_min_impact_speed(body);

    body_node = CPhysicsOde_LookupRigidBodyByContextId(body);
    if (body_node->is_static_mesh == 0U) {
        body_geom_wrapper = body_node->alt_collider;
    } else {
        body_geom_wrapper = body_node->primary_collider;
    }
    body_ode_geom = ((K22BspContactGeomObj *)body_geom_wrapper)->lpVtbl->get_ode_geom(body_geom_wrapper);

    contact_count = mw_proc_00584db0(
        leaf->trimesh_geom,
        body_ode_geom,
        (s32)K22_BSP_CONTACT_POOL_CAP,
        (K22OdeContactRecord44 *)(void *)(uintptr_t)g_bsp_state_113,
        (s32)K22_ODE_CONTACT_STRIDE);

    body_node = CPhysicsOde_LookupRigidBodyByContextId(body);
    if (body_node->resolved_entity == NULL) {
        body_node->resolved_entity = (K22SpatialEntity *)CWorldEntityMgr_ResolveEntityHandle(body_node->entity_handle);
    }
    body_entity = body_node->resolved_entity;

    if (contact_count > 0) {
        const K22OdeContactRecord44 *records = (const K22OdeContactRecord44 *)(const void *)(uintptr_t)g_bsp_state_113;
        s32 idx;

        for (idx = 0; idx < contact_count; idx += 1) {
            K22BspLeafContactEntry104 entry;

            memset(&entry, 0, sizeof(entry));
            entry.contact = records[idx];
            entry.surface_mode = (bounce <= 0.0f) ? K22_BSP_CONTACT_MODE_NO_FRICTION : K22_BSP_CONTACT_MODE_DEFAULT;
            entry.mu = friction_mu;
            entry.mu2 = 0.0f;
            entry.bounce = bounce;
            entry.bounce_vel = min_speed;

            if ((body_entity->base.emask & K22_BSP_EMASK_ENABLE_FRICTION_BIT) != 0U) {
                K22Vec3f vel;
                f32 vel_sq;
                f32 min_sq = min_speed * min_speed;

                body->lpVtbl->get_linear_velocity(body, &vel);
                vel_sq = vel.x * vel.x + vel.y * vel.y + vel.z * vel.z;
                if (min_sq < vel_sq) {
                    g_ack_target[0] = (s32)(entry.contact.pos.x * ACK_FIXED_SCALE);
                    g_ack_target[1] = (s32)(entry.contact.pos.y * ACK_FIXED_SCALE);
                    g_ack_target[2] = (s32)(entry.contact.pos.z * ACK_FIXED_SCALE);
                    g_ack_normal[0] = (s32)(entry.contact.normal.x * ACK_FIXED_SCALE);
                    g_ack_normal[1] = (s32)(entry.contact.normal.y * ACK_FIXED_SCALE);
                    g_ack_normal[2] = (s32)(entry.contact.normal.z * ACK_FIXED_SCALE);
                    *g_ack_ph_cancel_contact = 0;
                    CCScriptVM_TriggerEntityEventWithContext(
                        body_entity->base.event,
                        (s32)(uintptr_t)body_entity,
                        0,
                        (s32)K22_EVENT_FRICTION_CODE);
                }
            }

            CPhysicsOde_RegisterAndClusterPhysicsContact(&entry);
        }
    }

    if (contact_count != 0) {
        const K22OdeContactRecord44 *first_rec = (const K22OdeContactRecord44 *)(const void *)(uintptr_t)g_bsp_state_113;

        body_node = CPhysicsOde_LookupRigidBodyByContextId(body);
        if (body_node->resolved_entity == NULL) {
            body_node->resolved_entity = (K22SpatialEntity *)CWorldEntityMgr_ResolveEntityHandle(body_node->entity_handle);
        }
        body_entity = body_node->resolved_entity;

        if ((body_entity->base.emask & K22_EMASK_ENABLE_BLOCK_BIT) != 0U &&
            (body_entity->base.emask & K22_EMASK_BLOCKED_STOP_BIT) == 0U) {
            K22Vec3f hit_normal;
            K22Vec3f vel;
            K22Vec3f scaled_vel;

            g_ack_target[0] = (s32)(first_rec->pos.x * ACK_FIXED_SCALE);
            g_ack_target[1] = (s32)(first_rec->pos.y * ACK_FIXED_SCALE);
            g_ack_target[2] = (s32)(first_rec->pos.z * ACK_FIXED_SCALE);
            g_ack_normal[0] = (s32)(first_rec->normal.x * ACK_FIXED_SCALE);
            g_ack_normal[1] = (s32)(first_rec->normal.y * ACK_FIXED_SCALE);
            g_ack_normal[2] = (s32)(first_rec->normal.z * ACK_FIXED_SCALE);

            hit_normal = first_rec->normal;
            body->lpVtbl->get_linear_velocity(body, &vel);
            scaled_vel.x = vel.x * bounce;
            scaled_vel.y = vel.y * bounce;
            scaled_vel.z = vel.z * bounce;
            CMath_ComputeReflectionVector(&hit_normal, &scaled_vel);

            CCScriptVM_TriggerEntityEventWithContext(
                body_entity->base.event,
                (s32)(uintptr_t)body_entity,
                0,
                (s32)K22_EVENT_BLOCK_CODE);
        }
        body_entity->base.emask |= (s32)K22_EMASK_BLOCKED_STOP_BIT;
    }
}

void CCollisionBsp_FillBspLeafColliderRange(
    BspCollidersExtK22BspLeafCollider       *first,
    BspCollidersExtK22BspLeafCollider       *last,
    const BspCollidersExtK22BspLeafCollider *fill_val)
{
    BspCollidersExtK22BspLeafCollider *cur;

    for (cur = first; cur != last; cur++) {
        CCollisionBsp_AssignBspIndexVector(&cur->solid_indices, &fill_val->solid_indices);
        CCollisionBsp_AssignBspIndexVector(&cur->passable_indices, &fill_val->passable_indices);
        cur->geom_solid = fill_val->geom_solid;
        cur->geom_passable = fill_val->geom_passable;
        cur->bounds = fill_val->bounds;
    }
}

BspCollidersExtK22BspLeafCollider **K22_THISCALL CCollisionBsp_EraseBspLeafColliderRange(
    BspCollidersExtK22BspLeafColliderVector *self,
    BspCollidersExtK22BspLeafCollider      **out_iter,
    BspCollidersExtK22BspLeafCollider       *first,
    BspCollidersExtK22BspLeafCollider       *last)
{
    BspCollidersExtK22BspLeafCollider *new_last;
    BspCollidersExtK22BspLeafCollider *destroy_cur;

    if (first != last) {
        new_last = CCollisionBsp_CopyBspLeafColliderRangeForward(last, self->last, first);
        for (destroy_cur = new_last; destroy_cur != self->last; destroy_cur++) {
            CCollisionBsp_DestroyBspLeafCollider(destroy_cur);
        }
        self->last = new_last;
    }
    *out_iter = first;
    return out_iter;
}

BspCollidersExtK22BspLeafCollider *K22_STDCALL CCollisionBsp_AppendNBspCollider64VectorRange(
    BspCollidersExtK22BspLeafCollider       *dst,
    u32                       count,
    const BspCollidersExtK22BspLeafCollider *fill_val)
{
    CCollisionBsp_FillConstructBspLeafColliderRange(dst, count, fill_val);
    return dst + count;
}

void K22_THISCALL CCollisionBsp_InsertBspCollider64VectorRange(
    BspCollidersExtK22BspLeafColliderVector *self,
    BspCollidersExtK22BspLeafCollider       *pos,
    u32                       count,
    const BspCollidersExtK22BspLeafCollider *fill_val)
{
    BspCollidersExtK22BspLeafCollider  fill_copy;
    u32                 cur_size;
    u32                 cur_cap;
    u32                 new_cap;
    BspCollidersExtK22BspLeafCollider *new_buf;
    BspCollidersExtK22BspLeafCollider *write_cursor;
    u32                 tail_count;

    CCollisionBsp_CopyBspColliderVector(&fill_copy, fill_val);
    if (count == 0U) {
        CCollisionBsp_DestroyBspLeafCollider(&fill_copy);
        return;
    }

    cur_size = (self->first != NULL) ? (u32)(self->last - self->first) : 0U;
    cur_cap = (self->first != NULL) ? (u32)(self->end - self->first) : 0U;
    if ((K22_BSP_VECTOR_MAX_COUNT_64 - cur_size) < count) {
        CCollisionBsp_ThrowBspColliderVectorLengthError();
    }

    if (cur_cap < cur_size + count) {
        u32 half_cap = cur_cap >> 1;

        new_cap = ((K22_BSP_VECTOR_MAX_COUNT_64 - half_cap) >= cur_cap) ? (cur_cap + half_cap) : 0U;
        if (new_cap < cur_size + count) {
            new_cap = cur_size + count;
        }
        new_buf = (BspCollidersExtK22BspLeafCollider *)crt_operator_new((size_t)new_cap * K22_BSP_COLLIDER_ELEMENT_SIZE);
        write_cursor = CCollisionBsp_ConstructBspLeafColliderRange(self->first, pos, new_buf);
        CCollisionBsp_FillConstructBspLeafColliderRange(write_cursor, count, &fill_copy);
        write_cursor += count;
        CCollisionBsp_ConstructBspLeafColliderRange(pos, self->last, write_cursor);

        if (self->first != NULL) {
            CCollisionBsp_DestroyBspCollider64Range(self->first, self->last);
            free(self->first);
        }
        self->end = new_buf + new_cap;
        self->last = new_buf + cur_size + count;
        self->first = new_buf;
        CCollisionBsp_DestroyBspLeafCollider(&fill_copy);
        return;
    }

    tail_count = (u32)(self->last - pos);
    if (tail_count < count) {
        u32 overflow_count = count - tail_count;

        CCollisionBsp_ConstructBspLeafColliderRange(pos, self->last, pos + count);
        CCollisionBsp_AppendNBspCollider64VectorRange(self->last, overflow_count, &fill_copy);
        self->last += count;
        CCollisionBsp_FillBspLeafColliderRange(pos, self->last - count, &fill_copy);
    } else {
        BspCollidersExtK22BspLeafCollider *old_last = self->last;
        BspCollidersExtK22BspLeafCollider *split_pos = old_last - count;

        self->last = CCollisionBsp_ConstructBspLeafColliderRange(split_pos, old_last, old_last);
        CCollisionBsp_CopyBspLeafColliderRangeBackward(pos, split_pos, old_last);
        CCollisionBsp_FillBspLeafColliderRange(pos, pos + count, &fill_copy);
    }

    CCollisionBsp_DestroyBspLeafCollider(&fill_copy);
}

void K22_THISCALL CCollisionBsp_ResizeBspLeafColliderVector(
    BspCollidersExtK22BspLeafColliderVector *self,
    u32                       new_size,
    BspCollidersExtK22BspLeafCollider        default_val)
{
    u32                 cur_size = (self->first != NULL) ? (u32)(self->last - self->first) : 0U;
    BspCollidersExtK22BspLeafCollider *unused_iter = NULL;

    if (cur_size < new_size) {
        CCollisionBsp_InsertBspCollider64VectorRange(self, self->last, new_size - cur_size, &default_val);
    } else if (self->first != NULL && new_size < cur_size) {
        CCollisionBsp_EraseBspLeafColliderRange(self, &unused_iter, self->first + new_size, self->last);
    }

    CCollisionBsp_DestroyBspLeafCollider(&default_val);
}

u8 CCollisionBsp_BuildBspWorldCollisionMeshes(K22SpatialAssetDesc *level_asset)
{
    K22WmbLevelData          *level_data;
    BspCollidersExtK22BspLeafColliderVector *collider_vec;
    BspCollidersExtK22BspLeafCollider        default_collider;
    s32                       leaf_count;
    s32                       leaf_idx;

    if (level_asset == NULL || level_asset->data == NULL) {
        return 0U;
    }

    g_bsp_state_111 = (u32)(uintptr_t)level_asset;
    level_data = (K22WmbLevelData *)level_asset->data;
    g_bsp_state_110 = (u32)(uintptr_t)level_data;

    collider_vec = (BspCollidersExtK22BspLeafColliderVector *)crt_operator_new(sizeof(BspCollidersExtK22BspLeafColliderVector));
    if (collider_vec != NULL) {
        collider_vec->first = NULL;
        collider_vec->last = NULL;
        collider_vec->end = NULL;
    } else {
        collider_vec = NULL;
    }

    g_bsp_state_109 = (u32)(uintptr_t)collider_vec;
    if (collider_vec == NULL) {
        return 0U;
    }

    leaf_count = level_data->num_nodes;
    CCollisionBsp_ZeroBspColliderState(&default_collider);
    CCollisionBsp_ResizeBspLeafColliderVector(collider_vec, (u32)(leaf_count + 1), default_collider);

    if (level_data->num_nodes >= 0) {
        CCollisionBsp_ResetAABBInverted(&collider_vec->first[0].bounds);
        for (leaf_idx = K22_BSP_LEAF_INDEX_ONE; leaf_idx < level_data->num_nodes + 1; leaf_idx++) {
            K22WmbBspLeaf *leaf = &level_data->leaves_as_nodes[leaf_idx];
            s32            mark_count = (s32)leaf->num_marksurfaces;

            if (mark_count > 0) {
                BspCollidersExtK22BspLeafCollider *leaf_collider = &collider_vec->first[leaf_idx];
                WmbLoaderK22WmbSurface     **mark_surfaces = (WmbLoaderK22WmbSurface **)leaf->first_marksurface;

                CCollisionBsp_ExtractBspFacesIntoTriMeshArrays(mark_surfaces, mark_count, leaf_collider, leaf_idx);
                CCollisionBsp_BuildBspOpcodeCollisionTriMesh(leaf_collider, K22_BSP_COLLIDER_SOLID_MODE);
                CCollisionBsp_BuildBspOpcodeCollisionTriMesh(leaf_collider, K22_BSP_COLLIDER_PASSABLE_MODE);
            }
        }
    }

    return 1U;
}

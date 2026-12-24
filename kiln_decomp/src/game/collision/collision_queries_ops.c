/* Scaled mesh collision bounds and planes, hull transforms, BSP PVS leaf queries, and index vector operations. */

#include "collision/collision_queries_ops.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static f32 compute_triangle_normal(
    const K22Vec3f *verts,
    s32 idx0,
    s32 idx1,
    s32 idx2,
    K22Vec3f *out_normal)
{
    const K22Vec3f *vert0 = &verts[idx0];
    const K22Vec3f *vert1 = &verts[idx1];
    const K22Vec3f *vert2 = &verts[idx2];

    f32 edge1_x = vert1->x - vert0->x;
    f32 edge1_y = vert1->y - vert0->y;
    f32 edge1_z = vert1->z - vert0->z;

    f32 edge2_x = vert2->x - vert0->x;
    f32 edge2_y = vert2->y - vert0->y;
    f32 edge2_z = vert2->z - vert0->z;

    out_normal->x = (edge1_y * edge2_z) - (edge1_z * edge2_y);
    out_normal->y = (edge1_z * edge2_x) - (edge1_x * edge2_z);
    out_normal->z = (edge1_x * edge2_y) - (edge1_y * edge2_x);

    return CMath_NormalizeVector3(out_normal);
}

static void append_triangle_indices(
    K22Uint32Vector *out_indices,
    s32 idx0,
    s32 idx1,
    s32 idx2)
{
    u32 index0 = (u32)idx0;
    u32 index1 = (u32)idx1;
    u32 index2 = (u32)idx2;

    CPhysicsOde_PushBackDwordVector(out_indices, &index0);
    CPhysicsOde_PushBackDwordVector(out_indices, &index1);
    CPhysicsOde_PushBackDwordVector(out_indices, &index2);
}

/* Computes the unit face normal and signed plane distance for a scaled mesh triangle. */
void K22_THISCALL CCollisionBsp_ComputeScaledMeshTrianglePlane(
    K22ColliderProxy *self,
    s32 tri_index,
    K22Vec3f *out_normal,
    f32 *out_dist)
{
    K22Vec3f scale;
    s32 tri_indices[3];
    K22Vec3f vert0;
    K22Vec3f vert1;
    K22Vec3f vert2;
    f32 edge1_x;
    f32 edge1_y;
    f32 edge1_z;
    f32 edge2_x;
    f32 edge2_y;
    f32 edge2_z;

    self->lpVtbl->get_entity_scale(self, &scale);
    self->lpVtbl->get_triangle_indices(self, tri_index, tri_indices);
    self->lpVtbl->get_vertex(self, tri_indices[0], &vert0);
    self->lpVtbl->get_vertex(self, tri_indices[1], &vert1);
    self->lpVtbl->get_vertex(self, tri_indices[2], &vert2);

    vert0.x *= scale.x;
    vert1.x *= scale.x;
    vert2.x *= scale.x;
    vert0.y *= scale.y;
    vert1.y *= scale.y;
    vert2.y *= scale.y;
    vert0.z *= scale.z;
    vert1.z *= scale.z;
    vert2.z *= scale.z;

    edge1_x = vert1.x - vert0.x;
    edge1_y = vert1.y - vert0.y;
    edge1_z = vert1.z - vert0.z;
    edge2_x = vert2.x - vert0.x;
    edge2_y = vert2.y - vert0.y;
    edge2_z = vert2.z - vert0.z;

    out_normal->x = (edge1_y * edge2_z) - (edge1_z * edge2_y);
    out_normal->y = (edge1_z * edge2_x) - (edge1_x * edge2_z);
    out_normal->z = (edge1_x * edge2_y) - (edge1_y * edge2_x);
    CMath_NormalizeVector3(out_normal);

    *out_dist = -((vert0.x * out_normal->x) + (vert0.y * out_normal->y) + (vert0.z * out_normal->z));
}

/* Finds the BSP leaf face matching a hit triangle index and samples its texture/lightmap. */
u8 CCollisionBsp_SampleBspFaceTextureAtHitPoint(K22CollisionTraceHit *trace)
{
    const K22WmbBspLeaf *leaf;
    const WmbLoaderK22WmbSurface *const *surf_list;
    s32 surf_count;
    s32 running_tri_count = 0;
    s32 idx;

    if (trace->leaf_index == -1) {
        return 0U;
    }

    leaf = trace->bsp_leaf;
    surf_list = (const WmbLoaderK22WmbSurface *const *)leaf->first_marksurface;
    surf_count = (s32)leaf->num_marksurfaces;

    for (idx = 0; idx < surf_count; idx += 1) {
        const WmbLoaderK22WmbSurface *surface = surf_list[idx];
        running_tri_count += surface->numedges - 2;

        if (running_tri_count > trace->leaf_index) {
            const K22WmbPlane *plane = surface->plane;
            f32 plane_dist = ((plane->normal[0] * trace->hit_pos.x) +
                              (plane->normal[1] * trace->hit_pos.y) +
                              (plane->normal[2] * trace->hit_pos.z)) -
                             plane->dist;

            if (plane_dist >= -K22_COLLISION_SURFACE_PLANE_EPSILON &&
                plane_dist <= K22_COLLISION_SURFACE_PLANE_EPSILON) {
                const K22WmbTexInfo *texinfo = surface->texinfo;
                f32 tex_u = (texinfo->vecs[0][0] * trace->hit_pos.x) +
                            (texinfo->vecs[0][1] * trace->hit_pos.y) +
                            (texinfo->vecs[0][2] * trace->hit_pos.z) +
                            texinfo->vecs[0][3];
                f32 tex_v = (texinfo->vecs[1][0] * trace->hit_pos.x) +
                            (texinfo->vecs[1][1] * trace->hit_pos.y) +
                            (texinfo->vecs[1][2] * trace->hit_pos.z) +
                            texinfo->vecs[1][3];
                s32 u_coord = (s32)(tex_u - (f32)surface->tex_mins[0]);
                s32 v_coord = (s32)(tex_v - (f32)surface->tex_mins[1]);

                if (u_coord >= 0 && v_coord >= 0 &&
                    u_coord <= surface->extents[0] && v_coord <= surface->extents[1]) {
                    CCollisionBsp_SampleBspFaceLightmap(
                        trace,
                        (const void *)(uintptr_t)g_bsp_state_110,
                        surface,
                        texinfo,
                        u_coord,
                        v_coord);
                    return 1U;
                }
            }
        }
    }
    return 0U;
}

/* Recomputes a scaled, centered AABB and bounding sphere radius for a mesh collider proxy. */
void K22_THISCALL CCollisionBsp_ComputeScaledMeshBoundingBoxAndRadius(K22ColliderProxy *self)
{
    s32 vert_count;
    K22Vec3f scale;
    const K22Aabb *mesh_aabb;
    K22Vec3f center_offset;
    f32 max_dist_sq = 0.0f;
    s32 idx;

    self->bounding_radius = 0.0f;
    self->aabb.min.x = K22_COLLISION_AABB_INF_POS;
    self->aabb.min.y = K22_COLLISION_AABB_INF_POS;
    self->aabb.min.z = K22_COLLISION_AABB_INF_POS;
    self->aabb.max.x = K22_COLLISION_AABB_INF_NEG;
    self->aabb.max.y = K22_COLLISION_AABB_INF_NEG;
    self->aabb.max.z = K22_COLLISION_AABB_INF_NEG;

    vert_count = self->lpVtbl->get_vertex_count(self);
    if (vert_count <= 0) {
        return;
    }

    self->lpVtbl->get_entity_scale(self, &scale);
    for (idx = 0; idx < vert_count; idx += 1) {
        K22Vec3f vertex;
        self->lpVtbl->get_vertex(self, idx, &vertex);
        CCollisionBsp_ExpandAABBWithPoint(&self->aabb, &vertex);
    }

    self->aabb.min.x *= scale.x;
    self->aabb.min.y *= scale.y;
    self->aabb.min.z *= scale.z;
    self->aabb.max.x *= scale.x;
    self->aabb.max.y *= scale.y;
    self->aabb.max.z *= scale.z;

    mesh_aabb = self->lpVtbl->get_local_aabb(self);
    center_offset.x = ((mesh_aabb->max.x - mesh_aabb->min.x) / 2.0f) + self->aabb.min.x;
    center_offset.y = ((mesh_aabb->max.y - mesh_aabb->min.y) / 2.0f) + self->aabb.min.y;
    center_offset.z = ((mesh_aabb->max.z - mesh_aabb->min.z) / 2.0f) + self->aabb.min.z;

    self->aabb.min.x -= center_offset.x;
    self->aabb.min.y -= center_offset.y;
    self->aabb.min.z -= center_offset.z;
    self->aabb.max.x -= center_offset.x;
    self->aabb.max.y -= center_offset.y;
    self->aabb.max.z -= center_offset.z;

    self->lpVtbl->set_center_offset(self, &center_offset);

    for (idx = 0; idx < vert_count; idx += 1) {
        K22Vec3f vertex;
        const K22Vec3f *stored_center;
        f32 delta_x;
        f32 delta_y;
        f32 delta_z;
        f32 dist_sq;

        self->lpVtbl->get_vertex(self, idx, &vertex);
        vertex.x *= scale.x;
        vertex.y *= scale.y;
        vertex.z *= scale.z;

        stored_center = self->lpVtbl->get_center_offset(self);
        delta_x = vertex.x - stored_center->x;
        delta_y = vertex.y - stored_center->y;
        delta_z = vertex.z - stored_center->z;
        dist_sq = (delta_x * delta_x) + (delta_y * delta_y) + (delta_z * delta_z);
        if (dist_sq > max_dist_sq) {
            max_dist_sq = dist_sq;
        }
    }

    if (max_dist_sq > 0.0f) {
        self->bounding_radius = sqrtf(max_dist_sq);
    }
}

/* Computes entity collision hull bounds, clamped box extents, rotation matrix, and world center offset. */
void CCollisionBsp_ComputeEntityCollisionHullWorldCenter(
    const AcknexTypesENTITY *entity,
    K22Vec3f *out_bmin,
    K22Vec3f *out_bmax,
    K22Vec3f *out_size,
    K22Mat4x4 *out_rot_mat,
    K22Vec3f *out_center,
    f32 margin_pad)
{
    u32 hull_mode = (u32)entity->eflags & K22_COLLISION_HULL_MODE_MASK;
    const var *hull_min;
    const var *hull_max;
    f32 total_pad;
    K22Vec3f local_center;
    K22Vec3f transformed;
    K22Vec3f *result_vec;

    if (hull_mode == K22_COLLISION_HULL_MODE_NARROW) {
        hull_min = (const var *)(uintptr_t)g_bsp_state_9;
        hull_max = g_ack_hull_narrowmax;
    } else if (hull_mode == K22_COLLISION_HULL_MODE_FAT) {
        hull_min = (const var *)(uintptr_t)g_bsp_state_8;
        hull_max = g_ack_hull_fatmax;
    } else {
        hull_min = &entity->bmin.x;
        hull_max = &entity->bmax.x;
    }

    out_bmin->x = (f32)hull_min[0] / ACKNEX_FIXED_SCALE_F;
    out_bmin->y = (f32)hull_min[1] / ACKNEX_FIXED_SCALE_F;
    out_bmin->z = (f32)hull_min[2] / ACKNEX_FIXED_SCALE_F;

    out_bmax->x = (f32)hull_max[0] / ACKNEX_FIXED_SCALE_F;
    out_bmax->y = (f32)hull_max[1] / ACKNEX_FIXED_SCALE_F;
    out_bmax->z = (f32)hull_max[2] / ACKNEX_FIXED_SCALE_F;

    total_pad = ((f32)(*g_ack_move_buffer) / ACKNEX_FIXED_SCALE_F) + margin_pad;
    out_bmin->x -= total_pad;
    out_bmin->y -= total_pad;
    out_bmin->z -= total_pad;
    out_bmax->x += total_pad;
    out_bmax->y += total_pad;
    out_bmax->z += total_pad;

    out_size->x = out_bmax->x - out_bmin->x;
    out_size->y = out_bmax->y - out_bmin->y;
    out_size->z = out_bmax->z - out_bmin->z;
    if (out_size->x <= 0.0f) {
        out_size->x = 1.0f;
    }
    if (out_size->y <= 0.0f) {
        out_size->y = 1.0f;
    }
    if (out_size->z <= 0.0f) {
        out_size->z = 1.0f;
    }

    CMath_EulerAnglesToOdeMatrix3(
        (K22Mat4x3 *)out_rot_mat,
        (f32)entity->pan / ACKNEX_FIXED_SCALE_F,
        (f32)entity->tilt / ACKNEX_FIXED_SCALE_F,
        (f32)entity->roll / ACKNEX_FIXED_SCALE_F);

    out_rot_mat->m[0][3] = 0.0f;
    out_rot_mat->m[1][3] = 0.0f;
    out_rot_mat->m[2][3] = 0.0f;
    out_rot_mat->m[3][0] = 0.0f;
    out_rot_mat->m[3][1] = 0.0f;
    out_rot_mat->m[3][2] = 0.0f;
    out_rot_mat->m[3][3] = 1.0f;

    local_center.x = (out_size->x * 0.5f) + out_bmin->x;
    local_center.y = (out_size->y * 0.5f) + out_bmin->y;
    local_center.z = (out_size->z * 0.5f) + out_bmin->z;
    *out_center = local_center;

    result_vec = CMath_Vector3TransformCoord(&transformed, out_rot_mat, out_center);
    *out_center = *result_vec;
}

/* Scalar deleting destructor for K22ColliderProxy instances. */
void *K22_THISCALL CCollisionBsp_ScalarDeletingDtor_CollisionShapeProxy(
    K22ColliderProxy *self,
    u8 flags)
{
    Acknex_CollisionShapeProxyDestructor(self);
    if ((flags & K22_COLLISION_SCALAR_DTOR_FREE_FLAG) != 0U) {
        free(self);
    }
    return self;
}

/* Tests a dynamic rigid body against visible BSP PVS leaf colliders whose AABBs overlap. */
void CCollisionBsp_CollideEntityWithBspPvsLeaves(
    K22PhysicsRigidBodyObj *rigid_body,
    u32 ode_world,
    u32 ode_contact_group)
{
    K22PhysicsColliderRecord *collider_rec;
    K22ColliderProxy *active_proxy;
    f32 radius;
    K22Vec3f center_pos;
    K22Vec3f leaf_pos;
    K22Aabb search_aabb;
    const K22WmbLevelData *bsp_data;
    const K22BspLeafColliderVec *leaf_vec;
    const void *bsp_leaf;
    const u8 *pvs_bitset;
    s32 leaf_idx;

    if (rigid_body == NULL ||
        rigid_body->lpVtbl->is_enabled(rigid_body) == 0U ||
        rigid_body->lpVtbl->get_mass(rigid_body) == 0.0f) {
        return;
    }

    collider_rec = CPhysicsOde_LookupRigidBodyByContextId(rigid_body);
    if (collider_rec->resolved_entity == NULL) {
        collider_rec->resolved_entity = (K22CollisionOwnerEntity *)CWorldEntityMgr_ResolveEntityHandle(collider_rec->entity_handle);
    }
    collider_rec->resolved_entity->base.emask &= (s32)(~K22_COLLISION_EMASK_BSP_CONTACT_BIT);

    collider_rec = CPhysicsOde_LookupRigidBodyByContextId(rigid_body);
    active_proxy = (collider_rec->use_primary_proxy == 0U)
        ? collider_rec->secondary_proxy
        : collider_rec->primary_proxy;

    radius = active_proxy->lpVtbl->get_bounding_radius(active_proxy);
    CPhysicsOde_DispatchRigidBodyAction1C(rigid_body, &center_pos);
    CCollisionBsp_SetAabbFromCenterAndRadius(&search_aabb, &center_pos, radius);

    bsp_data = (const K22WmbLevelData *)(uintptr_t)g_bsp_state_110;
    leaf_vec = (const K22BspLeafColliderVec *)(uintptr_t)g_bsp_state_109;
    CPhysicsOde_DispatchRigidBodyAction1C(rigid_body, &leaf_pos);

    bsp_leaf = CCollisionBsp_FindBspLeafForPointInModel(&leaf_pos, (s32)(uintptr_t)g_bsp_state_111);
    if (bsp_leaf == NULL) {
        bsp_leaf = bsp_data->leaves_as_nodes;
    }
    pvs_bitset = CCollisionBsp_Thunk_DecompressLeafPvs(bsp_leaf, (s32)(uintptr_t)g_bsp_state_111);

    for (leaf_idx = 0; leaf_idx < bsp_data->num_nodes; leaf_idx += 1) {
        u8 bit_mask = (u8)(1U << ((u32)leaf_idx & K22_COLLISION_PVS_BIT_MASK));
        if ((pvs_bitset[leaf_idx >> K22_COLLISION_PVS_BYTE_SHIFT] & bit_mask) != 0U) {
            K22BspLeafColliderEntry *leaf_entry = &leaf_vec->first[leaf_idx + 1];
            if (leaf_entry->trimesh_a != NULL &&
                CCollisionBsp_TestAABBOverlap(&leaf_entry->bounds, &search_aabb) != 0U) {
                CCollisionBsp_StaticInit_BspColliders_Atexit(
                    leaf_entry,
                    rigid_body,
                    ode_world,
                    ode_contact_group);
            }
        }
    }
}

/* Copy-constructs a std::vector<u32> from src into self. */
K22Uint32Vector *K22_THISCALL CCollisionBsp_CopyBspIndexVector(
    K22Uint32Vector *self,
    const K22Uint32Vector *src)
{
    u32 count = (src->first == NULL) ? 0U : (u32)(src->last - src->first);

    self->first = NULL;
    self->last = NULL;
    self->end = NULL;

    if (count != 0U) {
        u32 *buffer;

        if (count > K22_VEC_MAX_DWORDS) {
            CPhysicsOde_ThrowVectorTooLongLengthError();
        }
        buffer = (u32 *)crt_operator_new(count * (u32)sizeof(u32));
        self->first = buffer;
        self->last = buffer;
        self->end = buffer + count;
        self->last = CCollisionBsp_UninitializedCopyDwordVectorRange(src->first, src->last, buffer);
    }
    return self;
}

/* Resizes a std::vector<u32> to new_size elements, filling new slots with fill_value. */
void K22_THISCALL CCollisionBsp_ResizeIndexVector(
    K22Uint32Vector *self,
    u32 new_size,
    u32 fill_value)
{
    u32 current_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);

    if (current_size < new_size) {
        CPhysicsOde_InsertDwordVectorRange(self, self->last, new_size - current_size, &fill_value);
        return;
    }

    if (self->first != NULL && new_size < current_size) {
        u32 *new_last = self->first + new_size;
        if (new_last != self->last) {
            memmove(new_last, self->last, 0U);
            self->last = new_last;
        }
    }
}

/* Copy-assigns a std::vector<u32> from src into self, reusing existing capacity when possible. */
K22Uint32Vector *K22_THISCALL CCollisionBsp_AssignBspIndexVector(
    K22Uint32Vector *self,
    const K22Uint32Vector *src)
{
    u32 src_count;
    u32 dst_size;
    u32 dst_cap;

    if (self == src) {
        return self;
    }

    if (src->first == NULL || src->last == src->first) {
        if (self->first != NULL) {
            free(self->first);
        }
        self->first = NULL;
        self->last = NULL;
        self->end = NULL;
        return self;
    }

    src_count = (u32)(src->last - src->first);
    dst_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);
    if (src_count <= dst_size) {
        memmove(self->first, src->first, src_count * sizeof(u32));
        self->last = self->first + src_count;
        return self;
    }

    dst_cap = (self->first == NULL) ? 0U : (u32)(self->end - self->first);
    if (src_count <= dst_cap) {
        const u32 *split = src->first + dst_size;
        CRT_CopyDwordRangeForward(src->first, split, self->first);
        self->last = CRT_CopyDwordRangeTail(split, src->last, self->last);
        return self;
    }

    if (self->first != NULL) {
        free(self->first);
    }
    if (CPhysicsOde_InitDwordVectorWithCapacity(self, src_count) != 0U) {
        self->last = CRT_CopyDwordRangeTail(src->first, src->last, self->first);
    }
    return self;
}

/* Validates a mesh triangle's normalized face normal and appends its three vertex indices. */
void K22_THISCALL CCollisionBsp_AddMeshTriangleIndices(
    K22ColliderProxy *self,
    K22Uint32Vector *out_indices,
    s32 idx0,
    s32 idx1,
    s32 idx2)
{
    const K22WmbLevelData *level_data = (const K22WmbLevelData *)self->level_or_model_data;
    K22Vec3f normal;

    compute_triangle_normal(level_data->vertices, idx0, idx1, idx2, &normal);
    if (CMath_Vector3IsNormalizedFinite(&normal)) {
        append_triangle_indices(out_indices, idx0, idx1, idx2);
    }
}

/* Validates a BSP triangle's area and finite unit normal before appending its indices. */
void CCollisionBsp_ValidateAndAppendBspTriangle(
    K22Uint32Vector *out_indices,
    s32 idx0,
    s32 idx1,
    s32 idx2)
{
    const K22WmbLevelData *level_data = (const K22WmbLevelData *)(uintptr_t)g_bsp_state_110;
    K22Vec3f normal;
    f32 area_norm = compute_triangle_normal(level_data->vertices, idx0, idx1, idx2, &normal);

    if (area_norm >= K22_COLLISION_TRI_MIN_AREA_NORM && CMath_Vector3IsNormalizedFinite(&normal)) {
        append_triangle_indices(out_indices, idx0, idx1, idx2);
    }
}

/* Records a swept trace hit against a submodel mesh collider and dispatches ODE contact testing. */
void CCollisionBsp_ExecuteEntityMeshSweptTest(
    K22CollisionSweptTrace *trace_work,
    K22ColliderProxy *proxy,
    K22PhysicsColliderRecord *collider_rec)
{
    void *collision_geom = proxy->lpVtbl->get_collision_geom(proxy);

    if (collision_geom == NULL) {
        return;
    }

    if (collider_rec->resolved_entity == NULL) {
        collider_rec->resolved_entity = (K22CollisionOwnerEntity *)CWorldEntityMgr_ResolveEntityHandle(collider_rec->entity_handle);
    }
    CPhysicsOde_RecordCollisionHitResult(collider_rec, collider_rec->resolved_entity, NULL, 1U);
    collision_geom = proxy->lpVtbl->get_collision_geom(proxy);
    CPhysicsOde_StaticInit_PhysicsContacts_Atexit(collision_geom, trace_work);
}

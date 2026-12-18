/* Convex hull Graham scan compaction, trace hit sorting/resolution, and physics stream loading. */

#include "physics/ode_containers_helpers.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static void push_hull_point(K22Vec3fPtrVec *vec, K22Vec3f *point)
{
    u32 cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    u32 cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);

    if (vec->first != NULL && cur_size < cur_cap) {
        *vec->last = point;
        vec->last += 1;
        return;
    }

    {
        u32 raw_ptr = (u32)(uintptr_t)point;
        CRT_InsertUint32VectorRange(
            (K22Uint32Vector *)(void *)vec,
            (u32 *)(void *)vec->last,
            1U,
            &raw_ptr);
    }
}

static u8 compare_trace_hit_by_dist(
    const K22TraceHitRecord64 *lhs,
    const K22TraceHitRecord64 *rhs)
{
    return (lhs->best_dist < rhs->best_dist) ? 1U : 0U;
}

/* Performs a 2D Graham scan over sorted hull vertices and moves concave points to pruned_pts. */
void K22_THISCALL CPhysicsOde_CompactConvexHullFeatureIndices(K22ConvexHullBuilder2D *self)
{
    K22Vec3fPtrVec input_pts;
    u32 active_count;
    K22Vec3f **cursor;

    input_pts.allocator_pad = 0U;
    input_pts.first = NULL;
    input_pts.last = NULL;
    input_pts.end = NULL;

    active_count = (self->active_pts.first == NULL)
        ? 0U
        : (u32)(self->active_pts.last - self->active_pts.first);
    CRT_VectorReservePointerCapacity((K22Uint32Vector *)(void *)&input_pts, active_count);

    {
        K22Vec3fPtrVec prev_pts = self->active_pts;

        self->active_pts = input_pts;
        input_pts = prev_pts;
    }

    push_hull_point(&self->active_pts, input_pts.first[0]);
    push_hull_point(&self->active_pts, input_pts.first[1]);

    for (cursor = input_pts.first + 2; cursor != input_pts.last; cursor += 1) {
        K22Vec3f *candidate = *cursor;
        bool accepted = false;

        while (self->active_pts.first != NULL &&
               (s32)(self->active_pts.last - self->active_pts.first) >= K22_HULL_STACK_MIN_SIZE) {
            K22Vec3f *top_pt;
            K22Vec3f *prev_pt;
            f32 cross_z;
            f32 abs_cross;

            if (accepted) {
                break;
            }

            top_pt = self->active_pts.last[-1];
            prev_pt = self->active_pts.last[-2];
            cross_z = (top_pt->x - prev_pt->x) * (candidate->y - prev_pt->y) -
                (candidate->x - prev_pt->x) * (top_pt->y - prev_pt->y);
            abs_cross = (f32)fabs((f64)(cross_z - 0.0f));

            if (abs_cross <= K22_HULL_CROSS_EPSILON || !(cross_z > 0.0f)) {
                push_hull_point(&self->pruned_pts, top_pt);
                if (self->active_pts.first != NULL &&
                    self->active_pts.last != self->active_pts.first) {
                    self->active_pts.last -= 1;
                }
            } else {
                push_hull_point(&self->active_pts, candidate);
                accepted = true;
            }
        }

        if (!accepted &&
            (self->active_pts.first == NULL ||
             (s32)(self->active_pts.last - self->active_pts.first) < K22_HULL_STACK_MIN_SIZE)) {
            push_hull_point(&self->active_pts, candidate);
        }
    }

    if (input_pts.first != NULL) {
        free(input_pts.first);
    }
}

/* Releases global colliders and destroys the sphere-tree broadphase grid. */
void CPhysicsOde_ShutdownPhysicsCollisionSystem(void)
{
    void *broadphase;

    CPhysicsOde_DestroyFirstColliderInRange(
        (void *)(uintptr_t)g_phys_state_23,
        (void *)(uintptr_t)g_phys_state_24,
        0U);
    CPhysicsOde_ResizeColliderVector(
        (K22Uint32Vector *)(void *)&g_physics_and_asset_mgr.colliders_first,
        0U,
        NULL);

    broadphase = (void *)(uintptr_t)g_phys_state_22;
    if (broadphase != NULL) {
        CPhysicsOde_DestroySphereTreeBroadphase(broadphase);
        free(broadphase);
    }
    g_phys_state_22 = 0U;
}

/* Clears global trace hit points and candidate hit records to default values. */
void CPhysicsOde_ResetGlobalTraceHitState(void)
{
    K22Vec3d empty_point;
    K22TraceHitRecord64 empty_hit;

    memset(&empty_point, 0, sizeof(empty_point));
    CPhysicsOde_ResizeVec3DoubleVector(
        (K22Vec3dVec *)(void *)&g_physics_and_asset_mgr.trace_hit_points_first,
        0U,
        empty_point);

    memset(&empty_hit, 0, sizeof(empty_hit));
    empty_hit.best_dist = K22_TRACE_INIT_BEST_DIST;
    empty_hit.box_extents.x = K22_TRACE_DEFAULT_BOX_XZ;
    empty_hit.box_extents.y = K22_TRACE_DEFAULT_BOX_Y;
    empty_hit.box_extents.z = K22_TRACE_DEFAULT_BOX_XZ;
    CWorldEntityMgr_ResizeVector64(
        (K22TraceHitVec64 *)(void *)&g_phys_state_12,
        0U,
        empty_hit);
}

/* Builds a 2D convex hull from active_pts if at least four non-degenerate points exist. */
void K22_THISCALL CPhysicsOde_ConvexHullCompute2D(K22ConvexHullBuilder2D *self)
{
    if (self->active_pts.first == NULL ||
        (s32)(self->active_pts.last - self->active_pts.first) < K22_HULL_MIN_POINTS) {
        return;
    }

    if (CPhysicsOde_ConvexHullComputeMaxExtent(self) != 0U) {
        s32 pivot_idx = CPhysicsOde_ConvexHullFindPivotVertex(self);
        K22Vec3f **pts = self->active_pts.first;
        K22Vec3f *first_pt = pts[0];

        pts[0] = pts[pivot_idx];
        pts[pivot_idx] = first_pt;

        CPhysicsOde_PruneDuplicateConvexHullIndices(self);

        if (self->active_pts.first != NULL &&
            (s32)(self->active_pts.last - self->active_pts.first) >= K22_HULL_MIN_POINTS) {
            CPhysicsOde_CompactConvexHullFeatureIndices(self);
        }
    }
}

/* Deserializes entity colliders, rigid/water bodies, and physics joints from a save buffer. */
void CPhysicsOde_DeserializePhysicsStateFromStream(const void *src)
{
    const u8 *cursor = (const u8 *)src;
    s32 body_count;
    s32 i;
    K22Uint32Vector *body_vec =
        (K22Uint32Vector *)(void *)&g_physics_and_asset_mgr.rigid_bodies_first;

    CPhysicsOde_DeserializeAllEntityCollidersFromStream(&cursor);

    body_count = *(const s32 *)cursor;
    cursor += sizeof(s32);
    CPhysicsOde_ReserveRigidBodyVectorCapacity(body_vec, (u32)body_count);

    for (i = 0; i < body_count; i += 1) {
        s32 body_kind = *(const s32 *)cursor;
        void *body_obj = NULL;
        u32 body_ptr_raw;
        K22DeserializableBody *deserializable;

        cursor += sizeof(s32);
        if (body_kind == K22_PHYS_BODY_KIND_WATER) {
            void *mem = crt_operator_new(K22_WATER_SIM_OBJECT_BYTES);
            if (mem != NULL) {
                body_obj = CWaterSim_ConstructWaterRippleSimulator(mem, 0U);
            }
        } else {
            void *mem = crt_operator_new(K22_PHYS_BODY_OBJECT_BYTES);
            if (mem != NULL) {
                body_obj = CPhysicsOde_ConstructDefaultPhysicsBodyObject(mem);
            }
        }

        body_ptr_raw = (u32)(uintptr_t)body_obj;
        if (body_vec->first != NULL &&
            (u32)(body_vec->last - body_vec->first) < (u32)(body_vec->end - body_vec->first)) {
            *body_vec->last = body_ptr_raw;
            body_vec->last += 1;
        } else {
            CPhysicsOde_InsertContactClusterVectorRange(body_vec, body_vec->last, 1U, &body_ptr_raw);
        }

        deserializable = (K22DeserializableBody *)(uintptr_t)body_vec->first[i];
        deserializable->lpVtbl->deserialize(deserializable, &cursor);
    }

    CPhysicsOde_DeserializePhysicsJointsFromStream(&cursor);
}

/* Sorts candidate trace hits by distance, dispatches push/stuck events, and records the closest hit. */
void CPhysicsOde_ResolveClosestTraceHit(K22TraceQueryWork *work)
{
    K22TraceHitRecord64 *hits_first = (K22TraceHitRecord64 *)(uintptr_t)g_phys_state_13;
    K22TraceHitRecord64 *hits_last = (K22TraceHitRecord64 *)(uintptr_t)g_phys_state_14;
    s32 hit_count;
    s32 best_idx;
    s32 i;

    if (hits_first == NULL) {
        work->hit_found = 0U;
        CPhysicsOde_ResetGlobalTraceHitState();
        return;
    }

    hit_count = (s32)(hits_last - hits_first);
    if (hit_count == 0) {
        work->hit_found = 0U;
        CPhysicsOde_ResetGlobalTraceHitState();
        return;
    }

    CPhysicsOde_IntrosortContactRecords64(
        hits_first,
        hits_last,
        hit_count,
        compare_trace_hit_by_dist);

    best_idx = -1;
    for (i = 0; i < hit_count; i += 1) {
        work->passable_hit_seen = (u8)((work->passable_hit_seen != 0U || hits_first[i].is_passable_check != 0U) ? 1U : 0U);
        if (best_idx < 0) {
            if (CPhysicsOde_DispatchEntityImpactEvent(&hits_first[i], work) != 0U) {
                best_idx = i;
            }
        }
    }

    if (best_idx == -1) {
        work->hit_found = 0U;
        CPhysicsOde_ResetGlobalTraceHitState();
        return;
    }

    if (hits_first[best_idx].best_dist == 0.0f &&
        work->source_entity != NULL &&
        (work->source_entity->emask & K22_ENTITY_ENABLE_STUCK_BIT) != 0) {
        CCScriptVM_TriggerEntityEventWithContext(
            work->source_entity->event,
            (s32)(uintptr_t)work->source_entity,
            0,
            K22_EVENT_STUCK_MSG);
    }

    work->hit_found = 1U;
    memcpy(work->hit_payload, &hits_first[best_idx], sizeof(K22TraceHitRecord64));
}

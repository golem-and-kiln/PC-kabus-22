/* ODE vector container operations, trace impact event dispatch, heap sort helpers, and convex hull pruning. */

#include "physics/ode_containers_ext.h"
#include <stdlib.h>
#include <string.h>

static const void *const s_ode_std_length_error_vtable[2] = {
    (const void *)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static const void *const s_ode_length_error_throw_info[4] = {
    NULL,
    (const void *)CRT_FreeStdStringStorage,
    NULL,
    NULL
};

static void append_vec3f_ptr(K22Vec3fPtrVec *vec, K22Vec3f *point)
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

static void remove_hull_point_at(K22ConvexHullBuilder2D *self, s32 index)
{
    s32 count = (self->active_pts.first == NULL)
        ? 0
        : (s32)(self->active_pts.last - self->active_pts.first);
    K22Vec3f *removed = self->active_pts.first[index];

    self->active_pts.first[index] = self->active_pts.first[count - 1];
    self->active_pts.first[count - 1] = removed;
    append_vec3f_ptr(&self->pruned_pts, self->active_pts.last[-1]);

    if (self->active_pts.first != NULL && self->active_pts.last != self->active_pts.first) {
        self->active_pts.last -= 1;
    }
}

/* Evaluates push/passable filters for a trace hit and fires ENABLE_PUSH impact events. */
u8 CPhysicsOde_DispatchEntityImpactEvent(
    const K22TraceHitRecord64 *hit,
    K22TraceQueryWork *work)
{
    if (work->enable_push_event != 0U && hit->entity != NULL &&
        hit->entity->push < work->source_entity->push) {
        if ((hit->entity->emask & K22_ENTITY_ENABLE_PUSH_BIT) != 0) {
            K22Vec3f negated_normal;

            CMath_Vec3Negate(&hit->normal, &negated_normal);
            CCollisionBsp_SyncTraceHitAndBounceVectorsToScriptGlobals(
                negated_normal,
                &work->bounce_origin);
            CCScriptVM_TriggerEntityEventWithContext(
                hit->entity->event,
                (s32)(uintptr_t)hit->entity,
                (s32)(uintptr_t)work->source_entity,
                K22_EVENT_PUSH_MSG);
        }
        return 0U;
    }

    if (hit->is_passable_check != 0U) {
        u8 allow_hit = (hit->collider == NULL) ? work->ignore_passents : work->ignore_passable;
        if (allow_hit == 0U) {
            return 0U;
        }
    }

    return 1U;
}

/* Heapifies a 64-byte trace hit range [first, last) using pred. */
void CPhysicsOde_HeapSort64Range(
    K22TraceHitRecord64 *first,
    K22TraceHitRecord64 *last,
    K22TraceHitPred pred)
{
    s32 count = (s32)(last - first);
    s32 hole_idx = count / 2;

    while (hole_idx > 0) {
        hole_idx -= 1;
        CWorldEntityMgr_HeapSiftDown(first, hole_idx, count, first[hole_idx], pred);
    }
}

/* Pops elements from a max-heap [first, last) into sorted order using pred. */
void CPhysicsOde_HeapPushOrBuild64(
    K22TraceHitRecord64 *first,
    K22TraceHitRecord64 *last,
    K22TraceHitPred pred)
{
    while ((s32)(last - first) > 1) {
        K22TraceHitRecord64 item;

        last -= 1;
        item = *last;
        *last = *first;
        CWorldEntityMgr_HeapSiftDown(first, 0, (s32)(last - first), item, pred);
    }
}

/* Clears and frees every non-NULL physics contact list entry in [first, last). */
u8 CPhysicsOde_FreeFirstAllocatedBuffer(void **first, void **last, u8 unused_flag)
{
    while (first != last) {
        void *entry = *first;
        if (entry != NULL) {
            CPhysicsOde_ClearPhysicsContactLists(entry);
            free(entry);
        }
        first += 1;
    }
    return unused_flag;
}

/* Throws std::length_error("vector<T> too long") on vector capacity overflow. */
void CPhysicsOde_ThrowVectorTooLongLengthError(void)
{
    K22StdString msg_str;
    K22StdLogicError exc;

    msg_str.res = K22_STD_STRING_SSO_INIT;
    msg_str.size = 0U;
    msg_str.storage.inline_buf[0] = '\0';
    CRT_StringAssignCharBuffer(&msg_str, "vector<T> too long", 18U);
    CRT_ConstructExceptionWithString(&exc, &msg_str);
    exc.vtable = s_ode_std_length_error_vtable;
    crt_CxxThrowException_8(&exc, s_ode_length_error_throw_info);
}

/* Initializes an empty 32-bit dword vector and pre-allocates capacity elements if non-zero. */
u8 K22_THISCALL CPhysicsOde_InitDwordVectorWithCapacity(K22Uint32Vector *vec, u32 capacity)
{
    u32 *buf;

    vec->first = NULL;
    vec->last = NULL;
    vec->end = NULL;
    if (capacity == 0U) {
        return 0U;
    }

    if (capacity > K22_VEC_MAX_DWORDS) {
        CPhysicsOde_ThrowVectorTooLongLengthError();
    }

    buf = (u32 *)crt_operator_new(capacity * (u32)sizeof(u32));
    vec->end = buf + capacity;
    vec->first = buf;
    vec->last = buf;
    return 1U;
}

/* Reserves storage for at least new_cap 32-bit elements inside vec. */
void K22_THISCALL CPhysicsOde_ReserveDwordVectorCapacity(K22Uint32Vector *vec, u32 new_cap)
{
    u32 cur_cap;

    if (new_cap > K22_VEC_MAX_DWORDS) {
        CPhysicsOde_ThrowVectorTooLongLengthError();
    }

    cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    if (cur_cap < new_cap) {
        u32 byte_size = new_cap * (u32)sizeof(u32);
        u32 *new_buf = (u32 *)crt_operator_new(byte_size);
        u32 old_size = 0U;

        CCollisionBsp_UninitializedCopyDwordVectorRange(vec->first, vec->last, new_buf);
        if (vec->first != NULL) {
            old_size = (u32)(vec->last - vec->first);
            free(vec->first);
        }
        vec->end = new_buf + new_cap;
        vec->last = new_buf + old_size;
        vec->first = new_buf;
    }
}

/* Inserts count copies of *value_ptr at position where inside vec. */
void K22_THISCALL CPhysicsOde_InsertDwordVectorRange(
    K22Uint32Vector *vec,
    u32 *where,
    u32 count,
    const u32 *value_ptr)
{
    u32 fill_value = *value_ptr;
    u32 cur_cap;
    u32 cur_size;

    if (count == 0U) {
        return;
    }

    cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if ((K22_VEC_MAX_DWORDS - cur_size) < count) {
        CPhysicsOde_ThrowVectorTooLongLengthError();
    }

    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if (cur_cap < (cur_size + count)) {
        u32 half_cap = cur_cap >> 1U;
        u32 new_cap = ((K22_VEC_MAX_DWORDS - half_cap) < cur_cap) ? 0U : (cur_cap + half_cap);
        u32 *new_buf;
        size_t prefix_count;
        u32 *after_fill;
        size_t suffix_count;
        u32 old_size;

        if (new_cap < (cur_size + count)) {
            new_cap = cur_size + count;
        }

        new_buf = (u32 *)crt_operator_new(new_cap * (u32)sizeof(u32));
        prefix_count = (size_t)(where - vec->first);
        memmove(new_buf, vec->first, prefix_count * sizeof(u32));
        after_fill = CPhysicsOde_FillDwordRange(new_buf + prefix_count, count, &fill_value);
        suffix_count = (size_t)(vec->last - where);
        memmove(after_fill, where, suffix_count * sizeof(u32));

        old_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
        if (vec->first != NULL) {
            free(vec->first);
        }
        vec->end = new_buf + new_cap;
        vec->last = new_buf + old_size + count;
        vec->first = new_buf;
    } else {
        u32 tail_count = (u32)(vec->last - where);

        if (tail_count < count) {
            CRT_CopyDwordRangeTail(where, vec->last, where + count);
            CPhysicsOde_FillDwordRange(vec->last, count - tail_count, &fill_value);
            vec->last += count;
            CPhysicsOde_FillDwordVectorRange(where, vec->last - count, &fill_value);
        } else {
            u32 *old_last = vec->last;
            u32 *split = old_last - count;

            vec->last = CRT_CopyDwordRangeTail(split, old_last, old_last);
            CRT_CopyDwordRangeBackward(where, split, old_last);
            CPhysicsOde_FillDwordVectorRange(where, where + count, &fill_value);
        }
    }
}

/* Inserts count copies of *value_ptr at position where inside a K22Vec3d vector. */
void K22_THISCALL CPhysicsOde_InsertVec3DoubleVectorRange(
    K22Vec3dVec *vec,
    K22Vec3d *where,
    u32 count,
    const K22Vec3d *value_ptr)
{
    K22Vec3d fill_value = *value_ptr;
    u32 cur_cap;
    u32 cur_size;

    if (count == 0U) {
        return;
    }

    cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if ((K22_VEC24_MAX_COUNT - cur_size) < count) {
        CPhysicsOde_ThrowPolyhedronVectorLengthError();
    }

    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if (cur_cap < (cur_size + count)) {
        u32 half_cap = cur_cap >> 1U;
        u32 new_cap = ((K22_VEC24_MAX_COUNT - half_cap) < cur_cap) ? 0U : (cur_cap + half_cap);
        K22Vec3d *new_buf;
        K22Vec3d *mid_dst;
        u32 old_size;

        if (new_cap < (cur_size + count)) {
            new_cap = (u32)CPhysicsOde_GetVec3DoubleVectorSize(vec) + count;
        }

        new_buf = (K22Vec3d *)crt_operator_new(new_cap * (u32)sizeof(K22Vec3d));
        mid_dst = new_buf + (where - vec->first);
        CPhysicsOde_CopyVec3DoubleVectorRange(vec->first, where, new_buf);
        CPhysicsOde_FillNVec3DoubleVectorRange(mid_dst, count, &fill_value);
        CPhysicsOde_CopyVec3DoubleVectorRange(where, vec->last, mid_dst + count);

        old_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
        if (vec->first != NULL) {
            free(vec->first);
        }
        vec->end = new_buf + new_cap;
        vec->last = new_buf + old_size + count;
        vec->first = new_buf;
    } else {
        u32 tail_count = (u32)(vec->last - where);

        if (tail_count < count) {
            CPhysicsOde_CopyVec3DoubleVectorRange(where, vec->last, where + count);
            CPhysicsOde_AppendNVec3DoubleVectorRange(vec->last, count - tail_count, &fill_value);
            vec->last += count;
            CPhysicsOde_FillVec3DoubleVectorRange(where, vec->last - count, &fill_value);
        } else {
            K22Vec3d *old_last = vec->last;
            K22Vec3d *split = old_last - count;

            CPhysicsOde_CopyVec3DoubleVectorRange(split, old_last, old_last);
            vec->last = old_last + count;
            CPhysicsOde_CopyVec3DoubleVectorBackward(where, split, old_last);
            CPhysicsOde_FillVec3DoubleVectorRange(where, where + count, &fill_value);
        }
    }
}

/* Inserts count copies of *value_ptr at position where inside a 24-byte struct vector. */
void K22_THISCALL CPhysicsOde_InsertStruct24VectorRange(
    K22Record24Vec *vec,
    OdeContainersExtK22Record24 *where,
    u32 count,
    const OdeContainersExtK22Record24 *value_ptr)
{
    OdeContainersExtK22Record24 fill_value = *value_ptr;
    u32 cur_cap;
    u32 cur_size;

    if (count == 0U) {
        return;
    }

    cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if ((K22_VEC24_MAX_COUNT - cur_size) < count) {
        CPhysicsOde_ThrowVertex44VectorTooLongError();
    }

    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if (cur_cap < (cur_size + count)) {
        u32 half_cap = cur_cap >> 1U;
        u32 new_cap = ((K22_VEC24_MAX_COUNT - half_cap) < cur_cap) ? 0U : (cur_cap + half_cap);
        OdeContainersExtK22Record24 *new_buf;
        OdeContainersExtK22Record24 *mid_dst;
        u32 old_size;

        if (new_cap < (cur_size + count)) {
            new_cap = (u32)CPhysicsOde_GetVec3DoubleVectorSize(vec) + count;
        }

        new_buf = (OdeContainersExtK22Record24 *)crt_operator_new(new_cap * (u32)sizeof(OdeContainersExtK22Record24));
        mid_dst = new_buf + (where - vec->first);
        CPhysicsOde_Copy24ByteElements(vec->first, where, new_buf);
        CWorldEntityMgr_CopyElements24(mid_dst, count, &fill_value);
        CPhysicsOde_Copy24ByteElements(where, vec->last, mid_dst + count);

        old_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
        if (vec->first != NULL) {
            free(vec->first);
        }
        vec->end = new_buf + new_cap;
        vec->last = new_buf + old_size + count;
        vec->first = new_buf;
    } else {
        u32 tail_count = (u32)(vec->last - where);

        if (tail_count < count) {
            CPhysicsOde_Copy24ByteElements(where, vec->last, where + count);
            CWorldEntityMgr_AppendVertexData24(vec->last, count - tail_count, &fill_value);
            vec->last += count;
            CPhysicsOde_FillVec3DoubleVectorRange(where, vec->last - count, &fill_value);
        } else {
            OdeContainersExtK22Record24 *old_last = vec->last;
            OdeContainersExtK22Record24 *split = old_last - count;

            CPhysicsOde_Copy24ByteElements(split, old_last, old_last);
            vec->last = old_last + count;
            CPhysicsOde_CopyVec3DoubleVectorBackward(where, split, old_last);
            CPhysicsOde_FillVec3DoubleVectorRange(where, where + count, &fill_value);
        }
    }
}

/* Inserts count copies of *value_ptr at position where inside an 88-byte inertia cache vector. */
void K22_THISCALL CPhysicsOde_InsertStruct88VectorRange(
    K22InertiaCacheVec *vec,
    K22InertiaCacheEntry *where,
    u32 count,
    const K22InertiaCacheEntry *value_ptr)
{
    K22InertiaCacheEntry fill_value = *value_ptr;
    u32 cur_cap;
    u32 cur_size;

    if (count == 0U) {
        return;
    }

    cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if ((K22_INERTIA88_MAX_COUNT - cur_size) < count) {
        CPhysicsOde_ThrowPolyhedronVectorLengthError();
    }

    cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    if (cur_cap < (cur_size + count)) {
        u32 half_cap = cur_cap >> 1U;
        u32 new_cap = ((K22_INERTIA88_MAX_COUNT - half_cap) < cur_cap) ? 0U : (cur_cap + half_cap);
        K22InertiaCacheEntry *new_buf;
        K22InertiaCacheEntry *mid_dst;
        u32 old_size;

        if (new_cap < (cur_size + count)) {
            new_cap = (u32)CPhysicsOde_GetPolyhedronPropsVectorSize(vec) + count;
        }

        new_buf = (K22InertiaCacheEntry *)crt_operator_new(new_cap * (u32)sizeof(K22InertiaCacheEntry));
        mid_dst = CPhysicsOde_CopyInertiaCache88Range(vec->first, where, new_buf);
        CPhysicsOde_FillInertiaCache88Range(mid_dst, count, &fill_value);
        CPhysicsOde_CopyInertiaCache88Range(where, vec->last, mid_dst + count);

        old_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
        if (vec->first != NULL) {
            free(vec->first);
        }
        vec->end = new_buf + new_cap;
        vec->last = new_buf + old_size + count;
        vec->first = new_buf;
    } else {
        u32 tail_count = (u32)(vec->last - where);

        if (tail_count < count) {
            CPhysicsOde_CopyInertiaCache88Range(where, vec->last, where + count);
            CPhysicsOde_AppendNPolyhedronPropsVectorRange(vec, vec->last, count - tail_count, &fill_value);
            vec->last += count;
            CPhysicsOde_FillPolyhedronPropsVectorRange(where, vec->last - count, &fill_value);
        } else {
            K22InertiaCacheEntry *old_last = vec->last;
            K22InertiaCacheEntry *split = old_last - count;

            vec->last = CPhysicsOde_CopyInertiaCache88Range(split, old_last, old_last);
            CPhysicsOde_CopyBackwardPolyhedronPropsVectorRange(where, split, old_last);
            CPhysicsOde_FillPolyhedronPropsVectorRange(where, where + count, &fill_value);
        }
    }
}

/* Appends a 32-bit value to vec, growing storage if full. */
void K22_THISCALL CPhysicsOde_PushBackDwordVector(K22Uint32Vector *vec, const u32 *value_ptr)
{
    u32 cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    u32 cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);

    if (vec->first != NULL && cur_size < cur_cap) {
        *vec->last = *value_ptr;
        vec->last += 1;
        return;
    }

    CPhysicsOde_InsertDwordVectorRange(vec, vec->last, 1U, value_ptr);
}

/* Looks up a joint index by handle and appends it to the rigid body's attached joint vector. */
void K22_THISCALL CPhysicsOde_AddPhysicsObjectToVector(
    K22PhysicsBodyJointVecView *self,
    u32 joint_id)
{
    u32 joint_index = (u32)CPhysicsOde_FindJointIndex(joint_id);
    K22Uint32Vector *vec = &self->attached_joints;
    u32 cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    u32 cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);

    if (vec->first != NULL && cur_size < cur_cap) {
        *vec->last = joint_index;
        vec->last += 1;
        return;
    }

    CPhysicsOde_InsertDwordVectorRange(vec, vec->last, 1U, &joint_index);
}

/* Appends a 64-byte trace hit record to vec, growing storage if full. */
void K22_THISCALL CPhysicsOde_PushTraceHitResult64(
    K22TraceHitVec64 *vec,
    const K22TraceHitRecord64 *hit_record)
{
    u32 cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);
    u32 cur_cap = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);

    if (vec->first != NULL && cur_size < cur_cap) {
        CWorldEntityMgr_CopyElements64(vec->last, 1U, hit_record);
        vec->last += 1;
        return;
    }

    CWorldEntityMgr_InsertStruct64VectorRange(vec, vec->last, 1U, hit_record);
}

/* Inserts a single 24-byte record at pos inside vec and writes the new element pointer to *out_iter. */
void K22_THISCALL CPhysicsOde_VectorInsertElement24(
    K22Record24Vec *vec,
    OdeContainersExtK22Record24 **out_iter,
    OdeContainersExtK22Record24 *pos,
    const OdeContainersExtK22Record24 *item)
{
    ptrdiff_t insert_idx = (vec->first != NULL && vec->last != vec->first)
        ? (pos - vec->first)
        : 0;

    CPhysicsOde_InsertStruct24VectorRange(vec, pos, 1U, item);
    *out_iter = vec->first + insert_idx;
}

/* Reserves the global collider table and allocates the sphere-tree broadphase grid. */
void CPhysicsOde_InitializePhysicsCollisionSystem(void)
{
    void *broadphase_buf;

    CPhysicsOde_ReserveColliderVector(
        (K22Uint32Vector *)(void *)&g_physics_and_asset_mgr.colliders_first,
        K22_PHYS_INIT_COLLIDER_CAP);

    broadphase_buf = crt_operator_new(K22_SPHERE_TREE_BROADPHASE_BYTES);
    if (broadphase_buf == NULL) {
        g_phys_state_22 = 0U;
    } else {
        s32 grid_shift = *(const var *)(uintptr_t)g_phys_state_6 >> ACK_FIXED_SHIFT;
        g_phys_state_22 = (u32)(uintptr_t)CPhysicsOde_InitSphereTreeBroadphase(
            broadphase_buf,
            grid_shift,
            K22_SPHERE_TREE_MAX_RANGE,
            K22_SPHERE_TREE_MID_RANGE,
            K22_SPHERE_TREE_MIN_RANGE);
    }
}

/* Resizes a 24-byte double-precision vector up or down using fill_val for new slots. */
void K22_THISCALL CPhysicsOde_ResizeVec3DoubleVector(
    K22Vec3dVec *vec,
    u32 new_size,
    K22Vec3d fill_val)
{
    u32 cur_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);

    if (cur_size < new_size) {
        OdeContainersExtK22Record24 fill_raw;

        memcpy(&fill_raw, &fill_val, sizeof(fill_raw));
        CPhysicsOde_InsertStruct24VectorRange(
            (K22Record24Vec *)(void *)vec,
            (OdeContainersExtK22Record24 *)(void *)vec->last,
            new_size - cur_size,
            &fill_raw);
        return;
    }

    if (vec->first != NULL && new_size < cur_size) {
        K22Vec3d *erase_pos = vec->first + new_size;
        if (erase_pos != vec->last) {
            CPhysicsOde_CopyVec3DoubleVectorForward(vec->last, vec->last, erase_pos);
            vec->last = erase_pos;
        }
    }
}

/* Sorts hull points polar-wise around the pivot and prunes collinear and duplicate points. */
void K22_THISCALL CPhysicsOde_PruneDuplicateConvexHullIndices(K22ConvexHullBuilder2D *self)
{
    s32 i;
    s32 j;

    for (i = 1; ; i += 1) {
        s32 count = (self->active_pts.first == NULL)
            ? 0
            : (s32)(self->active_pts.last - self->active_pts.first);
        if (i >= count - 1) {
            break;
        }

        for (j = i + 1; ; j += 1) {
            u8 is_collinear = 0U;
            K22Vec3f **pts;

            count = (self->active_pts.first == NULL)
                ? 0
                : (s32)(self->active_pts.last - self->active_pts.first);
            if (j >= count) {
                break;
            }

            pts = self->active_pts.first;
            if (CPhysicsOde_ConvexHullCompareOrientation(pts[0], pts[i], pts[j], &is_collinear) == 0U) {
                K22Vec3f *swapped = pts[i];
                pts[i] = pts[j];
                pts[j] = swapped;
            }

            if (is_collinear != 0U) {
                remove_hull_point_at(self, j);
                j -= 1;
            }
        }
    }

    for (i = 0; ; i += 1) {
        s32 count = (self->active_pts.first == NULL)
            ? 0
            : (s32)(self->active_pts.last - self->active_pts.first);
        if (i >= count - 1) {
            break;
        }

        for (j = i + 1; ; j += 1) {
            f32 eps = K22_CONVEX_HULL_EPSILON;
            K22Vec3f **pts;

            count = (self->active_pts.first == NULL)
                ? 0
                : (s32)(self->active_pts.last - self->active_pts.first);
            if (j >= count) {
                break;
            }

            pts = self->active_pts.first;
            if (CMath_Vector3IsEqualWithinEpsilon(pts[i], pts[j], &eps)) {
                remove_hull_point_at(self, j);
                j -= 1;
            }
        }
    }
}

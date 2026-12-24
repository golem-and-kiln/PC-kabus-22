/* ODE physics joint parameter/limit ops, vector growth helpers, contact lists, and introsort. */

#include "physics/ode_joints_ops.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static void *const s_joint_length_error_vtable[2] = {
    (void *)(uintptr_t)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static void *s_joint_length_error_throw_info[4] = {
    NULL,
    (void *)(uintptr_t)CRT_FreeStdStringStorage,
    NULL,
    NULL
};

static void *K22_THISCALL ops_joint_scalar_dtor(K22PhysicsJoint *self, u32 delete_flags)
{
    return CPhysicsOde_ScalarDeletingDtor_PhysicsJoint(self, delete_flags);
}

static const K22PhysicsJointVtbl s_joint_base_vtable = {
    ops_joint_scalar_dtor,
    CPhysicsOde_AttachPhysicsJointBodies,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    CPhysicsOde_SerializePhysicsJointToStream,
    CPhysicsOde_DeserializePhysicsJointFromStream
};

static void wake_joint_body_if_valid(s32 body_id)
{
    if (body_id >= 0) {
        K22PhysicsBody *body = CPhysicsOde_FindRigidBodyProxyByEntity((u32)body_id);
        body->lpVtbl->on_gravity_changed(body, 1U);
    }
}

static f32 clamp_angle_deg_to_rad_stop(f32 angle_deg, f32 fallback_limit)
{
    f32 angle_rad = (angle_deg * K22_PHYS_PI) / K22_PHYS_DEG_HALF_CIRCLE;

    if (!(angle_rad >= -K22_PHYS_PI && angle_rad <= K22_PHYS_PI)) {
        return fallback_limit;
    }
    return angle_rad;
}

static f32 clamp_erp_cfm_component(f32 raw_value)
{
    if (raw_value < 0.0f) {
        return 0.0f;
    }
    if (raw_value > K22_PHYS_ERPCFM_SCALE) {
        return 1.0f;
    }
    return raw_value / K22_PHYS_ERPCFM_SCALE;
}

static void throw_vector_too_long_exception(void)
{
    K22JointStdString msg_str;
    K22JointStdLogicError exc;

    msg_str.res = K22_PHYS_JOINT_SSO_INIT;
    msg_str.size = 0U;
    msg_str.storage.inline_buf[0] = '\0';
    CRT_StringAssignCharBuffer(&msg_str, "vector<T> too long", K22_PHYS_VEC_TOO_LONG_LEN);
    CRT_ConstructExceptionWithString(&exc, &msg_str);
    exc.vtable = (const void *const *)s_joint_length_error_vtable;
    crt_CxxThrowException_8(&exc, s_joint_length_error_throw_info);
}

static void insert_dword_ptr_vector_range(
    K22PtrVector *vec,
    u32 *where,
    u32 count,
    const u32 *fill_val,
    void (*throw_fn)(void))
{
    u32 fill_value = *fill_val;
    u32 cur_cap;
    u32 cur_size;

    if (count == 0U) {
        return;
    }

    cur_cap = (vec->begin == NULL) ? 0U : (u32)(vec->cap_end - vec->begin);
    cur_size = (vec->begin == NULL) ? 0U : (u32)(vec->end - vec->begin);
    if ((K22_PHYS_PTR_VEC_MAX_LEN - cur_size) < count) {
        throw_fn();
    }

    cur_size = (vec->begin == NULL) ? 0U : (u32)(vec->end - vec->begin);
    if (cur_cap < (cur_size + count)) {
        u32 half_cap = cur_cap >> 1U;
        u32 new_cap = ((K22_PHYS_PTR_VEC_MAX_LEN - half_cap) < cur_cap)
            ? 0U
            : (cur_cap + half_cap);
        u32 *new_buf;
        size_t prefix_count;
        u32 *after_fill;
        size_t suffix_count;
        u32 old_size;

        if (new_cap < (cur_size + count)) {
            new_cap = cur_size + count;
        }
        new_buf = (u32 *)crt_operator_new(new_cap * (u32)sizeof(u32));
        prefix_count = (size_t)(where - vec->begin);
        memmove(new_buf, vec->begin, prefix_count * sizeof(u32));
        after_fill = CPhysicsOde_FillDwordRange(new_buf + prefix_count, count, &fill_value);
        suffix_count = (size_t)(vec->end - where);
        memmove(after_fill, where, suffix_count * sizeof(u32));

        old_size = (vec->begin == NULL) ? 0U : (u32)(vec->end - vec->begin);
        if (vec->begin != NULL) {
            free(vec->begin);
        }
        vec->cap_end = new_buf + new_cap;
        vec->end = new_buf + old_size + count;
        vec->begin = new_buf;
    } else {
        u32 tail_count = (u32)(vec->end - where);

        if (tail_count < count) {
            CRT_CopyDwordRangeTail(where, vec->end, where + count);
            CPhysicsOde_FillDwordRange(vec->end, count - tail_count, &fill_value);
            vec->end += count;
            CPhysicsOde_FillDwordVectorRange(where, vec->end - count, &fill_value);
        } else {
            u32 *old_end = vec->end;
            u32 *split = old_end - count;

            vec->end = CRT_CopyDwordRangeTail(split, old_end, old_end);
            CRT_CopyDwordRangeBackward(where, split, old_end);
            CPhysicsOde_FillDwordVectorRange(where, where + count, &fill_value);
        }
    }
}

/* Deserializes a physics joint header, rebinds its ODE bodies, and restores ODE joint state. */
void K22_THISCALL CPhysicsOde_DeserializePhysicsJointFromStream(K22PhysicsJoint *self, const u8 **stream_cursor)
{
    void *body_a_proxy;
    void *body_b_proxy;
    s32 state_bytes;

    memcpy(&self->joint_type, *stream_cursor, sizeof(self->joint_type));
    *stream_cursor += sizeof(self->joint_type);

    memcpy(&self->body_a_id, *stream_cursor, sizeof(self->body_a_id));
    *stream_cursor += sizeof(self->body_a_id);

    memcpy(&self->body_b_id, *stream_cursor, sizeof(self->body_b_id));
    *stream_cursor += sizeof(self->body_b_id);

    memcpy(&self->joint_id, *stream_cursor, sizeof(self->joint_id));
    *stream_cursor += sizeof(self->joint_id);

    memcpy(&self->flags_18, *stream_cursor, sizeof(self->flags_18));
    *stream_cursor += sizeof(self->flags_18);

    body_a_proxy = CPhysicsOde_LookupRigidBodyProxyByEntity((u32)self->body_a_id);
    if (self->body_b_id < 1) {
        body_b_proxy = NULL;
    } else {
        body_b_proxy = CPhysicsOde_LookupRigidBodyProxyByEntity((u32)self->body_b_id);
    }
    self->lpVtbl->attach_bodies(self, self->joint_type, body_a_proxy, body_b_proxy);

    mw_proc_00587a70(self->ode_joint, *stream_cursor);
    state_bytes = mw_proc_00587980(self->ode_joint);
    *stream_cursor += state_bytes;
}

/* Configures angular/linear motor target velocity and max force for both wheel/hinge2 axes. */
u8 K22_THISCALL CPhysicsOde_SetPhysicsJointMotorParams(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c)
{
    (void)param_c;

    wake_joint_body_if_valid(self->body_a_id);
    wake_joint_body_if_valid(self->body_b_id);

    mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_VEL, param_a->x);
    mw_proc_005876b0(
        self->ode_joint,
        K22_PHYS_ODE_JOINT_PARAM_FMAX,
        fabsf(param_a->y) * K22_PHYS_MOTOR_FORCE_SCALE);
    mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_VEL2, param_b->x);
    mw_proc_005876b0(
        self->ode_joint,
        K22_PHYS_ODE_JOINT_PARAM_FMAX2,
        fabsf(param_b->y) * K22_PHYS_MOTOR_FORCE_SCALE);
    return 1U;
}

/* Sets hinge angular low/high stops in radians and wakes attached rigid bodies. */
u8 K22_THISCALL CPhysicsOde_SetPhysicsJointAngularLimits(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c)
{
    f32 lo_stop_rad = clamp_angle_deg_to_rad_stop(param_a->x, -K22_PHYS_FLT_MAX);
    f32 hi_stop_rad = clamp_angle_deg_to_rad_stop(param_a->y, K22_PHYS_FLT_MAX);

    (void)param_b;
    (void)param_c;

    mw_proc_00586e00(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_LO_STOP, lo_stop_rad);
    mw_proc_00586e00(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_HI_STOP, hi_stop_rad);
    mw_proc_00586e00(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_LO_STOP, lo_stop_rad);
    mw_proc_00586e00(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_HI_STOP, hi_stop_rad);

    wake_joint_body_if_valid(self->body_a_id);
    wake_joint_body_if_valid(self->body_b_id);
    return 1U;
}

/* Sets wheel/hinge2 angular stops and suspension ERP/CFM parameters. */
u8 K22_THISCALL CPhysicsOde_SetPhysicsJointLimitsAndErpCfm(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c)
{
    f32 lo_stop_rad;
    f32 hi_stop_rad;
    f32 erp_val;
    f32 cfm_val;

    (void)param_b;

    wake_joint_body_if_valid(self->body_a_id);
    wake_joint_body_if_valid(self->body_b_id);

    lo_stop_rad = clamp_angle_deg_to_rad_stop(param_a->x, -K22_PHYS_FLT_MAX);
    hi_stop_rad = clamp_angle_deg_to_rad_stop(param_a->y, K22_PHYS_FLT_MAX);

    mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_LO_STOP, lo_stop_rad);
    mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_HI_STOP, hi_stop_rad);
    mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_LO_STOP, lo_stop_rad);
    mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_HI_STOP, hi_stop_rad);

    if (param_c->x == 0.0f && param_c->y == 0.0f) {
        mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_ERP, K22_PHYS_DEFAULT_JOINT_ERP);
        mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_CFM, K22_PHYS_DEFAULT_JOINT_CFM);
        return 1U;
    }

    erp_val = clamp_erp_cfm_component(param_c->x);
    cfm_val = clamp_erp_cfm_component(param_c->y);
    mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_ERP, erp_val);
    mw_proc_005876b0(self->ode_joint, K22_PHYS_ODE_JOINT_PARAM_CFM, cfm_val);
    return 1U;
}

/* Detaches a physics joint from its rigid bodies and destroys the underlying ODE joint. */
void K22_THISCALL CPhysicsOde_ReleasePhysicsJoint(K22PhysicsJoint *self)
{
    self->lpVtbl = &s_joint_base_vtable;
    if (self->body_a_id > 0) {
        K22PhysicsBody *body_a = CPhysicsOde_FindRigidBodyProxyByEntity((u32)self->body_a_id);
        if (body_a != NULL) {
            CPhysicsOde_RemovePhysicsObjectFromVector(body_a, self);
        }
    }
    if (self->body_b_id > 0) {
        K22PhysicsBody *body_b = CPhysicsOde_FindRigidBodyProxyByEntity((u32)self->body_b_id);
        if (body_b != NULL) {
            CPhysicsOde_RemovePhysicsObjectFromVector(body_b, self);
        }
    }
    if (self->ode_joint != NULL) {
        mw_proc_00583f80(self->ode_joint);
        self->ode_joint = NULL;
    }
}

/* Releases convex-hull contact cluster buffers and clears both internal pointer vectors. */
void K22_THISCALL CPhysicsOde_ClearPhysicsContactLists(K22ContactCluster *self)
{
    CPhysicsOde_ConvexHullFreeBuffers(self);
    if (self->aux_vec.begin != NULL) {
        free(self->aux_vec.begin);
    }
    self->aux_vec.begin = NULL;
    self->aux_vec.end = NULL;
    self->aux_vec.cap_end = NULL;

    if (self->entries_vec.begin != NULL) {
        free(self->entries_vec.begin);
    }
    self->entries_vec.begin = NULL;
    self->entries_vec.end = NULL;
    self->entries_vec.cap_end = NULL;
}

/* Scalar deleting destructor for the base ODE physics joint wrapper. */
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_PhysicsJoint(K22PhysicsJoint *self, u32 delete_flags)
{
    CPhysicsOde_ReleasePhysicsJoint(self);
    if ((delete_flags & K22_PHYS_SCALAR_DTOR_FREE_BIT) != 0U) {
        free(self);
    }
    return self;
}

/* Throws std::length_error("vector<T> too long") for the global joint pointer vector. */
void CPhysicsOde_ThrowJointVectorLengthError(void)
{
    throw_vector_too_long_exception();
}

/* Throws std::length_error("vector<T> too long") for contact cluster pointer vectors. */
void CPhysicsOde_ThrowContactVectorLengthError(void)
{
    throw_vector_too_long_exception();
}

/* Sorts 64-byte trace/contact records in [first, last) using introsort with heapsort/insertion fallback. */
void CPhysicsOde_IntrosortContactRecords64(
    EntityStateOpsK22Record64 *first,
    EntityStateOpsK22Record64 *last,
    s32 depth_limit,
    K22Record64Pred pred)
{
    s32 count = (s32)(last - first);

    if (count > K22_PHYS_INTROSORT_INSERT_THRESH) {
        do {
            K22Pair64 mid_pair;
            s32 half_depth;

            if (depth_limit < 1) {
                if (count > K22_PHYS_INTROSORT_INSERT_THRESH) {
                    if ((last - first) > 1) {
                        CPhysicsOde_HeapSort64Range(first, last, pred);
                    }
                    CPhysicsOde_HeapPushOrBuild64(first, last, pred);
                    return;
                }
                break;
            }
            CWorldEntityMgr_RasterizeSoftwareSpanOrLightmapBlock(&mid_pair, first, last, pred);
            half_depth = depth_limit / 2;
            depth_limit = half_depth + (half_depth / 2);
            if ((mid_pair.first - first) < (last - mid_pair.second)) {
                CPhysicsOde_IntrosortContactRecords64(first, mid_pair.first, depth_limit, pred);
                first = mid_pair.second;
            } else {
                CPhysicsOde_IntrosortContactRecords64(mid_pair.second, last, depth_limit, pred);
                last = mid_pair.first;
            }
            count = (s32)(last - first);
        } while (count > K22_PHYS_INTROSORT_INSERT_THRESH);
    }

    if (count > 1) {
        CWorldEntityMgr_InsertionSort64(first, last, pred);
    }
}

/* Reserves capacity in the global physics joint pointer vector. */
void K22_THISCALL CPhysicsOde_ReserveJointVector(K22PtrVector *self, u32 new_cap)
{
    u32 cur_cap;

    if (new_cap > K22_PHYS_PTR_VEC_MAX_LEN) {
        CPhysicsOde_ThrowJointVectorLengthError();
    }

    cur_cap = (self->begin == NULL) ? 0U : (u32)(self->cap_end - self->begin);
    if (cur_cap < new_cap) {
        u32 byte_size = new_cap * (u32)sizeof(u32);
        u32 *new_buf = (u32 *)crt_operator_new(byte_size);
        u32 old_count = 0U;

        CCollisionBsp_UninitializedCopyDwordVectorRange(self->begin, self->end, new_buf);
        if (self->begin != NULL) {
            old_count = (u32)(self->end - self->begin);
            free(self->begin);
        }
        self->cap_end = new_buf + new_cap;
        self->end = new_buf + old_count;
        self->begin = new_buf;
    }
}

/* Inserts count copies of *fill_val into the physics joint pointer vector at pos. */
void K22_THISCALL CPhysicsOde_InsertJointPtrVectorRange(
    K22PtrVector *self,
    u32 *pos,
    u32 count,
    const u32 *fill_val)
{
    insert_dword_ptr_vector_range(self, pos, count, fill_val, CPhysicsOde_ThrowJointVectorLengthError);
}

/* Inserts count copies of *fill_val into a contact cluster / rigid body pointer vector at pos. */
void K22_THISCALL CPhysicsOde_InsertContactClusterVectorRange(
    K22PtrVector *self,
    u32 *pos,
    u32 count,
    const u32 *fill_val)
{
    insert_dword_ptr_vector_range(self, pos, count, fill_val, CPhysicsOde_ThrowContactVectorLengthError);
}

/* Appends a single joint pointer to the physics joint pointer vector. */
void K22_THISCALL CPhysicsOde_PushBackJointVector(K22PtrVector *self, const u32 *fill_val)
{
    u32 cur_size = (self->begin == NULL) ? 0U : (u32)(self->end - self->begin);
    u32 cur_cap = (self->begin == NULL) ? 0U : (u32)(self->cap_end - self->begin);

    if (self->begin == NULL || cur_cap <= cur_size) {
        CPhysicsOde_InsertJointPtrVectorRange(self, self->end, 1U, fill_val);
        return;
    }

    *self->end = *fill_val;
    self->end += 1;
}

/* Allocates and appends a contact cluster entry with position and contact record pointer. */
void K22_THISCALL CPhysicsOde_AppendPhysicsContactEntry(
    K22ContactCluster *self,
    const K22Vec3f *pos,
    void *contact_record)
{
    K22ContactClusterEntry *entry =
        (K22ContactClusterEntry *)crt_operator_new((u32)sizeof(K22ContactClusterEntry));
    u32 cur_size;
    u32 cur_cap;

    if (entry != NULL) {
        entry->pos = *pos;
        entry->contact_record = contact_record;
    }

    cur_size = (self->entries_vec.begin == NULL)
        ? 0U
        : (u32)(self->entries_vec.end - self->entries_vec.begin);
    cur_cap = (self->entries_vec.begin == NULL)
        ? 0U
        : (u32)(self->entries_vec.cap_end - self->entries_vec.begin);

    if (self->entries_vec.begin == NULL || cur_cap <= cur_size) {
        u32 entry_ptr = (u32)(uintptr_t)entry;
        CRT_InsertUint32VectorRange(&self->entries_vec, self->entries_vec.end, 1U, &entry_ptr);
        return;
    }

    *self->entries_vec.end = (u32)(uintptr_t)entry;
    self->entries_vec.end += 1;
}

/* Resizes the physics joint pointer vector up or down using fill_val for new elements. */
void K22_THISCALL CPhysicsOde_ResizeJointVector(K22PtrVector *self, u32 new_size, u32 fill_val)
{
    u32 *begin = self->begin;
    u32 cur_size = (begin == NULL) ? 0U : (u32)(self->end - begin);

    if (cur_size < new_size) {
        CPhysicsOde_InsertJointPtrVectorRange(self, self->end, new_size - cur_size, &fill_val);
        return;
    }

    if (begin != NULL && new_size < cur_size) {
        u32 *erase_pos = begin + new_size;
        if (erase_pos != self->end) {
            self->end = (u32 *)memmove(erase_pos, self->end, 0U);
        }
    }
}

/* Deserializes all physics joints from stream_cursor and registers them in the global joint vector. */
void CPhysicsOde_DeserializePhysicsJointsFromStream(const u8 **stream_cursor)
{
    K22PtrVector *joint_vec = (K22PtrVector *)(void *)&g_phys_state_18;
    s32 joint_count;
    s32 index;

    memcpy(&joint_count, *stream_cursor, sizeof(joint_count));
    *stream_cursor += sizeof(joint_count);

    CPhysicsOde_ReserveJointVector(joint_vec, (u32)joint_count);

    for (index = 0; index < joint_count; index += 1) {
        u32 joint_type;
        K22PhysicsJoint *joint = NULL;
        u32 joint_ptr;

        memcpy(&joint_type, *stream_cursor, sizeof(joint_type));
        *stream_cursor += sizeof(joint_type);

        switch (joint_type) {
        case K22_PHYS_JOINT_TYPE_BALL:
            joint = (K22PhysicsJoint *)crt_operator_new(K22_PHYS_BALL_JOINT_SIZE);
            if (joint != NULL) {
                CPhysicsOde_ConstructBallJoint(joint);
            }
            break;
        case K22_PHYS_JOINT_TYPE_HINGE:
            joint = (K22PhysicsJoint *)crt_operator_new(K22_PHYS_JOINT_SIZE);
            if (joint != NULL) {
                CPhysicsOde_ConstructHingeJoint(joint);
            }
            break;
        case K22_PHYS_JOINT_TYPE_SLIDER:
            joint = (K22PhysicsJoint *)crt_operator_new(K22_PHYS_JOINT_SIZE);
            if (joint != NULL) {
                CPhysicsOde_ConstructSliderJoint(joint);
            }
            break;
        case K22_PHYS_JOINT_TYPE_WHEEL:
            joint = (K22PhysicsJoint *)crt_operator_new(K22_PHYS_JOINT_SIZE);
            if (joint != NULL) {
                CPhysicsOde_ConstructWheelJoint(joint);
            }
            break;
        default:
            return;
        }

        joint_ptr = (u32)(uintptr_t)joint;
        CPhysicsOde_PushBackJointVector(joint_vec, &joint_ptr);
        joint->lpVtbl->deserialize(joint, stream_cursor);
    }
}

/* Destroys all registered physics joints and clears the global joint pointer vector. */
void CPhysicsOde_DestroyAllPhysicsJoints(void)
{
    K22PhysicsJoint **cursor = (K22PhysicsJoint **)(uintptr_t)g_phys_state_19;
    K22PhysicsJoint **end = (K22PhysicsJoint **)(uintptr_t)g_phys_state_20;

    while (cursor != end) {
        K22PhysicsJoint *joint = *cursor;

        if (joint != NULL) {
            joint->lpVtbl->scalar_dtor(joint, K22_PHYS_SCALAR_DTOR_FREE_BIT);
        }
        cursor += 1;
    }

    CPhysicsOde_ResizeJointVector((K22PtrVector *)(void *)&g_phys_state_18, 0U, 0U);
}

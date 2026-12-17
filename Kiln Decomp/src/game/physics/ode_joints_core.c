/* ODE physics joint constructors, vtable dispatch, contact joint pool init, and stream serialization. */

#include "physics/ode_joints_core.h"
#include <stdlib.h>
#include <string.h>

static u8 K22_THISCALL joint_set_params_noop(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c)
{
    (void)self;
    (void)param_a;
    (void)param_b;
    (void)param_c;
    return 0U;
}

static u8 K22_THISCALL joint_get_position_noop(K22PhysicsJoint *self, K22Vec3f *out_pos)
{
    (void)self;
    (void)out_pos;
    return 0U;
}

static void K22_THISCALL joint_sync_noop(K22PhysicsJoint *self)
{
    (void)self;
    Acknex_NoOpPortalHook(NULL, NULL);
}

static s32 K22_THISCALL joint_get_serialize_size(const K22PhysicsJoint *self)
{
    return mw_proc_00587980(self->ode_joint) + K22_PHYS_JOINT_SERIALIZE_HDR_BYTES;
}

static void *K22_THISCALL contact_pool_slot_ctor(void *slot)
{
    return slot;
}

static const K22PhysicsJointVtbl s_joint_base_vtable = {
    CPhysicsOde_ScalarDeletingDtor_PhysicsJoint,
    CPhysicsOde_AttachPhysicsJointBodies,
    joint_set_params_noop,
    joint_set_params_noop,
    joint_set_params_noop,
    joint_get_position_noop,
    joint_sync_noop,
    joint_get_serialize_size,
    CPhysicsOde_SerializePhysicsJointToStream,
    CPhysicsOde_DeserializePhysicsJointFromStream
};

static const K22PhysicsJointVtbl s_joint_ball_vtable = {
    CPhysicsOde_ScalarDeletingDtor_PhysicsJointDerived,
    NULL,
    NULL,
    joint_set_params_noop,
    joint_set_params_noop,
    joint_get_position_noop,
    joint_sync_noop,
    joint_get_serialize_size,
    CPhysicsOde_SerializePhysicsJointToStream,
    CPhysicsOde_DeserializePhysicsJointFromStream
};

static const K22PhysicsJointVtbl s_joint_hinge_vtable = {
    CPhysicsOde_ScalarDeletingDtor_PhysicsJointDerived,
    NULL,
    NULL,
    CPhysicsOde_SetPhysicsJointAngularLimits,
    NULL,
    NULL,
    joint_sync_noop,
    joint_get_serialize_size,
    CPhysicsOde_SerializePhysicsJointToStream,
    CPhysicsOde_DeserializePhysicsJointFromStream
};

static const K22PhysicsJointVtbl s_joint_slider_vtable = {
    CPhysicsOde_ScalarDeletingDtor_PhysicsJointDerived,
    NULL,
    CPhysicsOde_SetPhysicsJointAnchorVector,
    NULL,
    NULL,
    NULL,
    joint_sync_noop,
    joint_get_serialize_size,
    CPhysicsOde_SerializePhysicsJointToStream,
    CPhysicsOde_DeserializePhysicsJointFromStream
};

static const K22PhysicsJointVtbl s_joint_wheel_vtable = {
    CPhysicsOde_ScalarDeletingDtor_PhysicsJointDerived,
    NULL,
    NULL,
    CPhysicsOde_SetPhysicsJointLimitsAndErpCfm,
    CPhysicsOde_SetPhysicsJointMotorParams,
    NULL,
    NULL,
    joint_get_serialize_size,
    CPhysicsOde_SerializePhysicsJointToStream,
    CPhysicsOde_DeserializePhysicsJointFromStream
};

static K22PhysicsJoint **get_joint_vector_begin(void)
{
    return (K22PhysicsJoint **)(uintptr_t)g_phys_state_19;
}

static K22PhysicsJoint **get_joint_vector_end(void)
{
    return (K22PhysicsJoint **)(uintptr_t)g_phys_state_20;
}

static K22PhysicsJoint *find_joint_by_id(u32 joint_id)
{
    K22PhysicsJoint **cursor = get_joint_vector_begin();
    K22PhysicsJoint **end = get_joint_vector_end();

    while (cursor != end) {
        K22PhysicsJoint *joint = *cursor;

        if (joint->joint_id == joint_id) {
            return joint;
        }
        cursor += 1;
    }
    return NULL;
}

static K22PhysicsJoint *init_joint_with_vtable(K22PhysicsJoint *self, const K22PhysicsJointVtbl *vtable)
{
    self->lpVtbl = &s_joint_base_vtable;
    self->body_a_id = K22_PHYS_JOINT_TYPE_NONE;
    self->body_b_id = K22_PHYS_JOINT_TYPE_NONE;
    self->joint_type = K22_PHYS_JOINT_TYPE_NONE;
    self->ode_joint = NULL;
    self->joint_id = g_phys_state_2;
    g_phys_state_2 += 1U;
    self->lpVtbl = vtable;
    return self;
}

/* Exception cleanup funclet for ReserveJointVector: frees allocated buffer and rethrows. */
void CPhysicsOde_CatchReserveJointVector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Scalar deleting destructor for derived ODE physics joint wrappers. */
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_PhysicsJointDerived(K22PhysicsJoint *self, u32 delete_flags)
{
    CPhysicsOde_ReleasePhysicsJoint(self);
    if ((delete_flags & K22_PHYS_SCALAR_DTOR_FREE_BIT) != 0U) {
        free(self);
    }
    return self;
}

/* Dispatches per-frame synchronization across all active physics joints. */
void CPhysicsOde_SyncAllPhysicsJoints(void)
{
    K22PhysicsJoint **cursor = get_joint_vector_begin();

    while (cursor != get_joint_vector_end()) {
        K22PhysicsJoint *joint = *cursor;

        joint->lpVtbl->sync(joint);
        cursor += 1;
    }
}

/* Returns the zero-based index of joint in the global joint vector, or -1 if absent. */
s32 CPhysicsOde_FindJointIndex(const K22PhysicsJoint *joint)
{
    K22PhysicsJoint **cursor = get_joint_vector_begin();
    K22PhysicsJoint **end = get_joint_vector_end();
    s32 index = 0;

    while (cursor != end) {
        if (*cursor == joint) {
            return index;
        }
        cursor += 1;
        index += 1;
    }
    return -1;
}

/* Constructs a ball-and-socket ODE physics joint wrapper. */
K22PhysicsJoint *K22_THISCALL CPhysicsOde_ConstructBallJoint(K22PhysicsJoint *self)
{
    return init_joint_with_vtable(self, &s_joint_ball_vtable);
}

/* Constructs a hinge ODE physics joint wrapper. */
K22PhysicsJoint *K22_THISCALL CPhysicsOde_ConstructHingeJoint(K22PhysicsJoint *self)
{
    return init_joint_with_vtable(self, &s_joint_hinge_vtable);
}

/* Constructs a slider ODE physics joint wrapper. */
K22PhysicsJoint *K22_THISCALL CPhysicsOde_ConstructSliderJoint(K22PhysicsJoint *self)
{
    return init_joint_with_vtable(self, &s_joint_slider_vtable);
}

/* Constructs a wheel/hinge2 ODE physics joint wrapper. */
K22PhysicsJoint *K22_THISCALL CPhysicsOde_ConstructWheelJoint(K22PhysicsJoint *self)
{
    return init_joint_with_vtable(self, &s_joint_wheel_vtable);
}

/* Computes the total serialized byte count for all registered physics joints. */
s32 CPhysicsOde_GetTotalJointsSerializedSize(void)
{
    s32 total_bytes = (s32)sizeof(s32);
    u32 index;

    for (index = 0U; g_phys_state_19 != 0U; index += 1U) {
        u32 joint_count = (u32)(get_joint_vector_end() - get_joint_vector_begin());
        K22PhysicsJoint *joint;

        if (index >= joint_count) {
            break;
        }
        joint = get_joint_vector_begin()[index];
        total_bytes += (s32)sizeof(s32) + joint->lpVtbl->get_serialize_size(joint);
    }
    return total_bytes;
}

/* Queries the current anchor position or angle of the joint matching joint_id. */
u8 CPhysicsOde_GetJointPositionById(u32 joint_id, K22Vec3f *out_pos)
{
    K22PhysicsJoint *joint = find_joint_by_id(joint_id);

    if (joint == NULL) {
        return 0U;
    }
    return joint->lpVtbl->get_position(joint, out_pos);
}

/* Applies primary parameter vectors to the joint matching joint_id. */
u8 CPhysicsOde_ApplyJointParams1ByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c)
{
    K22PhysicsJoint *joint = find_joint_by_id(joint_id);

    if (joint == NULL) {
        return 0U;
    }
    return joint->lpVtbl->set_params1(joint, param_a, param_b, param_c);
}

/* Applies secondary limit/stop parameter vectors to the joint matching joint_id. */
u8 CPhysicsOde_ApplyJointParams2ByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c)
{
    K22PhysicsJoint *joint = find_joint_by_id(joint_id);

    if (joint == NULL) {
        return 0U;
    }
    return joint->lpVtbl->set_params2(joint, param_a, param_b, param_c);
}

/* Applies motor target velocity and max force parameters to the joint matching joint_id. */
u8 CPhysicsOde_ApplyJointMotorByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c)
{
    K22PhysicsJoint *joint = find_joint_by_id(joint_id);

    if (joint == NULL) {
        return 0U;
    }
    return joint->lpVtbl->set_motor(joint, param_a, param_b, param_c);
}

/* Initializes the 100-slot ODE contact joint pool header and element array. */
K22OdeContactJointPool *K22_THISCALL CPhysicsOde_InitOdeContactJointPool(K22OdeContactJointPool *self)
{
    mw_proc_0059eff0(self);
    self->init_state = 0U;
    self->hit_count = 0U;
    crt_eh_vector_constructor_iterator(
        self->slots,
        (u32)sizeof(K22OdeContactPoolSlot),
        K22_PHYS_CONTACT_POOL_SLOTS,
        contact_pool_slot_ctor,
        (void (*)(void))Acknex_NoOpPortalHook);
    return self;
}

/* Serializes the joint count, joint types, and per-joint state to stream_cursor. */
void CPhysicsOde_SerializeAllPhysicsJointsToStream(u8 **stream_cursor)
{
    s32 joint_count = (g_phys_state_19 == 0U)
        ? 0
        : (s32)(get_joint_vector_end() - get_joint_vector_begin());
    s32 index;

    memcpy(*stream_cursor, &joint_count, sizeof(joint_count));
    *stream_cursor += sizeof(joint_count);

    for (index = 0; index < joint_count; index += 1) {
        K22PhysicsJoint *joint = get_joint_vector_begin()[index];

        memcpy(*stream_cursor, &joint->joint_type, sizeof(joint->joint_type));
        *stream_cursor += sizeof(joint->joint_type);
        joint->lpVtbl->serialize(joint, stream_cursor);
    }
}

/* Serializes a single physics joint header and its underlying ODE joint state. */
void K22_THISCALL CPhysicsOde_SerializePhysicsJointToStream(const K22PhysicsJoint *self, u8 **stream_cursor)
{
    s32 state_bytes;

    memcpy(*stream_cursor, &self->joint_type, sizeof(self->joint_type));
    *stream_cursor += sizeof(self->joint_type);

    memcpy(*stream_cursor, &self->body_a_id, sizeof(self->body_a_id));
    *stream_cursor += sizeof(self->body_a_id);

    memcpy(*stream_cursor, &self->body_b_id, sizeof(self->body_b_id));
    *stream_cursor += sizeof(self->body_b_id);

    memcpy(*stream_cursor, &self->joint_id, sizeof(self->joint_id));
    *stream_cursor += sizeof(self->joint_id);

    memcpy(*stream_cursor, &self->flags_18, sizeof(self->flags_18));
    *stream_cursor += sizeof(self->flags_18);

    mw_proc_005879e0(self->ode_joint, *stream_cursor);
    state_bytes = mw_proc_00587980(self->ode_joint);
    *stream_cursor += state_bytes;
}

/* Destroys and erases all physics joints attached to the rigid body with body_id. */
void CPhysicsOde_RemoveJointsForRigidBody(u32 body_id)
{
    K22PhysicsJoint **dst = get_joint_vector_begin();
    K22PhysicsJoint **src = dst + 1;

    while (dst != get_joint_vector_end()) {
        K22PhysicsJoint *joint = *dst;

        if (joint->body_a_id == (s32)body_id || joint->body_b_id == (s32)body_id) {
            size_t tail_bytes;

            if (joint != NULL) {
                joint->lpVtbl->scalar_dtor(joint, K22_PHYS_SCALAR_DTOR_FREE_BIT);
            }
            tail_bytes = (size_t)(get_joint_vector_end() - src) * sizeof(K22PhysicsJoint *);
            memmove(dst, src, tail_bytes);
            g_phys_state_20 -= (u32)sizeof(K22PhysicsJoint *);
        } else {
            dst += 1;
            src += 1;
        }
    }
}

/* Sets a slider joint axis vector and wakes up both attached rigid bodies. */
u8 K22_THISCALL CPhysicsOde_SetPhysicsJointAnchorVector(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c)
{
    (void)param_b;
    (void)param_c;

    if (CMath_IsVectorNearlyZero(param_a)) {
        return 0U;
    }

    mw_proc_00589030(self->ode_joint, param_a->x, param_a->y, param_a->z);

    if (self->body_a_id >= 0) {
        K22PhysicsBody *body_a = CPhysicsOde_FindRigidBodyProxyByEntity((u32)self->body_a_id);
        body_a->lpVtbl->on_gravity_changed(body_a, 1U);
    }
    if (self->body_b_id >= 0) {
        K22PhysicsBody *body_b = CPhysicsOde_FindRigidBodyProxyByEntity((u32)self->body_b_id);
        body_b->lpVtbl->on_gravity_changed(body_b, 1U);
    }
    return 1U;
}

/* ODE rigid body core lifecycle, accessors, world parameters, gravity, and transform helpers. */

#include "physics/ode_rigidbody_core.h"
#include <stdlib.h>
#include <string.h>

static s32 K22_THISCALL rigid_body_get_serialize_size(const K22PhysicsBody *self)
{
    (void)self;
    return CPhysicsOde_GetRigidBodyHeaderConstant45();
}

static const K22PhysicsBodyVtbl s_rigid_body_base_vtable = { 0 };

static const K22PhysicsBodyVtbl s_rigid_body_vtable = {
    NULL,
    NULL,
    { NULL, NULL },
    NULL,
    NULL,
    NULL,
    NULL,
    { NULL, NULL, NULL },
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    { NULL, NULL, NULL, NULL },
    NULL,
    NULL,
    { NULL, NULL },
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    { NULL, NULL, NULL, NULL },
    NULL,
    rigid_body_get_serialize_size,
    { NULL, NULL },
    NULL,
    NULL,
    NULL,
    NULL
};

static const K22PhysicsGeomVtbl s_physics_geom_vtable = {
    CPhysicsOde_ScalarDeletingDtor_PhysicsBody,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    CPhysicsOde_PhysicsComputeLocalBodyVelocity,
    NULL,
    NULL,
    NULL,
    NULL,
    { NULL, NULL },
    NULL,
    { NULL, NULL, NULL },
    NULL,
    { NULL, NULL, NULL, NULL },
    NULL,
    NULL,
    NULL,
    { NULL },
    NULL,
    NULL
};

static s32 get_rigid_body_vector_count(void)
{
    if (g_phys_state_42 == 0U) {
        return 0;
    }
    return (s32)((s32)(g_phys_state_43 - g_phys_state_42) >> 2);
}

static K22PhysicsBody **get_rigid_body_vector_begin(void)
{
    return (K22PhysicsBody **)(uintptr_t)g_phys_state_42;
}

/* Returns the fixed 45-byte serialized header size for an ODE rigid body. */
s32 CPhysicsOde_GetRigidBodyHeaderConstant45(void)
{
    return K22_RIGID_BODY_SERIALIZE_FIXED_BYTES;
}

/* Returns the global ODE collision/world space handle. */
void *CPhysicsOde_GetGlobalPhysicsWorldHandle(void)
{
    return (void *)(uintptr_t)g_phys_state_22;
}

/* Returns the global ODE dynamics world handle. */
void *CPhysicsOde_GetPhysicsWorldStateField(void)
{
    return (void *)(uintptr_t)g_phys_state_27;
}

/* Exception cleanup handler for ReserveRigidBodyVectorCapacity: frees buffer and rethrows. */
void CPhysicsOde_CatchReserveRigidBodyVector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Dispatches vtable slot +0x14 on the active primary or secondary geometry wrapper. */
void K22_THISCALL CPhysicsOde_DispatchRigidBodyAction14(OdeRigidbodyCoreK22OdeCollider *self, u8 sync_flag)
{
    K22PhysicsGeom *geom = (self->use_primary == 0U) ? self->secondary_geom : self->primary_geom;

    geom->lpVtbl->action_14(geom, sync_flag);
}

/* Notifies all registered physics bodies/simulations that world gravity changed. */
void CPhysicsOde_NotifyRigidBodiesGravityChanged(u8 enable_flag)
{
    s32 body_count = get_rigid_body_vector_count();
    s32 i;

    for (i = 0; i < body_count; ++i) {
        K22PhysicsBody *body = get_rigid_body_vector_begin()[i];
        body->lpVtbl->on_gravity_changed(body, enable_flag);
    }
}

/* Finds a registered physics body proxy matching the given body ID (u32 index loop). */
K22PhysicsBody *CPhysicsOde_LookupRigidBodyProxyByEntity(u32 body_id)
{
    u32 i;

    for (i = 0U; g_phys_state_42 != 0U; ++i) {
        u32 body_count = (u32)get_rigid_body_vector_count();
        K22PhysicsBody *body;

        if (i >= body_count) {
            break;
        }
        body = get_rigid_body_vector_begin()[i];
        if (body->lpVtbl->get_body_id(body) == body_id) {
            return body;
        }
    }
    return NULL;
}

/* Destroys ODE geometry and mesh buffers owned by a collider proxy and releases base resources. */
void K22_THISCALL CPhysicsOde_PhysicsBodyDestructor(K22PhysicsGeom *self)
{
    self->lpVtbl = &s_physics_geom_vtable;
    if (self->ode_space_or_geom != NULL) {
        mw_proc_00585030(self->ode_space_or_geom);
        self->ode_space_or_geom = NULL;
    }
    free(self->tri_mesh_buf);
    self->tri_mesh_buf = NULL;
    CCollisionBsp_ReleaseColliderResources(self);
    CCollisionBsp_DestructColliderProxyBase(self);
}

/* Finds a registered physics body proxy matching the given body ID (signed loop). */
K22PhysicsBody *CPhysicsOde_FindRigidBodyProxyByEntity(u32 body_id)
{
    s32 body_count = get_rigid_body_vector_count();
    s32 i;

    for (i = 0; i < body_count; ++i) {
        K22PhysicsBody *body = get_rigid_body_vector_begin()[i];
        if (body->lpVtbl->get_body_id(body) == body_id) {
            return body;
        }
    }
    return NULL;
}

/* Initializes default rigid body proxy fields and assigns a unique physics object ID. */
K22PhysicsBody *K22_THISCALL CPhysicsOde_ConstructDefaultPhysicsBodyObject(K22PhysicsBody *self)
{
    self->lpVtbl = &s_rigid_body_base_vtable;
    self->object_id = g_phys_state_1;
    g_phys_state_1 += 1U;
    self->max_linear_speed = K22_PHYS_FLT_MAX;
    self->max_angular_speed = K22_PHYS_FLT_MAX;
    self->collision_group = K22_PHYS_DEFAULT_GROUP;
    self->friction = K22_PHYS_DEFAULT_FRICTION;
    self->flags_2c = 0U;
    self->lpVtbl = &s_rigid_body_vtable;
    self->inertia_buf = NULL;
    self->inertia_end = 0U;
    self->inertia_cap = 0U;
    return self;
}

/* Deserializes the 45-byte physics body header from a save stream cursor. */
void K22_THISCALL CPhysicsOde_DeserializeOdeBodyHeader(void *self_ptr, const u8 **stream_cursor)
{
    K22PhysicsBody *self = (K22PhysicsBody *)self_ptr;
    const u8 *cursor = *stream_cursor;

    memcpy(&g_phys_state_1, cursor, sizeof(u32));
    cursor += sizeof(u32);
    *stream_cursor = cursor;

    memcpy(&self->object_id, cursor, sizeof(u32));
    cursor += sizeof(u32);
    *stream_cursor = cursor;

    memcpy(&self->collision_group, cursor, sizeof(u32));
    cursor += sizeof(u32);
    *stream_cursor = cursor;

    memcpy(&self->linear_damping, cursor, sizeof(f32));
    cursor += sizeof(f32);
    *stream_cursor = cursor;

    memcpy(&self->angular_damping, cursor, sizeof(f32));
    cursor += sizeof(f32);
    *stream_cursor = cursor;

    memcpy(&self->max_linear_speed, cursor, sizeof(f32));
    cursor += sizeof(f32);
    *stream_cursor = cursor;

    memcpy(&self->max_angular_speed, cursor, sizeof(f32));
    cursor += sizeof(f32);
    *stream_cursor = cursor;

    memcpy(&self->restitution, cursor, sizeof(f32));
    cursor += sizeof(f32);
    *stream_cursor = cursor;

    self->is_active = *cursor;
    cursor += sizeof(u8);
    *stream_cursor = cursor;

    memcpy(&self->friction, cursor, sizeof(f32));
    cursor += sizeof(f32);
    *stream_cursor = cursor;

    memcpy(&self->flags_2c, cursor, sizeof(u32));
    cursor += sizeof(u32);
    *stream_cursor = cursor;

    memcpy(&self->entity_id, cursor, sizeof(u32));
    cursor += sizeof(u32);
    *stream_cursor = cursor;
}

/* Extracts the 3x3 orientation matrix for an ODE rigid body into a tagged 3x3 matrix. */
OdeRigidbodyCoreK22TaggedMat3x3 *K22_THISCALL CPhysicsOde_GetRigidBodyTransformMatrix(
    K22PhysicsBody *self,
    OdeRigidbodyCoreK22TaggedMat3x3 *out_mat)
{
    K22OdeBodyTransformBuf transform_buf;
    const void *body_rot;
    OdeRigidbodyCoreK22TaggedMat3x3 local_mat;

    mw_proc_00583260(&transform_buf);
    mw_proc_00583b90(self->ode_body, &transform_buf.quat[0]);
    body_rot = mw_proc_00583b10(self->ode_body);
    mw_proc_005838e0(&transform_buf, body_rot);

    local_mat.mat.m[0][0] = transform_buf.rot_mat.m[0][0];
    local_mat.mat.m[0][1] = transform_buf.rot_mat.m[0][1];
    local_mat.mat.m[0][2] = transform_buf.rot_mat.m[0][2];
    local_mat.mat.m[1][0] = transform_buf.rot_mat.m[1][0];
    local_mat.mat.m[1][1] = transform_buf.rot_mat.m[1][1];
    local_mat.mat.m[1][2] = transform_buf.rot_mat.m[1][2];
    local_mat.mat.m[2][0] = transform_buf.rot_mat.m[2][0];
    local_mat.mat.m[2][1] = transform_buf.rot_mat.m[2][1];
    local_mat.mat.m[2][2] = transform_buf.rot_mat.m[2][2];
    local_mat.is_dirty = 0U;
    local_mat.pad_0x25[0] = 0U;
    local_mat.pad_0x25[1] = 0U;
    local_mat.pad_0x25[2] = 0U;

    *out_mat = local_mat;
    return out_mat;
}

/* Configures ODE world auto-disable thresholds and propagates settings to active rigid bodies. */
void CPhysicsOde_SetWorldPhysicsParameters(f32 lin_thresh, f32 ang_thresh, f32 idle_steps, f32 idle_time)
{
    void *ode_world = (void *)(uintptr_t)g_phys_state_27;
    u32 auto_disable;
    s32 body_count;
    s32 i;

    mw_proc_005842a0(ode_world, ang_thresh);
    mw_proc_00584290(ode_world, lin_thresh);
    mw_proc_005842b0(ode_world, (s32)idle_steps);
    mw_proc_005842c0(ode_world, idle_time);

    if (lin_thresh > K22_PHYS_PARAM_AUTO_DISABLE_LIMIT ||
        ang_thresh > K22_PHYS_PARAM_AUTO_DISABLE_LIMIT ||
        idle_time > K22_PHYS_PARAM_AUTO_DISABLE_LIMIT) {
        auto_disable = 0U;
    } else {
        auto_disable = 1U;
    }
    mw_proc_005842d0(ode_world, auto_disable);

    body_count = get_rigid_body_vector_count();
    for (i = 0; i < body_count; ++i) {
        K22PhysicsBody *body = get_rigid_body_vector_begin()[i];
        if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_RIGID) {
            void *ode_body = body->lpVtbl->get_ode_body(body);
            mw_proc_00584b70(ode_body);
        }
    }
}

/* Computes world-space entity origin from the geom center-of-mass and rotation matrix. */
void K22_THISCALL CPhysicsOde_PhysicsComputeLocalBodyVelocity(K22PhysicsGeom *self, K22Vec3f *out_vel)
{
    OdeRigidbodyCoreK22TaggedMat3x3 rot_mat;
    const K22Vec3f *com_offset;
    K22Vec3f neg_com;
    K22Vec3f rotated_offset;
    K22Vec3f geom_pos;

    self->lpVtbl->get_rotation_matrix(self, &rot_mat);
    com_offset = self->lpVtbl->get_center_of_mass(self);
    neg_com.x = -com_offset->x;
    neg_com.y = -com_offset->y;
    neg_com.z = -com_offset->z;

    rotated_offset.z = rot_mat.mat.m[2][0] * neg_com.x +
                       rot_mat.mat.m[2][1] * neg_com.y +
                       rot_mat.mat.m[2][2] * neg_com.z;
    rotated_offset.y = rot_mat.mat.m[1][0] * neg_com.x +
                       rot_mat.mat.m[1][1] * neg_com.y +
                       rot_mat.mat.m[1][2] * neg_com.z;
    rotated_offset.x = rot_mat.mat.m[0][0] * neg_com.x +
                       rot_mat.mat.m[0][1] * neg_com.y +
                       rot_mat.mat.m[0][2] * neg_com.z;

    self->lpVtbl->get_position(self, &geom_pos);
    out_vel->x = rotated_offset.x + geom_pos.x;
    out_vel->y = geom_pos.y + rotated_offset.y;
    out_vel->z = geom_pos.z + rotated_offset.z;
}

/* Zeros linear or angular velocity when squared speed exceeds the body's configured limit. */
void K22_THISCALL CPhysicsOde_ClampPhysicsBodyMaxVelocities(K22PhysicsBody *self)
{
    f32 max_lin_speed = self->lpVtbl->get_max_linear_speed(self);
    f32 max_lin_sq = max_lin_speed * self->lpVtbl->get_max_linear_speed(self);
    K22Vec3f lin_vel;
    f32 lin_sq;
    const K22Vec3f *ang_vel_ptr;
    K22Vec3f ang_vel;
    f32 ang_sq;
    f32 max_ang_speed;
    f32 max_ang_sq;
    K22Vec3f zero_vec;

    self->lpVtbl->get_linear_vel(self, &lin_vel);
    lin_sq = lin_vel.x * lin_vel.x + lin_vel.y * lin_vel.y + lin_vel.z * lin_vel.z;
    if (lin_sq > max_lin_sq) {
        zero_vec.x = 0.0f;
        zero_vec.y = 0.0f;
        zero_vec.z = 0.0f;
        self->lpVtbl->set_linear_vel(self, &zero_vec);
    }

    ang_vel_ptr = mw_proc_00583b30(self->ode_body);
    ang_vel = *ang_vel_ptr;
    ang_sq = ang_vel.x * ang_vel.x + ang_vel.y * ang_vel.y + ang_vel.z * ang_vel.z;
    max_ang_speed = self->lpVtbl->get_max_angular_speed(self);
    max_ang_sq = max_ang_speed * self->lpVtbl->get_max_angular_speed(self);
    if (ang_sq > max_ang_sq) {
        zero_vec.x = 0.0f;
        zero_vec.y = 0.0f;
        zero_vec.z = 0.0f;
        self->lpVtbl->set_angular_vel(self, &zero_vec);
    }
}

/* Looks up the collider record associated with this physics body's entity ID. */
void *K22_THISCALL CPhysicsOde_LookupRigidBodyByContextId(void *self_ptr)
{
    K22PhysicsBody *self = (K22PhysicsBody *)self_ptr;

    return CPhysicsOde_FindColliderByEntityId(self->entity_id);
}

/* Scalar deleting destructor for collider geometry wrapper objects. */
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_PhysicsBody(K22PhysicsGeom *self, u32 delete_flags)
{
    CPhysicsOde_PhysicsBodyDestructor(self);
    if ((delete_flags & K22_PHYS_SCALAR_DTOR_FREE_BIT) != 0U) {
        free(self);
    }
    return self;
}

/* Sets ODE world gravity and notifies all registered physics bodies to wake up. */
void CPhysicsOde_SetWorldGravity(const K22Vec3f *gravity)
{
    memcpy(&g_phys_state_37, &gravity->x, sizeof(f32));
    memcpy(&g_phys_state_38, &gravity->y, sizeof(f32));
    memcpy(&g_phys_state_39, &gravity->z, sizeof(f32));
    mw_proc_00584210((void *)(uintptr_t)g_phys_state_27, gravity->x, gravity->y, gravity->z);
    CPhysicsOde_NotifyRigidBodiesGravityChanged(1U);
}

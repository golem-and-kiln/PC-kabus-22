/* ODE rigid body simulation loop, damping, penetration restitution, transforms, and world lifecycle. */

#include "physics/ode_rigidbody_ops.h"
#include <math.h>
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
    CPhysicsOde_DispatchRigidBodyAction54,
    NULL
};

static f32 read_phys_f32(u32 raw_bits)
{
    f32 result = 0.0f;

    memcpy(&result, &raw_bits, sizeof(result));
    return result;
}

static void write_phys_f32(u32 *dst_bits, f32 value)
{
    memcpy(dst_bits, &value, sizeof(value));
}

static s32 get_rigid_body_count(void)
{
    if (g_phys_state_42 == 0U) {
        return 0;
    }
    return (s32)((s32)(g_phys_state_43 - g_phys_state_42) >> 2);
}

static K22PhysicsBody **get_rigid_body_begin(void)
{
    return (K22PhysicsBody **)(uintptr_t)g_phys_state_42;
}

static K22PhysicsBody **get_rigid_body_end(void)
{
    return (K22PhysicsBody **)(uintptr_t)g_phys_state_43;
}

static K22PhysicsGeom *select_collider_geom(const OdeRigidbodyCoreK22OdeCollider *collider)
{
    return (collider->use_primary == 0U) ? collider->secondary_geom : collider->primary_geom;
}

static AcknexTypesENTITY *ensure_collider_entity(OdeRigidbodyCoreK22OdeCollider *collider)
{
    if (collider->entity == NULL) {
        collider->entity = CWorldEntityMgr_ResolveEntityHandle(collider->entity_handle);
    }
    return collider->entity;
}

/* Transforms a world-space impulse into rigid-body local coordinates and applies it over delta_time. */
void K22_THISCALL CPhysicsOde_ApplyImpulseToRigidBody(K22PhysicsBody *self, const K22Vec3f *impulse, f32 delta_time)
{
    f32 step_dt = delta_time;
    f32 denom;
    K22Vec3f scaled_impulse;
    OdeRigidbodyCoreK22TaggedMat3x3 rot_mat;
    K22Vec3f local_impulse;

    if (step_dt < 0.0f) {
        step_dt = ((f32)(*g_ack_time) / ACKNEX_FIXED_SCALE_F) / K22_PHYS_IMPULSE_TIME_DIV;
    }
    if (step_dt != 0.0f) {
        denom = step_dt * K22_PHYS_IMPULSE_MS_SCALE;
        scaled_impulse.x = impulse->x / denom;
        scaled_impulse.y = impulse->y / denom;
        scaled_impulse.z = impulse->z / denom;
        CPhysicsOde_GetRigidBodyTransformMatrix(self, &rot_mat);
        Acknex_Matrix3x3TransformVector(&local_impulse, &rot_mat.mat, &scaled_impulse);
        self->lpVtbl->apply_scaled_force(self, &local_impulse);
    }
}

/* Synchronizes the ODE geometry transform from the bound entity's position and Euler angles. */
void K22_THISCALL CPhysicsOde_SyncOdeBodyTransformFromEntity(K22PhysicsGeom *self, u32 unused_a, u32 unused_b)
{
    AcknexTypesENTITY *entity;
    K22Vec3f entity_pos;
    f32 pan_deg;
    f32 tilt_deg;
    f32 roll_deg;
    K22TaggedMat4x4 rot_mat;
    const K22Vec3f *com_offset;
    K22Vec3f world_center;

    (void)unused_a;
    (void)unused_b;

    entity = self->lpVtbl->get_entity(self);
    entity_pos.x = (f32)entity->x / ACKNEX_FIXED_SCALE_F;
    entity = self->lpVtbl->get_entity(self);
    entity_pos.y = (f32)entity->y / ACKNEX_FIXED_SCALE_F;
    entity = self->lpVtbl->get_entity(self);
    entity_pos.z = (f32)entity->z / ACKNEX_FIXED_SCALE_F;
    entity = self->lpVtbl->get_entity(self);
    pan_deg = (f32)entity->pan / ACKNEX_FIXED_SCALE_F;
    entity = self->lpVtbl->get_entity(self);
    tilt_deg = (f32)entity->tilt / ACKNEX_FIXED_SCALE_F;
    entity = self->lpVtbl->get_entity(self);
    roll_deg = (f32)entity->roll / ACKNEX_FIXED_SCALE_F;

    rot_mat.is_dirty = 0U;
    CMath_EulerAnglesToOdeMatrix3((K22Mat4x3 *)&rot_mat.mat, pan_deg, tilt_deg, roll_deg);
    rot_mat.mat.m[0][3] = 0.0f;
    rot_mat.mat.m[1][3] = 0.0f;
    rot_mat.mat.m[2][3] = 0.0f;
    rot_mat.mat.m[3][0] = 0.0f;
    rot_mat.mat.m[3][1] = 0.0f;
    rot_mat.mat.m[3][2] = 0.0f;
    rot_mat.mat.m[3][3] = 1.0f;

    com_offset = self->lpVtbl->get_center_of_mass(self);
    self->lpVtbl->project_vector_with_offset(self, &world_center, com_offset, &entity_pos, &rot_mat);
    self->lpVtbl->update_transforms(self, &rot_mat, &world_center);
}

/* Queries the world-space position of the rigid body's active geometry wrapper. */
K22Vec3f *K22_THISCALL CPhysicsOde_DispatchRigidBodyAction1C(K22PhysicsBody *self, K22Vec3f *out_pos)
{
    const OdeRigidbodyCoreK22OdeCollider *collider = (const OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(self);
    K22PhysicsGeom *geom = select_collider_geom(collider);

    geom->lpVtbl->get_position(geom, out_pos);
    return out_pos;
}

/* Constructs a rigid body proxy, binds its entity ID, and creates its ODE body and geom. */
K22PhysicsBody *K22_THISCALL CPhysicsOde_ConstructPhysicsRigidBodyObject(
    K22PhysicsBody *self,
    const OdeRigidbodyCoreK22OdeCollider *collider)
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
    self->ode_body = NULL;
    self->inertia_buf = NULL;
    self->inertia_end = 0U;
    self->inertia_cap = 0U;
    self->entity_id = (collider != NULL) ? collider->entity_id : 0U;
    CPhysicsOde_CreateOdeBodyAndAttachGeom(self);
    return self;
}

/* Resolves the entity handle, resets velocities, sets mass/hull and damping, and syncs collider. */
u8 K22_THISCALL CPhysicsOde_BindEntityAndInitPhysicsBodyState(
    K22PhysicsBody *self,
    f32 mass,
    f32 damping,
    u32 hull_type)
{
    OdeRigidbodyCoreK22OdeCollider *collider = CPhysicsOde_FindColliderByEntityId(self->entity_id);
    K22Vec3f zero_vel;

    if (ensure_collider_entity(collider) == NULL) {
        return 0U;
    }

    zero_vel.x = 0.0f;
    zero_vel.y = 0.0f;
    zero_vel.z = 0.0f;
    self->lpVtbl->set_linear_vel(self, &zero_vel);

    zero_vel.x = 0.0f;
    zero_vel.y = 0.0f;
    zero_vel.z = 0.0f;
    self->lpVtbl->set_angular_vel(self, &zero_vel);

    self->lpVtbl->set_mass_and_hull(self, mass, hull_type);
    self->lpVtbl->set_damping(self, damping, damping);
    self->lpVtbl->sync_after_init(self);
    return 1U;
}

/* Empties contact joints, syncs joints, restitutes/clamps active rigid bodies, and updates proxies. */
void CPhysicsOde_ResolveDynamicBodyPenetrations(f32 delta_time)
{
    K22PhysicsBody **cursor;

    mw_proc_00583ff0((void *)(uintptr_t)g_phys_state_29);
    CPhysicsOde_SyncAllPhysicsJoints();

    cursor = get_rigid_body_begin();
    while (cursor != get_rigid_body_end()) {
        K22PhysicsBody *body = *cursor;
        if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_RIGID) {
            void *ode_body = body->lpVtbl->get_ode_body(body);
            if (mw_proc_00583e00(ode_body) != 0) {
                CPhysicsOde_RestitutePenetratingRigidBody(body, delta_time);
                CPhysicsOde_ClampPhysicsBodyMaxVelocities(body);
                if (CPhysicsOde_ClampPhysicsBodyWithinWorldBounds(body, 1U) == 0U) {
                    const OdeRigidbodyCoreK22OdeCollider *collider =
                        (const OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
                    K22PhysicsGeom *geom = select_collider_geom(collider);
                    geom->lpVtbl->set_position(geom, &body->prev_pos);
                    CPhysicsOde_ClampPhysicsBodyWithinWorldBounds(body, 0U);
                }
            }
            CPhysicsOde_SyncProxyColliderTransform(
                (OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body));
        }
        cursor += 1;
    }
}

/* Unregisters an entity's rigid body, detaches joints and collider bindings, and deletes the proxy. */
void CPhysicsOde_UnregisterEntityRigidBody(K22PhysicsEntity *entity)
{
    K22PhysicsBody **cursor;
    K22PhysicsBody **end;

    CPhysicsOde_RemoveJointsForRigidBody(entity->phys_body_id);
    cursor = get_rigid_body_begin();
    end = get_rigid_body_end();
    if (cursor == end) {
        return;
    }

    while (cursor != end) {
        K22PhysicsBody *body = *cursor;
        if (body->lpVtbl->get_body_id(body) == entity->phys_body_id) {
            u32 tail_count = (u32)(end - (cursor + 1));
            memmove(cursor, cursor + 1, (size_t)tail_count * sizeof(K22PhysicsBody *));
            g_phys_state_43 -= (u32)sizeof(K22PhysicsBody *);
            entity->phys_body_id = 0U;

            if (body->lpVtbl->get_body_kind(body) != K22_PHYS_BODY_KIND_WATER) {
                OdeRigidbodyCoreK22OdeCollider *collider = (OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
                K22PhysicsGeom *geom;
                if (collider == NULL) {
                    return;
                }
                geom = select_collider_geom(collider);
                geom->lpVtbl->attach_to_ode_body(geom, NULL);
                geom = select_collider_geom(collider);
                CCollisionBsp_SyncColliderBodyAndCollisionCategory(geom, NULL);
                CPhysicsOde_SetEntityCollisionShapeType(collider, 0U);
            }
            body->lpVtbl->scalar_dtor(body, K22_PHYS_SCALAR_DTOR_FREE_BIT);
            return;
        }
        cursor += 1;
    }
}

/* Transforms a world-space point into the bound entity's local coordinate frame. */
void K22_THISCALL CPhysicsOde_TransformWorldPointToEntityLocal(
    K22PhysicsGeom *self,
    K22Vec3f *out_local,
    const K22Vec3f *world_pos)
{
    AcknexTypesENTITY *entity_pan = ensure_collider_entity(self->collider);
    f32 pan_deg = (f32)entity_pan->pan / ACKNEX_FIXED_SCALE_F;
    AcknexTypesENTITY *entity_tilt = ensure_collider_entity(self->collider);
    f32 tilt_deg = (f32)entity_tilt->tilt / ACKNEX_FIXED_SCALE_F;
    AcknexTypesENTITY *entity_roll = ensure_collider_entity(self->collider);
    f32 roll_deg = (f32)entity_roll->roll / ACKNEX_FIXED_SCALE_F;
    OdeRigidbodyCoreK22TaggedMat3x3 rot_mat;
    AcknexTypesENTITY *entity_origin;
    f32 origin_x;
    f32 origin_y;
    f32 origin_z;
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;

    rot_mat.is_dirty = 0U;
    CMath_EulerAnglesToMatrix3x3(&rot_mat.mat, pan_deg, tilt_deg, roll_deg);

    entity_origin = ensure_collider_entity(self->collider);
    origin_x = (f32)entity_origin->x / ACKNEX_FIXED_SCALE_F;
    origin_y = (f32)entity_origin->y / ACKNEX_FIXED_SCALE_F;
    origin_z = (f32)entity_origin->z / ACKNEX_FIXED_SCALE_F;

    CMath_Matrix3x3TransposeInPlace(&rot_mat);
    delta_x = world_pos->x - origin_x;
    delta_y = world_pos->y - origin_y;
    delta_z = world_pos->z - origin_z;

    out_local->z = rot_mat.mat.m[2][0] * delta_x +
                   rot_mat.mat.m[2][1] * delta_y +
                   rot_mat.mat.m[2][2] * delta_z;
    out_local->y = rot_mat.mat.m[1][0] * delta_x +
                   rot_mat.mat.m[1][1] * delta_y +
                   rot_mat.mat.m[1][2] * delta_z;
    out_local->x = rot_mat.mat.m[0][0] * delta_x +
                   rot_mat.mat.m[0][1] * delta_y +
                   rot_mat.mat.m[0][2] * delta_z;
}

/* Applies exponential linear and angular damping impulses to active rigid bodies over delta_time. */
void CPhysicsOde_ApplyLinearAndAngularBodyDamping(f32 delta_time)
{
    K22PhysicsBody **cursor = get_rigid_body_begin();

    while (cursor != get_rigid_body_end()) {
        K22PhysicsBody *body = *cursor;
        if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_RIGID &&
            body->lpVtbl->is_active(body) != 0U) {
            K22Vec3f lin_vel;
            f32 lin_sq;
            const K22Vec3f *ang_vel_ptr;
            K22Vec3f ang_vel;
            f32 ang_sq;
            u8 has_lin_damping;
            u8 has_ang_damping;

            body->lpVtbl->get_linear_vel(body, &lin_vel);
            lin_sq = lin_vel.x * lin_vel.x + lin_vel.y * lin_vel.y + lin_vel.z * lin_vel.z;
            ang_vel_ptr = mw_proc_00583b30(body->ode_body);
            ang_vel = *ang_vel_ptr;
            ang_sq = ang_vel.x * ang_vel.x + ang_vel.y * ang_vel.y + ang_vel.z * ang_vel.z;

            has_lin_damping = (lin_sq != 0.0f && body->lpVtbl->get_linear_damping(body) != 0.0f) ? 1U : 0U;
            has_ang_damping = (ang_sq != 0.0f && body->lpVtbl->get_angular_damping(body) != 0.0f) ? 1U : 0U;
            if (has_lin_damping != 0U || has_ang_damping != 0U) {
                if (lin_sq != 0.0f && body->lpVtbl->get_linear_damping(body) != 0.0f) {
                    f32 lin_damp = body->lpVtbl->get_linear_damping(body);
                    f32 lin_scale = (f32)pow((f64)(1.0f / (1.0f - lin_damp)), (f64)(-delta_time)) - 1.0f;
                    K22Vec3f lin_impulse;

                    lin_impulse.x = lin_vel.x * lin_scale;
                    lin_impulse.y = lin_vel.y * lin_scale;
                    lin_impulse.z = lin_vel.z * lin_scale;
                    body->lpVtbl->apply_damped_linear_impulse(body, &lin_impulse, delta_time);
                }
                if (ang_sq != 0.0f && body->lpVtbl->get_angular_damping(body) != 0.0f) {
                    f32 ang_damp = body->lpVtbl->get_angular_damping(body);
                    f32 ang_scale = (f32)pow((f64)(1.0f / (1.0f - ang_damp)), (f64)(-delta_time)) - 1.0f;
                    K22Vec3f ang_impulse;

                    ang_impulse.x = ang_vel.x * ang_scale;
                    ang_impulse.y = ang_vel.y * ang_scale;
                    ang_impulse.z = ang_vel.z * ang_scale;
                    CPhysicsOde_ApplyImpulseToRigidBody(body, &ang_impulse, delta_time);
                }
            }
        }
        cursor += 1;
    }
}

/* Saves body positions/velocities, collides, damps, updates trimesh transforms, and steps ODE worker. */
void CPhysicsOde_StepOdeWorldAndSyncRigidBodies(f32 delta_time)
{
    s32 body_count = get_rigid_body_count();
    K22OdeBodyVelState *saved_states;
    s32 state_index;
    s32 i;
    u32 idx;

    if (g_phys_state_42 == 0U || body_count == 0) {
        return;
    }

    saved_states = (K22OdeBodyVelState *)crt_operator_new((u32)body_count * (u32)sizeof(K22OdeBodyVelState));
    state_index = 0;
    for (i = 0; i < body_count; ++i) {
        K22PhysicsBody *body = get_rigid_body_begin()[i];
        if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_RIGID) {
            const OdeRigidbodyCoreK22OdeCollider *collider = (const OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
            K22PhysicsGeom *geom = select_collider_geom(collider);
            K22Vec3f pos;
            void *ode_body;

            geom->lpVtbl->get_position(geom, &pos);
            body->prev_pos = pos;
            ode_body = body->lpVtbl->get_ode_body(body);
            mw_proc_00584300(ode_body, &saved_states[state_index]);
            state_index += 1;
        }
    }

    CPhysicsOde_DetectPhysicsCollisionsAndBuildContactJoints();
    CPhysicsOde_ApplyLinearAndAngularBodyDamping(delta_time);

    for (idx = 0U; g_phys_state_42 != 0U; ++idx) {
        u32 cur_count = (u32)get_rigid_body_count();
        K22PhysicsBody *body;

        if (idx >= cur_count) {
            break;
        }
        body = get_rigid_body_begin()[idx];
        if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_RIGID) {
            const OdeRigidbodyCoreK22OdeCollider *collider = (const OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
            void *ode_geom = collider->primary_geom->lpVtbl->get_ode_geom(collider->primary_geom);
            const f32 *rot = mw_proc_005850e0(ode_geom);
            const f32 *pos = mw_proc_005850d0(ode_geom);
            f64 last_transform[16];

            last_transform[0] = (f64)rot[0];
            last_transform[4] = (f64)rot[1];
            last_transform[8] = (f64)rot[2];
            last_transform[1] = (f64)rot[4];
            last_transform[5] = (f64)rot[5];
            last_transform[9] = (f64)rot[6];
            last_transform[2] = (f64)rot[8];
            last_transform[6] = (f64)rot[9];
            last_transform[10] = (f64)rot[10];
            last_transform[12] = (f64)pos[0];
            last_transform[13] = (f64)pos[1];
            last_transform[14] = (f64)pos[2];
            last_transform[3] = 0.0;
            last_transform[7] = 0.0;
            last_transform[11] = 0.0;
            last_transform[15] = 1.0;

            mw_proc_0058aa20(mw_proc_0058aaa0(ode_geom), 1, last_transform);
        }
    }

    SetEvent((HANDLE)(uintptr_t)g_phys_state_32);
    WaitForSingleObject((HANDLE)(uintptr_t)g_phys_state_33, INFINITE);
    if ((u8)g_phys_state_36 != 0U) {
        g_phys_state_36 = 0U;
    }

    state_index = 0;
    for (idx = 0U; g_phys_state_42 != 0U; ++idx) {
        u32 cur_count = (u32)get_rigid_body_count();
        K22PhysicsBody *body;

        if (idx >= cur_count) {
            break;
        }
        body = get_rigid_body_begin()[idx];
        if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_RIGID) {
            void *ode_body = body->lpVtbl->get_ode_body(body);
            mw_proc_00584340(ode_body, &saved_states[state_index]);
            state_index += 1;
        }
    }

    free(saved_states);
}

/* Reserves capacity in a 32-bit pointer/dword std::vector, copying existing elements on growth. */
void K22_THISCALL CPhysicsOde_ReserveRigidBodyVectorCapacity(K22PtrVector *self, u32 new_cap)
{
    u32 cur_cap;

    if (new_cap > K22_PHYS_PTR_VEC_MAX_LEN) {
        CPhysicsOde_ThrowContactVectorLengthError();
    }

    if (self->begin == NULL) {
        cur_cap = 0U;
    } else {
        cur_cap = (u32)(self->cap_end - self->begin);
    }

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

/* Resizes a 32-bit pointer/dword std::vector up or down using fill_val for new slots. */
void K22_THISCALL CPhysicsOde_ResizeRigidBodyVector(K22PtrVector *self, u32 new_size, u32 fill_val)
{
    u32 *begin = self->begin;
    u32 cur_size = (begin == NULL) ? 0U : (u32)(self->end - begin);

    if (cur_size < new_size) {
        CPhysicsOde_InsertContactClusterVectorRange(self, self->end, new_size - cur_size, &fill_val);
        return;
    }

    if (begin != NULL && new_size < cur_size) {
        u32 *erase_pos = begin + new_size;
        if (erase_pos != self->end) {
            u32 tail_count = 0U;
            self->end = (u32 *)memmove(erase_pos, self->end, (size_t)tail_count * sizeof(u32));
        }
    }
}

/* Stops the ODE worker thread and tears down all rigid bodies, joints, spaces, and BSP colliders. */
void CPhysicsOde_ShutdownPhysicsWorld(void)
{
    K22PhysicsBody **cursor;
    K22PhysicsBody **end;
    K22Vertex44 zero_vertex;

    if (g_phys_state_30 != 0U) {
        SetEvent((HANDLE)(uintptr_t)g_phys_state_31);
        WaitForSingleObject((HANDLE)(uintptr_t)g_phys_state_30, INFINITE);
        if (g_phys_state_30 != 0U) {
            CloseHandle((HANDLE)(uintptr_t)g_phys_state_30);
            g_phys_state_30 = 0U;
        }
    }
    if (g_phys_state_31 != 0U) {
        CloseHandle((HANDLE)(uintptr_t)g_phys_state_31);
        g_phys_state_31 = 0U;
    }
    if (g_phys_state_32 != 0U) {
        CloseHandle((HANDLE)(uintptr_t)g_phys_state_32);
        g_phys_state_32 = 0U;
    }
    if (g_phys_state_33 != 0U) {
        CloseHandle((HANDLE)(uintptr_t)g_phys_state_33);
        g_phys_state_33 = 0U;
    }

    CPhysicsOde_FreeFirstAllocatedBuffer(
        (void **)(uintptr_t)g_phys_state_45,
        (void **)(uintptr_t)g_phys_state_46,
        0U);
    CPhysicsOde_ResizeRigidBodyVector(
        (K22PtrVector *)&g_physics_and_asset_mgr.contact_clusters_first,
        0U,
        0U);

    cursor = get_rigid_body_begin();
    end = get_rigid_body_end();
    while (cursor != end) {
        K22PhysicsBody *body = *cursor;
        if (body != NULL) {
            body->lpVtbl->scalar_dtor(body, K22_PHYS_SCALAR_DTOR_FREE_BIT);
        }
        cursor += 1;
    }
    CPhysicsOde_ResizeRigidBodyVector(
        (K22PtrVector *)&g_physics_and_asset_mgr.rigid_bodies_first,
        0U,
        0U);

    memset(&zero_vertex, 0, sizeof(zero_vertex));
    CPhysicsOde_ResizeVertex44Vector((void *)&g_phys_state_40, 0U, zero_vertex);
    Acknex_PhSelectgroupImpl(0U);
    CPhysicsOde_ComputeDefaultPolyhedronMassProps();
    CPhysicsOde_DestroyAllPhysicsJoints();

    if (g_phys_state_29 != 0U) {
        mw_proc_00584d80((void *)(uintptr_t)g_phys_state_29);
    }
    g_phys_state_29 = 0U;
    if (g_phys_state_28 != 0U) {
        mw_proc_00585030((void *)(uintptr_t)g_phys_state_28);
    }
    g_phys_state_28 = 0U;
    if (g_phys_state_27 != 0U) {
        mw_proc_00584190((void *)(uintptr_t)g_phys_state_27);
    }
    g_phys_state_27 = 0U;

    CCollisionBsp_ReleaseGlobalBspColliders();
    CPhysicsOde_ShutdownPhysicsCollisionSystem();
}

/* Advances fixed-timestep physics and alternating-substep 2D water ripple simulations. */
void CPhysicsOde_TickPhysicsAndWaterSimulation(f32 delta_time)
{
    var ph_fps_max = *(const var *)(uintptr_t)g_phys_state_7;
    f32 accum;
    f32 fixed_dt;
    s32 step_count;
    u32 idx;

    if (ph_fps_max == 0) {
        return;
    }

    crt_controlfp(0U, K22_PHYS_FPU_MCW_PC);
    accum = read_phys_f32(g_phys_state_48) + delta_time;
    write_phys_f32(&g_phys_state_48, accum);
    step_count = 0;
    fixed_dt = 1.0f / ((f32)(*(const var *)(uintptr_t)g_phys_state_7) / ACKNEX_FIXED_SCALE_F);

    if (fixed_dt <= accum) {
        do {
            if ((step_count % 2) == 0) {
                for (idx = 0U; g_phys_state_42 != 0U; ++idx) {
                    u32 cur_count = (u32)get_rigid_body_count();
                    K22PhysicsBody *body;

                    if (idx >= cur_count) {
                        break;
                    }
                    body = get_rigid_body_begin()[idx];
                    if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_WATER &&
                        body->lpVtbl->is_active(body) != 0U) {
                        CWaterSim_Step2DWaterRippleHeightfield(body, fixed_dt);
                    }
                }
            }
            step_count += 1;
            g_phys_state_35 = 0U;
            write_phys_f32(&g_phys_state_34, fixed_dt);
            CPhysicsOde_StepOdeWorldAndSyncRigidBodies(fixed_dt);
            CPhysicsOde_ResolveDynamicBodyPenetrations(fixed_dt);
            accum = read_phys_f32(g_phys_state_48) - fixed_dt;
            write_phys_f32(&g_phys_state_48, accum);
            *g_ack_ph_num_contacts = (var)(g_phys_state_35 << ACK_FIXED_SHIFT);
        } while (fixed_dt <= accum);

        if (step_count != 0) {
            for (idx = 0U; g_phys_state_42 != 0U; ++idx) {
                u32 cur_count = (u32)get_rigid_body_count();
                K22PhysicsBody *body;

                if (idx >= cur_count) {
                    break;
                }
                body = get_rigid_body_begin()[idx];
                if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_RIGID) {
                    K22OdeBodyVelState zero_vel;
                    void *ode_body = body->lpVtbl->get_ode_body(body);

                    memset(&zero_vel, 0, sizeof(zero_vel));
                    mw_proc_00584340(ode_body, &zero_vel);
                }
            }
        }
    }
}

/* Clamps out-of-bounds bodies or sweeps fast-moving rigid bodies to prevent tunneling. */
void CPhysicsOde_RestitutePenetratingRigidBody(K22PhysicsBody *body, f32 delta_time)
{
    K22Aabb world_bbox;
    const OdeRigidbodyCoreK22OdeCollider *collider;
    K22PhysicsGeom *geom;
    K22Vec3f cur_pos;
    f32 radius;
    f32 check_dist;
    f32 check_dist_sq;
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;
    f32 move_sq;

    (void)delta_time;

    world_bbox.min.x = K22_PHYS_WORLD_BBOX_INIT_POS;
    world_bbox.min.y = K22_PHYS_WORLD_BBOX_INIT_POS;
    world_bbox.min.z = K22_PHYS_WORLD_BBOX_INIT_POS;
    world_bbox.max.x = K22_PHYS_WORLD_BBOX_INIT_NEG;
    world_bbox.max.y = K22_PHYS_WORLD_BBOX_INIT_NEG;
    world_bbox.max.z = K22_PHYS_WORLD_BBOX_INIT_NEG;
    CCollisionBsp_GetWorldBspBoundingBox(&world_bbox);

    collider = (const OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
    geom = select_collider_geom(collider);
    geom->lpVtbl->get_position(geom, &cur_pos);

    collider = (const OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
    geom = select_collider_geom(collider);
    radius = geom->lpVtbl->get_bounding_radius(geom);

    if (!isfinite((f64)cur_pos.x) || !isfinite((f64)cur_pos.y) || !isfinite((f64)cur_pos.z) ||
        cur_pos.x < world_bbox.min.x - radius || cur_pos.x > world_bbox.max.x + radius ||
        cur_pos.y < world_bbox.min.y - radius || cur_pos.y > world_bbox.max.y + radius ||
        cur_pos.z < world_bbox.min.z - radius || cur_pos.z > world_bbox.max.z + radius) {
        K22Vec3f zero_vel;

        zero_vel.x = 0.0f;
        zero_vel.y = 0.0f;
        zero_vel.z = 0.0f;
        body->lpVtbl->set_linear_vel(body, &zero_vel);

        zero_vel.x = 0.0f;
        zero_vel.y = 0.0f;
        zero_vel.z = 0.0f;
        body->lpVtbl->set_angular_vel(body, &zero_vel);

        collider = (const OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
        geom = select_collider_geom(collider);
        geom->lpVtbl->set_position(geom, &body->prev_pos);
        return;
    }

    check_dist = (f32)(*g_ack_ph_check_distance) / ACKNEX_FIXED_SCALE_F;
    check_dist_sq = check_dist * check_dist;
    delta_x = cur_pos.x - body->prev_pos.x;
    delta_y = cur_pos.y - body->prev_pos.y;
    delta_z = cur_pos.z - body->prev_pos.z;
    move_sq = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;

    if (move_sq > check_dist_sq) {
        OdeRigidbodyOpsK22CTraceQuery trace_query;
        OdeRigidbodyCoreK22OdeCollider *trace_collider;
        f32 hit_dist;
        f32 step_dist;
        K22Vec3f new_pos;

        trace_query.trace_flags_00 = 0U;
        trace_query.hit_collider = NULL;
        trace_query.hit_entity_handle_08 = 0U;
        trace_query.hit_byte_0c = 0U;
        trace_query.trace_dist_init = K22_PHYS_TRACE_INIT_DIST;
        trace_query.box_extents.x = K22_PHYS_TRACE_BOX_XZ;
        trace_query.box_extents.y = K22_PHYS_TRACE_BOX_Y;
        trace_query.box_extents.z = K22_PHYS_TRACE_BOX_XZ;
        trace_query.move_step_enabled = 0U;
        trace_query.use_cached_pvs = 0U;
        trace_query.state_b4 = 0U;
        trace_query.extra_pass_disabled = 0U;
        trace_query.start_pos = body->prev_pos;
        trace_query.end_pos = cur_pos;

        trace_collider = (OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
        trace_query.ignore_entity = ensure_collider_entity(trace_collider);
        trace_query.trace_mode_flags = K22_PHYS_TRACE_QUERY_FLAGS;
        CCollisionBsp_InitCTraceQueryFlagsAndBounds(&trace_query);
        trace_query.collision_group = body->lpVtbl->get_collision_group(body);

        hit_dist = CCollisionBsp_ExecuteNewCTraceCollisionQuery(&trace_query);
        if (trace_query.has_hit != 0U) {
            if (body->lpVtbl->get_collision_group(body) != 1U && trace_query.hit_collider != NULL) {
                K22PhysicsGeom *hit_geom = select_collider_geom(trace_query.hit_collider);
                if (hit_geom != NULL) {
                    K22PhysicsBody *hit_body = CPhysicsOde_GetScriptTargetByVtbl2C(hit_geom);
                    if (hit_body != NULL) {
                        u32 self_group = body->lpVtbl->get_collision_group(body);
                        u32 hit_group = hit_body->lpVtbl->get_collision_group(hit_body);
                        if (self_group == hit_group) {
                            return;
                        }
                    }
                }
            }

            step_dist = hit_dist - radius;
            new_pos.x = trace_query.start_pos.x + trace_query.hit_dir.x * step_dist;
            new_pos.y = trace_query.start_pos.y + trace_query.hit_dir.y * step_dist;
            new_pos.z = trace_query.start_pos.z + trace_query.hit_dir.z * step_dist;
            if (step_dist != 0.0f) {
                collider = (const OdeRigidbodyCoreK22OdeCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
                geom = select_collider_geom(collider);
                geom->lpVtbl->set_position(geom, &new_pos);
            }
        }
    }
}

/* Queries the geom's center-of-mass offset and computes or fetches cached mesh inertia. */
void K22_THISCALL CPhysicsOde_DispatchRigidBodyAction54(
    K22PhysicsBody *self,
    void *out_mass,
    void *out_inertia)
{
    const OdeRigidbodyCoreK22OdeCollider *collider = CPhysicsOde_FindColliderByEntityId(self->entity_id);
    K22PhysicsGeom *geom = select_collider_geom(collider);
    const K22Vec3f *com_offset = geom->lpVtbl->get_center_of_mass(geom);

    CPhysicsOde_GetOrComputeMeshInertia(self, out_mass, com_offset, out_inertia);
}

/* Creates ODE world/space/joint group, spawns worker thread, initializes colliders and BSP meshes. */
u8 CPhysicsOde_InitializePhysicsWorld(void)
{
    u32 thread_id = 0U;

    if (CPhysicsOde_ReturnTrueStub() == 0U) {
        return 0U;
    }

    g_phys_state_27 = (u32)(uintptr_t)mw_proc_00584120();
    g_phys_state_28 = (u32)(uintptr_t)mw_proc_0058c1b0(NULL);
    mw_proc_0058b6e0((void *)(uintptr_t)g_phys_state_28, 2, 8);
    g_phys_state_29 = (u32)(uintptr_t)mw_proc_00584bc0(0);

    if (g_phys_state_27 != 0U && g_phys_state_28 != 0U && g_phys_state_29 != 0U) {
        mw_proc_00584230((void *)(uintptr_t)g_phys_state_27, K22_PHYS_DEFAULT_ERP);
        mw_proc_00584240((void *)(uintptr_t)g_phys_state_27, K22_PHYS_DEFAULT_CFM);

        g_phys_state_31 = (u32)(uintptr_t)CreateEventA(NULL, FALSE, FALSE, NULL);
        g_phys_state_32 = (u32)(uintptr_t)CreateEventA(NULL, FALSE, FALSE, NULL);
        g_phys_state_33 = (u32)(uintptr_t)CreateEventA(NULL, FALSE, FALSE, NULL);
        g_phys_state_30 = (u32)(uintptr_t)crt_proc_005bb0e3(
            NULL,
            0U,
            CPhysicsOde_PhysicsThreadWorkerProc,
            NULL,
            0U,
            &thread_id);

        CPhysicsOde_ResetGlobalTraceHitState();
        CPhysicsOde_ReserveRigidBodyVectorCapacity(
            (K22PtrVector *)&g_physics_and_asset_mgr.rigid_bodies_first,
            K22_PHYS_INITIAL_BODY_CAP);
        CPhysicsOde_PushDefaultVertex44((void *)&g_phys_state_40, K22_PHYS_INITIAL_VERTEX44_CAP);
        CPhysicsOde_InitializePhysicsCollisionSystem();
        Acknex_PhSelectgroupImpl(K22_PHYS_ALL_GROUPS_MASK);
        CPhysicsOde_SetWorldGravity((const K22Vec3f *)&g_phys_state_37);
        CCollisionBsp_BuildBspWorldCollisionMeshes((void *)(uintptr_t)g_level_render_ready);
        CPhysicsOde_SetWorldPhysicsParameters(
            K22_PHYS_STEP_INIT_ERP,
            K22_PHYS_STEP_INIT_ANG_THRESH,
            K22_PHYS_STEP_INIT_IDLE_STEPS,
            K22_PHYS_STEP_INIT_IDLE_TIME);
        return 1U;
    }

    CPhysicsOde_ShutdownPhysicsWorld();
    return 0U;
}

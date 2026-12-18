/* C-Script ODE physics API wrappers for rigid-body forces and joint constraint parameters. */

#include "physics/ode_script_api.h"

static void fixed_vec_to_float(const s32 *fixed_vec, K22Vec3f *out_vec)
{
    if (fixed_vec == NULL) {
        out_vec->x = 0.0f;
        out_vec->y = 0.0f;
        out_vec->z = 0.0f;
        return;
    }

    out_vec->x = (f32)fixed_vec[0] / ACKNEX_FIXED_SCALE_F;
    out_vec->y = (f32)fixed_vec[1] / ACKNEX_FIXED_SCALE_F;
    out_vec->z = (f32)fixed_vec[2] / ACKNEX_FIXED_SCALE_F;
}

/* Reads the world-space anchor position of an ODE joint constraint into a fixed-point VECTOR. */
u8 AcknexApi_PhconGetposition(u32 con_id, u32 *out_vec)
{
    K22Vec3f world_pos;
    u8 status;

    if (out_vec == NULL) {
        return 0U;
    }

    world_pos.x = 0.0f;
    world_pos.y = 0.0f;
    world_pos.z = 0.0f;
    status = CPhysicsOde_GetJointPositionById(con_id, &world_pos);
    out_vec[0] = (u32)(s32)(world_pos.x * ACKNEX_FIXED_SCALE_F);
    out_vec[1] = (u32)(s32)(world_pos.y * ACKNEX_FIXED_SCALE_F);
    out_vec[2] = (u32)(s32)(world_pos.z * ACKNEX_FIXED_SCALE_F);
    return status;
}

/* Applies a central force vector to an entity's physics body and wakes it. */
u32 AcknexApi_PhentAddcentralforce(s32 ent_handle, s32 *force_vec)
{
    const K22OdePhysEntity *entity = (const K22OdePhysEntity *)(uintptr_t)ent_handle;
    K22Vec3f force_f;
    K22OdePhysBodyObj *body;

    if (entity == NULL || entity->phys_body_id == 0U || force_vec == NULL) {
        return 0U;
    }

    fixed_vec_to_float(force_vec, &force_f);
    body = CPhysicsOde_LookupRigidBodyProxyByEntity(entity->phys_body_id);
    body->lpVtbl->add_central_force(body, &force_f);
    body = CPhysicsOde_LookupRigidBodyProxyByEntity(entity->phys_body_id);
    body->lpVtbl->set_active(body, 1U);
    return (u32)ACK_VAR_FROM_INT(1);
}

/* Applies a world-space force at a world-space point on an entity's physics body. */
u32 AcknexApi_PhentAddforceglobal(s32 ent_handle, s32 *force_vec, s32 *pos_vec)
{
    const K22OdePhysEntity *entity = (const K22OdePhysEntity *)(uintptr_t)ent_handle;
    K22Vec3f force_f;
    K22Vec3f pos_f;
    K22OdePhysBodyObj *body;

    if (entity == NULL || entity->phys_body_id == 0U || force_vec == NULL || pos_vec == NULL) {
        return 0U;
    }

    fixed_vec_to_float(force_vec, &force_f);
    fixed_vec_to_float(pos_vec, &pos_f);
    body = CPhysicsOde_LookupRigidBodyProxyByEntity(entity->phys_body_id);
    body->lpVtbl->add_force_global(body, &force_f, &pos_f);
    body = CPhysicsOde_LookupRigidBodyProxyByEntity(entity->phys_body_id);
    body->lpVtbl->set_active(body, 1U);
    return (u32)ACK_VAR_FROM_INT(1);
}

/* Applies a body-local force at a body-local point on an entity's physics body. */
u32 AcknexApi_PhentAddforcelocal(s32 ent_handle, s32 *force_vec, s32 *pos_vec)
{
    const K22OdePhysEntity *entity = (const K22OdePhysEntity *)(uintptr_t)ent_handle;
    K22Vec3f force_f;
    K22Vec3f pos_f;
    K22OdePhysBodyObj *body;

    if (entity == NULL || entity->phys_body_id == 0U || force_vec == NULL || pos_vec == NULL) {
        return 0U;
    }

    fixed_vec_to_float(force_vec, &force_f);
    fixed_vec_to_float(pos_vec, &pos_f);
    body = CPhysicsOde_LookupRigidBodyProxyByEntity(entity->phys_body_id);
    body->lpVtbl->add_force_local(body, &force_f, &pos_f);
    body = CPhysicsOde_LookupRigidBodyProxyByEntity(entity->phys_body_id);
    body->lpVtbl->set_active(body, 1U);
    return (u32)ACK_VAR_FROM_INT(1);
}

/* Configures primary anchor/axis parameter vectors on an ODE joint constraint. */
u8 AcknexApi_PhconSetparams1(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c)
{
    K22Vec3f param_a;
    K22Vec3f param_b;
    K22Vec3f param_c;

    fixed_vec_to_float(vec_a, &param_a);
    fixed_vec_to_float(vec_b, &param_b);
    fixed_vec_to_float(vec_c, &param_c);
    return CPhysicsOde_ApplyJointParams1ByHandle(con_id, &param_a, &param_b, &param_c);
}

/* Configures secondary limit/stop parameter vectors on an ODE joint constraint. */
u8 AcknexApi_PhconSetparams2(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c)
{
    K22Vec3f param_a;
    K22Vec3f param_b;
    K22Vec3f param_c;

    fixed_vec_to_float(vec_a, &param_a);
    fixed_vec_to_float(vec_b, &param_b);
    fixed_vec_to_float(vec_c, &param_c);
    return CPhysicsOde_ApplyJointParams2ByHandle(con_id, &param_a, &param_b, &param_c);
}

/* Configures motor velocity/force parameter vectors on an ODE joint constraint. */
u8 AcknexApi_PhconSetmotor(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c)
{
    K22Vec3f param_a;
    K22Vec3f param_b;
    K22Vec3f param_c;

    fixed_vec_to_float(vec_a, &param_a);
    fixed_vec_to_float(vec_b, &param_b);
    fixed_vec_to_float(vec_c, &param_c);
    return CPhysicsOde_ApplyJointMotorByHandle(con_id, &param_a, &param_b, &param_c);
}

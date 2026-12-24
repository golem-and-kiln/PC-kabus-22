#ifndef K22_PHYSICS_ODE_SCRIPT_API_H
#define K22_PHYSICS_ODE_SCRIPT_API_H

/* =========================================================================
 * C-Script Physics (ODE) Entity Force & Joint Constraint API Wrappers
 * ========================================================================= */

#include "engine_globals.h"

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif
#endif

#pragma pack(push, 4)

typedef struct K22OdePhysEntity {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x10];
    u32    phys_body_id;
} K22OdePhysEntity;

typedef struct K22OdePhysBodyObj K22OdePhysBodyObj;

typedef struct K22OdePhysBodyVtbl {
    void *reserved_00;
    void  (K22_THISCALL *add_central_force)(K22OdePhysBodyObj *self, const K22Vec3f *force);
    void  (K22_THISCALL *add_force_global)(K22OdePhysBodyObj *self, const K22Vec3f *force, const K22Vec3f *pos);
    void  (K22_THISCALL *add_force_local)(K22OdePhysBodyObj *self, const K22Vec3f *force, const K22Vec3f *pos);
    void *reserved_10[25];
    void  (K22_THISCALL *set_active)(K22OdePhysBodyObj *self, u8 active);
} K22OdePhysBodyVtbl;

struct K22OdePhysBodyObj {
    const K22OdePhysBodyVtbl *lpVtbl;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22OdePhysEntity, phys_body_id) == 0x268, "K22OdePhysEntity.phys_body_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdePhysBodyVtbl, add_central_force) == 0x04, "K22OdePhysBodyVtbl.add_central_force mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdePhysBodyVtbl, add_force_global) == 0x08, "K22OdePhysBodyVtbl.add_force_global mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdePhysBodyVtbl, add_force_local) == 0x0C, "K22OdePhysBodyVtbl.add_force_local mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdePhysBodyVtbl, set_active) == 0x74, "K22OdePhysBodyVtbl.set_active mismatch");

/* Cross-module ODE physics prototypes verified in symbol_addrs.txt */
K22OdePhysBodyObj *CPhysicsOde_LookupRigidBodyProxyByEntity(u32 phys_body_id);
u8 CPhysicsOde_GetJointPositionById(u32 joint_id, K22Vec3f *out_pos);
u8 CPhysicsOde_ApplyJointParams1ByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);
u8 CPhysicsOde_ApplyJointParams2ByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);
u8 CPhysicsOde_ApplyJointMotorByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);

/* Module functions (physics/ode_script_api) */
u8  AcknexApi_PhconGetposition(u32 con_id, u32 *out_vec);
u32 AcknexApi_PhentAddcentralforce(s32 ent_handle, s32 *force_vec);
u32 AcknexApi_PhentAddforceglobal(s32 ent_handle, s32 *force_vec, s32 *pos_vec);
u32 AcknexApi_PhentAddforcelocal(s32 ent_handle, s32 *force_vec, s32 *pos_vec);
u8  AcknexApi_PhconSetparams1(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c);
u8  AcknexApi_PhconSetparams2(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c);
u8  AcknexApi_PhconSetmotor(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c);

#endif /* K22_PHYSICS_ODE_SCRIPT_API_H */

#ifndef K22_PHYSICS_ODE_JOINTS_CORE_H
#define K22_PHYSICS_ODE_JOINTS_CORE_H

/* =========================================================================
 * ODE Physics Joint Types, Contact Joint Pool, Accessors & Serialization
 * ========================================================================= */

#include "physics/ode_rigidbody_core.h"

#define K22_PHYS_JOINT_TYPE_NONE           (-1)
#define K22_PHYS_JOINT_TYPE_BALL           1U
#define K22_PHYS_JOINT_TYPE_HINGE          2U
#define K22_PHYS_JOINT_TYPE_SLIDER         3U
#define K22_PHYS_JOINT_TYPE_WHEEL          4U

#define K22_PHYS_JOINT_SIZE                0x1CU
#define K22_PHYS_BALL_JOINT_SIZE           0x44U
#define K22_PHYS_JOINT_SERIALIZE_HDR_BYTES 0x14
#define K22_PHYS_CONTACT_POOL_SLOTS        100
#define K22_PHYS_CONTACT_POOL_STRIDE       0x60U

#pragma pack(push, 4)

typedef struct K22PhysicsJoint K22PhysicsJoint;

typedef struct K22PhysicsJointVtbl {
    void *(K22_THISCALL *scalar_dtor)(K22PhysicsJoint *self, u32 delete_flags);
    u8    (K22_THISCALL *attach_bodies)(K22PhysicsJoint *self, s32 joint_type, void *ode_body_a, void *ode_body_b);
    u8    (K22_THISCALL *set_params1)(
        K22PhysicsJoint *self,
        const K22Vec3f *param_a,
        const K22Vec3f *param_b,
        const K22Vec3f *param_c);
    u8    (K22_THISCALL *set_params2)(
        K22PhysicsJoint *self,
        const K22Vec3f *param_a,
        const K22Vec3f *param_b,
        const K22Vec3f *param_c);
    u8    (K22_THISCALL *set_motor)(
        K22PhysicsJoint *self,
        const K22Vec3f *param_a,
        const K22Vec3f *param_b,
        const K22Vec3f *param_c);
    u8    (K22_THISCALL *get_position)(K22PhysicsJoint *self, K22Vec3f *out_pos);
    void  (K22_THISCALL *sync)(K22PhysicsJoint *self);
    s32   (K22_THISCALL *get_serialize_size)(const K22PhysicsJoint *self);
    void  (K22_THISCALL *serialize)(const K22PhysicsJoint *self, u8 **stream_cursor);
    void  (K22_THISCALL *deserialize)(K22PhysicsJoint *self, const u8 **stream_cursor);
} K22PhysicsJointVtbl;

struct K22PhysicsJoint {
    const K22PhysicsJointVtbl *lpVtbl;
    s32                        body_a_id;
    s32                        body_b_id;
    s32                        joint_type;
    void                      *ode_joint;
    u32                        joint_id;
    u32                        flags_18;
};

typedef struct K22PhysicsBallJoint {
    K22PhysicsJoint base;
    u8              extra_data[0x28];
} K22PhysicsBallJoint;

typedef struct K22OdeContactPoolSlot {
    u8 bytes[K22_PHYS_CONTACT_POOL_STRIDE];
} K22OdeContactPoolSlot;

typedef struct K22OdeContactJointPool {
    u32                   base_header[4];
    u32                   init_state;
    u32                   hit_count;
    K22OdeContactPoolSlot slots[K22_PHYS_CONTACT_POOL_SLOTS];
} K22OdeContactJointPool;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22PhysicsJoint) == 0x1C, "K22PhysicsJoint must be 28 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsJoint, body_a_id) == 0x04, "K22PhysicsJoint.body_a_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsJoint, body_b_id) == 0x08, "K22PhysicsJoint.body_b_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsJoint, joint_type) == 0x0C, "K22PhysicsJoint.joint_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsJoint, ode_joint) == 0x10, "K22PhysicsJoint.ode_joint mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsJoint, joint_id) == 0x14, "K22PhysicsJoint.joint_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsJoint, flags_18) == 0x18, "K22PhysicsJoint.flags_18 mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PhysicsBallJoint) == 0x44, "K22PhysicsBallJoint must be 68 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeContactJointPool, init_state) == 0x10, "K22OdeContactJointPool.init_state mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeContactJointPool, hit_count) == 0x14, "K22OdeContactJointPool.hit_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeContactJointPool, slots) == 0x18, "K22OdeContactJointPool.slots mismatch");

/* Quarantined ODE / CRT prototypes verified in symbol_addrs.txt */
void K22_COM_CALL crt_eh_vector_constructor_iterator(
    void *array_ptr,
    u32 elem_size,
    s32 count,
    void *(K22_THISCALL *ctor)(void *),
    void (*dtor)(void));
void *K22_THISCALL mw_proc_0059eff0(void *self);
void               mw_proc_005879e0(const void *ode_joint, u8 *out_buf);
s32                mw_proc_00587980(const void *ode_joint);
void               mw_proc_00589030(void *ode_joint, f32 x, f32 y, f32 z);

/* Cross-module engine prototypes verified in symbol_addrs.txt */
void               Acknex_NoOpPortalHook(f32 *clip_a, f32 *clip_b);
bool               CMath_IsVectorNearlyZero(const K22Vec3f *vec);
u8   K22_THISCALL  CPhysicsOde_AttachPhysicsJointBodies(
    K22PhysicsJoint *self,
    s32 joint_type,
    void *ode_body_a,
    void *ode_body_b);
void K22_THISCALL  CPhysicsOde_ReleasePhysicsJoint(K22PhysicsJoint *self);
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_PhysicsJoint(K22PhysicsJoint *self, u32 delete_flags);
void K22_THISCALL  CPhysicsOde_DeserializePhysicsJointFromStream(K22PhysicsJoint *self, const u8 **stream_cursor);
u8   K22_THISCALL  CPhysicsOde_SetPhysicsJointAngularLimits(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);
u8   K22_THISCALL  CPhysicsOde_SetPhysicsJointLimitsAndErpCfm(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);
u8   K22_THISCALL  CPhysicsOde_SetPhysicsJointMotorParams(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);

/* Module functions (physics/ode_joints_core) */
void               CPhysicsOde_CatchReserveJointVector(void *allocated_buf);
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_PhysicsJointDerived(K22PhysicsJoint *self, u32 delete_flags);
void               CPhysicsOde_SyncAllPhysicsJoints(void);
s32                CPhysicsOde_FindJointIndex(const K22PhysicsJoint *joint);
K22PhysicsJoint *K22_THISCALL CPhysicsOde_ConstructBallJoint(K22PhysicsJoint *self);
K22PhysicsJoint *K22_THISCALL CPhysicsOde_ConstructHingeJoint(K22PhysicsJoint *self);
K22PhysicsJoint *K22_THISCALL CPhysicsOde_ConstructSliderJoint(K22PhysicsJoint *self);
K22PhysicsJoint *K22_THISCALL CPhysicsOde_ConstructWheelJoint(K22PhysicsJoint *self);
s32                CPhysicsOde_GetTotalJointsSerializedSize(void);
u8                 CPhysicsOde_GetJointPositionById(u32 joint_id, K22Vec3f *out_pos);
u8                 CPhysicsOde_ApplyJointParams1ByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);
u8                 CPhysicsOde_ApplyJointParams2ByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);
u8                 CPhysicsOde_ApplyJointMotorByHandle(
    u32 joint_id,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);
K22OdeContactJointPool *K22_THISCALL CPhysicsOde_InitOdeContactJointPool(K22OdeContactJointPool *self);
void               CPhysicsOde_SerializeAllPhysicsJointsToStream(u8 **stream_cursor);
void K22_THISCALL  CPhysicsOde_SerializePhysicsJointToStream(const K22PhysicsJoint *self, u8 **stream_cursor);
void               CPhysicsOde_RemoveJointsForRigidBody(u32 body_id);
u8   K22_THISCALL  CPhysicsOde_SetPhysicsJointAnchorVector(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);

#endif /* K22_PHYSICS_ODE_JOINTS_CORE_H */

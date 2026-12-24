#ifndef K22_PHYSICS_ODE_JOINTS_OPS_H
#define K22_PHYSICS_ODE_JOINTS_OPS_H

/* =========================================================================
 * ODE Physics Joint Operations, Limits/Motors, Vector Growth & Contact Lists
 * ========================================================================= */

#include "physics/ode_joints_core.h"
#include "physics/ode_rigidbody_ops.h"
#include "entity/entity_state_ops.h"

#define K22_PHYS_PI                        3.1415927f
#define K22_PHYS_DEG_HALF_CIRCLE           180.0f
#define K22_PHYS_DEFAULT_JOINT_ERP         0.9f
#define K22_PHYS_DEFAULT_JOINT_CFM         1.0e-4f
#define K22_PHYS_ERPCFM_SCALE              100000.0f
#define K22_PHYS_MOTOR_FORCE_SCALE         1000.0f
#define K22_PHYS_ODE_JOINT_PARAM_LO_STOP   0
#define K22_PHYS_ODE_JOINT_PARAM_HI_STOP   1
#define K22_PHYS_ODE_JOINT_PARAM_VEL       2
#define K22_PHYS_ODE_JOINT_PARAM_FMAX      3
#define K22_PHYS_ODE_JOINT_PARAM_ERP       9
#define K22_PHYS_ODE_JOINT_PARAM_CFM       10
#define K22_PHYS_ODE_JOINT_PARAM_VEL2      0x102
#define K22_PHYS_ODE_JOINT_PARAM_FMAX2     0x103
#define K22_PHYS_INTROSORT_INSERT_THRESH   32
#define K22_PHYS_JOINT_SSO_CAP             16U
#define K22_PHYS_JOINT_SSO_INIT            15U
#define K22_PHYS_VEC_TOO_LONG_LEN          18U

#pragma pack(push, 4)

typedef struct K22JointStdString {
    u32 allocator_pad;
    union {
        char  inline_buf[K22_PHYS_JOINT_SSO_CAP];
        char *heap_ptr;
    } storage;
    u32 size;
    u32 res;
} K22JointStdString;

typedef struct K22JointStdLogicError {
    const void *const *vtable;
    const char        *what_ptr;
    u8                 do_free;
    u8                 pad_0x09[3];
    K22JointStdString  message;
} K22JointStdLogicError;

typedef struct K22ContactClusterEntry {
    K22Vec3f pos;
    void    *contact_record;
} K22ContactClusterEntry;

typedef struct K22ContactCluster {
    u8           pad_0x00[0x18];
    K22PtrVector entries_vec;
    K22PtrVector aux_vec;
    u32          pad_0x38;
} K22ContactCluster;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22JointStdString) == 0x1C, "K22JointStdString must be 0x1C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22JointStdLogicError) == 0x28, "K22JointStdLogicError must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ContactClusterEntry) == 0x10, "K22ContactClusterEntry must be 16 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ContactCluster, entries_vec) == 0x18, "K22ContactCluster.entries_vec mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ContactCluster, aux_vec) == 0x28, "K22ContactCluster.aux_vec mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ContactCluster) == 0x3C, "K22ContactCluster must be 60 bytes");

/* Quarantined ODE prototypes verified in symbol_addrs.txt */
void mw_proc_00583f80(void *ode_joint);
void mw_proc_00586e00(void *ode_joint, s32 param_id, f32 value);
void mw_proc_005876b0(void *ode_joint, s32 param_id, f32 value);
void mw_proc_00587a70(void *ode_joint, const u8 *in_buf);

/* Cross-module engine/CRT prototypes verified in symbol_addrs.txt */
void K22_THISCALL     CPhysicsOde_RemovePhysicsObjectFromVector(K22PhysicsBody *self, const K22PhysicsJoint *joint);
void K22_THISCALL     CPhysicsOde_ConvexHullFreeBuffers(K22ContactCluster *self);
u32                  *CPhysicsOde_FillDwordRange(u32 *dst, u32 count, const u32 *value_ptr);
void                  CPhysicsOde_FillDwordVectorRange(u32 *first, u32 *last, const u32 *value_ptr);
void                  CRT_CopyDwordRangeBackward(const u32 *first, const u32 *last, u32 *dst_end);
u32                  *CRT_CopyDwordRangeTail(const u32 *first, const u32 *last, u32 *dst);
void                  CRT_InsertUint32VectorRange(K22PtrVector *vec, u32 *where, u32 count, const u32 *value_ptr);
K22JointStdString    *CRT_StringAssignCharBuffer(K22JointStdString *str, const char *src, u32 count);
K22JointStdLogicError *CRT_ConstructExceptionWithString(K22JointStdLogicError *self, const K22JointStdString *msg);
K22JointStdLogicError *CRT_ScalarDeletingDtor_StdString(K22JointStdLogicError *exc, u8 flags);
void                  CRT_FreeStdStringStorage(K22JointStdLogicError *exc);
K22Pair64            *CWorldEntityMgr_RasterizeSoftwareSpanOrLightmapBlock(
    K22Pair64 *out_pair,
    EntityStateOpsK22Record64 *first,
    EntityStateOpsK22Record64 *last,
    K22Record64Pred pred);
void                  CWorldEntityMgr_InsertionSort64(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, K22Record64Pred pred);
void                  CPhysicsOde_HeapSort64Range(
    EntityStateOpsK22Record64 *first,
    EntityStateOpsK22Record64 *last,
    K22Record64Pred pred);
void                  CPhysicsOde_HeapPushOrBuild64(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, K22Record64Pred pred);

/* Module functions (physics/ode_joints_ops) */
void K22_THISCALL  CPhysicsOde_DeserializePhysicsJointFromStream(K22PhysicsJoint *self, const u8 **stream_cursor);
u8   K22_THISCALL  CPhysicsOde_SetPhysicsJointMotorParams(
    K22PhysicsJoint *self,
    const K22Vec3f *param_a,
    const K22Vec3f *param_b,
    const K22Vec3f *param_c);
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
void K22_THISCALL  CPhysicsOde_ReleasePhysicsJoint(K22PhysicsJoint *self);
void K22_THISCALL  CPhysicsOde_ClearPhysicsContactLists(K22ContactCluster *self);
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_PhysicsJoint(K22PhysicsJoint *self, u32 delete_flags);
void               CPhysicsOde_ThrowJointVectorLengthError(void);
void               CPhysicsOde_ThrowContactVectorLengthError(void);
void               CPhysicsOde_IntrosortContactRecords64(
    EntityStateOpsK22Record64 *first,
    EntityStateOpsK22Record64 *last,
    s32 depth_limit,
    K22Record64Pred pred);
void K22_THISCALL  CPhysicsOde_ReserveJointVector(K22PtrVector *self, u32 new_cap);
void K22_THISCALL  CPhysicsOde_InsertJointPtrVectorRange(
    K22PtrVector *self,
    u32 *pos,
    u32 count,
    const u32 *fill_val);
void K22_THISCALL  CPhysicsOde_InsertContactClusterVectorRange(
    K22PtrVector *self,
    u32 *pos,
    u32 count,
    const u32 *fill_val);
void K22_THISCALL  CPhysicsOde_PushBackJointVector(K22PtrVector *self, const u32 *fill_val);
void K22_THISCALL  CPhysicsOde_AppendPhysicsContactEntry(
    K22ContactCluster *self,
    const K22Vec3f *pos,
    void *contact_record);
void K22_THISCALL  CPhysicsOde_ResizeJointVector(K22PtrVector *self, u32 new_size, u32 fill_val);
void               CPhysicsOde_DeserializePhysicsJointsFromStream(const u8 **stream_cursor);
void               CPhysicsOde_DestroyAllPhysicsJoints(void);

#endif /* K22_PHYSICS_ODE_JOINTS_OPS_H */

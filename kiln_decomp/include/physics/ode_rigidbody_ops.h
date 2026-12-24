#ifndef K22_PHYSICS_ODE_RIGIDBODY_OPS_H
#define K22_PHYSICS_ODE_RIGIDBODY_OPS_H

/* =========================================================================
 * ODE Rigid Body Simulation Step, Damping, Penetration Restitution & World Ops
 * ========================================================================= */

#include "physics/ode_rigidbody_core.h"

#define WIN32_LEAN_AND_MEAN
#include "types/win32_compat.h"
#define K22_PHYS_IMPULSE_TIME_DIV        16.0f
#define K22_PHYS_IMPULSE_MS_SCALE        1000.0f
#define K22_PHYS_PTR_VEC_MAX_LEN         0x3FFFFFFFU
#define K22_PHYS_FPU_MCW_PC              0x00030000U
#define K22_PHYS_DEFAULT_ERP             0.2f
#define K22_PHYS_DEFAULT_CFM             1.0e-6f
#define K22_PHYS_INITIAL_BODY_CAP        20U
#define K22_PHYS_INITIAL_VERTEX44_CAP    100U
#define K22_PHYS_ALL_GROUPS_MASK         0xFFFFFFFFU
#define K22_PHYS_WORLD_BBOX_INIT_POS     99999.0f
#define K22_PHYS_WORLD_BBOX_INIT_NEG     (-99999.0f)
#define K22_PHYS_TRACE_INIT_DIST         (-2212.0f)
#define K22_PHYS_TRACE_BOX_XZ            22.0f
#define K22_PHYS_TRACE_BOX_Y             12.0f
#define K22_PHYS_TRACE_QUERY_FLAGS       0x0DU
#define K22_PHYS_STEP_INIT_ERP           0.01f
#define K22_PHYS_STEP_INIT_ANG_THRESH    0.008f
#define K22_PHYS_STEP_INIT_IDLE_STEPS    10.0f
#define K22_PHYS_STEP_INIT_IDLE_TIME     0.1f

#pragma pack(push, 4)

typedef struct K22PhysicsEntity {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x10];
    u32    phys_body_id;
} K22PhysicsEntity;

typedef struct K22PtrVector {
    u32  allocator_pad;
    u32 *begin;
    u32 *end;
    u32 *cap_end;
} K22PtrVector;

typedef struct K22Vertex44 {
    u32 words[11];
} K22Vertex44;

typedef struct K22OdeBodyVelState {
    K22Vec3f linear_vel;
    K22Vec3f angular_vel;
} K22OdeBodyVelState;

typedef struct OdeRigidbodyOpsK22CTraceQuery {
    u32             trace_flags_00;
    OdeRigidbodyCoreK22OdeCollider *hit_collider;
    u32             hit_entity_handle_08;
    u8              hit_byte_0c;
    u8              pad_0x0d[3];
    f32             trace_dist_init;
    u8              pad_0x14[0x0C];
    K22Vec3f        box_extents;
    u8              pad_0x2c[0x18];
    u8              has_hit;
    u8              pad_0x45[0x27];
    K22Vec3f        start_pos;
    K22Vec3f        end_pos;
    u32             trace_mode_flags;
    AcknexTypesENTITY         *ignore_entity;
    u8              pad_0x8c[0x23];
    u8              move_step_enabled;
    u8              use_cached_pvs;
    u8              pad_0xb1[3];
    u32             state_b4;
    u32             pad_0xb8;
    u32             collision_group;
    K22Vec3f        hit_dir;
    u8              pad_0xcc[0x64];
    u8              extra_pass_disabled;
    u8              pad_0x131[3];
} OdeRigidbodyOpsK22CTraceQuery;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsEntity, phys_body_id) == 0x268, "K22PhysicsEntity.phys_body_id mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PtrVector) == 0x10, "K22PtrVector must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Vertex44) == 0x2C, "K22Vertex44 must be 44 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22OdeBodyVelState) == 0x18, "K22OdeBodyVelState must be 24 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, hit_collider) == 0x04, "K22CTraceQuery.hit_collider mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, trace_dist_init) == 0x10, "K22CTraceQuery.trace_dist_init mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, box_extents) == 0x20, "K22CTraceQuery.box_extents mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, has_hit) == 0x44, "K22CTraceQuery.has_hit mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, start_pos) == 0x6C, "K22CTraceQuery.start_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, end_pos) == 0x78, "K22CTraceQuery.end_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, trace_mode_flags) == 0x84, "K22CTraceQuery.trace_mode_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, ignore_entity) == 0x88, "K22CTraceQuery.ignore_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, collision_group) == 0xBC, "K22CTraceQuery.collision_group mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, hit_dir) == 0xC0, "K22CTraceQuery.hit_dir mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyOpsK22CTraceQuery, extra_pass_disabled) == 0x130, "K22CTraceQuery.extra_pass_disabled mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(OdeRigidbodyOpsK22CTraceQuery) == 0x134, "K22CTraceQuery must be 308 bytes");

/* Shared engine globals present in symbol_addrs.txt */
extern u32 g_level_render_ready;

/* Quarantined ODE / CRT prototypes verified in symbol_addrs.txt */
s32            mw_proc_00583e00(const void *ode_body);
void           mw_proc_00583ff0(void *joint_group);
void          *mw_proc_00584120(void);
void           mw_proc_00584190(void *ode_world);
void           mw_proc_00584230(void *ode_world, f32 erp);
void           mw_proc_00584240(void *ode_world, f32 cfm);
void           mw_proc_00584300(const void *ode_body, K22OdeBodyVelState *out_state);
void           mw_proc_00584340(void *ode_body, const K22OdeBodyVelState *in_state);
void          *mw_proc_00584bc0(s32 max_size);
void           mw_proc_00584d80(void *joint_group);
const f32     *mw_proc_005850d0(const void *ode_geom);
const f32     *mw_proc_005850e0(const void *ode_geom);
void           mw_proc_0058aa20(void *trimesh_data, s32 param, const f64 *mat4x4);
void          *mw_proc_0058aaa0(void *ode_geom);
void           mw_proc_0058b6e0(void *ode_space, s32 min_level, s32 max_level);
void          *mw_proc_0058c1b0(void *parent_space);
void          *crt_operator_new(u32 size_bytes);
u32            crt_controlfp(u32 new_val, u32 mask);
void          *crt_proc_005bb0e3(
    void *security,
    u32 stack_size,
    u32 (K22_COM_CALL *start_addr)(void *),
    void *arg_list,
    u32 init_flag,
    u32 *out_thread_id);

/* Cross-module engine prototypes verified in symbol_addrs.txt */
AcknexTypesENTITY        *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
void           Acknex_Matrix3x3TransformVector(K22Vec3f *out_vec, const K22Mat3x3 *mat, const K22Vec3f *in_vec);
void           Acknex_PhSelectgroupImpl(u32 group_mask);
void           CMath_EulerAnglesToMatrix3x3(K22Mat3x3 *out_mat, f32 pan_deg, f32 tilt_deg, f32 roll_deg);
void           CMath_EulerAnglesToOdeMatrix3(K22Mat4x3 *out_mat, f32 pan_deg, f32 tilt_deg, f32 roll_deg);
OdeRigidbodyCoreK22TaggedMat3x3 *CMath_Matrix3x3TransposeInPlace(OdeRigidbodyCoreK22TaggedMat3x3 *mat);
u32           *CCollisionBsp_UninitializedCopyDwordVectorRange(const u32 *first, const u32 *last, u32 *dst);
void           CCollisionBsp_GetWorldBspBoundingBox(K22Aabb *out_bbox);
void K22_THISCALL CCollisionBsp_InitCTraceQueryFlagsAndBounds(OdeRigidbodyOpsK22CTraceQuery *query);
f32            CCollisionBsp_ExecuteNewCTraceCollisionQuery(OdeRigidbodyOpsK22CTraceQuery *query);
void           CCollisionBsp_ReleaseGlobalBspColliders(void);
void           CCollisionBsp_BuildBspWorldCollisionMeshes(void *level_data);
void K22_THISCALL CCollisionBsp_SyncColliderBodyAndCollisionCategory(K22PhysicsGeom *geom, void *body);
void K22_THISCALL CPhysicsOde_CreateOdeBodyAndAttachGeom(K22PhysicsBody *body);
u8   K22_THISCALL CPhysicsOde_ClampPhysicsBodyWithinWorldBounds(K22PhysicsBody *body, u8 sync_flag);
void              CPhysicsOde_SyncAllPhysicsJoints(void);
void              CPhysicsOde_RemoveJointsForRigidBody(u32 body_id);
void              CPhysicsOde_DestroyAllPhysicsJoints(void);
void K22_THISCALL CPhysicsOde_SyncProxyColliderTransform(OdeRigidbodyCoreK22OdeCollider *collider);
void K22_THISCALL CPhysicsOde_SetEntityCollisionShapeType(OdeRigidbodyCoreK22OdeCollider *collider, u32 shape_type);
K22PhysicsBody *K22_THISCALL CPhysicsOde_GetScriptTargetByVtbl2C(K22PhysicsGeom *geom);
void              CPhysicsOde_DetectPhysicsCollisionsAndBuildContactJoints(void);
void              CPhysicsOde_ThrowContactVectorLengthError(void);
void K22_THISCALL CPhysicsOde_InsertContactClusterVectorRange(
    K22PtrVector *vec,
    u32 *pos,
    u32 count,
    const u32 *fill_val);
u8                CPhysicsOde_FreeFirstAllocatedBuffer(void **first, void **last, u8 unused_flag);
void K22_THISCALL CPhysicsOde_ResizeVertex44Vector(void *vec, u32 new_size, K22Vertex44 fill_val);
void K22_THISCALL CPhysicsOde_PushDefaultVertex44(void *vec, u32 count);
void              CPhysicsOde_ResetGlobalTraceHitState(void);
u8                CPhysicsOde_ReturnTrueStub(void);
void              CPhysicsOde_InitializePhysicsCollisionSystem(void);
void              CPhysicsOde_ShutdownPhysicsCollisionSystem(void);
void              CPhysicsOde_ComputeDefaultPolyhedronMassProps(void);
void              CPhysicsOde_GetOrComputeMeshInertia(
    K22PhysicsBody *body,
    void *out_mass,
    const K22Vec3f *com_offset,
    void *out_inertia);
u32 K22_COM_CALL  CPhysicsOde_PhysicsThreadWorkerProc(void *thread_arg);
void K22_THISCALL CWaterSim_Step2DWaterRippleHeightfield(void *self, f32 dt);

/* Module functions (physics/ode_rigidbody_ops) */
void K22_THISCALL CPhysicsOde_ApplyImpulseToRigidBody(K22PhysicsBody *self, const K22Vec3f *impulse, f32 delta_time);
void K22_THISCALL CPhysicsOde_SyncOdeBodyTransformFromEntity(K22PhysicsGeom *self, u32 unused_a, u32 unused_b);
K22Vec3f *K22_THISCALL CPhysicsOde_DispatchRigidBodyAction1C(K22PhysicsBody *self, K22Vec3f *out_pos);
K22PhysicsBody *K22_THISCALL CPhysicsOde_ConstructPhysicsRigidBodyObject(
    K22PhysicsBody *self,
    const OdeRigidbodyCoreK22OdeCollider *collider);
u8   K22_THISCALL CPhysicsOde_BindEntityAndInitPhysicsBodyState(
    K22PhysicsBody *self,
    f32 mass,
    f32 damping,
    u32 hull_type);
void              CPhysicsOde_ResolveDynamicBodyPenetrations(f32 delta_time);
void              CPhysicsOde_UnregisterEntityRigidBody(K22PhysicsEntity *entity);
void K22_THISCALL CPhysicsOde_TransformWorldPointToEntityLocal(
    K22PhysicsGeom *self,
    K22Vec3f *out_local,
    const K22Vec3f *world_pos);
void              CPhysicsOde_ApplyLinearAndAngularBodyDamping(f32 delta_time);
void              CPhysicsOde_StepOdeWorldAndSyncRigidBodies(f32 delta_time);
void K22_THISCALL CPhysicsOde_ReserveRigidBodyVectorCapacity(K22PtrVector *self, u32 new_cap);
void K22_THISCALL CPhysicsOde_ResizeRigidBodyVector(K22PtrVector *self, u32 new_size, u32 fill_val);
void              CPhysicsOde_ShutdownPhysicsWorld(void);
void              CPhysicsOde_TickPhysicsAndWaterSimulation(f32 delta_time);
void              CPhysicsOde_RestitutePenetratingRigidBody(K22PhysicsBody *body, f32 delta_time);
void K22_THISCALL CPhysicsOde_DispatchRigidBodyAction54(K22PhysicsBody *self, void *out_mass, void *out_inertia);
u8                CPhysicsOde_InitializePhysicsWorld(void);

#endif /* K22_PHYSICS_ODE_RIGIDBODY_OPS_H */

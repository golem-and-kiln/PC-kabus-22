#ifndef K22_PHYSICS_ODE_RIGIDBODY_CORE_H
#define K22_PHYSICS_ODE_RIGIDBODY_CORE_H

/* =========================================================================
 * ODE Rigid Body Proxy Types, World Parameters, Accessors & Core Helpers
 * ========================================================================= */

#include "engine_globals.h"

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif
#endif

#ifndef K22_COM_CALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif
#endif

#define K22_RIGID_BODY_SERIALIZE_FIXED_BYTES 45
#define K22_PHYS_SCALAR_DTOR_FREE_BIT        1U
#define K22_PHYS_BODY_KIND_RIGID             1
#define K22_PHYS_BODY_KIND_WATER             2
#define K22_PHYS_DEFAULT_GROUP               1U
#define K22_PHYS_DEFAULT_FRICTION            0.5f
#define K22_PHYS_FLT_MAX                     3.402823466e+38f
#define K22_PHYS_PARAM_AUTO_DISABLE_LIMIT    99.0f

#pragma pack(push, 4)

typedef struct OdeRigidbodyCoreK22TaggedMat3x3 {
    K22Mat3x3 mat;
    u8        is_dirty;
    u8        pad_0x25[3];
} OdeRigidbodyCoreK22TaggedMat3x3;

typedef struct K22TaggedMat4x4 {
    K22Mat4x4 mat;
    u8        is_dirty;
    u8        pad_0x41[3];
} K22TaggedMat4x4;

typedef struct K22OdeBodyTransformBuf {
    u32       flags;
    f32       quat[4];
    K22Mat4x3 rot_mat;
} K22OdeBodyTransformBuf;

typedef struct K22PhysicsGeom K22PhysicsGeom;
typedef struct K22PhysicsBody K22PhysicsBody;

typedef struct K22PhysicsGeomVtbl {
    void *(K22_THISCALL *scalar_dtor)(K22PhysicsGeom *self, u32 delete_flags);
    void  (K22_THISCALL *set_shape_type)(K22PhysicsGeom *self, u32 shape_type);
    void *reserved_08;
    void *reserved_0c;
    void  (K22_THISCALL *sync_ode_transform)(K22PhysicsGeom *self, u32 sync_pos, u32 sync_rot);
    void  (K22_THISCALL *action_14)(K22PhysicsGeom *self, u8 sync_flag);
    void  (K22_THISCALL *update_transforms)(K22PhysicsGeom *self, const K22TaggedMat4x4 *rot_mat, const K22Vec3f *center_pos);
    K22Vec3f *(K22_THISCALL *get_position)(K22PhysicsGeom *self, K22Vec3f *out_pos);
    void  (K22_THISCALL *set_position)(K22PhysicsGeom *self, const K22Vec3f *pos);
    void  (K22_THISCALL *world_to_local)(K22PhysicsGeom *self, K22Vec3f *out_local, const K22Vec3f *world_pos);
    void  (K22_THISCALL *compute_local_velocity)(K22PhysicsGeom *self, K22Vec3f *out_vec);
    void *(K22_THISCALL *get_ode_geom)(K22PhysicsGeom *self);
    void *(K22_THISCALL *get_ode_geom_alt)(K22PhysicsGeom *self);
    void *reserved_34;
    f32   (K22_THISCALL *get_bounding_radius)(K22PhysicsGeom *self);
    void *reserved_3c[2];
    void  (K22_THISCALL *attach_to_ode_body)(K22PhysicsGeom *self, void *ode_body);
    void *reserved_48[3];
    const K22Vec3f *(K22_THISCALL *get_center_of_mass)(K22PhysicsGeom *self);
    void *reserved_58[4];
    u8    (K22_THISCALL *has_flag_68)(K22PhysicsGeom *self);
    AcknexTypesENTITY *(K22_THISCALL *get_entity)(K22PhysicsGeom *self);
    AcknexTypesENTITY *(K22_THISCALL *get_entity_alt)(K22PhysicsGeom *self);
    void *reserved_74[13];
    K22Vec3f *(K22_THISCALL *project_vector_with_offset)(
        K22PhysicsGeom *self,
        K22Vec3f *out_vec,
        const K22Vec3f *offset,
        const K22Vec3f *base_pos,
        const K22TaggedMat4x4 *rot_mat);
    void  (K22_THISCALL *get_rotation_matrix)(K22PhysicsGeom *self, OdeRigidbodyCoreK22TaggedMat3x3 *out_mat);
} K22PhysicsGeomVtbl;

typedef struct OdeRigidbodyCoreK22OdeCollider {
    s32             entity_handle;
    K22PhysicsGeom *primary_geom;
    K22PhysicsGeom *secondary_geom;
    u8              use_primary;
    u8              pad_0x0d[3];
    u32             entity_id;
    u8              pad_0x14[8];
    u32             shape_type;
    void           *broadphase_node;
    AcknexTypesENTITY         *entity;
} OdeRigidbodyCoreK22OdeCollider;

struct K22PhysicsGeom {
    const K22PhysicsGeomVtbl *lpVtbl;
    void                     *ode_geom;
    void                     *aux_geom;
    OdeRigidbodyCoreK22OdeCollider           *collider;
    u8                        pad_0x10[0x50];
    void                     *ode_space_or_geom;
    void                     *tri_mesh_buf;
};

typedef struct K22PhysicsBodyVtbl {
    void *(K22_THISCALL *scalar_dtor)(K22PhysicsBody *self, u32 delete_flags);
    void  (K22_THISCALL *set_world_force)(K22PhysicsBody *self, const K22Vec3f *force);
    void *reserved_08[2];
    void  (K22_THISCALL *apply_scaled_force)(K22PhysicsBody *self, const K22Vec3f *force);
    void *reserved_14;
    void  (K22_THISCALL *apply_damped_linear_impulse)(K22PhysicsBody *self, const K22Vec3f *impulse, f32 dt);
    void  (K22_THISCALL *set_mass_and_hull)(K22PhysicsBody *self, f32 mass, u32 hull_type);
    void *reserved_20[3];
    void  (K22_THISCALL *set_damping)(K22PhysicsBody *self, f32 linear_damping, f32 angular_damping);
    f32   (K22_THISCALL *get_linear_damping)(K22PhysicsBody *self);
    f32   (K22_THISCALL *get_angular_damping)(K22PhysicsBody *self);
    void *reserved_38;
    f32   (K22_THISCALL *get_max_linear_speed)(K22PhysicsBody *self);
    f32   (K22_THISCALL *get_max_angular_speed)(K22PhysicsBody *self);
    void *reserved_44[4];
    u32   (K22_THISCALL *get_collision_group)(K22PhysicsBody *self);
    K22Vec3f *(K22_THISCALL *get_linear_vel)(K22PhysicsBody *self, K22Vec3f *out_vel);
    void *reserved_5c[2];
    void  (K22_THISCALL *set_linear_vel)(K22PhysicsBody *self, const K22Vec3f *vel);
    void  (K22_THISCALL *set_angular_vel)(K22PhysicsBody *self, const K22Vec3f *ang_vel);
    void *reserved_6c;
    u8    (K22_THISCALL *is_active)(K22PhysicsBody *self);
    void  (K22_THISCALL *on_gravity_changed)(K22PhysicsBody *self, u8 active);
    void *reserved_78[4];
    void *(K22_THISCALL *get_ode_body)(K22PhysicsBody *self);
    s32   (K22_THISCALL *get_serialize_size)(const K22PhysicsBody *self);
    void *reserved_90[2];
    u32   (K22_THISCALL *get_body_id)(const K22PhysicsBody *self);
    s32   (K22_THISCALL *get_body_kind)(const K22PhysicsBody *self);
    void  (K22_THISCALL *dispatch_inertia)(K22PhysicsBody *self, void *out_mass, void *out_inertia);
    void  (K22_THISCALL *sync_after_init)(K22PhysicsBody *self);
} K22PhysicsBodyVtbl;

struct K22PhysicsBody {
    const K22PhysicsBodyVtbl *lpVtbl;
    u32                       object_id;
    u32                       reserved_08;
    u32                       collision_group;
    f32                       linear_damping;
    f32                       angular_damping;
    f32                       max_linear_speed;
    f32                       max_angular_speed;
    f32                       restitution;
    u8                        is_active;
    u8                        pad_0x25[3];
    f32                       friction;
    u32                       flags_2c;
    u32                       entity_id;
    void                     *ode_body;
    u32                       reserved_38;
    void                     *inertia_buf;
    u32                       inertia_end;
    u32                       inertia_cap;
    K22Vec3f                  prev_pos;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(OdeRigidbodyCoreK22TaggedMat3x3) == 0x28, "K22TaggedMat3x3 must be 40 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22TaggedMat4x4) == 0x44, "K22TaggedMat4x4 must be 68 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22OdeBodyTransformBuf) == 0x44, "K22OdeBodyTransformBuf must be 68 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyCoreK22OdeCollider, use_primary) == 0x0C, "K22OdeCollider.use_primary mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyCoreK22OdeCollider, entity_id) == 0x10, "K22OdeCollider.entity_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyCoreK22OdeCollider, shape_type) == 0x1C, "K22OdeCollider.shape_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeRigidbodyCoreK22OdeCollider, entity) == 0x24, "K22OdeCollider.entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsGeom, collider) == 0x0C, "K22PhysicsGeom.collider mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsGeom, ode_space_or_geom) == 0x60, "K22PhysicsGeom.ode_space_or_geom mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsGeom, tri_mesh_buf) == 0x64, "K22PhysicsGeom.tri_mesh_buf mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBody, object_id) == 0x04, "K22PhysicsBody.object_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBody, collision_group) == 0x0C, "K22PhysicsBody.collision_group mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBody, max_linear_speed) == 0x18, "K22PhysicsBody.max_linear_speed mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBody, is_active) == 0x24, "K22PhysicsBody.is_active mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBody, entity_id) == 0x30, "K22PhysicsBody.entity_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBody, ode_body) == 0x34, "K22PhysicsBody.ode_body mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBody, prev_pos) == 0x48, "K22PhysicsBody.prev_pos mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PhysicsBody) == 0x54, "K22PhysicsBody must be 84 bytes");

/* Quarantined ODE / CRT prototypes verified in symbol_addrs.txt */
void              mw_proc_00583260(K22OdeBodyTransformBuf *buf);
void              mw_proc_005838e0(K22OdeBodyTransformBuf *buf, const void *body_rot);
const void       *mw_proc_00583b10(const void *ode_body);
const K22Vec3f   *mw_proc_00583b30(const void *ode_body);
void              mw_proc_00583b90(const void *ode_body, void *out_state);
void              mw_proc_00584210(void *ode_world, f32 gx, f32 gy, f32 gz);
void              mw_proc_00584290(void *ode_world, f32 param);
void              mw_proc_005842a0(void *ode_world, f32 param);
void              mw_proc_005842b0(void *ode_world, s32 step_count);
void              mw_proc_005842c0(void *ode_world, f32 erp_or_cfm);
void              mw_proc_005842d0(void *ode_world, u32 auto_disable);
void              mw_proc_00584b70(void *ode_body);
void              mw_proc_00585030(void *ode_geom);
void K22_COM_CALL crt_CxxThrowException_8(void *exception_obj, void *throw_info);

/* Cross-module engine prototypes verified in symbol_addrs.txt */
OdeRigidbodyCoreK22OdeCollider *CPhysicsOde_FindColliderByEntityId(u32 entity_id);
void K22_THISCALL CCollisionBsp_ReleaseColliderResources(K22PhysicsGeom *self);
void K22_THISCALL CCollisionBsp_DestructColliderProxyBase(K22PhysicsGeom *self);

/* Module functions (physics/ode_rigidbody_core) */
s32               CPhysicsOde_GetRigidBodyHeaderConstant45(void);
void             *CPhysicsOde_GetGlobalPhysicsWorldHandle(void);
void             *CPhysicsOde_GetPhysicsWorldStateField(void);
void              CPhysicsOde_CatchReserveRigidBodyVector(void *allocated_buf);
void K22_THISCALL CPhysicsOde_DispatchRigidBodyAction14(OdeRigidbodyCoreK22OdeCollider *self, u8 sync_flag);
void              CPhysicsOde_NotifyRigidBodiesGravityChanged(u8 enable_flag);
K22PhysicsBody   *CPhysicsOde_LookupRigidBodyProxyByEntity(u32 body_id);
void K22_THISCALL CPhysicsOde_PhysicsBodyDestructor(K22PhysicsGeom *self);
K22PhysicsBody   *CPhysicsOde_FindRigidBodyProxyByEntity(u32 body_id);
K22PhysicsBody   *K22_THISCALL CPhysicsOde_ConstructDefaultPhysicsBodyObject(K22PhysicsBody *self);
void K22_THISCALL CPhysicsOde_DeserializeOdeBodyHeader(void *self_ptr, const u8 **stream_cursor);
OdeRigidbodyCoreK22TaggedMat3x3  *K22_THISCALL CPhysicsOde_GetRigidBodyTransformMatrix(K22PhysicsBody *self, OdeRigidbodyCoreK22TaggedMat3x3 *out_mat);
void              CPhysicsOde_SetWorldPhysicsParameters(f32 lin_thresh, f32 ang_thresh, f32 idle_steps, f32 idle_time);
void K22_THISCALL CPhysicsOde_PhysicsComputeLocalBodyVelocity(K22PhysicsGeom *self, K22Vec3f *out_vel);
void K22_THISCALL CPhysicsOde_ClampPhysicsBodyMaxVelocities(K22PhysicsBody *self);
void             *K22_THISCALL CPhysicsOde_LookupRigidBodyByContextId(void *self_ptr);
void *K22_THISCALL CPhysicsOde_ScalarDeletingDtor_PhysicsBody(K22PhysicsGeom *self, u32 delete_flags);
void              CPhysicsOde_SetWorldGravity(const K22Vec3f *gravity);

#endif /* K22_PHYSICS_ODE_RIGIDBODY_CORE_H */

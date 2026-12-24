#ifndef K22_PHYSICS_ODE_JOINTS_EXT_H
#define K22_PHYSICS_ODE_JOINTS_EXT_H

/* =========================================================================
 * ODE Joint Body Attachment, Contact Clustering, Sweep Probes & Collision Pass
 * ========================================================================= */

#include "physics/ode_joints_ops.h"

#ifndef K22_STDCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_STDCALL __stdcall
#else
#define K22_STDCALL
#endif
#endif

#define K22_PHYS_CONTACT_ENTRY_DWORDS      26U
#define K22_PHYS_CONTACT_ENTRY_BYTES       0x68U
#define K22_PHYS_CONTACT_CLUSTER_BYTES     0x3CU
#define K22_PHYS_ODE_CONTACT_STRIDE        0x2CU
#define K22_PHYS_ODE_CONTACT_INIT_CAP      10U
#define K22_PHYS_ODE_CONTACT_MAX_CAP       0xFFFFU
#define K22_PHYS_SWEEP_HALF_EXTENT_SCALE   0.5f
#define K22_PHYS_OPCODE_COLLIDER_BYTES     0x2B8U
#define K22_PHYS_STATIC_INIT_GUARD_BIT     1U
#define K22_PHYS_EVENT_ENTITY_CODE         0x0800U
#define K22_PHYS_EVENT_IMPACT_CODE         0x1400U
#define K22_PHYS_EVENT_FRICTION_CODE       0x1800U

#pragma pack(push, 4)

typedef struct K22ContactPoint24 {
    u32 words[6];
} K22ContactPoint24;

typedef struct K22ContactPoint24Vector {
    u32                allocator_pad;
    K22ContactPoint24 *first;
    K22ContactPoint24 *last;
    K22ContactPoint24 *end;
} K22ContactPoint24Vector;

typedef struct K22TraceHit64 {
    u32      meta_0;
    u32      meta_1;
    u32      meta_2;
    u8       meta_flag;
    u8       pad_0x0d[3];
    f32      distance;
    u32      pad_0x14[3];
    K22Vec3f hit_pos;
    K22Vec3f hit_normal;
    f32      depth;
    u32      geom_or_tri;
} K22TraceHit64;

typedef struct K22TraceHit64Vector {
    u32           allocator_pad;
    K22TraceHit64 *first;
    K22TraceHit64 *last;
    K22TraceHit64 *end;
} K22TraceHit64Vector;

typedef struct K22Vertex44Vector {
    u32          allocator_pad;
    K22Vertex44 *first;
    K22Vertex44 *last;
    K22Vertex44 *end;
} K22Vertex44Vector;

typedef struct OdeJointsExtK22OdeContactRecord44 {
    K22Vec3f pos;
    u32      pad_0x0c;
    K22Vec3f normal;
    u32      pad_0x1c;
    f32      depth;
    void    *geom_a;
    void    *geom_b;
} OdeJointsExtK22OdeContactRecord44;

typedef struct K22OdeContactEntry104 {
    u32                   surface_mode;
    f32                   mu;
    f32                   mu2;
    f32                   bounce;
    f32                   bounce_vel;
    u32                   pad_0x14[6];
    OdeJointsExtK22OdeContactRecord44 contact;
    u32                   pad_0x58[4];
} K22OdeContactEntry104;

typedef struct K22ContactClusterHeader {
    K22Vec3f     normal;
    f32          plane_d;
    u32          reserved_10;
    u8           octant_a;
    u8           octant_b;
    u8           pad_0x16[2];
    K22PtrVector entries_vec;
    K22PtrVector aux_vec;
    u32          pad_0x38;
} K22ContactClusterHeader;

typedef struct K22TraceSweepInput {
    u8       pad_0x00[0x6C];
    K22Vec3f ray_start;
    K22Vec3f ray_end;
    u8       pad_0x84[0x14];
    K22Vec3f ray_dir;
    u8       pad_0xA4[5];
    u8       use_box_sweep;
    u8       pad_0xAA[0x3A];
    K22Vec3f box_extents;
    u32      mat_row0[3];
    u32      pad_0xFC;
    u32      mat_row1[3];
    u32      pad_0x10C;
    u32      mat_row2[3];
    u8       pad_0x11C[0x18];
    u32      ode_collide_flags;
} K22TraceSweepInput;

typedef struct K22SweepBoxQuery {
    K22Vec3f half_extents;
    K22Vec3f ray_dir;
    u32      world_handle;
    K22Vec3f ray_end;
    K22Vec3f ray_start;
} K22SweepBoxQuery;

typedef struct K22OdeContactPoolHitSlot {
    u8  pad_0x00[0x38];
    f64 dist;
    u32 hit_id;
    u32 payload[5];
    u32 pad_0x58[2];
} K22OdeContactPoolHitSlot;

typedef struct K22OdeContactJointPoolView {
    u32                      base_header[4];
    u32                      init_state;
    s32                      hit_count;
    K22OdeContactPoolHitSlot slots[K22_PHYS_CONTACT_POOL_SLOTS];
} K22OdeContactJointPoolView;

typedef struct K22OpcodeBoxCollider {
    u8 raw[K22_PHYS_OPCODE_COLLIDER_BYTES];
} K22OpcodeBoxCollider;

typedef struct K22PhysicsMgrTraceView {
    u8                      pad_0x0000[0x300];
    K22ContactPoint24       trace_meta_template;
    u32                     pad_0x0318;
    K22ContactPoint24Vector trace_hit_points;
    K22TraceHit64Vector     trace_hits_64;
    K22Vertex44Vector       contact_scratch_vec;
    u32                     contact_scratch_init_guard;
} K22PhysicsMgrTraceView;

typedef struct K22JointEntityView {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x10];
    u32    phys_body_id;
} K22JointEntityView;

typedef struct K22JointBodyObj K22JointBodyObj;

typedef struct K22JointBodyVtbl {
    void *reserved_00[8];
    f32   (K22_THISCALL *get_mass_or_density)(K22JointBodyObj *self);
    void *reserved_24[19];
    u8    (K22_THISCALL *is_active)(K22JointBodyObj *self);
    void  (K22_THISCALL *on_gravity_changed)(K22JointBodyObj *self, u8 active);
    void *reserved_78[8];
    u32   (K22_THISCALL *get_body_id)(const K22JointBodyObj *self);
    s32   (K22_THISCALL *get_body_kind)(const K22JointBodyObj *self);
} K22JointBodyVtbl;

struct K22JointBodyObj {
    const K22JointBodyVtbl *lpVtbl;
};

typedef struct K22JointGeomProxy K22JointGeomProxy;

typedef struct K22JointGeomProxyVtbl {
    void     *reserved_00[7];
    K22Vec3f *(K22_THISCALL *get_position)(K22JointGeomProxy *self, K22Vec3f *out_pos);
    void     *reserved_20[6];
    f32       (K22_THISCALL *get_bounding_radius)(K22JointGeomProxy *self);
    void     *reserved_3c[11];
    u8        (K22_THISCALL *has_flag_68)(K22JointGeomProxy *self);
} K22JointGeomProxyVtbl;

struct K22JointGeomProxy {
    const K22JointGeomProxyVtbl *lpVtbl;
};

typedef struct K22JointBodyCollider {
    s32                entity_handle;
    K22JointGeomProxy *primary_geom;
    K22JointGeomProxy *secondary_geom;
    u8                 use_primary;
    u8                 pad_0x0d[3];
    u32                entity_id;
    u8                 pad_0x14[0x10];
    K22JointEntityView *entity;
} K22JointBodyCollider;

typedef struct K22JointSphereTreeQueryCb K22JointSphereTreeQueryCb;

typedef struct K22JointSphereTreeQueryVtbl {
    void (K22_THISCALL *on_node)(
        K22JointSphereTreeQueryCb *self,
        const K22Vec3f *query_center,
        f32 query_radius,
        void *hit_node,
        s32 check_bounds);
} K22JointSphereTreeQueryVtbl;

struct K22JointSphereTreeQueryCb {
    const K22JointSphereTreeQueryVtbl *lpVtbl;
    K22JointBodyObj                   *body;
};

typedef struct K22JointSphereTreeNodeView {
    u8                    pad_0x00[0x40];
    K22JointBodyCollider *collider;
} K22JointSphereTreeNodeView;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ContactPoint24) == 0x18, "K22ContactPoint24 must be 24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ContactPoint24Vector) == 0x10, "K22ContactPoint24Vector must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22TraceHit64) == 0x40, "K22TraceHit64 must be 64 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceHit64, distance) == 0x10, "K22TraceHit64.distance mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceHit64, hit_pos) == 0x20, "K22TraceHit64.hit_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceHit64, hit_normal) == 0x2C, "K22TraceHit64.hit_normal mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceHit64, depth) == 0x38, "K22TraceHit64.depth mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceHit64, geom_or_tri) == 0x3C, "K22TraceHit64.geom_or_tri mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(OdeJointsExtK22OdeContactRecord44) == 0x2C, "K22OdeContactRecord44 must be 44 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(OdeJointsExtK22OdeContactRecord44, geom_a) == 0x24, "K22OdeContactRecord44.geom_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeJointsExtK22OdeContactRecord44, geom_b) == 0x28, "K22OdeContactRecord44.geom_b mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22OdeContactEntry104) == 0x68, "K22OdeContactEntry104 must be 104 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeContactEntry104, contact) == 0x2C, "K22OdeContactEntry104.contact mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ContactClusterHeader) == 0x3C, "K22ContactClusterHeader must be 60 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ContactClusterHeader, octant_a) == 0x14, "K22ContactClusterHeader.octant_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ContactClusterHeader, octant_b) == 0x15, "K22ContactClusterHeader.octant_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceSweepInput, ray_start) == 0x6C, "K22TraceSweepInput.ray_start mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceSweepInput, use_box_sweep) == 0xA9, "K22TraceSweepInput.use_box_sweep mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceSweepInput, box_extents) == 0xE4, "K22TraceSweepInput.box_extents mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceSweepInput, ode_collide_flags) == 0x134, "K22TraceSweepInput.ode_collide_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SweepBoxQuery) == 0x34, "K22SweepBoxQuery must be 52 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22OdeContactPoolHitSlot) == 0x60, "K22OdeContactPoolHitSlot must be 96 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeContactJointPoolView, hit_count) == 0x14, "K22OdeContactJointPoolView.hit_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeContactJointPoolView, slots) == 0x18, "K22OdeContactJointPoolView.slots mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsMgrTraceView, trace_meta_template) == 0x300, "K22PhysicsMgrTraceView.trace_meta_template mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsMgrTraceView, trace_hit_points) == 0x31C, "K22PhysicsMgrTraceView.trace_hit_points mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsMgrTraceView, trace_hits_64) == 0x32C, "K22PhysicsMgrTraceView.trace_hits_64 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsMgrTraceView, contact_scratch_vec) == 0x33C, "K22PhysicsMgrTraceView.contact_scratch_vec mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsMgrTraceView, contact_scratch_init_guard) == 0x34C, "K22PhysicsMgrTraceView.contact_scratch_init_guard mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22JointEntityView, phys_body_id) == 0x268, "K22JointEntityView.phys_body_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22JointBodyVtbl, get_mass_or_density) == 0x20, "K22JointBodyVtbl.get_mass_or_density mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22JointBodyVtbl, is_active) == 0x70, "K22JointBodyVtbl.is_active mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22JointBodyVtbl, on_gravity_changed) == 0x74, "K22JointBodyVtbl.on_gravity_changed mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22JointBodyVtbl, get_body_id) == 0x98, "K22JointBodyVtbl.get_body_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22JointBodyVtbl, get_body_kind) == 0x9C, "K22JointBodyVtbl.get_body_kind mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22JointSphereTreeNodeView, collider) == 0x40, "K22JointSphereTreeNodeView.collider mismatch");

/* Quarantined ODE / CRT prototypes verified in config/symbol_addrs.txt */
void *mw_proc_00583f30(void *ode_world, void *joint_group, const K22OdeContactEntry104 *contact);
void  mw_proc_005840a0(void *ode_joint, void *body1, void *body2);
s32   mw_proc_00584db0(
    void *geom1,
    u32 flags,
    s32 max_contacts,
    void *contact_buf,
    s32 stride);
void *mw_proc_00585050(void *ode_geom);
void  mw_proc_00585f60(
    void *ode_geom,
    K22OpcodeBoxCollider *collider,
    K22OdeContactJointPoolView *pool,
    const K22SweepBoxQuery *query,
    const f32 *mat4x4);
void  mw_proc_0058b730(
    void *ode_space,
    void *user_data,
    void (*near_callback)(void *data, void *geom1, void *geom2));
K22OpcodeBoxCollider *K22_THISCALL mw_proc_0059f560(K22OpcodeBoxCollider *self);
void K22_THISCALL mw_proc_0059f590(K22OpcodeBoxCollider *self);
s32  crt_atexit(void (*func)(void));

/* Cross-module engine prototypes verified in config/symbol_addrs.txt */
void *Acknex_ExecImpl(void *ode_geom);
f32 K22_THISCALL AcknexApi_Vector3Length(const K22Vec3f *vec);
void K22_STDCALL CMath_QuantizeNormalToDominantAxisOctant(
    const K22Vec3f *normal,
    u8 *out_octant_a,
    u8 *out_octant_b);
void K22_THISCALL CPhysicsOde_AddPhysicsObjectToVector(
    K22JointBodyObj *body,
    K22PhysicsJoint *joint);
void K22_THISCALL CPhysicsOde_VectorInsertElement24(
    K22ContactPoint24Vector *vec,
    K22ContactPoint24 **out_iter,
    K22ContactPoint24 *pos,
    const K22ContactPoint24 *item);
void K22_THISCALL CPhysicsOde_ConvexHullCompute2D(K22ContactClusterHeader *cluster);
void K22_THISCALL CPhysicsOde_ConstructVertex44VectorWithPrototype(
    K22Vertex44Vector *vec,
    u32 count,
    const K22Vertex44 *prototype);
void K22_THISCALL CPhysicsOde_PushTraceHitResult64(
    K22TraceHit64Vector *vec,
    const K22TraceHit64 *item);
void K22_THISCALL CPhysicsOde_DestroyObjectPool100(K22OdeContactJointPoolView *pool);
void K22_THISCALL CPhysicsOde_BuildSphereTreeRoot(
    void *sphere_tree,
    const K22Vec3f *center,
    f32 radius,
    K22JointSphereTreeQueryCb *callback);
void  CPhysicsOde_CollideRigidBodyWithStaticEntity(
    K22JointBodyObj *body,
    K22JointBodyCollider *collider);
void  CPhysicsOde_CollideRigidBodyPair(
    K22JointBodyObj *body_a,
    K22JointBodyObj *body_b);
void  CCollisionBsp_CollideEntityWithBspPvsLeaves(
    K22JointBodyObj *body,
    void *ode_world,
    void *ode_joint_group);

/* Module functions (physics/ode_joints_ext, 6 functions) */
u8   K22_THISCALL CPhysicsOde_AttachPhysicsJointBodies(
    K22PhysicsJoint *self,
    s32 joint_type,
    void *ode_body_a,
    void *ode_body_b);
void K22_THISCALL CPhysicsOde_PushContactPoint24(
    K22ContactPoint24Vector *self,
    const K22ContactPoint24 *item);
void              CPhysicsOde_RegisterAndClusterPhysicsContact(const K22OdeContactEntry104 *contact);
void              CPhysicsOde_CreateOdeContactJointsFromCollisionPairs(void);
s32               CPhysicsOde_StaticInit_PhysicsContacts_Atexit(
    void *ode_geom,
    K22TraceSweepInput *trace_work);
void              CPhysicsOde_DetectPhysicsCollisionsAndBuildContactJoints(void);

#endif /* K22_PHYSICS_ODE_JOINTS_EXT_H */

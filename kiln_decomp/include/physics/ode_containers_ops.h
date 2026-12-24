#ifndef K22_PHYSICS_ODE_CONTAINERS_OPS_H
#define K22_PHYSICS_ODE_CONTAINERS_OPS_H

/* =========================================================================
 * ODE Physics Body Dispatchers, Worker Thread, Convex Hull & Serialization
 * ========================================================================= */

#include "physics/ode_containers_core.h"
#include "physics/ode_rigidbody_ops.h"

#define K22_PHYS_POOL100_COUNT         100
#define K22_PHYS_POOL100_STRIDE        0x60U
#define K22_PHYS_FORCE_SCALE_MS        1000.0f
#define K22_HULL_COLLINEAR_DIST_EPS    0.0001f
#define K22_HULL_EXTENT_UNSET          (-1.0f)
#define K22_ACKNEX_VAR_SHIFT           10
#define K22_PHYS_WORKER_EVENT_COUNT    2U

#pragma pack(push, 4)

typedef struct K22PhysicsContactPool100 {
    u8 header_0x00[0x18];
    u8 entries[K22_PHYS_POOL100_COUNT][K22_PHYS_POOL100_STRIDE];
} K22PhysicsContactPool100;

typedef struct K22PhysicsBodyJointContainer {
    u8   pad_0x00[0x38];
    u32  allocator_pad;
    s32 *joint_ids_first;
    s32 *joint_ids_last;
    s32 *joint_ids_end;
} K22PhysicsBodyJointContainer;

typedef struct K22ConvexHullColliderInfo {
    u8  pad_0x00[0x4C];
    f32 max_extent;
} K22ConvexHullColliderInfo;

typedef struct K22ConvexHullNode {
    K22Vec3f                   pos;
    K22ConvexHullColliderInfo *collider_info;
} K22ConvexHullNode;

typedef struct K22ConvexHull2D {
    K22Vec3f           origin;
    u32                reserved_0c;
    f32                max_extent;
    u32                reserved_14;
    u32                nodes_a_pad;
    K22ConvexHullNode **nodes_a_first;
    K22ConvexHullNode **nodes_a_last;
    K22ConvexHullNode **nodes_a_end;
    u32                nodes_b_pad;
    K22ConvexHullNode **nodes_b_first;
    K22ConvexHullNode **nodes_b_last;
    K22ConvexHullNode **nodes_b_end;
} K22ConvexHull2D;

typedef struct K22PhysicsBodySerializer K22PhysicsBodySerializer;

typedef struct K22PhysicsBodySerializerVtbl {
    void *reserved_00[35];
    s32  (K22_THISCALL *get_serialize_size)(const K22PhysicsBodySerializer *self);
    void (K22_THISCALL *serialize_to_stream)(K22PhysicsBodySerializer *self, u8 **stream_cursor);
    void *reserved_94[2];
    s32  (K22_THISCALL *get_body_kind)(const K22PhysicsBodySerializer *self);
} K22PhysicsBodySerializerVtbl;

struct K22PhysicsBodySerializer {
    const K22PhysicsBodySerializerVtbl *lpVtbl;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsContactPool100, entries) == 0x18, "K22PhysicsContactPool100.entries mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBodyJointContainer, joint_ids_first) == 0x3C, "K22PhysicsBodyJointContainer.joint_ids_first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBodyJointContainer, joint_ids_last) == 0x40, "K22PhysicsBodyJointContainer.joint_ids_last mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHullColliderInfo, max_extent) == 0x4C, "K22ConvexHullColliderInfo.max_extent mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHullNode, collider_info) == 0x0C, "K22ConvexHullNode.collider_info mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHull2D, max_extent) == 0x10, "K22ConvexHull2D.max_extent mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHull2D, nodes_a_first) == 0x1C, "K22ConvexHull2D.nodes_a_first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHull2D, nodes_b_first) == 0x2C, "K22ConvexHull2D.nodes_b_first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBodySerializerVtbl, get_serialize_size) == 0x8C, "K22PhysicsBodySerializerVtbl.get_serialize_size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBodySerializerVtbl, serialize_to_stream) == 0x90, "K22PhysicsBodySerializerVtbl.serialize_to_stream mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBodySerializerVtbl, get_body_kind) == 0x9C, "K22PhysicsBodySerializerVtbl.get_body_kind mismatch");

struct K22ActiveNode;

/* Quarantined ODE / CRT prototypes verified in symbol_addrs.txt */
void K22_COM_CALL  crt_eh_vector_destructor_iterator(void *array_ptr, u32 elem_size, s32 count, void *dtor_fn);
void K22_THISCALL  mw_proc_0059f0d0(K22PhysicsContactPool100 *self);
void               mw_proc_00583bf0(void *ode_body, f32 force_x, f32 force_y, f32 force_z);
void               mw_proc_00583cd0(void *ode_body, s32 enable);
void               mw_proc_00583d40(void *ode_body, f32 force_x, f32 force_y, f32 force_z);
void               mw_proc_00584250(void *ode_world, f32 step_size);
void               mw_proc_00584270(void *ode_world, f32 step_size);
void               mw_proc_005842f0(void *ode_world, u32 iterations);
void               mw_proc_00584810(void *ode_body, f32 force_x, f32 force_y, f32 force_z);
void               mw_proc_005848b0(void *ode_body, f32 force_x, f32 force_y, f32 force_z, f32 pos_x, f32 pos_y, f32 pos_z);

/* Cross-module engine prototypes verified in symbol_addrs.txt */
char              *Acknex_ExecImpl(const AcknexTypesSTRING *str_obj);
void               Acknex_NoOpPortalHook(f32 *clip_a, f32 *clip_b);
bool               CMath_IsVectorNearlyZero(const K22Vec3f *vec);
f32                CMath_NormalizeVector3(K22Vec3f *vec);
f32                CMath_CrossProduct2D(const K22Vec2f *origin, const K22Vec2f *point_b, const K22Vec2f *point_c);
u8                 CRT_FreeFirstActiveNodeBuffer(struct K22ActiveNode **first, struct K22ActiveNode **last, u8 result_code);
s32                CPhysicsOde_FindJointIndex(u32 joint_id);
s32                CPhysicsOde_GetTotalCollidersSerializedSize(void);
s32                CPhysicsOde_GetTotalJointsSerializedSize(void);
void               CPhysicsOde_SerializeAllEntityCollidersToStream(u8 **stream_cursor);
void               CPhysicsOde_SerializeAllPhysicsJointsToStream(u8 **stream_cursor);

/* Module functions (physics/ode_containers_ops, 18) */
void K22_THISCALL     CPhysicsOde_PhysicsSetActiveAndPosition(K22PhysicsBody *self, u8 active_flag, f32 force_x, f32 force_y, f32 force_z);
void                  CPhysicsOde_Copy24ByteElements(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst);
void K22_THISCALL     CPhysicsOde_DestroyObjectPool100(K22PhysicsContactPool100 *self);
void K22_THISCALL     CPhysicsOde_PhysicsGetRotationMatrix(K22PhysicsGeom *self, OdeRigidbodyCoreK22TaggedMat3x3 *out_mat);
void                  CPhysicsOde_ConvertOdeTransformToMatrix4x4(const K22Vec3f *pos, const f32 *ode_rot, f64 *out_mat);
u32 K22_COM_CALL      CPhysicsOde_PhysicsThreadWorkerProc(void *thread_arg);
void *K22_THISCALL    CPhysicsOde_GetScriptTargetByVtbl30(void *target_obj);
K22PhysicsBody *K22_THISCALL CPhysicsOde_GetScriptTargetByVtbl2C(K22PhysicsGeom *geom);
K22Vec3d *K22_COM_CALL CPhysicsOde_AppendNVec3DoubleVectorRange(K22Vec3d *dst, u32 count, const K22Vec3d *value);
void K22_THISCALL     CPhysicsOde_PhysicsSetBoundingExtents(K22PhysicsBody *self, const K22Vec3f *force, const K22Vec3f *rel_pos);
void K22_THISCALL     CPhysicsOde_ApplyScaledPhysicsVector(K22PhysicsBody *self, const K22Vec3f *force_vec);
void K22_THISCALL     CPhysicsOde_PhysicsSetScaledPosition(K22PhysicsBody *self, const K22Vec3f *force_vec);
void K22_THISCALL     CPhysicsOde_RemovePhysicsObjectFromVector(K22PhysicsBodyJointContainer *self, u32 joint_id);
void K22_THISCALL     CPhysicsOde_ConvexHullFreeBuffers(K22ConvexHull2D *self);
u8   K22_THISCALL     CPhysicsOde_ConvexHullComputeMaxExtent(K22ConvexHull2D *self);
u32                   CPhysicsOde_ConvexHullCompareOrientation(const K22Vec3f *origin, const K22Vec3f *point_b, const K22Vec3f *point_c, u8 *out_collinear);
s32                   CPhysicsOde_CalculateSerializedPhysicsStateSize(void);
void                  CPhysicsOde_SerializePhysicsStateToStream(void *dst);

#endif /* K22_PHYSICS_ODE_CONTAINERS_OPS_H */

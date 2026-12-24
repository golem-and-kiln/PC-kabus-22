#ifndef K22_PHYSICS_ODE_CONTAINERS_EXT_H
#define K22_PHYSICS_ODE_CONTAINERS_EXT_H

/* =========================================================================
 * ODE Vector Containers, Trace Impact Dispatch, Heap Helpers & Hull Pruning
 * ========================================================================= */

#include "engine_globals.h"
#include "math/crt_memory.h"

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

#define K22_EVENT_PUSH_MSG               0x1000
#define K22_ENTITY_ENABLE_PUSH_BIT       0x10
#define K22_VEC24_MAX_COUNT              0x0AAAAAAAu
#define K22_INERTIA88_MAX_COUNT          0x02E8BA2Eu
#define K22_CONVEX_HULL_EPSILON          0.01f
#define K22_PHYS_INIT_COLLIDER_CAP       20U
#define K22_SPHERE_TREE_BROADPHASE_BYTES 64U
#define K22_SPHERE_TREE_MAX_RANGE        256.0f
#define K22_SPHERE_TREE_MID_RANGE        64.0f
#define K22_SPHERE_TREE_MIN_RANGE        8.0f

#pragma pack(push, 4)

typedef struct K22TraceHitRecord64 {
    AcknexTypesENTITY   *entity;
    void     *collider;
    void     *bsp_leaf;
    u8        is_passable_check;
    u8        pad_0x0d[3];
    f32       best_dist;
    u32       pad_0x14[3];
    K22Vec3f  box_extents;
    K22Vec3f  normal;
    u32       pad_0x38[2];
} K22TraceHitRecord64;

typedef struct K22TraceHitVec64 {
    u32                  allocator_pad;
    K22TraceHitRecord64 *first;
    K22TraceHitRecord64 *last;
    K22TraceHitRecord64 *end;
} K22TraceHitVec64;

typedef struct K22TraceQueryWork {
    u8       hit_payload[0x40];
    u8       hit_found;
    u8       pad_0x41;
    u8       pad_0x42[0x1E];
    u8       start_in_solid;
    u8       passable_hit_seen;
    u8       pad_0x62[0x26];
    AcknexTypesENTITY  *source_entity;
    K22Vec3f bounce_origin;
    u8       pad_0x98[0x14];
    u8       ignore_passable;
    u8       ignore_passents;
    u8       enable_push_event;
    u8       pad_0xaf[0x8D];
} K22TraceQueryWork;

typedef struct OdeContainersExtK22Record24 {
    u32 words[6];
} OdeContainersExtK22Record24;

typedef struct K22Record24Vec {
    u32          allocator_pad;
    OdeContainersExtK22Record24 *first;
    OdeContainersExtK22Record24 *last;
    OdeContainersExtK22Record24 *end;
} K22Record24Vec;

typedef struct K22Vec3dVec {
    u32       allocator_pad;
    K22Vec3d *first;
    K22Vec3d *last;
    K22Vec3d *end;
} K22Vec3dVec;

typedef struct K22InertiaCacheEntry {
    f64      mass_integral;
    K22Vec3d com_integral;
    K22Vec3d diag_integral;
    K22Vec3d offdiag_integral;
    u32      mesh_id;
    u32      pad_0x54;
} K22InertiaCacheEntry;

typedef struct K22InertiaCacheVec {
    u32                   allocator_pad;
    K22InertiaCacheEntry *first;
    K22InertiaCacheEntry *last;
    K22InertiaCacheEntry *end;
} K22InertiaCacheVec;

typedef struct K22PhysicsBodyJointVecView {
    u8              pad_0x00[0x38];
    K22Uint32Vector attached_joints;
} K22PhysicsBodyJointVecView;

typedef struct K22Vec3fPtrVec {
    u32        allocator_pad;
    K22Vec3f **first;
    K22Vec3f **last;
    K22Vec3f **end;
} K22Vec3fPtrVec;

typedef struct K22ConvexHullBuilder2D {
    K22Vec3f      origin;
    u32           pad_0x0c;
    f32           extent_neg_one;
    u32           pad_0x14;
    K22Vec3fPtrVec active_pts;
    K22Vec3fPtrVec pruned_pts;
} K22ConvexHullBuilder2D;

typedef u8 (*K22TraceHitPred)(
    const K22TraceHitRecord64 *lhs,
    const K22TraceHitRecord64 *rhs);

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22TraceHitRecord64) == 0x40, "K22TraceHitRecord64 must be 64 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceHitRecord64, is_passable_check) == 0x0C, "K22TraceHitRecord64.is_passable_check mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceHitRecord64, best_dist) == 0x10, "K22TraceHitRecord64.best_dist mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceHitRecord64, normal) == 0x2C, "K22TraceHitRecord64.normal mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22TraceQueryWork) == 0x13C, "K22TraceQueryWork must be 316 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceQueryWork, hit_found) == 0x40, "K22TraceQueryWork.hit_found mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceQueryWork, passable_hit_seen) == 0x61, "K22TraceQueryWork.passable_hit_seen mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceQueryWork, source_entity) == 0x88, "K22TraceQueryWork.source_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceQueryWork, bounce_origin) == 0x8C, "K22TraceQueryWork.bounce_origin mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceQueryWork, ignore_passable) == 0xAC, "K22TraceQueryWork.ignore_passable mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceQueryWork, ignore_passents) == 0xAD, "K22TraceQueryWork.ignore_passents mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceQueryWork, enable_push_event) == 0xAE, "K22TraceQueryWork.enable_push_event mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(OdeContainersExtK22Record24) == 0x18, "K22Record24 must be 24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22InertiaCacheEntry) == 0x58, "K22InertiaCacheEntry must be 88 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsBodyJointVecView, attached_joints) == 0x38, "K22PhysicsBodyJointVecView.attached_joints mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHullBuilder2D, active_pts) == 0x18, "K22ConvexHullBuilder2D.active_pts mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHullBuilder2D, pruned_pts) == 0x28, "K22ConvexHullBuilder2D.pruned_pts mismatch");

/* Cross-module prototypes verified in symbol_addrs.txt */
void      CMath_Vec3Negate(const K22Vec3f *src, K22Vec3f *dst);
bool      CMath_Vector3IsEqualWithinEpsilon(const K22Vec3f *vec_a, const K22Vec3f *vec_b, const f32 *epsilon);
void      CCollisionBsp_SyncTraceHitAndBounceVectorsToScriptGlobals(K22Vec3f normal, const K22Vec3f *hit_pos);
u32       CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);
void      CWorldEntityMgr_HeapSiftDown(
    K22TraceHitRecord64 *heap,
    s32 hole_idx,
    s32 bottom_idx,
    K22TraceHitRecord64 item,
    K22TraceHitPred pred);
void      CWorldEntityMgr_CopyElements24(void *dst, u32 count, const void *src);
void     *CWorldEntityMgr_AppendVertexData24(void *dst, u32 count, const void *src);
void      CWorldEntityMgr_CopyElements64(K22TraceHitRecord64 *dst, u32 count, const K22TraceHitRecord64 *src);
void      CWorldEntityMgr_InsertStruct64VectorRange(
    K22TraceHitVec64 *vec,
    K22TraceHitRecord64 *pos,
    u32 count,
    const K22TraceHitRecord64 *item);
void K22_THISCALL CPhysicsOde_ClearPhysicsContactLists(void *contact_list);
s32  K22_THISCALL CPhysicsOde_GetVec3DoubleVectorSize(const void *vec);
void      CPhysicsOde_FillVec3DoubleVectorRange(void *first, void *last, const void *value_ptr);
void      CPhysicsOde_CopyVec3DoubleVectorForward(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst);
void      CPhysicsOde_CopyVec3DoubleVectorBackward(const void *first, const void *last, void *dst_end);
void      CPhysicsOde_Copy24ByteElements(const void *first, const void *last, void *dst);
void      CPhysicsOde_ThrowVertex44VectorTooLongError(void);
void      CPhysicsOde_ThrowPolyhedronVectorLengthError(void);
s32  K22_THISCALL CPhysicsOde_GetPolyhedronPropsVectorSize(const K22InertiaCacheVec *vec);
void      CPhysicsOde_FillPolyhedronPropsVectorRange(
    K22InertiaCacheEntry *first,
    K22InertiaCacheEntry *last,
    const K22InertiaCacheEntry *value_ptr);
void      CPhysicsOde_CopyBackwardPolyhedronPropsVectorRange(
    const K22InertiaCacheEntry *first,
    const K22InertiaCacheEntry *last,
    K22InertiaCacheEntry *dst_end);
void      CPhysicsOde_CopyVec3DoubleVectorRange(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst);
void      CPhysicsOde_FillNVec3DoubleVectorRange(K22Vec3d *dst, u32 count, const K22Vec3d *value_ptr);
K22Vec3d *K22_COM_CALL CPhysicsOde_AppendNVec3DoubleVectorRange(
    K22Vec3d *dst,
    u32 count,
    const K22Vec3d *value_ptr);
K22InertiaCacheEntry *CPhysicsOde_CopyInertiaCache88Range(
    const K22InertiaCacheEntry *first,
    const K22InertiaCacheEntry *last,
    K22InertiaCacheEntry *dst);
void      CPhysicsOde_FillInertiaCache88Range(
    K22InertiaCacheEntry *dst,
    u32 count,
    const K22InertiaCacheEntry *value_ptr);
K22InertiaCacheEntry *K22_THISCALL CPhysicsOde_AppendNPolyhedronPropsVectorRange(
    K22InertiaCacheVec *self,
    K22InertiaCacheEntry *dst,
    u32 count,
    const K22InertiaCacheEntry *value_ptr);
s32       CPhysicsOde_FindJointIndex(u32 joint_id);
void K22_THISCALL CPhysicsOde_ReserveColliderVector(K22Uint32Vector *vec, u32 new_cap);
void *K22_THISCALL CPhysicsOde_InitSphereTreeBroadphase(
    void *self,
    s32 grid_shift,
    f32 max_range,
    f32 mid_range,
    f32 min_range);
u32       CPhysicsOde_ConvexHullCompareOrientation(
    const K22Vec3f *origin,
    const K22Vec3f *pt_a,
    const K22Vec3f *pt_b,
    u8 *out_collinear);

/* Module functions (physics/ode_containers_ext) */
u8                CPhysicsOde_DispatchEntityImpactEvent(
    const K22TraceHitRecord64 *hit,
    K22TraceQueryWork *work);
void              CPhysicsOde_HeapSort64Range(
    K22TraceHitRecord64 *first,
    K22TraceHitRecord64 *last,
    K22TraceHitPred pred);
void              CPhysicsOde_HeapPushOrBuild64(
    K22TraceHitRecord64 *first,
    K22TraceHitRecord64 *last,
    K22TraceHitPred pred);
u8                CPhysicsOde_FreeFirstAllocatedBuffer(void **first, void **last, u8 unused_flag);
void              CPhysicsOde_ThrowVectorTooLongLengthError(void);
u8   K22_THISCALL CPhysicsOde_InitDwordVectorWithCapacity(K22Uint32Vector *vec, u32 capacity);
void K22_THISCALL CPhysicsOde_ReserveDwordVectorCapacity(K22Uint32Vector *vec, u32 new_cap);
void K22_THISCALL CPhysicsOde_InsertDwordVectorRange(
    K22Uint32Vector *vec,
    u32 *where,
    u32 count,
    const u32 *value_ptr);
void K22_THISCALL CPhysicsOde_InsertVec3DoubleVectorRange(
    K22Vec3dVec *vec,
    K22Vec3d *where,
    u32 count,
    const K22Vec3d *value_ptr);
void K22_THISCALL CPhysicsOde_InsertStruct24VectorRange(
    K22Record24Vec *vec,
    OdeContainersExtK22Record24 *where,
    u32 count,
    const OdeContainersExtK22Record24 *value_ptr);
void K22_THISCALL CPhysicsOde_InsertStruct88VectorRange(
    K22InertiaCacheVec *vec,
    K22InertiaCacheEntry *where,
    u32 count,
    const K22InertiaCacheEntry *value_ptr);
void K22_THISCALL CPhysicsOde_PushBackDwordVector(K22Uint32Vector *vec, const u32 *value_ptr);
void K22_THISCALL CPhysicsOde_AddPhysicsObjectToVector(
    K22PhysicsBodyJointVecView *self,
    u32 joint_id);
void K22_THISCALL CPhysicsOde_PushTraceHitResult64(
    K22TraceHitVec64 *vec,
    const K22TraceHitRecord64 *hit_record);
void K22_THISCALL CPhysicsOde_VectorInsertElement24(
    K22Record24Vec *vec,
    OdeContainersExtK22Record24 **out_iter,
    OdeContainersExtK22Record24 *pos,
    const OdeContainersExtK22Record24 *item);
void              CPhysicsOde_InitializePhysicsCollisionSystem(void);
void K22_THISCALL CPhysicsOde_ResizeVec3DoubleVector(
    K22Vec3dVec *vec,
    u32 new_size,
    K22Vec3d fill_val);
void K22_THISCALL CPhysicsOde_PruneDuplicateConvexHullIndices(K22ConvexHullBuilder2D *self);

#endif /* K22_PHYSICS_ODE_CONTAINERS_EXT_H */

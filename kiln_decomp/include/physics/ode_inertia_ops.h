#ifndef K22_PHYSICS_ODE_INERTIA_OPS_H
#define K22_PHYSICS_ODE_INERTIA_OPS_H

/* =========================================================================
 * ODE Polyhedron Volume/Inertia Integration, Tensor Conversion & Vector Ops
 * ========================================================================= */

#include "physics/ode_inertia_core.h"
#include "math/crt_string.h"

#define K22_INERTIA_PIVOT_EPSILON_F     0.0001f
#define K22_INERTIA_TENSOR_DIAG_EPS     0.001
#define K22_INERTIA_AXIS_COUNT          3
#define K22_INERTIA_LEN_ERR_STR_LEN     18U
#define K22_INERTIA_VTBL_OFFSET_GET_ENT 0x70U

#pragma pack(push, 4)

typedef struct K22PhysicsInertiaState {
    u8                 pad_0x000[0x474];
    f64                pa;
    f64                fa;
    f64                pbb;
    f64                fc;
    f64                fcc;
    f64                p1;
    f64                fbbc;
    f64                faa;
    f64                pb;
    f64                faaa;
    f64                paab;
    f64                faab;
    f64                fb;
    f64                pab;
    s32                axis_a;
    u32                pad_0x4e8;
    f64                paa;
    f64                fcca;
    f64                fbb;
    s32                axis_b;
    u32                pad_0x508;
    f64                pbbb;
    f64                paaa;
    s32                axis_c;
    u32                pad_0x520;
    f64                fbbb;
    f64                pabb;
    f64                fccc;
    u32                pad_0x53c;
    OdeInertiaCoreK22InertiaCacheVec inertia_cache;
} K22PhysicsInertiaState;

typedef struct K22ConvexHull2DState {
    u8         pad_0x00[0x1C];
    K22Vec2f **pts_begin;
    K22Vec2f **pts_end;
} K22ConvexHull2DState;

typedef struct OdeInertiaOpsK22InertiaEntity {
    u8          pad_0x000[0x488];
    const void *asset;
} OdeInertiaOpsK22InertiaEntity;

typedef struct OdeInertiaOpsK22InertiaGeom K22InertiaGeom;

typedef struct OdeInertiaOpsK22InertiaGeomVtbl {
    void *reserved_00[28];
    OdeInertiaOpsK22InertiaEntity *(K22_THISCALL *get_entity)(K22InertiaGeom *self);
} OdeInertiaOpsK22InertiaGeomVtbl;

struct OdeInertiaOpsK22InertiaGeom {
    const OdeInertiaOpsK22InertiaGeomVtbl *lpVtbl;
};

typedef struct OdeInertiaOpsK22InertiaCollider {
    s32             entity_handle;
    K22InertiaGeom *primary_geom;
    K22InertiaGeom *secondary_geom;
    u8              use_primary;
    u8              pad_0x0d[3];
} OdeInertiaOpsK22InertiaCollider;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsInertiaState, pa) == 0x474, "K22PhysicsInertiaState.pa mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsInertiaState, p1) == 0x49C, "K22PhysicsInertiaState.p1 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsInertiaState, paab) == 0x4C4, "K22PhysicsInertiaState.paab mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsInertiaState, axis_a) == 0x4E4, "K22PhysicsInertiaState.axis_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsInertiaState, axis_b) == 0x504, "K22PhysicsInertiaState.axis_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsInertiaState, axis_c) == 0x51C, "K22PhysicsInertiaState.axis_c mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsInertiaState, fccc) == 0x534, "K22PhysicsInertiaState.fccc mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsInertiaState, inertia_cache) == 0x540, "K22PhysicsInertiaState.inertia_cache mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHull2DState, pts_begin) == 0x1C, "K22ConvexHull2DState.pts_begin mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ConvexHull2DState, pts_end) == 0x20, "K22ConvexHull2DState.pts_end mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeInertiaOpsK22InertiaEntity, asset) == 0x488, "K22InertiaEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeInertiaOpsK22InertiaGeomVtbl, get_entity) == K22_INERTIA_VTBL_OFFSET_GET_ENT, "K22InertiaGeomVtbl.get_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(OdeInertiaOpsK22InertiaCollider, use_primary) == 0x0C, "K22InertiaCollider.use_primary mismatch");

/* Cross-module engine prototypes verified in symbol_addrs.txt */
void *K22_THISCALL CPhysicsOde_LookupRigidBodyByContextId(void *self_ptr);
void               CWorldEntityMgr_CopyVertexRecords44(void *dst, u32 count, const void *src);
void              *CWorldEntityMgr_AppendVertexData44(void *dst, u32 count, const void *src);
void K22_THISCALL  CWorldEntityMgr_EraseRange44(
    K22InertiaVertex44Vec *vec,
    K22InertiaVertex44 **out_iter,
    K22InertiaVertex44 *first,
    K22InertiaVertex44 *last);
void K22_THISCALL  CPhysicsOde_InsertStruct88VectorRange(
    OdeInertiaCoreK22InertiaCacheVec *self,
    OdeInertiaCoreK22InertiaCacheEntry *pos,
    u32 count,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val);

/* Module functions (physics/ode_inertia_ops, 18) */
OdeInertiaCoreK22InertiaCacheEntry *CPhysicsOde_CopyInertiaCache88Range(
    const OdeInertiaCoreK22InertiaCacheEntry *first,
    const OdeInertiaCoreK22InertiaCacheEntry *last,
    OdeInertiaCoreK22InertiaCacheEntry *dst);
K22PolyFace56        *CPhysicsOde_CopyPolyhedronFacesRange(
    const K22PolyFace56 *first,
    const K22PolyFace56 *last,
    K22PolyFace56 *dst);
s32  K22_THISCALL     CPhysicsOde_ConvexHullFindPivotVertex(const K22ConvexHull2DState *self);
void                  CPhysicsOde_IntegratePolygonFaceMassMoments(const K22PolyFace56 *face);
void                  CPhysicsOde_CatchConstructVertex44Vector(K22PolyVectorBase *vec);
K22PolyFace56        *K22_THISCALL CPhysicsOde_AppendNPolyFace56VectorRange(
    K22PolyFace56Vec *self,
    K22PolyFace56 *dst,
    u32 count,
    const K22PolyFace56 *fill_val);
OdeInertiaCoreK22InertiaCacheEntry *K22_THISCALL CPhysicsOde_AppendNPolyhedronPropsVectorRange(
    OdeInertiaCoreK22InertiaCacheVec *self,
    OdeInertiaCoreK22InertiaCacheEntry *dst,
    u32 count,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val);
void                  CPhysicsOde_ConvertMassIntegralsToComAndInertiaTensor(
    const K22PolyMassIntegrals *integrals,
    f32 mass,
    const K22Vec3f *com_offset,
    K22InertiaTensor3x3 *out_inertia);
void                  CPhysicsOde_ProjectFaceVolumeIntegrals3D(const K22PolyFace56 *face);
s32                   CPhysicsOde_FindCachedMeshInertiaIndex(void *body);
void                  CPhysicsOde_ComputePolyhedronVolumeAndInertia(
    const K22PolyhedronMeshData *poly,
    K22PolyMassIntegrals *out_integrals);
void                  CPhysicsOde_ThrowVertex44VectorTooLongError(void);
void                  CPhysicsOde_ThrowPolyhedronVectorLengthError(void);
void K22_THISCALL     CPhysicsOde_ConstructVertex44VectorWithPrototype(
    K22InertiaVertex44Vec *self,
    u32 count,
    const K22InertiaVertex44 *fill_val);
void K22_THISCALL     CPhysicsOde_InsertVertex44VectorRange(
    K22InertiaVertex44Vec *self,
    K22InertiaVertex44 *pos,
    u32 count,
    const K22InertiaVertex44 *fill_val);
void K22_THISCALL     CPhysicsOde_InsertPolyFace56VectorRange(
    K22PolyFace56Vec *self,
    K22PolyFace56 *pos,
    u32 count,
    const K22PolyFace56 *fill_val);
void K22_THISCALL     CPhysicsOde_InsertInertiaCache88Element(
    OdeInertiaCoreK22InertiaCacheVec *self,
    OdeInertiaCoreK22InertiaCacheEntry **out_iter,
    OdeInertiaCoreK22InertiaCacheEntry *pos,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val);
void K22_THISCALL     CPhysicsOde_ResizeVertex44Vector(
    K22InertiaVertex44Vec *self,
    u32 new_size,
    K22InertiaVertex44 fill_val);

#endif /* K22_PHYSICS_ODE_INERTIA_OPS_H */

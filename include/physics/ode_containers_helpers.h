#ifndef K22_PHYSICS_ODE_CONTAINERS_HELPERS_H
#define K22_PHYSICS_ODE_CONTAINERS_HELPERS_H

/* =========================================================================
 * ODE Convex Hull Compaction, Trace Hit Resolution & Physics Stream Loading
 * ========================================================================= */

#include "physics/ode_containers_ext.h"

#define K22_HULL_CROSS_EPSILON          0.0001f
#define K22_HULL_MIN_POINTS             4
#define K22_HULL_STACK_MIN_SIZE         2
#define K22_PHYS_BODY_KIND_WATER        2
#define K22_PHYS_BODY_OBJECT_BYTES      0x54U
#define K22_WATER_SIM_OBJECT_BYTES      0x78U
#define K22_TRACE_INIT_BEST_DIST        (-2212.0f)
#define K22_TRACE_DEFAULT_BOX_XZ        22.0f
#define K22_TRACE_DEFAULT_BOX_Y         12.0f
#define K22_ENTITY_ENABLE_STUCK_BIT     0x08
#define K22_EVENT_STUCK_MSG             0x0C00

#pragma pack(push, 4)

typedef struct K22DeserializableBody K22DeserializableBody;

typedef struct K22DeserializableBodyVtbl {
    void *reserved_00[37];
    void  (K22_THISCALL *deserialize)(K22DeserializableBody *self, const u8 **stream_cursor);
} K22DeserializableBodyVtbl;

struct K22DeserializableBody {
    const K22DeserializableBodyVtbl *lpVtbl;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22DeserializableBodyVtbl, deserialize) == 0x94, "K22DeserializableBodyVtbl.deserialize mismatch");

/* Cross-module prototypes verified in symbol_addrs.txt */
u8        CPhysicsOde_DestroyFirstColliderInRange(void *first, void *last, u8 unused_flag);
void K22_THISCALL CPhysicsOde_ResizeColliderVector(K22Uint32Vector *vec, u32 new_count, void *fill_val);
void K22_THISCALL CPhysicsOde_DestroySphereTreeBroadphase(void *self);
void K22_THISCALL CWorldEntityMgr_ResizeVector64(
    K22TraceHitVec64 *vec,
    u32 new_size,
    K22TraceHitRecord64 fill_item);
u8   K22_THISCALL CPhysicsOde_ConvexHullComputeMaxExtent(K22ConvexHullBuilder2D *self);
s32  K22_THISCALL CPhysicsOde_ConvexHullFindPivotVertex(K22ConvexHullBuilder2D *self);
void      CPhysicsOde_DeserializeAllEntityCollidersFromStream(const u8 **stream_cursor);
void K22_THISCALL CPhysicsOde_ReserveRigidBodyVectorCapacity(K22Uint32Vector *vec, u32 new_cap);
void *K22_THISCALL CPhysicsOde_ConstructDefaultPhysicsBodyObject(void *self);
void *K22_THISCALL CWaterSim_ConstructWaterRippleSimulator(void *self, u32 entity_id);
void K22_THISCALL CPhysicsOde_InsertContactClusterVectorRange(
    K22Uint32Vector *vec,
    u32 *pos,
    u32 count,
    const u32 *fill_val);
void      CPhysicsOde_DeserializePhysicsJointsFromStream(const u8 **stream_cursor);
void      CPhysicsOde_IntrosortContactRecords64(
    K22TraceHitRecord64 *first,
    K22TraceHitRecord64 *last,
    s32 depth_limit,
    K22TraceHitPred pred);

/* Module functions (physics/ode_containers_helpers) */
void K22_THISCALL CPhysicsOde_CompactConvexHullFeatureIndices(K22ConvexHullBuilder2D *self);
void              CPhysicsOde_ShutdownPhysicsCollisionSystem(void);
void              CPhysicsOde_ResetGlobalTraceHitState(void);
void K22_THISCALL CPhysicsOde_ConvexHullCompute2D(K22ConvexHullBuilder2D *self);
void              CPhysicsOde_DeserializePhysicsStateFromStream(const void *src);
void              CPhysicsOde_ResolveClosestTraceHit(K22TraceQueryWork *work);

#endif /* K22_PHYSICS_ODE_CONTAINERS_HELPERS_H */

#ifndef K22_COLLISION_TRACE_SWEEP_OPS_H
#define K22_COLLISION_TRACE_SWEEP_OPS_H

/* =========================================================================
 * Collision Trace Sweep Initialization, BSP PVS Traversal & Query Execution
 * ========================================================================= */

#include "collision/bsp_colliders_ext.h"

#define K22_CMOVE_DIR_AXIS_SNAP_EPS        0.02f
#define K22_CMOVE_HIT_BACKOFF_EPS          0.02f
#define K22_CMOVE_STEP_ZERO_EPS            0.0f
#define K22_CTRACE_MIN_RAY_LENGTH          1.0e-4f

#define K22_CTRACE_FLAG_ACTIVATE_SHOOT     (1U << 10)
#define K22_CTRACE_FLAG_ACTIVATE_SONAR     (1U << 11)
#define K22_CTRACE_FLAG_USE_POLYGON        (1U << 12)
#define K22_CTRACE_FLAG_USE_BOX            (1U << 13)
#define K22_CTRACE_FLAG_SCAN_TEXTURE       (1U << 14)
#define K22_CTRACE_FLAG_IGNORE_CONTENT     (1U << 16)
#define K22_CTRACE_FLAG_IGNORE_ME          (1U << 0)
#define K22_CTRACE_FLAG_IGNORE_YOU         (1U << 1)
#define K22_CTRACE_FLAG_IGNORE_PASSENTS    (1U << 2)
#define K22_CTRACE_FLAG_IGNORE_PASSABLE    (1U << 3)
#define K22_CTRACE_FLAG_IGNORE_PUSH        (1U << 4)
#define K22_CTRACE_FLAG_IGNORE_MODELS      (1U << 5)
#define K22_CTRACE_FLAG_IGNORE_SPRITES     (1U << 6)
#define K22_CTRACE_FLAG_IGNORE_MAPS        (1U << 7)
#define K22_CTRACE_FLAG_IGNORE_WORLD       (1U << 8)
#define K22_CTRACE_FLAG_ENABLE_GLIDE       (1U << 9)
#define K22_CTRACE_DEFAULT_SURFACE_MASK    0x80U

#define K22_BSP_TEST_POINT_SOLID_CODE      (-126)
#define K22_BSP_PVS_LEAF_BIT_COUNT         8
#define K22_BSP_PVS_ALL_VISIBLE_BYTE       0xFFU
#define K22_CTRACE_BOX_EXTENT_SCALE_HALF   0.5f

#define K22_CTRACE_MESH_HIT_BIT            (1U << 4)
#define K22_CTRACE_ENT_MASK_SHIFT_BITS     1
#define K22_CTRACE_MASK_MODELS_BIT         (1U << 7)
#define K22_CTRACE_MASK_PASSABLE_BIT       (1U << 4)
#define K22_CTRACE_MASK_STATIC_BITS        (0x60U)
#define K22_CTRACE_SURFACE_INFO_DWORDS     6

#pragma pack(push, 4)

typedef struct K22BspLeafIdVector {
    u32  reserved_00;
    s32 *first;
    s32 *last;
    s32 *end;
} K22BspLeafIdVector;

typedef struct K22ColliderNodeVector {
    u32                  reserved_00;
    K22TraceTargetNode **first;
    K22TraceTargetNode **last;
    K22TraceTargetNode **end;
} K22ColliderNodeVector;

#pragma pack(pop)

/* Cross-module function prototypes */
extern void        CPhysicsOde_ResetGlobalTraceHitState(void);
extern void        CPhysicsOde_ResolveClosestTraceHit(K22SweptTraceWork *work);
extern void        CPhysicsOde_RecordCollisionHitResult(
    void             *target_node_or_leaf,
    K22SpatialEntity *hit_entity,
    WmbLoaderK22WmbSurface    *hit_surface,
    u8                is_passable);
extern K22TraceTargetNode *CPhysicsOde_FindColliderByEntityId(u32 collider_id);
extern s32  K22_FASTCALL CBspCollisionTree_TestPointContents(void *bsp_tree, s32 node_idx, const K22Vec3f *point);
extern s32        *CCollisionBsp_FindBspLeafForPointInModel(const K22Vec3f *point, void *bsp_model);
extern u8         *CCollisionBsp_Thunk_DecompressLeafPvs(void *leaf_ptr, void *bsp_model);
extern u8   K22_THISCALL CCollisionBsp_TestAABBOverlap(const K22Aabb *self, const K22Aabb *other);
extern s32  K22_THISCALL CCollisionBsp_FindClosestMeshVertexIndex(K22TraceTargetCollider *collider, const K22Vec3f *local_pos);
extern u8          CCollisionBsp_CanEntityCollideWithTerrain(K22TraceTargetCollider *collider, K22SweptTraceWork *work);
extern void K22_THISCALL Acknex_ExportTraceHitResultToScriptVars(K22SweptTraceWork *work);
extern f32         Acknex_UpdateTraceCollisionMargin(f32 value);
extern void        CMath_GenerateRandomVarVec3(const K22Vec3f *src_vec, var *dst_var_vec);
extern void        CWorldEntityMgr_UpdateEntityDynamicShadowAndDecal(K22SweptTraceWork *work, f32 ray_length);
extern void K22_THISCALL CPhysicsOde_PushBackDwordVector(K22BspLeafIdVector *vec, const s32 *value_ptr);
extern void K22_THISCALL CPhysicsOde_ResizeColliderVector(K22ColliderNodeVector *vec, u32 new_count, void *fill_val);
extern void        CCollisionBsp_ValidateAndAppendBspTriangle(
    K22BspIndexVector *index_vec,
    u32                idx0,
    u32                idx1,
    u32                idx2);
extern void        mw_proc_00585030(void *ode_geom);

/* Module functions (8) */
void               CCollisionBsp_ExecuteSingleCMoveSweepStep(
    K22SweptTraceWork *work,
    const K22Vec3f    *start_pos,
    f32                step_length,
    K22Vec3f          *move_dir,
    K22SpatialEntity  *ignore_entity,
    u8                 export_to_script,
    u8                 commit_entity_pos);
void               CCollisionBsp_CollideTraceAgainstBspLeaf(K22SweptTraceWork *work, s32 leaf_index);
void               CCollisionBsp_CollideSweptTraceAgainstTerrain(
    K22SweptTraceWork      *work,
    K22TraceTargetCollider *collider,
    K22TraceTargetNode     *target_node);
void K22_THISCALL  CCollisionBsp_InitCTraceQueryFlagsAndBounds(K22SweptTraceWork *self);
void               CCollisionBsp_CollideTraceAgainstBspLeafIfAABBOverlaps(
    K22SweptTraceWork *work,
    const K22Aabb     *query_bounds,
    s32                leaf_index,
    u8                 track_visited);
void               CCollisionBsp_CollideSweptTraceAgainstBspPvs(K22SweptTraceWork *work);
f32                CCollisionBsp_ExecuteNewCTraceCollisionQuery(K22SweptTraceWork *work);
void               CCollisionBsp_ExtractBspFacesIntoTriMeshArrays(
    WmbLoaderK22WmbSurface     **surfaces,
    s32                 surface_count,
    BspCollidersExtK22BspLeafCollider *out_collider,
    s32                 leaf_index);

#endif /* K22_COLLISION_TRACE_SWEEP_OPS_H */

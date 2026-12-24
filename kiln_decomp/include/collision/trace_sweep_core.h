#ifndef K22_COLLISION_TRACE_SWEEP_CORE_H
#define K22_COLLISION_TRACE_SWEEP_CORE_H

/* =========================================================================
 * Collision Trace Sweep Core, Ray-Pick & Sliding Movement Interfaces
 * ========================================================================= */

#include "engine_globals.h"
#include "engine_api.h"
#include "types/math.h"
#include "types/collision.h"
#include "types/entity.h"
#include "entity/entity_state_core.h"
#include "entity/entity_spatial_ops.h"
#include "vfs/wmb_loader.h"

#if defined(__i386__) || defined(_M_IX86)
#ifndef K22_THISCALL
#define K22_THISCALL __thiscall
#endif
#ifndef K22_STDCALL
#define K22_STDCALL __stdcall
#endif
#ifndef K22_FASTCALL
#define K22_FASTCALL __fastcall
#endif
#else
#ifndef K22_THISCALL
#define K22_THISCALL
#endif
#ifndef K22_STDCALL
#define K22_STDCALL
#endif
#ifndef K22_FASTCALL
#define K22_FASTCALL
#endif
#endif

#define K22_PICK_MAX_MESH_HITS             16U
#define K22_PICK_VIEWPORT_CENTER_SCALE     0.5f
#define K22_PICK_VIEWPORT_INV_FAR          1.0f
#define K22_PICK_DEPTH_MAX_FLOAT           1000000.0f
#define K22_PICK_INVW_SCALE                2147483648.0f
#define K22_PICK_RAY_EPSILON               1.0e-4f
#define K22_PICK_BARY_EPSILON              1.0e-4f

#define K22_SLIDE_FRICTION_PROJ_SCALE      1.01
#define K22_SLIDE_EPSILON_FACTOR           0.2
#define K22_SLIDE_BOUNCE_THRESHOLD         0.01f
#define K22_SLIDE_STEP_CLEAR_THRESHOLD     0.01f
#define K22_SLIDE_MAX_ITERATIONS           3
#define K22_TRACE_DEFAULT_BOX_HALF_EXTENT  32.0f
#define K22_TRACE_RAY_MIN_LEN_EPS          0.0001f
#define K22_TRACE_RAY_AABB_FALLBACK_HALF   16.0f
#define K22_TRACE_SONAR_SCALE_NEG          -1024.0f
#define K22_TRACE_TEX_COLOR_CLAMP_MAX      0x0003FC00
#define K22_TRACE_SONAR_MIN_VALID_Z        -1024

#define K22_TRACE_ENT_FLAG_HAS_POLY        (1U << 2)
#define K22_TRACE_ENT_FLAG_IS_WORLD        (1U << 4)
#define K22_TRACE_ENT_FLAG_HAS_TERRAIN     (1U << 7)
#define K22_TRACE_ENT_ASSET_MASK           0xE0U
#define K22_TRACE_ENT_FILTER_MASK          0xF0U

#define K22_TRACE_MODE_USE_POLYGON         (1U << 13)
#define K22_TRACE_MODE_IGNORE_ME           (1U << 0)
#define K22_TRACE_MODE_IGNORE_YOU          (1U << 1)
#define K22_TRACE_MODE_IGNORE_PASSABLE     (1U << 2)
#define K22_TRACE_MODE_IGNORE_PASSENTS     (1U << 3)
#define K22_TRACE_MODE_IGNORE_PUSH         (1U << 4)
#define K22_TRACE_MODE_IGNORE_MODELS       (1U << 5)
#define K22_TRACE_MODE_IGNORE_SPRITES      (1U << 6)
#define K22_TRACE_MODE_IGNORE_MAPS         (1U << 7)
#define K22_TRACE_MODE_IGNORE_WORLD        (1U << 8)
#define K22_TRACE_MODE_ENABLE_GLIDE        (1U << 9)
#define K22_TRACE_MODE_SCAN_SONAR          (1U << 13)
#define K22_TRACE_MODE_ACTIVATE_SHOOT      (1U << 10)
#define K22_TRACE_MODE_ACTIVATE_SONAR      (1U << 11)
#define K22_TRACE_MODE_USE_BOX             (1U << 14)
#define K22_TRACE_MODE_SCAN_TEXTURE        (1U << 16)
#define K22_TRACE_MODE_IGNORE_CONTENT      (1U << 24)

#define K22_TRACE_HIT_START_IN_SOLID       (1U << 0)
#define K22_TRACE_HIT_MODEL_OR_SPRITE      (1U << 1)
#define K22_TRACE_HIT_WORLD_SUB            (1U << 2)
#define K22_TRACE_HIT_WORLD_SOLID          (1U << 3)
#define K22_TRACE_HIT_PASSABLE             (1U << 4)
#define K22_TRACE_HIT_CONTENT_PASSABLE     (1U << 5)
#define K22_TRACE_HIT_MAP_ENTITY           (1U << 6)
#define K22_TRACE_HIT_WORLD_OR_PASSABLE    (1U << 7)
#define K22_TRACE_HIT_SOLID_MASK           (K22_TRACE_HIT_START_IN_SOLID | K22_TRACE_HIT_MODEL_OR_SPRITE)
#define K22_TRACE_HIT_PASSABLE_WORLD_MASK  (K22_TRACE_HIT_CONTENT_PASSABLE | K22_TRACE_HIT_WORLD_OR_PASSABLE)

#define K22_TRACE_TEX_ALPHA_FLAG           (1U << 16)
#define K22_TRACE_TEX_WATER_FLAG           (1U << 17)
#define K22_TRACE_PICK_LOCK_READONLY       0U
#define K22_TRACE_VIEW_RENDER_READY_BIT    (1U << 0)

#define K22_MOVE_MODE_GLIDE_DEFAULT_ON     (1U << 9)
#define K22_MOVE_MODE_USE_BOX              (1U << 10)
#define K22_MOVE_MODE_IGNORE_MODELS        (1U << 11)
#define K22_MOVE_MODE_IGNORE_PASSABLE      (1U << 12)
#define K22_MOVE_MODE_IGNORE_PASSENTS      (1U << 13)
#define K22_MOVE_MODE_IGNORE_PUSH          (1U << 14)
#define K22_MOVE_MODE_IGNORE_MAPS          (1U << 15)
#define K22_MOVE_MODE_IGNORE_SPRITES       (1U << 16)
#define K22_MOVE_MODE_IGNORE_WORLD         (1U << 17)
#define K22_MOVE_MODE_IGNORE_CONTENT       (1U << 18)
#define K22_MOVE_MODE_IGNORE_YOU           (1U << 19)
#define K22_MOVE_MODE_IGNORE_ME            (1U << 20)
#define K22_MOVE_MODE_GLIDE                (1U << 21)
#define K22_MOVE_MODE_PASS_ME              (1U << 22)
#define K22_MOVE_MODE_USE_POLYGON          (1U << 23)
#define K22_MOVE_MODE_ENABLE_DEBUG         (1U << 24)
#define K22_MOVE_MODE_NO_STEP_UP           (1U << 25)
#define K22_MOVE_MODE_HIT_ENTITY_ONLY      (1U << 26)
#define K22_MOVE_MODE_SKIP_TRACE_MASK      0x01010000U
#define K22_MOVE_MODE_SCAN_TEX_SHIFT       0U
#define K22_EVENT_BLOCK_CODE               0x0400U
#define K22_EVENT_ENTITY_CODE              0x0800U
#define K22_EVENT_STUCK_CODE               0x0C00U
#define K22_EVENT_PUSH_CODE                0x1000U
#define K22_EVENT_IMPACT_CODE              0x1400U
#define K22_EVENT_FRICTION_CODE            0x1800U
#define K22_EVENT_SHOOT_CODE               0x2400U
#define K22_EVENT_SCAN_CODE                0x2800U
#define K22_EVENT_SONAR_CODE               0x2C00U

#define K22_ENTITY_HULL_TYPE_MASK          3U
#define K22_TEX_BYTE_MASK                  0xFFU
#define K22_VIEW_FAR_CLIP_OFFSET_U32       0x238U
#define K22_ENTITY_HANDLE_TYPE_MASK        0xFFF00000U
#define K22_ENTITY_HANDLE_WMB_SUBMODEL     0x63000000U
#define K22_EMASK_ENABLE_BLOCK_BIT         (1U << 1)
#define K22_EMASK_ENABLE_ENTITY_BIT        (1U << 2)
#define K22_EMASK_ENABLE_STUCK_BIT         (1U << 3)
#define K22_EMASK_ENABLE_PUSH_BIT          (1U << 4)
#define K22_EMASK_ENABLE_IMPACT_BIT        (1U << 5)
#define K22_EMASK_BLOCKED_STOP_BIT         (1U << 30)
#define K22_MOVE_MODE_GLIDE_ENABLE_BIT     (1U << 18)
#define K22_MOVE_MODE_NO_GLIDE_STOP        (1U << 23)
#define K22_MOVE_SLIDE_MAX_PLANES          5
#define K22_MOVE_SLIDE_MAX_ITERS           6
#define K22_MOVE_STUCK_MIN_LEN             4.0f
#define K22_MOVE_STUCK_PROGRESS_SCALE      100.0f

#pragma pack(push, 4)

typedef struct K22MeshPickHit {
    u32 tri_index;
    f32 bary_u;
    f32 bary_v;
    f32 dist;
    u32 pad_0x0010[2];
} K22MeshPickHit;

typedef struct K22MousePickBuffer {
    s32      best_invw;
    K22Vec3f screen_pos;
} K22MousePickBuffer;

typedef struct K22PickMeshVertex {
    K22Vec3f pos;
    u8       pad_0x000C[0x28];
} K22PickMeshVertex;

typedef struct K22D3DXBaseMesh K22D3DXBaseMesh;
typedef struct K22D3DXBaseMeshVtbl {
    void *pad_0x0000[4];
    u32   (K22_STDCALL *GetNumFaces)(K22D3DXBaseMesh *self);
    void *pad_0x0014[10];
    s32   (K22_STDCALL *LockVertexBuffer)(K22D3DXBaseMesh *self, u32 flags, void **out_data);
    s32   (K22_STDCALL *UnlockVertexBuffer)(K22D3DXBaseMesh *self);
    s32   (K22_STDCALL *LockIndexBuffer)(K22D3DXBaseMesh *self, u32 flags, void **out_data);
    s32   (K22_STDCALL *UnlockIndexBuffer)(K22D3DXBaseMesh *self);
} K22D3DXBaseMeshVtbl;
struct K22D3DXBaseMesh {
    const K22D3DXBaseMeshVtbl *lpVtbl;
};

typedef struct K22SweepBspModelTree K22SweepBspModelTree;
typedef struct K22SweepBspModelTreeVtbl {
    void *pad_0x0000[9];
    void  (K22_THISCALL *world_to_local)(K22SweepBspModelTree *self, K22Vec3f *out_local, const K22Vec3f *world_vec);
    void *pad_0x0028[3];
    s32   (K22_THISCALL *get_type)(K22SweepBspModelTree *self);
} K22SweepBspModelTreeVtbl;
struct K22SweepBspModelTree {
    const K22SweepBspModelTreeVtbl *lpVtbl;
};

typedef struct K22TraceTargetCollider K22TraceTargetCollider;
typedef struct K22TraceTargetColliderVtbl {
    void        *pad_0x0000[7];
    K22Vec3f    *(K22_THISCALL *get_center)(K22TraceTargetCollider *self, K22Vec3f *out_center);
    void        *slot_0x20;
    void         (K22_THISCALL *world_to_local)(K22TraceTargetCollider *self, K22Vec3f *out_local, const K22Vec3f *world_pos);
    void        *slot_0x28;
    void        *(K22_THISCALL *get_ode_geom)(K22TraceTargetCollider *self);
    void        *(K22_THISCALL *get_script_obj)(K22TraceTargetCollider *self);
    s32          (K22_THISCALL *get_geom_kind)(K22TraceTargetCollider *self);
    f32          (K22_THISCALL *get_radius)(K22TraceTargetCollider *self);
    K22Aabb     *(K22_THISCALL *get_local_aabb)(K22TraceTargetCollider *self);
    void        *pad_0x0040[2];
    void        *(K22_THISCALL *get_space)(K22TraceTargetCollider *self);
    void        *slot_0x4C;
    u8           (K22_THISCALL *sphere_overlap_test)(K22TraceTargetCollider *self, const K22Vec3f *center, f32 radius);
    void        *pad_0x0054[2];
    s32          (K22_THISCALL *get_collider_shape_type)(K22TraceTargetCollider *self);
    u8           (K22_THISCALL *test_point_inside)(K22TraceTargetCollider *self, const K22Vec3f *pt);
    u8           (K22_THISCALL *is_terrain_collider)(K22TraceTargetCollider *self);
    void        *slot_0x68;
    s32          (K22_THISCALL *get_hull_shape)(K22TraceTargetCollider *self);
    void        *pad_0x0070[15];
    K22Mat3x3   *(K22_THISCALL *get_rot_mat3x3)(K22TraceTargetCollider *self, K22Mat3x3 *out_mat);
    void        *pad_0x00B0[2];
    s32          (K22_THISCALL *has_mesh_collider)(K22TraceTargetCollider *self);
} K22TraceTargetColliderVtbl;
struct K22TraceTargetCollider {
    const K22TraceTargetColliderVtbl *lpVtbl;
};

typedef struct K22TraceTargetNode {
    s32                     entity_handle;
    K22TraceTargetCollider *primary_collider;
    K22TraceTargetCollider *alt_collider;
    u8                      is_static_mesh;
    u8                      pad_0x000D[3];
    u8                      pad_0x0010[0x14];
    K22SpatialEntity       *resolved_entity;
} K22TraceTargetNode;

typedef struct K22BoxTraceOutput {
    f32               fraction;
    K22Vec3f          hit_pos;
    K22Vec3f          sample_pos;
    u8                pad_0x001C[0x10];
    K22SpatialEntity *hit_entity;
    WmbLoaderK22WmbSurface    *hit_surface;
    u32               hit_flags;
    u8                pad_0x0038[0x18];
} K22BoxTraceOutput;

typedef struct K22SweptTraceWork {
    K22SpatialEntity    *hit_entity;
    K22TraceTargetNode  *target_node;
    s32                 *bsp_leaf;
    u32                  pad_0x000C;
    f32                  best_dist;
    u8                   pad_0x0014[0x0C];
    K22Vec3f             hit_pos;
    K22Vec3f             hit_normal;
    u8                   pad_0x0038[0x08];
    u8                   hit_found;
    u8                   pad_0x0041;
    u8                   pad_0x0042[2];
    u32                  surface_id;
    u32                  pad_0x0048[6];
    u8                   start_in_solid;
    u8                   passable_hit_seen;
    u8                   pad_0x0062[2];
    u32                  hull_type;
    K22SpatialEntity    *result_entity;
    K22Vec3f             ray_start;
    K22Vec3f             ray_end;
    u32                  trace_flags;
    K22SpatialEntity    *source_entity;
    u8                   pad_0x008C[0x18];
    u8                   activate_shoot;
    u8                   activate_sonar;
    u8                   use_polygon_bounds;
    u8                   ignore_content;
    u8                   pad_0x00a8;
    u8                   use_entity_hull;
    u8                   ignore_result_entity;
    u8                   ignore_me_entity;
    u8                   ignore_passable;
    u8                   ignore_passents;
    u8                   enable_push_event;
    u8                   pad_0x00af;
    u8                   use_cached_pvs;
    u8                   scan_texture;
    u8                   pad_0x00B2[2];
    f32                  margin_radius;
    f32                  hull_radius;
    s32                  push_filter;
    K22Vec3f             ray_dir;
    K22Vec3f             box_mins;
    K22Vec3f             box_maxs;
    K22Vec3f             hull_extents;
    K22Vec3f             hull_offset;
    K22Aabb              sweep_aabb;
    u8                   pad_0x0114[0x20];
    void                *ode_ray;
    u32                  entity_type_mask;
} K22SweptTraceWork;

typedef struct K22StaticEntityEntry {
    u8                  pad_0x0000[0x40];
    K22TraceTargetNode *target_node;
} K22StaticEntityEntry;

typedef struct K22StaticEntitySweepCallback K22StaticEntitySweepCallback;
typedef struct K22StaticEntitySweepCallbackVtbl {
    void (K22_THISCALL *on_entity)(
        K22StaticEntitySweepCallback *self,
        void *unused_1,
        void *unused_2,
        K22StaticEntityEntry *entry,
        void *unused_4);
} K22StaticEntitySweepCallbackVtbl;
struct K22StaticEntitySweepCallback {
    const K22StaticEntitySweepCallbackVtbl *lpVtbl;
    K22SweptTraceWork                      *work;
    f32                                     ray_length;
};

typedef struct K22ViewRenderStateFlags {
    u8  pad_0x0000[K22_VIEW_FAR_CLIP_OFFSET_U32];
    u32 flags;
} K22ViewRenderStateFlags;

typedef struct K22EntitySlideView {
    u32 handle;
    u8  pad_0x0004[0x268];
    u32 collider_id;
    u8  pad_0x0270[0x20];
    u32 last_slide_step;
} K22EntitySlideView;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22EntitySlideView, collider_id) == 0x26C, "K22EntitySlideView.collider_id");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntitySlideView, last_slide_step) == 0x290, "K22EntitySlideView.last_slide_step");
K22_ASSERT_X86_LAYOUT(sizeof(K22MeshPickHit) == 0x18, "K22MeshPickHit must be 24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PickMeshVertex) == 0x34, "K22PickMeshVertex must be 52 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BoxTraceOutput) == 0x50, "K22BoxTraceOutput must be 80 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22SweptTraceWork) == 0x13C, "K22SweptTraceWork must be 316 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22SweptTraceWork, best_dist) == 0x10, "K22SweptTraceWork.best_dist");
K22_ASSERT_X86_LAYOUT(offsetof(K22SweptTraceWork, hit_found) == 0x40, "K22SweptTraceWork.hit_found");
K22_ASSERT_X86_LAYOUT(offsetof(K22SweptTraceWork, start_in_solid) == 0x60, "K22SweptTraceWork.start_in_solid");
K22_ASSERT_X86_LAYOUT(offsetof(K22SweptTraceWork, source_entity) == 0x88, "K22SweptTraceWork.source_entity");
K22_ASSERT_X86_LAYOUT(offsetof(K22SweptTraceWork, margin_radius) == 0xB4, "K22SweptTraceWork.margin_radius");
K22_ASSERT_X86_LAYOUT(offsetof(K22SweptTraceWork, sweep_aabb) == 0xFC, "K22SweptTraceWork.sweep_aabb");
K22_ASSERT_X86_LAYOUT(offsetof(K22SweptTraceWork, ode_ray) == 0x134, "K22SweptTraceWork.ode_ray");
K22_ASSERT_X86_LAYOUT(offsetof(K22SweptTraceWork, entity_type_mask) == 0x138, "K22SweptTraceWork.entity_type_mask");

/* Cross-module globals not present in engine_globals.h */
extern u32 g_mouse_pick_handle;
extern s32 g_view_cursor_y;
extern s32 g_view_cursor_x;
extern u32 g_view_cursor_hover_active;
extern s32 g_view_scissor_left;
extern s32 g_view_scissor_top;
extern s32 g_view_scissor_right;
extern s32 g_view_scissor_bottom;

/* Cross-module function prototypes */
extern void        Acknex_SetStringValue(void *target, const char *src);
extern u32         CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);
extern void        CMath_GenerateRandomVector(const K22Vec3f *src_vec, var *dst_var_vec);
extern void        Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
extern AcknexTypesENTITY     *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
extern void        CMath_VecCrossProduct(const K22Vec3f *vec_a, const K22Vec3f *vec_b, K22Vec3f *out_cross);
extern void        CMath_VecNormalize(K22Vec3f *vec);
extern void        CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale);
extern f32         CMath_NormalizeVector3(K22Vec3f *vec);
extern f32 K22_FASTCALL CBspCollisionTree_IntersectRayCollisionTriangle(const void *tri_xy_invw, const K22Vec3f *screen_pos, K22Vec2f *out_bary);
extern void        CMath_ComputeReflectionVector(K22Vec3f *incident_dir, const K22Vec3f *surface_normal);
extern u32 K22_FASTCALL CBspCollisionTree_SampleHitSurfaceTextureAndPixel(void *bsp_data, void *leaf_or_surface, const K22Vec3f *local_hit_pos);
extern void        CMath_GenerateRandomFloatVec3(K22Vec3f *vec);
extern bool        CMath_IsVectorNearlyZero(const K22Vec3f *vec);
extern void K22_THISCALL CCollisionBsp_ResetAABBInverted(K22Aabb *bounds);
extern void K22_THISCALL CCollisionBsp_ExpandAABBWithPoint(K22Aabb *bounds, const K22Vec3f *point);
extern K22TraceTargetNode *K22_THISCALL CPhysicsOde_LookupRigidBodyByContextId(void *rigid_body);
extern void *K22_THISCALL CPhysicsOde_GetScriptTargetByVtbl30(void *target_obj);
extern void       *CPhysicsOde_GetGlobalPhysicsWorldHandle(void);
extern s32         CPhysicsOde_GetActiveColliderCount(void);
extern void        CCollisionBsp_ComputeEntityCollisionHullWorldCenter(
    K22SpatialEntity *entity,
    K22Vec3f         *box_mins_out,
    K22Vec3f         *box_maxs_out,
    K22Vec3f         *hull_extents_out,
    K22Vec3f         *hull_offset_out,
    u32               zero_ray_flag,
    K22Vec3f         *center_offset_out);
extern void K22_THISCALL CPhysicsOde_BuildSphereTreeRoot(void *world, const K22Vec3f *center, f32 radius, void *callback_obj);
extern void K22_THISCALL CPhysicsOde_ProcessPendingSphereTreeUpdates(void *world);
extern s32  K22_STDCALL mw_proc_0047ca34(K22Vec3f *out, const K22Vec3f *in, const f32 *mat);
extern s32  K22_STDCALL mw_proc_0047cb47(K22Vec3f *out, const K22Vec3f *in, const f32 *mat);
extern s32  K22_STDCALL mw_proc_0047d82f(f32 *out, f32 *determinant, const f32 *src);
extern void       *mw_proc_0058e300(void *space, f32 length);
extern void        mw_proc_0058c4a0(void *ray, f32 px, f32 py, f32 pz, f32 dx, f32 dy, f32 dz);

/* Module functions (18) */
void               CCollisionBsp_UpdateBspPickHit(const void *tri_xy_invw);
s32                CCollisionBsp_IntersectRayTriangle3D(
    const K22Vec3f *ray_origin,
    const K22Vec3f *ray_dir,
    const K22Vec3f *vert0,
    const K22Vec3f *vert1,
    const K22Vec3f *vert2,
    f32            *out_dist,
    f32            *out_u,
    f32            *out_v);
void               CCollisionBsp_UnprojectScreenPixelToWorldRay(s32 cursor_x, s32 cursor_y);
s32                CCollisionBsp_IntersectRayMeshTriangles(const u16 *indices, const K22PickMeshVertex *vertices, u32 face_count);
void               CCollisionBsp_InitMousePickRay(void);
void               CCollisionBsp_UpdateClosestMeshPickHit(const u16 *indices, const K22PickMeshVertex *vertices, u32 face_count);
void               CCollisionBsp_TestPickRayPolygonFan(const void *verts, u32 tri_count);
void               CCollisionBsp_TestPickRayIndexedMesh(void *d3dx_mesh);
void K22_FASTCALL  CCollisionBsp_ClampMovementBBoxToLevelBounds(AcknexTypesENTITY *entity, K22Vec3f *bmin_out, K22Vec3f *bmax_out);
void               CCollisionBsp_ApplySurfaceFrictionAndSlide(const K22Vec3f *move_in, const K22Vec3f *normal, K22Vec3f *slide_out);
void               CCollisionBsp_SlideAndCollideMovingEntity(
    K22Vec3f       *move_vec,
    K22Vec3f       *pos_vec,
    const K22Vec3f *bmin,
    const K22Vec3f *bmax,
    AcknexTypesENTITY         *entity);
u32                CCollisionBsp_ExecuteTraceOrSonarQuery(const K22Vec3f *start_pos, const K22Vec3f *end_pos);
void               CCollisionBsp_UpdateTraceCollisionExtents(K22SweptTraceWork *work, f32 ray_length);
u8                 CCollisionBsp_FilterEntityCollisionForTrace(K22TraceTargetNode *target_node, K22SweptTraceWork *work);
void               CCollisionBsp_SyncTraceHitAndBounceVectorsToScriptGlobals(K22Vec3f normal, const K22Vec3f *hit_pos);
void               CCollisionBsp_ComputeSweptTraceWorldAABB(K22Aabb *out_aabb, K22SweptTraceWork *work);
void               CCollisionBsp_CollideSweptTraceAgainstDynamicEntities(K22SweptTraceWork *work, f32 ray_length);
void               CCollisionBsp_CollideSweptTraceAgainstStaticEntities(K22SweptTraceWork *work, f32 ray_length);

#endif /* K22_COLLISION_TRACE_SWEEP_CORE_H */

#ifndef K22_ENTITY_ENTITY_SPATIAL_OPS_H
#define K22_ENTITY_ENTITY_SPATIAL_OPS_H

/* =========================================================================
 * Entity Visibility Sorting, BSP Linking, Box Tracing & Portal Sky Dispatch
 * ========================================================================= */

#include "engine_globals.h"
#include "entity/entity_spatial_core.h"

#define K22_LOD_FACTOR_INV_SCALE          0.0001f
#define K22_LOD_HYSTERESIS_FACTOR         1.15
#define K22_ENTSORT_3D_MAX                0x0400

#define K22_ENT_INVIS_SHADOW_MASK         (INVISIBLE | SHADOW)
#define K22_ENT_FLAG2_SKY                 0x00020000
#define K22_ENT_SORT_ALPHA_MASK           0x00008400U
#define K22_SKY_LAYER_NODE_KIND           1
#define K22_SKY_NODE_VISIBLE_FLAG         0x00004000U
#define K22_TRACE_HIT_START_SOLID         0x00000001U

#pragma pack(push, 4)

typedef struct K22TraceResult {
    f32      fraction;
    K22Vec3f hit_pos;
    u32      pad_0x10[9];
    u32      hit_flags;
    u32      pad_0x38[6];
} K22TraceResult;

typedef struct K22TraceBoxContext {
    u32                     trace_flags;
    const K22Vec3f         *box_mins;
    const K22Vec3f         *box_maxs;
    K22Vec3f                swept_mins;
    K22Vec3f                swept_maxs;
    K22Vec3f                trigger_mins;
    K22Vec3f                trigger_maxs;
    const K22Vec3f         *start_pos;
    const K22Vec3f         *end_pos;
    K22TraceResult          result;
    const K22SpatialEntity *ignore_entity;
    u32                     pad_0x98[2];
} K22TraceBoxContext;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22TraceResult) == 0x50, "K22TraceResult must be 0x50 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceResult, hit_flags) == 0x34, "K22TraceResult.hit_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceBoxContext, swept_mins) == 0x0C, "K22TraceBoxContext.swept_mins mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceBoxContext, swept_maxs) == 0x18, "K22TraceBoxContext.swept_maxs mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceBoxContext, trigger_mins) == 0x24, "K22TraceBoxContext.trigger_mins mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceBoxContext, trigger_maxs) == 0x30, "K22TraceBoxContext.trigger_maxs mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceBoxContext, start_pos) == 0x3C, "K22TraceBoxContext.start_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceBoxContext, end_pos) == 0x40, "K22TraceBoxContext.end_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceBoxContext, result) == 0x44, "K22TraceBoxContext.result mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TraceBoxContext, ignore_entity) == 0x94, "K22TraceBoxContext.ignore_entity mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22TraceBoxContext) == 0xA0, "K22TraceBoxContext must be 0xA0 bytes");

/* Shared global defined in render/view_render.c (present in symbol_addrs.txt) */
extern K22Vec3f g_view_eye_pos;

/* Cross-module prototypes present in symbol_addrs.txt */
void            CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale);
s32             CRenderEngine_TestPointAgainstClipPlane(const K22Vec3f *point);
void            CRenderEngine_RenderSkyEntityLayers(AcknexTypesENTITY *sky_entity, var layer);
void            CWorldEntityMgr_SnapshotEntityState(AcknexTypesENTITY *entity);
K22TraceResult *CBspCollisionTree_TraceBoxAgainstSingleEntity(
    K22TraceResult *out_result,
    const K22SpatialEntity *entity,
    const K22Vec3f *start_pos,
    const K22Vec3f *end_pos,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs);
#ifndef K22_FASTCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif
#endif

void K22_FASTCALL CBspCollisionTree_TraverseSectorTreeEntityCollisions(
    CBspCollisionTree *tree,
    K22TraceBoxContext *context);

/* Module functions */
void                  CWorldEntityMgr_CollectAndDepthSortVisibleEntities(void);
K22EntityRenderState *CWorldEntityMgr_LinkEntityToBsp(K22SpatialEntity *entity);
K22TraceResult       *CWorldEntityMgr_TraceBox(
    K22TraceResult *out_result,
    const K22Vec3f *start_pos,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs,
    const K22Vec3f *end_pos,
    u32 trace_flags,
    const K22SpatialEntity *ignore_entity);
void                  CWorldEntityMgr_RenderPortalViews(void);

#endif /* K22_ENTITY_ENTITY_SPATIAL_OPS_H */

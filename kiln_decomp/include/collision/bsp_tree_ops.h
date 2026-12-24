#ifndef K22_COLLISION_BSP_TREE_OPS_H
#define K22_COLLISION_BSP_TREE_OPS_H

/* =========================================================================
 * BSP Sector Tree Entity Traversal, Box Hull Init & Lightmap Pixel Unpack
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/wmb_loader.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#define K22_FASTCALL __fastcall
#else
#define K22_THISCALL
#define K22_FASTCALL
#endif

#define K22_BOX_BSP_PLANE_COUNT          6
#define K22_BSP_NODE_LEAF_AXIS           (-1)
#define K22_BSP_CONTENTS_EMPTY           (-256)
#define K22_BSP_CONTENTS_SOLID_VAL       (-128)
#define K22_BSP_CONTENTS_PASSABLE_VAL    (-126)

#define K22_TRACE_QUERY_MOVE             0U
#define K22_TRACE_QUERY_PUSH             4U
#define K22_TRACE_QUERY_TRIGGER_ONLY     6U
#define K22_TRACE_QUERY_POINT            7U

#define K22_TRACE_HIT_START_SOLID        0x01U
#define K22_TRACE_HIT_ALL_SOLID          0x02U
#define K22_TRACE_HIT_SOLID_MASK         0x03U
#define K22_TRACE_HIT_PASSABLE           0x80U
#define K22_TRACE_HIT_PROPAGATE_MASK     0x82U
#define K22_TRACE_RESULT_PASSABLE_FLAG   0x20U

#define K22_TRACE_IGNORE_INVISIBLE_FLAG  0x00100000U
#define K22_TRACE_ASSET_WMB              0x10U
#define K22_TRACE_ASSET_MODEL            0x20U
#define K22_TRACE_ASSET_SPRITE           0x40U
#define K22_TRACE_ASSET_TERRAIN          0x80U
#define K22_EVENT_TRIGGER_FLAG           0x2800

#pragma pack(push, 4)

typedef struct K22BspClipPlane {
    K22Vec3f normal;
    f32      dist;
    u8       type;
    u8       signbits;
    u8       pad_0x12[2];
} K22BspClipPlane;

typedef struct K22BspClipNode {
    s32            plane_index;
    WmbLoaderK22WmbBspNode *node_ptr;
    s32            children[2];
} K22BspClipNode;

typedef struct K22BspSectorLink {
    struct K22BspSectorLink  *next;
    struct K22BspSectorLink **prev_ptr;
} K22BspSectorLink;

typedef struct K22BspSectorNode {
    s32                      axis;
    f32                      dist;
    struct K22BspSectorNode *children[2];
    K22BspSectorLink         entities_head;
} K22BspSectorNode;

typedef struct K22BspColliderAsset {
    char name[32];
    u32  flags;
} K22BspColliderAsset;

typedef struct K22BspColliderEntity {
    AcknexTypesENTITY               base;
    u8                   pad_0x258[0x20];
    K22Vec3f             world_bmin;
    K22Vec3f             world_bmax;
    u32                  collision_group;
    u8                   pad_0x294[0x24];
    K22BspSectorLink     bsp_link;
    u8                   pad_0x2c0[0x1C8];
    K22BspColliderAsset *asset;
} K22BspColliderEntity;

typedef struct K22BspTraceResult {
    f32                   fraction;
    K22Vec3f              hit_pos;
    u32                   pad_0x10[7];
    K22BspColliderEntity *hit_entity;
    u32                   pad_0x30;
    u32                   hit_flags;
    u32                   pad_0x38[6];
} K22BspTraceResult;

typedef struct K22BspTraceBoxContext {
    u32                   trace_flags;
    const K22Vec3f       *box_mins;
    const K22Vec3f       *box_maxs;
    f32                   swept_mins[3];
    f32                   swept_maxs[3];
    K22Vec3f              trigger_mins;
    K22Vec3f              trigger_maxs;
    const K22Vec3f       *start_pos;
    const K22Vec3f       *end_pos;
    K22BspTraceResult     result;
    K22BspColliderEntity *ignore_entity;
    u32                   reserved_98;
    s32                   content_result;
} K22BspTraceBoxContext;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22BspClipPlane) == 0x14, "K22BspClipPlane must be 0x14 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspClipNode) == 0x10, "K22BspClipNode must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspSectorNode) == 0x18, "K22BspSectorNode must be 0x18 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspSectorNode, entities_head) == 0x10, "K22BspSectorNode.entities_head mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspColliderEntity, world_bmin) == 0x278, "K22BspColliderEntity.world_bmin mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspColliderEntity, world_bmax) == 0x284, "K22BspColliderEntity.world_bmax mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspColliderEntity, collision_group) == 0x290, "K22BspColliderEntity.collision_group mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspColliderEntity, bsp_link) == 0x2B8, "K22BspColliderEntity.bsp_link mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspColliderEntity, asset) == 0x488, "K22BspColliderEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspTraceResult) == 0x50, "K22BspTraceResult must be 0x50 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceResult, hit_entity) == 0x2C, "K22BspTraceResult.hit_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceResult, hit_flags) == 0x34, "K22BspTraceResult.hit_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspTraceBoxContext) == 0xA0, "K22BspTraceBoxContext must be 0xA0 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceBoxContext, result) == 0x44, "K22BspTraceBoxContext.result mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceBoxContext, ignore_entity) == 0x94, "K22BspTraceBoxContext.ignore_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceBoxContext, content_result) == 0x9C, "K22BspTraceBoxContext.content_result mismatch");

/* Cross-module prototypes present in config/symbol_addrs.txt */
void             *CRenderEngine_AllocLevelMemory(u32 size_bytes);
u32               CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);
K22BspTraceResult *CBspCollisionTree_TraceBoxAgainstSingleEntity(
    K22BspTraceResult *out_result,
    const K22BspColliderEntity *entity,
    const K22Vec3f *start_pos,
    const K22Vec3f *end_pos,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs);
void K22_FASTCALL CBspCollisionTree_TraceVerticalSectorTreeEntities(
    K22BspSectorNode *sector,
    K22BspTraceBoxContext *context);

/* Module functions (5) */
void K22_FASTCALL CBspCollisionTree_TraverseSectorTreeEntityCollisions(
    K22BspSectorNode *sector,
    K22BspTraceBoxContext *context);
void K22_FASTCALL CBspCollisionTree_QueryPointCollisionResult(
    K22BspColliderEntity *ignore_entity,
    const K22Vec3f *point,
    K22BspTraceResult *out_result);
void              CBspCollisionTree_InitializeBoundingBoxCollisionTree(void);
void              CBspCollisionTree_AllocateBoxCollisionNodes(s32 plane_count);
void              CBspCollisionTree_UnpackPalettedTexturePixels(const K22WmbLumpRef *lump);

#endif /* K22_COLLISION_BSP_TREE_OPS_H */

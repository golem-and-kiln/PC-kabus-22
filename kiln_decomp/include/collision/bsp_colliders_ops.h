#ifndef K22_COLLISION_BSP_COLLIDERS_OPS_H
#define K22_COLLISION_BSP_COLLIDERS_OPS_H

/* =========================================================================
 * BSP Leaf Collider Range/Vector Operations, Terrain Grid & Contact Checks
 * ========================================================================= */

#include "collision/bsp_colliders_core.h"

/* Collider query, terrain grid & vector constants */
#define K22_EVENT_ENABLE_SHOOT_BIT    10U
#define K22_COLLIDER_EVENT_SHOOT_CTX  0x2800
#define K22_TERRAIN_GRID_HALF_DIV     2.0f
#define K22_TERRAIN_GRID_NEG_SCALE    (-1.0f)

#pragma pack(push, 4)

typedef struct K22BspTraceState {
    u8       pad_0x00[0x60];
    u8       hit_found;
    u8       pad_0x61[3];
    AcknexTypesENTITY  *hit_entity;
    u32      pad_0x68;
    K22Vec3f ray_start;
    u8       pad_0x78[0x10];
    s32      event_context_arg;
    u8       pad_0x8C[0x1A];
    u8       activate_shoot;
    u8       pad_0xA7[5];
    u8       ignore_passents;
    u8       ignore_passable;
} K22BspTraceState;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceState, hit_found) == 0x60, "K22BspTraceState.hit_found mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceState, hit_entity) == 0x64, "K22BspTraceState.hit_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceState, ray_start) == 0x6C, "K22BspTraceState.ray_start mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceState, event_context_arg) == 0x88, "K22BspTraceState.event_context_arg mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceState, activate_shoot) == 0xA6, "K22BspTraceState.activate_shoot mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceState, ignore_passents) == 0xAC, "K22BspTraceState.ignore_passents mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceState, ignore_passable) == 0xAD, "K22BspTraceState.ignore_passable mismatch");

/* Cross-module globals & helpers (verified in config/symbol_addrs.txt) */
extern u32 g_bsp_state_42;
extern u32 g_bsp_state_109;
extern u32 g_bsp_state_110;
extern u32 g_bsp_state_111;

AcknexTypesENTITY          *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
u8              *CWorldEntityMgr_DecompressLeafPvs(const u8 *compressed_pvs, const void *level_asset);
u32              CCScriptVM_TriggerEntityEventWithContext(
    void *callback,
    s32 first_arg,
    s32 second_arg,
    s32 event_type);
u8 K22_THISCALL  CCollisionBsp_CheckPointBspContentsSolid(
    K22ColliderProxy *self,
    const K22Vec3f *point);
u8 K22_THISCALL  CCollisionBsp_IsPointInsideAABB(
    const K22Aabb *aabb,
    const K22Vec3f *point);
K22ColliderProxy *K22_THISCALL Acknex_InitCollisionAABBProxy(
    K22ColliderProxy *self,
    K22ColliderEntityRef *entity_ref);
K22Uint32Vector *K22_THISCALL CCollisionBsp_CopyBspIndexVector(
    K22Uint32Vector *self,
    const K22Uint32Vector *other);
void K22_THISCALL CPhysicsOde_InsertDwordVectorRange(
    K22Uint32Vector *self,
    u32 *where,
    u32 count,
    const u32 *value_ptr);

/* Module functions (collision/bsp_colliders_ops) */
void K22_COM_CALL CCollisionBsp_DestroyBspCollider64Range(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last);
u8               *CCollisionBsp_Thunk_DecompressLeafPvs(
    const K22WmbBspLeaf *leaf,
    const K22BspLevelAsset *level_asset);
void K22_THISCALL CCollisionBsp_DestroyAllBspLeafColliders(K22BspLeafColliderVector *self);
void              CCollisionBsp_CatchInsertBspCollider64(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last);
K22ColliderProxy *K22_THISCALL CCollisionBsp_ConstructSphereCollisionProxy(
    K22ColliderProxy *self,
    K22ColliderEntityRef *entity_ref);
void              CCollisionBsp_CatchInsertBspCollider64Rethrow(
    K22BspLeafCollider *first,
    K22BspLeafCollider *last);
u8                CCollisionBsp_ReleaseGlobalBspColliders(void);
u32               CCollisionBsp_CanEntityCollideWithTerrain(
    K22ColliderEntityRef *target_ref,
    const K22BspTraceState *trace);
void              CCollisionBsp_TestPointColliderContactAndTriggerEvent(
    K22BspTraceState *trace,
    K22ColliderProxy *collider,
    K22ColliderEntityRef *target_ref,
    u8 *shoot_triggered);
void              CCollisionBsp_ThrowTerrainCellVectorLengthError(void);
void              CCollisionBsp_ThrowBspColliderVectorLengthError(void);
void K22_THISCALL CCollisionBsp_InsertTerrainCellVectorRange(
    K22Uint32Vector *self,
    u32 *where,
    u32 count,
    const u32 *value_ptr);
K22BspLeafCollider *K22_THISCALL CCollisionBsp_CopyBspColliderVector(
    K22BspLeafCollider *self,
    const K22BspLeafCollider *other);
void K22_THISCALL CCollisionBsp_ResizeTerrainCellVector(
    K22Uint32Vector *self,
    u32 new_size,
    u32 fill_value);
u8 K22_THISCALL   CCollisionBsp_CollectOverlappingTerrainGridCells(
    K22TerrainCollider *self,
    const K22Aabb *world_aabb,
    K22Uint32Vector *out_cell_indices);
void K22_THISCALL CCollisionBsp_DestroyTerrainCellGeoms(K22TerrainCollider *self);
void              CCollisionBsp_FillConstructBspLeafColliderRange(
    K22BspLeafCollider *dst,
    u32 count,
    const K22BspLeafCollider *src);
K22BspLeafCollider *CCollisionBsp_ConstructBspLeafColliderRange(
    const K22BspLeafCollider *first,
    const K22BspLeafCollider *last,
    K22BspLeafCollider *dst);

#endif /* K22_COLLISION_BSP_COLLIDERS_OPS_H */

#ifndef K22_ENTITY_ENTITY_STATE_EXT_H
#define K22_ENTITY_ENTITY_STATE_EXT_H

/* =========================================================================
 * Extended Entity State, BSP Linking, Texture Registry & State Sync
 * ========================================================================= */

#include "entity/entity_state_ops.h"

#ifndef K22_FASTCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif
#endif

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif
#endif

/* Handle resolution tags */
#define K22_HANDLE_TAG_PARTICLE_OR_NODE  0x14000000U
#define K22_HANDLE_TAG_LOCAL_ENTITY      0x05000000U
#define K22_HANDLE_TAG_LAYER_ENTITY      0x08000000U

/* View & texture cache constants */
#define K22_VIEW_CLEAR_STATE_DWORDS      0x81U
#define K22_TEX_CACHE_CAPACITY           0x400U
#define K22_TEX_ENTRY_FLAG_DYNAMIC       1U
#define K22_TEX_ENTRY_FLAG_PERSISTENT    3U
#define K22_VIEW_ALPHA_BLEND_MASK        0x00000410U
#define K22_VIEW_AMBIENT_MAX             0x7F
#define K22_ALPHA_SCALE_255              2.55

/* Point-contents result codes */
#define K22_BSP_CONTENT_PASSABLE         (-0x7E)
#define K22_BSP_CONTENT_SOLID            (-0x80)
#define K22_POINT_CONTENT_DEFAULT        ACK_VAR_FROM_INT(1)
#define K22_POINT_CONTENT_PASSABLE       ACK_VAR_FROM_INT(2)
#define K22_POINT_CONTENT_SOLID          ACK_VAR_FROM_INT(3)

/* Entity sync / state delta bitmasks */
#define K22_ASSET_TYPE_WMB_FLAG          0x10U
#define K22_SYNC_MODE_FULL               0
#define K22_SYNC_MODE_CLIENT             1
#define K22_SYNC_MODE_SERVER             2
#define K22_SYNC_MODE_CREATE             3
#define K22_ENTITY_SKIP_EVENT_FLAGS      0x00060000U
#define K22_ENTITY_FLAGS_MASK_LOW24      0x00FFFF00U
#define K22_ENTITY_EFLAG_MASK_HULL       0x03U
#define K22_ENTITY_EFLAG_ROTATED         0x00001000U
#define K22_ENTITY_EFLAG_NO_RELINK       0x00000400U

#define K22_DELTA_A_LIGHT_RANGE          0x01U
#define K22_DELTA_A_LIGHT_COLOR          0x02U
#define K22_DELTA_A_ALPHA                0x04U
#define K22_DELTA_A_UV_ANIM              0x08U
#define K22_DELTA_A_FLAGS2               0x20U

#define K22_DELTA_B_POS                  0x01U
#define K22_DELTA_B_PAN                  0x02U
#define K22_DELTA_B_TILT                 0x04U
#define K22_DELTA_B_ROLL                 0x08U
#define K22_DELTA_B_ROT_MASK             0x0EU
#define K22_DELTA_B_FRAME                0x10U
#define K22_DELTA_B_FLAGS                0x20U

#define K22_DELTA_C_MODEL                0x01U
#define K22_DELTA_C_SCALE                0x02U
#define K22_DELTA_C_SKIN                 0x04U
#define K22_DELTA_C_AMBIENT              0x08U
#define K22_DELTA_C_ALBEDO               0x10U
#define K22_DELTA_C_ATTACH               0x20U
#define K22_DELTA_C_REBUILD_MASK         0x03U

#define K22_ANIM_JITTER_FRAME_PERIOD     0.125
#define K22_ANIM_JITTER_VAR_PER_SEC      8192.0f
#define K22_MEDIAN_MIN_RANGE             0x28

#pragma pack(push, 4)

typedef struct K22ColliderCopyState {
    EntityStateOpsK22Record64 head;
    u8          hit_found;
    u8          pad_41[3];
    u32         words_44[7];
    u8          start_in_solid;
    u8          passable_hit_seen;
    u8          pad_62[2];
    u32         words_64[16];
    u8          bytes_a4[14];
    u8          pad_b2[2];
    u32         words_b4[15];
    u32         words_f0[17];
    u32         trailing_state_a;
    u32         trailing_state_b;
} K22ColliderCopyState;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ColliderCopyState) == 0x13C, "K22ColliderCopyState must be 0x13C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderCopyState, hit_found) == 0x40, "K22ColliderCopyState.hit_found mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderCopyState, start_in_solid) == 0x60, "K22ColliderCopyState.start_in_solid mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderCopyState, bytes_a4) == 0xA4, "K22ColliderCopyState.bytes_a4 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderCopyState, words_b4) == 0xB4, "K22ColliderCopyState.words_b4 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderCopyState, words_f0) == 0xF0, "K22ColliderCopyState.words_f0 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ColliderCopyState, trailing_state_b) == 0x138, "K22ColliderCopyState.trailing_state_b mismatch");

/* Module functions */
void                  CWorldEntityMgr_ResetWorldRenderState(void);
AcknexTypesENTITY               *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
void                  CWorldEntityMgr_ClearDynamicTextures(void);
K22TextureCacheEntry *CWorldEntityMgr_FindOrRegisterTexture(const char *path);
void                  CWorldEntityMgr_SetActiveView(K22View *view);
void                  CWorldEntityMgr_MedianOfThree64(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *mid, EntityStateOpsK22Record64 *last, K22Record64Pred pred);
void                  CWorldEntityMgr_ComputeMeshVertexNormals(K22D3dxMeshCom *mesh, K22MeshVertex52 *verts);
void                  CWorldEntityMgr_AttachEntityToParent(K22VmEntityFull *entity, K22VmEntityFull *parent);
var                   CWorldEntityMgr_CheckPointContents(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *pos);
void                  CWorldEntityMgr_HeapSiftDown(EntityStateOpsK22Record64 *heap, s32 hole_idx, s32 bottom_idx, EntityStateOpsK22Record64 item, K22Record64Pred pred);
void                  CWorldEntityMgr_LinkEntity(AcknexTypesENTITY *entity);
K22ColliderCopyState *CWorldEntityMgr_InitFields(K22ColliderCopyState *dst, const K22ColliderCopyState *src);
void                  CWorldEntityMgr_ResetPhysicsState(void);
void                  CWorldEntityMgr_FlushBroadcastSendBuffer(u32 flags);
void                  CWorldEntityMgr_UpdateEntityAmbientJitter(void);
void                  CWorldEntityMgr_MedianOfMedians64(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *mid, EntityStateOpsK22Record64 *last, K22Record64Pred pred);
void                  CWorldEntityMgr_SyncEntityAssetAndStateChanges(K22VmEntityFull *entity, s32 mode);
void                  CWorldEntityMgr_CheckFlushBroadcastBuffer(u32 flags);

/* Cross-module engine functions */
void             CMath_BuildTrigLookupTable(void);
AcknexTypesENTITY          *CWorldEntityMgr_FindNodeDataById(u32 handle_id);
void             CWorldEntityMgr_ClearSpatialGrid(void);
const char      *CWorldEntityMgr_ExtractFileNameFromPath(const char *path);
void             crt_proc_005b86da(char *str);
void             CRenderEngine_AccumulateVertexTangentFromTriangleUV(K22MeshVertex52 *v0, const K22MeshVertex52 *v1, const K22MeshVertex52 *v2);
K22Vec3f        *mw_proc_0047c654(K22Vec3f *out_vec, const K22Vec3f *in_vec);
void             Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
void             Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);
void             CBspCollisionTree_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
void             CMath_GenerateRandomVector(const K22Vec3f *src_vec, var *dst_var_vec);
s32  K22_FASTCALL CBspCollisionTree_TestPointContents(void *bsp_tree, s32 node_index, const K22Vec3f *pos);
void             CWorldEntityMgr_UnlinkEntityNode(AcknexTypesENTITY *entity);
void             CWorldEntityMgr_ResetParticlePoolAndCount(void);
void             CDPlayNetMgr_SendEntityNetPacket(u32 dpnid, void *data, u32 size, u8 flags);
void             CCScriptVM_SetEntityFrameIndex(AcknexTypesENTITY *entity, var frame_val, var next_frame_val);
K22EntAssetDesc *CWorldEntityMgr_LoadModelAssetWithLODs(const char *name, s32 flags);
void             CWorldEntityMgr_SetEntityModelAsset(K22VmEntityFull *entity, K22EntAssetDesc *asset);
u32              CCScriptVM_ExecuteFunction(u32 func_ptr);
void             CWorldEntityMgr_InitEntityCollisionHullMinMax(K22VmEntityFull *entity);
void            *CPhysicsOde_FindColliderByEntityId(u32 collider_id);
void K22_THISCALL CPhysicsOde_RecreateEntityColliderProxies(void *collider, u32 frame_index);
void K22_THISCALL CPhysicsOde_SyncEntityCollisionGeomTransforms(void *collider, u8 pos_changed, u8 rot_changed);

#endif /* K22_ENTITY_ENTITY_STATE_EXT_H */

#ifndef K22_ENTITY_ENTITY_STATE_HELPERS_H
#define K22_ENTITY_ENTITY_STATE_HELPERS_H

/* =========================================================================
 * Entity State Snapshots, Deltas, Lightmap Atlases & Vector Helpers
 * ========================================================================= */

#include "entity/entity_state_ext.h"
#include "vfs/wmb_loader.h"

/* Snapshot & alpha scaling constants */
#define K22_ENTITY_SNAPSHOT_HEAD_BYTES    0x44U
#define K22_ALPHA_TO_BYTE_MUL             0x0A33LL
#define K22_ALPHA_ROUND_BIT_MASK          0x200U
#define K22_ALPHA_BYTE_MAX                0xFF
#define K22_INTFLAG_ANGLE_DIRTY           0x00000020U
#define K22_INTFLAG_POS_DIRTY             0x00000040U

/* Broadcast session join constants */
#define K22_NET_SEND_RELIABLE_JOIN        8U
#define K22_NET_MSG_SESSION_JOINED        2U
#define K22_NET_RING_PAD_BYTE             1

/* Surface / lightmap / mesh constants */
#define K22_LMAP_SURF_SKIP_MASK           0x00000102U
#define K22_LMAP_ATLAS_TEX_FLAGS          0x00040000U
#define K22_LMAP_ATLAS_TILE_SHIFT         4
#define K22_LMAP_ATLAS_STRIDE_PIXELS      0x100U
#define K22_LMAP_ATLAS_STRIDE_BYTES       0x200U
#define K22_LMAP_ATLAS_ALLOC_BYTES        0x20000U
#define K22_ERR_LIGHTMAP_ALLOC            0x0452

#define K22_SPATIAL_TABLE_ALLOC_BYTES     0x00015000U
#define K22_SPATIAL_POOL_ALLOC_BYTES      0x00100000U

#define K22_MESH_CREATE_OPTIONS           0x00000220U
#define K22_MESH_CREATE_FVF               0x00100312U
#define K22_MESH_INDEX_BYTES_PER_TRI      6U

#define K22_VEC64_MAX_ELEMENTS            0x03FFFFFFU

#pragma pack(push, 4)

typedef struct K22AttachedResourceNode {
    u32   header[2];
    u32   pad_0x08[2];
    void *sound_handle;
} K22AttachedResourceNode;

typedef struct K22MeshBufferLinkNode {
    u32                           handle;
    struct K22MeshBufferLinkNode *next;
    u32                           pad_0x08;
    K22D3dxMeshCom               *mesh;
} K22MeshBufferLinkNode;

typedef struct K22MeshBufferInfo {
    u8                     pad_0x00[0x30];
    u32                    num_vertices;
    u32                    pad_0x34;
    K22MeshBufferLinkNode *index_buffer_node;
    const void            *index_data;
} K22MeshBufferInfo;

typedef struct K22MeshGeomHeader {
    u8  pad_0x00[0x40];
    u32 num_faces;
} K22MeshGeomHeader;

typedef struct K22MeshRenderFlags {
    u8  pad_0x00[0x20];
    u32 flags;
} K22MeshRenderFlags;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22AttachedResourceNode, sound_handle) == 0x10, "K22AttachedResourceNode.sound_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBufferLinkNode, mesh) == 0x0C, "K22MeshBufferLinkNode.mesh mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBufferInfo, num_vertices) == 0x30, "K22MeshBufferInfo.num_vertices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBufferInfo, index_buffer_node) == 0x38, "K22MeshBufferInfo.index_buffer_node mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBufferInfo, index_data) == 0x3C, "K22MeshBufferInfo.index_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshGeomHeader, num_faces) == 0x40, "K22MeshGeomHeader.num_faces mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshRenderFlags, flags) == 0x20, "K22MeshRenderFlags.flags mismatch");

/* Module functions */
void        CWorldEntityMgr_SnapshotEntityState(K22VmEntityFull *entity);
void        CWorldEntityMgr_BroadcastSessionJoined(void);
K22Pair64  *CWorldEntityMgr_RasterizeSoftwareSpanOrLightmapBlock(K22Pair64 *out_pair, EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, K22Record64Pred pred);
void        CWorldEntityMgr_ReleaseAttachedResource(K22AttachedResourceNode *node);
void        CWorldEntityMgr_ApplyReceivedEntityStateDelta(K22VmEntityFull *entity);
void        CWorldEntityMgr_InsertStruct64VectorRange(EntityStateOpsK22Vector64 *vec, EntityStateOpsK22Record64 *pos, u32 count, const EntityStateOpsK22Record64 *item);
void        CWorldEntityMgr_ResizeVector64(EntityStateOpsK22Vector64 *vec, u32 new_size, EntityStateOpsK22Record64 fill_item);
void        CWorldEntityMgr_ResetAllEntityPhysics(void);
void        CWorldEntityMgr_InitSpatialIndex(void);
void        CWorldEntityMgr_ExecuteEntityRenderEvents(void);
void        CWorldEntityMgr_InitSurfaceLightmaps(void);
K22D3dxMeshCom *CWorldEntityMgr_BuildMeshVertexBuffer(void);
void        CWorldEntityMgr_BuildLightmapAtlases(void);

/* Cross-module engine functions */
void                   CCScriptVM_UpdateEntitySpatialTransform(AcknexTypesENTITY *entity);
void                   CWorldEntityMgr_UpdateEntityVisualBoundingBox(K22VmEntityFull *entity);
void                   CWorldEntityMgr_WriteNetBufferBytes(void *net_buf, const void *data, u32 byte_count);
void                   CAudioMgr_ReleaseLoadedSoundSampleIfValid(void *sample);
void                  *CAudioMgr_ValidateAndResolveSoundHandle(void *sample);
void                   CWorldEntityMgr_UpdateEntityNetworkModel(K22VmEntityFull *entity, const char *model_name);
void                   CWorldEntityMgr_UpdateWorldBspTree(void *render_slot);
void                   CCScriptVM_UpdateEntityDynamicLight(AcknexTypesENTITY *entity);
void                   CWorldEntityMgr_FindOrAllocEntityMaterialSlot(AcknexTypesENTITY *entity);
void                   CPhysicsOde_ThrowVertex44VectorTooLongError(void);
void                  *crt_operator_new(u32 size_bytes);
void                   CPhysicsOde_FillBlock64Range(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, const EntityStateOpsK22Record64 *value);
void                   CPhysicsOde_CopyBackwardBlock64Range(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last, EntityStateOpsK22Record64 *dst_end);
EntityStateOpsK22Record64          **CWorldEntityMgr_EraseRange64(EntityStateOpsK22Vector64 *vec, EntityStateOpsK22Record64 **out_iter, EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *last);
void                   CWorldEntityMgr_CreateTextureMipmaps(void *texture_entry);
void                  *Acknex_EngineAllocAligned(u32 size_bytes);
s32                    mw_proc_0048cee1(u32 num_faces, u32 num_vertices, u32 options, u32 fvf, void *d3d_device, K22D3dxMeshCom **out_mesh);
K22MeshBufferLinkNode *CWorldEntityMgr_CreateMeshBufferLinkNode(K22D3dxMeshCom *mesh, u32 flags);
s32                    CWorldEntityMgr_AllocateLightmapRect(s32 width, s32 height, u32 *out_x, u32 *out_y);

#endif /* K22_ENTITY_ENTITY_STATE_HELPERS_H */

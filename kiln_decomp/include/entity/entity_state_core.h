#ifndef K22_ENTITY_ENTITY_STATE_CORE_H
#define K22_ENTITY_ENTITY_STATE_CORE_H

/* =========================================================================
 * Entity Handle Lookup, Spatial Grid, Bounding/Matrix & Vector Helpers
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/wmb_loader.h"

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif
#endif

#define K22_OBJ_HANDLE_INDEX_MASK         0x000FFFFFU
#define K22_ENTITY_LOOKUP_TABLE_BYTES     0x0FFFU
#define K22_ENTITY_LOOKUP_FILL_BYTE       0xFF
#define K22_SPATIAL_GRID_CELLS_BYTES      (0x4000U * 4U)
#define K22_SPATIAL_GRID_BUCKETS_BYTES    (0x40U * 4U)
#define K22_SPATIAL_GRID_INVALID_INDEX    0xFFFFFFFFU
#define K22_ACTIVE_ENTRY_FLAG_VALID       0x01U
#define K22_RINGBUF_FLAG_OVERFLOW         0x01U
#define K22_RECORD24_WORDS                6
#define K22_RECORD44_BYTES                0x2CU
#define K22_RECORD64_WORDS                16
#define K22_ENTITY_MAX_TOUCHED_LEAVES     64

#pragma pack(push, 4)

typedef struct K22PoolHeader {
    u32  reserved_00[2];
    u8  *base;
    u32  reserved_0c[2];
    s32  capacity;
    s32  stride;
} K22PoolHeader;

typedef struct K22RingBuffer {
    u32 reserved_00;
    s32 capacity;
    s32 read_pos;
    s32 write_pos;
    u32 reserved_10;
    u32 status_flags;
} K22RingBuffer;

typedef struct K22ActiveEntry44 {
    u32 reserved_00[8];
    s32 entry_id;
    u8  flags;
    u8  pad_0x25[7];
} K22ActiveEntry44;

typedef struct K22Record24 {
    u32 words[K22_RECORD24_WORDS];
} K22Record24;

typedef struct K22Record44 {
    u8 bytes[K22_RECORD44_BYTES];
} K22Record44;

typedef struct K22Record64 {
    u32 words[K22_RECORD64_WORDS];
} K22Record64;

typedef struct K22Vector44 {
    u32          reserved_00;
    K22Record44 *first;
    K22Record44 *last;
    K22Record44 *end;
} K22Vector44;

typedef struct K22Vector64 {
    u32          reserved_00;
    K22Record64 *first;
    K22Record64 *last;
    K22Record64 *end;
} K22Vector64;

typedef struct K22SpatialAssetDesc {
    char                        name[32];
    u32                         flags;
    struct K22SpatialAssetDesc *lod_next[3];
    void                       *data;
    s32                         num_frames;
    K22Vec3f                    min_bounds;
    K22Vec3f                    max_bounds;
} K22SpatialAssetDesc;

typedef struct K22BspLinkNode {
    struct K22BspLinkNode  *next;
    struct K22BspLinkNode **prev_ptr;
} K22BspLinkNode;

typedef struct K22EntityRenderState {
    K22SpatialAssetDesc *active_asset;
    u32                  reserved_04;
    K22Vec3f             world_pos;
    K22Vec3f             world_angles;
    K22Vec3f             world_scale;
    u8                   pad_0x2c[0x24];
    f32                  sort_dist_sq;
    u8                   pad_0x54[0x60];
    u8                   lod_level;
    u8                   pad_0xb5[3];
    u8                   light_blue;
    u8                   light_green;
    u8                   light_red;
    u8                   touched_leaf_count;
    u8                   pad_0xbc[0x24];
    K22Vec3f             vis_bmin;
    K22Vec3f             vis_bmax;
    u32                  internal_flags;
    u8                   pad_0xfc[0x18];
    s16                  touched_leaves[K22_ENTITY_MAX_TOUCHED_LEAVES];
} K22EntityRenderState;

typedef struct K22SpatialEntity {
    AcknexTypesENTITY               base;
    u8                   pad_0x258[0x3C];
    K22Mat3x3            rot_mat;
    K22BspLinkNode       bsp_link;
    u8                   pad_0x2c0[0x1C8];
    K22SpatialAssetDesc *asset;
    K22EntityRenderState render;
} K22SpatialEntity;

typedef struct K22EntityNode {
    u32                   handle_id;
    struct K22EntityNode *next;
    u32                   reserved_08;
    s32                   node_kind;
    var                   layer;
    u8                    pad_0x14[8];
    u32                   node_flags;
    u32                   reserved_20;
    K22SpatialEntity      entity;
} K22EntityNode;

typedef struct K22MeshBindingObj K22MeshBindingObj;
typedef struct K22MeshBindingVtbl {
    void *slots_00[27];
    void (K22_THISCALL *prepare_binding)(K22MeshBindingObj *self);
    K22SpatialEntity *(K22_THISCALL *get_owner_entity)(K22MeshBindingObj *self);
    void *slots_74[15];
    void *(K22_THISCALL *get_bsp_data)(K22MeshBindingObj *self);
} K22MeshBindingVtbl;

struct K22MeshBindingObj {
    const K22MeshBindingVtbl *vptr;
    u8                        pad_0x04[0x50];
    u32                       binding_state;
    u32                       reserved_58;
    void                     *level_data;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22PoolHeader, base) == 0x08, "K22PoolHeader.base mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PoolHeader, capacity) == 0x14, "K22PoolHeader.capacity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PoolHeader, stride) == 0x18, "K22PoolHeader.stride mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RingBuffer, status_flags) == 0x14, "K22RingBuffer.status_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ActiveEntry44) == 0x2C, "K22ActiveEntry44 must be 0x2C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ActiveEntry44, flags) == 0x24, "K22ActiveEntry44.flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22Record24) == 0x18, "K22Record24 must be 0x18 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Record44) == 0x2C, "K22Record44 must be 0x2C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Record64) == 0x40, "K22Record64 must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22SpatialAssetDesc, flags) == 0x20, "K22SpatialAssetDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SpatialAssetDesc, data) == 0x30, "K22SpatialAssetDesc.data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SpatialAssetDesc, min_bounds) == 0x38, "K22SpatialAssetDesc.min_bounds mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SpatialAssetDesc, max_bounds) == 0x44, "K22SpatialAssetDesc.max_bounds mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntityRenderState) == 0x194, "K22EntityRenderState must be 0x194 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderState, sort_dist_sq) == 0x50, "K22EntityRenderState.sort_dist_sq mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderState, lod_level) == 0xB4, "K22EntityRenderState.lod_level mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderState, touched_leaf_count) == 0xBB, "K22EntityRenderState.touched_leaf_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderState, vis_bmin) == 0xE0, "K22EntityRenderState.vis_bmin mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderState, vis_bmax) == 0xEC, "K22EntityRenderState.vis_bmax mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderState, internal_flags) == 0xF8, "K22EntityRenderState.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderState, touched_leaves) == 0x114, "K22EntityRenderState.touched_leaves mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SpatialEntity, rot_mat) == 0x294, "K22SpatialEntity.rot_mat mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SpatialEntity, bsp_link) == 0x2B8, "K22SpatialEntity.bsp_link mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SpatialEntity, asset) == 0x488, "K22SpatialEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SpatialEntity, render) == 0x48C, "K22SpatialEntity.render mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SpatialEntity) == 0x620, "K22SpatialEntity must be 0x620 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityNode, entity) == 0x24, "K22EntityNode.entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBindingVtbl, prepare_binding) == 0x6C, "K22MeshBindingVtbl.prepare_binding mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBindingVtbl, get_owner_entity) == 0x70, "K22MeshBindingVtbl.get_owner_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBindingVtbl, get_bsp_data) == 0xB0, "K22MeshBindingVtbl.get_bsp_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBindingObj, binding_state) == 0x54, "K22MeshBindingObj.binding_state mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshBindingObj, level_data) == 0x5C, "K22MeshBindingObj.level_data mismatch");

/* Module functions */
void               CWorldEntityMgr_RegisterObjectHandle(void *handle_table, void *object, u32 handle_id);
void               CWorldEntityMgr_ResetEntityLookupTable(void);
void               CWorldEntityMgr_MultiplyVec3ComponentWise(const K22Vec3f *vec_a, const K22Vec3f *vec_b, K22Vec3f *out_vec);
void K22_THISCALL  CWorldEntityMgr_UpdateMeshGeometryBinding(K22MeshBindingObj *self, u32 unused_arg);
void              *CWorldEntityMgr_ValidateElementAddress(void *pool, const void *addr);
void               CWorldEntityMgr_ExtractFileNameFromPath(const char *path);
void               CWorldEntityMgr_ClearSpatialGrid(void);
void               CWorldEntityMgr_CopyVertexRecords44(void *dst, u32 count, const void *src);
AcknexTypesENTITY            *CWorldEntityMgr_FindEntityById(s32 entity_id);
AcknexTypesENTITY            *CWorldEntityMgr_FindNodeDataById(s32 node_id);
void              *CWorldEntityMgr_FindActiveEntryById(s32 target_id);
void               CWorldEntityMgr_CopyMatrix3x3(const K22Mat3x3 *src, K22Mat3x3 *dst);
void               CWorldEntityMgr_Vec3Subtract(K22Vec3f *out_vec, const K22Vec3f *vec_a, const K22Vec3f *vec_b);
u32                CWorldEntityMgr_ValidateRingBufferBounds(K22RingBuffer *ring, s32 byte_count);
void               CWorldEntityMgr_UnlinkEntityNode(AcknexTypesENTITY *entity);
void               CWorldEntityMgr_CopyElements24(void *dst, u32 count, const void *src);
void K22_THISCALL  CWorldEntityMgr_EraseRange44(K22Vector44 *vec, K22Record44 **out_iter, K22Record44 *first, K22Record44 *last);
void K22_THISCALL  CWorldEntityMgr_EraseRange64(K22Vector64 *vec, K22Record64 **out_iter, K22Record64 *first, K22Record64 *last);

#endif /* K22_ENTITY_ENTITY_STATE_CORE_H */

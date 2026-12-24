#ifndef K22_ENTITY_ENTITY_STATE_OPS_H
#define K22_ENTITY_ENTITY_STATE_OPS_H

/* =========================================================================
 * Entity State Operations, Broadcast Buffer, Frustum Culling & Sort Helpers
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_ENT_COM_CALL __stdcall
#else
#define K22_ENT_COM_CALL
#endif

/* Entity render technique & flag bitmasks */
#define K22_TECHNIQUE_FLAG_DECAL_OR_METAL  0x00400000U
#define K22_TECHNIQUE_FLAG_UNLIT           0x00020000U
#define K22_TECHNIQUE_TILT_BIT7_MASK       0x80U
#define K22_TECHNIQUE_TILT_BIT6_MASK       0x40U
#define K22_TECHNIQUE_TILT_BIT5_MASK       0x20U

/* Broadcast / entry status flags */
#define K22_BROADCAST_WRAP_FLAG            0x00000002U
#define K22_ACTIVE_ENTRY_DIRTY_FLAG        0x00000004U
#define K22_EFLAG_LOCAL_ID                 0x00000004U
#define K22_ENTITY_ID_INDEX_MASK           0x000FFFFFU
#define K22_ENTITY_HANDLE_TAG_MASK         0xFFF00000U
#define K22_ENTITY_LEVEL_TAG               0x63000000U

/* Frustum culling & view constants */
#define K22_FRUSTUM_PLANE_COUNT            4
#define K22_FRUSTUM_OUTSIDE_ALL            0x10U
#define K22_VIEW_PIXEL_OFFSET_HALF         0.5
#define K22_VIEW_SUBPIXEL_BIAS_F           0.0625f
#define K22_D3D_LIGHT_SLOT_DWORDS          0x27U
#define K22_BIT_SHIFT_MASK                 0x1FU

#pragma pack(push, 4)

typedef struct EntityStateOpsK22Record64 {
    u32 dw_00;
    u32 dw_04;
    u32 dw_08;
    u8  is_passable_check;
    u8  pad_0d[3];
    u32 dw_10;
    u32 dw_14;
    u32 dw_18;
    u32 dw_1c;
    u32 dw_20;
    u32 dw_24;
    u32 dw_28;
    u32 dw_2c;
    u32 dw_30;
    u32 dw_34;
    u32 dw_38;
    u32 dw_3c;
} EntityStateOpsK22Record64;

typedef struct EntityStateOpsK22Vector64 {
    u32          allocator_pad;
    EntityStateOpsK22Record64 *first;
    EntityStateOpsK22Record64 *last;
    EntityStateOpsK22Record64 *end;
} EntityStateOpsK22Vector64;

typedef struct K22Pair64 {
    EntityStateOpsK22Record64 *first;
    EntityStateOpsK22Record64 *second;
} K22Pair64;

typedef u8 (*K22Record64Pred)(const EntityStateOpsK22Record64 *lhs, const EntityStateOpsK22Record64 *rhs);

typedef struct EntityStateOpsK22BspLinkNode {
    struct EntityStateOpsK22BspLinkNode  *next;
    struct EntityStateOpsK22BspLinkNode **prev_ptr;
} EntityStateOpsK22BspLinkNode;

typedef struct K22AreaNode {
    s32                 axis;
    f32                 dist;
    struct K22AreaNode *children[2];
    EntityStateOpsK22BspLinkNode      entities_head;
} K22AreaNode;

typedef struct K22EntityStateSnapshot {
    char  *type;
    AcknexTypesVECTOR pos;
    AcknexTypesANGLE  angle;
    AcknexTypesVECTOR scale;
    s32    flags;
    var    frame;
    var    nextframe;
    var    skin;
    var    ambient;
    var    albedo;
    var    alpha;
    var    lightrange;
    var    blue;
    var    green;
    var    red;
} K22EntityStateSnapshot;

typedef struct K22EntityTailSnapshot {
    AcknexTypesMATERIAL *material;
    s32       intern1[3];
    s32       flags2;
    char     *attachname;
} K22EntityTailSnapshot;

typedef struct K22EntAssetDesc {
    u8    pad_0x00[0x20];
    u32   flags;
    u8    pad_0x24[0x0C];
    void *data;
    s32   num_frames;
} K22EntAssetDesc;

typedef struct K22VmEntityFull {
    AcknexTypesENTITY                  base;
    u8                      pad_0x258[0x10];
    s32                     physics_disabled;
    u32                     collider_id;
    u32                     pad_0x270;
    AcknexTypesENTITY                 *parent_entity;
    f32                     world_bmin_f[3];
    f32                     world_bmax_f[3];
    u8                      pad_0x290[0x28];
    EntityStateOpsK22BspLinkNode          bsp_link;
    u8                      pad_0x2c0[0x84];
    K22EntityStateSnapshot  snapshot_a;
    K22EntityTailSnapshot   tail_a;
    K22EntityStateSnapshot  snapshot_b;
    K22EntityStateSnapshot  snapshot_c;
    K22EntityTailSnapshot   tail_b;
    K22EntityTailSnapshot   tail_c;
    K22EntAssetDesc        *asset;
    K22EntAssetDesc        *prev_asset;
    K22EntAssetDesc        *attach_asset;
    K22Vec3f                world_pos_f;
    K22Vec3f                world_angles_f;
    K22Vec3f                world_scale_f;
    u8                      pad_0x4b8[0x28];
    f32                     interp_curr_time;
    f32                     interp_prev_time;
    K22Vec3f                interp_curr_pos;
    K22Vec3f                interp_prev_pos;
    u8                      pad_0x500[0x42];
    u8                      packed_alpha;
    u8                      packed_albedo;
    u8                      light_blue;
    u8                      light_green;
    u8                      light_red;
    u8                      dirty_light_flag;
    u8                      pad_0x548[8];
    s16                     frame_curr;
    s16                     frame_next;
    s16                     pad_0x554;
    s16                     packed_ambient;
    f32                     frame_frac;
    u8                      pad_0x55c[0x10];
    K22Vec3f                cull_bmin_f;
    K22Vec3f                cull_bmax_f;
    u32                     internal_flags;
    f32                     anim_time_offset_f;
    u8                      pad_0x58c[0x94];
} K22VmEntityFull;

typedef struct K22DynamicLightSlot {
    AcknexTypesENTITY *owner_entity;
    u32     fields[38];
} K22DynamicLightSlot;

typedef struct EntityStateOpsK22ActiveEntry44 {
    u32 data_00[8];
    u32 id;
    u32 flags;
    u32 tail_28;
} EntityStateOpsK22ActiveEntry44;

typedef struct K22FrustumPlane {
    K22Vec3f normal;
    f32      dist;
    u32      flags;
    u8       near_flag;
    u8       far_flag;
    u8       pad_0x16[2];
} K22FrustumPlane;

typedef struct K22MeshVertex52 {
    K22Vec3f pos;
    K22Vec3f normal;
    f32      u;
    f32      v;
    u32      pad_0x20[2];
    K22Vec3f tangent;
} K22MeshVertex52;

typedef struct K22TextureCacheEntry {
    char                        name[32];
    u32                         flags;
    struct K22TextureCacheEntry *self_a;
    struct K22TextureCacheEntry *self_b;
    struct K22TextureCacheEntry *self_c;
    u8                          pad_0x30[0x24];
} K22TextureCacheEntry;

typedef struct EntityStateOpsK22ComUnknown K22ComUnknown;
typedef struct EntityStateOpsK22ComUnknownVtbl {
    s32 (K22_ENT_COM_CALL *QueryInterface)(K22ComUnknown *self, const void *riid, void **ppv);
    u32 (K22_ENT_COM_CALL *AddRef)(K22ComUnknown *self);
    u32 (K22_ENT_COM_CALL *Release)(K22ComUnknown *self);
} EntityStateOpsK22ComUnknownVtbl;
struct EntityStateOpsK22ComUnknown {
    const EntityStateOpsK22ComUnknownVtbl *lpVtbl;
};

typedef struct K22D3dLightDevice K22D3dLightDevice;
typedef struct K22D3dLightDeviceVtbl {
    void *reserved_0x00_to_0xd0[53];
    s32 (K22_ENT_COM_CALL *LightEnable)(K22D3dLightDevice *self, u32 index, s32 enable);
} K22D3dLightDeviceVtbl;
struct K22D3dLightDevice {
    const K22D3dLightDeviceVtbl *lpVtbl;
};

typedef struct K22D3dxMeshCom K22D3dxMeshCom;
typedef struct K22D3dxMeshComVtbl {
    s32 (K22_ENT_COM_CALL *QueryInterface)(K22D3dxMeshCom *self, const void *riid, void **ppv);
    u32 (K22_ENT_COM_CALL *AddRef)(K22D3dxMeshCom *self);
    u32 (K22_ENT_COM_CALL *Release)(K22D3dxMeshCom *self);
    void *reserved_0x0c;
    u32 (K22_ENT_COM_CALL *GetNumFaces)(K22D3dxMeshCom *self);
    u32 (K22_ENT_COM_CALL *GetNumVertices)(K22D3dxMeshCom *self);
    void *reserved_0x18_to_0x40[11];
    s32 (K22_ENT_COM_CALL *LockIndexBuffer)(K22D3dxMeshCom *self, u32 flags, void **pp_data);
    s32 (K22_ENT_COM_CALL *UnlockIndexBuffer)(K22D3dxMeshCom *self);
} K22D3dxMeshComVtbl;
struct K22D3dxMeshCom {
    const K22D3dxMeshComVtbl *lpVtbl;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(EntityStateOpsK22Record64) == 0x40, "K22Record64 must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(EntityStateOpsK22Vector64) == 0x10, "K22Vector64 must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntityStateSnapshot) == 0x54, "K22EntityStateSnapshot must be 0x54 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntityTailSnapshot) == 0x18, "K22EntityTailSnapshot must be 0x18 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, physics_disabled) == 0x268, "K22VmEntityFull.physics_disabled mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, collider_id) == 0x26C, "K22VmEntityFull.collider_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, parent_entity) == 0x274, "K22VmEntityFull.parent_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, world_bmin_f) == 0x278, "K22VmEntityFull.world_bmin_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, world_bmax_f) == 0x284, "K22VmEntityFull.world_bmax_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, bsp_link) == 0x2B8, "K22VmEntityFull.bsp_link mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, snapshot_a) == 0x344, "K22VmEntityFull.snapshot_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, tail_a) == 0x398, "K22VmEntityFull.tail_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, snapshot_b) == 0x3B0, "K22VmEntityFull.snapshot_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, snapshot_c) == 0x404, "K22VmEntityFull.snapshot_c mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, tail_b) == 0x458, "K22VmEntityFull.tail_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, tail_c) == 0x470, "K22VmEntityFull.tail_c mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, asset) == 0x488, "K22VmEntityFull.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, prev_asset) == 0x48C, "K22VmEntityFull.prev_asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, attach_asset) == 0x490, "K22VmEntityFull.attach_asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, world_pos_f) == 0x494, "K22VmEntityFull.world_pos_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, world_angles_f) == 0x4A0, "K22VmEntityFull.world_angles_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, world_scale_f) == 0x4AC, "K22VmEntityFull.world_scale_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, interp_curr_time) == 0x4E0, "K22VmEntityFull.interp_curr_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, interp_curr_pos) == 0x4E8, "K22VmEntityFull.interp_curr_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, interp_prev_pos) == 0x4F4, "K22VmEntityFull.interp_prev_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, packed_alpha) == 0x542, "K22VmEntityFull.packed_alpha mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, packed_ambient) == 0x556, "K22VmEntityFull.packed_ambient mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, cull_bmin_f) == 0x56C, "K22VmEntityFull.cull_bmin_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, cull_bmax_f) == 0x578, "K22VmEntityFull.cull_bmax_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, internal_flags) == 0x584, "K22VmEntityFull.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityFull, anim_time_offset_f) == 0x588, "K22VmEntityFull.anim_time_offset_f mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22VmEntityFull) == 0x620, "K22VmEntityFull must be 0x620 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22DynamicLightSlot) == 0x9C, "K22DynamicLightSlot must be 0x9C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(EntityStateOpsK22ActiveEntry44) == 0x2C, "K22ActiveEntry44 must be 0x2C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22FrustumPlane) == 0x18, "K22FrustumPlane must be 0x18 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22MeshVertex52) == 0x34, "K22MeshVertex52 must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22TextureCacheEntry) == 0x54, "K22TextureCacheEntry must be 0x54 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dLightDeviceVtbl, LightEnable) == 0xD4, "LightEnable vtable offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dxMeshComVtbl, GetNumFaces) == 0x10, "GetNumFaces vtable offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dxMeshComVtbl, GetNumVertices) == 0x14, "GetNumVertices vtable offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dxMeshComVtbl, LockIndexBuffer) == 0x44, "LockIndexBuffer vtable offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dxMeshComVtbl, UnlockIndexBuffer) == 0x48, "UnlockIndexBuffer vtable offset mismatch");

/* Shared view / clock globals (defined in render/view_render.c) */
extern K22View  *g_active_view;
extern K22Vec3f  g_view_eye_pos;
extern K22Vec3f  g_view_eye_dir;
extern f64       g_sim_clock_seconds;
extern s32       g_view_viewport_left;

/* Module functions */
void         CWorldEntityMgr_AppendBroadcastBuffer(const u8 *data, s32 length);
u32          CWorldEntityMgr_GetEntityRenderTechnique(const K22VmEntityFull *entity);
void         CWorldEntityMgr_ReleaseEntityRenderSlot(AcknexTypesENTITY *entity);
void         CWorldEntityMgr_CalcEntityCameraVector(void);
EntityStateOpsK22Record64 *CWorldEntityMgr_CopyElement64(EntityStateOpsK22Record64 *dst, const EntityStateOpsK22Record64 *src);
void         CWorldEntityMgr_HeapSiftUp(EntityStateOpsK22Record64 *heap, s32 hole_idx, s32 top_idx, EntityStateOpsK22Record64 item, K22Record64Pred pred);
void         CWorldEntityMgr_CopyElements64(EntityStateOpsK22Record64 *dst, u32 count, const EntityStateOpsK22Record64 *src);
EntityStateOpsK22Record64 *CWorldEntityMgr_CopyRange64(const EntityStateOpsK22Record64 *first, const EntityStateOpsK22Record64 *last, EntityStateOpsK22Record64 *dst);
void         CWorldEntityMgr_SetViewParameters(K22View *view);
u32          CWorldEntityMgr_CullEntityFrustum(void);
void         CWorldEntityMgr_RotateRange64(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *mid, EntityStateOpsK22Record64 *last);
void         CWorldEntityMgr_ForwardToPhysicsMgr(K22Vec3f *vec);
void         CWorldEntityMgr_MarkEntryDirtyById(u32 entry_id);
void        *CWorldEntityMgr_AppendVertexData24(void *dst, u32 count, const void *src);
void        *CWorldEntityMgr_AppendVertexData44(void *dst, u32 count, const void *src);
EntityStateOpsK22Record64 *CWorldEntityMgr_Thunk_CopyElements64(EntityStateOpsK22Record64 *dst, u32 count, const EntityStateOpsK22Record64 *src);
void         CWorldEntityMgr_TriggerEntityBatchUpdate(const AcknexTypesENTITY *entity);
void         CWorldEntityMgr_ReleaseLevelMediaInterface(void);

/* Cross-module engine functions */
void             CMath_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
EntityStateOpsK22ActiveEntry44 *CWorldEntityMgr_FindActiveEntryById(u32 entry_id);
void             CWorldEntityMgr_CopyElements24(void *dst, u32 count, const void *src);
void             CWorldEntityMgr_CopyVertexRecords44(void *dst, u32 count, const void *src);
void             CWorldEntityMgr_WriteNetBufferInt16(CWorldEntityMgr *mgr, s32 value);

#endif /* K22_ENTITY_ENTITY_STATE_OPS_H */

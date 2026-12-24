#ifndef K22_ENTITY_ACKNEX_ENTITY_API_CORE_H
#define K22_ENTITY_ACKNEX_ENTITY_API_CORE_H

/* =========================================================================
 * Core Acknex Entity APIs: Mesh/LOD Selection, Scanning, Actions & Hulls
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#define K22_FASTCALL __fastcall
#else
#define K22_THISCALL
#define K22_FASTCALL
#endif

/* Entity and asset bitflags */
#define K22_EFLAG_CLIENT_SEND_READY       0x00000010
#define K22_ASSET_MODEL_FLAG              0x00000020U
#define K22_ASSET_SPRITE_FLAG             0x00000040U
#define K22_ASSET_MESH_OR_TERRAIN_MASK    0x000000A0U
#define K22_ENT_HANDLE_LOCAL_MASK         0xFFF00000U
#define K22_ENT_HANDLE_LOCAL_TAG          0x05000000U
#define K22_ENT_HANDLE_LAYER_TAG          0x08000000U
#define K22_ENT_NET_PKT_FRAME             0x90
#define K22_ENT_ACTION_ALLOC_BYTES        0x0644U
#define K22_ENT_ACTION_FLAGS_DEFAULT      0x4000U
#define K22_ENT_FRAMES_OP_VERT_GET        0
#define K22_ENT_FRAMES_OP_VERT_COUNT      2
#define K22_ENT_FRAMES_OP_FRAME_COUNT     3
#define K22_ENT_FRAMES_OP_SKIN_COUNT      4

/* Palette sanitization constants */
#define K22_PALETTE_ENTRY_COUNT           255
#define K22_PALETTE_BLACK_MIN_CHANNEL     8U
#define K22_PALETTE_WHITE_OFFSET          0x2FDU

/* Persistent variable & search path table constants */
#define K22_SEARCH_PATH_SLOT_COUNT        32
#define K22_SEARCH_PATH_TABLE_BYTES       0x80U

/* Frame blending & bounding box constants */
#define K22_FRAME_FRAC_MASK               0x03FF
#define K22_BLEND_PERCENT_SCALE           0.01f
#define K22_BLEND_FRAC_THRESHOLD          0.01f
#define K22_BBOX_MIN_EXTENT               1.0f

/* Hull & scan query constants */
#define K22_HULL_QUERY_TYPE_ENT           6U
#define K22_TRACE_CHECK_HULL_BIT          0x00001000U
#define K22_SCAN_KIND_MASK                0x0001C000U
#define K22_SCAN_KIND_ENTS                0x00000000U
#define K22_SCAN_KIND_PATHS               0x00008000U
#define K22_SCAN_KIND_NODES               0x0000C000U
#define K22_SCAN_KIND_POS                 0x00010000U
#define K22_SCAN_KIND_LIGHTS              0x00014000U
#define K22_SCAN_MODE_LIMIT_BIT           0x00040000U
#define K22_SCAN_MAX_DIST_INIT            1000000.0f
#define K22_SCAN_MAX_DIST_CUTOFF          999998.99
#define K22_SCAN_MANHATTAN_FACTOR         1.5f
#define K22_SCAN_DEG_TO_HALF_RAD          0.008726646192371845
#define K22_SCAN_DEG_TO_BAMS16            182.0444444444444
#define K22_SCAN_BAMS16_TO_DEG            0.0054931640625f
#define K22_SCAN_HALF_SCALE               0.5f
#define K22_SCAN_FULL_PAN_LIMIT           359.9
#define K22_SCAN_FULL_TILT_LIMIT          179.9
#define K22_SCAN_WRAP_CIRCLE_DEG          360.0f
#define K22_SCAN_COLOR_BYTE_SCALE         255.0
#define K22_SCAN_EVENT_DETECT             0x1C00
#define K22_SCAN_EVENT_SCAN               0x2000
#define K22_BSP_REGION_ELEM_A_STRIDE      36
#define K22_BSP_REGION_ELEM_B_STRIDE      24

#pragma pack(push, 4)

typedef struct K22EntContactRecord {
    u32 fields[5];
} K22EntContactRecord;

typedef struct K22EntContactVector {
    u32                  reserved_00;
    K22EntContactRecord *first;
    K22EntContactRecord *last;
    K22EntContactRecord *end;
} K22EntContactVector;

typedef struct K22EntAssetHeader {
    char                      name[32];
    u32                       flags;
    struct K22EntAssetHeader *lod_meshes[3];
    u32                      *model_data;
    s32                       num_frames;
} K22EntAssetHeader;

typedef struct K22EntMeshMetrics {
    u8  pad_0x00[0x3C];
    s32 num_verts;
} K22EntMeshMetrics;

typedef struct K22EntMeshData {
    s32 metrics_offset;
    s32 first_frame_offset;
    s32 num_frames;
    s32 second_frame_offset;
    u8  pad_0x10[0x0C];
    s32 num_bones;
    s32 skins_offset;
    s32 num_skins;
} K22EntMeshData;

typedef struct K22EntRuntimeRecord {
    AcknexTypesENTITY             base;
    u8                 pad_0x258[0x18];
    u32                state_flags;
    u8                 pad_0x274[0xD0];
    char              *snap_type;
    AcknexTypesVECTOR             snap_pos;
    u8                 pad_0x354[0x134];
    K22EntAssetHeader *asset;
    u32                default_mesh;
    u8                 pad_0x490[0xB0];
    u8                 lod_index;
    u8                 pad_0x541[0x43];
    u32                anim_flags;
    void              *bone_slots[3];
} K22EntRuntimeRecord;

typedef struct K22EntActionSymbolEntry {
    struct K22EntActionSymbolEntry *next;
    char                           *name;
    u32                             flags;
    s32                             sym_type;
    void                           *obj_ptr;
} K22EntActionSymbolEntry;

typedef struct K22EntActionScriptObj {
    struct K22EntActionScriptObj *next;
    u32                           action_type;
    const char                   *name;
    u32                           reserved_0c;
    void                         *entry_ptr;
    u32                           extra_flag;
} K22EntActionScriptObj;

typedef struct K22EntActionBlock {
    u32                 handle_id;
    u32                 reserved_04;
    const char         *name;
    u32                 entity_flag;
    u32                 reserved_10[3];
    u32                 flags;
    AcknexTypesENTITY             *entity_ptr;
    K22EntRuntimeRecord entity;
} K22EntActionBlock;

typedef struct K22EntBspHullQuery {
    u32             query_type;
    u32             reserved_04[2];
    K22Vec3f        sweep_min;
    K22Vec3f        sweep_max;
    K22Vec3f        box_min;
    K22Vec3f        box_max;
    const K22Vec3f *start_pos;
    const K22Vec3f *end_pos;
    u8              pad_0x44[0x50];
    AcknexTypesENTITY         *ignore_entity;
    u8              pad_0x98[0x08];
} K22EntBspHullQuery;

typedef struct K22EntScanNodeSlot {
    const AcknexTypesVECTOR *pos;
    var           dist;
    u32           reserved_08[2];
} K22EntScanNodeSlot;

typedef struct K22EntScanPosEntry {
    u32      reserved_00;
    K22Vec3f pos;
    K22Vec3f ang;
    u8       pad_0x1C[0x1C];
} K22EntScanPosEntry;

typedef struct K22EntScanLightEntry {
    u32      reserved_00;
    K22Vec3f pos;
    f32      blue;
    f32      green;
    f32      red;
    f32      max_range;
    u32      reserved_20;
} K22EntScanLightEntry;

typedef struct K22EntScanPathRegion {
    u8     pad_0x00[0x18];
    s32    count_a;
    u8     pad_0x1C[0x0C];
    s32    count_b;
    AcknexTypesVECTOR origin;
} K22EntScanPathRegion;

typedef struct K22EntLevelCollisionState {
    s32                        pos_count;
    const K22EntScanPosEntry  *pos_entries;
    u32                        pad_0x08[2];
    s32                        light_count;
    const K22EntScanLightEntry *light_entries;
    u32                        pad_0x18[2];
    s32                        path_count;
    const K22EntScanPathRegion *path_regions;
    u8                         pad_0x28[0x54];
    CBspCollisionTree          tree;
} K22EntLevelCollisionState;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22EntContactRecord) == 0x14, "K22EntContactRecord must be 20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntContactVector) == 0x10, "K22EntContactVector must be 16 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntAssetHeader, flags) == 0x20, "K22EntAssetHeader.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntAssetHeader, lod_meshes) == 0x24, "K22EntAssetHeader.lod_meshes mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntAssetHeader, model_data) == 0x30, "K22EntAssetHeader.model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntAssetHeader, num_frames) == 0x34, "K22EntAssetHeader.num_frames mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntMeshMetrics, num_verts) == 0x3C, "K22EntMeshMetrics.num_verts mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntMeshData, num_bones) == 0x1C, "K22EntMeshData.num_bones mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntMeshData, num_skins) == 0x24, "K22EntMeshData.num_skins mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntRuntimeRecord, state_flags) == 0x270, "K22EntRuntimeRecord.state_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntRuntimeRecord, snap_type) == 0x344, "K22EntRuntimeRecord.snap_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntRuntimeRecord, asset) == 0x488, "K22EntRuntimeRecord.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntRuntimeRecord, default_mesh) == 0x48C, "K22EntRuntimeRecord.default_mesh mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntRuntimeRecord, lod_index) == 0x540, "K22EntRuntimeRecord.lod_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntRuntimeRecord, bone_slots) == 0x588, "K22EntRuntimeRecord.bone_slots mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntActionBlock, entity_ptr) == 0x20, "K22EntActionBlock.entity_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntActionBlock, entity) == 0x24, "K22EntActionBlock.entity mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntBspHullQuery) == 0xA0, "K22EntBspHullQuery must be 160 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntBspHullQuery, ignore_entity) == 0x94, "K22EntBspHullQuery.ignore_entity mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntScanNodeSlot) == 0x10, "K22EntScanNodeSlot must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntScanPosEntry) == 0x38, "K22EntScanPosEntry must be 56 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntScanLightEntry) == 0x24, "K22EntScanLightEntry must be 36 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntScanPathRegion, origin) == 0x2C, "K22EntScanPathRegion.origin mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntLevelCollisionState, tree) == 0x7C, "K22EntLevelCollisionState.tree mismatch");

/* Shared cross-module globals present in symbol_addrs.txt */
extern s32 g_render_freeze_flag;

/* Cross-module engine prototypes present in symbol_addrs.txt */
s32  K22_FASTCALL CBspCollisionTree_TestPointContents(CBspCollisionTree *tree, s32 node_idx, const K22Vec3f *point);
void Acknex_ReadFromSaveBuffer(void *dst, u32 byte_count);
void Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);
void CBspCollisionTree_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
void *Acknex_BusyWaitVarTicks(const K22EntAssetHeader *asset, var frame_var);
void Acknex_InterpolateModelFrameVertices(
    K22EntRuntimeRecord *entity,
    const void *cur_frame,
    const void *next_frame,
    f32 frame_frac,
    f32 blend_weight,
    s32 additive_flag);
void Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
void CWorldEntityMgr_ComputeSweptBoxBounds(
    const K22Vec3f *start_pos,
    const K22Vec3f *bmin,
    const K22Vec3f *bmax,
    const K22Vec3f *end_pos,
    K22Vec3f *out_min,
    K22Vec3f *out_max);
void K22_FASTCALL CBspCollisionTree_TraverseSectorTreeEntityCollisions(
    CBspCollisionTree *tree,
    const K22EntBspHullQuery *query);
void Acknex_GetEntityVertexPosition(K22Vec3f *out_pos, const AcknexTypesENTITY *entity, s32 vert_index);
void Acknex_SetEntityVertexPositionAndUpdateBounds(const K22Vec3f *pos, AcknexTypesENTITY *entity, s32 vert_index);
void CMath_GenerateRandomVector(const K22Vec3f *src_vec, var *dst_var_vec);
void CMath_AnglesToDirectionVector(K22Vec3f *out_dir, f32 pan_deg, f32 tilt_deg);
f32  Acknex_VecToPanAngle(const K22Vec3f *vec);
f32  Acknex_VecToTiltAngle(const K22Vec3f *vec, f32 length);
u32  CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);
void CWorldEntityMgr_WriteNetBufferByte(CWorldEntityMgr *mgr, s32 value);
void CWorldEntityMgr_WriteNetBufferInt16(CWorldEntityMgr *mgr, s32 value);
void CWorldEntityMgr_WriteNetBufferInt32(CWorldEntityMgr *mgr, s32 value);
void CWorldEntityMgr_TriggerEntityBatchUpdate(const AcknexTypesENTITY *entity);
s32  Acknex_RegisterBitmapSymbol(const char *name);
void CCScriptVM_InitEntityDefaults(AcknexTypesENTITY *entity);

/* Module functions (entity/acknex_entity_api_core) */
s32               Acknex_IsClientNetworkSendReady(const void *entity_ptr);
u32  K22_THISCALL Acknex_GetContactVectorElementCount(const K22EntContactVector *vec);
u32  K22_THISCALL Acknex_SelectActiveEntityMeshFrame(const K22EntAssetHeader *asset);
void              Acknex_CopyPathAndStripExtension(const char *src_path, char *dst_path);
void              Acknex_CopyBackward20ByteElements(const K22EntContactRecord *first, const K22EntContactRecord *last, K22EntContactRecord *dst_end);
void             *Acknex_ResolveActiveEntityLODMesh(void);
void              Acknex_SanitizePaletteBlackEntries(u32 palette_handle);
void              Acknex_GetEntityBoundingBoxDimensions(const AcknexTypesENTITY *entity, K22Vec3f *out_dims);
s32               Acknex_Thunk_TestPointContents(const K22Vec3f *point);
s32               Acknex_DeserializePersistentVariables(void);
void              Acknex_FreeSearchPaths(void);
void              Acknex_ApplyOrientedMoveDisplacement(K22Vec3f *rel_vec, const K22Vec3f *angles_deg, K22Vec3f *abs_vec);
var               Acknex_BlendEntityAnimationFrames(K22EntRuntimeRecord *entity, var frame_var, var next_frame_var, var blend_percent, s32 additive_flag);
void              Acknex_CheckEntityBspCollisionHull(AcknexTypesENTITY *entity);
var               Acknex_EntDispatch_EntFrames(var *vec_inout, AcknexTypesENTITY *entity, var vert_idx_var, s32 op_mode);
var               Acknex_ScanEntityOrScanPath(const AcknexTypesVECTOR *pos, const AcknexTypesANGLE *ang, const AcknexTypesVECTOR *cone, s32 scan_mode);
void              Acknex_BroadcastEntityFrameUpdate(const AcknexTypesENTITY *entity, var frame_var, var next_frame_var);
K22EntActionBlock *Acknex_DefineEntityAction(const char *action_name);

#endif /* K22_ENTITY_ACKNEX_ENTITY_API_CORE_H */

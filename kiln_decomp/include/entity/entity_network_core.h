#ifndef K22_ENTITY_ENTITY_NETWORK_CORE_H
#define K22_ENTITY_ENTITY_NETWORK_CORE_H

/* =========================================================================
 * Kabus 22 Entity Network Ring Buffers, Client Roster & Delta Serialization
 * ========================================================================= */

#include "engine_globals.h"
#include "network/dplay_session.h"
#include "script/vm_dispatch_core.h"
#include "vfs/model_loader.h"

/* Ring buffer & network packet constants */
#define K22_NET_BYTE_MIN                    0
#define K22_NET_BYTE_MAX                    0xFF
#define K22_NET_INT16_MIN                   (-0x8000)
#define K22_NET_INT16_MAX                   0x7FFF
#define K22_NET_INT24_MIN                   (-0x800000)
#define K22_NET_INT24_MAX                   0x7FFFFF
#define K22_NET_WRAP_PAD_BYTE               1
#define K22_NET_STR_BUF_LIMIT               0x7FFU
#define K22_NET_STR_TERM_SENTINEL           0xFFU

#define K22_NET_PKT_SPAWN_LOCAL             3
#define K22_NET_PKT_REMOVE                  4
#define K22_NET_PKT_PLAY_SOUND              5
#define K22_NET_PKT_EFFECT                  6
#define K22_NET_PKT_CLOCK_SYNC              7
#define K22_NET_PKT_LEVEL_JOIN              9
#define K22_NET_PKT_ARRAY_SYNC              10
#define K22_NET_PKT_EXEC_ACTION             0x0B
#define K22_NET_PKT_SET_SKILL               0x0E
#define K22_NET_PKT_SET_SKILL_VEC           0x0F
#define K22_NET_PKT_SET_LOCAL_FN            0x12
#define K22_NET_PKT_ALLOC_LOCAL             0x13
#define K22_NET_PKT_CLOCK_TAG_NL            10

#define K22_NET_DELTA_GROUP_MASK            0xC0U
#define K22_NET_DELTA_GROUP_A               0x40U
#define K22_NET_DELTA_GROUP_B               0x80U
#define K22_NET_DELTA_GROUP_C               0xC0U

#define K22_NET_BIT_0                       0x01U
#define K22_NET_BIT_1                       0x02U
#define K22_NET_BIT_2                       0x04U
#define K22_NET_BIT_3                       0x08U
#define K22_NET_BIT_4                       0x10U
#define K22_NET_BIT_5                       0x20U

#define K22_NET_CLIENT_MODE_SV              1
#define K22_NET_CLIENT_MODE_CL              2
#define K22_NET_SYNC_ENTITY_ALL             3
#define K22_NET_SYNC_ENTITY_SEND            2
#define K22_NET_SYNC_ENTITY_TICK            0
#define K22_NET_SYNC_ENTITY_JOIN            1
#define K22_NET_REPLICA_EXISTS_ONLY         2

#define K22_NET_STATE_BROADCAST_BIT         0x0080U
#define K22_NET_STATE_FRAME_READY           0x0200U
#define K22_NET_STATE_ACTIVE_CYCLE          0x0280U
#define K22_NET_STATE_HAS_UPDATES           0x0400U
#define K22_NET_STATE_PING_READY            0x0800U
#define K22_NET_STATE_FORCE_TICK            0x0880U

#define K22_NET_SENTINEL_TARGET             0xAFFEAFFEU
#define K22_NET_PLAYER_NAME_LEN             0x20
#define K22_NET_EVENT_CLIENT_JOIN           0x8000
#define K22_NET_EVENT_CLIENT_ACTION         0x8800
#define K22_NET_EVENT_CLIENT_ARRAY          0x9400

#define K22_NET_CLIENT_REC_SYNCING          0x02U
#define K22_NET_CLIENT_REC_DISCONNECT       0x04U

#define K22_NET_EFLAG_LOCAL_REMOVE          0x04
#define K22_NET_EFLAG_NO_RENDER             0x40
#define K22_NET_EFLAG_DEFAULT               0x1000
#define K22_NET_ASSET_MODEL_OR_TERRAIN      0xA0U
#define K22_NET_ASSET_SPRITE_FLAG           0x10U
#define K22_NET_ASSET_SKY_FLAG              0x04U
#define K22_NET_ASSET_HIGH_ROLL_BIT         0x80U
#define K22_NET_ENTITY_POS_DIRTY            0x40U
#define K22_NET_ENTITY_ANGLE_DIRTY          0x20U
#define K22_NET_ENTITY_MODEL_DIRTY          0x40000U
#define K22_NET_FLAGS_LOW_BYTE_MASK         0xFF0000FFU
#define K22_NET_FLAGS2_KEEP_HI_MASK         0xFFFFFF00U
#define K22_NET_BYTE_LOW_MASK               0x000000FFU
#define K22_NET_HANDLE_INDEX_MASK           0x000FFFFFU
#define K22_NET_HANDLE_LOCAL_TAG            0x05000000U

#define K22_NET_CLOCK_INIT_TIME             1.0
#define K22_NET_CLOCK_INIT_STEP             0.05
#define K22_NET_INTERP_MAX_LAG              0.5
#define K22_NET_QUANT_BYTE_SCALE            255.5
#define K22_NET_QUANT_ROLL_MAX              16.0f
#define K22_NET_QUANT_AMBIENT_MAX           200.0f
#define K22_NET_QUANT_AMBIENT_BIAS          0x19000
#define K22_NET_QUANT_LIGHT_MAX             2000.0f
#define K22_NET_QUANT_COLOR_MAX             255.0f
#define K22_NET_QUANT_ALPHA_MAX             100.0f
#define K22_NET_DEG_FULL_CIRCLE             360.0
#define K22_NET_DEG_SIGNED_HALF             32767.5
#define K22_NET_BAMS16_PER_DEG              182.04444444444445
#define K22_NET_DEG_PER_BAMS16              0.0054931640625
#define K22_NET_ANGLE15_MASK                0x7FFF

#define K22_NET_CLIENT_IN_SHIFT             11
#define K22_NET_IO_BUF_SHIFT                10
#define K22_NET_POOL_MB_SHIFT               20

#pragma pack(push, 4)

typedef struct K22NetEntitySnapshot {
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
} K22NetEntitySnapshot;

typedef struct K22NetEntityAsset {
    u8                  pad_0x00[0x20];
    u32                 flags;
    u8                  pad_0x24[0x0C];
    const ModelLoaderK22ModelData *model_data;
    s32                 num_frames;
    u8                  pad_0x38[0x18];
    AcknexTypesMATERIAL           *material;
} K22NetEntityAsset;

typedef struct K22NetEntityRenderBlock {
    K22NetEntityAsset *asset_copy;
    void              *attach_asset;
    K22Vec3f           world_pos_f;
    K22Vec3f           world_angles_f;
    K22Vec3f           world_scale_f;
    u8                 pad_0x4B8[0x28];
    f32                pos_curr_time;
    f32                pos_prev_time;
    f32                pos_curr[3];
    f32                pos_prev[3];
    f32                ang_curr_time[3];
    f32                ang_prev_time[3];
    f32                ang_curr[3];
    f32                ang_prev[3];
    f32                frame_curr_time;
    f32                frame_prev_time;
    f32                frame_curr;
    f32                frame_prev;
    u8                 render_dirty_byte;
    u8                 pad_0x541;
    u8                 alpha_byte;
    u8                 albedo_byte;
    u8                 light_blue;
    u8                 light_green;
    u8                 light_red;
    u8                 pad_0x547;
    u32                pad_0x548[2];
    s16                frame_curr_idx;
    s16                frame_next_idx;
    u16                pad_0x554;
    s16                ambient_s16;
    f32                frame_frac;
    u8                 pad_0x55C[0x28];
    u32                internal_flags;
} K22NetEntityRenderBlock;

typedef struct K22NetEntityExt {
    AcknexTypesENTITY                  base;
    u8                      pad_0x258[0xEC];
    K22NetEntitySnapshot    snapshot_a;
    u32                     pad_0x398[4];
    s32                     flags2_snap;
    char                   *attachname_snap;
    K22NetEntitySnapshot    snapshot_b;
    K22NetEntitySnapshot    snapshot_c;
    u8                      pad_0x458[0x30];
    K22NetEntityAsset      *asset;
    K22NetEntityRenderBlock render;
    u32                     pad_0x588[2];
    void                   *anim_blend_state;
} K22NetEntityExt;

typedef struct K22NetClientSlot {
    K22NetClientRecord rec;
    f32                join_time;
} K22NetClientSlot;

typedef struct K22NetClockBlock {
    f64 server_clock;
    f64 step_dt;
    f64 client_clock;
    f32 sync_time;
    f32 prev_sync_time;
    f32 scaled_time;
    u32 tail_dwords[13];
} K22NetClockBlock;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22NetEntitySnapshot) == 0x54, "K22NetEntitySnapshot must be 0x54 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityAsset, flags) == 0x20, "K22NetEntityAsset.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityAsset, model_data) == 0x30, "K22NetEntityAsset.model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityAsset, material) == 0x50, "K22NetEntityAsset.material mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, flags2_snap) == 0x3A8, "K22NetEntityExt.flags2_snap mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, attachname_snap) == 0x3AC, "K22NetEntityExt.attachname_snap mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, asset) == 0x488, "K22NetEntityExt.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, render) == 0x48C, "K22NetEntityExt.render mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, render) + offsetof(K22NetEntityRenderBlock, pos_curr_time) == 0x4E0, "K22NetEntityExt.pos_curr_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, render) + offsetof(K22NetEntityRenderBlock, ang_curr_time) == 0x500, "K22NetEntityExt.ang_curr_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, render) + offsetof(K22NetEntityRenderBlock, frame_curr_time) == 0x530, "K22NetEntityExt.frame_curr_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, render) + offsetof(K22NetEntityRenderBlock, render_dirty_byte) == 0x540, "K22NetEntityExt.render_dirty_byte mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, render) + offsetof(K22NetEntityRenderBlock, frame_curr_idx) == 0x550, "K22NetEntityExt.frame_curr_idx mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, render) + offsetof(K22NetEntityRenderBlock, ambient_s16) == 0x556, "K22NetEntityExt.ambient_s16 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, render) + offsetof(K22NetEntityRenderBlock, internal_flags) == 0x584, "K22NetEntityExt.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetEntityExt, anim_blend_state) == 0x590, "K22NetEntityExt.anim_blend_state mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22NetClientSlot) == 0x2C, "K22NetClientSlot must be 44 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22NetClockBlock) == 0x58, "K22NetClockBlock must be 88 bytes");

/* Module functions (entity/entity_network_core) */
void        CWorldEntityMgr_WriteNetBufferByte(CWorldEntityMgr *mgr, s32 value);
void        CWorldEntityMgr_WriteNetBufferBytes(void *net_buf, const void *data, u32 byte_count);
void        CWorldEntityMgr_WriteNetBufferInt32(CWorldEntityMgr *mgr, s32 value);
const char *CWorldEntityMgr_ReadNetBufferString(void *net_stream);
void        CWorldEntityMgr_WriteNetBufferInt16(CWorldEntityMgr *mgr, s32 value);
void        CWorldEntityMgr_WriteNetBufferInt24(CWorldEntityMgr *mgr, s32 value);
f32         CWorldEntityMgr_ComputeNetInterpAlpha(f32 curr_time, f32 prev_time);
u32         CWorldEntityMgr_ActivateNetPlayer(K22NetClientRecord *client_rec);
K22NetClientRecord *CWorldEntityMgr_RegisterNetPlayer(const char *player_name);
void        CWorldEntityMgr_SendNetEventMessage(void);
void        CWorldEntityMgr_WriteQuantizedNetByte(CWorldEntityMgr *mgr, var value, f32 max_val);
void        CWorldEntityMgr_FlushClientSendBuffer(u32 dpnid, u32 send_flags);
void        CWorldEntityMgr_InitNetworkSubsystem(void);
void        CWorldEntityMgr_SerializeEntityDeltaPacket(AcknexTypesENTITY *entity);
void        CWorldEntityMgr_CheckFlushClientBuffer(u32 dpnid, u32 send_flags);
AcknexTypesENTITY     *CWorldEntityMgr_AllocNetReplicaEntity(s32 mode);
void        CWorldEntityMgr_UpdateEntityNetworkModel(AcknexTypesENTITY *entity, const char *model_name);
void        CWorldEntityMgr_TickEntityEventsAndServerSend(void);

/* Cross-module engine prototypes (grounded in config/symbol_addrs.txt) */
void        CRenderEngine_InitLevelMemoryPool(s32 size_bytes);
void       *CRenderEngine_AllocLevelMemory(u32 size_bytes);
void        CWorldEntityMgr_InitSpatialIndex(void);
void        CBspCollisionTree_LoadPaletteRawAndBuildGammaTables(void);
void        CWorldEntityMgr_ResetWorldRenderState(void);
void        CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_len);
void        CPhysicsOde_InitializePhysicsWorld(void);
void        CPhysicsOde_RegisterEntityCollider(AcknexTypesENTITY *entity);
f32         CMath_GetRandomAngleDegUnclamped(f32 angle_deg);
AcknexTypesENTITY     *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
AcknexTypesENTITY     *CCScriptVM_AllocateEntity(s32 entity_id);
void       *CWorldEntityMgr_LoadModelAssetWithLODs(const char *model_name, s32 flags);
void        CWorldEntityMgr_SetEntityModelAsset(AcknexTypesENTITY *entity, void *asset_desc);
void        CWorldEntityMgr_UpdateEntityVisualBoundingBox(AcknexTypesENTITY *entity);
void        CWorldEntityMgr_UpdateWorldBspTree(void *render_block);
void        CWorldEntityMgr_SyncEntityAssetAndStateChanges(AcknexTypesENTITY *entity, s32 sync_mode);
void        CWorldEntityMgr_ApplyReceivedEntityStateDelta(AcknexTypesENTITY *entity);

#endif /* K22_ENTITY_ENTITY_NETWORK_CORE_H */

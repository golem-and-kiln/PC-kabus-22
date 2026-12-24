#ifndef K22_ENTITY_ENTITY_NETWORK_OPS_H
#define K22_ENTITY_ENTITY_NETWORK_OPS_H

/* =========================================================================
 * Kabus 22 Entity Network Interpolation, Server/Client Packet Dispatch & Sync
 * ========================================================================= */

#include "engine_globals.h"
#include "entity/entity_network_core.h"

/* Entity network interpolation & bitstream dispatch constants */
#define K22_NET_OPS_TIME_REN_SCALE          0.015625
#define K22_NET_OPS_POS_SNAP_THRESH         50.0f
#define K22_NET_OPS_ANG_SNAP_THRESH         45.0f
#define K22_NET_OPS_SMOOTH_ANIM_MIN         0xC00
#define K22_NET_OPS_ENTUPDATE_MIN           0x400
#define K22_NET_OPS_CONNECTION_CLIENT       ACK_VAR_FROM_INT(2)
#define K22_NET_OPS_POS_LOWRES_DIV          8.0
#define K22_NET_OPS_ROLL_BYTE_DIV           255.5
#define K22_NET_OPS_ROLL_SHIFT              4
#define K22_NET_OPS_SND_RANGE_MIN           7.0f
#define K22_NET_OPS_SND_RANGE_NUM           2000
#define K22_NET_OPS_ERR_LEVEL_MISMATCH      0x57F

#define K22_NET_OPS_MAX_SERVER_OP           0x12U
#define K22_NET_OPS_PKT_JOIN_REQ            2
#define K22_NET_OPS_PKT_SPAWN_REQ           3
#define K22_NET_OPS_PKT_REMOVE_REQ          4
#define K22_NET_OPS_PKT_LEVEL_REQ           9
#define K22_NET_OPS_PKT_ARRAY_REQ           10
#define K22_NET_OPS_PKT_ACTION_REQ          0x0B
#define K22_NET_OPS_PKT_SKILL_REQ           0x0E
#define K22_NET_OPS_PKT_SKILL_VEC_REQ       0x0F
#define K22_NET_OPS_PKT_SENDER_ID           0x12

#define K22_NET_OPS_CL_MIN_OP               3
#define K22_NET_OPS_CL_MAX_OP               0x13
#define K22_NET_OPS_ALLOC_EXIST_MODE        2
#define K22_NET_OPS_SPAWN_EFLAGS            0x10
#define K22_NET_OPS_AMBIENT_BIAS            0x7F
#define K22_NET_OPS_SYNC_BUF_C_BYTES        0x4000U
#define K22_NET_OPS_SYNC_BUF_E_BYTES        0x1380U

#define K22_NET_OPS_VALIDATE_SPAWN_HDR      1
#define K22_NET_OPS_VALIDATE_SPAWN_BODY     13
#define K22_NET_OPS_VALIDATE_LEVEL_REQ      2
#define K22_NET_OPS_VALIDATE_ACTION_REQ     2
#define K22_NET_OPS_VALIDATE_SKILL_REQ      6
#define K22_NET_OPS_VALIDATE_SKILL_VEC_REQ  14

#pragma pack(push, 4)

typedef struct K22NetSyncBuffers {
    void *buf_a;
    void *buf_b;
    void *buf_c;
    void *buf_d;
    void *buf_e;
    void *buf_f;
    void *buf_g;
    u32   reserved_1c;
    u32   flag_b;
    u32   flag_c;
} K22NetSyncBuffers;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22NetSyncBuffers) == 0x28, "K22NetSyncBuffers must be 40 bytes");

/* Shared cross-module globals present in config/symbol_addrs.txt */
extern s32 g_audio_devices_active;

/* Module functions (entity/entity_network_ops) */
void                CWorldEntityMgr_InterpolateClientEntitiesAndSendUpdate(void);
void                CWorldEntityMgr_ProcessServerAndClientNetPackets(void);
void                CWorldEntityMgr_DeserializeClientNetworkBitstream(void);
K22NetClientRecord *CWorldEntityMgr_ConnectNetPlayerById(s32 client_id);
void                CWorldEntityMgr_AllocNetSyncBuffers(s32 entry_count);

/* Cross-module engine prototypes (grounded in config/symbol_addrs.txt) */
f32           CMath_GetRandomSignedAngleDeg(f32 angle_deg);
void          CMath_GenerateRandomVector(const K22Vec3f *src_vec, AcknexTypesVECTOR *dst_vec);
void          CWorldEntityMgr_CheckFlushBroadcastBuffer(u32 flags);
void          CWorldEntityMgr_FlushBroadcastSendBuffer(u32 send_flags);
u32           CWorldEntityMgr_ValidateRingBufferBounds(void *net_stream, s32 min_bytes);
AcknexTypesENTITY       *CWorldEntityMgr_CreateEntityInstance(
    const char *model_name,
    const AcknexTypesVECTOR *pos,
    void *callback,
    s32 client_id,
    s32 local_flag,
    s32 eflags
);
AcknexTypesENTITY       *CWorldEntityMgr_FindEntityById(s32 id);
u32           CCScriptVM_WaitTicksWithContext(K22VmScriptFunc *func, AcknexTypesENTITY *my_entity, AcknexTypesENTITY *you_entity);
void          AcknexApi_Remove(AcknexTypesENTITY *entity);
K22ScriptVar *CCScriptVM_ReadArrayValues(void *net_stream);
AcknexTypesSTRING       *CCScriptVM_ExecuteEntityAction(void *net_stream);
void          CCScriptVM_SetEntityProperty(void *net_stream, AcknexTypesENTITY *entity, s32 is_vector);
u8            CCScriptVM_ReadByteFromRingBuffer(void *net_stream);
s32           CCScriptVM_ReadInt16(void *net_stream);
s32           CCScriptVM_ReadInt24(void *net_stream);
s32           CCScriptVM_ReadInt32(void *net_stream);
u32           CCScriptVM_ProcessInputBitmask(u32 mask);
void          CCScriptVM_ParseSmoothedFloatToken(void);
void          CCScriptVM_SetEntityFrameIndex(AcknexTypesENTITY *entity, var frame_val, var next_frame_val);
void          Acknex_BlendEntityAnimationFrames(
    AcknexTypesENTITY *entity,
    s32 frame_val,
    s32 next_frame_val,
    s32 unused_a,
    s32 unused_b
);
void          CCScriptVM_UpdateEntityDynamicLight(AcknexTypesENTITY *entity);
void          CCScriptVM_SyncEntityLightColor(AcknexTypesENTITY *entity);
void          CWorldEntityMgr_RegisterObjectHandle(void *handle_table, void *object, u32 handle_id);
void          CCScriptVM_DestroyEntity(AcknexTypesENTITY *entity, s32 skip_unlink);
AcknexTypesC_LINK       *CCScriptVM_FindObjectByHandleId(s32 handle_id);
void          CAudioMgr_PlayEntitySoundChannel(
    void *entity_render_slot,
    AcknexTypesSOUND *sound,
    f32 volume_or_range,
    s32 channel_handle
);
void          CParticlePoolMgr_SpawnParticles(
    void *effect_fn,
    s32 count,
    const K22Vec3f *pos,
    const AcknexTypesVECTOR *vel,
    void *particle_mgr_param
);

#endif /* K22_ENTITY_ENTITY_NETWORK_OPS_H */

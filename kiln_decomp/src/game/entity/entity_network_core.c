/* Entity network ring-buffer serialization, client player roster management, and server tick replication. */

#include "entity/entity_network_core.h"

#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp _stricmp
#else
#include <strings.h>
#define k22_stricmp strcasecmp
#endif

static void net_ring_wrap_padding(K22VmRingBuffer *ring, s32 bytes_needed)
{
    if (ring->write_pos + bytes_needed > ring->capacity) {
        s32 pad_bytes = (ring->write_pos - ring->capacity) + bytes_needed;

        memset(ring->data + ring->write_pos, K22_NET_WRAP_PAD_BYTE, (size_t)pad_bytes);
        ring->write_pos = 0;
    }
}

static s32 net_encode_entity_id(const AcknexTypesENTITY *entity)
{
    s32 masked_id = (s32)((u32)entity->link.index & K22_NET_HANDLE_INDEX_MASK);

    if ((entity->eflags & K22_NET_EFLAG_LOCAL_REMOVE) != 0) {
        return -1 - masked_id;
    }
    return masked_id;
}

static s32 net_quantize_signed_angle_15bit(var angle_var)
{
    f32 angle_deg = (f32)angle_var / ACKNEX_FIXED_SCALE_F;
    s16 wrapped_bams = (s16)((f64)angle_deg * K22_NET_BAMS16_PER_DEG);
    f32 wrapped_deg = (f32)((f64)wrapped_bams * K22_NET_DEG_PER_BAMS16);

    return (s32)(((f64)wrapped_deg * K22_NET_DEG_SIGNED_HALF) / K22_NET_DEG_FULL_CIRCLE) & K22_NET_ANGLE15_MASK;
}

static void net_reset_server_out_ring(void)
{
    g_world_net_state_10 = 0U;
    g_world_net_state_0c = 0U;
    g_ent_state_51 = 0U;
    g_world_net_state_14 = 0U;
}

/* Clamps a byte value to [0, 255] and appends it to the network ring buffer. */
void CWorldEntityMgr_WriteNetBufferByte(CWorldEntityMgr *mgr, s32 value)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)(void *)mgr;
    s32 clamped = value;

    if (clamped < K22_NET_BYTE_MIN) {
        clamped = K22_NET_BYTE_MIN;
    } else if (clamped > K22_NET_BYTE_MAX) {
        clamped = K22_NET_BYTE_MAX;
    }

    net_ring_wrap_padding(ring, 1);
    ring->data[ring->write_pos] = (u8)clamped;
    ring->write_pos += 1;
}

/* Appends a contiguous byte block to the network ring buffer, wrapping when capacity is exceeded. */
void CWorldEntityMgr_WriteNetBufferBytes(void *net_buf, const void *data, u32 byte_count)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)net_buf;

    net_ring_wrap_padding(ring, (s32)byte_count);
    memcpy(ring->data + ring->write_pos, data, (size_t)byte_count);
    ring->write_pos += (s32)byte_count;
}

/* Appends a little-endian 32-bit integer to the network ring buffer. */
void CWorldEntityMgr_WriteNetBufferInt32(CWorldEntityMgr *mgr, s32 value)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)(void *)mgr;
    u32 raw_bits = (u32)value;
    u8 *dst;

    net_ring_wrap_padding(ring, 4);
    dst = ring->data + ring->write_pos;
    ring->write_pos += 4;
    dst[0] = (u8)(raw_bits & K22_NET_BYTE_LOW_MASK);
    dst[1] = (u8)((raw_bits >> 8) & K22_NET_BYTE_LOW_MASK);
    dst[2] = (u8)((raw_bits >> 16) & K22_NET_BYTE_LOW_MASK);
    dst[3] = (u8)((raw_bits >> 24) & K22_NET_BYTE_LOW_MASK);
}

/* Reads a null- or sentinel-terminated string from the circular bitstream buffer into scratch memory. */
const char *CWorldEntityMgr_ReadNetBufferString(void *net_stream)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)net_stream;
    char *str_buf = (char *)(void *)&g_ent_state_78;
    u32 out_len = 0U;

    while (ring->write_pos != ring->read_pos || (ring->flags & K22_RING_FLAG_FULL) != 0U) {
        u8 byte_ch = ring->data[ring->read_pos];

        ring->read_pos += 1;
        if (ring->read_pos >= ring->capacity) {
            ring->read_pos = 0;
        }
        if (byte_ch == K22_NET_STR_TERM_SENTINEL || byte_ch == 0U) {
            str_buf[out_len] = '\0';
            return str_buf;
        }
        str_buf[out_len] = (char)byte_ch;
        out_len += 1U;
        if (out_len >= K22_NET_STR_BUF_LIMIT) {
            str_buf[out_len] = '\0';
            return str_buf;
        }
    }

    ring->flags |= K22_RING_FLAG_UNDERFLOW;
    str_buf[out_len] = '\0';
    return str_buf;
}

/* Clamps a signed value to 16-bit range and writes it in little-endian order to the ring buffer. */
void CWorldEntityMgr_WriteNetBufferInt16(CWorldEntityMgr *mgr, s32 value)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)(void *)mgr;
    s32 clamped = value;
    u32 raw_bits;
    u8 *dst;

    if (clamped < K22_NET_INT16_MIN) {
        clamped = K22_NET_INT16_MIN;
    } else if (clamped > K22_NET_INT16_MAX) {
        clamped = K22_NET_INT16_MAX;
    }

    net_ring_wrap_padding(ring, 2);
    dst = ring->data + ring->write_pos;
    ring->write_pos += 2;
    raw_bits = (u32)clamped;
    dst[0] = (u8)(raw_bits & K22_NET_BYTE_LOW_MASK);
    dst[1] = (u8)((raw_bits >> 8) & K22_NET_BYTE_LOW_MASK);
}

/* Clamps a signed value to 24-bit range and writes it in little-endian order to the ring buffer. */
void CWorldEntityMgr_WriteNetBufferInt24(CWorldEntityMgr *mgr, s32 value)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)(void *)mgr;
    s32 clamped = value;
    u32 raw_bits;
    u8 *dst;

    if (clamped < K22_NET_INT24_MIN) {
        clamped = K22_NET_INT24_MIN;
    } else if (clamped > K22_NET_INT24_MAX) {
        clamped = K22_NET_INT24_MAX;
    }

    net_ring_wrap_padding(ring, 3);
    dst = ring->data + ring->write_pos;
    ring->write_pos += 3;
    raw_bits = (u32)clamped;
    dst[0] = (u8)(raw_bits & K22_NET_BYTE_LOW_MASK);
    dst[1] = (u8)((raw_bits >> 8) & K22_NET_BYTE_LOW_MASK);
    dst[2] = (u8)((raw_bits >> 16) & K22_NET_BYTE_LOW_MASK);
}

/* Computes the backward interpolation factor for smoothing entity snapshots across client clock ticks. */
f32 CWorldEntityMgr_ComputeNetInterpAlpha(f32 curr_time, f32 prev_time)
{
    const K22NetClockBlock *clocks = (const K22NetClockBlock *)(const void *)&g_ent_state_52;

    if (g_sim_clock_seconds - (f64)clocks->sync_time <= K22_NET_INTERP_MAX_LAG &&
        curr_time > prev_time &&
        (curr_time == clocks->sync_time || curr_time == g_smoothed_token_prev)) {
        return (f32)(g_sim_clock_seconds - (f64)curr_time) / (curr_time - prev_time);
    }
    return 0.0f;
}

/* Marks a client player record active and triggers the ON_SERVER / ON_JOIN script callbacks. */
u32 CWorldEntityMgr_ActivateNetPlayer(K22NetClientRecord *client_rec)
{
    if (client_rec == NULL || (client_rec->flags & K22_CLIENT_REC_ACTIVE) != 0U) {
        return 0U;
    }

    client_rec->flags |= K22_CLIENT_REC_ACTIVE;
    Acknex_SetStringValue((AcknexTypesSTRING *)(uintptr_t)g_ent_state_27, client_rec->name);
    CCScriptVM_TriggerEntityEventCallback(
        (void *)(uintptr_t)g_ent_state_13,
        K22_NET_EVENT_CLIENT_JOIN,
        (s32)g_ent_state_27
    );
    CCScriptVM_InvokeScriptCallbackDirect((void *)(uintptr_t)g_ent_state_9);
    return 1U;
}

/* Allocates or reuses a client roster slot for player_name, activates it, and logs the join. */
K22NetClientRecord *CWorldEntityMgr_RegisterNetPlayer(const char *player_name)
{
    K22NetClientSlot *slots = (K22NetClientSlot *)(uintptr_t)g_ent_state_58;
    s32 slot_count = (s32)g_ent_state_59;
    s32 max_clients = (s32)g_ent_state_60;
    s32 free_index = -1;
    s32 index;
    K22NetClientSlot *chosen;

    for (index = 0; index < slot_count; ++index) {
        if ((slots[index].rec.flags & K22_CLIENT_REC_ACTIVE) == 0U) {
            if (free_index < 0) {
                free_index = index;
            } else if (k22_stricmp(player_name, slots[index].rec.name) == 0) {
                break;
            }
        }
    }

    if (free_index < 0 && index == max_clients) {
        return NULL;
    }

    if (index == slot_count) {
        if (free_index < 0) {
            g_ent_state_59 += 1U;
            chosen = &slots[index];
        } else {
            chosen = &slots[free_index];
        }
    } else {
        chosen = &slots[index];
    }

    CAssetLoader_CopyStringBounded(chosen->rec.name, player_name, K22_NET_PLAYER_NAME_LEN);
    chosen->rec.flags |= K22_CLIENT_REC_ACTIVE;
    Acknex_DiagImpl("\n%s joined", chosen->rec.name);
    return &chosen->rec;
}

/* Writes a clock-synchronization packet containing the server simulation timestamp. */
void CWorldEntityMgr_SendNetEventMessage(void)
{
    const K22NetClockBlock *clocks = (const K22NetClockBlock *)(const void *)&g_ent_state_52;
    f32 server_time_f = (f32)clocks->server_clock;

    CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_NET_PKT_CLOCK_SYNC);
    CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_NET_PKT_CLOCK_TAG_NL);
    CWorldEntityMgr_WriteNetBufferBytes(&g_world_entity_mgr, &server_time_f, (u32)sizeof(server_time_f));
}

/* Quantizes a fixed-point var in [0, max_val] to an unsigned 8-bit network byte. */
void CWorldEntityMgr_WriteQuantizedNetByte(CWorldEntityMgr *mgr, var value, f32 max_val)
{
    s32 max_fixed;
    s32 quantized;

    if (value <= 0) {
        CWorldEntityMgr_WriteNetBufferByte(mgr, K22_NET_BYTE_MIN);
        return;
    }

    max_fixed = (s32)(max_val * ACKNEX_FIXED_SCALE_F);
    if (value >= max_fixed) {
        CWorldEntityMgr_WriteNetBufferByte(mgr, K22_NET_BYTE_MAX);
        return;
    }

    quantized = (s32)((((f64)((f32)value / ACKNEX_FIXED_SCALE_F)) * K22_NET_QUANT_BYTE_SCALE) / (f64)max_val);
    CWorldEntityMgr_WriteNetBufferByte(mgr, quantized & K22_NET_BYTE_MAX);
}

/* Sends any buffered outgoing server packet data to dpnid and resets the send ring cursors. */
void CWorldEntityMgr_FlushClientSendBuffer(u32 dpnid, u32 send_flags)
{
    g_ent_state_28 = dpnid;
    if (g_ent_state_51 != 0U) {
        CDPlayNetMgr_SendEntityNetPacket(
            dpnid,
            *(void **)&g_world_entity_mgr,
            g_ent_state_51,
            (u8)(send_flags & SEND_UNRELIABLE)
        );
        net_reset_server_out_ring();
    }
}

/* Initializes level memory, network ring buffers, simulation clocks, client table, and physics. */
void CWorldEntityMgr_InitNetworkSubsystem(void)
{
    K22VmRingBuffer *broadcast_ring = (K22VmRingBuffer *)(void *)&g_ent_state_61;
    K22VmRingBuffer *client_in_ring = (K22VmRingBuffer *)(void *)&g_cscript_vm;
    K22VmRingBuffer *server_out_ring = (K22VmRingBuffer *)(void *)&g_world_entity_mgr;
    K22NetClockBlock *clocks = (K22NetClockBlock *)(void *)&g_ent_state_52;
    K22NetEntityAsset *sentinel_asset = (K22NetEntityAsset *)(void *)&g_ent_state_40;
    s32 io_buf_size;
    s32 client_in_size;

    CRenderEngine_InitLevelMemoryPool((s32)(g_ent_state_1 << K22_NET_POOL_MB_SHIFT));
    CWorldEntityMgr_InitSpatialIndex();
    CBspCollisionTree_LoadPaletteRawAndBuildGammaTables();
    CWorldEntityMgr_ResetWorldRenderState();

    io_buf_size = (s32)(g_ent_state_1 << K22_NET_IO_BUF_SHIFT);
    broadcast_ring->data = (u8 *)CRenderEngine_AllocLevelMemory((u32)io_buf_size);
    broadcast_ring->reserved_10 = 0;
    broadcast_ring->read_pos = 0;
    broadcast_ring->write_pos = 0;
    broadcast_ring->flags = 0U;
    broadcast_ring->capacity = io_buf_size;

    client_in_size = (s32)(g_ent_state_1 << K22_NET_CLIENT_IN_SHIFT);
    client_in_ring->data = (u8 *)CRenderEngine_AllocLevelMemory((u32)client_in_size);
    client_in_ring->reserved_10 = 0;
    client_in_ring->read_pos = 0;
    client_in_ring->write_pos = 0;
    client_in_ring->flags = 0U;
    client_in_ring->capacity = client_in_size;

    server_out_ring->data = (u8 *)CRenderEngine_AllocLevelMemory((u32)io_buf_size);
    net_reset_server_out_ring();
    server_out_ring->capacity = io_buf_size;
    memset(clocks, 0, sizeof(*clocks));

    srand(1U);
    clocks->server_clock = K22_NET_CLOCK_INIT_TIME;
    g_sim_clock_seconds = K22_NET_CLOCK_INIT_TIME;
    g_ent_state_49 = (u32)(uintptr_t)sentinel_asset;
    sentinel_asset->flags = 0U;
    clocks->step_dt = K22_NET_CLOCK_INIT_STEP;
    sentinel_asset->material = (AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_33;

    if ((g_render_freeze_flag & K22_NET_CLIENT_MODE_SV) != 0) {
        s32 max_clients = *g_ack_dplay_maxclients >> ACK_FIXED_SHIFT;
        u32 table_bytes = (u32)(max_clients * (s32)sizeof(K22NetClientSlot));
        void *client_table = CRenderEngine_AllocLevelMemory(table_bytes);

        g_ent_state_60 = (u32)max_clients;
        g_ent_state_58 = (u32)(uintptr_t)client_table;
        memset(client_table, 0, (size_t)table_bytes);
        if ((g_render_freeze_flag & K22_NET_CLIENT_MODE_CL) != 0) {
            CWorldEntityMgr_RegisterNetPlayer((const char *)(const void *)&g_ent_state_32);
        }
    }

    g_ent_state_55 = 0U;
    if (*g_ack_enable_polycollision != 0) {
        CPhysicsOde_InitializePhysicsWorld();
    }
}

/* Serializes changed entity visual, transform, animation, and lighting fields into the send buffer. */
void CWorldEntityMgr_SerializeEntityDeltaPacket(AcknexTypesENTITY *entity)
{
    K22NetEntityExt *ext = (K22NetEntityExt *)entity;
    u8 mask_a = *(const u8 *)&g_ent_state_67;
    u8 mask_b = *(const u8 *)&g_ent_state_39;
    u8 mask_c = *(const u8 *)&g_ent_state_38;

    if (mask_a != 0U) {
        CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, (s32)(mask_a | K22_NET_DELTA_GROUP_A));
        CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, net_encode_entity_id(entity));
        if ((mask_a & K22_NET_BIT_0) != 0U) {
            const char *type_str = entity->type;
            u32 type_len = (type_str == NULL) ? 1U : (u32)(strlen(type_str) + 1U);
            CWorldEntityMgr_WriteNetBufferBytes(&g_world_entity_mgr, type_str, type_len);
        }
        if ((mask_a & K22_NET_BIT_1) != 0U) {
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, entity->scale_x >> 2);
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, entity->scale_y >> 2);
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, entity->scale_z >> 2);
        }
        if ((mask_a & K22_NET_BIT_2) != 0U) {
            CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, entity->skin >> ACK_FIXED_SHIFT);
        }
        if ((mask_a & K22_NET_BIT_3) != 0U) {
            CWorldEntityMgr_WriteQuantizedNetByte(
                &g_world_entity_mgr,
                entity->ambient + K22_NET_QUANT_AMBIENT_BIAS,
                K22_NET_QUANT_AMBIENT_MAX
            );
        }
        if ((mask_a & K22_NET_BIT_4) != 0U) {
            CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, entity->albedo >> ACK_FIXED_SHIFT);
        }
        if ((mask_a & K22_NET_BIT_5) != 0U) {
            const char *attach_str = entity->attachname;
            u32 attach_len = (attach_str == NULL) ? 1U : (u32)(strlen(attach_str) + 1U);
            CWorldEntityMgr_WriteNetBufferBytes(&g_world_entity_mgr, attach_str, attach_len);
        }
    }

    if (mask_b != 0U) {
        CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, (s32)(mask_b | K22_NET_DELTA_GROUP_B));
        CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, net_encode_entity_id(entity));
        if ((mask_b & K22_NET_BIT_0) != 0U) {
            if (*g_ack_pos_resolution > 0) {
                CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, entity->x);
                CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, entity->y);
                CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, entity->z);
            } else {
                CWorldEntityMgr_WriteNetBufferInt24(&g_world_entity_mgr, (s32)((u32)entity->x << 3) >> ACK_FIXED_SHIFT);
                CWorldEntityMgr_WriteNetBufferInt24(&g_world_entity_mgr, (s32)((u32)entity->y << 3) >> ACK_FIXED_SHIFT);
                CWorldEntityMgr_WriteNetBufferInt24(&g_world_entity_mgr, (s32)((u32)entity->z << 3) >> ACK_FIXED_SHIFT);
            }
        }
        if ((mask_b & K22_NET_BIT_1) != 0U) {
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, net_quantize_signed_angle_15bit(entity->pan));
        }
        if ((mask_b & K22_NET_BIT_2) != 0U) {
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, net_quantize_signed_angle_15bit(entity->tilt));
        }
        if ((mask_b & K22_NET_BIT_3) != 0U) {
            if ((ext->asset->flags & K22_NET_ASSET_HIGH_ROLL_BIT) != 0U) {
                CWorldEntityMgr_WriteQuantizedNetByte(&g_world_entity_mgr, entity->roll, K22_NET_QUANT_ROLL_MAX);
            } else {
                f32 wrapped_roll = CMath_GetRandomAngleDegUnclamped((f32)entity->roll / ACKNEX_FIXED_SCALE_F);
                s32 q_roll = (s32)(((f64)wrapped_roll * K22_NET_DEG_SIGNED_HALF) / K22_NET_DEG_FULL_CIRCLE) & K22_NET_ANGLE15_MASK;
                CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, q_roll);
            }
        }
        if ((mask_b & K22_NET_BIT_4) != 0U) {
            CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, entity->frame);
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, entity->nextframe >> ACK_FIXED_SHIFT);
        }
        if ((mask_b & K22_NET_BIT_5) != 0U) {
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, (s32)(s16)(entity->flags >> 8));
        }
    }

    if (mask_c != 0U) {
        CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, (s32)(mask_c | K22_NET_DELTA_GROUP_C));
        CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, net_encode_entity_id(entity));
        if ((mask_c & K22_NET_BIT_0) != 0U) {
            CWorldEntityMgr_WriteQuantizedNetByte(&g_world_entity_mgr, entity->lightrange, K22_NET_QUANT_LIGHT_MAX);
        }
        if ((mask_c & K22_NET_BIT_1) != 0U) {
            CWorldEntityMgr_WriteQuantizedNetByte(&g_world_entity_mgr, entity->red, K22_NET_QUANT_COLOR_MAX);
            CWorldEntityMgr_WriteQuantizedNetByte(&g_world_entity_mgr, entity->green, K22_NET_QUANT_COLOR_MAX);
            CWorldEntityMgr_WriteQuantizedNetByte(&g_world_entity_mgr, entity->blue, K22_NET_QUANT_COLOR_MAX);
        }
        if ((mask_c & K22_NET_BIT_2) != 0U) {
            CWorldEntityMgr_WriteQuantizedNetByte(&g_world_entity_mgr, entity->alpha, K22_NET_QUANT_ALPHA_MAX);
        }
        if ((mask_c & K22_NET_BIT_3) != 0U) {
            CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, entity->intern1[0]);
            CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, entity->intern1[1]);
        }
        if ((mask_c & K22_NET_BIT_5) != 0U) {
            CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, (s32)((u32)entity->flags2 & K22_NET_BYTE_LOW_MASK));
        }
    }
}

/* Flushes the pending outgoing server buffer if target dpnid, send flags, or MTU threshold changed. */
void CWorldEntityMgr_CheckFlushClientBuffer(u32 dpnid, u32 send_flags)
{
    if ((s32)g_ent_state_51 <= 0) {
        g_ent_state_4 = send_flags;
        g_ent_state_3 = dpnid;
        return;
    }

    if (send_flags != g_ent_state_4 ||
        dpnid != g_ent_state_3 ||
        (*(const var *)(uintptr_t)g_ent_state_23 >> ACK_FIXED_SHIFT) <= (s32)g_ent_state_51) {
        CWorldEntityMgr_FlushClientSendBuffer(g_ent_state_3, g_ent_state_4);
    }

    g_ent_state_3 = dpnid;
    g_ent_state_4 = send_flags;
}

/* Resolves a replicated entity by ID or allocates a new replica (or sentinel when skipped). */
AcknexTypesENTITY *CWorldEntityMgr_AllocNetReplicaEntity(s32 mode)
{
    s32 ent_id = CCScriptVM_ReadInt16(&g_cscript_vm);

    if (g_bsp_state_14 != 0U) {
        AcknexTypesENTITY *existing = CWorldEntityMgr_ResolveEntityHandle(ent_id | (s32)K22_NET_HANDLE_LOCAL_TAG);

        if (existing != NULL) {
            return existing;
        }
        if (mode != 0 && (s32)g_ent_state_77 > 0) {
            s32 next_skip = (s32)g_ent_state_77 - 1;
            g_ent_state_77 = (next_skip < 0) ? 0U : (u32)next_skip;
        } else if (mode != K22_NET_REPLICA_EXISTS_ONLY) {
            AcknexTypesENTITY *created = CCScriptVM_AllocateEntity(ent_id);
            K22NetEntityExt *ext = (K22NetEntityExt *)created;

            created->emask |= DYNAMIC;
            ext->asset = (K22NetEntityAsset *)(void *)&g_ent_state_40;
            return created;
        }
    }

    return (AcknexTypesENTITY *)(void *)&g_ent_state_48;
}

/* Loads model_name and updates the entity asset, physics collider, bounding box, and BSP tree. */
void CWorldEntityMgr_UpdateEntityNetworkModel(AcknexTypesENTITY *entity, const char *model_name)
{
    K22NetEntityExt *ext = (K22NetEntityExt *)entity;
    K22NetEntityAsset *loaded = (K22NetEntityAsset *)CWorldEntityMgr_LoadModelAssetWithLODs(model_name, 0);
    K22NetEntityAsset *prev_asset = ext->asset;

    if (prev_asset != loaded) {
        s32 was_sentinel = (prev_asset == (K22NetEntityAsset *)(const void *)&g_ent_state_40) ? 1 : 0;

        CWorldEntityMgr_SetEntityModelAsset(entity, loaded);
        if (was_sentinel != 0 &&
            ext->asset != NULL &&
            ext->asset != (K22NetEntityAsset *)(const void *)&g_ent_state_40 &&
            (entity->flags2 & SKY) == 0 &&
            (entity->eflags & K22_NET_EFLAG_NO_RENDER) == 0) {
            CPhysicsOde_RegisterEntityCollider(entity);
        }

        ext->render.asset_copy = ext->asset;
        ext->render.render_dirty_byte = 0U;
        CWorldEntityMgr_UpdateEntityVisualBoundingBox(entity);
        ext->render.internal_flags |= K22_NET_ENTITY_ANGLE_DIRTY;
        CWorldEntityMgr_UpdateWorldBspTree(&ext->render);
        ext->render.internal_flags |= K22_NET_ENTITY_POS_DIRTY;
    }
}

/* Runs per-frame entity events/delta sync and broadcasts changed entities from the server. */
void CWorldEntityMgr_TickEntityEventsAndServerSend(void)
{
    AcknexTypesENTITY *entity;

    if (g_bsp_state_14 == 0U) {
        return;
    }

    CWorldEntityMgr_PurgeMarkedEntities(&g_render_engine);
    for (entity = g_pEntityListHead; entity != NULL; entity = (AcknexTypesENTITY *)entity->link.next) {
        if (entity->emask != 0) {
            if ((entity->emask & ENABLE_FRAME) != 0) {
                CCScriptVM_TriggerEntityEventWithContext(
                    entity->event,
                    (s32)(uintptr_t)entity,
                    (s32)(uintptr_t)entity,
                    ACK_VAR_FROM_INT(EVENT_FRAME)
                );
            }
            CWorldEntityMgr_SyncEntityAssetAndStateChanges(entity, K22_NET_SYNC_ENTITY_TICK);
            if (g_render_freeze_flag != K22_NET_CLIENT_MODE_SV) {
                CWorldEntityMgr_ApplyReceivedEntityStateDelta(entity);
            }
        }
    }

    if ((g_render_freeze_flag & K22_NET_CLIENT_MODE_SV) == 0) {
        return;
    }

    if ((g_ent_state_56 & K22_NET_STATE_ACTIVE_CYCLE) != 0U) {
        s32 sent_any = 0;
        u32 tx_mask = 0U;

        for (entity = g_pEntityListHead; entity != NULL; entity = (AcknexTypesENTITY *)entity->link.next) {
            if (entity->emask != 0 &&
                (entity->eflags & K22_NET_EFLAG_LOCAL_REMOVE) == 0 &&
                (entity->smask & NOSEND) == 0 &&
                ((g_ent_state_56 & K22_NET_STATE_BROADCAST_BIT) != 0U || (entity->smask & SEND_NOW) != 0)) {
                entity->smask &= ~SEND_NOW;
                CWorldEntityMgr_SyncEntityAssetAndStateChanges(entity, K22_NET_SYNC_ENTITY_SEND);
                tx_mask = CCScriptVM_ProcessInputBitmask((u32)entity->smask);
                CWorldEntityMgr_CheckFlushClientBuffer(0U, tx_mask & SEND_UNRELIABLE);
                if (tx_mask != 0U && sent_any == 0) {
                    g_ent_state_56 |= K22_NET_STATE_HAS_UPDATES;
                    sent_any = 1;
                    CWorldEntityMgr_SendNetEventMessage();
                }
                CWorldEntityMgr_SerializeEntityDeltaPacket(entity);
            }
        }

        g_ent_state_28 = 0U;
        if (g_ent_state_51 != 0U) {
            CDPlayNetMgr_SendEntityNetPacket(
                0U,
                *(void **)&g_world_entity_mgr,
                g_ent_state_51,
                (u8)(tx_mask & SEND_UNRELIABLE)
            );
            net_reset_server_out_ring();
        }

        g_ent_state_56 &= ~K22_NET_STATE_ACTIVE_CYCLE;
        if (sent_any == 0 && (g_ent_state_56 & K22_NET_STATE_HAS_UPDATES) != 0U) {
            g_ent_state_56 &= ~K22_NET_STATE_HAS_UPDATES;
            CWorldEntityMgr_SendNetEventMessage();
        }
    }

    if ((s32)g_ent_state_51 > 0 &&
        (g_ent_state_4 != K22_NET_SENTINEL_TARGET ||
         g_ent_state_3 != K22_NET_SENTINEL_TARGET ||
         (*(const var *)(uintptr_t)g_ent_state_23 >> ACK_FIXED_SHIFT) <= (s32)g_ent_state_51)) {
        g_ent_state_28 = g_ent_state_3;
        CDPlayNetMgr_SendEntityNetPacket(
            g_ent_state_3,
            *(void **)&g_world_entity_mgr,
            g_ent_state_51,
            (u8)(g_ent_state_4 & SEND_UNRELIABLE)
        );
        net_reset_server_out_ring();
    }

    g_ent_state_4 = K22_NET_SENTINEL_TARGET;
    g_ent_state_3 = K22_NET_SENTINEL_TARGET;
}

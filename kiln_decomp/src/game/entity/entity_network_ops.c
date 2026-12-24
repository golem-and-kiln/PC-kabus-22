/* Entity network snapshot interpolation, server/client packet dispatch, and bitstream deserialization. */

#include "entity/entity_network_ops.h"

#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp _stricmp
#else
#include <strings.h>
#define k22_stricmp strcasecmp
#endif

static s32 ring_unread_bytes(const K22VmRingBuffer *ring)
{
    if (ring->write_pos >= ring->read_pos) {
        return ring->write_pos - ring->read_pos;
    }
    return (ring->capacity - ring->read_pos) + ring->write_pos;
}

static void reset_broadcast_ring(K22VmRingBuffer *ring)
{
    ring->reserved_10 = 0;
    ring->read_pos = 0;
    ring->write_pos = 0;
    ring->flags = 0U;
}

static AcknexTypesENTITY *resolve_replica_target(s32 has_level)
{
    s32 ent_id = CCScriptVM_ReadInt16(&g_cscript_vm);

    if (has_level != 0) {
        AcknexTypesENTITY *resolved = CWorldEntityMgr_ResolveEntityHandle(ent_id | (s32)K22_NET_HANDLE_LOCAL_TAG);

        if (resolved != NULL) {
            return resolved;
        }
        if ((s32)g_ent_state_77 > 0) {
            s32 next_skip = (s32)g_ent_state_77 - 1;
            g_ent_state_77 = (next_skip < 0) ? 0U : (u32)next_skip;
        }
    }
    return (AcknexTypesENTITY *)(void *)&g_ent_state_48;
}

static void interpolate_entity_position(K22NetEntityExt *ext)
{
    f32 alpha = CWorldEntityMgr_ComputeNetInterpAlpha(ext->render.pos_curr_time, ext->render.pos_prev_time);
    s32 pos_moved = 0;

    if (alpha == 0.0f) {
        if (ext->render.pos_curr_time != ext->render.pos_prev_time) {
            ext->render.pos_prev_time = ext->render.pos_curr_time;
            ext->render.pos_prev[0] = ext->render.pos_curr[0];
            ext->render.pos_prev[1] = ext->render.pos_curr[1];
            ext->render.pos_prev[2] = ext->render.pos_curr[2];
            ext->render.world_pos_f.x = ext->render.pos_curr[0];
            ext->render.world_pos_f.y = ext->render.pos_curr[1];
            ext->render.world_pos_f.z = ext->render.pos_curr[2];
            pos_moved = 1;
        }
    } else {
        f32 *world_axes[3] = {
            &ext->render.world_pos_f.x,
            &ext->render.world_pos_f.y,
            &ext->render.world_pos_f.z
        };
        s32 axis;

        for (axis = 0; axis < 3; ++axis) {
            f32 delta = ext->render.pos_curr[axis] - ext->render.pos_prev[axis];

            if (delta > K22_NET_OPS_POS_SNAP_THRESH || delta < -K22_NET_OPS_POS_SNAP_THRESH) {
                alpha = 0.0f;
            }
            if (delta != 0.0f) {
                pos_moved = 1;
                *world_axes[axis] = (delta * alpha) + ext->render.pos_curr[axis];
            }
        }
    }

    if (pos_moved != 0) {
        CMath_GenerateRandomVector(&ext->render.world_pos_f, (AcknexTypesVECTOR *)&ext->base.x);
        ext->snapshot_a.pos.x = ext->base.x;
        ext->snapshot_a.pos.y = ext->base.y;
        ext->snapshot_a.pos.z = ext->base.z;
        ext->render.internal_flags |= K22_NET_ENTITY_POS_DIRTY;
    }
}

static void interpolate_entity_angles(K22NetEntityExt *ext)
{
    f32 *world_axes[3] = {
        &ext->render.world_angles_f.x,
        &ext->render.world_angles_f.y,
        &ext->render.world_angles_f.z
    };
    s32 ang_moved = 0;
    s32 axis;

    for (axis = 0; axis < 3; ++axis) {
        f32 alpha = CWorldEntityMgr_ComputeNetInterpAlpha(
            ext->render.ang_curr_time[axis],
            ext->render.ang_prev_time[axis]
        );

        if (alpha == 0.0f) {
            if (ext->render.ang_curr_time[axis] != ext->render.ang_prev_time[axis]) {
                ext->render.ang_prev_time[axis] = ext->render.ang_curr_time[axis];
                ext->render.ang_prev[axis] = ext->render.ang_curr[axis];
                *world_axes[axis] = ext->render.ang_curr[axis];
                ang_moved = 1;
            }
        } else {
            f32 delta_deg = CMath_GetRandomSignedAngleDeg(
                ext->render.ang_curr[axis] - ext->render.ang_prev[axis]
            );

            if (delta_deg > K22_NET_OPS_ANG_SNAP_THRESH || delta_deg < -K22_NET_OPS_ANG_SNAP_THRESH) {
                alpha = 0.0f;
            }
            if (delta_deg != 0.0f) {
                *world_axes[axis] = (delta_deg * alpha) + ext->render.ang_curr[axis];
                ang_moved = 1;
            }
        }
    }

    if (ang_moved != 0) {
        CMath_GenerateRandomVector(&ext->render.world_angles_f, (AcknexTypesVECTOR *)&ext->base.pan);
        ext->snapshot_a.angle.pan = ext->base.pan;
        ext->snapshot_a.angle.tilt = ext->base.tilt;
        ext->snapshot_a.angle.roll = ext->base.roll;
        ext->render.internal_flags |= K22_NET_ENTITY_ANGLE_DIRTY;
    }
}

static void interpolate_entity_frames(K22NetEntityExt *ext)
{
    const ModelLoaderK22ModelData *model_data;
    const u8 *model_bytes;
    f32 frame_alpha;

    if (*g_ack_dplay_smooth < K22_NET_OPS_SMOOTH_ANIM_MIN ||
        ext->asset == NULL ||
        (ext->asset->flags & K22_NET_ASSET_MODEL_OR_TERRAIN) == 0U ||
        ext->render.frame_next_idx != 0) {
        return;
    }

    frame_alpha = CWorldEntityMgr_ComputeNetInterpAlpha(
        ext->render.frame_curr_time,
        ext->render.frame_prev_time
    );
    if (frame_alpha == 0.0f) {
        if (ext->render.frame_curr_time != ext->render.frame_prev_time) {
            ext->render.frame_prev_time = ext->render.frame_curr_time;
            ext->render.frame_prev = ext->render.frame_curr;
            ext->render.frame_frac = ext->render.frame_curr - (f32)(s32)ext->render.frame_curr;
        }
        return;
    }

    {
        f32 interp_frame = ((ext->render.frame_curr - ext->render.frame_prev) * frame_alpha) +
                           ext->render.frame_curr;
        s32 target_frame = (s32)interp_frame;
        const K22ModelAnimFrame *target_anim;
        const K22ModelAnimFrame *cur_anim;

        model_data = ext->asset->model_data;
        model_bytes = (const u8 *)model_data;
        target_anim = (const K22ModelAnimFrame *)(model_bytes +
            model_data->first_frame_offset + target_frame * model_data->second_frame_offset);
        cur_anim = (const K22ModelAnimFrame *)(model_bytes +
            model_data->first_frame_offset + (s32)ext->render.frame_curr_idx * model_data->second_frame_offset);

        if (target_anim->pose_id == cur_anim->pose_id) {
            ext->render.frame_curr_idx = (s16)target_frame;
            ext->render.frame_frac = interp_frame - (f32)target_frame;
        } else if (target_anim->pose_id > cur_anim->pose_id) {
            ext->render.frame_curr_idx = (s16)((cur_anim->pose_id - target_anim->pose_id) + target_frame);
            ext->render.frame_frac = interp_frame - (f32)target_frame;
        }
    }
}

static void apply_client_delta_group_a(u8 mask_tag)
{
    s32 replica_mode = (~((s32)mask_tag * 2)) & K22_NET_OPS_ALLOC_EXIST_MODE;
    AcknexTypesENTITY *entity = CWorldEntityMgr_AllocNetReplicaEntity(replica_mode);
    K22NetEntityExt *ext = (K22NetEntityExt *)entity;

    if ((mask_tag & K22_NET_BIT_0) != 0U) {
        const char *model_name = CWorldEntityMgr_ReadNetBufferString(&g_cscript_vm);

        if (g_bsp_state_14 != 0U) {
            CWorldEntityMgr_UpdateEntityNetworkModel(entity, model_name);
            entity->type = (char *)ext->asset;
        }
    }
    if ((mask_tag & K22_NET_BIT_1) != 0U) {
        s32 scale_x_fixed = CCScriptVM_ReadInt16(&g_cscript_vm);
        s32 scale_y_fixed = CCScriptVM_ReadInt16(&g_cscript_vm);
        s32 scale_z_fixed = CCScriptVM_ReadInt16(&g_cscript_vm);

        ext->render.world_scale_f.x = (f32)(scale_x_fixed << 2) / ACKNEX_FIXED_SCALE_F;
        ext->render.world_scale_f.y = (f32)(scale_y_fixed << 2) / ACKNEX_FIXED_SCALE_F;
        ext->render.world_scale_f.z = (f32)(scale_z_fixed << 2) / ACKNEX_FIXED_SCALE_F;
        if (ext->asset != NULL) {
            CWorldEntityMgr_UpdateEntityVisualBoundingBox(entity);
        }
        ext->render.internal_flags |= K22_NET_ENTITY_ANGLE_DIRTY;
        CWorldEntityMgr_UpdateWorldBspTree(&ext->render);
        CMath_GenerateRandomVector(&ext->render.world_scale_f, (AcknexTypesVECTOR *)&entity->scale_x);
    }
    if ((mask_tag & K22_NET_BIT_2) != 0U) {
        u32 skin_byte = (u32)CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm);
        entity->skin = (var)(skin_byte << ACK_FIXED_SHIFT);
    }
    if ((mask_tag & K22_NET_BIT_3) != 0U) {
        u8 ambient_byte = CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm);
        ext->render.ambient_s16 = (s16)((s32)ambient_byte - K22_NET_OPS_AMBIENT_BIAS);
    }
    if ((mask_tag & K22_NET_BIT_4) != 0U) {
        ext->render.albedo_byte = CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm);
    }
    if ((mask_tag & K22_NET_BIT_5) != 0U) {
        const char *attach_name = CWorldEntityMgr_ReadNetBufferString(&g_cscript_vm);

        if (g_bsp_state_14 != 0U) {
            void *attach_asset = CWorldEntityMgr_LoadModelAssetWithLODs(attach_name, 0);

            ext->render.attach_asset = attach_asset;
            ext->attachname_snap = (char *)attach_asset;
            entity->attachname = (char *)attach_asset;
        }
    }
}

static void apply_client_delta_group_b(u8 mask_tag, s32 has_level)
{
    AcknexTypesENTITY *entity = resolve_replica_target(has_level);
    K22NetEntityExt *ext = (K22NetEntityExt *)entity;
    const K22NetClockBlock *clocks = (const K22NetClockBlock *)(const void *)&g_ent_state_52;

    if ((mask_tag & K22_NET_BIT_0) != 0U) {
        if (*g_ack_pos_resolution > 0) {
            ext->render.world_pos_f.x = (f32)CCScriptVM_ReadInt32(&g_cscript_vm) / ACKNEX_FIXED_SCALE_F;
            ext->render.world_pos_f.y = (f32)CCScriptVM_ReadInt32(&g_cscript_vm) / ACKNEX_FIXED_SCALE_F;
            ext->render.world_pos_f.z = (f32)CCScriptVM_ReadInt32(&g_cscript_vm) / ACKNEX_FIXED_SCALE_F;
        } else {
            ext->render.world_pos_f.x = (f32)((f64)CCScriptVM_ReadInt24(&g_cscript_vm) / K22_NET_OPS_POS_LOWRES_DIV);
            ext->render.world_pos_f.y = (f32)((f64)CCScriptVM_ReadInt24(&g_cscript_vm) / K22_NET_OPS_POS_LOWRES_DIV);
            ext->render.world_pos_f.z = (f32)((f64)CCScriptVM_ReadInt24(&g_cscript_vm) / K22_NET_OPS_POS_LOWRES_DIV);
        }
        CWorldEntityMgr_UpdateWorldBspTree(&ext->render);
        ext->render.internal_flags |= K22_NET_ENTITY_POS_DIRTY;
        ext->render.pos_prev_time = ext->render.pos_curr_time;
        ext->render.pos_curr_time = clocks->sync_time;
        ext->render.pos_prev[0] = ext->render.pos_curr[0];
        ext->render.pos_prev[1] = ext->render.pos_curr[1];
        ext->render.pos_prev[2] = ext->render.pos_curr[2];
        ext->render.pos_curr[0] = ext->render.world_pos_f.x;
        ext->render.pos_curr[1] = ext->render.world_pos_f.y;
        ext->render.pos_curr[2] = ext->render.world_pos_f.z;
        CMath_GenerateRandomVector(&ext->render.world_pos_f, (AcknexTypesVECTOR *)&entity->x);
    }

    if ((mask_tag & K22_NET_BIT_1) != 0U) {
        s32 q_pan = CCScriptVM_ReadInt16(&g_cscript_vm);
        f32 pan_deg = (f32)(((f64)q_pan * K22_NET_DEG_FULL_CIRCLE) / K22_NET_DEG_SIGNED_HALF);
        var pan_var = (var)(pan_deg * ACKNEX_FIXED_SCALE_F);

        ext->render.internal_flags |= K22_NET_ENTITY_ANGLE_DIRTY;
        ext->render.ang_prev_time[0] = ext->render.ang_curr_time[0];
        ext->render.ang_curr_time[0] = clocks->sync_time;
        ext->render.ang_prev[0] = ext->render.ang_curr[0];
        ext->render.ang_curr[0] = pan_deg;
        ext->render.world_angles_f.x = pan_deg;
        entity->pan = pan_var;
        ext->snapshot_a.angle.pan = pan_var;
        entity->eflags |= K22_NET_EFLAG_DEFAULT;
    }

    if ((mask_tag & K22_NET_BIT_2) != 0U) {
        s32 q_tilt = CCScriptVM_ReadInt16(&g_cscript_vm);
        f32 tilt_deg = (f32)(((f64)q_tilt * K22_NET_DEG_FULL_CIRCLE) / K22_NET_DEG_SIGNED_HALF);
        var tilt_var = (var)(tilt_deg * ACKNEX_FIXED_SCALE_F);

        ext->render.internal_flags |= K22_NET_ENTITY_ANGLE_DIRTY;
        ext->render.ang_prev_time[1] = ext->render.ang_curr_time[1];
        ext->render.ang_curr_time[1] = clocks->sync_time;
        ext->render.ang_prev[1] = ext->render.ang_curr[1];
        ext->render.ang_curr[1] = tilt_deg;
        ext->render.world_angles_f.y = tilt_deg;
        entity->tilt = tilt_var;
        ext->snapshot_a.angle.tilt = tilt_var;
        entity->eflags |= K22_NET_EFLAG_DEFAULT;
    }

    if (ext->asset != NULL && (ext->asset->flags & K22_NET_ASSET_HIGH_ROLL_BIT) != 0U) {
        if ((mask_tag & K22_NET_BIT_3) != 0U) {
            u32 q_roll = (u32)CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm);
            ext->render.world_angles_f.z = (f32)((f64)(q_roll << K22_NET_OPS_ROLL_SHIFT) / K22_NET_OPS_ROLL_BYTE_DIV);
        }
    } else if ((mask_tag & K22_NET_BIT_3) != 0U) {
        s32 q_roll = CCScriptVM_ReadInt16(&g_cscript_vm);
        f32 roll_deg = (f32)(((f64)q_roll * K22_NET_DEG_FULL_CIRCLE) / K22_NET_DEG_SIGNED_HALF);
        var roll_var = (var)(roll_deg * ACKNEX_FIXED_SCALE_F);

        ext->render.internal_flags |= K22_NET_ENTITY_ANGLE_DIRTY;
        ext->render.ang_prev_time[2] = ext->render.ang_curr_time[2];
        ext->render.ang_curr_time[2] = clocks->sync_time;
        ext->render.ang_prev[2] = ext->render.ang_curr[2];
        ext->render.ang_curr[2] = roll_deg;
        ext->render.world_angles_f.z = roll_deg;
        entity->roll = roll_var;
        ext->snapshot_a.angle.roll = roll_var;
        entity->eflags |= K22_NET_EFLAG_DEFAULT;
    }

    if ((mask_tag & K22_NET_BIT_4) != 0U) {
        s32 frame_val = CCScriptVM_ReadInt32(&g_cscript_vm);
        s32 next_frame = CCScriptVM_ReadInt16(&g_cscript_vm) << ACK_FIXED_SHIFT;

        if (frame_val <= 0) {
            if (ext->anim_blend_state != NULL) {
                Acknex_BlendEntityAnimationFrames(entity, -frame_val, next_frame, 0, 0);
            }
        } else {
            entity->frame = frame_val;
            ext->snapshot_a.frame = frame_val;
            entity->nextframe = next_frame;
            ext->snapshot_a.nextframe = next_frame;
            CCScriptVM_SetEntityFrameIndex(entity, frame_val, next_frame);
        }

        ext->render.frame_prev_time = ext->render.frame_curr_time;
        ext->render.frame_curr_time = clocks->sync_time;
        ext->render.frame_prev = ext->render.frame_curr;
        ext->render.frame_curr = (f32)(s32)ext->render.frame_curr_idx + ext->render.frame_frac;
    }

    if ((mask_tag & K22_NET_BIT_5) != 0U) {
        u32 flags_hi = ((u32)(u16)CCScriptVM_ReadInt16(&g_cscript_vm)) << 8;

        ext->render.internal_flags = (ext->render.internal_flags & K22_NET_FLAGS_LOW_BYTE_MASK) | flags_hi;
        if ((flags_hi & K22_NET_ENTITY_MODEL_DIRTY) != 0U) {
            ext->render.internal_flags |= K22_NET_ENTITY_POS_DIRTY;
        }
        entity->flags = (s32)(((u32)entity->flags & K22_NET_FLAGS_LOW_BYTE_MASK) | flags_hi);
        ext->snapshot_a.flags = (s32)(((u32)ext->snapshot_a.flags & K22_NET_FLAGS_LOW_BYTE_MASK) | flags_hi);
    }
}

static void apply_client_delta_group_c(u8 mask_tag, s32 has_level)
{
    AcknexTypesENTITY *entity = resolve_replica_target(has_level);
    K22NetEntityExt *ext = (K22NetEntityExt *)entity;

    if ((mask_tag & K22_NET_BIT_0) != 0U) {
        s32 range_byte = (s32)CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm);
        f32 range_f = (f32)((f64)(range_byte * K22_NET_OPS_SND_RANGE_NUM) / K22_NET_OPS_ROLL_BYTE_DIV);

        entity->lightrange = (var)(range_f * ACKNEX_FIXED_SCALE_F);
        CCScriptVM_UpdateEntityDynamicLight(entity);
    }
    if ((mask_tag & K22_NET_BIT_1) != 0U) {
        entity->red = (var)((u32)CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm) << ACK_FIXED_SHIFT);
        entity->green = (var)((u32)CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm) << ACK_FIXED_SHIFT);
        entity->blue = (var)((u32)CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm) << ACK_FIXED_SHIFT);
        CCScriptVM_SyncEntityLightColor(entity);
    }
    if ((mask_tag & K22_NET_BIT_2) != 0U) {
        ext->render.alpha_byte = CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm);
    }
    if ((mask_tag & K22_NET_BIT_3) != 0U) {
        entity->intern1[0] = CCScriptVM_ReadInt32(&g_cscript_vm);
        entity->intern1[1] = CCScriptVM_ReadInt32(&g_cscript_vm);
    }
    if ((mask_tag & K22_NET_BIT_5) != 0U) {
        u32 flags2_lo = (u32)CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm);

        entity->flags2 = (s32)(((u32)entity->flags2 & K22_NET_FLAGS2_KEEP_HI_MASK) | flags2_lo);
        ext->flags2_snap = (s32)(((u32)ext->flags2_snap & K22_NET_FLAGS2_KEEP_HI_MASK) | flags2_lo);
    }
}

static void dispatch_client_packet_opcode(u8 opcode)
{
    switch (opcode) {
    case K22_NET_PKT_SPAWN_LOCAL: {
        u32 new_id = (u32)CCScriptVM_ReadInt16(&g_cscript_vm);
        s32 pool_idx = CCScriptVM_ReadInt16(&g_cscript_vm);
        u8 *pool_base = (u8 *)(uintptr_t)g_ent_state_83;
        s32 stride = (s32)g_ent_state_85;
        void *pool_obj = pool_base + (pool_idx * stride);

        CWorldEntityMgr_RegisterObjectHandle(
            (void *)(uintptr_t)g_ent_state_86,
            pool_obj,
            new_id | K22_NET_HANDLE_LOCAL_TAG
        );
        g_ent_state_77 -= 3U;
        break;
    }
    case K22_NET_PKT_REMOVE: {
        AcknexTypesENTITY *entity = CWorldEntityMgr_AllocNetReplicaEntity(K22_NET_OPS_ALLOC_EXIST_MODE);

        if (entity != NULL && g_bsp_state_14 != 0U) {
            CCScriptVM_DestroyEntity(entity, 0);
        }
        break;
    }
    case K22_NET_PKT_PLAY_SOUND: {
        K22NetEntityExt *ext = (K22NetEntityExt *)CWorldEntityMgr_AllocNetReplicaEntity(K22_NET_OPS_ALLOC_EXIST_MODE);
        s32 sound_id = CCScriptVM_ReadInt16(&g_cscript_vm);
        s32 range_byte = (s32)CCScriptVM_ReadByteFromRingBuffer(&g_cscript_vm);
        f32 range = (f32)((f64)(range_byte * K22_NET_OPS_SND_RANGE_NUM) / K22_NET_OPS_ROLL_BYTE_DIV);
        s32 channel_handle;

        if (range < K22_NET_OPS_SND_RANGE_MIN) {
            range = K22_NET_OPS_SND_RANGE_MIN;
        }
        channel_handle = CCScriptVM_ReadInt32(&g_cscript_vm);
        if (g_bsp_state_14 != 0U) {
            AcknexTypesSOUND *sound = (AcknexTypesSOUND *)CCScriptVM_FindObjectByHandleId(sound_id);
            CAudioMgr_PlayEntitySoundChannel(&ext->render, sound, range, channel_handle);
        }
        break;
    }
    case K22_NET_PKT_EFFECT: {
        s32 fn_id = CCScriptVM_ReadInt16(&g_cscript_vm);
        void *effect_fn = CWorldEntityMgr_FindEntityById(fn_id);
        s32 count = CCScriptVM_ReadInt16(&g_cscript_vm);
        K22Vec3f pos;
        AcknexTypesVECTOR vel;

        pos.x = (f32)((f64)CCScriptVM_ReadInt24(&g_cscript_vm) / K22_NET_OPS_POS_LOWRES_DIV);
        pos.y = (f32)((f64)CCScriptVM_ReadInt24(&g_cscript_vm) / K22_NET_OPS_POS_LOWRES_DIV);
        pos.z = (f32)((f64)CCScriptVM_ReadInt24(&g_cscript_vm) / K22_NET_OPS_POS_LOWRES_DIV);
        vel.x = CCScriptVM_ReadInt32(&g_cscript_vm);
        vel.y = CCScriptVM_ReadInt32(&g_cscript_vm);
        vel.z = CCScriptVM_ReadInt32(&g_cscript_vm);
        if (g_bsp_state_14 != 0U) {
            CParticlePoolMgr_SpawnParticles(effect_fn, count, &pos, &vel, NULL);
        }
        break;
    }
    case K22_NET_PKT_CLOCK_SYNC:
        CCScriptVM_ParseSmoothedFloatToken();
        break;
    case K22_NET_PKT_ARRAY_SYNC:
        if (CCScriptVM_ReadArrayValues(&g_cscript_vm) != NULL) {
            CCScriptVM_TriggerEntityEventCallback(
                (void *)(uintptr_t)g_ent_state_14,
                K22_NET_EVENT_CLIENT_ARRAY,
                0
            );
        }
        break;
    case K22_NET_PKT_EXEC_ACTION:
        if (CCScriptVM_ExecuteEntityAction(&g_cscript_vm) != NULL) {
            CCScriptVM_TriggerEntityEventCallback(
                (void *)(uintptr_t)g_ent_state_14,
                K22_NET_EVENT_CLIENT_ACTION,
                (s32)g_ent_state_26
            );
        }
        break;
    case K22_NET_PKT_SET_SKILL: {
        AcknexTypesENTITY *entity = CWorldEntityMgr_AllocNetReplicaEntity(K22_NET_OPS_ALLOC_EXIST_MODE);
        s32 field_offset = CCScriptVM_ReadInt16(&g_cscript_vm);
        s32 skill_val = CCScriptVM_ReadInt32(&g_cscript_vm);

        if (entity != NULL) {
            u8 *entity_bytes = (u8 *)entity;
            s32 *field_slot = (s32 *)(entity_bytes + field_offset);

            *field_slot = skill_val;
            if ((entity->emask & ENABLE_RECEIVE) != 0) {
                CCScriptVM_TriggerEntityEventWithContext(
                    entity->event,
                    (s32)(uintptr_t)entity,
                    0,
                    ACK_VAR_FROM_INT(EVENT_RECEIVE)
                );
            }
        }
        break;
    }
    case K22_NET_PKT_SET_SKILL_VEC: {
        AcknexTypesENTITY *entity = CWorldEntityMgr_AllocNetReplicaEntity(K22_NET_OPS_ALLOC_EXIST_MODE);
        CCScriptVM_SetEntityProperty(&g_cscript_vm, entity, 1);
        break;
    }
    case K22_NET_PKT_SET_LOCAL_FN: {
        AcknexTypesENTITY *entity = CWorldEntityMgr_AllocNetReplicaEntity(K22_NET_OPS_ALLOC_EXIST_MODE);
        s32 fn_id = CCScriptVM_ReadInt16(&g_cscript_vm);
        K22VmScriptFunc *func = (K22VmScriptFunc *)(void *)CWorldEntityMgr_FindEntityById(fn_id);

        if (g_bsp_state_14 != 0U) {
            entity->emask |= DYNAMIC;
            CCScriptVM_WaitTicksWithContext(func, entity, NULL);
        }
        break;
    }
    case K22_NET_PKT_ALLOC_LOCAL: {
        s32 ent_id = CCScriptVM_ReadInt16(&g_cscript_vm);

        if (g_bsp_state_14 != 0U &&
            CWorldEntityMgr_ResolveEntityHandle(ent_id | (s32)K22_NET_HANDLE_LOCAL_TAG) == NULL) {
            AcknexTypesENTITY *entity = CCScriptVM_AllocateEntity(ent_id);
            K22NetEntityExt *ext = (K22NetEntityExt *)entity;

            entity->emask |= DYNAMIC;
            ext->asset = (K22NetEntityAsset *)(void *)&g_ent_state_40;
        }
        break;
    }
    default:
        break;
    }
}

/* Advances the client simulation clock, interpolates entity transforms/frames, and flushes updates. */
void CWorldEntityMgr_InterpolateClientEntitiesAndSendUpdate(void)
{
    K22NetClockBlock *clocks = (K22NetClockBlock *)(void *)&g_ent_state_52;
    K22VmRingBuffer *client_in_ring = (K22VmRingBuffer *)(void *)&g_cscript_vm;
    K22VmRingBuffer *broadcast_ring = (K22VmRingBuffer *)(void *)&g_ent_state_61;
    AcknexTypesENTITY *entity;

    if (g_render_freeze_flag != K22_NET_CLIENT_MODE_CL) {
        return;
    }

    g_sim_clock_seconds += clocks->step_dt;
    if (g_ent_state_29 != 0U) {
        s32 unread = ring_unread_bytes(client_in_ring);

        if (unread > 0) {
            *g_ack_recbuf_size = ACK_VAR_FROM_INT(unread);
            CWorldEntityMgr_DeserializeClientNetworkBitstream();
        }
    }

    *(f32 *)(void *)&g_ren_state_87 = (f32)(g_sim_clock_seconds * K22_NET_OPS_TIME_REN_SCALE);

    for (entity = g_pEntityListHead; entity != NULL; entity = (AcknexTypesENTITY *)entity->link.next) {
        K22NetEntityExt *ext = (K22NetEntityExt *)entity;

        if ((entity->eflags & K22_NET_EFLAG_LOCAL_REMOVE) == 0 &&
            (ext->render.internal_flags & K22_NET_BIT_0) == 0U) {
            if (*g_ack_dplay_smooth > 0) {
                interpolate_entity_position(ext);
                interpolate_entity_angles(ext);
            }
            interpolate_entity_frames(ext);
        }
    }

    if (g_ent_state_29 != 0U) {
        *g_ack_connection = K22_NET_OPS_CONNECTION_CLIENT;
        if (g_audio_devices_active != 0 && g_ent_state_57 == 0U) {
            const char *level_name = (const char *)(const void *)&g_ent_state_31;

            g_ent_state_57 = 1U;
            CWorldEntityMgr_CheckFlushBroadcastBuffer(SEND_UNRELIABLE);
            CWorldEntityMgr_WriteNetBufferByte((CWorldEntityMgr *)(void *)broadcast_ring, K22_NET_PKT_LEVEL_JOIN);
            CWorldEntityMgr_WriteNetBufferBytes(broadcast_ring, level_name, (u32)(strlen(level_name) + 1U));
            CWorldEntityMgr_FlushBroadcastSendBuffer(SEND_UNRELIABLE);
        }
    }

    if (broadcast_ring->write_pos > 0 &&
        (g_ent_state_2 != K22_NET_SENTINEL_TARGET ||
         (*(const var *)(uintptr_t)g_ent_state_23 >> ACK_FIXED_SHIFT) <= broadcast_ring->write_pos) &&
        g_ent_state_76 != 0U) {
        CDPlayNetMgr_SendEntityNetPacket(
            g_ent_state_28,
            broadcast_ring->data,
            (u32)broadcast_ring->write_pos,
            (u8)g_ent_state_2
        );
        reset_broadcast_ring(broadcast_ring);
    }

    g_ent_state_2 = K22_NET_SENTINEL_TARGET;
}

/* Processes incoming client messages on the server and updates network rate/ping timers. */
void CWorldEntityMgr_ProcessServerAndClientNetPackets(void)
{
    K22NetClockBlock *clocks = (K22NetClockBlock *)(void *)&g_ent_state_52;
    K22VmRingBuffer *broadcast_ring = (K22VmRingBuffer *)(void *)&g_ent_state_61;
    s32 entrate_abs;

    g_ent_state_54 += 1U;
    entrate_abs = *g_ack_dplay_entrate;
    if (entrate_abs < 0) {
        entrate_abs = -entrate_abs;
    }

    g_ent_state_82 += (u32)*g_ack_time_frame;
    if ((s32)g_ent_state_82 < entrate_abs) {
        g_ent_state_56 &= ~K22_NET_STATE_PING_READY;
    } else {
        g_ent_state_82 = 0U;
        g_ent_state_81 = 0U;
        g_ent_state_56 |= K22_NET_STATE_FORCE_TICK;
    }

    if (*g_ack_dplay_pingrate <= (s32)g_ent_state_81) {
        g_ent_state_56 |= K22_NET_STATE_HAS_UPDATES;
        g_ent_state_81 = 0U;
    }

    if (*g_ack_dplay_entrate < 0 || *g_ack_dplay_entupdate <= K22_NET_OPS_ENTUPDATE_MIN) {
        g_ent_state_56 &= ~(K22_NET_STATE_HAS_UPDATES | K22_NET_STATE_BROADCAST_BIT);
    }

    if (g_render_freeze_flag == K22_NET_CLIENT_MODE_CL) {
        return;
    }

    clocks->server_clock += clocks->step_dt;
    if (*g_ack_freeze_mode <= 0) {
        g_sim_clock_seconds = clocks->server_clock;
    }
    clocks->scaled_time = (f32)(g_sim_clock_seconds * K22_NET_OPS_TIME_REN_SCALE);

    if ((g_render_freeze_flag & K22_NET_CLIENT_MODE_SV) == 0) {
        return;
    }

    {
        K22NetClientSlot *slots = (K22NetClientSlot *)(uintptr_t)g_ent_state_58;
        s32 start_idx = ((g_render_freeze_flag & K22_NET_CLIENT_MODE_CL) != 0) ? 1 : 0;
        s32 idx;

        for (idx = start_idx; idx < (s32)g_ent_state_59; ++idx) {
            if ((slots[idx].rec.flags & K22_CLIENT_REC_ACTIVE) != 0U &&
                (slots[idx].rec.flags & K22_NET_CLIENT_REC_DISCONNECT) != 0U) {
                CDPlayNetMgr_HandleClientDisconnect(&slots[idx].rec);
            }
        }
    }

    {
        s32 unread = ring_unread_bytes(broadcast_ring);

        *g_ack_recbuf_size = ACK_VAR_FROM_INT(unread);
        if (unread <= 0) {
            return;
        }
    }

    for (;;) {
        u8 opcode;

        while ((broadcast_ring->flags & K22_RING_FLAG_FULL) != 0U) {
            broadcast_ring->flags &= ~K22_RING_FLAG_FULL;
        }

        if ((broadcast_ring->flags & K22_RING_FLAG_UNDERFLOW) != 0U) {
            broadcast_ring->flags &= ~K22_RING_FLAG_UNDERFLOW;
            broadcast_ring->read_pos = broadcast_ring->reserved_10;
        } else {
            broadcast_ring->reserved_10 = broadcast_ring->read_pos;
        }

        opcode = CCScriptVM_ReadByteFromRingBuffer(broadcast_ring);
        if (opcode == 0U) {
            return;
        }
        if ((u32)opcode > K22_NET_OPS_MAX_SERVER_OP) {
            continue;
        }

        switch (opcode) {
        case K22_NET_OPS_PKT_JOIN_REQ: {
            const char *player_name = CWorldEntityMgr_ReadNetBufferString(broadcast_ring);

            if ((broadcast_ring->flags & K22_RING_FLAG_UNDERFLOW) == 0U) {
                K22NetClientRecord *rec = CWorldEntityMgr_RegisterNetPlayer(player_name);

                if (rec == NULL) {
                    CDPlayNetMgr_CloseServerConnection(g_ent_state_80);
                } else {
                    K22NetClientSlot *slot = (K22NetClientSlot *)rec;

                    rec->client_id = (s32)g_ent_state_80;
                    slot->join_time = (f32)clocks->server_clock;
                    rec->flags |= K22_NET_CLIENT_REC_SYNCING;
                    CWorldEntityMgr_CheckFlushClientBuffer(g_ent_state_80, SEND_UNRELIABLE);
                    CWorldEntityMgr_SendNetEventMessage();
                    CWorldEntityMgr_FlushClientSendBuffer((u32)rec->client_id, SEND_UNRELIABLE);
                    Acknex_SetStringValue((AcknexTypesSTRING *)(uintptr_t)g_ent_state_27, player_name);
                    CCScriptVM_TriggerEntityEventCallback(
                        (void *)(uintptr_t)g_ent_state_13,
                        K22_NET_EVENT_CLIENT_JOIN,
                        (s32)g_ent_state_27
                    );
                    CCScriptVM_InvokeScriptCallbackDirect((void *)(uintptr_t)g_ent_state_9);
                }
            }
            break;
        }
        case K22_NET_OPS_PKT_SPAWN_REQ: {
            K22NetClientRecord *rec;
            const char *model_name;
            AcknexTypesVECTOR spawn_pos;
            s32 action_id;
            s32 create_flags;

            if (CWorldEntityMgr_ValidateRingBufferBounds(broadcast_ring, K22_NET_OPS_VALIDATE_SPAWN_HDR) != 0U) {
                break;
            }
            rec = CWorldEntityMgr_ConnectNetPlayerById((s32)g_ent_state_80);
            model_name = CWorldEntityMgr_ReadNetBufferString(broadcast_ring);
            if (CWorldEntityMgr_ValidateRingBufferBounds(broadcast_ring, K22_NET_OPS_VALIDATE_SPAWN_BODY) != 0U) {
                break;
            }
            spawn_pos.x = (var)(((f64)CCScriptVM_ReadInt24(broadcast_ring) / K22_NET_OPS_POS_LOWRES_DIV) * ACKNEX_FIXED_SCALE_F);
            spawn_pos.y = (var)(((f64)CCScriptVM_ReadInt24(broadcast_ring) / K22_NET_OPS_POS_LOWRES_DIV) * ACKNEX_FIXED_SCALE_F);
            spawn_pos.z = (var)(((f64)CCScriptVM_ReadInt24(broadcast_ring) / K22_NET_OPS_POS_LOWRES_DIV) * ACKNEX_FIXED_SCALE_F);
            action_id = CCScriptVM_ReadInt16(broadcast_ring);
            create_flags = CCScriptVM_ReadInt16(broadcast_ring);
            if (rec != NULL) {
                AcknexTypesENTITY *spawned = CWorldEntityMgr_CreateEntityInstance(
                    model_name,
                    &spawn_pos,
                    NULL,
                    rec->client_id,
                    1,
                    K22_NET_OPS_SPAWN_EFLAGS
                );

                if (spawned != NULL) {
                    K22VmScriptFunc *action_fn;

                    CWorldEntityMgr_CheckFlushClientBuffer((u32)rec->client_id, SEND_UNRELIABLE);
                    CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_NET_PKT_SPAWN_LOCAL);
                    CWorldEntityMgr_WriteNetBufferInt16(
                        &g_world_entity_mgr,
                        (s32)((u32)spawned->link.index & K22_NET_HANDLE_INDEX_MASK)
                    );
                    CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, create_flags);
                    CWorldEntityMgr_FlushClientSendBuffer((u32)rec->client_id, SEND_UNRELIABLE);
                    action_fn = (K22VmScriptFunc *)(void *)CWorldEntityMgr_FindEntityById(action_id);
                    CCScriptVM_WaitTicksWithContext(action_fn, spawned, NULL);
                }
            }
            break;
        }
        case K22_NET_OPS_PKT_REMOVE_REQ: {
            s32 ent_id = CCScriptVM_ReadInt16(broadcast_ring);
            AcknexTypesENTITY *entity = CWorldEntityMgr_ResolveEntityHandle(ent_id | (s32)K22_NET_HANDLE_LOCAL_TAG);

            AcknexApi_Remove(entity);
            break;
        }
        case K22_NET_OPS_PKT_LEVEL_REQ: {
            K22NetClientRecord *rec;
            const char *client_level;

            if (CWorldEntityMgr_ValidateRingBufferBounds(broadcast_ring, K22_NET_OPS_VALIDATE_LEVEL_REQ) != 0U) {
                break;
            }
            rec = CWorldEntityMgr_ConnectNetPlayerById((s32)g_ent_state_80);
            client_level = CWorldEntityMgr_ReadNetBufferString(broadcast_ring);
            if (rec != NULL && (broadcast_ring->flags & K22_RING_FLAG_UNDERFLOW) == 0U) {
                if (k22_stricmp(client_level, (const char *)(const void *)&g_ent_state_31) == 0) {
                    if (*g_ack_dplay_entupdate > K22_NET_OPS_ENTUPDATE_MIN && *g_ack_dplay_entrate >= 0) {
                        AcknexTypesENTITY *entity;

                        CWorldEntityMgr_CheckFlushClientBuffer((u32)rec->client_id, SEND_UNRELIABLE);
                        CWorldEntityMgr_SendNetEventMessage();
                        for (entity = g_pEntityListHead; entity != NULL; entity = (AcknexTypesENTITY *)entity->link.next) {
                            if (entity->emask != 0 &&
                                (entity->eflags & K22_NET_EFLAG_LOCAL_REMOVE) == 0 &&
                                (entity->smask & NOSEND) == 0) {
                                CWorldEntityMgr_CheckFlushClientBuffer((u32)rec->client_id, SEND_UNRELIABLE);
                                CWorldEntityMgr_SyncEntityAssetAndStateChanges(entity, K22_NET_SYNC_ENTITY_JOIN);
                                CCScriptVM_ProcessInputBitmask((u32)entity->smask);
                                CWorldEntityMgr_SerializeEntityDeltaPacket(entity);
                                if (entity->local != NULL) {
                                    const AcknexTypesC_LINK *local_fn = (const AcknexTypesC_LINK *)entity->local;

                                    CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_NET_PKT_SET_LOCAL_FN);
                                    CWorldEntityMgr_WriteNetBufferInt16(
                                        &g_world_entity_mgr,
                                        (s32)((u32)entity->link.index & K22_NET_HANDLE_INDEX_MASK)
                                    );
                                    CWorldEntityMgr_WriteNetBufferInt16(
                                        &g_world_entity_mgr,
                                        (s32)((u32)local_fn->index & K22_NET_HANDLE_INDEX_MASK)
                                    );
                                }
                            }
                        }
                        CWorldEntityMgr_FlushClientSendBuffer((u32)rec->client_id, SEND_UNRELIABLE);
                    }
                    rec->flags &= ~K22_NET_CLIENT_REC_SYNCING;
                } else {
                    Acknex_ErrorDispatch_Error(K22_NET_OPS_ERR_LEVEL_MISMATCH, client_level, 0);
                }
            }
            break;
        }
        case K22_NET_OPS_PKT_ARRAY_REQ:
            CWorldEntityMgr_ConnectNetPlayerById((s32)g_ent_state_80);
            if (CCScriptVM_ReadArrayValues(broadcast_ring) != NULL) {
                CCScriptVM_TriggerEntityEventCallback(
                    (void *)(uintptr_t)g_ent_state_13,
                    K22_NET_EVENT_CLIENT_ARRAY,
                    0
                );
            }
            break;
        case K22_NET_OPS_PKT_ACTION_REQ:
            if (CWorldEntityMgr_ValidateRingBufferBounds(broadcast_ring, K22_NET_OPS_VALIDATE_ACTION_REQ) == 0U) {
                CWorldEntityMgr_ConnectNetPlayerById((s32)g_ent_state_80);
                if (CCScriptVM_ExecuteEntityAction(broadcast_ring) != NULL) {
                    CCScriptVM_TriggerEntityEventCallback(
                        (void *)(uintptr_t)g_ent_state_13,
                        K22_NET_EVENT_CLIENT_ACTION,
                        (s32)g_ent_state_26
                    );
                }
            }
            break;
        case K22_NET_OPS_PKT_SKILL_REQ:
            if (CWorldEntityMgr_ValidateRingBufferBounds(broadcast_ring, K22_NET_OPS_VALIDATE_SKILL_REQ) == 0U) {
                AcknexTypesENTITY *entity;
                s32 ent_id;
                s32 field_offset;
                s32 skill_val;

                CWorldEntityMgr_ConnectNetPlayerById((s32)g_ent_state_80);
                ent_id = CCScriptVM_ReadInt16(broadcast_ring);
                entity = CWorldEntityMgr_ResolveEntityHandle(ent_id | (s32)K22_NET_HANDLE_LOCAL_TAG);
                field_offset = CCScriptVM_ReadInt16(broadcast_ring);
                skill_val = CCScriptVM_ReadInt32(broadcast_ring);
                if (entity != NULL) {
                    u8 *entity_bytes = (u8 *)entity;
                    s32 *field_slot = (s32 *)(entity_bytes + field_offset);

                    *field_slot = skill_val;
                    if ((entity->emask & ENABLE_RECEIVE) != 0) {
                        CCScriptVM_TriggerEntityEventWithContext(
                            entity->event,
                            (s32)(uintptr_t)entity,
                            0,
                            ACK_VAR_FROM_INT(EVENT_RECEIVE)
                        );
                    }
                }
            }
            break;
        case K22_NET_OPS_PKT_SKILL_VEC_REQ:
            if (CWorldEntityMgr_ValidateRingBufferBounds(broadcast_ring, K22_NET_OPS_VALIDATE_SKILL_VEC_REQ) == 0U) {
                s32 ent_id;
                AcknexTypesENTITY *entity;

                CWorldEntityMgr_ConnectNetPlayerById((s32)g_ent_state_80);
                ent_id = CCScriptVM_ReadInt16(broadcast_ring);
                entity = CWorldEntityMgr_ResolveEntityHandle(ent_id | (s32)K22_NET_HANDLE_LOCAL_TAG);
                CCScriptVM_SetEntityProperty(broadcast_ring, entity, 1);
            }
            break;
        case K22_NET_OPS_PKT_SENDER_ID:
            g_ent_state_80 = (u32)CCScriptVM_ReadInt32(broadcast_ring);
            break;
        default:
            break;
        }
    }
}

/* Parses entity deltas, spawns, sounds, particles, and script events from the client ring buffer. */
void CWorldEntityMgr_DeserializeClientNetworkBitstream(void)
{
    K22VmRingBuffer *client_in_ring = (K22VmRingBuffer *)(void *)&g_cscript_vm;
    s32 has_level = (s32)g_bsp_state_14;

    client_in_ring->reserved_10 = client_in_ring->read_pos;
    while ((client_in_ring->flags & K22_RING_FLAG_FULL) == 0U) {
        u8 tag_byte;
        u8 group_bits;

        if ((client_in_ring->flags & K22_RING_FLAG_UNDERFLOW) != 0U) {
            client_in_ring->flags &= ~K22_RING_FLAG_UNDERFLOW;
            client_in_ring->read_pos = client_in_ring->reserved_10;
        } else {
            client_in_ring->reserved_10 = client_in_ring->read_pos;
        }

        tag_byte = CCScriptVM_ReadByteFromRingBuffer(client_in_ring);
        if (tag_byte == 0U) {
            return;
        }

        group_bits = tag_byte & K22_NET_DELTA_GROUP_MASK;
        if (group_bits == K22_NET_DELTA_GROUP_A) {
            apply_client_delta_group_a(tag_byte);
        } else if (group_bits == K22_NET_DELTA_GROUP_B) {
            apply_client_delta_group_b(tag_byte, has_level);
        } else if (group_bits == K22_NET_DELTA_GROUP_C) {
            apply_client_delta_group_c(tag_byte, has_level);
        } else if (tag_byte >= K22_NET_OPS_CL_MIN_OP && tag_byte <= K22_NET_OPS_CL_MAX_OP) {
            dispatch_client_packet_opcode(tag_byte);
        }
    }

    reset_broadcast_ring(client_in_ring);
}

/* Looks up a client roster entry by DirectPlay client_id, activates it, and records join_time. */
K22NetClientRecord *CWorldEntityMgr_ConnectNetPlayerById(s32 client_id)
{
    K22NetClientSlot *slots = (K22NetClientSlot *)(uintptr_t)g_ent_state_58;
    s32 slot_count = (s32)g_ent_state_59;
    const K22NetClockBlock *clocks = (const K22NetClockBlock *)(const void *)&g_ent_state_52;
    s32 index;

    for (index = 0; index < slot_count; ++index) {
        if (slots[index].rec.client_id == client_id) {
            break;
        }
    }

    if (index == slot_count) {
        return NULL;
    }

    CWorldEntityMgr_ActivateNetPlayer(&slots[index].rec);
    slots[index].join_time = (f32)clocks->server_clock;
    return &slots[index].rec;
}

/* Clears and allocates the entity network synchronization scratch buffers for entry_count slots. */
void CWorldEntityMgr_AllocNetSyncBuffers(s32 entry_count)
{
    K22NetSyncBuffers *sync_bufs = (K22NetSyncBuffers *)(void *)&g_ent_state_68;
    u32 table_bytes = (u32)(entry_count << 2);

    memset(sync_bufs, 0, sizeof(*sync_bufs));
    sync_bufs->buf_a = CRenderEngine_AllocLevelMemory(table_bytes);
    sync_bufs->buf_b = CRenderEngine_AllocLevelMemory(table_bytes);
    sync_bufs->buf_e = CRenderEngine_AllocLevelMemory(K22_NET_OPS_SYNC_BUF_C_BYTES);
    sync_bufs->buf_g = CRenderEngine_AllocLevelMemory(K22_NET_OPS_SYNC_BUF_E_BYTES);
}

/* DirectSound device initialization, buffer upload, 3D listener/buffer updates, and spatial audio. */

#include "audio/audio_dsound.h"
#include <math.h>
#include <string.h>

static const K22DsGuid k_iid_idirectsound3dbuffer = {
    0x279AFA86U, 0x4981U, 0x11CEU, { 0xA5U, 0x21U, 0x00U, 0x20U, 0xAFU, 0x0BU, 0xE5U, 0x60U }
};

static const K22DsGuid k_iid_idirectsound3dlistener = {
    0x279AFA84U, 0x4981U, 0x11CEU, { 0xA5U, 0x21U, 0x00U, 0x20U, 0xAFU, 0x0BU, 0xE5U, 0x60U }
};

static f32 read_state_bits_f32(u32 state_bits)
{
    f32 result = 0.0f;

    memcpy(&result, &state_bits, sizeof(result));
    return result;
}

static s32 K22_DS_CALL ds_enum_callback(
    const K22DsGuid *guid,
    const char *description,
    const char *module_name,
    void *context)
{
    K22DsDeviceDesc *device_desc = (K22DsDeviceDesc *)context;

    (void)module_name;
    if (guid == NULL || g_aud_state_43 != 0U) {
        return TRUE;
    }

    device_desc->guid = *guid;
    g_aud_state_43 = 1U;
    if (description != NULL) {
        size_t copy_len = strlen(description);

        if (copy_len >= K22_DS_DRIVER_NAME_LEN) {
            copy_len = K22_DS_DRIVER_NAME_LEN - 1U;
        }
        memcpy(device_desc->driver_name, description, copy_len);
        device_desc->driver_name[copy_len] = '\0';
    } else {
        device_desc->driver_name[0] = '\0';
    }
    return TRUE;
}

static void sound_sample_set_volume_pan(K22SoundSample *sample, s32 vol_idx, s32 pan)
{
    const s32 *atten_table = (const s32 *)(const void *)&g_aud_state_5;
    s32 clamped_idx = vol_idx;
    s32 attenuation;

    sample->volume_index = vol_idx;
    if (clamped_idx < 0) {
        clamped_idx = 0;
    } else if (clamped_idx > K22_DS_VOL_TABLE_MAX_IDX) {
        clamped_idx = K22_DS_VOL_TABLE_MAX_IDX;
    }

    attenuation = atten_table[clamped_idx];
    sample->attenuation = attenuation;
    sample->ds_buffer->lpVtbl->SetVolume(sample->ds_buffer, attenuation);

    if (sample->ds_3d_buffer != NULL) {
        u32 mode = 0U;

        sample->ds_3d_buffer->lpVtbl->GetMode(sample->ds_3d_buffer, &mode);
        if (mode == K22_DS3DMODE_HEADRELATIVE) {
            f32 pan_x = (f32)((f64)pan * K22_DS_HEAD_REL_PAN_SCALE);

            sample->ds_3d_buffer->lpVtbl->SetPosition(
                sample->ds_3d_buffer,
                pan_x,
                0.0f,
                K22_DS_HEAD_REL_Z,
                K22_DS3D_IMMEDIATE
            );
        }
    }
}

static void sound_sample_set_loop(K22SoundSample *sample, u32 loop_flags)
{
    u32 status = 0U;

    sample->flags = (sample->flags & ~K22_SND_FLAG_MODE_MASK) | (loop_flags & K22_SND_FLAG_MODE_MASK);
    sample->ds_buffer->lpVtbl->GetStatus(sample->ds_buffer, &status);
    if ((status & K22_DSBSTATUS_PLAYING) != 0U) {
        u32 loop_bit = ((sample->flags & K22_SND_FLAG_LOOP) != 0U) ? K22_DSBPLAY_LOOPING : 0U;

        sample->ds_buffer->lpVtbl->Stop(sample->ds_buffer);
        sample->ds_buffer->lpVtbl->Play(sample->ds_buffer, 0U, 0U, loop_bit);
    }
}

static s32 sound_sample_user_data_op(K22SoundSample *sample, s32 new_val)
{
    if (new_val != -1) {
        sample->user_data = new_val;
    }
    return sample->user_data;
}

/* Releases the DirectSound primary buffer and device interfaces and clears active counts. */
void CAudioMgr_ReleaseDirectSound(void)
{
    K22IDirectSoundBuffer *primary_buf = (K22IDirectSoundBuffer *)(uintptr_t)g_aud_state_45;
    K22IDirectSound *dsound = (K22IDirectSound *)(uintptr_t)g_aud_state_44;

    g_aud_state_48 = 0U;
    g_aud_state_49 = 0U;
    g_ren_state_85 = 0U;

    if (primary_buf != NULL) {
        primary_buf->lpVtbl->Release(primary_buf);
        g_aud_state_45 = 0U;
    }
    if (dsound != NULL) {
        dsound->lpVtbl->Release(dsound);
        g_aud_state_44 = 0U;
    }

    g_aud_state_7 = 0U;
    g_aud_state_8 = 0U;
}

/* Restarts or starts playback on a sample's secondary DirectSound buffer. */
void CAudioMgr_PlayDirectSoundBuffer(K22SoundSample *sample)
{
    u32 loop_flag = ((sample->flags & K22_SND_FLAG_LOOP) != 0U) ? K22_DSBPLAY_LOOPING : 0U;
    u32 status = 0U;

    sample->ds_buffer->lpVtbl->GetStatus(sample->ds_buffer, &status);
    if ((status & K22_DSBSTATUS_PLAYING) != 0U) {
        sample->ds_buffer->lpVtbl->Stop(sample->ds_buffer);
        sample->ds_buffer->lpVtbl->SetCurrentPosition(sample->ds_buffer, 0U);
    }

    sample->ds_buffer->lpVtbl->Play(sample->ds_buffer, 0U, 0U, loop_flag);
    g_aud_state_47 += 1U;
    sample->play_timestamp = g_aud_state_47;
    sample->flags = (sample->flags & ~K22_SND_FLAG_PAUSED) | K22_SND_FLAG_PLAYING;
}

/* Computes the L1 (Manhattan) distance between a 3D world position and the listener. */
f32 CAudioMgr_ComputeManhattanDistanceToListener(const K22Vec3f *pos)
{
    f32 delta_x = (f32)fabs((f64)(pos->x - g_listener_pos.x));
    f32 delta_y = (f32)fabs((f64)(pos->y - g_listener_pos.y));
    f32 delta_z = (f32)fabs((f64)(pos->z - g_listener_pos.z));

    return delta_x + delta_z + delta_y;
}

/* Updates 3D position, velocity, and attenuation range on an active channel's DS3D buffer. */
bool CAudioMgr_SetSound3DPositionAndRange(
    s32 channel_index,
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    f32 max_distance)
{
    K22AudioChannelSlot *channels = (K22AudioChannelSlot *)(void *)&g_aud_state_35;
    K22IDirectSound3DBuffer *buf_3d;
    K22Ds3dBuffer params;
    s32 com_hr;

    if (channel_index < 0 ||
        channel_index >= (s32)g_ren_state_85 ||
        channels[channel_index].channel_handle == 0) {
        return false;
    }

    buf_3d = channels[channel_index].ds_3d_buffer;
    if (buf_3d == NULL) {
        return false;
    }

    memset(&params, 0, sizeof(params));
    params.size = (u32)sizeof(params);
    buf_3d->lpVtbl->GetAllParameters(buf_3d, &params);

    params.min_distance = max_distance * K22_DS_ATTEN_MIN_DIST_FACTOR;
    params.max_distance = max_distance;
    params.mode = K22_DS3DMODE_NORMAL;

    if (pos != NULL) {
        params.position.x = pos->x;
        params.position.y = pos->z;
        params.position.z = pos->y;
    }
    if (vel != NULL) {
        params.velocity.x = vel->x;
        params.velocity.y = vel->z;
        params.velocity.z = vel->y;
    }

    com_hr = buf_3d->lpVtbl->SetAllParameters(buf_3d, &params, K22_DS3D_IMMEDIATE);
    return com_hr == 0;
}

/* Updates the DirectSound 3D listener pose, velocity, doppler factor, and deferred commit. */
u32 CAudioMgr_UpdateDirectSound3DListener(
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    const K22Vec3f *dir)
{
    K22IDirectSound3DListener *listener = (K22IDirectSound3DListener *)(uintptr_t)g_ren_state_84;
    K22Ds3dListener params;

    if (listener == NULL) {
        return 0U;
    }

    memset(&params, 0, sizeof(params));
    params.size = (u32)sizeof(params);
    listener->lpVtbl->GetAllParameters(listener, &params);

    params.distance_factor = K22_DS_LISTENER_DIST_FACTOR;
    params.rolloff_factor = 1.0f;
    params.doppler_factor = (f32)(*g_ack_doppler_factor) / ACKNEX_FIXED_SCALE_F;

    if (pos != NULL) {
        params.position.x = pos->x;
        params.position.y = pos->z;
        params.position.z = pos->y;
    }
    if (vel != NULL) {
        params.velocity.x = vel->x;
        params.velocity.y = vel->z;
        params.velocity.z = vel->y;
    }
    if (dir != NULL) {
        f32 angle_rad = (f32)(((f64)dir->x * K22_DS_DEG_TO_RAD_PI) / K22_DS_DEG_HALF_CIRCLE);

        params.orient_front.x = sinf(angle_rad);
        params.orient_front.y = 0.0f;
        params.orient_front.z = cosf(angle_rad);
        params.orient_top.x = 0.0f;
        params.orient_top.y = 1.0f;
        params.orient_top.z = 0.0f;
    }

    listener->lpVtbl->SetAllParameters(listener, &params, K22_DS3D_DEFERRED);
    listener->lpVtbl->CommitDeferredSettings(listener);
    return 1U;
}

/* Creates a secondary DirectSound buffer, uploads PCM data, and binds 3D/sample vtable ops. */
u32 CAudioMgr_CreateAndUploadDirectSoundBuffer(K22SoundSample *sample, u32 flags)
{
    K22IDirectSound *dsound = (K22IDirectSound *)(uintptr_t)g_aud_state_44;
    void *audio_ptr1 = NULL;
    u32 audio_bytes1 = 0U;
    s32 com_hr;

    if (sample->ds_desc == NULL || sample->pcm_data == NULL) {
        return 0U;
    }

    sample->ds_desc->flags = g_aud_state_4 | flags;
    if ((sample->ds_desc->flags & K22_DSBCAPS_LOCSOFTWARE) == 0U) {
        K22DsCaps caps;

        memset(&caps, 0, sizeof(caps));
        caps.size = (u32)sizeof(caps);
        dsound->lpVtbl->GetCaps(dsound, &caps);
        if (caps.free_hw_3d_buffers < 2U) {
            sample->ds_desc->flags |= K22_DSBCAPS_LOCSOFTWARE;
        }
    }

    g_aud_state_25 = (u32)dsound->lpVtbl->CreateSoundBuffer(
        dsound,
        sample->ds_desc,
        &sample->ds_buffer,
        NULL
    );
    if (g_aud_state_25 != 0U) {
        g_aud_state_26 = 0U;
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_AUD_ERR_DSOUND_FAIL;
        return 0U;
    }

    com_hr = sample->ds_buffer->lpVtbl->Lock(
        sample->ds_buffer,
        0U,
        sample->ds_desc->buffer_bytes,
        &audio_ptr1,
        &audio_bytes1,
        NULL,
        NULL,
        0U
    );
    g_aud_state_25 = (u32)com_hr;
    if (com_hr != 0) {
        g_aud_state_25 = K22_AUD_ERR_DSOUND_FAIL;
        g_aud_state_26 = 0U;
        g_aud_state_27 = 0U;
    } else {
        memcpy(audio_ptr1, sample->pcm_data, sample->ds_desc->buffer_bytes);
        g_aud_state_25 = (u32)sample->ds_buffer->lpVtbl->Unlock(
            sample->ds_buffer,
            audio_ptr1,
            sample->ds_desc->buffer_bytes,
            NULL,
            0U
        );
        if (g_aud_state_25 == 0U) {
            g_aud_state_9 = (u32)(uintptr_t)sample->ds_buffer;
            g_aud_state_25 = (u32)sample->ds_buffer->lpVtbl->QueryInterface(
                sample->ds_buffer,
                &k_iid_idirectsound3dbuffer,
                (void **)&sample->ds_3d_buffer
            );
        }

        if (g_aud_state_25 != 0U) {
            g_aud_state_25 = K22_AUD_ERR_DSOUND_FAIL;
            g_aud_state_27 = 0U;
            g_aud_state_26 = 0U;
        } else {
            if ((sample->flags & K22_SND_FLAG_DISABLE_3D) == 0U) {
                g_aud_state_25 = (u32)sample->ds_3d_buffer->lpVtbl->SetMode(
                    sample->ds_3d_buffer,
                    K22_DS3DMODE_HEADRELATIVE,
                    K22_DS3D_IMMEDIATE
                );
                sample->ds_3d_buffer->lpVtbl->SetPosition(
                    sample->ds_3d_buffer,
                    0.0f,
                    0.0f,
                    K22_DS_HEAD_REL_Z,
                    K22_DS3D_IMMEDIATE
                );
            } else {
                g_aud_state_25 = (u32)sample->ds_3d_buffer->lpVtbl->SetMode(
                    sample->ds_3d_buffer,
                    K22_DS3DMODE_NORMAL,
                    K22_DS3D_IMMEDIATE
                );
            }

            if (g_aud_state_25 == 0U) {
                g_aud_state_48 += 1U;
                sample->flags |= K22_SND_FLAG_UPLOADED;
                sample->play = CAudioMgr_PlayDirectSoundBuffer;
                sample->stop = CAudioMgr_StopAndRewindMediaStream;
                sample->set_volume_pan = sound_sample_set_volume_pan;
                sample->set_loop = sound_sample_set_loop;
                sample->query_state = CAudioMgr_QuerySoundBufferStateFlags;
                sample->user_data_op = sound_sample_user_data_op;
                return 1U;
            }

            g_aud_state_25 = K22_AUD_ERR_DSOUND_FAIL;
            g_aud_state_27 = K22_AUD_ERR_DSOUND_FAIL;
            g_aud_state_26 = 0U;
        }
    }

    if (sample->ds_buffer != NULL) {
        sample->ds_buffer->lpVtbl->Release(sample->ds_buffer);
        sample->ds_buffer = NULL;
    }
    if (sample->ds_3d_buffer != NULL) {
        sample->ds_3d_buffer->lpVtbl->Release(sample->ds_3d_buffer);
        sample->ds_buffer = NULL;
    }
    return 0U;
}

/* Enumerates and opens the DirectSound device, primary 3D mixing buffer, and listener. */
u32 CAudioMgr_InitDirectSoundPrimaryDevice(K22Hwnd hwnd, u8 mode_flags)
{
    K22DsDeviceDesc *device_desc = (K22DsDeviceDesc *)(void *)&g_aud_state_41;
    K22IDirectSound *dsound;
    K22IDirectSoundBuffer *primary_buf;
    K22DsBufferDesc primary_desc;
    AudioDsoundK22WaveFormatEx primary_fmt;
    K22DsCaps caps;
    s32 com_hr;

    CAudioMgr_ReleaseDirectSound();
    if ((mode_flags & K22_AUD_MODE_DISABLE) != 0U || (mode_flags & K22_AUD_MODE_ENABLE_MASK) == 0U) {
        return 0U;
    }

    memset(device_desc, 0, sizeof(*device_desc));
    memcpy(device_desc->driver_name, "[Primary Sound Driver]", 23U);
    DirectSoundEnumerateA(ds_enum_callback, device_desc);

    com_hr = DirectSoundCreate(
        (g_aud_state_43 != 0U) ? &device_desc->guid : NULL,
        (void **)(void *)&g_aud_state_44,
        NULL
    );
    if (com_hr != 0) {
        dsound = (K22IDirectSound *)(uintptr_t)g_aud_state_44;
        memcpy(device_desc->driver_name, "(Primary Sound Driver)", 23U);
        g_aud_state_43 = 0U;
        if (dsound != NULL) {
            dsound->lpVtbl->Release(dsound);
        }

        com_hr = DirectSoundCreate(NULL, (void **)(void *)&g_aud_state_44, NULL);
        if (com_hr != 0) {
            CAudioMgr_ReleaseDirectSound();
            g_aud_state_26 = (u32)com_hr;
            g_aud_state_27 = 0U;
            g_aud_state_25 = K22_AUD_ERR_DSOUND_INIT;
            return K22_AUD_ERR_DSOUND_INIT;
        }
    }

    dsound = (K22IDirectSound *)(uintptr_t)g_aud_state_44;
    com_hr = dsound->lpVtbl->SetCooperativeLevel(dsound, hwnd, K22_DSSCL_PRIORITY);
    if (com_hr != 0) {
        CAudioMgr_ReleaseDirectSound();
        g_aud_state_25 = K22_AUD_ERR_DSOUND_FAIL;
        g_aud_state_26 = 0U;
        g_aud_state_27 = 0U;
        return K22_AUD_ERR_DSOUND_FAIL;
    }

    memset(&primary_desc, 0, sizeof(primary_desc));
    primary_desc.size = (u32)sizeof(primary_desc);
    primary_desc.flags = K22_DSBCAPS_PRIMARYBUFFER | K22_DSBCAPS_CTRL3D;

    com_hr = dsound->lpVtbl->CreateSoundBuffer(
        dsound,
        &primary_desc,
        (K22IDirectSoundBuffer **)(void *)&g_aud_state_45,
        NULL
    );
    if (com_hr == 0) {
        primary_buf = (K22IDirectSoundBuffer *)(uintptr_t)g_aud_state_45;
        memset(&primary_fmt, 0, sizeof(primary_fmt));
        primary_fmt.format_tag = 1U;
        primary_fmt.channels = 2U;
        primary_fmt.samples_per_sec = 22050U;
        primary_fmt.avg_bytes_per_sec = 88200U;
        primary_fmt.block_align = 4U;
        primary_fmt.bits_per_sample = 16U;

        primary_buf->lpVtbl->SetFormat(primary_buf, &primary_fmt);
        com_hr = primary_buf->lpVtbl->Play(primary_buf, 0U, 0U, K22_DSBPLAY_LOOPING);
        if (com_hr == 0) {
            memset(&caps, 0, sizeof(caps));
            caps.size = (u32)sizeof(caps);
            dsound->lpVtbl->GetCaps(dsound, &caps);

            g_aud_state_50 = caps.free_hw_3d_buffers;
            g_aud_state_49 = caps.max_hw_mixing_all_buffers;
            if ((s32)caps.max_hw_mixing_all_buffers > K22_DS_MAX_HW_CHANNELS) {
                g_ren_state_85 = (u32)K22_DS_MAX_HW_CHANNELS;
            } else {
                g_ren_state_85 = caps.max_hw_mixing_all_buffers;
                if (caps.max_hw_mixing_all_buffers == 0U) {
                    g_aud_state_4 |= K22_DSBCAPS_LOCSOFTWARE;
                    g_ren_state_85 = (u32)K22_DS_MAX_HW_CHANNELS;
                }
            }

            com_hr = primary_buf->lpVtbl->QueryInterface(
                primary_buf,
                &k_iid_idirectsound3dlistener,
                (void **)(void *)&g_ren_state_84
            );
            if (com_hr == 0) {
                g_aud_state_7 = g_aud_state_44;
                g_aud_state_8 = g_aud_state_45;
                Acknex_DiagImpl("\nDSOUND device opened");
                return 0U;
            }
        }
    }

    CAudioMgr_ReleaseDirectSound();
    g_aud_state_26 = 0U;
    g_aud_state_27 = 0U;
    g_aud_state_25 = K22_AUD_ERR_DSOUND_INIT;
    return K22_AUD_ERR_DSOUND_INIT;
}

/* Computes an entity sound slot's instantaneous velocity and updates its 3D channel. */
void CAudioMgr_UpdateEntitySoundSpatialization(K22EntitySoundSlotView *slot)
{
    K22RenderEntityAudioInfo *info = slot->entity_info;
    K22Vec3f velocity;
    f32 delta_time = info->curr_time - info->prev_time;
    s32 channel_handle;
    u32 loop_flag;

    if ((f64)delta_time <= K22_DS_VEL_DT_MIN) {
        velocity.x = read_state_bits_f32(g_bsp_state_17);
        velocity.y = read_state_bits_f32(g_bsp_state_18);
        velocity.z = read_state_bits_f32(g_bsp_state_19);
    } else {
        K22Vec3f delta_pos;

        delta_pos.x = info->curr_pos.x - info->prev_pos.x;
        delta_pos.y = info->curr_pos.y - info->prev_pos.y;
        delta_pos.z = info->curr_pos.z - info->prev_pos.z;
        CMath_VecScale(&delta_pos, &velocity, (f32)(1.0 / (f64)delta_time));
    }

    channel_handle = slot->channel_handle;
    loop_flag = (channel_handle < 0) ? 1U : 0U;
    CAudioMgr_PlayOrUpdateSoundChannel(
        slot->sound,
        channel_handle,
        (var)(slot->volume * ACKNEX_FIXED_SCALE_F),
        &info->world_pos,
        &velocity,
        (f32)((f64)slot->max_distance * K22_DS_RANGE_SCALE),
        loop_flag
    );
}

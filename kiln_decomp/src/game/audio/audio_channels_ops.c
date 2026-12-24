/* DirectSound channel allocation, voice stealing, sample loading, 3D entity channels, and subsystem lifecycle. */

#include "audio/audio_channels_ops.h"

#include <string.h>

#ifdef _WIN32
#define k22_strcasecmp _stricmp
#else
#include <strings.h>
#define k22_strcasecmp strcasecmp
#endif

static void ops_voice_noop(K22SoundVoice *voice)
{
    (void)voice;
}

static void ops_voice_noop_vol_pan(K22SoundVoice *voice, s32 volume, s32 pan)
{
    (void)voice;
    (void)volume;
    (void)pan;
}

static s32 ops_voice_get_or_set_handle(K22SoundVoice *voice, s32 handle)
{
    if (handle != -1) {
        voice->owner_handle = handle;
    }
    return voice->owner_handle;
}

static void ops_voice_update_flags(K22SoundVoice *voice, u32 flags)
{
    u32 diff = (voice->flags ^ flags) & K22_AUDIO_FLAG_SUB_MASK;
    voice->flags ^= diff;
}

static u32 ops_voice_query_flags(K22SoundVoice *voice, u32 mask)
{
    return voice->flags & mask;
}

static const K22SoundVoice *get_sentinel_sound_voice(void)
{
    return (const K22SoundVoice *)(&g_video_free_mem_kb + 1);
}

static s32 scale_fixed_volume(s32 volume, s32 min_clamp)
{
    s32 master_vol = *(const s32 *)(uintptr_t)g_aud_state_10;
    s64 prod = (s64)volume * (s64)master_vol;
    s32 scaled = (s32)((u32)(prod >> 10) + (u32)((prod >> 9) & 1)) >> 17;

    if (scaled < min_clamp) {
        return min_clamp;
    }
    if (scaled > K22_SOUND_VOL_MAX) {
        return K22_SOUND_VOL_MAX;
    }
    return scaled;
}

/* Returns the active channel index if handle is currently playing, or -1 otherwise. */
s32 CAudioMgr_IsSoundChannelPlaying(s32 handle)
{
    K22SoundVoice *channels = (K22SoundVoice *)(uintptr_t)&g_aud_state_35;
    s32 channel_idx = CAudioMgr_FindSoundChannelIndex(handle);
    u32 ds_status = 0U;

    if (channel_idx < 0) {
        return -1;
    }

    channels[channel_idx].ds_buffer->lpVtbl->GetStatus(
        channels[channel_idx].ds_buffer, &ds_status);
    return ((ds_status & K22_DSB_STATUS_PLAYING) != 0U) ? channel_idx : -1;
}

/* Releases sample buffers on a voice slot and resets its callbacks to no-op defaults. */
void CAudioMgr_ResetSoundChannelSlot(K22SoundVoice *voice)
{
    u32 preserved_type = voice->flags & K22_AUDIO_FLAG_TYPE_MASK;

    Acknex_StrForNumImpl(voice->ds_buffer_desc);
    voice->ds_buffer_desc = NULL;
    Acknex_StrForNumImpl(voice->wave_format);
    voice->wave_format = NULL;
    Acknex_StrForNumImpl(voice->pcm_data);
    voice->pcm_data = NULL;

    memset(voice, 0, sizeof(K22SoundVoice));
    voice->flags = preserved_type | K22_SOUND_SAMPLE_SLOT_INIT;
    voice->play_fn = ops_voice_noop;
    voice->stop_fn = ops_voice_noop;
    voice->fn_08 = ops_voice_noop;
    voice->set_vol_pan_fn = ops_voice_noop_vol_pan;
    voice->update_flags_fn = ops_voice_update_flags;
    voice->query_flags_fn = ops_voice_query_flags;
    voice->get_or_set_handle_fn = ops_voice_get_or_set_handle;
}

/* Allocates or steals a DirectSound channel slot for sample and starts playback. */
s32 CAudioMgr_PlaySoundOnAvailableDSoundChannel(
    K22SoundVoice *sample,
    s32 handle,
    s32 volume,
    s32 pan,
    u32 flags)
{
    K22SoundVoice *channels = (K22SoundVoice *)(uintptr_t)&g_aud_state_35;
    s32 channel_count = (s32)g_ren_state_85;
    s32 chosen_idx = -1;
    s32 oldest_loop_idx = -1;
    u32 oldest_nonloop_time = 0xFFFFFFFFU;
    u32 oldest_loop_time = 0xFFFFFFFFU;
    s32 idx;

    if (sample == NULL || (s32)sample->flags >= 0 || handle == 0 || channel_count <= 0) {
        return -1;
    }

    for (idx = 0; idx < channel_count; ++idx) {
        s32 cur_handle = channels[idx].owner_handle;

        if (cur_handle == 0 || (cur_handle != 1 && cur_handle == handle)) {
            chosen_idx = idx;
            break;
        }
        if ((channels[idx].flags & K22_AUDIO_FLAG_LOOPING) == 0U) {
            u32 ds_status = 0U;

            channels[idx].ds_buffer->lpVtbl->GetStatus(channels[idx].ds_buffer, &ds_status);
            if ((ds_status & K22_DSB_STATUS_PLAYING) == 0U) {
                channels[idx].owner_handle = 0;
                chosen_idx = idx;
                break;
            }
            if (channels[idx].play_timestamp < oldest_nonloop_time) {
                oldest_nonloop_time = channels[idx].play_timestamp;
                chosen_idx = idx;
            }
        } else if (channels[idx].play_timestamp < oldest_loop_time) {
            oldest_loop_time = channels[idx].play_timestamp;
            oldest_loop_idx = idx;
        }
    }

    if (chosen_idx == -1) {
        chosen_idx = oldest_loop_idx;
        if (chosen_idx == -1) {
            return -1;
        }
    }

    {
        K22SoundVoice *channel = &channels[chosen_idx];
        u32 want_3d = ((flags & K22_SOUND_3D_FLAG) != 0U) ? K22_AUDIO_FLAG_3D : 0U;
        u32 want_loop = flags & K22_SOUND_LOOPING_FLAG;

        if (channel->next_or_source == sample &&
            ((channel->flags ^ want_3d) & K22_AUDIO_FLAG_3D) == 0U) {
            channel->stop_fn(channel);
            if (want_loop != 0U) {
                channel->flags |= K22_AUDIO_FLAG_LOOPING;
            } else {
                channel->flags &= ~K22_AUDIO_FLAG_LOOPING;
            }
            channel->owner_handle = handle;
        } else {
            if (channel->owner_handle != 0 || channel->ds_buffer != NULL) {
                CAudioMgr_ReleaseMeshBuffers(channel);
            }
            memcpy(channel, sample, sizeof(K22SoundVoice));
            channel->owner_handle = 0;
            channel->next_or_source = NULL;
            channel->flags &= ~K22_AUDIO_FLAG_MODE_MASK;
            if (want_loop != 0U) {
                channel->flags |= K22_AUDIO_FLAG_LOOPING;
            }
            if (want_3d != 0U) {
                channel->flags |= K22_AUDIO_FLAG_3D;
            }
            if (CAudioMgr_CreateAndUploadDirectSoundBuffer(channel, 0U) == 0) {
                return -1;
            }
            channel->owner_handle = handle;
            channel->next_or_source = sample;
        }

        channel->set_vol_pan_fn(channel, volume, pan);
        channel->play_fn(channel);
        g_aud_state_51 = (u32)chosen_idx;
        return chosen_idx;
    }
}

/* Returns ACK_VAR_FROM_INT(1) when handle is playing, or 0 otherwise. */
u32 CAudioMgr_SndPlayingImpl(s32 handle)
{
    return (CAudioMgr_IsSoundChannelPlaying(handle) < 0) ? 0U : K22_SOUND_PLAYING_VAR;
}

/* Stops active channels using sample and resets its DirectSound buffer dispatch state. */
void CAudioMgr_StopAndReleaseSoundSample(K22SoundVoice *sample)
{
    if (sample != get_sentinel_sound_voice()) {
        CAudioMgr_ReleaseMeshBuffersForOwner(sample);
        CAudioMgr_ResetMeshBufferDispatch(sample);
    }
}

/* Allocates and initializes a new 0x48-byte K22SoundVoice sample slot. */
K22SoundVoice *CAudioMgr_AllocateSoundChannelInstance(void)
{
    K22SoundVoice *voice = (K22SoundVoice *)Acknex_AllocZeroMemory((u32)sizeof(K22SoundVoice));

    if (voice != NULL) {
        voice->flags = K22_SOUND_SAMPLE_SLOT_INIT;
        CAudioMgr_ResetSoundChannelSlot(voice);
    }
    return voice;
}

/* Releases DirectSound buffers for a valid, loaded sample slot. */
void CAudioMgr_ReleaseLoadedSoundSampleIfValid(K22SoundVoice *sample)
{
    if (sample != NULL &&
        (s32)sample->flags < 0 &&
        sample != get_sentinel_sound_voice()) {
        CAudioMgr_ReleaseMeshBuffersForOwner(sample);
        CAudioMgr_ResetMeshBufferDispatch(sample);
    }
}

/* Tears down DirectInput, DirectSound, CD audio, and audio mixer subsystems. */
u32 CAudioMgr_ShutdownAudioAndInputSubsystems(void)
{
    Acknex_CloseActiveSession();
    if ((g_aud_state_28 & K22_SUBSYS_DINPUT_ACTIVE) != 0U) {
        CAcknexApp_ShutdownDirectInputDevice();
        g_aud_state_28 &= ~K22_SUBSYS_DINPUT_ACTIVE;
    }
    if ((g_aud_state_28 & K22_SUBSYS_DSOUND_ACTIVE) != 0U) {
        CAudioMgr_ReleaseDirectSound();
        g_aud_state_28 &= ~K22_SUBSYS_DSOUND_ACTIVE;
    }
    if ((g_aud_state_28 & K22_SUBSYS_CDAUDIO_ACTIVE) != 0U) {
        CAudioMgr_CloseCdAudioDevice();
        g_aud_state_28 &= ~K22_SUBSYS_CDAUDIO_ACTIVE;
    }
    if ((g_aud_state_28 & K22_SUBSYS_MIXER_ACTIVE) != 0U) {
        CAudioMgr_CloseAudioMixer();
        g_aud_state_28 &= ~K22_SUBSYS_MIXER_ACTIVE;
    }
    return 0U;
}

/* Frees all buffers, wave format, PCM payload, list linkage, and memory for sample. */
u32 CAudioMgr_FreeSoundResource(K22SoundVoice *sample)
{
    if (sample != NULL && sample != get_sentinel_sound_voice()) {
        if (sample->ds_buffer != NULL) {
            CAudioMgr_ReleaseMeshBuffersForOwner(sample);
            CAudioMgr_ResetMeshBufferDispatch(sample);
        }
        Acknex_StrForNumImpl(sample->ds_buffer_desc);
        sample->ds_buffer_desc = NULL;
        Acknex_StrForNumImpl(sample->wave_format);
        sample->wave_format = NULL;
        Acknex_StrForNumImpl(sample->pcm_data);
        sample->pcm_data = NULL;
        CAudioMgr_RemoveTrackedResourceNode(sample);
        Acknex_StrForNumImpl(sample);
    }
    return 0U;
}

/* Uploads a lazy sound voice to DirectSound, stealing the oldest uploaded sample on failure. */
void CAudioMgr_AllocateSoundVoiceWithStealing(K22SoundVoice *voice)
{
    K22SoundVoice *tracked = (K22SoundVoice *)(uintptr_t)g_aud_state_46;
    K22SoundVoice *oldest = NULL;

    if ((voice->flags & K22_AUDIO_FLAG_CAN_STEAL) == 0U) {
        return;
    }

    if (CAudioMgr_CreateAndUploadDirectSoundBuffer(voice, K22_SOUND_STEAL_ALLOC_FLAGS) == 0) {
        while (tracked != NULL) {
            K22SoundVoice *next_tracked = tracked->next_or_source;

            if ((tracked->flags & K22_AUDIO_FLAG_UPLOADED) != 0U &&
                (oldest == NULL || tracked->play_timestamp < oldest->play_timestamp)) {
                oldest = tracked;
            }
            tracked = next_tracked;
        }
        if (oldest == NULL) {
            return;
        }
        CAudioMgr_ResetMeshBufferDispatch(oldest);
        if (CAudioMgr_CreateAndUploadDirectSoundBuffer(voice, K22_SOUND_STEAL_ALLOC_FLAGS) == 0) {
            return;
        }
    }

    voice->play_fn(voice);
}

/* Plays or updates a 3D spatialized sound channel and applies listener-relative coordinates. */
s32 CAudioMgr_PlayOrUpdateSoundChannel(
    AcknexTypesSOUND *sound,
    s32 channel_handle,
    var volume,
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    f32 max_distance,
    u32 sound_flags)
{
    K22SoundVoice *slot = NULL;
    s32 channel_idx = 0;
    s32 vol_scaled;

    if (g_aud_state_1 == 0U || g_ren_state_84 == 0U) {
        return 0;
    }
    if (sound == NULL) {
        CAudioMgr_StopSoundImpl(channel_handle);
        return 0;
    }

    if (channel_handle != 0) {
        channel_idx = CAudioMgr_GetSoundChannelSlotEntry(channel_handle, &slot);
    }

    vol_scaled = scale_fixed_volume(volume, 0);
    if (slot == NULL || sound_flags == 0U) {
        channel_idx = CAudioMgr_PlaySoundOnAvailableDSoundChannel(
            (K22SoundVoice *)sound->buffer,
            channel_handle,
            vol_scaled,
            0,
            sound_flags | K22_SOUND_3D_FLAG
        );
    }
    CAudioMgr_SetSound3DPositionAndRange(channel_idx, pos, vel, max_distance);
    return channel_idx + 1;
}

/* Starts or updates a 2D one-shot or looping sound channel and optionally tracks it. */
s32 CAudioMgr_PlaySoundOrPlayLoop(AcknexTypesSOUND *sound, s32 volume, s32 handle, s32 pan, u32 flags)
{
    K22SoundVoice *slot = NULL;
    s32 channel_idx = -1;
    s32 vol_scaled;
    s32 pan_scaled;
    u32 is_loop;

    if (g_aud_state_1 == 0U) {
        return -1;
    }

    vol_scaled = scale_fixed_volume(volume, 0);
    pan_scaled = (pan / 100) >> 4;
    if (pan_scaled < -K22_SOUND_PAN_MAX) {
        pan_scaled = -K22_SOUND_PAN_MAX;
    } else if (pan_scaled > K22_SOUND_PAN_MAX) {
        pan_scaled = K22_SOUND_PAN_MAX;
    }

    is_loop = flags & K22_SOUND_LOOPING_FLAG;
    if (is_loop != 0U) {
        channel_idx = CAudioMgr_GetSoundChannelSlotEntry(handle, &slot);
    }

    if (is_loop != 0U && slot != NULL) {
        if (sound == NULL || volume == 0) {
            CAudioMgr_StopSoundImpl(handle);
            return -1;
        }
        slot->set_vol_pan_fn(slot, vol_scaled, pan_scaled);
        return channel_idx;
    }

    if (sound == NULL || vol_scaled == 0) {
        CAudioMgr_StopSoundImpl(handle);
        return -1;
    }

    if (is_loop == 0U) {
        channel_idx = CAudioMgr_PlaySoundOnAvailableDSoundChannel(
            (K22SoundVoice *)sound->buffer, handle, vol_scaled, pan_scaled, 0U);
    } else if (slot != NULL) {
        slot->set_vol_pan_fn(slot, vol_scaled, pan_scaled);
    } else {
        channel_idx = CAudioMgr_PlaySoundOnAvailableDSoundChannel(
            (K22SoundVoice *)sound->buffer, handle, vol_scaled, pan_scaled, K22_SOUND_LOOPING_FLAG);
    }

    if ((flags & K22_SOUND_TRACK_FLAG) != 0U) {
        AcknexTypesSOUND **tracked_sounds = (AcknexTypesSOUND **)(uintptr_t)&g_aud_state_12;
        s32 *tracked_handles = (s32 *)(uintptr_t)&g_aud_state_11;
        s32 slot_idx;

        for (slot_idx = 0; slot_idx < K22_SOUND_TRACK_SLOTS; ++slot_idx) {
            if (tracked_sounds[slot_idx] == NULL) {
                tracked_sounds[slot_idx] = sound;
                tracked_handles[slot_idx] = handle;
                break;
            }
        }
        if (slot_idx == K22_SOUND_TRACK_SLOTS) {
            Acknex_ErrorDispatch_Error(K22_SOUND_ERR_MAX_TRACKED, NULL, 0);
        }
    }

    return channel_idx + 1;
}

/* Validates a sound voice handle, freeing loaded resources if flagged and returning NULL when invalid. */
K22SoundVoice *CAudioMgr_ValidateAndResolveSoundHandle(K22SoundVoice *sample)
{
    if (sample == NULL || sample == get_sentinel_sound_voice()) {
        return NULL;
    }
    if ((s32)sample->flags < 0) {
        return (K22SoundVoice *)(uintptr_t)CAudioMgr_FreeSoundResource(sample);
    }
    return sample;
}

/* Updates active 3D entity-attached sound slots each frame, culling out-of-range one-shots. */
void CAudioMgr_UpdateSoundChannels(void)
{
    K22EntitySoundSlot *slots = (K22EntitySoundSlot *)(uintptr_t)&g_ent_state_43;
    s32 idx;

    for (idx = 0; idx < K22_ENTITY_SOUND_SLOT_COUNT; ++idx) {
        if (slots[idx].sound_obj == 0U) {
            continue;
        }

        if (slots[idx].channel_handle > 0) {
            const K22VmEntityRenderSlot *rslot =
                (const K22VmEntityRenderSlot *)slots[idx].entity_render_slot;
            f32 dist = CAudioMgr_ComputeManhattanDistanceToListener(&rslot->world_pos_f);

            if (dist > slots[idx].max_distance) {
                CAudioMgr_PlayOrUpdateSoundChannel(
                    NULL, slots[idx].channel_handle, 0, NULL, NULL, 0.0f, 0U);
                slots[idx].sound_obj = 0U;
                continue;
            }
        }

        if (CAudioMgr_SndPlayingImpl(slots[idx].channel_handle) == 0U) {
            slots[idx].sound_obj = 0U;
        } else if (slots[idx].channel_handle < 0) {
            CAudioMgr_UpdateEntitySoundSpatialization(&slots[idx]);
        }
    }
}

/* Assigns an entity sound slot (stealing the farthest slot if full) and updates spatialization. */
void CAudioMgr_PlayEntitySoundChannel(
    void *entity_render_slot,
    AcknexTypesSOUND *sound,
    f32 volume_or_range,
    s32 channel_handle)
{
    K22EntitySoundSlot *slots = (K22EntitySoundSlot *)(uintptr_t)&g_ent_state_43;
    const K22VmEntityRenderSlot *rslot = (const K22VmEntityRenderSlot *)entity_render_slot;
    f32 max_distance;
    f32 listener_dist;
    f32 worst_dist;
    K22EntitySoundSlot *chosen_slot = NULL;
    s32 idx;

    if (entity_render_slot == NULL) {
        return;
    }

    max_distance = volume_or_range * K22_ENTITY_SOUND_MAX_DIST_MUL;
    listener_dist = CAudioMgr_ComputeManhattanDistanceToListener(&rslot->world_pos_f);
    if (channel_handle > 0 && listener_dist > max_distance) {
        return;
    }

    worst_dist = listener_dist;
    for (idx = 0; idx < K22_ENTITY_SOUND_SLOT_COUNT; ++idx) {
        if (slots[idx].sound_obj == 0U) {
            chosen_slot = &slots[idx];
            break;
        }
        {
            const K22VmEntityRenderSlot *slot_rslot =
                (const K22VmEntityRenderSlot *)slots[idx].entity_render_slot;
            f32 slot_dist = CAudioMgr_ComputeManhattanDistanceToListener(&slot_rslot->world_pos_f);

            if (slot_dist >= worst_dist) {
                chosen_slot = &slots[idx];
                worst_dist = slot_dist;
            }
        }
    }

    if (chosen_slot == NULL) {
        return;
    }

    if (chosen_slot->sound_obj != 0U) {
        CAudioMgr_PlayOrUpdateSoundChannel(NULL, chosen_slot->channel_handle, 0, NULL, NULL, 0.0f, 0U);
    }

    chosen_slot->sound_obj = (u32)(uintptr_t)sound;
    chosen_slot->entity_render_slot = entity_render_slot;
    chosen_slot->max_distance = max_distance;
    chosen_slot->volume = (volume_or_range >= K22_ENTITY_SOUND_MAX_VOL)
                              ? K22_ENTITY_SOUND_MAX_VOL
                              : volume_or_range;
    chosen_slot->channel_handle = channel_handle;
    CAudioMgr_UpdateEntitySoundSpatialization(chosen_slot);
}

/* Initializes the audio mixer, CD audio, DirectSound primary device, and DirectInput. */
u32 CAudioMgr_InitAudioAndInputSubsystems(u32 app_instance, u32 window_handle)
{
    (void)app_instance;

    if (g_render_freeze_flag == 1) {
        return 0U;
    }

    if (g_aud_state_1 != 0U) {
        if (CAudioMgr_OpenAudioMixer() == 0) {
            g_aud_state_28 |= K22_SUBSYS_MIXER_ACTIVE;
        } else {
            g_aud_state_28 &= ~K22_SUBSYS_MIXER_ACTIVE;
            Acknex_FatalErrorAbort(g_aud_state_25, g_aud_state_26, g_aud_state_27);
        }

        if (CAudioMgr_OpenCdAudioDevice(window_handle) == 0) {
            g_aud_state_28 |= K22_SUBSYS_CDAUDIO_ACTIVE;
        } else {
            g_aud_state_28 &= ~K22_SUBSYS_CDAUDIO_ACTIVE;
            Acknex_FatalErrorAbort(g_aud_state_25, g_aud_state_26, g_aud_state_27);
        }

        if (CAudioMgr_InitDirectSoundPrimaryDevice(window_handle, K22_DSOUND_DEFAULT_CHANNELS) == 0) {
            g_aud_state_28 |= K22_SUBSYS_DSOUND_ACTIVE;
        } else {
            g_aud_state_28 &= ~K22_SUBSYS_DSOUND_ACTIVE;
            Acknex_FatalErrorAbort(g_aud_state_25, g_aud_state_26, g_aud_state_27);
        }
    }

    if (CAcknexApp_InitDirectInput(g_aud_state_53) != 0) {
        g_aud_state_28 &= ~K22_SUBSYS_DINPUT_ACTIVE;
        Acknex_FatalErrorAbort(g_aud_state_25, g_aud_state_26, g_aud_state_27);
        return 0U;
    }

    g_aud_state_28 |= K22_SUBSYS_DINPUT_ACTIVE;
    return 0U;
}

/* Registers or updates a SOUND asset and decodes its WAV/OGG file payload. */
s32 CAudioMgr_CreateAndLoadSoundAsset(const char *filename, const char *symbol_name)
{
    AcknexTypesSOUND *sound = NULL;
    u32 file_size = 0U;
    u8 *file_data;
    const char *ext;

    if (symbol_name != NULL) {
        K22SymbolEntry *sym;

        if (Acknex_RegisterSymbol(symbol_name, K22_SOUND_SYM_TYPE, NULL, 0) == -2) {
            return -2;
        }
        sym = (K22SymbolEntry *)(uintptr_t)g_ren_state_48;
        if (sym == NULL) {
            return -1;
        }
        sound = (AcknexTypesSOUND *)sym->obj_ptr;
        if (sound != NULL && sound->buffer != NULL) {
            CAudioMgr_ReleaseLoadedSoundSampleIfValid((K22SoundVoice *)sound->buffer);
            CAudioMgr_ValidateAndResolveSoundHandle((K22SoundVoice *)sound->buffer);
            sound->buffer = NULL;
        }
    }

    if (sound == NULL) {
        AcknexTypesSOUND *list_head = (AcknexTypesSOUND *)(uintptr_t)g_ent_state_25;

        sound = (AcknexTypesSOUND *)Acknex_AllocZeroMemory((u32)sizeof(AcknexTypesSOUND));
        if (sound == NULL) {
            return -2;
        }
        sound->link.index = (list_head == NULL)
                                ? K22_SOUND_HANDLE_BASE
                                : (list_head->link.index + 1);
        sound->link.next = &list_head->link;
        g_ent_state_25 = (u32)(uintptr_t)sound;

        if (symbol_name != NULL) {
            K22SymbolEntry *sym = (K22SymbolEntry *)(uintptr_t)g_ren_state_48;

            sym->obj_ptr = sound;
            sound->link.name = sym->name;
            if (k22_strcasecmp(sound->link.name, "BEEP_SOUND") == 0) {
                g_aud_state_15 = (u32)(uintptr_t)sound;
            }
        }
    }

    g_aud_state_13 = (u32)(uintptr_t)sound;
    sound->buffer = NULL;
    if (g_aud_state_1 == 0U || (g_ren_state_57 & K22_AUDIO_SILENT_FLAG) != 0U) {
        return 0;
    }

    file_data = Acknex_Thunk_FileLoadImpl(filename, &file_size);
    ext = Acknex_Thunk_strrchr(filename);
    if (file_data == NULL) {
        if ((g_ren_state_86 & K22_AUDIO_SUPPRESS_WARN_FLAG) == 0U &&
            *(const s32 *)(uintptr_t)g_ack_warn_level > 0) {
            CScriptCompiler_ReportScriptError(
                "Sound/Music", symbol_name, filename, "not found", "218");
        }
        return -1;
    }

    sound->length = (s32)file_size;
    if (k22_strcasecmp(ext, (const char *)&g_aud_state_2) == 0) {
        K22SoundVoice *voice = CAudioMgr_AllocateSoundChannelInstance();

        sound->buffer = (u8 *)voice;
        if (CAudioMgr_LoadRiffWaveBufferToSoundSample(voice, file_data, sound->length, 0) == 0) {
            sound->type = K22_SOUND_WAV_TYPE;
            if (file_size != 0U) {
                Acknex_StrForNumImpl(file_data);
            }
            return 0;
        }
    } else if (k22_strcasecmp(ext, "ogg") == 0) {
        K22SoundVoice *voice = CAudioMgr_AllocateSoundChannelInstance();

        sound->buffer = (u8 *)voice;
        if (CAudioMgr_DecodeOggVorbisBufferToSoundSample(voice, file_data, sound->length, 0) == 0) {
            sound->type = K22_SOUND_OGG_TYPE;
            if (file_size != 0U) {
                Acknex_StrForNumImpl(file_data);
            }
            return 0;
        }
    } else {
        if (file_size != 0U) {
            Acknex_StrForNumImpl(file_data);
        }
        CScriptCompiler_ReportScriptError(
            "Wrong typ", symbol_name, filename, "not supported", "220");
        return -1;
    }

    if (file_size != 0U) {
        Acknex_StrForNumImpl(file_data);
    }
    CAudioMgr_FreeSoundResource((K22SoundVoice *)sound->buffer);
    sound->buffer = NULL;
    return 0;
}

/* Starts a 3D entity-attached one-shot or looping sound and replicates it to network clients. */
s32 CAudioMgr_EntPlayloopOrEntPlaysound(
    AcknexTypesENTITY *entity,
    AcknexTypesSOUND *sound,
    var volume_or_range,
    s32 loop_flag)
{
    s32 handle;

    if (entity == NULL || sound == NULL) {
        return -1;
    }

    handle = (s32)g_aud_state_6;
    g_aud_state_6 += 1U;
    if (loop_flag != 0) {
        handle = -handle;
    }

    if (g_render_freeze_flag != 1) {
        K22VmEntity *ext = (K22VmEntity *)entity;

        CCScriptVM_UpdateEntitySpatialTransform(entity);
        CAudioMgr_PlayEntitySoundChannel(
            &ext->render_slot,
            sound,
            (f32)volume_or_range / ACKNEX_FIXED_SCALE_F,
            handle
        );
    }

    if ((g_render_freeze_flag & 1) != 0 &&
        ((u32)entity->link.index & K22_ENTITY_LOCAL_TYPE_MASK) == K22_ENTITY_LOCAL_TYPE_TAG &&
        (entity->smask & K22_ENTITY_NOSEND_SOUND_MASK) == 0) {
        u32 ent_id = (u32)entity->link.index & K22_HANDLE_INDEX_MASK;
        u32 snd_id = Acknex_MaskObjectHandleId(sound);

        CWorldEntityMgr_CheckFlushClientBuffer(0U, 0U);
        CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_ENTITY_NET_EVENT_SOUND);
        CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, (s32)ent_id);
        CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, (s32)snd_id);
        CWorldEntityMgr_WriteQuantizedNetByte(
            &g_world_entity_mgr, volume_or_range, K22_ENTITY_SOUND_NET_RANGE_MAX);
        CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, handle);
    }

    return handle;
}

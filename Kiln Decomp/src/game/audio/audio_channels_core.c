/* Core DirectSound channel lookup, state control, buffer release, and memory-stream callbacks. */

#include "audio/audio_channels_core.h"

#include <stdlib.h>
#include <string.h>

static K22SoundVoice *s_cached_channel_slot = NULL;

static void audio_voice_noop(K22SoundVoice *voice)
{
    (void)voice;
}

static void audio_voice_noop_vol_pan(K22SoundVoice *voice, s32 volume, s32 pan)
{
    (void)voice;
    (void)volume;
    (void)pan;
}

static s32 audio_voice_get_or_set_handle(K22SoundVoice *voice, s32 handle)
{
    if (handle != -1) {
        voice->owner_handle = handle;
    }
    return voice->owner_handle;
}

static void audio_voice_update_flags(K22SoundVoice *voice, u32 flags)
{
    u32 diff = (voice->flags ^ flags) & K22_AUDIO_FLAG_SUB_MASK;
    voice->flags ^= diff;
}

static u32 audio_voice_query_flags(K22SoundVoice *voice, u32 mask)
{
    return voice->flags & mask;
}

/* Returns the DirectSound initialization capability code when the audio device is active. */
u32 CAudioMgr_GetClientRenderTargetCapabilityCode(void)
{
    return (g_aud_state_44 != 0U) ? K22_AUDIO_CAP_DSOUND_OK : 0U;
}

/* Stops and rewinds a DirectSound voice buffer and clears its low-byte state flags. */
void CAudioMgr_StopAndRewindMediaStream(K22SoundVoice *voice)
{
    voice->ds_buffer->lpVtbl->Stop(voice->ds_buffer);
    voice->ds_buffer->lpVtbl->SetCurrentPosition(voice->ds_buffer, 0U);
    voice->flags &= ~K22_AUDIO_FLAG_LOWBYTE_MASK;
}

/* Byte-scans a memory buffer up to byte_limit bytes for a 32-bit RIFF chunk tag. */
u32 *CAudioMgr_FindDwordPatternInBuffer(const void *buffer, u32 pattern, u32 byte_limit)
{
    const u8 *cursor = (const u8 *)buffer;
    u32 offset;

    for (offset = 0U; offset < byte_limit; ++offset) {
        u32 dword_val = 0U;

        memcpy(&dword_val, cursor, sizeof(dword_val));
        if (dword_val == pattern) {
            return (u32 *)(uintptr_t)cursor;
        }
        cursor += 1;
    }
    return NULL;
}

/* Refreshes a sound voice's playing state from DirectSound and returns masked flags. */
u32 CAudioMgr_QuerySoundBufferStateFlags(K22SoundVoice *voice, u32 mask)
{
    if ((voice->flags & K22_AUDIO_FLAG_PAUSED) == 0U &&
        (voice->flags & K22_AUDIO_FLAG_PLAYING) != 0U) {
        u32 ds_status = 0U;

        voice->ds_buffer->lpVtbl->GetStatus(voice->ds_buffer, &ds_status);
        if ((ds_status & K22_DSB_STATUS_PLAYING) == 0U) {
            voice->flags &= ~K22_AUDIO_FLAG_PLAYING;
        }
    }
    return voice->flags & mask;
}

/* Prepends a loaded sound sample voice to the tracked audio resource list if not already present. */
void CAudioMgr_InsertTrackedResourceNode(K22SoundVoice *voice)
{
    K22SoundVoice *head = (K22SoundVoice *)(uintptr_t)g_aud_state_46;
    K22SoundVoice *cursor;

    if (head == NULL) {
        g_aud_state_46 = (u32)(uintptr_t)voice;
        voice->next_or_source = NULL;
        return;
    }

    for (cursor = head; cursor != NULL; cursor = cursor->next_or_source) {
        if (cursor == voice) {
            return;
        }
    }

    voice->next_or_source = head;
    g_aud_state_46 = (u32)(uintptr_t)voice;
}

/* Unlinks a sound sample voice from the tracked audio resource list. */
void CAudioMgr_RemoveTrackedResourceNode(K22SoundVoice *voice)
{
    K22SoundVoice *head = (K22SoundVoice *)(uintptr_t)g_aud_state_46;
    K22SoundVoice *cursor;

    if (head == NULL) {
        return;
    }
    if (head == voice) {
        g_aud_state_46 = (u32)(uintptr_t)head->next_or_source;
        return;
    }

    cursor = head;
    while (cursor->next_or_source != voice) {
        K22SoundVoice *next_node = cursor->next_or_source;

        if (next_node == NULL) {
            return;
        }
        cursor = next_node;
    }
    {
        K22SoundVoice *removed_node = cursor->next_or_source;
        cursor->next_or_source = removed_node->next_or_source;
    }
}

/* Stops an active channel slot by index and clears its owner handle. */
u32 CAudioMgr_StopSoundChannel(s32 channel_idx)
{
    K22SoundVoice *channels = (K22SoundVoice *)(uintptr_t)&g_aud_state_35;

    if (channel_idx < 0 || channel_idx >= (s32)g_ren_state_85) {
        return 0U;
    }
    if (channels[channel_idx].owner_handle == 0) {
        return 0U;
    }

    channels[channel_idx].stop_fn(&channels[channel_idx]);
    channels[channel_idx].owner_handle = 0;
    return 1U;
}

/* Stops and releases DirectSound primary/3D buffers attached to a voice slot. */
void CAudioMgr_ReleaseMeshBuffers(K22SoundVoice *voice)
{
    if (voice->ds_buffer == NULL) {
        return;
    }

    if ((voice->flags & K22_AUDIO_FLAG_PLAYING) != 0U) {
        voice->ds_buffer->lpVtbl->Stop(voice->ds_buffer);
    }
    voice->ds_buffer->lpVtbl->Release(voice->ds_buffer);
    voice->ds_buffer = NULL;

    if (voice->ds_3d_buffer != NULL) {
        voice->ds_3d_buffer->lpVtbl->Release(voice->ds_3d_buffer);
    }
    voice->ds_3d_buffer = NULL;
    g_aud_state_48 -= 1U;
    voice->flags &= ~K22_AUDIO_FLAG_UPLOADED;
}

/* Resolves a sound handle to its active channel array index using a single-entry MRU cache. */
s32 CAudioMgr_FindSoundChannelIndex(s32 handle)
{
    K22SoundVoice *channels = (K22SoundVoice *)(uintptr_t)&g_aud_state_35;
    s32 channel_count = (s32)g_ren_state_85;
    s32 idx;

    if (handle == 0) {
        return -1;
    }
    if (s_cached_channel_slot != NULL && s_cached_channel_slot->owner_handle == handle) {
        return (s32)g_aud_state_52;
    }

    for (idx = 0; idx < channel_count; ++idx) {
        if (channels[idx].owner_handle == handle) {
            s_cached_channel_slot = &channels[idx];
            g_aud_state_52 = (u32)idx;
            return idx;
        }
    }
    return -1;
}

/* Reads up to elem_count records of size elem_size from an in-memory Vorbis stream buffer. */
u32 CAudioMgr_ReadMemoryStream(
    void *dst_buf,
    u32 elem_size,
    u32 elem_count,
    K22MemoryAudioStream *stream)
{
    u32 remaining;
    u32 bytes_to_read;

    if (elem_size == 0U || elem_count == 0U) {
        return 0U;
    }

    remaining = stream->total_size - stream->read_pos;
    bytes_to_read = elem_size * elem_count;
    if (remaining <= bytes_to_read) {
        bytes_to_read = remaining;
    }

    memcpy(dst_buf, stream->data + stream->read_pos, bytes_to_read);
    stream->read_pos += bytes_to_read;
    return bytes_to_read / elem_size;
}

/* Stops all currently playing tracked sample voices and active channel voices. */
void CAudioMgr_SndStopallImpl(void)
{
    K22SoundVoice *sample = (K22SoundVoice *)(uintptr_t)g_aud_state_46;
    K22SoundVoice *channels = (K22SoundVoice *)(uintptr_t)&g_aud_state_35;
    s32 idx;

    if (sample == NULL) {
        return;
    }

    while (sample != NULL) {
        K22SoundVoice *next_sample = sample->next_or_source;

        if (sample->ds_buffer != NULL) {
            u32 ds_status = 0U;

            sample->ds_buffer->lpVtbl->GetStatus(sample->ds_buffer, &ds_status);
            if ((ds_status & K22_DSB_STATUS_PLAYING) != 0U) {
                sample->ds_buffer->lpVtbl->Stop(sample->ds_buffer);
                sample->flags |= K22_AUDIO_FLAG_STOP_BITS;
            }
        }
        sample = next_sample;
    }

    for (idx = 0; idx < (s32)g_ren_state_85; ++idx) {
        if (channels[idx].ds_buffer != NULL) {
            u32 ds_status = 0U;

            channels[idx].ds_buffer->lpVtbl->GetStatus(channels[idx].ds_buffer, &ds_status);
            if ((ds_status & K22_DSB_STATUS_PLAYING) != 0U) {
                channels[idx].ds_buffer->lpVtbl->Stop(channels[idx].ds_buffer);
                channels[idx].flags |= K22_AUDIO_FLAG_STOP_BITS;
            }
        }
    }
}

/* Releases and zeroes every active channel slot referencing owner_sample. */
void CAudioMgr_ReleaseMeshBuffersForOwner(K22SoundVoice *owner_sample)
{
    K22SoundVoice *channels = (K22SoundVoice *)(uintptr_t)&g_aud_state_35;
    s32 idx;

    for (idx = 0; idx < (s32)g_ren_state_85; ++idx) {
        if (channels[idx].ds_buffer != NULL &&
            channels[idx].next_or_source == owner_sample) {
            CAudioMgr_ReleaseMeshBuffers(&channels[idx]);
            memset(&channels[idx], 0, sizeof(K22SoundVoice));
        }
    }
}

/* Updates volume, pan, and playback frequency on an active channel slot. */
u32 CAudioMgr_SetSoundChannelParameters(s32 channel_idx, s32 volume, s32 freq_scale, s32 pan)
{
    K22SoundVoice *channels = (K22SoundVoice *)(uintptr_t)&g_aud_state_35;
    K22SoundVoice *channel;
    K22IDirectSoundBuffer *ds_buf;

    if (channel_idx < 0 || channel_idx >= (s32)g_ren_state_85) {
        return 0U;
    }

    channel = &channels[channel_idx];
    if (channel->owner_handle == 0) {
        return 0U;
    }

    ds_buf = channel->ds_buffer;
    if (volume != 0 || pan != 0) {
        channel->set_vol_pan_fn(channel, volume, pan);
    }

    if (freq_scale != 0) {
        u32 raw_scaled = channel->wave_format->samples_per_sec * (u32)freq_scale;
        f32 freq_hz = (f32)raw_scaled / ACKNEX_FIXED_SCALE_F;

        if (freq_hz < K22_DSB_FREQ_MIN_HZ) {
            freq_hz = K22_DSB_FREQ_MIN_HZ;
        } else if (freq_hz > K22_DSB_FREQ_MAX_HZ) {
            freq_hz = K22_DSB_FREQ_MAX_HZ;
        }
        ds_buf->lpVtbl->SetFrequency(ds_buf, (u32)(s32)freq_hz);
    }
    return 1U;
}

/* Scalar deleting destructor for the DirectShow video texture renderer filter. */
void *CAudioMgr_ScalarDeletingDtor_VideoRendererFilter(void *self, u8 delete_flags)
{
    Acknex_DestructVideoRendererFilter(self);
    if ((delete_flags & 1U) != 0U) {
        free(self);
    }
    return self;
}

/* Stops an active sound channel identified by its playback handle. */
void CAudioMgr_StopSoundImpl(s32 handle)
{
    s32 channel_idx = CAudioMgr_FindSoundChannelIndex(handle);

    if (channel_idx >= 0) {
        CAudioMgr_StopSoundChannel(channel_idx);
    }
}

/* Finds a channel slot by handle and updates its volume, frequency scale, and pan. */
s32 CAudioMgr_TuneSoundSlotByHandle(s32 handle, s32 volume, s32 freq_scale, s32 pan)
{
    s32 channel_idx = CAudioMgr_FindSoundChannelIndex(handle);

    if (channel_idx < 0) {
        return -1;
    }

    CAudioMgr_SetSoundChannelParameters(channel_idx, volume, freq_scale, pan);
    return channel_idx;
}

/* Looks up a channel index by handle and optionally writes its K22SoundVoice slot pointer. */
s32 CAudioMgr_GetSoundChannelSlotEntry(s32 handle, K22SoundVoice **out_slot)
{
    K22SoundVoice *channels = (K22SoundVoice *)(uintptr_t)&g_aud_state_35;
    s32 channel_idx;

    if (out_slot != NULL) {
        *out_slot = NULL;
    }

    channel_idx = CAudioMgr_FindSoundChannelIndex(handle);
    if (channel_idx < 0) {
        return -1;
    }

    if (out_slot != NULL) {
        *out_slot = &channels[channel_idx];
    }
    return channel_idx;
}

/* Releases DirectSound buffers for a voice and restores its lazy-stealing vtable callbacks. */
void CAudioMgr_ResetMeshBufferDispatch(K22SoundVoice *voice)
{
    if (voice->ds_buffer == NULL) {
        return;
    }

    CAudioMgr_ReleaseMeshBuffers(voice);
    voice->play_fn = CAudioMgr_AllocateSoundVoiceWithStealing;
    voice->stop_fn = audio_voice_noop;
    voice->set_vol_pan_fn = audio_voice_noop_vol_pan;
    voice->update_flags_fn = audio_voice_update_flags;
    voice->query_flags_fn = audio_voice_query_flags;
    voice->get_or_set_handle_fn = audio_voice_get_or_set_handle;
    voice->flags &= ~K22_AUDIO_FLAG_LOWBYTE_MASK;
}

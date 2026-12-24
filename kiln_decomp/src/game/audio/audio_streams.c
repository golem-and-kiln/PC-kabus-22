/* WinMM audio mixer, CD audio MCI control, RIFF WAVE parser, and Ogg Vorbis PCM decoder. */

#include "audio/audio_streams.h"
#include <string.h>

static u16 read_u16_le(const u8 *src)
{
    u16 result = 0U;

    memcpy(&result, src, sizeof(result));
    return result;
}

static s16 read_s16_le(const u8 *src)
{
    s16 result = 0;

    memcpy(&result, src, sizeof(result));
    return result;
}

static u32 read_u32_le(const u8 *src)
{
    u32 result = 0U;

    memcpy(&result, src, sizeof(result));
    return result;
}

static s32 ogg_mem_seek(void *datasource, s64 offset, s32 whence)
{
    K22OggMemStream *stream = (K22OggMemStream *)datasource;
    s64 target_pos = offset;
    s64 total_size = (s64)(s32)stream->size;

    if (whence == 1) {
        target_pos += (s64)(s32)stream->pos;
    } else if (whence == 2) {
        target_pos += total_size;
    }

    if (target_pos >= total_size) {
        stream->pos = stream->size;
    } else {
        stream->pos = (u32)target_pos;
    }
    return 0;
}

static s32 ogg_mem_tell(void *datasource)
{
    const K22OggMemStream *stream = (const K22OggMemStream *)datasource;

    return (s32)stream->pos;
}

static bool is_null_or_dummy_sample(const K22SoundSample *sample)
{
    return sample == NULL ||
           ((const void *)sample->play == (const void *)Acknex_NoOpPortalHook &&
            (const void *)sample->stop == (const void *)Acknex_NoOpPortalHook &&
            sample->flags == 0U);
}

static void mark_sample_load_failed(K22SoundSample *sample)
{
    g_aud_state_25 = K22_AUD_ERR_LOAD_FAIL;
    Acknex_StrForNumImpl(sample->ds_desc);
    sample->ds_desc = NULL;
    Acknex_StrForNumImpl(sample->wave_fmt);
    sample->wave_fmt = NULL;
    Acknex_StrForNumImpl(sample->pcm_data);
    sample->pcm_data = NULL;
    CAudioMgr_StopAndReleaseSoundSample(sample);
    sample->flags |= K22_SND_FLAG_ERROR;
}

static var clamp_engine_volume_var(var value)
{
    if (value < 0) {
        return 0;
    }
    if (value > K22_AUD_VAR_VOL_MAX) {
        return K22_AUD_VAR_VOL_MAX;
    }
    return value;
}

/* Returns the pointer to the selected DirectSound driver description string buffer. */
const char *CAudioMgr_GetSoundMixerConfigGlobal(void)
{
    return (const char *)(const void *)&g_aud_state_42;
}

/* Records a generic audio load error unless the Vorbis error code is an expected EOF/hole. */
void CAudioMgr_HandleVorbisDecoderError(s32 err_code)
{
    if (err_code != -3 &&
        err_code != -137 &&
        err_code != -128 &&
        err_code != -132 &&
        err_code != -134 &&
        err_code != -133 &&
        err_code != -129) {
        g_aud_state_25 = K22_AUD_ERR_LOAD_FAIL;
        g_aud_state_26 = K22_AUD_ERR_DSOUND_FAIL;
        g_aud_state_27 = 0U;
    }
}

/* Maps fixed-point base and master volumes into a DirectSound dB attenuation entry. */
s32 CAudioMgr_LookupVolumeAttenuation(s32 base_vol, var master_vol)
{
    const s32 *atten_table = (const s32 *)(const void *)&g_aud_state_5;
    f32 norm_base = (f32)base_vol / ACKNEX_FIXED_SCALE_F;
    f32 norm_master = (f32)master_vol / ACKNEX_FIXED_SCALE_F;
    f32 scaled = (f32)((f64)(norm_base * norm_master) * K22_AUD_VOL_NORM_SCALE);
    s32 lut_idx = (s32)(scaled * K22_AUD_VOL_LUT_SCALE);

    if (lut_idx < 0) {
        lut_idx = 0;
    } else if (lut_idx > K22_AUD_VOL_LUT_MAX_IDX) {
        lut_idx = K22_AUD_VOL_LUT_MAX_IDX;
    }
    return atten_table[lut_idx];
}

/* Stops and closes the WinMM MCI CD-audio device if currently open. */
u32 CAudioMgr_CloseCdAudioDevice(void)
{
    if ((g_aud_state_23 & K22_CD_ACTIVE_PLAY_FLAG) != 0U) {
        mciSendCommandA((MCIDEVICEID)g_aud_state_19, MCI_STOP, MCI_WAIT, 0);
        g_aud_state_23 &= ~K22_CD_ACTIVE_PLAY_FLAG;
    }
    if ((g_aud_state_23 & K22_CD_OPENED_FLAG) != 0U) {
        mciSendCommandA((MCIDEVICEID)g_aud_state_19, MCI_CLOSE, 0, 0);
    }

    g_aud_state_18 = 0U;
    g_aud_state_17 = 0U;
    g_aud_state_16 = 0U;
    g_aud_state_23 = 0U;
    return 0U;
}

/* Applies a 0..1023 volume level across the CD/aux WinMM mixer control nodes. */
void CAudioMgr_SetAudioMixerVolume(s32 volume)
{
    K22MixerLineState *line_node = (K22MixerLineState *)(void *)&g_aud_state_32;

    if (volume < 0) {
        volume = 0;
    } else if (volume > K22_AUD_MIXER_VOL_MAX) {
        volume = K22_AUD_MIXER_VOL_MAX;
    }

    while (line_node != NULL) {
        K22MixerLineState *next_node = line_node->next;

        if ((line_node->flags & K22_MIXER_LINE_CTRL_ACTIVE) != 0U) {
            s32 scaled_vol;

            if ((line_node->flags & K22_MIXER_LINE_LINEAR_VOL) == 0U) {
                scaled_vol = MulDiv(volume, line_node->max_value, ACK_FIXED_SCALE);
            } else {
                scaled_vol = volume << K22_AUD_MIXER_LINEAR_SHIFT;
            }

            if (line_node->channel_count >= 1U) {
                line_node->current_values[0] = scaled_vol;
            }
            if (line_node->channel_count >= 2U) {
                line_node->current_values[line_node->right_channel_idx] = scaled_vol;
            }

            mixerSetControlDetails(
                (HMIXEROBJ)(uintptr_t)g_aud_state_33,
                line_node->details,
                0U
            );
        }
        line_node = next_node;
    }
}

/* Pauses CD audio playback when an active track is playing and marks pause state. */
u32 CAudioMgr_PauseCdAudioPlayback(void)
{
    if (Acknex_CdTrackImpl() != 0) {
        Acknex_CdPauseImpl();
        g_aud_state_23 |= K22_CD_PAUSED_FLAG;
    }
    return 1U;
}

/* Resumes CD audio playback if it was paused by focus loss or subsystem suspend. */
u32 CAudioMgr_ResumeCdAudioPlayback(void)
{
    if ((g_aud_state_23 & K22_CD_PAUSED_FLAG) != 0U) {
        Acknex_CdStartImpl();
        g_aud_state_23 &= ~K22_CD_PAUSED_FLAG;
    }
    return 1U;
}

/* Restores original WinMM mixer control values, frees control allocations, and closes mixer. */
u32 CAudioMgr_CloseAudioMixer(void)
{
    K22MixerLineState *buckets = (K22MixerLineState *)(void *)&g_aud_state_31;
    s32 bucket_idx;

    if (g_aud_state_33 == 0U) {
        return 0U;
    }

    for (bucket_idx = 0; bucket_idx < K22_AUD_MIXER_BUCKETS; ++bucket_idx) {
        K22MixerLineState *head = &buckets[bucket_idx];
        K22MixerLineState *node = head;

        while (node != NULL) {
            K22MixerLineState *next_node = node->next;

            if ((node->flags & K22_MIXER_LINE_ACTIVE_BIT) != 0U &&
                (node->flags & K22_MIXER_LINE_RESTORE_BIT) != 0U) {
                node->details->paDetails = node->saved_values;
                mixerSetControlDetails(
                    (HMIXEROBJ)(uintptr_t)g_aud_state_33,
                    node->details,
                    0U
                );
            }
            if (node->saved_values != NULL) {
                Acknex_GlobalUnlockAndFree(node->saved_values);
                node->saved_values = NULL;
            }
            if (node->current_values != NULL) {
                Acknex_GlobalUnlockAndFree(node->current_values);
                node->current_values = NULL;
            }
            if (node->details != NULL) {
                Acknex_GlobalUnlockAndFree(node->details);
                node->details = NULL;
            }
            if (node != head) {
                Acknex_GlobalUnlockAndFree(node);
            }
            node = next_node;
        }
    }

    memset(buckets, 0, sizeof(K22MixerLineState) * K22_AUD_MIXER_BUCKETS);
    mixerClose((HMIXER)(uintptr_t)g_aud_state_33);
    g_aud_state_33 = 0U;
    return 0U;
}

/* Opens the WinMM MCI CD-audio device and sets TMSF time format. */
u32 CAudioMgr_OpenCdAudioDevice(K22Hwnd hwnd)
{
    MCI_SET_PARMS set_params;
    MCIERROR mci_err;

    if ((g_aud_state_23 & K22_CD_OPENED_FLAG) != 0U) {
        return 0U;
    }

    g_aud_state_18 = 0U;
    g_aud_state_19 = 0U;
    g_aud_state_20 = (u32)(uintptr_t)"cdaudio";
    g_aud_state_21 = 0U;
    g_aud_state_22 = 0U;

    mci_err = mciSendCommandA(0, MCI_OPEN, K22_CD_OPEN_FLAGS, (DWORD_PTR)(uintptr_t)&g_aud_state_18);
    if (mci_err == 0U) {
        memset(&set_params, 0, sizeof(set_params));
        set_params.dwTimeFormat = MCI_FORMAT_TMSF;
        mci_err = mciSendCommandA(
            (MCIDEVICEID)g_aud_state_19,
            MCI_SET,
            K22_CD_SET_TIME_FLAGS,
            (DWORD_PTR)&set_params
        );
        if (mci_err == 0U) {
            g_aud_state_23 |= K22_CD_OPENED_FLAG;
            g_aud_state_18 = (u32)(uintptr_t)hwnd;
            g_aud_state_16 = (u32)(uintptr_t)hwnd;
            g_aud_state_17 = (u32)(uintptr_t)hwnd;
            Acknex_DiagImpl("\nCD audio device opened");
            return 0U;
        }
    }

    Acknex_DiagImpl("\nCD_Open: %d", (s32)(mci_err - 0x100U));
    g_aud_state_26 = mci_err;
    g_aud_state_25 = K22_CD_ERR_OPEN_FAILED;
    g_aud_state_27 = 0U;
    return K22_CD_ERR_OPEN_FAILED;
}

/* Decodes an open Ogg Vorbis stream into a 16-bit PCM buffer and WAVEFORMATEX descriptor. */
u32 CAudioMgr_DecodeVorbisStreamToPcm(
    void *vorbis_file,
    const void *ogg_data,
    u32 ogg_size,
    AudioDsoundK22WaveFormatEx *wave_fmt,
    u8 **out_pcm_buf,
    u32 *out_pcm_size)
{
    K22VorbisInfo *info;
    s32 sample_rate;
    s32 channels;
    s32 total_samples;
    s32 pcm_bytes;
    u8 *pcm_buf;
    u8 *write_cursor;
    s32 remaining;
    s32 bitstream = 0;

    (void)ogg_data;
    (void)ogg_size;
    *out_pcm_buf = NULL;
    *out_pcm_size = 0U;

    info = mw_proc_0056efe0(vorbis_file, -1);
    if (info == NULL) {
        return g_aud_state_25;
    }

    sample_rate = info->rate;
    channels = info->channels;
    total_samples = mw_proc_0056e950(vorbis_file, -1);
    pcm_bytes = total_samples * channels * 2;
    if (pcm_bytes < 1) {
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_AUD_ERR_LOAD_FAIL;
        g_aud_state_26 = K22_AUD_ERR_DSOUND_FAIL;
        return K22_AUD_ERR_LOAD_FAIL;
    }

    pcm_buf = (u8 *)Acknex_EngineAllocAligned((u32)pcm_bytes);
    if (pcm_buf == NULL) {
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_AUD_ERR_LOAD_FAIL;
        g_aud_state_26 = K22_AUD_ERR_DSOUND_FAIL;
        return K22_AUD_ERR_LOAD_FAIL;
    }

    write_cursor = pcm_buf;
    remaining = pcm_bytes;
    for (;;) {
        s32 bytes_read = mw_proc_0056f020(vorbis_file, write_cursor, remaining, 0, 2, 1, &bitstream);

        if (bytes_read < 0) {
            Acknex_StrForNumImpl(pcm_buf);
            CAudioMgr_HandleVorbisDecoderError(bytes_read);
            return g_aud_state_25;
        }
        write_cursor += bytes_read;
        remaining -= bytes_read;
        if (bytes_read == 0 || remaining <= 0) {
            break;
        }
    }

    *out_pcm_buf = pcm_buf;
    *out_pcm_size = (u32)pcm_bytes;

    wave_fmt->format_tag = 1U;
    wave_fmt->channels = (u16)channels;
    wave_fmt->samples_per_sec = (u32)sample_rate;
    wave_fmt->avg_bytes_per_sec = (u32)(sample_rate * channels * 2);
    wave_fmt->block_align = (u16)(channels * 2);
    wave_fmt->bits_per_sample = 16U;
    wave_fmt->cb_size = 0U;
    return 0U;
}

/* Validates a RIFF WAVE buffer, parses its fmt chunk, and locates the PCM data payload. */
u32 CAudioMgr_ParseRiffWaveHeaderAndDataChunk(
    const u8 *wav_data,
    s32 wav_size,
    AudioDsoundK22WaveFormatEx *out_fmt,
    const u8 **out_pcm_data,
    u32 *out_pcm_size)
{
    const u8 *fmt_chunk;
    const u8 *data_chunk;
    u32 scan_idx;
    u32 tail_avail;
    u32 search_len;
    u32 data_bytes;
    u32 rem_bytes;
    u16 channels;
    u16 bits_per_sample;
    u16 block_align;

    if (read_u32_le(wav_data) != K22_RIFF_MAGIC_TAG) {
        g_aud_state_26 = 0U;
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_RIFF_ERR_BAD_FORMAT;
        return K22_RIFF_ERR_BAD_FORMAT;
    }
    if (read_u32_le(wav_data + 8) != K22_WAVE_MAGIC_TAG) {
        g_aud_state_25 = K22_RIFF_ERR_BAD_FORMAT;
        g_aud_state_26 = 0U;
        g_aud_state_27 = 8U;
        return K22_RIFF_ERR_BAD_FORMAT;
    }
    if ((s32)read_u32_le(wav_data + 4) + 8 < wav_size) {
        g_aud_state_25 = K22_RIFF_ERR_BAD_FORMAT;
        g_aud_state_26 = 0U;
        g_aud_state_27 = 4U;
        return K22_RIFF_ERR_BAD_FORMAT;
    }
    if ((u32)(wav_size - (s32)K22_RIFF_MIN_HEADER_BYTES) < K22_RIFF_MIN_FMT_BYTES) {
        g_aud_state_27 = K22_RIFF_MIN_HEADER_BYTES;
        g_aud_state_25 = K22_RIFF_ERR_BAD_FORMAT;
        g_aud_state_26 = 0U;
        return K22_RIFF_ERR_BAD_FORMAT;
    }

    fmt_chunk = wav_data + K22_RIFF_MIN_HEADER_BYTES;
    scan_idx = 0U;
    while (read_u32_le(fmt_chunk) != K22_FMT_MAGIC_TAG) {
        scan_idx += 1U;
        fmt_chunk += 1;
        if (scan_idx >= K22_RIFF_FMT_SCAN_LIMIT) {
            g_aud_state_25 = K22_RIFF_ERR_BAD_FORMAT;
            g_aud_state_26 = 0U;
            g_aud_state_27 = (u32)(uintptr_t)(wav_data + K22_RIFF_MIN_HEADER_BYTES);
            return K22_RIFF_ERR_BAD_FORMAT;
        }
    }

    if (read_s16_le(fmt_chunk + 8) != 1) {
        g_aud_state_27 = (u32)((fmt_chunk - wav_data) + 8);
        g_aud_state_25 = K22_RIFF_ERR_UNSUPPORTED;
        g_aud_state_26 = 0U;
        return K22_RIFF_ERR_UNSUPPORTED;
    }

    channels = read_u16_le(fmt_chunk + 10);
    if (channels != 1U && channels != 2U) {
        g_aud_state_27 = (u32)((fmt_chunk - wav_data) + 10);
        g_aud_state_25 = K22_RIFF_ERR_UNSUPPORTED;
        g_aud_state_26 = 0U;
        return K22_RIFF_ERR_UNSUPPORTED;
    }

    bits_per_sample = read_u16_le(fmt_chunk + 22);
    if (bits_per_sample != 8U && bits_per_sample != 16U) {
        g_aud_state_27 = (u32)((fmt_chunk - wav_data) + 22);
        g_aud_state_25 = K22_RIFF_ERR_UNSUPPORTED;
        g_aud_state_26 = 0U;
        return K22_RIFF_ERR_UNSUPPORTED;
    }

    tail_avail = (u32)(wav_size - (s32)(fmt_chunk - wav_data) - (s32)K22_RIFF_MIN_FMT_BYTES);
    if (tail_avail < 8U) {
        g_aud_state_27 = (u32)wav_size - tail_avail;
        g_aud_state_25 = K22_RIFF_ERR_BAD_FORMAT;
        g_aud_state_26 = 0U;
        return K22_RIFF_ERR_BAD_FORMAT;
    }

    search_len = (tail_avail > K22_RIFF_DATA_SCAN_LIMIT) ? K22_RIFF_DATA_SCAN_LIMIT : tail_avail;
    data_chunk = (const u8 *)CAudioMgr_FindDwordPatternInBuffer(
        fmt_chunk + K22_RIFF_MIN_FMT_BYTES,
        K22_DATA_MAGIC_TAG,
        search_len
    );
    if (data_chunk == NULL) {
        g_aud_state_27 = (u32)(uintptr_t)(fmt_chunk + K22_RIFF_MIN_FMT_BYTES);
        g_aud_state_25 = K22_RIFF_ERR_BAD_FORMAT;
        g_aud_state_26 = 0U;
        return K22_RIFF_ERR_BAD_FORMAT;
    }

    data_bytes = read_u32_le(data_chunk + 4);
    rem_bytes = (u32)(wav_size - (s32)(data_chunk - wav_data) - 8);
    if (rem_bytes < data_bytes) {
        g_aud_state_27 = (u32)((data_chunk - wav_data) + 4);
        g_aud_state_25 = K22_RIFF_ERR_BAD_FORMAT;
        g_aud_state_26 = 0U;
        return K22_RIFF_ERR_BAD_FORMAT;
    }

    out_fmt->format_tag = 1U;
    out_fmt->channels = channels;
    out_fmt->samples_per_sec = read_u32_le(fmt_chunk + 12);
    out_fmt->avg_bytes_per_sec = read_u32_le(fmt_chunk + 16);
    block_align = channels;
    if (bits_per_sample != 8U) {
        block_align = (u16)(channels << 1);
    }
    out_fmt->block_align = block_align;
    out_fmt->bits_per_sample = bits_per_sample;
    out_fmt->cb_size = 0U;

    *out_pcm_data = data_chunk + 8;
    *out_pcm_size = data_bytes;
    return 0U;
}

/* Enumerates WinMM destination and source mixer lines and binds volume controls. */
u32 CAudioMgr_EnumerateMixerLinesAndControls(void)
{
    MIXERLINEA mixer_line;
    u32 channel_type = 0U;
    u32 dest_idx;
    MMRESULT mm_res = 0U;

    for (dest_idx = 0U; dest_idx < g_aud_state_30; ++dest_idx) {
        u32 conn_count;
        u32 src_idx;

        memset(&mixer_line, 0, sizeof(mixer_line));
        mixer_line.cbStruct = (DWORD)sizeof(mixer_line);
        mixer_line.dwDestination = dest_idx;
        mm_res = mixerGetLineInfoA(
            (HMIXEROBJ)(uintptr_t)g_aud_state_33,
            &mixer_line,
            MIXER_GETLINEINFOF_DESTINATION
        );
        if (mm_res != 0U) {
            g_aud_state_27 = 0U;
            g_aud_state_25 = K22_MIXER_ERR_FAILED;
            g_aud_state_26 = mm_res;
            CAudioMgr_CloseAudioMixer();
            return g_aud_state_25;
        }

        if (Acknex_GetMixerLineChannelType(&mixer_line, &channel_type) == 0) {
            continue;
        }
        Acknex_QueryWinMMMixerLineControls(&mixer_line, channel_type);

        conn_count = mixer_line.cConnections;
        for (src_idx = 0U; src_idx < conn_count; ++src_idx) {
            memset(&mixer_line, 0, sizeof(mixer_line));
            mixer_line.cbStruct = (DWORD)sizeof(mixer_line);
            mixer_line.dwDestination = dest_idx;
            mixer_line.dwSource = src_idx;
            mm_res = mixerGetLineInfoA(
                (HMIXEROBJ)(uintptr_t)g_aud_state_33,
                &mixer_line,
                MIXER_GETLINEINFOF_SOURCE
            );
            if (mm_res != 0U) {
                g_aud_state_27 = 0U;
                g_aud_state_25 = K22_MIXER_ERR_FAILED;
                g_aud_state_26 = mm_res;
                CAudioMgr_CloseAudioMixer();
                return g_aud_state_25;
            }
            if (Acknex_GetMixerLineChannelType(&mixer_line, &channel_type) != 0) {
                Acknex_QueryWinMMMixerLineControls(&mixer_line, channel_type);
            }
        }
    }

    return g_aud_state_25;
}

/* Opens the WinMM audio mixer device and enumerates its lines and volume controls. */
u32 CAudioMgr_OpenAudioMixer(void)
{
    K22MixerLineState *buckets = (K22MixerLineState *)(void *)&g_aud_state_31;
    UINT_PTR mixer_id = 0U;
    MMRESULT mm_res;

    if (g_aud_state_33 != 0U) {
        return 0U;
    }

    memset(buckets, 0, sizeof(K22MixerLineState) * K22_AUD_MIXER_BUCKETS);
    if (mixerGetNumDevs() == 0U) {
        g_aud_state_26 = 0U;
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_MIXER_ERR_NO_DEVS;
        return K22_MIXER_ERR_NO_DEVS;
    }

    mixerGetDevCapsA(
        (UINT_PTR)g_aud_state_34,
        (LPMIXERCAPSA)(void *)&g_aud_state_29,
        (UINT)sizeof(MIXERCAPSA)
    );
    mm_res = mixerOpen(
        (LPHMIXER)(void *)&g_aud_state_33,
        (UINT)g_aud_state_34,
        (DWORD_PTR)g_aud_state_24,
        0U,
        0U
    );
    if (mm_res != 0U) {
        g_aud_state_26 = mm_res;
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_MIXER_ERR_FAILED;
        return K22_MIXER_ERR_FAILED;
    }

    mm_res = mixerGetID(
        (HMIXEROBJ)(uintptr_t)g_aud_state_33,
        (UINT *)&mixer_id,
        MIXER_OBJECTF_HMIXER
    );
    if (mm_res != 0U || (u32)mixer_id != g_aud_state_34) {
        g_aud_state_25 = K22_MIXER_ERR_FAILED;
        g_aud_state_27 = 0U;
        g_aud_state_26 = mm_res;
        mixerClose((HMIXER)(uintptr_t)g_aud_state_33);
        g_aud_state_33 = 0U;
        return g_aud_state_25;
    }

    CAudioMgr_EnumerateMixerLinesAndControls();
    Acknex_DiagImpl("\nMM mixer opened");
    return 0U;
}

/* Parses a RIFF WAVE buffer, allocates PCM sample storage, and registers the sound sample. */
s32 CAudioMgr_LoadRiffWaveBufferToSoundSample(
    K22SoundSample *sample,
    const u8 *wav_data,
    u32 wav_size,
    u32 flags)
{
    K22DsBufferDesc *ds_desc;
    AudioDsoundK22WaveFormatEx *wave_fmt;
    const u8 *pcm_src = NULL;
    u8 *pcm_dst;

    if (is_null_or_dummy_sample(sample)) {
        return 0;
    }

    CAudioMgr_ResetSoundChannelSlot(sample);
    sample->flags = K22_SND_FLAG_VALID;
    if (g_aud_state_44 == 0U) {
        g_aud_state_26 = 0U;
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_AUD_ERR_NO_DEVICE;
        return K22_AUD_ERR_NO_DEVICE;
    }
    if (wav_size < K22_RIFF_MIN_HEADER_BYTES) {
        sample->flags = K22_SND_FLAG_VALID | K22_SND_FLAG_ERROR;
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_AUD_ERR_LOAD_FAIL;
        g_aud_state_26 = K22_RIFF_ERR_BAD_FORMAT;
        return K22_AUD_ERR_LOAD_FAIL;
    }

    ds_desc = (K22DsBufferDesc *)Acknex_AllocZeroMemory((u32)sizeof(K22DsBufferDesc));
    wave_fmt = (AudioDsoundK22WaveFormatEx *)Acknex_AllocZeroMemory((u32)sizeof(AudioDsoundK22WaveFormatEx));
    if (ds_desc == NULL || wave_fmt == NULL) {
        sample->flags |= K22_SND_FLAG_ERROR;
        g_aud_state_26 = K22_AUD_ERR_DSOUND_FAIL;
        g_aud_state_27 = 0U;
        mark_sample_load_failed(sample);
        return (s32)g_aud_state_25;
    }

    g_aud_state_25 = CAudioMgr_ParseRiffWaveHeaderAndDataChunk(
        wav_data,
        (s32)wav_size,
        wave_fmt,
        &pcm_src,
        &ds_desc->buffer_bytes
    );
    if (g_aud_state_25 != 0U) {
        g_aud_state_26 = g_aud_state_25;
        mark_sample_load_failed(sample);
        return (s32)g_aud_state_25;
    }

    pcm_dst = (u8 *)Acknex_EngineAllocAligned(ds_desc->buffer_bytes);
    sample->pcm_data = pcm_dst;
    if (pcm_dst == NULL) {
        sample->flags |= K22_SND_FLAG_ERROR;
        g_aud_state_26 = K22_AUD_ERR_DSOUND_FAIL;
        g_aud_state_27 = 0U;
        mark_sample_load_failed(sample);
        return (s32)g_aud_state_25;
    }

    memcpy(pcm_dst, pcm_src, ds_desc->buffer_bytes);
    ds_desc->size = (u32)sizeof(K22DsBufferDesc);
    ds_desc->flags = g_aud_state_4;
    ds_desc->wave_format = wave_fmt;

    sample->ds_desc = ds_desc;
    sample->wave_fmt = wave_fmt;
    sample->play = CAudioMgr_AllocateSoundVoiceWithStealing;
    sample->flags = (flags & K22_SND_FLAG_MODE_MASK) |
                    (sample->flags & ~K22_SND_FLAG_MODE_MASK) |
                    K22_SND_FLAG_LOADED;
    CAudioMgr_InsertTrackedResourceNode(sample);
    return (s32)g_aud_state_25;
}

/* Decodes an in-memory Ogg Vorbis buffer into a PCM sample and registers the sound sample. */
s32 CAudioMgr_DecodeOggVorbisBufferToSoundSample(
    K22SoundSample *sample,
    const u8 *ogg_data,
    u32 ogg_size,
    u32 flags)
{
    K22OggMemStream mem_stream;
    K22OggCallbacks callbacks;
    K22OggVorbisFile vorbis_file;
    K22DsBufferDesc *ds_desc;
    AudioDsoundK22WaveFormatEx *wave_fmt;
    u8 *pcm_buf = NULL;
    s32 status;

    if (is_null_or_dummy_sample(sample)) {
        return 0;
    }

    CAudioMgr_ResetSoundChannelSlot(sample);
    sample->flags = K22_SND_FLAG_VALID;
    if (g_aud_state_44 == 0U) {
        g_aud_state_25 = K22_AUD_ERR_NO_DEVICE;
        g_aud_state_26 = 0U;
        g_aud_state_27 = 0U;
        return K22_AUD_ERR_NO_DEVICE;
    }

    mem_stream.size = ogg_size;
    mem_stream.pos = 0U;
    mem_stream.data = ogg_data;

    callbacks.read_func = CAudioMgr_ReadMemoryStream;
    callbacks.seek_func = ogg_mem_seek;
    callbacks.close_func = (s32 (*)(void *))(void *)CCScriptVM_NoOpStub;
    callbacks.tell_func = ogg_mem_tell;

    memset(&vorbis_file, 0, sizeof(vorbis_file));
    status = mw_proc_0056e8f0(&mem_stream, &vorbis_file, ogg_data, (s32)ogg_size, callbacks);
    if (status == 0) {
        u32 seekable_flag = 1U;

        memcpy(&vorbis_file.data[K22_OGG_SEEKABLE_OFFSET], &seekable_flag, sizeof(seekable_flag));
        status = mw_proc_0056e930(&vorbis_file);
    }

    if (status < 0) {
        CAudioMgr_HandleVorbisDecoderError(status);
        sample->flags |= K22_SND_FLAG_ERROR;
        return (s32)g_aud_state_25;
    }

    ds_desc = (K22DsBufferDesc *)Acknex_AllocZeroMemory((u32)sizeof(K22DsBufferDesc));
    wave_fmt = (AudioDsoundK22WaveFormatEx *)Acknex_AllocZeroMemory((u32)sizeof(AudioDsoundK22WaveFormatEx));
    if (ds_desc == NULL || wave_fmt == NULL) {
        sample->flags |= K22_SND_FLAG_ERROR;
        g_aud_state_26 = K22_AUD_ERR_DSOUND_FAIL;
        g_aud_state_27 = 0U;
    } else {
        g_aud_state_25 = CAudioMgr_DecodeVorbisStreamToPcm(
            &vorbis_file,
            ogg_data,
            ogg_size,
            wave_fmt,
            &pcm_buf,
            &ds_desc->buffer_bytes
        );
        if (g_aud_state_25 == 0U) {
            sample->pcm_data = pcm_buf;
            ds_desc->size = (u32)sizeof(K22DsBufferDesc);
            ds_desc->flags = g_aud_state_4;
            ds_desc->wave_format = wave_fmt;

            sample->ds_desc = ds_desc;
            sample->wave_fmt = wave_fmt;
            sample->play = CAudioMgr_AllocateSoundVoiceWithStealing;
            sample->flags = (flags & K22_SND_FLAG_MODE_MASK) |
                            (sample->flags & ~K22_SND_FLAG_MODE_MASK) |
                            K22_SND_FLAG_LOADED;
            CAudioMgr_InsertTrackedResourceNode(sample);
            return (s32)g_aud_state_25;
        }
        g_aud_state_26 = g_aud_state_25;
    }

    g_aud_state_25 = K22_AUD_ERR_LOAD_FAIL;
    Acknex_StrForNumImpl(pcm_buf);
    mw_proc_0056dca0(&vorbis_file);
    mark_sample_load_failed(sample);
    return (s32)g_aud_state_25;
}

/* Reaps finished transient audio streams, clamps volume vars, and syncs CD mixer volume. */
void CAudioMgr_UpdateAudioStreamsAndVolume(void)
{
    AcknexTypesSOUND **stream_sounds = (AcknexTypesSOUND **)(void *)&g_aud_state_12;
    const s32 *stream_handles = (const s32 *)(const void *)&g_aud_state_11;
    var *sound_vol_var = (var *)(uintptr_t)g_aud_state_10;
    s32 slot_idx;
    var cdaudio_vol;

    for (slot_idx = 0; slot_idx < K22_AUD_ACTIVE_STREAM_SLOTS; ++slot_idx) {
        if (stream_sounds[slot_idx] != NULL &&
            CAudioMgr_IsSoundChannelPlaying(stream_handles[slot_idx]) < 0) {
            AcknexTypesSOUND *sound_obj = stream_sounds[slot_idx];

            if (sound_obj->buffer != NULL) {
                K22SoundSample *sample = (K22SoundSample *)sound_obj->buffer;

                CAudioMgr_ReleaseLoadedSoundSampleIfValid(sample);
                CAudioMgr_ValidateAndResolveSoundHandle(sample);
                sound_obj->buffer = NULL;
            }
            Acknex_StrForNumImpl(sound_obj);
            stream_sounds[slot_idx] = NULL;
        }
    }

    *sound_vol_var = clamp_engine_volume_var(*sound_vol_var);
    *g_ack_midi_vol = clamp_engine_volume_var(*g_ack_midi_vol);
    *g_ack_cdaudio_vol = clamp_engine_volume_var(*g_ack_cdaudio_vol);

    cdaudio_vol = *g_ack_cdaudio_vol;
    if ((s32)g_aud_state_3 != cdaudio_vol) {
        g_aud_state_3 = (u32)cdaudio_vol;
        CAudioMgr_SetAudioMixerVolume(
            (s32)(((f64)(f32)cdaudio_vol / ACKNEX_FIXED_SCALE_F) * K22_CD_MIXER_VOL_SCALE)
        );
    }
}

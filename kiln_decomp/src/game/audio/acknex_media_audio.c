/* CD audio MCI controls, sound creation/tuning, default camera view setup, and DirectShow filter-graph helpers. */

#include "audio/acknex_media_audio.h"

#include <string.h>

#ifdef _WIN32
#define k22_strcasecmp _stricmp
#else
#include <strings.h>
#define k22_strcasecmp strcasecmp
#endif

static const GUID k_dshow_mediatype_audio = {
    0x73647561U, 0x0000U, 0x0010U,
    { 0x80U, 0x00U, 0x00U, 0xAAU, 0x00U, 0x38U, 0x9BU, 0x71U }
};

static const GUID k_dshow_mediatype_video = {
    0x73646976U, 0x0000U, 0x0010U,
    { 0x80U, 0x00U, 0x00U, 0xAAU, 0x00U, 0x38U, 0x9BU, 0x71U }
};

/* Queries the current CD audio track via MCI when playback is active. */
u32 Acknex_CdTrackImpl(void)
{
    MCI_STATUS_PARMS status_parms;
    MCIERROR mci_err;

    if ((g_aud_state_23 & K22_CD_DEVICE_OPEN) == 0U ||
        (g_aud_state_23 & K22_CD_TRACK_VALID) == 0U) {
        return 0U;
    }

    status_parms.dwCallback = 0;
    status_parms.dwReturn = 0;
    status_parms.dwItem = K22_MCI_STATUS_CURRENT_TRACK;
    status_parms.dwTrack = 0;
    mci_err = mciSendCommandA(
        g_aud_state_19,
        K22_MCI_CMD_STATUS,
        K22_MCI_FLAG_WAIT | K22_MCI_FLAG_STATUS_ITEM,
        (DWORD_PTR)&status_parms
    );
    return (mci_err == 0U) ? (u32)status_parms.dwReturn : 0U;
}

/* Resumes paused CD audio playback from the saved MCI position. */
u32 Acknex_CdStartImpl(void)
{
    u32 play_flags;
    MCIERROR mci_err;

    if ((g_aud_state_23 & K22_CD_DEVICE_OPEN) != 0U &&
        (g_aud_state_23 & K22_CD_PAUSED) != 0U) {
        play_flags = K22_MCI_FLAG_FROM_TO;
        if (g_aud_state_16 != 0U) {
            play_flags |= K22_MCI_FLAG_NOTIFY;
        }
        g_aud_state_23 &= ~K22_CD_PAUSED;
        mci_err = mciSendCommandA(
            g_aud_state_19,
            K22_MCI_CMD_PLAY,
            play_flags,
            (DWORD_PTR)&g_aud_state_16
        );
        if (mci_err == 0U) {
            g_aud_state_23 |= K22_CD_RESUME_FLAGS;
            return 0U;
        }
        g_aud_state_23 &= K22_CD_ERROR_CLEAR_MASK;
        g_aud_state_25 = K22_CD_MCI_ERR_CODE;
        g_aud_state_27 = 0U;
        g_aud_state_26 = (u32)mci_err;
    }
    return 0U;
}

/* Drains queued DirectShow media events for all active streams and rewinds looping streams on completion. */
void Acknex_ProcessDirectShowEvents(void)
{
    K22MediaStream *stream;

    for (stream = (K22MediaStream *)(uintptr_t)g_core_state_159;
         stream != NULL;
         stream = stream->next) {
        s32 event_code = 0;
        intptr_t event_param1 = 0;
        intptr_t event_param2 = 0;

        while (stream->media_event->lpVtbl->GetEvent(
                   stream->media_event, &event_code, &event_param1, &event_param2, 0) >= 0) {
            stream->media_event->lpVtbl->FreeEventParams(
                stream->media_event, event_code, event_param1, event_param2);
            if (event_code == K22_DSHOW_EC_COMPLETE && stream->loop_flag != 0) {
                stream->media_pos->lpVtbl->put_CurrentPosition(stream->media_pos, 0.0);
            }
        }
    }
}

/* Pauses active CD audio playback and records the current MCI position. */
u32 Acknex_CdPauseImpl(void)
{
    MCI_STATUS_PARMS status_parms;
    MCIERROR mci_err;

    if ((g_aud_state_23 & K22_CD_PLAYING) != 0U &&
        (g_aud_state_23 & K22_CD_PAUSED) == 0U) {
        mciSendCommandA(g_aud_state_19, K22_MCI_CMD_PAUSE, K22_MCI_FLAG_WAIT, 0U);
        g_aud_state_23 |= K22_CD_PAUSED;

        status_parms.dwCallback = 0;
        status_parms.dwReturn = 0;
        status_parms.dwItem = K22_MCI_STATUS_POSITION;
        status_parms.dwTrack = 0;
        mci_err = mciSendCommandA(
            g_aud_state_19,
            K22_MCI_CMD_STATUS,
            K22_MCI_FLAG_WAIT | K22_MCI_FLAG_STATUS_ITEM,
            (DWORD_PTR)&status_parms
        );
        if (mci_err == 0U) {
            g_core_state_158 = (u32)status_parms.dwReturn;
            return 0U;
        }
        g_aud_state_25 = K22_CD_MCI_ERR_CODE;
        g_aud_state_27 = 0U;
        g_aud_state_26 = (u32)mci_err;
    }
    return 0U;
}

/* Counts the input and output pins exposed by a DirectShow base filter. */
s32 Acknex_CountDirectShowFilterPins(K22IBaseFilter *filter, s32 *in_pins_out, s32 *out_pins_out)
{
    K22IBaseFilterEx *filter_ex = (K22IBaseFilterEx *)filter;
    K22IEnumPins *enum_pins = NULL;
    K22IPinEx *pin = NULL;
    u32 fetched = 0U;
    HRESULT com_hr;

    if (filter == NULL || in_pins_out == NULL || out_pins_out == NULL) {
        return (s32)E_POINTER;
    }

    *in_pins_out = 0;
    *out_pins_out = 0;
    com_hr = filter_ex->lpVtbl->EnumPins(filter_ex, &enum_pins);
    if (com_hr >= 0) {
        enum_pins->lpVtbl->Reset(enum_pins);
        while (enum_pins->lpVtbl->Next(enum_pins, 1U, &pin, &fetched) == S_OK) {
            s32 pin_dir = K22_PINDIR_SENTINEL;

            com_hr = pin->lpVtbl->QueryDirection(pin, &pin_dir);
            if (pin_dir == K22_PINDIR_INPUT) {
                *in_pins_out += 1;
            } else {
                *out_pins_out += 1;
            }
            pin->lpVtbl->Release(pin);
        }
        enum_pins->lpVtbl->Release(enum_pins);
    }
    return (s32)com_hr;
}

/* Finds the index-th pin matching want_dir on a DirectShow base filter. */
s32 Acknex_FindDirectShowFilterPin(K22IBaseFilter *filter, s32 want_dir, s32 index, K22IPin **out_pin)
{
    K22IBaseFilterEx *filter_ex = (K22IBaseFilterEx *)filter;
    K22IEnumPins *enum_pins = NULL;
    K22IPinEx *pin = NULL;
    u32 fetched = 0U;
    HRESULT com_hr;
    HRESULT result_hr;

    *out_pin = NULL;
    com_hr = filter_ex->lpVtbl->EnumPins(filter_ex, &enum_pins);
    if (com_hr < 0) {
        if (enum_pins != NULL) {
            enum_pins->lpVtbl->Release(enum_pins);
        }
        return (s32)com_hr;
    }

    result_hr = E_FAIL;
    if (enum_pins->lpVtbl->Next(enum_pins, 1U, &pin, &fetched) == S_OK) {
        s32 remaining = index;

        do {
            s32 pin_dir = K22_PINDIR_SENTINEL;

            pin->lpVtbl->QueryDirection(pin, &pin_dir);
            if (pin_dir == want_dir) {
                if (remaining == 0) {
                    *out_pin = (K22IPin *)pin;
                    result_hr = S_OK;
                    break;
                }
                remaining -= 1;
            }
            pin->lpVtbl->Release(pin);
        } while (enum_pins->lpVtbl->Next(enum_pins, 1U, &pin, &fetched) == S_OK);
    }

    if (enum_pins != NULL) {
        enum_pins->lpVtbl->Release(enum_pins);
    }
    return (s32)result_hr;
}

/* Schedules and evaluates DirectShow video sample presentation timing against the reference clock. */
HRESULT Acknex_SyncDirectShowVideoSampleClock(
    K22VideoClockRenderer *self,
    K22IMediaSample *sample,
    s64 *start_time,
    s64 *end_time)
{
    s64 ref_now = 0;
    s64 ref_elapsed;
    s64 delta_64;
    s32 tr_late;
    s32 frame_dur;
    s32 dur_tolerance;
    HRESULT schedule_hr;
    bool is_sync;
    s32 earliness_delta;
    s32 next_wait_avg;
    s64 since_last_render;
    s32 clamped_delta;
    bool skip_sample;
    bool should_draw;

    if (*start_time >= K22_CLOCK_PRE_ROLL_100NS) {
        *start_time -= K22_CLOCK_PRE_ROLL_100NS;
        *end_time -= K22_CLOCK_PRE_ROLL_100NS;
    }

    self->last_start_time = *start_time;
    self->clock->lpVtbl->GetTime(self->clock, &ref_now);
    ref_elapsed = ref_now - self->start_time;
    delta_64 = ref_elapsed - *start_time;

    if (delta_64 < K22_CLOCK_MIN_LATE_100NS) {
        tr_late = (s32)K22_CLOCK_MIN_LATE_100NS;
    } else if (delta_64 > K22_CLOCK_MAX_LATE_100NS) {
        tr_late = (s32)K22_CLOCK_MAX_LATE_100NS;
    } else {
        tr_late = (s32)delta_64;
    }

    schedule_hr = self->lpVtbl->ScheduleSampleWorker(self, (s64)tr_late, ref_elapsed);
    self->sample_schedule_valid = (schedule_hr == S_OK) ? 1 : 0;

    frame_dur = (s32)(*end_time - *start_time);
    dur_tolerance = self->frame_duration_prev / 32;
    if (frame_dur > self->frame_duration_prev + dur_tolerance ||
        frame_dur < self->frame_duration_prev - dur_tolerance) {
        self->frame_duration = frame_dur;
        self->frame_duration_prev = frame_dur;
    }

    is_sync = ((self->sample_schedule_valid != 0 &&
                sample->lpVtbl->CheckSampleSync(sample) == S_OK) ||
               self->consecutive_late == -1);

    if (tr_late <= 0) {
        if (tr_late < self->frame_earliness || is_sync) {
            self->frame_earliness = tr_late;
        } else {
            self->frame_earliness -= self->frame_earliness / 8;
        }
        earliness_delta = -tr_late;
    } else {
        self->frame_earliness = 0;
        earliness_delta = 0;
    }

    next_wait_avg = (self->wait_avg * 3 + earliness_delta) / 4;
    since_last_render = ref_elapsed - self->last_render_time;
    clamped_delta = (since_last_render > K22_CLOCK_MAX_FRAME_DELTA)
                        ? (s32)K22_CLOCK_MAX_FRAME_DELTA
                        : (s32)since_last_render;

    if (self->has_audio != 0 || self->frame_duration < self->render_time * 4) {
        if (self->sample_schedule_valid != 0) {
            skip_sample = (tr_late <= frame_dur * 4);
        } else {
            skip_sample = (tr_late * 2 < frame_dur);
        }
        if (!skip_sample &&
            self->wait_avg <= K22_CLOCK_MAX_WAIT_AVG &&
            since_last_render <= K22_CLOCK_MAX_RENDER_GAP) {
            self->wait_avg = next_wait_avg;
            self->consecutive_late = -1;
            return E_FAIL;
        }
    }

    should_draw = is_sync ||
                  (self->frame_duration > frame_dur + (frame_dur / 16) &&
                   tr_late > frame_dur * -10);

    if (tr_late >= K22_CLOCK_DROP_THRESHOLD && should_draw) {
        self->wait_avg = (self->wait_avg * 3) / 4;
        self->frame_duration = (clamped_delta + self->frame_duration * 3) / 4;
        self->consecutive_late = 0;
        self->last_render_time = ref_elapsed;
        if (tr_late < self->frame_earliness) {
            self->frame_earliness = tr_late;
        }
        return S_OK;
    }

    self->consecutive_late += 1;
    self->frame_duration = frame_dur;
    {
        s32 adjust = (self->frame_earliness >= -frame_dur) ? self->frame_earliness : -frame_dur;
        HRESULT draw_hr;

        *start_time += (s64)adjust;
        self->wait_avg = next_wait_avg;
        draw_hr = (tr_late < 0) ? S_FALSE : S_OK;
        self->last_render_time = (draw_hr == S_FALSE) ? *start_time : ref_elapsed;
        return draw_hr;
    }
}

/* Creates and loads a sound asset from a WAV or OGG filename. */
u32 Acknex_SndCreateImpl(const char *filename)
{
    const char *ext = Acknex_Thunk_strrchr(filename);
    s32 load_rc;

    if (k22_strcasecmp(ext, (const char *)&g_aud_state_2) != 0 &&
        k22_strcasecmp(ext, "ogg") != 0) {
        return 0U;
    }

    load_rc = CAudioMgr_CreateAndLoadSoundAsset(filename, NULL);
    return (load_rc >= 0) ? g_aud_state_13 : 0U;
}

/* Retrieves the index-th input pin on a DirectShow filter, releasing the temporary reference. */
K22IPin *Acknex_GetDirectShowFilterPin(K22IBaseFilter *filter, s32 index)
{
    K22IPin *pin = NULL;

    Acknex_FindDirectShowFilterPin(filter, K22_PINDIR_INPUT, index, &pin);
    if (pin != NULL) {
        pin->lpVtbl->Release(pin);
    }
    return pin;
}

/* Tunes volume, frequency scale, and stereo pan on an active sound handle. */
s32 Acknex_SndTuneImpl(s32 handle, var volume, var balance, s32 pan)
{
    s32 vol_scaled = 0;
    s32 pan_scaled;
    s64 freq_prod;
    s32 freq_scaled;

    if (volume != 0) {
        s32 master_vol = *(const s32 *)(uintptr_t)g_aud_state_10;
        s64 vol_prod = (s64)volume * (s64)master_vol;

        vol_scaled = (s32)((u32)(vol_prod >> 10) + (u32)((vol_prod >> 9) & 1)) >> 17;
        if (vol_scaled < 1) {
            vol_scaled = 1;
        } else if (vol_scaled > K22_SND_VOL_MAX) {
            vol_scaled = K22_SND_VOL_MAX;
        }
    }

    pan_scaled = (pan / 100) >> 4;
    if (pan_scaled < -K22_SND_PAN_MAX) {
        pan_scaled = -K22_SND_PAN_MAX;
    } else if (pan_scaled > K22_SND_PAN_MAX) {
        pan_scaled = K22_SND_PAN_MAX;
    }

    freq_prod = (s64)balance * 10;
    freq_scaled = (s32)((u32)(freq_prod >> 10) + (u32)((freq_prod >> 9) & 1));
    CAudioMgr_TuneSoundSlotByHandle(handle, vol_scaled, freq_scaled, pan_scaled);
    return 1;
}

/* Scans a DirectShow filter graph for a renderer filter whose single input pin matches media_type. */
s32 Acknex_FindGraphFilterByMediaType(
    K22IGraphBuilder *graph,
    const GUID *media_type,
    K22IBaseFilter **out_filter)
{
    K22IGraphBuilderEx *graph_ex = (K22IGraphBuilderEx *)graph;
    K22IEnumFilters *enum_filters = NULL;
    K22IBaseFilterEx *filter = NULL;
    u32 fetched = 0U;
    s32 in_pins = 0;
    s32 out_pins = 0;
    s32 found = 0;
    HRESULT com_hr;

    if (graph == NULL) {
        return (s32)E_NOINTERFACE;
    }
    if (media_type == NULL) {
        return (s32)E_POINTER;
    }
    if (out_filter != NULL) {
        *out_filter = NULL;
    }

    com_hr = graph_ex->lpVtbl->EnumFilters(graph_ex, &enum_filters);
    if (com_hr >= 0) {
        enum_filters->lpVtbl->Reset(enum_filters);
        do {
            if (enum_filters->lpVtbl->Next(enum_filters, 1U, &filter, &fetched) != S_OK) {
                break;
            }
            com_hr = Acknex_CountDirectShowFilterPins((K22IBaseFilter *)filter, &in_pins, &out_pins);
            if (com_hr < 0) {
                break;
            }
            if (in_pins == 1 && out_pins == 0) {
                K22IPinEx *pin = (K22IPinEx *)Acknex_GetDirectShowFilterPin((K22IBaseFilter *)filter, 0);
                K22AmMediaType media_desc;

                memset(&media_desc, 0, sizeof(media_desc));
                com_hr = pin->lpVtbl->ConnectionMediaType(pin, &media_desc);
                if (com_hr < 0) {
                    break;
                }
                if (memcmp(&media_desc.majortype, media_type, sizeof(GUID)) == 0) {
                    *out_filter = (K22IBaseFilter *)filter;
                    found = 1;
                } else {
                    filter->lpVtbl->Release(filter);
                }
                mw_proc_005819d0(&media_desc);
            } else {
                filter->lpVtbl->Release(filter);
            }
        } while (found == 0);
        enum_filters->lpVtbl->Release(enum_filters);
    }
    return (s32)com_hr;
}

/* Finds the audio renderer filter in a DirectShow filter graph. */
void Acknex_ConfigureVideoTextureMediaTypeRGB(K22IGraphBuilder *graph, K22IBaseFilter **out_filter)
{
    Acknex_FindGraphFilterByMediaType(graph, &k_dshow_mediatype_audio, out_filter);
}

/* Finds the video renderer filter in a DirectShow filter graph. */
void Acknex_ConfigureVideoTextureMediaTypeAlternate(K22IGraphBuilder *graph, K22IBaseFilter **out_filter)
{
    Acknex_FindGraphFilterByMediaType(graph, &k_dshow_mediatype_video, out_filter);
}

/* Stops and releases all COM interfaces attached to a DirectShow video/audio stream. */
void Acknex_ReleaseDirectShowGraph(K22MediaStream *stream)
{
    if (stream->media_control != NULL) {
        K22IMediaControl *media_control = stream->media_control;

        media_control->lpVtbl->Stop(media_control);
        if (stream->media_control != NULL) {
            K22IMediaControl *ctrl_release = stream->media_control;

            stream->media_control = NULL;
            ctrl_release->lpVtbl->Release(ctrl_release);
        }
    }

    if (stream->media_event != NULL) {
        K22IMediaEventEx *media_event = stream->media_event;

        media_event->lpVtbl->SetNotifyWindow(media_event, 0, 0, 0);
        if (stream->media_event != NULL) {
            K22IMediaEventEx *evt_release = stream->media_event;

            stream->media_event = NULL;
            evt_release->lpVtbl->Release(evt_release);
        }
    }

    if (stream->media_pos != NULL) {
        K22IMediaPosition *media_pos = stream->media_pos;

        stream->media_pos = NULL;
        media_pos->lpVtbl->Release(media_pos);
    }

    if (stream->basic_audio != NULL) {
        K22IBasicAudio *basic_audio = stream->basic_audio;

        stream->basic_audio = NULL;
        basic_audio->lpVtbl->Release(basic_audio);
    }

    if (stream->graph != NULL) {
        K22IGraphBuilder *graph = stream->graph;

        stream->graph = NULL;
        graph->lpVtbl->Release(graph);
    }

    if (stream->renderer != NULL && stream->renderer->active_flag != 0U) {
        CRenderEngine_ReleaseSharedIndexBuffer();
    }
}

/* Allocates and initializes the default camera VIEW with standard arc, fog, and clip defaults. */
AcknexTypesVIEW *Acknex_InitDefaultCameraView(const char *name)
{
    AcknexTypesVIEW *view = Acknex_AllocateObjectHeader(
        name,
        K22_VIEW_SYM_TYPE,
        K22_VIEW_HANDLE_TAG,
        K22_VIEW_STRUCT_BYTES,
        (void **)&g_view_list_head
    );

    g_core_state_155 = (u32)(uintptr_t)view;
    view->aspect = 0x00000400;
    view->alpha = 0x0000C8DF;
    view->arc = 0x0000F0DF;
    view->fog = 0x000078DF;
    view->fog_start = 0x000190DF;
    view->fog_end = 0x000FA0DF;
    view->clip_near = 0x000028DF;
    view->clip_far = 0x030D40DF;
    if (g_ren_state_23 == 0U) {
        g_ren_state_23 = g_core_state_155;
    }
    return (AcknexTypesVIEW *)(uintptr_t)g_core_state_155;
}

#ifndef K22_AUDIO_AUDIO_DSOUND_H
#define K22_AUDIO_AUDIO_DSOUND_H

/* =========================================================================
 * Kabus 22 DirectSound Primary Device, 3D Listener/Buffers & Spatialization
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_DS_CALL __stdcall
#else
#define K22_DS_CALL
#endif

/* DirectSound cooperative levels, buffer capabilities & status flags */
#define K22_DSSCL_PRIORITY             2U
#define K22_DSBCAPS_PRIMARYBUFFER      0x00000001U
#define K22_DSBCAPS_LOCSOFTWARE        0x00000008U
#define K22_DSBCAPS_CTRL3D             0x00000010U
#define K22_DSBSTATUS_PLAYING          0x00000001U
#define K22_DSBPLAY_LOOPING            0x00000001U
#define K22_DS3D_IMMEDIATE             0U
#define K22_DS3D_DEFERRED              1U
#define K22_DS3DMODE_NORMAL            0U
#define K22_DS3DMODE_HEADRELATIVE      1U

/* Sound sample state & mode flags */
#define K22_SND_FLAG_PLAYING           0x00000001U
#define K22_SND_FLAG_PAUSED            0x00000002U
#define K22_SND_FLAG_UPLOADED          0x00000004U
#define K22_SND_FLAG_LOOP              0x00000100U
#define K22_SND_FLAG_DISABLE_3D        0x00000200U
#define K22_SND_FLAG_MODE_MASK         0x0000FF00U
#define K22_SND_FLAG_ERROR             0x00010000U
#define K22_SND_FLAG_LOADED            0x01000000U
#define K22_SND_FLAG_VALID             0x80000000U

/* Audio init mode & error codes */
#define K22_AUD_MODE_DISABLE           0x40U
#define K22_AUD_MODE_ENABLE_MASK       0x28U
#define K22_AUD_ERR_NO_DEVICE          0x45U
#define K22_AUD_ERR_DSOUND_INIT        0x46U
#define K22_AUD_ERR_DSOUND_FAIL        0x48U
#define K22_AUD_ERR_LOAD_FAIL          0x6AU

#define K22_DS_MAX_HW_CHANNELS         32
#define K22_DS_DRIVER_NAME_LEN         64
#define K22_DS_VOL_TABLE_MAX_IDX       63
#define K22_DS_VOL_CLEAR_BIT_MASK      0xFFFFFFFEU
#define K22_DS_ATTEN_MIN_DIST_FACTOR   0.05f
#define K22_DS_LISTENER_DIST_FACTOR    0.025f
#define K22_DS_HEAD_REL_Z              0.2f
#define K22_DS_HEAD_REL_PAN_SCALE      0.01
#define K22_DS_VEL_DT_MIN              0.001
#define K22_DS_RANGE_SCALE             0.7
#define K22_DS_DEG_TO_RAD_PI           3.14159
#define K22_DS_DEG_HALF_CIRCLE         180.0

#pragma pack(push, 1)

typedef struct AudioDsoundK22WaveFormatEx {
    u16 format_tag;
    u16 channels;
    u32 samples_per_sec;
    u32 avg_bytes_per_sec;
    u16 block_align;
    u16 bits_per_sample;
    u16 cb_size;
} AudioDsoundK22WaveFormatEx;

#pragma pack(pop)

#pragma pack(push, 4)

typedef struct K22DsGuid {
    u32 data1;
    u16 data2;
    u16 data3;
    u8  data4[8];
} K22DsGuid;

typedef struct K22DsDeviceDesc {
    K22DsGuid guid;
    char      driver_name[K22_DS_DRIVER_NAME_LEN];
} K22DsDeviceDesc;

typedef struct K22DsBufferDesc {
    u32              size;
    u32              flags;
    u32              buffer_bytes;
    u32              reserved;
    AudioDsoundK22WaveFormatEx *wave_format;
    K22DsGuid        guid_3d_algorithm;
} K22DsBufferDesc;

typedef struct K22DsCaps {
    u32 size;
    u32 flags;
    u32 min_secondary_sample_rate;
    u32 max_secondary_sample_rate;
    u32 primary_buffers;
    u32 max_hw_mixing_all_buffers_unused;
    u32 max_hw_mixing_static_buffers;
    u32 max_hw_mixing_streaming_buffers;
    u32 free_hw_mixing_all_buffers;
    u32 free_hw_mixing_static_buffers;
    u32 free_hw_mixing_streaming_buffers;
    u32 max_hw_mixing_all_buffers;
    u32 max_hw_3d_static_buffers;
    u32 max_hw_3d_streaming_buffers;
    u32 free_hw_3d_buffers;
    u32 free_hw_3d_static_buffers;
    u32 free_hw_3d_streaming_buffers;
    u32 total_hw_mem_bytes;
    u32 free_hw_mem_bytes;
    u32 max_contig_free_hw_mem_bytes;
    u32 unlock_transfer_rate_hw_buffers;
    u32 play_cpu_overhead_sw_buffers;
    u32 reserved1;
    u32 reserved2;
} K22DsCaps;

typedef struct K22Ds3dBuffer {
    u32      size;
    K22Vec3f position;
    K22Vec3f velocity;
    u32      inside_cone_angle;
    u32      outside_cone_angle;
    K22Vec3f cone_orientation;
    s32      cone_outside_volume;
    f32      min_distance;
    f32      max_distance;
    u32      mode;
} K22Ds3dBuffer;

typedef struct K22Ds3dListener {
    u32      size;
    K22Vec3f position;
    K22Vec3f velocity;
    K22Vec3f orient_front;
    K22Vec3f orient_top;
    f32      distance_factor;
    f32      rolloff_factor;
    f32      doppler_factor;
} K22Ds3dListener;

#pragma pack(pop)

/* DirectSound COM interfaces (x86 vtable layout) */
typedef struct K22IDirectSound K22IDirectSound;
typedef struct AudioDsoundK22IDirectSoundBuffer K22IDirectSoundBuffer;
typedef struct AudioDsoundK22IDirectSound3DBuffer K22IDirectSound3DBuffer;
typedef struct K22IDirectSound3DListener K22IDirectSound3DListener;

typedef struct K22IDirectSoundVtbl {
    s32 (K22_DS_CALL *QueryInterface)(K22IDirectSound *self, const K22DsGuid *riid, void **ppv);
    u32 (K22_DS_CALL *AddRef)(K22IDirectSound *self);
    u32 (K22_DS_CALL *Release)(K22IDirectSound *self);
    s32 (K22_DS_CALL *CreateSoundBuffer)(
        K22IDirectSound *self,
        const K22DsBufferDesc *desc,
        K22IDirectSoundBuffer **out_buf,
        void *unk_outer
    );
    s32 (K22_DS_CALL *GetCaps)(K22IDirectSound *self, K22DsCaps *caps);
    s32 (K22_DS_CALL *DuplicateSoundBuffer)(
        K22IDirectSound *self,
        K22IDirectSoundBuffer *src,
        K22IDirectSoundBuffer **dst
    );
    s32 (K22_DS_CALL *SetCooperativeLevel)(K22IDirectSound *self, K22Hwnd hwnd, u32 level);
} K22IDirectSoundVtbl;

struct K22IDirectSound {
    const K22IDirectSoundVtbl *lpVtbl;
};

typedef struct AudioDsoundK22IDirectSoundBufferVtbl {
    s32 (K22_DS_CALL *QueryInterface)(K22IDirectSoundBuffer *self, const K22DsGuid *riid, void **ppv);
    u32 (K22_DS_CALL *AddRef)(K22IDirectSoundBuffer *self);
    u32 (K22_DS_CALL *Release)(K22IDirectSoundBuffer *self);
    s32 (K22_DS_CALL *GetCaps)(K22IDirectSoundBuffer *self, void *caps);
    s32 (K22_DS_CALL *GetCurrentPosition)(K22IDirectSoundBuffer *self, u32 *play_cursor, u32 *write_cursor);
    s32 (K22_DS_CALL *GetFormat)(K22IDirectSoundBuffer *self, AudioDsoundK22WaveFormatEx *fmt, u32 size_alloc, u32 *size_written);
    s32 (K22_DS_CALL *GetVolume)(K22IDirectSoundBuffer *self, s32 *volume);
    s32 (K22_DS_CALL *GetPan)(K22IDirectSoundBuffer *self, s32 *pan);
    s32 (K22_DS_CALL *GetFrequency)(K22IDirectSoundBuffer *self, u32 *freq);
    s32 (K22_DS_CALL *GetStatus)(K22IDirectSoundBuffer *self, u32 *status);
    s32 (K22_DS_CALL *Initialize)(K22IDirectSoundBuffer *self, K22IDirectSound *ds, const K22DsBufferDesc *desc);
    s32 (K22_DS_CALL *Lock)(
        K22IDirectSoundBuffer *self,
        u32 offset,
        u32 bytes,
        void **audio_ptr1,
        u32 *audio_bytes1,
        void **audio_ptr2,
        u32 *audio_bytes2,
        u32 flags
    );
    s32 (K22_DS_CALL *Play)(K22IDirectSoundBuffer *self, u32 reserved1, u32 priority, u32 flags);
    s32 (K22_DS_CALL *SetCurrentPosition)(K22IDirectSoundBuffer *self, u32 new_position);
    s32 (K22_DS_CALL *SetFormat)(K22IDirectSoundBuffer *self, const AudioDsoundK22WaveFormatEx *fmt);
    s32 (K22_DS_CALL *SetVolume)(K22IDirectSoundBuffer *self, s32 volume);
    s32 (K22_DS_CALL *SetPan)(K22IDirectSoundBuffer *self, s32 pan);
    s32 (K22_DS_CALL *SetFrequency)(K22IDirectSoundBuffer *self, u32 freq);
    s32 (K22_DS_CALL *Stop)(K22IDirectSoundBuffer *self);
    s32 (K22_DS_CALL *Unlock)(
        K22IDirectSoundBuffer *self,
        void *audio_ptr1,
        u32 audio_bytes1,
        void *audio_ptr2,
        u32 audio_bytes2
    );
} AudioDsoundK22IDirectSoundBufferVtbl;

struct AudioDsoundK22IDirectSoundBuffer {
    const AudioDsoundK22IDirectSoundBufferVtbl *lpVtbl;
};

typedef struct AudioDsoundK22IDirectSound3DBufferVtbl {
    s32 (K22_DS_CALL *QueryInterface)(K22IDirectSound3DBuffer *self, const K22DsGuid *riid, void **ppv);
    u32 (K22_DS_CALL *AddRef)(K22IDirectSound3DBuffer *self);
    u32 (K22_DS_CALL *Release)(K22IDirectSound3DBuffer *self);
    s32 (K22_DS_CALL *GetAllParameters)(K22IDirectSound3DBuffer *self, K22Ds3dBuffer *params);
    s32 (K22_DS_CALL *GetConeAngles)(K22IDirectSound3DBuffer *self, u32 *inside, u32 *outside);
    s32 (K22_DS_CALL *GetConeOrientation)(K22IDirectSound3DBuffer *self, K22Vec3f *orient);
    s32 (K22_DS_CALL *GetConeOutsideVolume)(K22IDirectSound3DBuffer *self, s32 *vol);
    s32 (K22_DS_CALL *GetMaxDistance)(K22IDirectSound3DBuffer *self, f32 *max_dist);
    s32 (K22_DS_CALL *GetMinDistance)(K22IDirectSound3DBuffer *self, f32 *min_dist);
    s32 (K22_DS_CALL *GetMode)(K22IDirectSound3DBuffer *self, u32 *mode);
    s32 (K22_DS_CALL *GetPosition)(K22IDirectSound3DBuffer *self, K22Vec3f *pos);
    s32 (K22_DS_CALL *GetVelocity)(K22IDirectSound3DBuffer *self, K22Vec3f *vel);
    s32 (K22_DS_CALL *SetAllParameters)(K22IDirectSound3DBuffer *self, const K22Ds3dBuffer *params, u32 apply);
    s32 (K22_DS_CALL *SetConeAngles)(K22IDirectSound3DBuffer *self, u32 inside, u32 outside, u32 apply);
    s32 (K22_DS_CALL *SetConeOrientation)(K22IDirectSound3DBuffer *self, f32 x, f32 y, f32 z, u32 apply);
    s32 (K22_DS_CALL *SetConeOutsideVolume)(K22IDirectSound3DBuffer *self, s32 vol, u32 apply);
    s32 (K22_DS_CALL *SetMaxDistance)(K22IDirectSound3DBuffer *self, f32 max_dist, u32 apply);
    s32 (K22_DS_CALL *SetMinDistance)(K22IDirectSound3DBuffer *self, f32 min_dist, u32 apply);
    s32 (K22_DS_CALL *SetMode)(K22IDirectSound3DBuffer *self, u32 mode, u32 apply);
    s32 (K22_DS_CALL *SetPosition)(K22IDirectSound3DBuffer *self, f32 x, f32 y, f32 z, u32 apply);
} AudioDsoundK22IDirectSound3DBufferVtbl;

struct AudioDsoundK22IDirectSound3DBuffer {
    const AudioDsoundK22IDirectSound3DBufferVtbl *lpVtbl;
};

typedef struct K22IDirectSound3DListenerVtbl {
    s32 (K22_DS_CALL *QueryInterface)(K22IDirectSound3DListener *self, const K22DsGuid *riid, void **ppv);
    u32 (K22_DS_CALL *AddRef)(K22IDirectSound3DListener *self);
    u32 (K22_DS_CALL *Release)(K22IDirectSound3DListener *self);
    s32 (K22_DS_CALL *GetAllParameters)(K22IDirectSound3DListener *self, K22Ds3dListener *params);
    s32 (K22_DS_CALL *GetDistanceFactor)(K22IDirectSound3DListener *self, f32 *factor);
    s32 (K22_DS_CALL *GetDopplerFactor)(K22IDirectSound3DListener *self, f32 *factor);
    s32 (K22_DS_CALL *GetOrientation)(K22IDirectSound3DListener *self, K22Vec3f *front, K22Vec3f *top);
    s32 (K22_DS_CALL *GetPosition)(K22IDirectSound3DListener *self, K22Vec3f *pos);
    s32 (K22_DS_CALL *GetRolloffFactor)(K22IDirectSound3DListener *self, f32 *factor);
    s32 (K22_DS_CALL *GetVelocity)(K22IDirectSound3DListener *self, K22Vec3f *vel);
    s32 (K22_DS_CALL *SetAllParameters)(K22IDirectSound3DListener *self, const K22Ds3dListener *params, u32 apply);
    s32 (K22_DS_CALL *SetDistanceFactor)(K22IDirectSound3DListener *self, f32 factor, u32 apply);
    s32 (K22_DS_CALL *SetDopplerFactor)(K22IDirectSound3DListener *self, f32 factor, u32 apply);
    s32 (K22_DS_CALL *SetOrientation)(
        K22IDirectSound3DListener *self,
        f32 fx,
        f32 fy,
        f32 fz,
        f32 tx,
        f32 ty,
        f32 tz,
        u32 apply
    );
    s32 (K22_DS_CALL *SetPosition)(K22IDirectSound3DListener *self, f32 x, f32 y, f32 z, u32 apply);
    s32 (K22_DS_CALL *SetRolloffFactor)(K22IDirectSound3DListener *self, f32 factor, u32 apply);
    s32 (K22_DS_CALL *SetVelocity)(K22IDirectSound3DListener *self, f32 x, f32 y, f32 z, u32 apply);
    s32 (K22_DS_CALL *CommitDeferredSettings)(K22IDirectSound3DListener *self);
} K22IDirectSound3DListenerVtbl;

struct K22IDirectSound3DListener {
    const K22IDirectSound3DListenerVtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22SoundSample {
    void (*play)(struct K22SoundSample *sample);
    void (*stop)(struct K22SoundSample *sample);
    void *unused_op_08;
    void (*set_volume_pan)(struct K22SoundSample *sample, s32 vol_idx, s32 pan);
    u32 (*query_state)(struct K22SoundSample *sample, u32 mask);
    void (*set_loop)(struct K22SoundSample *sample, u32 loop_flags);
    s32 (*user_data_op)(struct K22SoundSample *sample, s32 new_val);
    u32                        flags;
    K22IDirectSoundBuffer     *ds_buffer;
    K22IDirectSound3DBuffer   *ds_3d_buffer;
    s32                        attenuation;
    s32                        volume_index;
    K22DsBufferDesc           *ds_desc;
    AudioDsoundK22WaveFormatEx           *wave_fmt;
    u32                        play_timestamp;
    void                      *pcm_data;
    s32                        user_data;
    struct K22SoundSample     *next;
} K22SoundSample;

typedef struct K22AudioChannelSlot {
    u8                       pad_0x00[0x20];
    K22IDirectSoundBuffer   *ds_buffer;
    K22IDirectSound3DBuffer *ds_3d_buffer;
    u8                       pad_0x28[0x18];
    s32                      channel_handle;
    u32                      pad_0x44;
} K22AudioChannelSlot;

typedef struct K22RenderEntityAudioInfo {
    u8       pad_0x00[0x08];
    K22Vec3f world_pos;
    u8       pad_0x14[0x40];
    f32      curr_time;
    f32      prev_time;
    K22Vec3f curr_pos;
    K22Vec3f prev_pos;
} K22RenderEntityAudioInfo;

typedef struct K22EntitySoundSlotView {
    u32                       reserved_00[3];
    f32                       volume;
    u32                       reserved_10[3];
    f32                       max_distance;
    u32                       reserved_20;
    s32                       channel_handle;
    AcknexTypesSOUND                    *sound;
    K22RenderEntityAudioInfo *entity_info;
} K22EntitySoundSlotView;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22DsDeviceDesc) == 0x50, "K22DsDeviceDesc must be 0x50 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(AudioDsoundK22WaveFormatEx) == 0x12, "K22WaveFormatEx must be 0x12 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22DsBufferDesc) == 0x24, "K22DsBufferDesc must be 0x24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22DsCaps) == 0x60, "K22DsCaps must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22DsCaps, max_hw_mixing_all_buffers) == 0x2C, "K22DsCaps.max_hw_mixing_all_buffers mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DsCaps, free_hw_3d_buffers) == 0x38, "K22DsCaps.free_hw_3d_buffers mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22Ds3dBuffer) == 0x40, "K22Ds3dBuffer must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Ds3dListener) == 0x40, "K22Ds3dListener must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22SoundSample) == 0x48, "K22SoundSample must be 0x48 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22AudioChannelSlot) == 0x48, "K22AudioChannelSlot must be 0x48 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22AudioChannelSlot, ds_3d_buffer) == 0x24, "K22AudioChannelSlot.ds_3d_buffer mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AudioChannelSlot, channel_handle) == 0x40, "K22AudioChannelSlot.channel_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntityAudioInfo, world_pos) == 0x08, "K22RenderEntityAudioInfo.world_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntityAudioInfo, curr_time) == 0x54, "K22RenderEntityAudioInfo.curr_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntityAudioInfo, curr_pos) == 0x5C, "K22RenderEntityAudioInfo.curr_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntityAudioInfo, prev_pos) == 0x68, "K22RenderEntityAudioInfo.prev_pos mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntitySoundSlotView) == 0x30, "K22EntitySoundSlotView must be 0x30 bytes");

typedef s32 (K22_DS_CALL *K22DsEnumCallbackA)(
    const K22DsGuid *guid,
    const char *description,
    const char *module_name,
    void *context
);

s32  K22_DS_CALL DirectSoundCreate(const K22DsGuid *guid, void **out_ds, void *unk_outer);
s32  K22_DS_CALL DirectSoundEnumerateA(K22DsEnumCallbackA callback, void *context);

extern K22Vec3f g_listener_pos;

void CAudioMgr_ReleaseDirectSound(void);
void CAudioMgr_PlayDirectSoundBuffer(K22SoundSample *sample);
f32  CAudioMgr_ComputeManhattanDistanceToListener(const K22Vec3f *pos);
bool CAudioMgr_SetSound3DPositionAndRange(
    s32 channel_index,
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    f32 max_distance
);
u32  CAudioMgr_UpdateDirectSound3DListener(
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    const K22Vec3f *dir
);
u32  CAudioMgr_CreateAndUploadDirectSoundBuffer(K22SoundSample *sample, u32 flags);
u32  CAudioMgr_InitDirectSoundPrimaryDevice(K22Hwnd hwnd, u8 mode_flags);
void CAudioMgr_UpdateEntitySoundSpatialization(K22EntitySoundSlotView *slot);

/* Cross-module prototypes */
void CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale);
void CAudioMgr_StopAndRewindMediaStream(K22SoundSample *sample);
u32  CAudioMgr_QuerySoundBufferStateFlags(K22SoundSample *sample, u32 mask);
void CAudioMgr_AllocateSoundVoiceWithStealing(K22SoundSample *sample);
s32  CAudioMgr_PlayOrUpdateSoundChannel(
    AcknexTypesSOUND *sound,
    s32 channel_handle,
    var volume,
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    f32 max_distance,
    u32 sound_flags
);

#endif /* K22_AUDIO_AUDIO_DSOUND_H */

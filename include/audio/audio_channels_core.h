#ifndef K22_AUDIO_AUDIO_CHANNELS_CORE_H
#define K22_AUDIO_AUDIO_CHANNELS_CORE_H

/* =========================================================================
 * DirectSound Channel Array, Sample Voice Slots & Memory Stream Readers
 * ========================================================================= */

#include "engine_globals.h"
#include "types/win32_d3d.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_AUDIO_COM_CALL __stdcall
#else
#define K22_AUDIO_COM_CALL
#endif

#define K22_AUDIO_CAP_DSOUND_OK        0x00000229U
#define K22_AUDIO_FLAG_PLAYING         0x00000001U
#define K22_AUDIO_FLAG_PAUSED          0x00000002U
#define K22_AUDIO_FLAG_UPLOADED        0x00000004U
#define K22_AUDIO_FLAG_LOOPING         0x00000100U
#define K22_AUDIO_FLAG_3D              0x00000200U
#define K22_AUDIO_FLAG_SUB_MASK        0x0000FF00U
#define K22_AUDIO_FLAG_TYPE_MASK       0x00FF0000U
#define K22_AUDIO_FLAG_CAN_STEAL       0x01000000U
#define K22_AUDIO_FLAG_LOADED          0x80000000U
#define K22_AUDIO_FLAG_LOWBYTE_MASK    0x000000FFU
#define K22_AUDIO_FLAG_MODE_MASK       (K22_AUDIO_FLAG_LOOPING | K22_AUDIO_FLAG_3D)
#define K22_AUDIO_FLAG_STOP_BITS       (K22_AUDIO_FLAG_PLAYING | K22_AUDIO_FLAG_PAUSED)

#define K22_DSB_STATUS_PLAYING         0x00000001U
#define K22_DSB_FREQ_MIN_HZ            100.0f
#define K22_DSB_FREQ_MAX_HZ            100000.0f

typedef struct K22IDirectSoundBuffer K22IDirectSoundBuffer;
typedef struct K22IDirectSoundBufferVtbl {
    s32  (K22_AUDIO_COM_CALL *QueryInterface)(K22IDirectSoundBuffer *self, const void *riid, void **ppv);
    u32  (K22_AUDIO_COM_CALL *AddRef)(K22IDirectSoundBuffer *self);
    u32  (K22_AUDIO_COM_CALL *Release)(K22IDirectSoundBuffer *self);
    void *reserved_0c[6];
    s32  (K22_AUDIO_COM_CALL *GetStatus)(K22IDirectSoundBuffer *self, u32 *status_out);
    void *reserved_28[2];
    s32  (K22_AUDIO_COM_CALL *Play)(K22IDirectSoundBuffer *self, u32 reserved1, u32 priority, u32 flags);
    s32  (K22_AUDIO_COM_CALL *SetCurrentPosition)(K22IDirectSoundBuffer *self, u32 new_pos);
    void *reserved_38[3];
    s32  (K22_AUDIO_COM_CALL *SetFrequency)(K22IDirectSoundBuffer *self, u32 frequency);
    s32  (K22_AUDIO_COM_CALL *Stop)(K22IDirectSoundBuffer *self);
} K22IDirectSoundBufferVtbl;
struct K22IDirectSoundBuffer {
    const K22IDirectSoundBufferVtbl *lpVtbl;
};

typedef struct K22IDirectSound3DBuffer K22IDirectSound3DBuffer;
typedef struct K22IDirectSound3DBufferVtbl {
    s32 (K22_AUDIO_COM_CALL *QueryInterface)(K22IDirectSound3DBuffer *self, const void *riid, void **ppv);
    u32 (K22_AUDIO_COM_CALL *AddRef)(K22IDirectSound3DBuffer *self);
    u32 (K22_AUDIO_COM_CALL *Release)(K22IDirectSound3DBuffer *self);
} K22IDirectSound3DBufferVtbl;
struct K22IDirectSound3DBuffer {
    const K22IDirectSound3DBufferVtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22WaveFormatEx {
    u16 format_tag;
    u16 channels;
    u32 samples_per_sec;
    u32 avg_bytes_per_sec;
    u16 block_align;
    u16 bits_per_sample;
    u16 extra_size;
} K22WaveFormatEx;

typedef struct K22MemoryAudioStream {
    u32       total_size;
    u32       read_pos;
    const u8 *data;
} K22MemoryAudioStream;

typedef struct K22SoundVoice K22SoundVoice;
typedef void (*K22VoiceVoidFn)(K22SoundVoice *voice);
typedef void (*K22VoiceSetVolPanFn)(K22SoundVoice *voice, s32 volume, s32 pan);
typedef u32  (*K22VoiceQueryFlagsFn)(K22SoundVoice *voice, u32 mask);
typedef void (*K22VoiceUpdateFlagsFn)(K22SoundVoice *voice, u32 flags);
typedef s32  (*K22VoiceHandleFn)(K22SoundVoice *voice, s32 handle);

struct K22SoundVoice {
    K22VoiceVoidFn           play_fn;
    K22VoiceVoidFn           stop_fn;
    K22VoiceVoidFn           fn_08;
    K22VoiceSetVolPanFn      set_vol_pan_fn;
    K22VoiceQueryFlagsFn     query_flags_fn;
    K22VoiceUpdateFlagsFn    update_flags_fn;
    K22VoiceHandleFn         get_or_set_handle_fn;
    u32                      flags;
    K22IDirectSoundBuffer   *ds_buffer;
    K22IDirectSound3DBuffer *ds_3d_buffer;
    u32                      aux_a;
    u32                      aux_b;
    void                    *ds_buffer_desc;
    K22WaveFormatEx         *wave_format;
    u32                      play_timestamp;
    void                    *pcm_data;
    s32                      owner_handle;
    K22SoundVoice           *next_or_source;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22SoundVoice) == 0x48, "K22SoundVoice must be 0x48 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, flags) == 0x1C, "K22SoundVoice.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, ds_buffer) == 0x20, "K22SoundVoice.ds_buffer mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, ds_3d_buffer) == 0x24, "K22SoundVoice.ds_3d_buffer mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, ds_buffer_desc) == 0x30, "K22SoundVoice.ds_buffer_desc mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, wave_format) == 0x34, "K22SoundVoice.wave_format mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, play_timestamp) == 0x38, "K22SoundVoice.play_timestamp mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, pcm_data) == 0x3C, "K22SoundVoice.pcm_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, owner_handle) == 0x40, "K22SoundVoice.owner_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SoundVoice, next_or_source) == 0x44, "K22SoundVoice.next_or_source mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirectSoundBufferVtbl, GetStatus) == 0x24, "IDirectSoundBuffer.GetStatus mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirectSoundBufferVtbl, Play) == 0x30, "IDirectSoundBuffer.Play mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirectSoundBufferVtbl, SetCurrentPosition) == 0x34, "IDirectSoundBuffer.SetCurrentPosition mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirectSoundBufferVtbl, SetFrequency) == 0x44, "IDirectSoundBuffer.SetFrequency mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirectSoundBufferVtbl, Stop) == 0x48, "IDirectSoundBuffer.Stop mismatch");

/* Cross-module declarations */
void Acknex_DestructVideoRendererFilter(void *self);
void CAudioMgr_AllocateSoundVoiceWithStealing(K22SoundVoice *voice);

/* Module functions */
u32   CAudioMgr_GetClientRenderTargetCapabilityCode(void);
void  CAudioMgr_StopAndRewindMediaStream(K22SoundVoice *voice);
u32  *CAudioMgr_FindDwordPatternInBuffer(const void *buffer, u32 pattern, u32 byte_limit);
u32   CAudioMgr_QuerySoundBufferStateFlags(K22SoundVoice *voice, u32 mask);
void  CAudioMgr_InsertTrackedResourceNode(K22SoundVoice *voice);
void  CAudioMgr_RemoveTrackedResourceNode(K22SoundVoice *voice);
u32   CAudioMgr_StopSoundChannel(s32 channel_idx);
void  CAudioMgr_ReleaseMeshBuffers(K22SoundVoice *voice);
s32   CAudioMgr_FindSoundChannelIndex(s32 handle);
u32   CAudioMgr_ReadMemoryStream(void *dst_buf, u32 elem_size, u32 elem_count, K22MemoryAudioStream *stream);
void  CAudioMgr_SndStopallImpl(void);
void  CAudioMgr_ReleaseMeshBuffersForOwner(K22SoundVoice *owner_sample);
u32   CAudioMgr_SetSoundChannelParameters(s32 channel_idx, s32 volume, s32 freq_scale, s32 pan);
void *CAudioMgr_ScalarDeletingDtor_VideoRendererFilter(void *self, u8 delete_flags);
void  CAudioMgr_StopSoundImpl(s32 handle);
s32   CAudioMgr_TuneSoundSlotByHandle(s32 handle, s32 volume, s32 freq_scale, s32 pan);
s32   CAudioMgr_GetSoundChannelSlotEntry(s32 handle, K22SoundVoice **out_slot);
void  CAudioMgr_ResetMeshBufferDispatch(K22SoundVoice *voice);

#endif /* K22_AUDIO_AUDIO_CHANNELS_CORE_H */

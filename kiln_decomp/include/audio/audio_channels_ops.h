#ifndef K22_AUDIO_AUDIO_CHANNELS_OPS_H
#define K22_AUDIO_AUDIO_CHANNELS_OPS_H

/* =========================================================================
 * DirectSound Channel Allocation, Sample Loading, Playback & 3D Spatialization
 * ========================================================================= */

#include "engine_globals.h"
#include "audio/audio_channels_core.h"
#include "script/vm_runtime_ops.h"
#include "script/wdl_parser_core.h"

#define K22_SOUND_SAMPLE_SLOT_INIT      0x80000000U
#define K22_SOUND_HANDLE_BASE           0x06000001
#define K22_SOUND_SYM_TYPE              10
#define K22_SOUND_WAV_TYPE              2
#define K22_SOUND_OGG_TYPE              5
#define K22_SOUND_PLAYING_VAR           0x00000400U
#define K22_SOUND_LOOPING_FLAG          0x00000001U
#define K22_SOUND_TRACK_FLAG            0x00000002U
#define K22_SOUND_3D_FLAG               0x00000002U
#define K22_SOUND_TRACK_SLOTS           8
#define K22_SOUND_ERR_MAX_TRACKED       0x0549
#define K22_SOUND_VOL_MAX               63
#define K22_SOUND_PAN_MAX               63
#define K22_SOUND_STEAL_ALLOC_FLAGS     8U

#define K22_SUBSYS_DSOUND_ACTIVE        0x00000020U
#define K22_SUBSYS_DINPUT_ACTIVE        0x00000200U
#define K22_SUBSYS_MIXER_ACTIVE         0x00000800U
#define K22_SUBSYS_CDAUDIO_ACTIVE       0x00001000U

#define K22_ENTITY_LOCAL_TYPE_MASK      0xFFF00000U
#define K22_ENTITY_LOCAL_TYPE_TAG       0x05000000U
#define K22_ENTITY_NOSEND_SOUND_MASK    0x00009000
#define K22_ENTITY_NET_EVENT_SOUND      5
#define K22_ENTITY_SOUND_MAX_DIST_MUL   10.0f
#define K22_ENTITY_SOUND_MAX_VOL        100.0f
#define K22_ENTITY_SOUND_NET_RANGE_MAX  2000.0f

#define K22_AUDIO_SILENT_FLAG           0x00000008U
#define K22_AUDIO_SUPPRESS_WARN_FLAG    0x00000004U
#define K22_DSOUND_DEFAULT_CHANNELS     0x20

#pragma pack(push, 4)

typedef struct K22VmEntityRenderSlot {
    u32      render_slot[2];
    K22Vec3f world_pos_f;
    K22Vec3f world_angles_f;
    K22Vec3f world_scale_f;
} K22VmEntityRenderSlot;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntityRenderSlot, world_pos_f) == 0x08, "K22VmEntityRenderSlot.world_pos_f mismatch");

/* Cross-module declarations (grounded in config/symbol_addrs.txt) */
extern s32 g_video_free_mem_kb;

void        Acknex_CloseActiveSession(void);
void        Acknex_FatalErrorAbort(u32 err_code, u32 err_subcode, u32 err_extra);
u8         *Acknex_Thunk_FileLoadImpl(const char *filename, u32 *out_size);
const char *Acknex_Thunk_strrchr(const char *str);
u32         Acknex_MaskObjectHandleId(const void *obj);

void        CAcknexApp_ShutdownDirectInputDevice(void);
s32         CAcknexApp_InitDirectInput(u32 hwnd_or_inst);

s32         CAudioMgr_OpenAudioMixer(void);
void        CAudioMgr_CloseAudioMixer(void);
s32         CAudioMgr_OpenCdAudioDevice(u32 window_handle);
void        CAudioMgr_CloseCdAudioDevice(void);
s32         CAudioMgr_InitDirectSoundPrimaryDevice(u32 window_handle, s32 channel_count);
void        CAudioMgr_ReleaseDirectSound(void);
s32         CAudioMgr_CreateAndUploadDirectSoundBuffer(K22SoundVoice *voice, u32 flags);
bool        CAudioMgr_SetSound3DPositionAndRange(s32 channel_idx, const K22Vec3f *pos, const K22Vec3f *vel, f32 max_distance);
f32         CAudioMgr_ComputeManhattanDistanceToListener(const K22Vec3f *pos);
void        CAudioMgr_UpdateEntitySoundSpatialization(K22EntitySoundSlot *slot);
s32         CAudioMgr_LoadRiffWaveBufferToSoundSample(K22SoundVoice *voice, const u8 *data, s32 size, s32 flags);
s32         CAudioMgr_DecodeOggVorbisBufferToSoundSample(K22SoundVoice *voice, const u8 *data, s32 size, s32 flags);

void        CWorldEntityMgr_CheckFlushClientBuffer(u32 a, u32 b);
void        CWorldEntityMgr_WriteNetBufferByte(CWorldEntityMgr *mgr, s32 value);
void        CWorldEntityMgr_WriteNetBufferInt16(CWorldEntityMgr *mgr, s32 value);
void        CWorldEntityMgr_WriteNetBufferInt32(CWorldEntityMgr *mgr, s32 value);
void        CWorldEntityMgr_WriteQuantizedNetByte(CWorldEntityMgr *mgr, var value, f32 max_val);

/* Module functions */
s32            CAudioMgr_IsSoundChannelPlaying(s32 handle);
void           CAudioMgr_ResetSoundChannelSlot(K22SoundVoice *voice);
s32            CAudioMgr_PlaySoundOnAvailableDSoundChannel(K22SoundVoice *sample, s32 handle, s32 volume, s32 pan, u32 flags);
u32            CAudioMgr_SndPlayingImpl(s32 handle);
void           CAudioMgr_StopAndReleaseSoundSample(K22SoundVoice *sample);
K22SoundVoice *CAudioMgr_AllocateSoundChannelInstance(void);
void           CAudioMgr_ReleaseLoadedSoundSampleIfValid(K22SoundVoice *sample);
u32            CAudioMgr_ShutdownAudioAndInputSubsystems(void);
u32            CAudioMgr_FreeSoundResource(K22SoundVoice *sample);
void           CAudioMgr_AllocateSoundVoiceWithStealing(K22SoundVoice *voice);
s32            CAudioMgr_PlayOrUpdateSoundChannel(AcknexTypesSOUND *sound, s32 channel_handle, var volume, const K22Vec3f *pos, const K22Vec3f *vel, f32 max_distance, u32 sound_flags);
s32            CAudioMgr_PlaySoundOrPlayLoop(AcknexTypesSOUND *sound, s32 volume, s32 handle, s32 pan, u32 flags);
K22SoundVoice *CAudioMgr_ValidateAndResolveSoundHandle(K22SoundVoice *sample);
void           CAudioMgr_UpdateSoundChannels(void);
void           CAudioMgr_PlayEntitySoundChannel(void *entity_render_slot, AcknexTypesSOUND *sound, f32 volume_or_range, s32 channel_handle);
u32            CAudioMgr_InitAudioAndInputSubsystems(u32 app_instance, u32 window_handle);
s32            CAudioMgr_CreateAndLoadSoundAsset(const char *filename, const char *symbol_name);
s32            CAudioMgr_EntPlayloopOrEntPlaysound(AcknexTypesENTITY *entity, AcknexTypesSOUND *sound, var volume_or_range, s32 loop_flag);

#endif /* K22_AUDIO_AUDIO_CHANNELS_OPS_H */

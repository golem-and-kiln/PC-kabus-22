#ifndef K22_AUDIO_AUDIO_STREAMS_H
#define K22_AUDIO_AUDIO_STREAMS_H

/* =========================================================================
 * Kabus 22 WinMM Mixer, CD Audio, RIFF WAVE & Ogg Vorbis Stream Loaders
 * ========================================================================= */

#include "engine_globals.h"
#include "audio/audio_dsound.h"

#define WIN32_LEAN_AND_MEAN
#include "types/win32_compat.h"

#define K22_AUD_ACTIVE_STREAM_SLOTS    8
#define K22_AUD_MIXER_BUCKETS          5
#define K22_AUD_MIXER_VOL_MAX          0x03FF
#define K22_AUD_MIXER_LINEAR_SHIFT     6
#define K22_AUD_VAR_VOL_MAX            0x19000
#define K22_AUD_VOL_LUT_MAX_IDX        63
#define K22_AUD_VOL_NORM_SCALE         0.0001
#define K22_AUD_VOL_LUT_SCALE          63.0f
#define K22_CD_MIXER_VOL_SCALE         10.24

#define K22_MIXER_LINE_ACTIVE_BIT      0x01U
#define K22_MIXER_LINE_RESTORE_BIT     0x02U
#define K22_MIXER_LINE_CTRL_ACTIVE     0x04U
#define K22_MIXER_LINE_LINEAR_VOL      0x08U
#define K22_MIXER_ERR_NO_DEVS          0xCAU
#define K22_MIXER_ERR_FAILED           0xCBU
#define K22_CD_ERR_OPEN_FAILED         0xD3U
#define K22_CD_OPEN_FLAGS              0x2102U
#define K22_CD_SET_TIME_FLAGS          0x0402U
#define K22_CD_PAUSED_FLAG             0x1000U
#define K22_CD_ACTIVE_PLAY_FLAG        0x0002U
#define K22_CD_OPENED_FLAG             0x0001U

#define K22_RIFF_MAGIC_TAG             0x46464952U
#define K22_WAVE_MAGIC_TAG             0x45564157U
#define K22_FMT_MAGIC_TAG              0x20746D66U
#define K22_DATA_MAGIC_TAG             0x61746164U
#define K22_RIFF_ERR_BAD_FORMAT        0x65U
#define K22_RIFF_ERR_UNSUPPORTED       99U
#define K22_RIFF_MIN_HEADER_BYTES      0x0CU
#define K22_RIFF_MIN_FMT_BYTES         0x18U
#define K22_RIFF_FMT_SCAN_LIMIT        0x0CU
#define K22_RIFF_DATA_SCAN_LIMIT       0x2CU

#define K22_OGG_FILE_STRUCT_BYTES      0x2C0U
#define K22_OGG_SEEKABLE_OFFSET        0x58U

#pragma pack(push, 4)

typedef struct K22MixerLineState {
    u32                       reserved_00;
    u32                       reserved_04;
    s32                       max_value;
    u32                       channel_count;
    u32                       right_channel_idx;
    MIXERCONTROLDETAILS      *details;
    s32                      *saved_values;
    s32                      *current_values;
    u32                       flags;
    struct K22MixerLineState *next;
} K22MixerLineState;

typedef struct K22OggMemStream {
    u32       size;
    u32       pos;
    const u8 *data;
} K22OggMemStream;

typedef struct K22OggCallbacks {
    size_t (*read_func)(void *ptr, size_t size, size_t nmemb, void *datasource);
    s32    (*seek_func)(void *datasource, s64 offset, s32 whence);
    s32    (*close_func)(void *datasource);
    s32    (*tell_func)(void *datasource);
} K22OggCallbacks;

typedef struct K22VorbisInfo {
    s32 version;
    s32 channels;
    s32 rate;
} K22VorbisInfo;

typedef struct K22OggVorbisFile {
    u8 data[K22_OGG_FILE_STRUCT_BYTES];
} K22OggVorbisFile;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22MixerLineState) == 0x28, "K22MixerLineState must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(MIXERLINEA) == 0xA8, "MIXERLINEA must be 0xA8 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(MIXERCAPSA) == 0x30, "MIXERCAPSA must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22OggMemStream) == 0x0C, "K22OggMemStream must be 0x0C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22OggCallbacks) == 0x10, "K22OggCallbacks must be 0x10 bytes");

const char *CAudioMgr_GetSoundMixerConfigGlobal(void);
void CAudioMgr_HandleVorbisDecoderError(s32 err_code);
s32  CAudioMgr_LookupVolumeAttenuation(s32 base_vol, var master_vol);
u32  CAudioMgr_CloseCdAudioDevice(void);
void CAudioMgr_SetAudioMixerVolume(s32 volume);
u32  CAudioMgr_PauseCdAudioPlayback(void);
u32  CAudioMgr_ResumeCdAudioPlayback(void);
u32  CAudioMgr_CloseAudioMixer(void);
u32  CAudioMgr_OpenCdAudioDevice(K22Hwnd hwnd);
u32  CAudioMgr_DecodeVorbisStreamToPcm(
    void *vorbis_file,
    const void *ogg_data,
    u32 ogg_size,
    AudioDsoundK22WaveFormatEx *wave_fmt,
    u8 **out_pcm_buf,
    u32 *out_pcm_size
);
u32  CAudioMgr_ParseRiffWaveHeaderAndDataChunk(
    const u8 *wav_data,
    s32 wav_size,
    AudioDsoundK22WaveFormatEx *out_fmt,
    const u8 **out_pcm_data,
    u32 *out_pcm_size
);
u32  CAudioMgr_EnumerateMixerLinesAndControls(void);
u32  CAudioMgr_OpenAudioMixer(void);
s32  CAudioMgr_LoadRiffWaveBufferToSoundSample(
    K22SoundSample *sample,
    const u8 *wav_data,
    u32 wav_size,
    u32 flags
);
s32  CAudioMgr_DecodeOggVorbisBufferToSoundSample(
    K22SoundSample *sample,
    const u8 *ogg_data,
    u32 ogg_size,
    u32 flags
);
void CAudioMgr_UpdateAudioStreamsAndVolume(void);

/* Cross-module prototypes */
void *Acknex_EngineAllocAligned(u32 size_bytes);
u32   Acknex_GlobalUnlockAndFree(void *block);
void  Acknex_NoOpPortalHook(f32 *clip_a, f32 *clip_b);
u32   CCScriptVM_NoOpStub(void);
s32   Acknex_CdTrackImpl(void);
void  Acknex_CdPauseImpl(void);
void  Acknex_CdStartImpl(void);
s32   Acknex_GetMixerLineChannelType(const MIXERLINEA *mixer_line, u32 *out_channel_type);
void  Acknex_QueryWinMMMixerLineControls(const MIXERLINEA *mixer_line, u32 channel_type);
const void *CAudioMgr_FindDwordPatternInBuffer(const void *buf, u32 pattern, u32 max_len);
size_t CAudioMgr_ReadMemoryStream(void *ptr, size_t size, size_t nmemb, void *datasource);
void  CAudioMgr_InsertTrackedResourceNode(K22SoundSample *sample);
void  CAudioMgr_ResetSoundChannelSlot(K22SoundSample *sample);
void  CAudioMgr_StopAndReleaseSoundSample(K22SoundSample *sample);
void  CAudioMgr_ReleaseLoadedSoundSampleIfValid(K22SoundSample *sample);
void *CAudioMgr_ValidateAndResolveSoundHandle(K22SoundSample *sample);
s32   CAudioMgr_IsSoundChannelPlaying(s32 channel_handle);

/* Ogg Vorbis SDK functions (quarantined CRT/SDK) */
s32            mw_proc_0056dca0(void *vf);
s32            mw_proc_0056e8f0(
    void *datasource,
    void *vf,
    const void *initial,
    s32 ibytes,
    K22OggCallbacks callbacks
);
s32            mw_proc_0056e930(void *vf);
s32            mw_proc_0056e950(void *vf, s32 link_idx);
K22VorbisInfo *mw_proc_0056efe0(void *vf, s32 link_idx);
s32            mw_proc_0056f020(
    void *vf,
    void *buffer,
    s32 length,
    s32 bigendianp,
    s32 word,
    s32 sgned,
    s32 *bitstream
);

#endif /* K22_AUDIO_AUDIO_STREAMS_H */

#ifndef K22_TYPES_AUDIO_H
#define K22_TYPES_AUDIO_H

/* =========================================================================
 * Audio Manager, DirectSound 3D & Wave/Vorbis Channel Types
 * ========================================================================= */

#include "acknex_types.h"
#include "types/math.h"
#include "types/win32_d3d.h"

#pragma pack(push, 4)

typedef struct K22WaveHeader {
    u32 riff_tag;
    u32 riff_size;
    u32 wave_tag;
    u16 format_tag;
    u16 channels;
    u32 sample_rate;
    u32 byte_rate;
    u16 block_align;
    u16 bits_per_sample;
} K22WaveHeader;

typedef struct K22SoundChannel {
    s32    handle;
    AcknexTypesSOUND *sound;
    void  *ds_buffer;
    s32    volume;
    s32    pan;
    s32    frequency;
    u8     looping;
    u8     active;
    u8     pad_0x001A[2];
} K22SoundChannel;

typedef struct CAudioMgr {
    void            *dsound;
    void            *primary_buffer;
    void            *listener_3d;
    s32              active_channels;
    u32              mixer_handle;
    u8               audio_initialized;
    u8               pad_0x0015[3];
    K22SoundChannel *channels;
} CAudioMgr;

#pragma pack(pop)

#endif /* K22_TYPES_AUDIO_H */

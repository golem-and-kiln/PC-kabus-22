#ifndef K22_AUDIO_AUDIO_CHANNELS_EXT_H
#define K22_AUDIO_AUDIO_CHANNELS_EXT_H

/* =========================================================================
 * Kabus 22 Sound Playback Entry Point (snd_play)
 * ========================================================================= */

#include "engine_globals.h"

s32 CAudioMgr_SndPlayImpl(AcknexTypesSOUND *sound, var volume, var balance);

/* Cross-module prototype (audio/audio_channels_ops) */
s32 CAudioMgr_PlaySoundOrPlayLoop(
    AcknexTypesSOUND *sound,
    var volume,
    s32 channel_handle,
    var balance,
    u32 flags
);

#endif /* K22_AUDIO_AUDIO_CHANNELS_EXT_H */

/* One-shot sound playback wrapper that allocates a handle and updates Acknex result. */

#include "audio/audio_channels_ext.h"

s32 CAudioMgr_SndPlayImpl(AcknexTypesSOUND *sound, var volume, var balance)
{
    s32 play_status;

    g_aud_state_14 += 1U;
    play_status = CAudioMgr_PlaySoundOrPlayLoop(
        sound,
        volume,
        (s32)g_aud_state_14,
        balance,
        0U
    );
    if (play_status < 1) {
        *g_ack_result = 0;
        return 0;
    }

    *g_ack_result = (var)g_aud_state_14;
    return (s32)g_aud_state_14;
}

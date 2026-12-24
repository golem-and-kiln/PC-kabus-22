/* C-Script API functions for float square root, entity sonar trace, number formatting, and stopping sounds. */

#include "core/acknex_script_api.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Computes single-precision square root using double-precision CRT sqrt. */
f32 AcknexApi_CalculateSquareRootFloat(f32 value)
{
    return (f32)sqrt((f64)value);
}

/* Traces downward from an entity's position by height and stores the hit distance in result. */
var AcknexApi_Sonar(AcknexTypesENTITY *entity, var height)
{
    K22SonarEntity *ext = (K22SonarEntity *)entity;
    K22Vec3f start_pos;
    K22Vec3f end_pos;

    if (entity == NULL || ext->asset == NULL) {
        *g_ack_result = 0;
        return 0;
    }

    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->x, &start_pos);
    end_pos.x = start_pos.x;
    end_pos.y = start_pos.y;
    end_pos.z = start_pos.z - ((f32)height / ACKNEX_FIXED_SCALE_F);

    g_bsp_state_4 = (u32)(uintptr_t)entity;
    g_bsp_state_52 = ACKNEX_SONAR_TRACE_MODE;
    *g_ack_result = (var)CCollisionBsp_ExecuteTraceOrSonarQuery(&start_pos, &end_pos);
    return *g_ack_result;
}

/* Formats a fixed-point var into a STRING buffer as an integer or 3-decimal float. */
AcknexTypesSTRING *AcknexApi_StrForNum(AcknexTypesSTRING *str_obj, var value)
{
    char text_buf[20];
    s32 max_copy;

    str_obj->flags |= K22_STR_FLAG_MODIFIED_NUM;
    if ((value & K22_FIXED_FRAC_MASK) == 0) {
        sprintf(text_buf, "%d", (s32)(value >> ACK_FIXED_SHIFT));
    } else {
        sprintf(text_buf, "%.3f", (f64)((f32)value / ACKNEX_FIXED_SCALE_F));
    }

    max_copy = str_obj->length - 1;
    if ((str_obj->flags & K22_STR_FLAG_ALLOC) == 0) {
        strncpy(str_obj->chars, text_buf, (size_t)max_copy);
        str_obj->chars[max_copy] = '\0';
        return str_obj;
    }

    Acknex_StrForNumImpl(str_obj->chars);
    str_obj->chars = NULL;
    Acknex_StrCatImpl(str_obj, text_buf, 0, 0);
    return str_obj;
}

/* Stops active sound channels matching the requested sound-channel category mask. */
u32 AcknexApi_SndStopall(u32 mode_flags)
{
    if ((mode_flags & K22_SND_STOP_ALL_MASK) != 0U) {
        CAudioMgr_SndStopallImpl();
        return mode_flags;
    }

    if ((mode_flags & K22_SND_STOP_GLOBAL_MASK) != 0U) {
        u32 *global_channels = &g_ent_state_44;
        s32 slot_idx;

        for (slot_idx = 0; slot_idx < K22_GLOBAL_SOUND_SLOT_COUNT; slot_idx += 1) {
            if (global_channels[slot_idx] != 0U) {
                CAudioMgr_PlayOrUpdateSoundChannel(
                    NULL,
                    (s32)global_channels[slot_idx],
                    0,
                    NULL,
                    NULL,
                    0.0f,
                    0U
                );
                global_channels[slot_idx] = 0U;
            }
        }
    }

    if ((mode_flags & K22_SND_STOP_ENT_MASK) != 0U) {
        K22AudioSlot *sound_slots = (K22AudioSlot *)&g_ent_state_43;
        s32 slot_idx;

        for (slot_idx = 0; slot_idx < K22_ENTITY_SOUND_SLOT_COUNT; slot_idx += 1) {
            if (sound_slots[slot_idx].sound_obj != 0U) {
                CAudioMgr_PlayOrUpdateSoundChannel(
                    NULL,
                    sound_slots[slot_idx].channel_handle,
                    0,
                    NULL,
                    NULL,
                    0.0f,
                    0U
                );
                sound_slots[slot_idx].sound_obj = 0U;
            }
        }
    }

    return mode_flags;
}

#include "app/d3d9_device_core.h"
/* High-level input polling, focus tracking, joystick axis/force scaling, and hardware cursor updates. */

#include "app/input_devices_ops.h"
#include <string.h>

static f32 read_f32_bits(u32 bits)
{
    f32 decoded = 0.0f;

    memcpy(&decoded, &bits, sizeof(decoded));
    return decoded;
}

static void write_f32_bits(u32 *dst, f32 value)
{
    memcpy(dst, &value, sizeof(value));
}

static s32 clamp_s32(s32 value, s32 min_val, s32 max_val)
{
    if (value < min_val) {
        return min_val;
    }
    if (value > max_val) {
        return max_val;
    }
    return value;
}

static s32 scale_joy_axis_fixed(u32 raw_val, u32 center_val)
{
    return (((s32)raw_val * K22_JOY_AXIS_SCALE_MAX) / (s32)center_val - K22_JOY_AXIS_SCALE_MAX) << ACK_FIXED_SHIFT;
}

static s32 compute_joy_deadzone_axis(u32 raw_val, u32 center_val, var *out_raw_var)
{
    s32 scaled;

    if (center_val == 0U) {
        return 0;
    }

    scaled = ((s32)raw_val * K22_JOY_AXIS_SCALE_MAX) / (s32)center_val - K22_JOY_AXIS_SCALE_MAX;
    *out_raw_var = (var)(scaled << ACK_FIXED_SHIFT);

    if (scaled > 0) {
        scaled -= K22_JOY_FORCE_DEADZONE;
        if (scaled < 0) {
            return 0;
        }
        return scaled;
    }

    scaled += K22_JOY_FORCE_DEADZONE;
    if (scaled > 0) {
        return 0;
    }
    return scaled;
}

static var compute_joy_hat_var(u32 raw_hat)
{
    if ((s16)(u16)raw_hat == K22_JOY_HAT_CENTERED) {
        return -ACK_VAR_FROM_INT(1);
    }
    return (var)(((s32)raw_hat << ACK_FIXED_SHIFT) / K22_JOY_HAT_DIVISOR);
}

/* Acquires mouse capture and/or resumes CD audio according to device_mask bits. */
u32 CAcknexApp_AcquireInputDevicesByMask(u8 device_mask)
{
    if ((device_mask & K22_DEV_MASK_MOUSE) != 0U) {
        CAcknexApp_AcquireExclusiveMouse();
    }
    if ((device_mask & K22_DEV_MASK_CDAUDIO) != 0U) {
        CAudioMgr_ResumeCdAudioPlayback();
    }
    return 1U;
}

/* Pauses CD audio and/or releases exclusive mouse capture according to device_mask bits. */
u32 CAcknexApp_ReleaseInputDevicesByMask(u8 device_mask)
{
    if ((device_mask & K22_DEV_MASK_CDAUDIO) != 0U) {
        CAudioMgr_PauseCdAudioPlayback();
    }
    if ((device_mask & K22_DEV_MASK_MOUSE) != 0U) {
        CAcknexApp_ReleaseExclusiveMouse();
    }
    return 1U;
}

/* Updates engine pointer coordinates and mouse_valid from clamped client cursor position. */
void CAcknexApp_UpdateMousePosition(void)
{
    s32 cursor_x = 0;
    s32 cursor_y = 0;

    CAcknexApp_ReadClampedMouseCursorPos(&cursor_x, &cursor_y);
    if (g_app_state_31 == 0U) {
        return;
    }

    if (cursor_x >= 0 && cursor_y >= 0) {
        g_ack_pointer[0] = (var)(cursor_x << ACK_FIXED_SHIFT);
        g_ack_pointer[1] = (var)(cursor_y << ACK_FIXED_SHIFT);
        *g_ack_mouse_valid = ACK_VAR_FROM_INT(1);
    } else {
        *g_ack_mouse_valid = 0;
    }
}

/* Polls joysticks and updates per-button press/hold variables and key_lastpressed. */
u32 CAcknexApp_UpdateJoystickButtons(void)
{
    u8 *joy1_buttons = (u8 *)&g_app_state_46;
    u8 *joy1_pressed = (u8 *)&g_app_state_70;
    u8 *joy1_prev = (u8 *)&g_app_state_76;
    u8 *joy2_buttons = (u8 *)&g_app_state_79;
    u8 *joy2_pressed = (u8 *)&g_app_state_64;
    u8 *joy2_prev = (u8 *)&g_app_state_56;
    var *joy1_vars = (var *)&g_scr_state_169;
    var *joy2_vars = (var *)&g_scr_state_174;
    s32 joy2_key_code;
    s32 button_idx;

    if (CAcknexApp_PollJoysticks() == 0U) {
        return g_app_state_59;
    }

    button_idx = 0;
    for (joy2_key_code = K22_KEY_CODE_JOY2_BASE; joy2_key_code < K22_KEY_CODE_JOY2_END; joy2_key_code += ACK_FIXED_SCALE) {
        joy1_pressed[button_idx] = 0U;
        if (joy1_buttons[button_idx] == 0U) {
            joy1_vars[button_idx] = 0;
        } else {
            if (joy1_prev[button_idx] == 0U) {
                joy1_pressed[button_idx] = 1U;
                *g_ack_key_lastpressed = (var)(joy2_key_code - (K22_KEY_CODE_JOY2_BASE - K22_KEY_CODE_JOY1_BASE));
            }
            joy1_vars[button_idx] = ACK_VAR_FROM_INT(1);
            g_app_state_63 = 1U;
        }
        joy1_prev[button_idx] = joy1_buttons[button_idx];

        joy2_pressed[button_idx] = 0U;
        if (joy2_buttons[button_idx] == 0U) {
            joy2_vars[button_idx] = 0;
        } else {
            if (joy2_prev[button_idx] == 0U) {
                joy2_pressed[button_idx] = 1U;
                *g_ack_key_lastpressed = (var)joy2_key_code;
            }
            joy2_vars[button_idx] = ACK_VAR_FROM_INT(1);
            g_app_state_63 = 1U;
        }
        joy2_prev[button_idx] = joy2_buttons[button_idx];

        button_idx += 1;
    }

    return g_app_state_59;
}

/* Updates mouse mickey deltas, button variables, click edges, and moving detection history. */
void CAcknexApp_PollMouseDeltasButtonsAndMovingState(void)
{
    u8 *curr_buttons_slot = (u8 *)&g_app_state_88;
    u8 *edge_buttons_slot = (u8 *)&g_app_state_89;
    u8 *prev_buttons_slot = (u8 *)&g_app_state_93;
    s32 *time_history = (s32 *)&g_app_state_90;
    s32 *move_history = (s32 *)&g_app_state_91;
    s32 delta_x;
    s32 delta_y;
    s32 abs_dx;
    s32 abs_dy;
    u16 button_bits;
    u8 prev_bits;
    u32 ring_idx;
    s32 elapsed_ms;
    s32 total_move;

    if (g_app_state_87 == 0U) {
        return;
    }

    CAcknexApp_PollDirectInputMouseRelativeDelta(
        (s32 *)&g_app_state_84,
        (s32 *)&g_app_state_85,
        &g_app_state_86
    );
    g_ack_mickey[0] = (var)((s32)g_app_state_84 << ACK_FIXED_SHIFT);
    g_ack_mickey[1] = (var)((s32)g_app_state_85 << ACK_FIXED_SHIFT);
    g_ack_mickey[2] = (var)((s32)g_app_state_86 << ACK_FIXED_SHIFT);

    CAcknexApp_UpdateMousePosition();
    button_bits = CAcknexApp_PollMouse();
    g_scr_state_170 = (u32)(((s32)(s8)button_bits & (s32)K22_MOUSE_BTN_LEFT_MASK) << ACK_FIXED_SHIFT);
    g_scr_state_171 = (u32)(((s32)(s8)button_bits & (s32)K22_MOUSE_BTN_RIGHT_MASK) << (ACK_FIXED_SHIFT - 1));
    g_scr_state_172 = (u32)(((s32)(s8)button_bits & (s32)K22_MOUSE_BTN_MIDDLE_MASK) << (ACK_FIXED_SHIFT - 2));
    *curr_buttons_slot = (u8)button_bits;

    if ((u8)button_bits != 0U) {
        g_app_state_63 = 1U;
    }

    prev_bits = *prev_buttons_slot;
    *edge_buttons_slot = 0U;
    if ((prev_bits & K22_MOUSE_BTN_LEFT_MASK) == 0U && CAcknexApp_ConsumeInputAxisDelta(0U) != 0U) {
        *edge_buttons_slot |= K22_MOUSE_BTN_LEFT_MASK;
        *g_ack_key_lastpressed = K22_KEY_CODE_MOUSE_LEFT;
    }
    if ((prev_bits & K22_MOUSE_BTN_RIGHT_MASK) == 0U && CAcknexApp_ConsumeInputAxisDelta(1U) != 0U) {
        *edge_buttons_slot |= K22_MOUSE_BTN_RIGHT_MASK;
        *g_ack_key_lastpressed = K22_KEY_CODE_MOUSE_RIGHT;
    }
    if ((prev_bits & K22_MOUSE_BTN_MIDDLE_MASK) == 0U && CAcknexApp_ConsumeInputAxisDelta(2U) != 0U) {
        *edge_buttons_slot |= K22_MOUSE_BTN_MIDDLE_MASK;
        *g_ack_key_lastpressed = K22_KEY_CODE_MOUSE_MIDDLE;
    }
    *prev_buttons_slot = *curr_buttons_slot;

    delta_x = g_ack_mickey[0];
    delta_y = g_ack_mickey[1];
    abs_dx = (delta_x < 0) ? -delta_x : delta_x;
    abs_dy = (delta_y < 0) ? -delta_y : delta_y;

    ring_idx = g_app_state_92;
    move_history[ring_idx] = abs_dx + abs_dy;
    time_history[ring_idx] = (s32)*g_ack_time;
    ring_idx = (ring_idx + 1U) & K22_MOUSE_HISTORY_MASK;
    g_app_state_92 = ring_idx;

    elapsed_ms = 0;
    total_move = 0;
    if (*g_ack_mouse_time > 0) {
        do {
            elapsed_ms += time_history[ring_idx];
            total_move += move_history[ring_idx];
            ring_idx = (ring_idx - 1U) & K22_MOUSE_HISTORY_MASK;
        } while (elapsed_ms < *g_ack_mouse_time);
    }

    *g_ack_mouse_moving = (total_move > *g_ack_mouse_calm) ? ACK_VAR_FROM_INT(1) : 0;
}

/* Updates window focus, 127 keyboard scan states, mouse forces, and dual-joystick axes/forces. */
void CAcknexApp_PollKeyboardMouseJoystickAndFocus(void)
{
    const u8 *scan_primary = ((const u8 *)&g_scr_state_180) + 1;
    const u8 *scan_secondary = (const u8 *)&g_app_state_80;
    var *key_vars = (var *)&g_app_state_30;
    HWND foreground_hwnd;
    s32 key_idx;

    g_app_state_63 = 0U;
    foreground_hwnd = GetForegroundWindow();
    *g_ack_window_focus = ((HWND)(uintptr_t)g_ren_state_35 == foreground_hwnd) ? ACK_VAR_FROM_INT(1) : 0;

    if (g_app_state_176 != 0U) {
        *g_ack_key_lastpressed = (var)(g_app_state_176 << ACK_FIXED_SHIFT);
        g_app_state_176 = 0U;
    }

    for (key_idx = 0; key_idx < K22_KEYBOARD_SCAN_COUNT; key_idx += 1) {
        if (scan_primary[key_idx] == 0U && scan_secondary[key_idx] == 0U) {
            key_vars[key_idx] = 0;
        } else {
            key_vars[key_idx] = ACK_VAR_FROM_INT(1);
            g_app_state_63 = 1U;
        }
    }

    if ((g_app_state_1 & K22_INPUT_SUBSYS_MOUSE) != 0U) {
        CAcknexApp_PollMouseDeltasButtonsAndMovingState();
        if (*g_ack_mouse_mode < K22_MOUSE_MODE_DISABLE_FORCE && *g_ack_window_focus != 0) {
            f32 frame_ms = (f32)*g_ack_time_frame;
            f32 mouse_scale;
            f32 force_x;
            f32 force_y;
            s32 max_force = *g_ack_mouse_sense * 2;
            s32 min_force = -max_force;

            if (frame_ms <= K22_MOUSE_FRAME_MIN_MS) {
                frame_ms = K22_MOUSE_FRAME_MIN_MS;
            }
            mouse_scale = ((f32)*g_ack_mouse_sense * K22_MOUSE_FORCE_SCALE) / frame_ms;
            force_x = (f32)(s32)g_app_state_84 * mouse_scale;
            force_y = -((f32)(s32)g_app_state_85 * mouse_scale);

            g_ack_mouse_force[0] = (var)(force_x + read_f32_bits(g_app_state_95));
            g_ack_mouse_force[1] = (var)(force_y + read_f32_bits(g_app_state_94));
            write_f32_bits(&g_app_state_95, force_x);
            write_f32_bits(&g_app_state_94, force_y);

            g_ack_mouse_force[0] = clamp_s32(g_ack_mouse_force[0], min_force, max_force);
            g_ack_mouse_force[1] = clamp_s32(g_ack_mouse_force[1], min_force, max_force);
        }
    }

    if ((g_app_state_1 & K22_INPUT_SUBSYS_JOYSTICK) != 0U) {
        s32 joy_count = (s32)CAcknexApp_UpdateJoystickButtons();
        f32 joy_scale = (f32)*g_ack_joy_sense * K22_JOY_SENSE_FACTOR;
        s32 joy_max_force = *g_ack_joy_sense * 2;
        s32 joy_min_force = -joy_max_force;
        s32 joy_dead_x;
        s32 joy_dead_y;

        *g_ack_num_joysticks = (var)(joy_count << ACK_FIXED_SHIFT);

        if (g_app_state_62 != 0U) {
            g_ack_joy_raw[2] = scale_joy_axis_fixed(g_app_state_75, g_app_state_62);
        }
        if (g_app_state_43 != 0U) {
            g_ack_joy_rot[0] = scale_joy_axis_fixed(g_app_state_82, g_app_state_43);
        }
        if (g_app_state_74 != 0U) {
            g_ack_joy_rot[1] = scale_joy_axis_fixed(g_app_state_65, g_app_state_74);
        }
        if (g_app_state_32 != 0U) {
            g_ack_joy_rot[2] = scale_joy_axis_fixed(g_app_state_67, g_app_state_32);
        }
        *g_ack_joy_hat = compute_joy_hat_var(g_app_state_58);

        joy_dead_x = compute_joy_deadzone_axis(g_app_state_45, g_app_state_53, g_ack_joy_raw);
        g_ack_joy_force[0] = (var)((f32)joy_dead_x * joy_scale);

        joy_dead_y = compute_joy_deadzone_axis(g_app_state_49, g_app_state_69, &g_ack_joy_raw[1]);
        g_ack_joy_force[1] = (var)(-((f32)joy_dead_y * joy_scale));

        g_ack_joy_force[0] = clamp_s32(g_ack_joy_force[0], joy_min_force, joy_max_force);
        g_ack_joy_force[1] = clamp_s32(g_ack_joy_force[1], joy_min_force, joy_max_force);

        if (g_app_state_61 != 0U) {
            g_ack_joy2_raw[0] = scale_joy_axis_fixed(g_app_state_60, g_app_state_61);
        }
        if (g_app_state_73 != 0U) {
            g_ack_joy2_raw[1] = scale_joy_axis_fixed(g_app_state_66, g_app_state_73);
        }
        if (g_app_state_33 != 0U) {
            g_ack_joy2_raw[2] = scale_joy_axis_fixed(g_app_state_55, g_app_state_33);
        }
        if (g_app_state_81 != 0U) {
            g_ack_joy2_rot[0] = scale_joy_axis_fixed(g_app_state_50, g_app_state_81);
        }
        if (g_app_state_83 != 0U) {
            g_ack_joy2_rot[1] = scale_joy_axis_fixed(g_app_state_44, g_app_state_83);
        }
        if (g_app_state_68 != 0U) {
            g_ack_joy2_rot[2] = scale_joy_axis_fixed(g_app_state_54, g_app_state_68);
        }
        *g_ack_joy2_hat = compute_joy_hat_var(g_app_state_52);
    }

    *g_ack_key_any = (var)(g_app_state_63 << ACK_FIXED_SHIFT);
}

/* Uploads mouse_map as a D3D hardware cursor bitmap and updates cursor visibility/position. */
void CAcknexApp_UpdateHardwareCursor(void)
{
    u8 mouse_active = *(const u8 *)&g_app_state_104;
    K22IDirect3DDevice9 *d3d_device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;

    if (mouse_active == 0U || d3d_device == NULL || g_app_state_31 == 0U) {
        return;
    }

    if (g_app_state_22 != 0U && *g_ack_mouse_sync != 0) {
        POINT cursor_pt;

        if (g_app_state_123 != g_app_state_22 ||
            (u32)g_ack_mouse_spot[0] != g_app_state_121 ||
            (u32)g_ack_mouse_spot[1] != g_app_state_122 ||
            g_app_state_111 != 0U) {
            InputDevicesCoreK22D3dTexDesc *tex_desc = (InputDevicesCoreK22D3dTexDesc *)Acknex_BmapDispatch_BmapPreload(
                (AcknexTypesBMAP *)(uintptr_t)g_app_state_22,
                1
            );
            K22IDirect3DSurface9 *cursor_surface = NULL;

            if (tex_desc->format != K22_D3DFMT_A8R8G8B8) {
                CAcknexApp_CreateAndLoadD3DTexture2D(tex_desc, K22_D3DFMT_A8R8G8B8);
            }

            g_ren_state_68 = (u32)tex_desc->d3d_tex->lpVtbl->GetSurfaceLevel(
                tex_desc->d3d_tex,
                0U,
                &cursor_surface
            );
            d3d_device->lpVtbl->SetCursorProperties(
                d3d_device,
                (u32)ACK_INT_FROM_VAR(g_ack_mouse_spot[0]),
                (u32)ACK_INT_FROM_VAR(g_ack_mouse_spot[1]),
                cursor_surface
            );
            if (cursor_surface != NULL) {
                cursor_surface->lpVtbl->Release(cursor_surface);
                cursor_surface = NULL;
            }

            g_app_state_123 = g_app_state_22;
            g_app_state_121 = (u32)g_ack_mouse_spot[0];
            g_app_state_122 = (u32)g_ack_mouse_spot[1];
            g_app_state_111 = 0U;
        }

        GetCursorPos(&cursor_pt);
        d3d_device->lpVtbl->SetCursorPosition(d3d_device, cursor_pt.x, cursor_pt.y, 1U);
        d3d_device->lpVtbl->ShowCursor(d3d_device, 1);
    } else {
        d3d_device->lpVtbl->ShowCursor(d3d_device, 0);
    }
}

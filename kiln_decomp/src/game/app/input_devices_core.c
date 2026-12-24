#include "app/d3d9_device_core.h"
/* DirectInput mouse, WinMM joystick, system cursor, and color-key texture mask implementation. */

#include "app/input_devices_core.h"
#include <string.h>

static const GUID k_guid_sys_mouse = {
    0x6F1D2B60U, 0xD5A0U, 0x11CFU, { 0xBFU, 0xC7U, 0x44U, 0x45U, 0x53U, 0x54U, 0x00U, 0x00U }
};

static const GUID k_iid_idirectinput8a = {
    0xBF798030U, 0x483AU, 0x4DA2U, { 0xAAU, 0x99U, 0x5DU, 0x64U, 0xEDU, 0x36U, 0x97U, 0x00U }
};

static const GUID k_guid_di_xaxis = {
    0xA36D02E0U, 0xC9F3U, 0x11CFU, { 0xBFU, 0xC7U, 0x44U, 0x45U, 0x53U, 0x54U, 0x00U, 0x00U }
};

static const GUID k_guid_di_yaxis = {
    0xA36D02E1U, 0xC9F3U, 0x11CFU, { 0xBFU, 0xC7U, 0x44U, 0x45U, 0x53U, 0x54U, 0x00U, 0x00U }
};

static const GUID k_guid_di_zaxis = {
    0xA36D02E2U, 0xC9F3U, 0x11CFU, { 0xBFU, 0xC7U, 0x44U, 0x45U, 0x53U, 0x54U, 0x00U, 0x00U }
};

static const K22DiObjectDataFormat k_di_mouse_objects[7] = {
    { &k_guid_di_xaxis, 0x00U, K22_DIDFT_RELAXIS | K22_DIDFT_ANYINSTANCE, 0x00U },
    { &k_guid_di_yaxis, 0x04U, K22_DIDFT_RELAXIS | K22_DIDFT_ANYINSTANCE, 0x00U },
    { &k_guid_di_zaxis, 0x08U, K22_DIDFT_RELAXIS | K22_DIDFT_ANYINSTANCE | K22_DIDFT_OPTIONAL, 0x00U },
    { NULL, 0x0CU, K22_DIDFT_BUTTON | K22_DIDFT_ANYINSTANCE, 0x00U },
    { NULL, 0x0DU, K22_DIDFT_BUTTON | K22_DIDFT_ANYINSTANCE, 0x00U },
    { NULL, 0x0EU, K22_DIDFT_BUTTON | K22_DIDFT_ANYINSTANCE | K22_DIDFT_OPTIONAL, 0x00U },
    { NULL, 0x0FU, K22_DIDFT_BUTTON | K22_DIDFT_ANYINSTANCE | K22_DIDFT_OPTIONAL, 0x00U }
};

static const K22DiDataFormat k_df_di_mouse = {
    (u32)sizeof(K22DiDataFormat),
    (u32)sizeof(K22DiObjectDataFormat),
    K22_DIDF_RELAXIS,
    (u32)sizeof(K22DiMouseState),
    7U,
    k_di_mouse_objects
};

static K22JoystickDevice *select_joystick_device(s32 joy_index)
{
    K22JoystickDevice *device = NULL;

    if (joy_index == 0) {
        device = (K22JoystickDevice *)&g_app_state_131;
    } else if (joy_index == 1) {
        device = (K22JoystickDevice *)&g_app_state_141;
    } else {
        return NULL;
    }

    if (device->present == 0U) {
        return NULL;
    }
    return device;
}

static u8 pack_mouse_button_mask(const u8 *buttons)
{
    u8 stage0 = (u8)((buttons[0] >> 1) | buttons[1]);
    u8 stage1 = (u8)((stage0 >> 1) | buttons[2]);
    u8 stage2 = (u8)((stage1 >> 1) | buttons[3]);
    return (u8)(stage2 >> 4);
}

static void record_mouse_button_state(u8 button_mask)
{
    u16 prev_mask = (u16)g_app_state_155;
    u16 *press_counts = (u16 *)&g_app_state_156;
    u16 curr_mask = (u16)button_mask;
    u16 changed_mask = (u16)(prev_mask ^ curr_mask);

    g_app_state_154 = (u32)curr_mask;
    if ((curr_mask & K22_MOUSE_BTN_BIT0) != 0U && (changed_mask & K22_MOUSE_BTN_BIT0) != 0U) {
        press_counts[0] += 1U;
    }
    if ((curr_mask & K22_MOUSE_BTN_BIT1) != 0U && (changed_mask & K22_MOUSE_BTN_BIT1) != 0U) {
        press_counts[1] += 1U;
    }
    if ((curr_mask & K22_MOUSE_BTN_BIT2) != 0U && (changed_mask & K22_MOUSE_BTN_BIT2) != 0U) {
        press_counts[2] += 1U;
    }
    if ((curr_mask & K22_MOUSE_BTN_BIT3) != 0U && (changed_mask & K22_MOUSE_BTN_BIT3) != 0U) {
        press_counts[3] += 1U;
    }
    g_app_state_155 = (u32)curr_mask;
}

static f64 read_f64_from_u32_pair(u32 low_word, u32 high_word)
{
    u32 raw_words[2];
    f64 decoded = 0.0;

    raw_words[0] = low_word;
    raw_words[1] = high_word;
    memcpy(&decoded, raw_words, sizeof(decoded));
    return decoded;
}

static void apply_color_key_15bit(const K22D3DLockedRect *locked_rect, u32 level_w, u32 level_h)
{
    u16 color_key = *(const u16 *)locked_rect->bits;
    u8 *base_bytes = (u8 *)locked_rect->bits;
    u32 row;

    for (row = 0U; row < level_h; row += 1U) {
        u8 *row_bytes = base_bytes + (ptrdiff_t)row * (ptrdiff_t)locked_rect->pitch;
        u16 *pixel_ptr = (u16 *)row_bytes;
        u32 col;

        for (col = 0U; col < level_w; col += 1U) {
            u16 pixel_val = pixel_ptr[col];
            if (pixel_val == color_key) {
                pixel_val &= K22_A1R5G5B5_RGB_MASK;
            } else {
                pixel_val |= K22_A1R5G5B5_ALPHA_BIT;
            }
            pixel_ptr[col] = pixel_val;
        }
    }
}

static void apply_color_key_16bit_argb4(const K22D3DLockedRect *locked_rect, u32 level_w, u32 level_h)
{
    u16 color_key = *(const u16 *)locked_rect->bits;
    u8 *base_bytes = (u8 *)locked_rect->bits;
    u32 row;

    for (row = 0U; row < level_h; row += 1U) {
        u8 *row_bytes = base_bytes + (ptrdiff_t)row * (ptrdiff_t)locked_rect->pitch;
        u16 *pixel_ptr = (u16 *)row_bytes;
        u32 col;

        for (col = 0U; col < level_w; col += 1U) {
            u16 pixel_val = pixel_ptr[col];
            if (pixel_val == color_key) {
                pixel_val &= K22_A4R4G4B4_RGB_MASK;
            } else {
                pixel_val |= K22_A4R4G4B4_ALPHA_MASK;
            }
            pixel_ptr[col] = pixel_val;
        }
    }
}

static void apply_color_key_32bit(const K22D3DLockedRect *locked_rect, u32 level_w, u32 level_h)
{
    u32 color_key = *(const u32 *)locked_rect->bits;
    u8 *base_bytes = (u8 *)locked_rect->bits;
    u32 row;

    for (row = 0U; row < level_h; row += 1U) {
        u8 *row_bytes = base_bytes + (ptrdiff_t)row * (ptrdiff_t)locked_rect->pitch;
        u32 *pixel_ptr = (u32 *)row_bytes;
        u32 col;

        for (col = 0U; col < level_w; col += 1U) {
            u32 pixel_val = pixel_ptr[col];
            if (pixel_val == color_key) {
                pixel_val &= K22_A8R8G8B8_RGB_MASK;
            } else {
                pixel_val |= K22_A8R8G8B8_ALPHA_MASK;
            }
            pixel_ptr[col] = pixel_val;
        }
    }
}

static void probe_winmm_joystick(u32 joy_id, K22JoystickDevice *joy)
{
    JOYCAPSA joy_caps;
    JOYINFOEX joy_info;

    joy_info.dwSize = (u32)sizeof(JOYINFOEX);
    joy_info.dwFlags = K22_JOY_RETURNALL_FLAGS;
    if (joyGetDevCapsA(joy_id, &joy_caps, (u32)sizeof(JOYCAPSA)) != 0U) {
        return;
    }
    if (joyGetPosEx(joy_id, &joy_info) != 0U) {
        return;
    }

    joy->center_x = (u32)joy_info.dwXpos;
    joy->center_y = (u32)joy_info.dwYpos;
    joy->center_z = (u32)((joy_caps.wZmax >> 1) - (joy_caps.wZmin >> 1));
    joy->center_r = (u32)((joy_caps.wRmax >> 1) - (joy_caps.wRmin >> 1));
    joy->center_u = (u32)((joy_caps.wUmax >> 1) - (joy_caps.wUmin >> 1));
    joy->center_v = (u32)((joy_caps.wVmax >> 1) - (joy_caps.wVmin >> 1));
    joy->joy_id = joy_id;
    joy->active = 0U;
    joy->present = 1U;
    Acknex_DiagImpl("\nDI %s %i axes %i buttons initialized", joy_caps.szPname, (s32)joy_caps.wNumAxes, (s32)joy_caps.wNumButtons);
}

/* Reads and clears the pending press count for the specified mouse button slot (0..3). */
u16 CAcknexApp_ConsumeInputAxisDelta(u32 button_index)
{
    u16 *press_counts = (u16 *)&g_app_state_156;
    u32 slot = button_index & 3U;
    u16 press_count = press_counts[slot];

    press_counts[slot] = 0U;
    return press_count;
}

/* Releases exclusive mouse capture and clears DirectInput acquisition state. */
u32 CAcknexApp_ReleaseExclusiveMouse(void)
{
    g_app_state_4 = 0U;
    if (g_app_state_152 != 0U && g_app_state_153 == 1U) {
        g_app_state_153 = 0U;
    }
    return 1U;
}

/* Enables exclusive mouse capture and marks the DirectInput mouse device acquired. */
void CAcknexApp_AcquireExclusiveMouse(void)
{
    g_app_state_4 = 1U;
    if (g_app_state_152 != 0U && g_app_state_153 == 0U) {
        g_app_state_153 = 1U;
    }
}

/* Unacquires and releases the DirectInput mouse device if present. */
void CAcknexApp_ReleaseMouseDevice(void)
{
    K22IDirectInputDevice8A *mouse_dev = (K22IDirectInputDevice8A *)(uintptr_t)g_app_state_152;
    K22DiMouseState *mouse_state = (K22DiMouseState *)&g_app_state_125;

    if (mouse_dev == NULL) {
        return;
    }

    if (mouse_dev->lpVtbl->GetDeviceState(mouse_dev, (u32)sizeof(K22DiMouseState), mouse_state) == 0) {
        mouse_dev->lpVtbl->Unacquire(mouse_dev);
    }
    g_app_state_153 = 0U;
    mouse_dev->lpVtbl->Release(mouse_dev);
    g_app_state_152 = 0U;
}

/* Copies calibrated axis center/range values for joystick 0 or 1. */
u32 CAcknexApp_GetJoystickRanges(s32 joy_index, u32 *out_x, u32 *out_y, u32 *out_z, u32 *out_r, u32 *out_u, u32 *out_v)
{
    K22JoystickDevice *device = select_joystick_device(joy_index);

    if (device == NULL) {
        return 0U;
    }

    *out_x = device->center_x;
    *out_y = device->center_y;
    *out_z = device->center_z;
    *out_r = device->center_r;
    *out_u = device->center_u;
    *out_v = device->center_v;
    return 1U;
}

/* Binds output axis/button target pointers for joystick 0 or 1 and activates polling. */
u32 CAcknexApp_SetJoystickBindings(
    s32 joy_index,
    u32 *out_x,
    u32 *out_y,
    u32 *out_z,
    u32 *out_r,
    u32 *out_u,
    u32 *out_v,
    u32 *out_pov,
    u8 *out_buttons)
{
    K22JoystickDevice *device = select_joystick_device(joy_index);

    if (device == NULL) {
        return 0U;
    }

    device->out_x = out_x;
    device->out_y = out_y;
    device->out_z = out_z;
    device->out_r = out_r;
    device->out_u = out_u;
    device->out_v = out_v;
    device->out_pov = out_pov;
    device->out_buttons = out_buttons;
    device->active = 1U;
    return 1U;
}

/* Selects and applies the Win32 system cursor matching the current Acknex mouse pointer mode. */
u32 CAcknexApp_UpdateSystemCursor(void)
{
    u8 mouse_active = *(const u8 *)&g_app_state_104;
    u8 cursor_visible = *(const u8 *)&g_app_state_103;
    LPCSTR cursor_resource = NULL;
    HCURSOR cursor_handle = NULL;

    if (mouse_active == 0U) {
        cursor_resource = (LPCSTR)(uintptr_t)K22_IDC_ARROW_ID;
    } else if (g_app_state_31 == 0U) {
        cursor_resource = (LPCSTR)(uintptr_t)K22_IDC_HAND_ID;
    } else {
        s32 pointer_mode = *g_ack_mouse_pointer;

        if (pointer_mode == K22_CURSOR_VAR_HAND) {
            cursor_resource = (LPCSTR)(uintptr_t)K22_IDC_HAND_ID;
        } else if (pointer_mode == K22_CURSOR_VAR_ARROW) {
            cursor_resource = (LPCSTR)(uintptr_t)K22_IDC_ARROW_ID;
        } else if (pointer_mode == K22_CURSOR_VAR_CROSS) {
            cursor_resource = (LPCSTR)(uintptr_t)K22_IDC_CROSS_ID;
        } else if (pointer_mode == K22_CURSOR_VAR_WAIT) {
            cursor_resource = (LPCSTR)(uintptr_t)K22_IDC_WAIT_ID;
        }
    }

    if (cursor_resource != NULL) {
        cursor_handle = LoadCursorA(NULL, cursor_resource);
    }
    g_app_state_112 = (u32)(uintptr_t)cursor_handle;

    if (mouse_active == 0U || (g_app_state_22 == 0U && cursor_visible != 0U)) {
        SetCursor(cursor_handle);
    } else {
        SetCursor(NULL);
    }
    return 1U;
}

/* Locks a D3D texture mip level and sets alpha to 0 where pixels match the top-left color key. */
void CAcknexApp_ApplyColorKeyMask(s32 mip_level, InputDevicesCoreK22D3dTexDesc *tex_desc)
{
    K22IDirect3DTexture9 *d3d_tex = tex_desc->d3d_tex;
    K22D3DSurfaceDesc surf_desc;
    K22D3DLockedRect locked_rect;
    u32 level_w;
    u32 level_h;

    g_ren_state_68 = (u32)d3d_tex->lpVtbl->GetLevelDesc(d3d_tex, (u32)mip_level, &surf_desc);
    g_ren_state_68 = (u32)d3d_tex->lpVtbl->LockRect(d3d_tex, (u32)mip_level, &locked_rect, NULL, 0U);
    level_w = (u32)(tex_desc->width >> ((u32)mip_level & K22_MIP_SHIFT_MASK));
    level_h = (u32)(tex_desc->height >> ((u32)mip_level & K22_MIP_SHIFT_MASK));

    if (g_ren_state_68 != 0U) {
        return;
    }

    g_ren_state_68 = 0U;
    if (level_h > 0U && level_w > 0U) {
        if (surf_desc.format == K22_D3DFMT_A1R5G5B5) {
            apply_color_key_15bit(&locked_rect, level_w, level_h);
        } else if (surf_desc.format == K22_D3DFMT_A4R4G4B4) {
            apply_color_key_16bit_argb4(&locked_rect, level_w, level_h);
        } else if (surf_desc.format == K22_D3DFMT_A8R8G8B8) {
            apply_color_key_32bit(&locked_rect, level_w, level_h);
        }
    }

    tex_desc->d3d_tex->lpVtbl->UnlockRect(tex_desc->d3d_tex, (u32)mip_level);
}

/* Polls a single WinMM joystick device and writes axis, POV, and 12 button states. */
u32 CAcknexApp_PollJoystick(K22JoystickDevice *joy)
{
    JOYINFOEX joy_info;
    u32 poll_result;
    u32 button_idx;

    joy_info.dwSize = (u32)sizeof(JOYINFOEX);
    joy_info.dwFlags = K22_JOY_RETURNALL_FLAGS;
    poll_result = (u32)joyGetPosEx(joy->joy_id, &joy_info);

    if (poll_result != 0U) {
        if (joy->out_x != NULL) {
            *joy->out_x = joy->center_x;
        }
        if (joy->out_y != NULL) {
            *joy->out_y = joy->center_y;
        }
        if (joy->out_buttons != NULL) {
            joy->out_buttons[3] = 0U;
            joy->out_buttons[2] = 0U;
            joy->out_buttons[1] = 0U;
            joy->out_buttons[0] = 0U;
        }
        if (joy->last_error != poll_result) {
            joy->updated = 1U;
        }
        joy->last_error = poll_result;
        return 0U;
    }

    joy->last_error = 0U;
    if (joy->out_x != NULL) {
        *joy->out_x = (u32)joy_info.dwXpos;
    }
    if (joy->out_y != NULL) {
        *joy->out_y = (u32)joy_info.dwYpos;
    }
    if (joy->out_z != NULL) {
        *joy->out_z = (u32)joy_info.dwZpos;
    }
    if (joy->out_r != NULL) {
        *joy->out_r = (u32)joy_info.dwRpos;
    }
    if (joy->out_u != NULL) {
        *joy->out_u = (u32)joy_info.dwUpos;
    }
    if (joy->out_v != NULL) {
        *joy->out_v = (u32)joy_info.dwVpos;
    }
    if (joy->out_pov != NULL) {
        *joy->out_pov = (u32)joy_info.dwPOV;
    }
    for (button_idx = 0U; button_idx < K22_JOYSTICK_BUTTON_COUNT; button_idx += 1U) {
        joy->out_buttons[button_idx] = (u8)((joy_info.dwButtons >> button_idx) & 1U);
    }

    joy->updated = 1U;
    return 1U;
}

/* Presents the current backbuffer on the global application singleton. */
void CAcknexApp_RestoreAppFocus(void)
{
    CAcknexApp_PresentFrame(&g_acknex_app);
}

/* Releases the DirectInput mouse device and DirectInput8 interface on shutdown. */
void CAcknexApp_ShutdownDirectInputDevice(void)
{
    K22IDirectInput8A *di8_iface = NULL;

    if (g_app_state_152 != 0U) {
        CAcknexApp_ReleaseMouseDevice();
    }

    di8_iface = (K22IDirectInput8A *)(uintptr_t)g_app_state_151;
    if (di8_iface != NULL) {
        di8_iface->lpVtbl->Release(di8_iface);
        g_app_state_151 = 0U;
        g_app_state_10 = 0U;
    }
}

/* Polls both configured WinMM joysticks and returns non-zero if either updated. */
u32 CAcknexApp_PollJoysticks(void)
{
    K22JoystickDevice *joy0 = (K22JoystickDevice *)&g_app_state_131;
    K22JoystickDevice *joy1 = (K22JoystickDevice *)&g_app_state_141;

    if (joy0->active != 0U) {
        CAcknexApp_PollJoystick(joy0);
    }
    if (joy1->active != 0U) {
        CAcknexApp_PollJoystick(joy1);
    }
    if (joy0->updated == 0U && joy1->updated == 0U) {
        return 0U;
    }

    joy1->updated = 0U;
    joy0->updated = 0U;
    return 1U;
}

/* Initializes the DirectInput8 root interface for the given application instance. */
u32 CAcknexApp_InitDirectInput(K22Hinstance instance)
{
    K22IDirectInput8A *di8_iface = (K22IDirectInput8A *)(uintptr_t)g_app_state_151;
    void *created_di8 = NULL;
    s32 create_hr;

    if (di8_iface != NULL) {
        if (g_app_state_152 != 0U) {
            CAcknexApp_ReleaseMouseDevice();
        }
        di8_iface = (K22IDirectInput8A *)(uintptr_t)g_app_state_151;
        if (di8_iface != NULL) {
            di8_iface->lpVtbl->Release(di8_iface);
            g_app_state_151 = 0U;
            g_app_state_10 = 0U;
        }
    }

    create_hr = DirectInput8Create(
        (HINSTANCE)(uintptr_t)instance,
        K22_DI8_VERSION,
        &k_iid_idirectinput8a,
        &created_di8,
        NULL
    );
    g_app_state_151 = (u32)(uintptr_t)created_di8;

    if (create_hr == 0) {
        Acknex_DiagImpl("\nDINPUT interface opened");
        g_app_state_12 = 0U;
        g_app_state_13 = 0U;
        g_app_state_10 = g_app_state_151;
        return 0U;
    }

    g_aud_state_25 = K22_ERR_DI_INIT_FAILED;
    g_aud_state_26 = 0U;
    g_aud_state_27 = 0U;
    if (g_app_state_152 != 0U) {
        CAcknexApp_ReleaseMouseDevice();
    }
    di8_iface = (K22IDirectInput8A *)(uintptr_t)g_app_state_151;
    if (di8_iface != NULL) {
        di8_iface->lpVtbl->Release(di8_iface);
        g_app_state_151 = 0U;
        g_app_state_10 = 0U;
    }
    return g_aud_state_25;
}

/* Polls DirectInput mouse button and delta state, updating click-edge counters. */
u16 CAcknexApp_PollMouse(void)
{
    K22IDirectInputDevice8A *mouse_dev = (K22IDirectInputDevice8A *)(uintptr_t)g_app_state_152;
    K22DiMouseState *mouse_state = (K22DiMouseState *)&g_app_state_125;
    s32 poll_hr;
    u8 button_mask;

    if (mouse_dev == NULL) {
        return (u16)g_app_state_154;
    }

    poll_hr = mouse_dev->lpVtbl->GetDeviceState(mouse_dev, (u32)sizeof(K22DiMouseState), mouse_state);
    if (poll_hr != 0) {
        if (poll_hr != K22_DIERR_INPUTLOST) {
            CAcknexApp_ReleaseMouseDevice();
        }
        return 0U;
    }

    g_app_state_164 = (u32)((s32)g_app_state_164 + mouse_state->lx);
    g_app_state_165 = (u32)((s32)g_app_state_165 + mouse_state->ly);
    button_mask = pack_mouse_button_mask(mouse_state->buttons);
    record_mouse_button_state(button_mask);
    return (u16)g_app_state_154;
}

/* Creates, configures, and acquires the DirectInput mouse device for hwnd. */
u32 CAcknexApp_InitDirectInputMouse(K22Hwnd hwnd)
{
    K22IDirectInput8A *di8_iface = (K22IDirectInput8A *)(uintptr_t)g_app_state_151;
    K22IDirectInputDevice8A *mouse_dev = NULL;
    u32 coop_flags;
    s32 init_hr;

    g_app_state_154 = 0U;
    g_app_state_155 = 0U;
    g_app_state_159 = 0U;
    g_app_state_158 = 0U;
    g_app_state_157 = 0U;
    g_app_state_156 = 0U;
    g_app_state_160 = 0U;

    if (di8_iface == NULL) {
        g_aud_state_26 = 0U;
        g_aud_state_27 = 0U;
        g_aud_state_25 = K22_ERR_DI_NO_INTERFACE;
        return K22_ERR_DI_NO_INTERFACE;
    }

    init_hr = di8_iface->lpVtbl->CreateDevice(di8_iface, &k_guid_sys_mouse, &mouse_dev, NULL);
    g_app_state_152 = (u32)(uintptr_t)mouse_dev;
    if (init_hr == 0) {
        init_hr = mouse_dev->lpVtbl->SetDataFormat(mouse_dev, &k_df_di_mouse);
        if (init_hr == 0) {
            coop_flags = (g_ren_state_70 != 0U)
                ? K22_DISCL_FULLSCREEN_MOUSE
                : K22_DISCL_WINDOWED_MOUSE;
            init_hr = mouse_dev->lpVtbl->SetCooperativeLevel(mouse_dev, (HWND)(uintptr_t)hwnd, coop_flags);
            if (init_hr == 0) {
                init_hr = mouse_dev->lpVtbl->Acquire(mouse_dev);
                if (init_hr == 0) {
                    g_app_state_153 = 1U;
                    g_app_state_11 = g_app_state_152;
                    Acknex_DiagImpl("\nDI standard mouse initialized");
                    return 0U;
                }
            }
        }
    }

    g_aud_state_25 = K22_ERR_DI_MOUSE_FAILED;
    g_aud_state_26 = 0U;
    g_aud_state_27 = 0U;
    CAcknexApp_ReleaseMouseDevice();
    return g_aud_state_25;
}

/* Computes the current mouse cursor position in client space, clamped or invalidated at bounds. */
void CAcknexApp_ReadClampedMouseCursorPos(s32 *out_x, s32 *out_y)
{
    K22IDirectInputDevice8A *mouse_dev = (K22IDirectInputDevice8A *)(uintptr_t)g_app_state_152;
    K22DiMouseState *mouse_state = (K22DiMouseState *)&g_app_state_125;
    s32 cursor_x;
    s32 cursor_y;

    if (g_app_state_4 == 0U) {
        *out_x = -1;
        *out_y = -1;
        return;
    }

    if (g_ren_state_70 == 0U || mouse_dev == NULL) {
        POINT cursor_pt;

        GetCursorPos(&cursor_pt);
        g_app_state_129 = (u32)cursor_pt.x;
        g_app_state_130 = (u32)cursor_pt.y;
        cursor_x = cursor_pt.x;
        cursor_y = cursor_pt.y;
        g_app_state_164 = (u32)cursor_x;
        g_app_state_165 = (u32)cursor_y;
    } else {
        s32 poll_hr = mouse_dev->lpVtbl->GetDeviceState(mouse_dev, (u32)sizeof(K22DiMouseState), mouse_state);

        if (poll_hr == 0) {
            g_app_state_164 = (u32)((s32)g_app_state_164 + mouse_state->lx);
            g_app_state_165 = (u32)((s32)g_app_state_165 + mouse_state->ly);
        } else if (poll_hr != K22_DIERR_INPUTLOST || mouse_dev->lpVtbl->Acquire(mouse_dev) != 0) {
            CAcknexApp_ReleaseMouseDevice();
        }
        cursor_x = (s32)g_app_state_164;
        cursor_y = (s32)g_app_state_165;
    }

    if (g_ren_state_70 == 0U) {
        f64 scale_x = read_f64_from_u32_pair(g_app_state_5, g_app_state_6);
        f64 scale_y = read_f64_from_u32_pair(g_app_state_7, g_app_state_8);

        cursor_x -= (s32)g_app_state_162;
        cursor_y -= (s32)g_app_state_163;
        g_app_state_164 = (u32)cursor_x;
        g_app_state_165 = (u32)cursor_y;

        if (scale_x != 1.0) {
            cursor_x = (s32)((f64)cursor_x * scale_x);
            g_app_state_164 = (u32)cursor_x;
        }
        if (scale_y != 1.0) {
            cursor_y = (s32)((f64)cursor_y * scale_y);
            g_app_state_165 = (u32)cursor_y;
        }

        if (cursor_x < 0 || (s32)g_app_state_170 <= cursor_x ||
            cursor_y < 0 || (s32)g_app_state_171 <= cursor_y) {
            cursor_x = -1;
            cursor_y = -1;
            g_app_state_164 = (u32)cursor_x;
            g_app_state_165 = (u32)cursor_y;
        }
    } else {
        if (cursor_x < 0) {
            cursor_x = 0;
            g_app_state_164 = 0U;
        }
        if (cursor_y < 0) {
            cursor_y = 0;
            g_app_state_165 = 0U;
        }
        if ((s32)g_app_state_170 <= cursor_x) {
            cursor_x = (s32)g_app_state_170 - 1;
            g_app_state_164 = (u32)cursor_x;
        }
        if ((s32)g_app_state_171 <= cursor_y) {
            cursor_y = (s32)g_app_state_171 - 1;
            g_app_state_165 = (u32)cursor_y;
        }
    }

    *out_x = cursor_x;
    *out_y = cursor_y;
}

/* Clears joystick state slots and probes WinMM joystick devices 1 and 0. */
u32 CAcknexApp_InitWinMMJoystickDevices(void)
{
    u32 *joy0_raw = &g_app_state_131;
    u32 *joy1_raw = &g_app_state_141;
    s32 slot_idx;

    for (slot_idx = 0; slot_idx < K22_JOYSTICK_STATE_DWORDS; slot_idx += 1) {
        joy0_raw[slot_idx] = 0U;
    }
    for (slot_idx = 0; slot_idx < K22_JOYSTICK_STATE_DWORDS; slot_idx += 1) {
        joy1_raw[slot_idx] = 0U;
    }

    if (joyGetNumDevs() == 0U) {
        return 0xFFFFFFFFU;
    }

    probe_winmm_joystick(1U, (K22JoystickDevice *)&g_app_state_141);
    probe_winmm_joystick(0U, (K22JoystickDevice *)&g_app_state_131);
    return 0U;
}

/* Reads relative mouse motion from DirectInput or Win32 cursor fallback with edge warping. */
void CAcknexApp_PollDirectInputMouseRelativeDelta(s32 *out_dx, s32 *out_dy, u32 *out_dz)
{
    K22IDirectInputDevice8A *mouse_dev = (K22IDirectInputDevice8A *)(uintptr_t)g_app_state_152;
    K22DiMouseState *mouse_state = (K22DiMouseState *)&g_app_state_125;
    POINT cursor_pt;

    if (g_app_state_4 == 0U) {
        *out_dx = 0;
        *out_dy = 0;
        *out_dz = 0U;
        return;
    }

    if (mouse_dev != NULL) {
        s32 poll_hr = mouse_dev->lpVtbl->GetDeviceState(mouse_dev, (u32)sizeof(K22DiMouseState), mouse_state);

        if (poll_hr == 0) {
            u8 button_mask;

            g_app_state_164 = (u32)((s32)g_app_state_164 + mouse_state->lx);
            g_app_state_165 = (u32)((s32)g_app_state_165 + mouse_state->ly);
            *out_dx = mouse_state->lx;
            *out_dy = mouse_state->ly;
            *out_dz = (u32)mouse_state->lz;
            button_mask = pack_mouse_button_mask(mouse_state->buttons);
            record_mouse_button_state(button_mask);
            return;
        }
        if (poll_hr == K22_DIERR_INPUTLOST && mouse_dev->lpVtbl->Acquire(mouse_dev) == 0) {
            return;
        }
        CAcknexApp_ReleaseMouseDevice();
        return;
    }

    GetCursorPos(&cursor_pt);
    *out_dx = cursor_pt.x - (s32)g_app_state_160;
    *out_dy = cursor_pt.y - (s32)g_app_state_161;
    g_app_state_160 = (u32)cursor_pt.x;
    g_app_state_161 = (u32)cursor_pt.y;

    if (g_ren_state_70 != 0U) {
        if (cursor_pt.x == 0 || (s32)g_app_state_174 <= cursor_pt.x ||
            cursor_pt.y == 0 || (s32)g_app_state_175 <= cursor_pt.y) {
            s32 center_x = (s32)g_app_state_174 >> 1;
            s32 center_y = (s32)g_app_state_175 >> 1;

            g_app_state_160 = (u32)center_x;
            g_app_state_161 = (u32)center_y;
            SetCursorPos(center_x, center_y);
        }
        return;
    }

    if (cursor_pt.x == 0) {
        g_app_state_160 = 1U;
        SetCursorPos(1, cursor_pt.y);
        g_app_state_160 = (u32)((s32)g_app_state_160 + K22_MOUSE_EDGE_WARP_PX);
    } else if ((s32)g_app_state_174 <= cursor_pt.x) {
        s32 clamped_x = cursor_pt.x - 1;

        g_app_state_160 = (u32)clamped_x;
        SetCursorPos(clamped_x, cursor_pt.y);
        g_app_state_160 = (u32)(clamped_x - K22_MOUSE_EDGE_WARP_PX);
    } else if (cursor_pt.y == 0) {
        g_app_state_161 = 1U;
        SetCursorPos(cursor_pt.x, 1);
        g_app_state_161 = (u32)((s32)g_app_state_161 + K22_MOUSE_EDGE_WARP_PX);
    } else if ((s32)g_app_state_175 <= cursor_pt.y) {
        s32 clamped_y = cursor_pt.y - 1;

        g_app_state_161 = (u32)clamped_y;
        SetCursorPos(cursor_pt.x, clamped_y);
        g_app_state_161 = (u32)(clamped_y - K22_MOUSE_EDGE_WARP_PX);
    }
}

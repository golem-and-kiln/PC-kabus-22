/* High-level CAcknexApp window resizing, fullscreen toggling, modal dialogs, graphics init, and dtor. */

#include "app/window_lifecycle_ops.h"
#include <stdlib.h>

/* Updates the global CAcknexApp display format and client window dimensions. */
void CAcknexApp_UpdateClientDimensions(void)
{
    CAcknexApp_SetupDisplayFormat(&g_acknex_app);
}

/* Toggles between windowed and fullscreen D3D9 presentation, resetting or recreating the device. */
s32 CAcknexApp_ToggleFullscreen(CAcknexApp *self)
{
    K22AcknexAppState *app = (K22AcknexAppState *)(void *)self;
    const K22D3dDeviceSelection *prev_combo = (app->use_windowed_combo != 0U)
        ? app->windowed_device_combo
        : app->fullscreen_device_combo;
    const K22D3dDeviceSelection *curr_combo;
    u32 prev_adapter = prev_combo->adapter_ordinal;
    u32 prev_dev_type = prev_combo->dev_type;
    u8 next_windowed;
    s32 switch_hr;

    app->vtable->Pause(app, 1);
    next_windowed = (app->windowed == 0U) ? 1U : 0U;
    app->in_mode_switch = 1U;
    app->windowed = next_windowed;
    app->use_windowed_combo = next_windowed;
    app->vtable->AdjustWindowForChange(app);

    curr_combo = (app->use_windowed_combo != 0U)
        ? app->windowed_device_combo
        : app->fullscreen_device_combo;

    if (curr_combo->adapter_ordinal == prev_adapter && curr_combo->dev_type == prev_dev_type) {
        app->vtable->BuildPresentParamsFromSettings(app);
        switch_hr = CAcknexApp_ResetD3DDevice(self);
    } else {
        CAcknexApp_ReleaseD3DDevice(self);
        switch_hr = CAcknexApp_Initialize3DEnvironment(self);
    }

    app->in_mode_switch = 0U;
    if (switch_hr < 0) {
        app->vtable->Pause(app, 0);
        return switch_hr;
    }

    if (app->windowed != 0U) {
        SetWindowPos(
            (HWND)app->hwnd,
            K22_HWND_NOTOPMOST,
            app->window_bounds_rect.left,
            app->window_bounds_rect.top,
            app->window_bounds_rect.right - app->window_bounds_rect.left,
            app->window_bounds_rect.bottom - app->window_bounds_rect.top,
            K22_SWP_SHOWWINDOW);
    }

    GetClientRect((HWND)app->hwnd, (LPRECT)&app->client_bounds_rect);
    app->vtable->Pause(app, 0);
    return 0;
}

/* Centers and resizes the application window to match width x height client dimensions. */
s32 CAcknexApp_ResizeWindow(CAcknexApp *self, s32 width, s32 height)
{
    K22AcknexAppState *app = (K22AcknexAppState *)(void *)self;

    if (width != 0 && height != 0) {
        WINDOWINFO *win_info = (WINDOWINFO *)(void *)&g_app_state_113;
        s32 client_w_delta;
        s32 client_h_delta;
        s32 pos_x;
        s32 pos_y;
        RECT desired_rect;

        app->client_width = width;
        app->client_height = height;

        win_info->cbSize = (u32)sizeof(WINDOWINFO);
        GetWindowInfo((HWND)app->hwnd, win_info);

        client_w_delta = (s32)(win_info->rcClient.left - win_info->rcClient.right) + width;
        client_h_delta = (s32)(win_info->rcClient.top - win_info->rcClient.bottom) + height;
        pos_x = (s32)win_info->rcWindow.left - client_w_delta / 2;
        pos_y = (s32)win_info->rcWindow.top - client_h_delta / 2;
        if (pos_x < 0) {
            pos_x = 0;
        }
        if (pos_y < 0) {
            pos_y = 0;
        }

        desired_rect.left = 0;
        desired_rect.top = 0;
        desired_rect.right = width;
        desired_rect.bottom = height;
        AdjustWindowRect(&desired_rect, win_info->dwStyle, FALSE);

        if (!SetWindowPos(
                (HWND)app->hwnd,
                K22_HWND_NOTOPMOST,
                pos_x,
                pos_y,
                desired_rect.right - desired_rect.left,
                desired_rect.bottom - desired_rect.top,
                K22_SWP_SHOWWINDOW)) {
            return K22_HRESULT_FAIL;
        }

        GetWindowInfo((HWND)app->hwnd, win_info);
    }

    if (app->device_initialized != 0U) {
        return CAcknexApp_OnWindowResize(self);
    }
    return 0;
}

/* Temporarily exits fullscreen and suspends the active D3D9 scene to show a modal MessageBoxA. */
s32 CAcknexApp_ShowMessageBox(K22Hwnd hwnd, const char *text, const char *caption, u32 flags)
{
    const u8 *device_init_flag = (const u8 *)(void *)&g_app_state_104;
    const u8 *in_scene_flag = (const u8 *)(void *)&g_ren_state_79;
    K22D3dDevice9Com **device_slot = (K22D3dDevice9Com **)(void *)&g_ren_state_72;
    s32 dialog_result;

    (void)hwnd;

    if (*device_init_flag != 0U) {
        if (*in_scene_flag != 0U) {
            K22D3dDevice9Com *device = *device_slot;
            device->lpVtbl->EndScene(device);
        }
        if (g_ren_state_70 != 0U) {
            CAcknexApp_ToggleFullscreen(&g_acknex_app);
        }
    }

    dialog_result = MessageBoxA(
        (HWND)(uintptr_t)g_app_state_106,
        text,
        caption,
        flags | K22_MB_TOPMOST_MODAL_FLAGS);

    if (*device_init_flag != 0U) {
        if (g_ren_state_70 != 0U) {
            CAcknexApp_ToggleFullscreen(&g_acknex_app);
        }
        if (*in_scene_flag != 0U) {
            K22D3dDevice9Com *device = *device_slot;
            device->lpVtbl->BeginScene(device);
        }
    }

    return dialog_result;
}

/* Initializes D3D9, clears initial swap-chain buffers, starts DirectInput mouse, and caches scaling. */
u32 CAcknexApp_InitGraphics(K22Hwnd hwnd, s32 width, s32 height, u32 bpp, u32 fullscreen)
{
    K22Hwnd active_hwnd;

    g_app_state_16 = (u32)(uintptr_t)hwnd;
    g_ren_state_35 = (u32)(uintptr_t)hwnd;
    g_ren_state_70 = fullscreen;

    if (CAcknexApp_InitD3D(&g_acknex_app, width, height, bpp, fullscreen) < 0) {
        return 0U;
    }

    g_app_state_14 = g_app_state_108;
    g_ren_state_34 = g_ren_state_72;
    g_app_state_15 = (u32)(uintptr_t)&g_app_state_109;

    CAcknexApp_QueryVideoMemory();
    CAcknexApp_ClearAndFlipBuffers();

    active_hwnd = (K22Hwnd)(uintptr_t)g_ren_state_35;
    CAcknexApp_InitDirectInputMouse(active_hwnd);
    CAcknexApp_CalculateWindowScale(active_hwnd, width, height);
    return 1U;
}

/* Runs CAcknexApp device cleanup and conditionally frees the object memory. */
void *CAcknexApp_ScalarDeletingDtor(CAcknexApp *self, u8 delete_flags)
{
    CAcknexApp_CleanupDeviceResources(self);
    if ((delete_flags & 1U) != 0U) {
        free(self);
    }
    return self;
}

/* Direct3D 9 device lifecycle helpers, scene end, surface/device release, reset, and format queries. */

#include "app/d3d9_device_core.h"

#include <stdlib.h>

/* Ends the active Direct3D scene if one is currently open on the global device. */
void CAcknexApp_EndD3DScene(void)
{
    u8 *in_scene_flag = (u8 *)(void *)&g_ren_state_79;
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;

    if (*in_scene_flag != 0U && device != NULL) {
        *in_scene_flag = 0U;
        device->lpVtbl->EndScene(device);
    }
}

/* Returns the byte count per pixel for common Direct3D back-buffer/texture formats. */
u32 CAcknexApp_GetD3DFormatBytesPerPixel(u32 d3d_format)
{
    switch (d3d_format) {
    case K22_D3DFMT_R8G8B8:
        return 3U;
    case K22_D3DFMT_A8R8G8B8:
    case K22_D3DFMT_X8R8G8B8:
        return 4U;
    case K22_D3DFMT_R5G6B5:
    case K22_D3DFMT_X1R5G5B5:
    case K22_D3DFMT_A1R5G5B5:
    case K22_D3DFMT_A4R4G4B4:
        return 2U;
    default:
        return 0U;
    }
}

/* Returns the per-channel color bit depth for Direct3D adapter/display formats. */
u32 CAcknexApp_GetD3DFormatChannelBits(u32 d3d_format)
{
    switch (d3d_format) {
    case K22_D3DFMT_R8G8B8:
    case K22_D3DFMT_A8R8G8B8:
    case K22_D3DFMT_X8R8G8B8:
        return 8U;
    case K22_D3DFMT_R5G6B5:
    case K22_D3DFMT_X1R5G5B5:
    case K22_D3DFMT_A1R5G5B5:
        return 5U;
    case K22_D3DFMT_A4R4G4B4:
    case K22_D3DFMT_A16B16G16R16:
        return 4U;
    case K22_D3DFMT_A8R3G3B2:
    case K22_D3DFMT_A2W10V10U10:
        return 2U;
    case K22_D3DFMT_A2R10G10B10:
    case K22_D3DFMT_A2B10G10R10:
        return 10U;
    default:
        return 0U;
    }
}

/* Releases the application's cached render-target and depth-stencil surfaces. */
u32 CAcknexApp_ReleaseRenderSurfaces(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    K22IUnknown *surface;

    surface = (K22IUnknown *)app->render_target_surface;
    if (surface != NULL) {
        surface->lpVtbl->Release(surface);
        app->render_target_surface = NULL;
    }

    surface = (K22IUnknown *)app->depth_stencil_surface;
    if (surface != NULL) {
        surface->lpVtbl->Release(surface);
        app->depth_stencil_surface = NULL;
    }

    return 0U;
}

/* Invalidates/deletes device objects and releases the Direct3D 9 device interface. */
void CAcknexApp_ReleaseD3DDevice(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;

    if (app->d3d_device != NULL) {
        if (app->device_objects_restored != 0U) {
            app->device_objects_restored = 0U;
            app->vtable->invalidate_device_objects(app);
        }
        if (app->device_active != 0U) {
            app->device_active = 0U;
            app->vtable->delete_device_objects(app);
        }
        app->d3d_device->lpVtbl->Release(app->d3d_device);
        app->d3d_device = NULL;
    }
}

/* Resets the Direct3D 9 device, updates backbuffer info and cursor clipping, and restores objects. */
s32 CAcknexApp_ResetD3DDevice(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    K22IDirect3DSurface9 *back_buffer = NULL;
    s32 status;

    if (app->device_objects_restored != 0U) {
        app->device_objects_restored = 0U;
        app->vtable->invalidate_device_objects(app);
    }

    status = (s32)app->d3d_device->lpVtbl->Reset(app->d3d_device, &app->present_params);
    if (status < 0) {
        return status;
    }

    app->d3d_device->lpVtbl->GetBackBuffer(app->d3d_device, 0U, 0U, 0U, &back_buffer);
    back_buffer->lpVtbl->GetDesc(back_buffer, &app->backbuffer_desc);
    back_buffer->lpVtbl->Release(back_buffer);

    if (app->clip_cursor != 0U) {
        if (app->windowed == 0U) {
            RECT window_rect;
            GetWindowRect((HWND)app->hwnd, &window_rect);
            ClipCursor(&window_rect);
        } else {
            ClipCursor(NULL);
        }
    }

    status = app->vtable->restore_device_objects(app);
    if (status < 0) {
        app->vtable->invalidate_device_objects(app);
        return status;
    }

    app->device_objects_restored = 1U;
    return 0;
}

/* Logs and dispatches a Direct3D environment creation/reset error code. */
s32 CAcknexApp_ReportD3DCreateError(CAcknexApp *self, s32 error_code, s32 error_type)
{
    (void)self;
    (void)error_type;

    Acknex_DiagImpl("\nD3D_Create: %x", error_code);
    Acknex_ErrorDispatch_Error(error_code, NULL, 0);
    return error_code;
}

/* Updates the active window handle and recalculates window scaling for gamma/display changes. */
void CAcknexApp_SetDeviceGamma(u32 hwnd_val)
{
    g_app_state_106 = hwnd_val;
    if (g_app_state_107 == 0U) {
        g_app_state_107 = hwnd_val;
    }
    CAcknexApp_CalculateWindowScale((K22Hwnd)(uintptr_t)hwnd_val, 0, 0);
}

/* Converts active and default 24-bit palettes to 32-bit RGBA and applies palette 0 to the device. */
u32 CAcknexApp_SetD3DPaletteEntries(const void *palette_rgb)
{
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;

    CAcknexApp_ConvertPalette24To32((u8 *)(void *)&g_ren_state_75, (const u8 *)palette_rgb);
    CAcknexApp_ConvertPalette24To32((u8 *)(void *)&g_ren_state_76, (const u8 *)(const void *)&g_bsp_state_97);
    if (device != NULL) {
        device->lpVtbl->SetPaletteEntries(device, 0U, (const void *)&g_ren_state_75);
    }
    return 0U;
}

/* Queries mip level 0 surface descriptor of a texture and caches bytes-per-pixel and D3D format. */
u32 CAcknexApp_QueryTextureSurfaceInfo(K22D3dTexDesc *tex_desc)
{
    K22D3DSurfaceDesc surface_desc;
    u32 d3d_format;

    if (tex_desc == NULL || tex_desc->d3d_tex == NULL) {
        return 0U;
    }

    g_ren_state_68 = (u32)tex_desc->d3d_tex->lpVtbl->GetLevelDesc(
        tex_desc->d3d_tex, 0U, &surface_desc);
    d3d_format = surface_desc.format;
    tex_desc->bytes_per_pixel = CAcknexApp_GetD3DFormatBytesPerPixel(d3d_format);
    tex_desc->d3d_format = d3d_format;
    return d3d_format;
}

/* Reports a Direct3D or DirectPlay failure to diagnostics and the engine error dispatcher. */
s32 CAcknexApp_ReportD3DError(const char *context_label, s32 error_code, s32 status_hr)
{
    if (status_hr == 1) {
        Acknex_DiagImpl("\nError at %s", context_label);
        Acknex_ErrorDispatch_Error(error_code, context_label, 0);
        return 1;
    }

    if (status_hr != 0) {
        const char *driver_err = CAcknexApp_GetDriverErrorString(status_hr);
        Acknex_DiagImpl("\n%s: %x - %s", context_label, status_hr, driver_err);
        Acknex_ErrorDispatch_Error(error_code, (const char *)(const void *)&g_ren_state_77, 0);
    }

    return status_hr;
}

/* Logs the active windowed/fullscreen display resolution and bit depth to the diagnostic log. */
void CAcknexApp_LogDisplayMode(void)
{
    const char *mode_label = (*(const u8 *)(const void *)&g_app_state_103 != 0U) ? "Window" : "Screen";
    u32 bytes_per_pixel = CAcknexApp_GetD3DFormatBytesPerPixel(g_app_state_110);

    Acknex_DiagImpl(
        " -> %s: %dx%dx%dx%d",
        mode_label,
        g_app_state_105,
        g_ren_state_73,
        g_ren_state_74,
        bytes_per_pixel << 3);
}

/* Queries available texture memory from the Direct3D device and updates validity flags. */
void CAcknexApp_QueryVideoMemory(void)
{
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;
    u8 *mem_valid_flag = (u8 *)(void *)&g_app_state_102;

    g_video_free_mem_kb = (s32)device->lpVtbl->GetAvailableTextureMem(device);
    if (g_app_state_101 == 0U) {
        g_app_state_101 = (u32)g_video_free_mem_kb;
        g_video_total_mem_kb = g_video_free_mem_kb;
        Acknex_DiagImpl("\nVideo memory found: %d MB", (u32)g_video_free_mem_kb >> 20);
    }

    if ((u32)g_video_total_mem_kb > K22_VIDMEM_MIN_TOTAL_BYTES &&
        (u32)g_video_total_mem_kb < K22_VIDMEM_MAX_VALID_BYTES &&
        (u32)g_video_free_mem_kb > K22_VIDMEM_MIN_FREE_BYTES &&
        (u32)g_video_free_mem_kb < K22_VIDMEM_MAX_VALID_BYTES) {
        *mem_valid_flag = 1U;
    } else {
        *mem_valid_flag = 0U;
    }
}

/* Frees all six enumeration vector descriptors attached to a D3D device combo entry. */
void CAcknexApp_FreeAdapterModeLists(K22D3DDeviceCombo *device_combo)
{
    K22ArrayList *lists[6];
    u32 idx;

    lists[0] = device_combo->depth_stencil_formats;
    lists[1] = device_combo->multisample_types;
    lists[2] = device_combo->multisample_qualities;
    lists[3] = device_combo->ds_ms_conflicts;
    lists[4] = device_combo->vertex_processing_types;
    lists[5] = device_combo->present_intervals;

    for (idx = 0U; idx < 6U; ++idx) {
        if (lists[idx] != NULL) {
            CAcknexApp_FreeBufferDescriptorData(lists[idx]);
            free(lists[idx]);
        }
    }
}

/* Populates supported presentation intervals for a device combo given device capabilities. */
void CAcknexApp_EnumPresentIntervals(
    K22D3DEnumeration *self,
    const K22D3DDeviceInfo *device_info,
    K22D3DDeviceCombo *device_combo)
{
    static const u32 k_candidate_intervals[6] = {
        K22_D3DPRESENT_INTERVAL_IMMEDIATE,
        K22_D3DPRESENT_INTERVAL_DEFAULT,
        K22_D3DPRESENT_INTERVAL_ONE,
        K22_D3DPRESENT_INTERVAL_TWO,
        K22_D3DPRESENT_INTERVAL_THREE,
        K22_D3DPRESENT_INTERVAL_FOUR
    };
    u32 idx;

    (void)self;

    for (idx = 0U; idx < 6U; ++idx) {
        u32 interval = k_candidate_intervals[idx];

        if (device_combo->is_windowed != 0U &&
            (interval == K22_D3DPRESENT_INTERVAL_TWO ||
             interval == K22_D3DPRESENT_INTERVAL_THREE ||
             interval == K22_D3DPRESENT_INTERVAL_FOUR)) {
            continue;
        }

        if (interval == K22_D3DPRESENT_INTERVAL_DEFAULT ||
            (device_info->caps.presentation_intervals & interval) != 0U) {
            CAcknexApp_VectorPushBack(device_combo->present_intervals, &interval);
        }
    }
}

/* Tests cooperative level when the D3D device is lost and resets it once ready. */
s32 CAcknexApp_HandleDeviceLost(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    s32 status;

    if (app->device_lost == 0U) {
        return K22_D3D_OK;
    }

    status = (s32)app->d3d_device->lpVtbl->TestCooperativeLevel(app->d3d_device);
    if (status < 0) {
        if (status == K22_D3DERR_DEVICELOST) {
            return K22_D3D_OK;
        }
        if (status != K22_D3DERR_DEVICENOTRESET) {
            return status;
        }

        if (app->windowed != 0U) {
            K22D3DAdapterInfo *adapter_info = (app->settings_is_windowed != 0U)
                ? app->windowed_adapter_info
                : app->fullscreen_adapter_info;

            app->d3d9->lpVtbl->GetAdapterDisplayMode(
                app->d3d9,
                adapter_info->adapter_ordinal,
                &app->windowed_display_mode);
            app->present_params.back_buffer_format = app->windowed_display_mode.format;
        }

        status = CAcknexApp_ResetD3DDevice(self);
        if (status < 0) {
            return CAcknexApp_ReportD3DCreateError(self, K22_D3DAPPERR_RESETFAILED, 1);
        }
        return status;
    }

    app->device_lost = 0U;
    return K22_D3D_OK;
}

/* Configures enumeration depth/stencil constraints, creates the D3D app, and caches adapter/caps pointers. */
void CAcknexApp_SetupDisplayFormat(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    K22D3DAdapterInfo *first_adapter;
    K22D3DDeviceInfo *first_device;

    app->hwnd = (K22Hwnd)(uintptr_t)g_ren_state_35;
    if (app->hwnd_focus == NULL) {
        app->hwnd_focus = app->hwnd;
    }
    if (g_app_state_100 != 0U) {
        app->force_software_vp = 1U;
    }

    app->enumeration.app_uses_depth_buffer = 1U;
    if ((g_bsp_state_3 & K22_BSP_HIGH_DEPTH_STENCIL_FLAG) == 0U) {
        app->enumeration.app_min_depth_bits = 15U;
        app->enumeration.app_min_stencil_bits = 0U;
    } else {
        app->enumeration.app_min_depth_bits = 24U;
        app->enumeration.app_min_stencil_bits = 4U;
    }

    g_ren_state_68 = (u32)app->vtable->create_app(app, g_aud_state_53);

    first_adapter = (K22D3DAdapterInfo *)CAcknexApp_GetBufferElementAddress(
        app->enumeration.adapter_info_list, 0);
    first_device = (K22D3DDeviceInfo *)CAcknexApp_GetBufferElementAddress(
        first_adapter->device_info_list, 0);

    g_app_state_15 = (u32)(uintptr_t)&first_device->caps;
    app->adapter_description = first_adapter->description;
}

/* Records depth/stencil and multisample format combinations that cannot be used together. */
void CAcknexApp_EnumMultisampleConflicts(
    K22D3DEnumeration *self,
    K22D3DDeviceCombo *device_combo)
{
    u32 ds_idx;

    for (ds_idx = 0U; ds_idx < device_combo->depth_stencil_formats->count; ++ds_idx) {
        const u32 *ds_fmt_ptr = (const u32 *)CAcknexApp_GetBufferElementAddress(
            device_combo->depth_stencil_formats, (s32)ds_idx);
        u32 ds_format = *ds_fmt_ptr;
        u32 ms_idx;

        for (ms_idx = 0U; ms_idx < device_combo->multisample_types->count; ++ms_idx) {
            const u32 *ms_type_ptr = (const u32 *)CAcknexApp_GetBufferElementAddress(
                device_combo->multisample_types, (s32)ms_idx);
            u32 ms_type = *ms_type_ptr;
            s32 status = (s32)self->d3d9->lpVtbl->CheckDeviceMultiSampleType(
                self->d3d9,
                device_combo->adapter_ordinal,
                device_combo->dev_type,
                ds_format,
                (BOOL)device_combo->is_windowed,
                ms_type,
                NULL);

            if (status < 0) {
                K22D3DMultisampleConflict conflict;
                conflict.ds_format = ds_format;
                conflict.ms_type = ms_type;
                CAcknexApp_VectorPushBack(device_combo->ds_ms_conflicts, &conflict);
            }
        }
    }
}

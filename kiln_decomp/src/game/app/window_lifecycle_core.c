/* Core CAcknexApp dynamic array lists, COM/power helpers, screenshot capture, and D3D9 device setup. */

#include "app/window_lifecycle_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef u32 (K22_COM_CALL *K22SetThreadExecStateFn)(u32 flags);

static u32 select_vertex_processing_flags(const K22AcknexAppState *app)
{
    u32 vp_type = (app->use_windowed_combo != 0)
        ? app->windowed_vertex_processing
        : app->fullscreen_vertex_processing;
    u32 flags;

    switch (vp_type) {
    case K22_VP_SOFTWARE:
        flags = K22_D3DCREATE_SOFTWARE_VP;
        break;
    case K22_VP_MIXED:
        flags = K22_D3DCREATE_MIXED_VP;
        break;
    case K22_VP_HARDWARE:
        flags = K22_D3DCREATE_HARDWARE_VP;
        break;
    case K22_VP_PURE_HARDWARE:
        flags = K22_D3DCREATE_PURE_HARDWARE_VP;
        break;
    default:
        flags = 0U;
        break;
    }

    if (app->multithreaded_device != 0) {
        flags |= K22_D3DCREATE_MULTITHREADED;
    }
    return flags;
}

/* Releases the backing storage owned by a CArrayList descriptor. */
void CAcknexApp_FreeBufferDescriptorData(WindowLifecycleCoreK22ArrayList *self)
{
    if (self->data != NULL) {
        free(self->data);
    }
}

/* Returns the address of element index in either value or reference mode. */
void *CAcknexApp_GetBufferElementAddress(WindowLifecycleCoreK22ArrayList *self, s32 index)
{
    if (self->type == K22_ARRAYLIST_VALUE) {
        u8 *base_bytes = (u8 *)self->data;
        return base_bytes + (size_t)self->bytes_per_entry * (size_t)index;
    } else {
        void **entries = (void **)self->data;
        return entries[index];
    }
}

/* Initializes a CArrayList descriptor for inline values or 4-byte references. */
void CAcknexApp_InitBufferDescriptor(WindowLifecycleCoreK22ArrayList *self, s32 type, u32 entry_bytes)
{
    u32 stride = (type == K22_ARRAYLIST_REFERENCE) ? (u32)sizeof(void *) : entry_bytes;

    self->type = type;
    self->data = NULL;
    self->bytes_per_entry = stride;
    self->count = 0U;
    self->capacity = 0U;
}

/* Rounds value up to the next power of two when at least the minimum texture size. */
s32 CAcknexApp_RoundUpPowerOfTwo(s32 value)
{
    s32 min_size = (s32)g_ren_state_20;
    s32 shifted;
    u32 bit_index;

    if (value < min_size) {
        return min_size;
    }
    shifted = (value - 1) >> 1;
    bit_index = 0U;
    while (shifted != 0) {
        shifted >>= 1;
        bit_index += 1U;
    }
    bit_index += 1U;
    return (s32)(1U << (bit_index & K22_SHIFT_MASK_32));
}

/* Expands a 256-entry 24-bit RGB palette into 32-bit RGBA entries with opaque alpha. */
void CAcknexApp_ConvertPalette24To32(u8 *dst_rgba, const u8 *src_rgb)
{
    s32 entry_idx;

    if (src_rgb == NULL) {
        return;
    }
    for (entry_idx = 0; entry_idx < K22_PALETTE_ENTRY_COUNT; entry_idx += 1) {
        dst_rgba[0] = src_rgb[0];
        dst_rgba[1] = src_rgb[1];
        dst_rgba[2] = src_rgb[2];
        dst_rgba[3] = 0xFFU;
        src_rgb += 3;
        dst_rgba += 4;
    }
}

/* Reference-counted single-threaded COM initialization returning 0 on success. */
u32 CAcknexApp_InitializeCOM(void)
{
    HRESULT init_hr;

    if (g_app_state_124 != 0U) {
        g_app_state_124 += 1U;
        return 0U;
    }
    init_hr = CoInitialize(NULL);
    if (init_hr < 0 || init_hr > 1) {
        return K22_COM_INIT_FAILED;
    }
    g_app_state_124 = 1U;
    return 0U;
}

/* Formats a human-readable Direct3D driver error string into the shared static buffer. */
char *CAcknexApp_GetDriverErrorString(s32 error_code)
{
    char *error_buf = (char *)(void *)&g_ren_state_77;
    const char *desc = mw_proc_0055c152(error_code);

    strncpy(error_buf, desc, K22_ERR_BUF_MAX_LEN);
    if (error_buf[0] == '\0') {
        sprintf(error_buf, "driver failure %x", (u32)error_code);
    }
    return error_buf;
}

/* Returns 1 if entry_data is already present in the CArrayList, otherwise 0. */
u8 CAcknexApp_VectorContains(WindowLifecycleCoreK22ArrayList *self, const void *entry_data)
{
    u32 index;

    for (index = 0U; index < self->count; index += 1U) {
        if (self->type == K22_ARRAYLIST_VALUE) {
            const u8 *base_bytes = (const u8 *)self->data;
            const void *elem = base_bytes + (size_t)self->bytes_per_entry * (size_t)index;
            if (memcmp(elem, entry_data, self->bytes_per_entry) == 0) {
                return 1U;
            }
        } else {
            const void *const *entries = (const void *const *)self->data;
            if (entries[index] == entry_data) {
                return 1U;
            }
        }
    }
    return 0U;
}

/* Presents the back buffer, marks lost devices, and advances the frame counter. */
void CAcknexApp_PresentFrame(CAcknexApp *self)
{
    K22AcknexAppState *app = (K22AcknexAppState *)(void *)self;
    K22D3dDevice9Com *device = app->d3d_device;
    s32 present_hr;

    if (app->windowed == 0U) {
        SetFocus((HWND)app->hwnd);
    }
    present_hr = device->lpVtbl->Present(device, NULL, NULL, NULL, NULL);
    g_ren_state_68 = (u32)present_hr;
    if (present_hr == K22_D3DERR_DEVICELOST) {
        app->device_lost = 1U;
    }
    app->surface_format += 1;
}

/* Invokes SetThreadExecutionState dynamically from kernel32.dll to prevent system sleep. */
void CAcknexApp_PreventSystemSleep(void)
{
    char sys_dir[K22_SYS_DIR_MAX_CHARS];
    HMODULE kernel32;

    GetSystemDirectoryA(sys_dir, K22_SYS_DIR_MAX_CHARS);
    lstrcatA(sys_dir, "\\kernel32.dll");
    kernel32 = LoadLibraryA(sys_dir);
    if (kernel32 != NULL) {
        K22SetThreadExecStateFn set_exec_state =
            (K22SetThreadExecStateFn)(void *)GetProcAddress(kernel32, "SetThreadExecutionState");
        if (set_exec_state != NULL) {
            set_exec_state(K22_ES_KEEP_AWAKE);
        }
        FreeLibrary(kernel32);
    }
}

/* Switches window chrome and menu bar visibility between windowed and fullscreen states. */
u32 CAcknexApp_ToggleWindowedMenu(CAcknexApp *self)
{
    K22AcknexAppState *app = (K22AcknexAppState *)(void *)self;

    if (app->windowed != 0U) {
        SetWindowLongA((HWND)app->hwnd, K22_GWL_STYLE, app->window_style);
        if (app->hmenu != NULL) {
            SetMenu((HWND)app->hwnd, (HMENU)app->hmenu);
            app->hmenu = NULL;
        }
    } else {
        SetWindowLongA((HWND)app->hwnd, K22_GWL_STYLE, K22_WS_FULLSCREEN);
        if (app->hmenu == NULL) {
            app->hmenu = (K22Hmenu)GetMenu((HWND)app->hwnd);
            SetMenu((HWND)app->hwnd, NULL);
        }
    }
    return 0U;
}

/* Computes screen-space client bounds, center coordinates, and input scaling factors. */
void CAcknexApp_CalculateWindowScale(K22Hwnd hwnd, s32 width, s32 height)
{
    RECT client_rect;
    POINT top_left;
    POINT bottom_right;
    s32 client_w;
    s32 client_h;
    f64 scale_x;
    f64 scale_y;
    u32 scale_words[2];

    if (width != 0) {
        g_app_state_170 = (u32)width;
    }
    if (height != 0) {
        g_app_state_171 = (u32)height;
    }

    g_app_state_174 = (u32)(GetSystemMetrics(SM_CXSCREEN) - 1);
    g_app_state_175 = (u32)(GetSystemMetrics(SM_CYSCREEN) - 1);

    GetClientRect((HWND)hwnd, &client_rect);
    top_left.x = client_rect.left;
    top_left.y = client_rect.top;
    bottom_right.x = client_rect.right;
    bottom_right.y = client_rect.bottom;
    ClientToScreen((HWND)hwnd, &top_left);
    ClientToScreen((HWND)hwnd, &bottom_right);

    client_w = (s32)(bottom_right.x - top_left.x);
    client_h = (s32)(bottom_right.y - top_left.y);

    g_app_state_162 = (u32)top_left.x;
    g_app_state_163 = (u32)top_left.y;
    g_app_state_164 = (u32)(top_left.x + client_w / 2);
    g_app_state_165 = (u32)(top_left.y + client_h / 2);

    scale_x = (f64)(s32)g_app_state_170 / (f64)client_w;
    scale_y = (f64)(s32)g_app_state_171 / (f64)client_h;
    memcpy(scale_words, &scale_x, sizeof(scale_x));
    g_app_state_5 = scale_words[0];
    g_app_state_6 = scale_words[1];
    memcpy(scale_words, &scale_y, sizeof(scale_y));
    g_app_state_7 = scale_words[0];
    g_app_state_8 = scale_words[1];
}

/* Appends entry_data to the CArrayList, doubling backing capacity when full. */
s32 CAcknexApp_VectorPushBack(WindowLifecycleCoreK22ArrayList *self, const void *entry_data)
{
    if (self->bytes_per_entry == 0U) {
        return K22_HRESULT_FAIL;
    }

    if (self->data == NULL || (self->count + 1U) > self->capacity) {
        u32 next_capacity = (self->capacity == 0U)
            ? K22_ARRAYLIST_INIT_CAP
            : (self->capacity * 2U);
        void *next_buf = crt_operator_new(self->bytes_per_entry * next_capacity);

        if (next_buf == NULL) {
            return K22_HRESULT_OUTOFMEMORY;
        }
        if (self->data != NULL) {
            memcpy(next_buf, self->data, (size_t)self->count * (size_t)self->bytes_per_entry);
            free(self->data);
        }
        self->data = next_buf;
        self->capacity = next_capacity;
    }

    if (self->type != K22_ARRAYLIST_VALUE) {
        const void **entries = (const void **)self->data;
        entries[self->count] = entry_data;
    } else {
        u8 *dst_bytes = (u8 *)self->data + (size_t)self->count * (size_t)self->bytes_per_entry;
        memcpy(dst_bytes, entry_data, self->bytes_per_entry);
    }
    self->count += 1U;
    return 0;
}

/* Walks and frees every node in a singly linked engine allocation chain. */
void CAcknexApp_FreeLinkedNodeChain(WindowLifecycleCoreK22LinkedNode **head_ptr)
{
    while (*head_ptr != NULL) {
        WindowLifecycleCoreK22LinkedNode *node = *head_ptr;
        WindowLifecycleCoreK22LinkedNode *next_node = node->next;
        Acknex_StrForNumImpl(node);
        *head_ptr = next_node;
    }
}

/* Clears and presents the swap chain three times to flush stale back buffers. */
void CAcknexApp_ClearAndFlipBuffers(void)
{
    K22D3dDevice9Com **device_slot = (K22D3dDevice9Com **)(void *)&g_ren_state_72;
    s32 pass_idx;

    for (pass_idx = 0; pass_idx < K22_CLEAR_PASS_COUNT; pass_idx += 1) {
        K22D3dDevice9Com *device = *device_slot;
        device->lpVtbl->Clear(device, 0U, NULL, K22_D3DCLEAR_TARGET, 0U, 1.0f, 0U);
        CAcknexApp_PresentFrame(&g_acknex_app);
    }
}

/* Captures the D3D9 back buffer and writes it as BMP, JPG, PNG, or DDS based on extension. */
void CAcknexApp_CaptureScreenshotToFile(const char *filename)
{
    u8 *in_scene = (u8 *)(void *)&g_ren_state_79;
    K22D3dDevice9Com **device_slot = (K22D3dDevice9Com **)(void *)&g_ren_state_72;
    K22D3dDevice9Com *device = *device_slot;
    K22D3dSurface9Com *back_surface = NULL;
    const char *ext;
    char ext_first;
    u32 image_format = K22_D3DXIFF_BMP;
    s32 call_hr;

    if (*in_scene != 0U && device != NULL) {
        *in_scene = 0U;
        device->lpVtbl->EndScene(device);
        device = *device_slot;
    }

    call_hr = device->lpVtbl->GetBackBuffer(
        device, 0U, 0U, K22_D3DBACKBUFFER_TYPE_MONO, &back_surface);
    g_ren_state_68 = (u32)call_hr;
    CAcknexApp_ReportD3DError("D3D_GetBackBuffer", K22_ERR_D3D_GETBACKBUFFER, call_hr);

    ext = Acknex_Thunk_strrchr(filename);
    ext_first = (ext != NULL) ? ext[0] : '\0';
    if (ext_first == 'd') {
        image_format = K22_D3DXIFF_DDS;
    } else if (ext_first == 'j') {
        image_format = K22_D3DXIFF_JPG;
    } else if (ext_first == 'p') {
        image_format = K22_D3DXIFF_PNG;
    }

    g_ren_state_68 = (u32)mw_proc_00481593(filename, image_format, back_surface, NULL, NULL);
    back_surface->lpVtbl->Release(back_surface);
}

/* Updates back-buffer dimensions and resets the D3D9 device when client bounds change. */
s32 CAcknexApp_OnWindowResize(CAcknexApp *self)
{
    K22AcknexAppState *app = (K22AcknexAppState *)(void *)self;
    K22Rect prev_client = app->client_bounds_rect;
    s32 prev_width = prev_client.right - prev_client.left;
    s32 prev_height = prev_client.bottom - prev_client.top;
    s32 new_width;
    s32 new_height;
    s32 reset_hr = 0;

    if (app->in_mode_switch != 0U) {
        return 0;
    }

    GetWindowRect((HWND)app->hwnd, (LPRECT)&app->window_bounds_rect);
    GetClientRect((HWND)app->hwnd, (LPRECT)&app->client_bounds_rect);

    new_width = app->client_bounds_rect.right - app->client_bounds_rect.left;
    new_height = app->client_bounds_rect.bottom - app->client_bounds_rect.top;
    if (prev_width == new_width && prev_height == new_height) {
        return 0;
    }

    app->vtable->Pause(app, 1);
    app->present_params.back_buffer_width = (u32)new_width;
    app->present_params.back_buffer_height = (u32)new_height;
    app->windowed_back_buffer_width = new_width;
    app->windowed_back_buffer_height = new_height;

    if (app->d3d_device != NULL) {
        reset_hr = CAcknexApp_ResetD3DDevice(self);
        if (reset_hr == K22_D3DERR_DEVICELOST) {
            app->device_lost = 1U;
            app->vtable->Pause(app, 0);
            return K22_D3DERR_DEVICELOST;
        }
    }

    app->vtable->Pause(app, 0);
    return reset_hr;
}

/* Creates the D3D9 device, queries capabilities/back-buffer desc, and initializes device objects. */
s32 CAcknexApp_Initialize3DEnvironment(CAcknexApp *self)
{
    K22AcknexAppState *app = (K22AcknexAppState *)(void *)self;
    const K22D3dDeviceSelection *device_info = (app->use_windowed_combo != 0U)
        ? app->windowed_device_info
        : app->fullscreen_device_info;
    const K22D3dDeviceSelection *device_combo;
    K22D3dSurface9Com *back_buffer = NULL;
    u32 behavior_flags;
    s32 init_hr;

    app->windowed = app->use_windowed_combo;
    app->vtable->AdjustWindowForChange(app);
    app->vtable->BuildPresentParamsFromSettings(app);

    behavior_flags = select_vertex_processing_flags(app);
    device_combo = (app->use_windowed_combo != 0U)
        ? app->windowed_device_combo
        : app->fullscreen_device_combo;

    init_hr = app->d3d9->lpVtbl->CreateDevice(
        app->d3d9,
        device_combo->adapter_ordinal,
        device_info->dev_type,
        app->hwnd_focus,
        behavior_flags,
        &app->present_params,
        &app->d3d_device);
    g_ren_state_68 = (u32)init_hr;
    if (init_hr < 0) {
        return init_hr;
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

    app->d3d_device->lpVtbl->GetDeviceCaps(app->d3d_device, app->d3d_caps);
    app->create_flags = behavior_flags;

    g_ren_state_68 = (u32)app->d3d_device->lpVtbl->GetBackBuffer(
        app->d3d_device, 0U, 0U, K22_D3DBACKBUFFER_TYPE_MONO, &back_buffer);
    back_buffer->lpVtbl->GetDesc(back_buffer, app->back_buffer_desc);
    back_buffer->lpVtbl->Release(back_buffer);

    if (app->clip_cursor != 0U) {
        if (app->windowed == 0U) {
            RECT clip_rect;
            GetWindowRect((HWND)app->hwnd, &clip_rect);
            ClipCursor(&clip_rect);
        } else {
            ClipCursor(NULL);
        }
    }

    init_hr = app->vtable->InitDeviceObjects(app);
    if (init_hr < 0) {
        app->vtable->DeleteDeviceObjects(app);
        CAcknexApp_ReleaseD3DDevice(self);
        return init_hr;
    }

    app->device_active = 1U;
    init_hr = app->vtable->RestoreDeviceObjects(app);
    if (init_hr < 0) {
        app->vtable->InvalidateDeviceObjects(app);
        CAcknexApp_ReleaseD3DDevice(self);
        return init_hr;
    }

    app->device_objects_restored = 1U;
    return 0;
}

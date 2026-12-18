/* Direct3D 9 adapter/mode enumeration, video mode switching, screen capture, text, and bump/cubemap generation. */

#include "app/d3d9_device_ext.h"
#include <stdlib.h>
#include <string.h>

static void K22_THISCALL vtbl_ext_adjust_window_for_change(K22D3DApplication *app)
{
    CAcknexApp_ToggleWindowedMenu((CAcknexApp *)app);
}

static const K22D3DAppVtbl s_d3d_ext_base_vtable = {
    NULL,
    vtbl_ext_adjust_window_for_change,
    { NULL, NULL, NULL, NULL },
    NULL,
    { NULL, NULL },
    NULL,
    NULL,
    NULL,
    NULL,
    { NULL, NULL, NULL }
};

/* Allocates and initializes a K22ArrayList descriptor, returning NULL on OOM. */
static K22ArrayList *alloc_ext_array_list(s32 list_type, u32 entry_bytes)
{
    K22ArrayList *list = (K22ArrayList *)crt_operator_new((u32)sizeof(K22ArrayList));
    if (list == NULL) {
        return NULL;
    }
    CAcknexApp_InitBufferDescriptor(list, list_type, entry_bytes);
    return list;
}

/* qsort comparator ordering K22D3DDisplayMode entries by width, height, format, and refresh rate. */
static int compare_d3d_display_modes(const void *lhs_ptr, const void *rhs_ptr)
{
    const K22D3DDisplayMode *lhs = (const K22D3DDisplayMode *)lhs_ptr;
    const K22D3DDisplayMode *rhs = (const K22D3DDisplayMode *)rhs_ptr;

    if (lhs->width > rhs->width) {
        return 1;
    }
    if (lhs->width < rhs->width) {
        return -1;
    }

    if (lhs->height > rhs->height) {
        return 1;
    }
    if (lhs->height < rhs->height) {
        return -1;
    }

    if ((s32)lhs->format > (s32)rhs->format) {
        return 1;
    }
    if ((s32)lhs->format < (s32)rhs->format) {
        return -1;
    }

    if (lhs->refresh_rate > rhs->refresh_rate) {
        return 1;
    }
    if (lhs->refresh_rate < rhs->refresh_rate) {
        return -1;
    }

    return 0;
}

/* Releases cached device textures, updates the system cursor, tears down D3D buffers, and clears the device global. */
void CAcknexApp_ResetRenderPipeline(void)
{
    CAcknexApp_ReleaseDeviceTextures();
    CAcknexApp_UpdateSystemCursor();
    CAcknexApp_ReleaseD3DBuffers(&g_acknex_app);
    g_ren_state_34 = 0U;
}

/* Frees all enumerated adapter entries and allowed adapter format lists. */
void CAcknexApp_FreeAllAdapters(K22D3DEnumeration *self)
{
    if (self->adapter_info_list != NULL) {
        u32 idx;
        for (idx = 0U; idx < self->adapter_info_list->count; ++idx) {
            K22D3DAdapterInfo *adapter_info = (K22D3DAdapterInfo *)CAcknexApp_GetBufferElementAddress(
                self->adapter_info_list, (s32)idx);
            if (adapter_info != NULL) {
                CAcknexApp_FreeAdapterInfo(adapter_info);
                free(adapter_info);
            }
        }
        CAcknexApp_FreeBufferDescriptorData(self->adapter_info_list);
        free(self->adapter_info_list);
    }

    if (self->allowed_adapter_format_list != NULL) {
        CAcknexApp_FreeBufferDescriptorData(self->allowed_adapter_format_list);
        free(self->allowed_adapter_format_list);
    }
}

/* Switches display resolution/mode, reinitializing DirectInput mouse on windowed/fullscreen transitions. */
u8 CAcknexApp_SetVideoMode(
    s32 width,
    s32 height,
    u32 bpp,
    u32 fullscreen)
{
    u8 mode_changed = (fullscreen != g_ren_state_70) ? 1U : 0U;

    CRenderEngine_ReleaseDefaultPoolTextures();
    if (mode_changed != 0U) {
        CAcknexApp_ReleaseMouseDevice();
    }

    g_ren_state_68 = (u32)CAcknexApp_ResizeD3D(
        &g_acknex_app, width, height, (s32)bpp, (s32)fullscreen);

    if (mode_changed != 0U) {
        CAcknexApp_InitDirectInputMouse((K22Hwnd)(uintptr_t)g_app_state_106);
    }

    CAcknexApp_CalculateWindowScale((K22Hwnd)(uintptr_t)g_app_state_106, width, height);

    g_ren_state_34 = g_ren_state_72;
    g_app_state_16 = g_app_state_106;
    g_ren_state_35 = g_app_state_106;
    g_app_state_15 = (u32)(uintptr_t)&g_app_state_109;
    return ((s32)g_ren_state_68 >= 0) ? 1U : 0U;
}

/* Enumerates all Direct3D 9 adapters, filtered display modes, and device capabilities. */
s32 CAcknexApp_EnumerateAllD3DAdaptersAndModes(K22D3DEnumeration *self)
{
    static const u32 k_allowed_formats[K22_D3D_ALLOWED_ADAPTER_FMT_COUNT] = {
        K22_D3DFMT_X8R8G8B8,
        K22_D3DFMT_X1R5G5B5,
        K22_D3DFMT_R5G6B5,
        K22_D3DFMT_A2B10G10R10
    };
    K22ArrayList adapter_formats;
    u32 fmt_idx;
    u32 adapter_count;
    u32 adapter_idx;

    CAcknexApp_InitBufferDescriptor(&adapter_formats, K22_ARRAYLIST_VALUE_MODE, 4U);
    if (self->d3d9 == NULL) {
        CAcknexApp_FreeBufferDescriptorData(&adapter_formats);
        return K22_E_FAIL;
    }

    self->adapter_info_list = alloc_ext_array_list(K22_ARRAYLIST_PTR_MODE, 0U);
    if (self->adapter_info_list == NULL) {
        CAcknexApp_FreeBufferDescriptorData(&adapter_formats);
        return K22_E_OUTOFMEMORY;
    }

    self->allowed_adapter_format_list = alloc_ext_array_list(K22_ARRAYLIST_VALUE_MODE, 4U);
    if (self->allowed_adapter_format_list == NULL) {
        CAcknexApp_FreeBufferDescriptorData(&adapter_formats);
        return K22_E_OUTOFMEMORY;
    }

    for (fmt_idx = 0U; fmt_idx < K22_D3D_ALLOWED_ADAPTER_FMT_COUNT; ++fmt_idx) {
        u32 allowed_fmt = k_allowed_formats[fmt_idx];
        s32 push_status = CAcknexApp_VectorPushBack(
            self->allowed_adapter_format_list, &allowed_fmt);
        if (push_status < 0) {
            CAcknexApp_FreeBufferDescriptorData(&adapter_formats);
            return push_status;
        }
    }

    adapter_count = self->d3d9->lpVtbl->GetAdapterCount(self->d3d9);
    for (adapter_idx = 0U; adapter_idx < adapter_count; ++adapter_idx) {
        K22D3DAdapterInfo *adapter_info = (K22D3DAdapterInfo *)crt_operator_new(
            (u32)sizeof(K22D3DAdapterInfo));
        u32 allowed_idx;
        s32 enum_status;

        if (adapter_info == NULL) {
            CAcknexApp_FreeBufferDescriptorData(&adapter_formats);
            return K22_E_OUTOFMEMORY;
        }

        adapter_info->display_mode_list = alloc_ext_array_list(
            K22_ARRAYLIST_VALUE_MODE, (u32)sizeof(K22D3DDisplayMode));
        adapter_info->device_info_list = alloc_ext_array_list(K22_ARRAYLIST_PTR_MODE, 0U);
        if (adapter_info->display_mode_list == NULL ||
            adapter_info->device_info_list == NULL) {
            CAcknexApp_FreeAdapterInfo(adapter_info);
            free(adapter_info);
            CAcknexApp_FreeBufferDescriptorData(&adapter_formats);
            return K22_E_OUTOFMEMORY;
        }

        adapter_info->adapter_ordinal = adapter_idx;
        self->d3d9->lpVtbl->GetAdapterIdentifier(
            self->d3d9, adapter_idx, 0U, adapter_info->driver);

        adapter_formats.count = 0U;
        for (allowed_idx = 0U;
             allowed_idx < self->allowed_adapter_format_list->count;
             ++allowed_idx) {
            u32 check_fmt = *(const u32 *)CAcknexApp_GetBufferElementAddress(
                self->allowed_adapter_format_list, (s32)allowed_idx);
            u32 mode_count = self->d3d9->lpVtbl->GetAdapterModeCount(
                self->d3d9, adapter_idx, check_fmt);
            u32 mode_idx;

            for (mode_idx = 0U; mode_idx < mode_count; ++mode_idx) {
                K22D3DDisplayMode disp_mode;
                self->d3d9->lpVtbl->EnumAdapterModes(
                    self->d3d9, adapter_idx, check_fmt, mode_idx, &disp_mode);

                if (disp_mode.width >= self->app_min_fullscreen_width &&
                    disp_mode.height >= self->app_min_fullscreen_height &&
                    CAcknexApp_GetD3DFormatChannelBits(disp_mode.format) >=
                    self->app_min_color_channel_bits) {
                    CAcknexApp_VectorPushBack(adapter_info->display_mode_list, &disp_mode);
                    if (CAcknexApp_VectorContains(&adapter_formats, &disp_mode.format) == 0U) {
                        CAcknexApp_VectorPushBack(&adapter_formats, &disp_mode.format);
                    }
                }
            }
        }

        qsort(
            CAcknexApp_GetBufferElementAddress(adapter_info->display_mode_list, 0),
            adapter_info->display_mode_list->count,
            sizeof(K22D3DDisplayMode),
            compare_d3d_display_modes);

        enum_status = CAcknexApp_EnumDeviceTypes(self, adapter_info, &adapter_formats);
        if (enum_status < 0) {
            CAcknexApp_FreeAdapterInfo(adapter_info);
            free(adapter_info);
            CAcknexApp_FreeBufferDescriptorData(&adapter_formats);
            return enum_status;
        }

        if (adapter_info->device_info_list->count == 0U) {
            CAcknexApp_FreeAdapterInfo(adapter_info);
            free(adapter_info);
            continue;
        }

        CAcknexApp_VectorPushBack(self->adapter_info_list, adapter_info);
    }

    CAcknexApp_FreeBufferDescriptorData(&adapter_formats);
    return K22_D3D_OK;
}

/* Resets the base vtable and releases all adapter enumeration data during CAcknexApp teardown. */
void CAcknexApp_CleanupDeviceResources(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;

    app->vtable = &s_d3d_ext_base_vtable;
    CAcknexApp_FreeAllAdapters(&app->enumeration);
}

/* Dispatches the last recorded D3D HRESULT error under the given bump/cube context label. */
void CAcknexApp_SetBumpMapTextureParams(const char *context_label)
{
    CAcknexApp_ReportD3DError(context_label, K22_D3D_DIAG_ERR_CODE, (s32)g_ren_state_68);
}

/* Ensures the D3D device is healthy and enters a BeginScene block if not already active. */
u32 CAcknexApp_BeginScene(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;

    if (app->depth_stencil_bound != 0U) {
        return 1U;
    }

    if (app->d3d_device != NULL) {
        s32 status = CAcknexApp_HandleDeviceLost(self);
        if (status >= 0) {
            status = (s32)app->d3d_device->lpVtbl->BeginScene(app->d3d_device);
            if (status >= 0) {
                app->depth_stencil_bound = 1U;
                return 1U;
            }
        }
    }

    return 0U;
}

/* Ends any active scene, releases the previous texture, and loads a texture from disk via D3DX. */
void CAcknexApp_LoadTextureFromFile(
    K22D3dTexDesc *tex_desc,
    const char *filename,
    u32 load_flags)
{
    u8 *in_scene_flag = (u8 *)(void *)&g_ren_state_79;
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;
    s32 target_width;
    s32 target_height;
    u8 image_info[K22_D3DX_IMAGE_INFO_BYTES];
    K22IDirect3DTexture9 *new_tex = NULL;

    if (tex_desc == NULL) {
        return;
    }

    if (*in_scene_flag != 0U && device != NULL) {
        *in_scene_flag = 0U;
        device->lpVtbl->EndScene(device);
    }

    if (tex_desc->d3d_tex != NULL) {
        tex_desc->d3d_tex->lpVtbl->Release(tex_desc->d3d_tex);
        tex_desc->d3d_tex = NULL;
    }

    if ((load_flags & K22_TEX_LOAD_DEFAULT_SIZE_FLAG) == 0U) {
        target_width = tex_desc->width;
        target_height = tex_desc->height;
    } else {
        target_width = -1;
        target_height = -1;
    }

    g_ren_state_68 = (u32)mw_proc_004833f5(
        device,
        filename,
        target_width,
        target_height,
        (u32)tex_desc->mip_levels,
        0U,
        tex_desc->d3d_format,
        K22_D3DPOOL_MANAGED,
        K22_D3DX_FILTER_NONE,
        K22_D3DX_FILTER_DEFAULT,
        0U,
        image_info,
        NULL,
        &new_tex);
    tex_desc->d3d_tex = new_tex;
    CAcknexApp_ReportD3DError("D3D_LoadFile", K22_D3D_DIAG_ERR_CODE, (s32)g_ren_state_68);
}

/* Copies the active Direct3D backbuffer (or a sub-rectangle) into a texture's mip level 0. */
void CAcknexApp_CaptureScreenToTexture(
    K22D3dTexDesc *tex_desc,
    const K22Rect *src_rect)
{
    u8 *in_scene_flag = (u8 *)(void *)&g_ren_state_79;
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;
    K22IDirect3DSurface9 *dst_surface = NULL;
    K22IDirect3DSurface9 *back_buffer = NULL;
    K22Rect dst_rect;
    u32 filter_mode;

    if (tex_desc == NULL || tex_desc->d3d_tex == NULL) {
        return;
    }

    if (*in_scene_flag != 0U && device != NULL) {
        *in_scene_flag = 0U;
        device->lpVtbl->EndScene(device);
    }

    g_ren_state_68 = (u32)tex_desc->d3d_tex->lpVtbl->GetSurfaceLevel(
        tex_desc->d3d_tex, 0U, &dst_surface);
    CAcknexApp_ReportD3DError("D3D_Screen2Tex", K22_D3D_DIAG_ERR_CODE, (s32)g_ren_state_68);

    g_ren_state_68 = (u32)device->lpVtbl->GetBackBuffer(
        device, 0U, 0U, 0U, &back_buffer);
    CAcknexApp_ReportD3DError("D3D_GetBackBuffer", K22_D3D_DIAG_ERR_CODE, (s32)g_ren_state_68);

    dst_rect.left = 0;
    dst_rect.top = 0;
    dst_rect.right = tex_desc->src_width;
    dst_rect.bottom = tex_desc->src_height;

    filter_mode = (src_rect != NULL) ? K22_D3DX_FILTER_NONE : K22_D3DX_FILTER_LINEAR;
    g_ren_state_68 = (u32)mw_proc_004825b3(
        dst_surface,
        NULL,
        &dst_rect,
        back_buffer,
        NULL,
        src_rect,
        filter_mode,
        0U);

    back_buffer->lpVtbl->Release(back_buffer);
    dst_surface->lpVtbl->Release(dst_surface);
}

/* Draws formatted debug/overlay text using the specified ID3DXFont or a lazily created Arial font. */
void CAcknexApp_RenderD3DText(
    const char *text,
    s32 pos_x,
    s32 pos_y,
    u32 color,
    K22ID3DXFont *font,
    u32 format_flags)
{
    K22ID3DXFont *active_font = font;
    K22Rect draw_rect;

    if (active_font == NULL) {
        active_font = (K22ID3DXFont *)(uintptr_t)g_ren_state_78;
        if (active_font == NULL) {
            K22D3DXFontDescA font_desc;
            K22ID3DXFont *created_font = NULL;

            memset(&font_desc, 0, sizeof(font_desc));
            font_desc.height = K22_D3D_DEFAULT_FONT_HEIGHT;
            font_desc.weight = K22_D3D_DEFAULT_FONT_WEIGHT;
            font_desc.char_set = 1U;
            font_desc.pitch_and_family = 4U;
            strncpy(font_desc.face_name, "Arial", sizeof(font_desc.face_name) - 1U);

            if (g_ren_state_78 != 0U) {
                K22ID3DXFont *prev_font = (K22ID3DXFont *)(uintptr_t)g_ren_state_78;
                prev_font->lpVtbl->Release(prev_font);
                g_ren_state_78 = 0U;
            }

            mw_proc_0048355d(
                (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72,
                &font_desc,
                &created_font);
            g_ren_state_78 = (u32)(uintptr_t)created_font;
            active_font = created_font;
            if (active_font == NULL) {
                return;
            }
        }
    }

    draw_rect.left = pos_x;
    draw_rect.top = pos_y;
    draw_rect.right = (s32)g_ren_state_73 - 1;
    draw_rect.bottom = (s32)g_ren_state_74 - 1;

    if ((format_flags & K22_TEXT_FORMAT_CENTER_X) != 0U) {
        draw_rect.left = pos_x - draw_rect.right;
        draw_rect.right += pos_x;
    }

    CAcknexApp_BeginScene(&g_acknex_app);
    active_font->lpVtbl->DrawTextA(active_font, NULL, text, -1, &draw_rect, format_flags, color);
}

/* Generates a cubemap from 6 horizontal strip faces or converts a texture into a normal/V8U8 bump map. */
static s32 build_cubemap_from_strip(K22D3dTexDesc *tex_desc)
{
    static const s32 k_face_strip_order[K22_D3D_CUBEMAP_FACE_COUNT] = { 2, 0, 5, 4, 1, 3 };
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;
    K22IDirect3DCubeTexture9 *cube_tex = NULL;
    K22IDirect3DSurface9 *src_surface = NULL;
    s32 face_idx;

    if ((tex_desc->flags & K22_TEX_CUBEMAP_FLAG) != 0U) {
        return 0;
    }

    g_ren_state_68 = (u32)mw_proc_00481b01(
        device,
        (u32)tex_desc->height,
        1U,
        0U,
        tex_desc->d3d_format,
        K22_D3DPOOL_MANAGED,
        &cube_tex);
    CAcknexApp_SetBumpMapTextureParams("D3D_TexCreateCube");

    g_ren_state_68 = (u32)tex_desc->d3d_tex->lpVtbl->GetSurfaceLevel(
        tex_desc->d3d_tex, 0U, &src_surface);

    for (face_idx = 0; face_idx < K22_D3D_CUBEMAP_FACE_COUNT; ++face_idx) {
        K22IDirect3DSurface9 *cube_face = NULL;
        s32 strip_slot = k_face_strip_order[face_idx];
        K22Rect face_rect;

        g_ren_state_68 = (u32)cube_tex->lpVtbl->GetCubeMapSurface(
            cube_tex, (u32)face_idx, 0U, &cube_face);
        if ((s32)g_ren_state_68 < 0) {
            break;
        }

        face_rect.left = strip_slot * tex_desc->height;
        face_rect.top = 0;
        face_rect.right = (strip_slot + 1) * tex_desc->height;
        face_rect.bottom = tex_desc->height;

        g_ren_state_68 = (u32)mw_proc_004825b3(
            cube_face,
            NULL,
            NULL,
            src_surface,
            NULL,
            &face_rect,
            K22_D3DX_FILTER_NONE,
            0U);
        cube_face->lpVtbl->Release(cube_face);
        if ((s32)g_ren_state_68 < 0) {
            break;
        }
    }

    src_surface->lpVtbl->Release(src_surface);

    if (g_ren_state_68 != 0U) {
        cube_tex->lpVtbl->Release(cube_tex);
        return (s32)g_ren_state_68;
    }

    if (tex_desc->d3d_tex != NULL) {
        tex_desc->d3d_tex->lpVtbl->Release(tex_desc->d3d_tex);
        tex_desc->d3d_tex = NULL;
    }
    tex_desc->d3d_tex = (K22IDirect3DTexture9 *)cube_tex;
    tex_desc->flags |= K22_TEX_CUBEMAP_FLAG;
    return (s32)g_ren_state_68;
}

/* Computes V8U8 signed gradient derivatives from an ARGB8888 height map into a V8U8 texture. */
static s32 build_v8u8_bumpmap(K22D3dTexDesc *tex_desc)
{
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;
    K22IDirect3DTexture9 *src_tex = tex_desc->d3d_tex;
    K22IDirect3DTexture9 *bump_tex = NULL;
    K22D3DSurfaceDesc surf_desc;
    K22D3DLockedRect src_locked;
    K22D3DLockedRect dst_locked;
    const u8 *src_base;
    u8 *dst_row;
    u32 row_idx;

    g_ren_state_68 = (u32)mw_proc_00481a91(
        device,
        (u32)tex_desc->width,
        (u32)tex_desc->height,
        1U,
        0U,
        K22_D3DFMT_V8U8,
        K22_D3DPOOL_MANAGED,
        &bump_tex);
    if ((s32)g_ren_state_68 < 0) {
        return (s32)g_ren_state_68;
    }

    src_tex->lpVtbl->GetLevelDesc(src_tex, 0U, &surf_desc);
    src_tex->lpVtbl->LockRect(src_tex, 0U, &src_locked, NULL, 0U);
    bump_tex->lpVtbl->LockRect(bump_tex, 0U, &dst_locked, NULL, 0U);

    src_base = (const u8 *)src_locked.bits;
    dst_row = (u8 *)dst_locked.bits;

    for (row_idx = 0U; row_idx < surf_desc.height; ++row_idx) {
        const u8 *row_curr = src_base + (size_t)row_idx * (size_t)src_locked.pitch;
        const u8 *row_prev = (row_idx == 0U)
            ? (src_base + (size_t)(surf_desc.height - 1U) * (size_t)src_locked.pitch)
            : (row_curr - src_locked.pitch);
        const u8 *row_next = (row_idx == surf_desc.height - 1U)
            ? src_base
            : (row_curr + src_locked.pitch);
        u32 col_idx;

        for (col_idx = 0U; col_idx < surf_desc.width; ++col_idx) {
            u8 sample_right = (col_idx == surf_desc.width - 1U)
                ? row_curr[0]
                : row_curr[(col_idx + 1U) * 4U];
            u8 sample_left = (col_idx == 0U)
                ? row_curr[(surf_desc.width - 1U) * 4U]
                : row_curr[(col_idx - 1U) * 4U];
            u8 sample_down = row_next[col_idx * 4U];
            u8 sample_up = row_prev[col_idx * 4U];

            dst_row[col_idx * 2U] = (u8)(sample_left - sample_right);
            dst_row[col_idx * 2U + 1U] = (u8)(sample_up - sample_down);
        }

        dst_row += dst_locked.pitch;
    }

    bump_tex->lpVtbl->UnlockRect(bump_tex, 0U);
    src_tex->lpVtbl->UnlockRect(src_tex, 0U);

    tex_desc->flags |= K22_TEX_V8U8_BUMPMAP_FLAG;
    if (tex_desc->d3d_tex != NULL) {
        tex_desc->d3d_tex->lpVtbl->Release(tex_desc->d3d_tex);
        tex_desc->d3d_tex = NULL;
    }
    tex_desc->d3d_tex = bump_tex;
    tex_desc->d3d_format = K22_D3DFMT_V8U8;
    tex_desc->bytes_per_pixel = 2U;
    g_ren_state_68 = 0U;
    return 0;
}

/* Converts a texture descriptor into bump mips (mode 2), a cubemap (mode 3), a normal map (mode 0), or V8U8 (mode 1). */
s32 CAcknexApp_CreateD3DBumpOrCubeTexture(
    K22D3dTexDesc *tex_desc,
    s32 tex_mode,
    u32 amplitude)
{
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;

    if (tex_desc == NULL || tex_desc->d3d_tex == NULL) {
        return K22_E_FAIL;
    }

    if (tex_mode == K22_TEXMODE_BUMP_MIPS) {
        if (tex_desc->mip_levels < K22_TEX_MIPS_RESET_LEVEL) {
            tex_desc->flags |= K22_TEX_BUMP_MIP_FLAG;
            CAcknexApp_CreateAndLoadD3DTexture2D(tex_desc, 0);
        }
        return 0;
    }

    if (tex_mode == K22_TEXMODE_CUBEMAP) {
        return build_cubemap_from_strip(tex_desc);
    }

    if ((tex_desc->flags & K22_TEX_ANY_BUMPMAP_MASK) != 0U) {
        return 0;
    }

    if (tex_desc->d3d_format != K22_D3DFMT_A8R8G8B8) {
        CAcknexApp_CreateAndLoadD3DTexture2D(tex_desc, (s32)K22_D3DFMT_A8R8G8B8);
    }

    if (tex_mode == K22_TEXMODE_NORMALMAP) {
        K22IDirect3DTexture9 *src_tex = tex_desc->d3d_tex;
        K22IDirect3DTexture9 *normal_tex = NULL;

        g_ren_state_68 = (u32)mw_proc_00481a91(
            device,
            (u32)tex_desc->width,
            (u32)tex_desc->height,
            (u32)tex_desc->mip_levels,
            0U,
            K22_D3DFMT_A8R8G8B8,
            K22_D3DPOOL_MANAGED,
            &normal_tex);
        CAcknexApp_SetBumpMapTextureParams("D3D_TexCreateBump");

        g_ren_state_68 = (u32)mw_proc_00481be1(
            normal_tex,
            src_tex,
            NULL,
            0U,
            K22_D3DX_CHANNEL_LUMINANCE,
            amplitude);
        CAcknexApp_SetBumpMapTextureParams("D3D_TexComputeNormals");

        tex_desc->flags |= K22_TEX_NORMALMAP_FLAG;
        if (g_ren_state_68 != 0U) {
            return (s32)g_ren_state_68;
        }

        if (tex_desc->d3d_tex != NULL) {
            tex_desc->d3d_tex->lpVtbl->Release(tex_desc->d3d_tex);
            tex_desc->d3d_tex = NULL;
        }
        tex_desc->d3d_tex = normal_tex;
        tex_desc->d3d_format = K22_D3DFMT_A8R8G8B8;
        tex_desc->bytes_per_pixel = 2U;
        return (s32)g_ren_state_68;
    }

    if (tex_mode == K22_TEXMODE_V8U8) {
        return build_v8u8_bumpmap(tex_desc);
    }

    return (s32)g_ren_state_68;
}

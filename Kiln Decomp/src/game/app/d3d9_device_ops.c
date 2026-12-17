/* Direct3D 9 device enumeration, best-mode selection, render targets, textures, and display switching. */

#include "app/d3d9_device_ops.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void K22_THISCALL vtbl_adjust_window_for_change(K22D3DApplication *app)
{
    CAcknexApp_ToggleWindowedMenu((CAcknexApp *)app);
}

static s32 K22_THISCALL vtbl_restore_device_objects(K22D3DApplication *app)
{
    return CRenderEngine_OnD3DDeviceLost((CAcknexApp *)app);
}

static s32 K22_THISCALL vtbl_invalidate_device_objects(K22D3DApplication *app)
{
    return Acknex_HandleDirect3DDeviceLost((CAcknexApp *)app);
}

static s32 K22_THISCALL vtbl_delete_device_objects(K22D3DApplication *app)
{
    return (s32)CAcknexApp_ReleaseRenderSurfaces((CAcknexApp *)app);
}

static const K22D3DAppVtbl s_d3d_app_vtable = {
    NULL,
    vtbl_adjust_window_for_change,
    { NULL, NULL, NULL, NULL },
    NULL,
    { NULL, NULL },
    NULL,
    NULL,
    NULL,
    NULL,
    { NULL, NULL, NULL }
};

static const K22D3DAppVtbl s_acknex_app_vtable = {
    NULL,
    vtbl_adjust_window_for_change,
    { NULL, NULL, NULL, NULL },
    vtbl_restore_device_objects,
    { NULL, NULL },
    vtbl_invalidate_device_objects,
    vtbl_delete_device_objects,
    NULL,
    NULL,
    { NULL, NULL, NULL }
};

/* Allocates and initializes a typed K22ArrayList descriptor, or returns NULL on failure. */
static K22ArrayList *alloc_array_list(s32 list_type, u32 entry_bytes)
{
    K22ArrayList *list = (K22ArrayList *)crt_operator_new((u32)sizeof(K22ArrayList));
    if (list == NULL) {
        return NULL;
    }
    CAcknexApp_InitBufferDescriptor(list, list_type, entry_bytes);
    return list;
}

/* Returns true if a device info matches optional HAL/REF constraints. */
static u8 matches_devtype_constraints(
    const K22D3DDeviceInfo *device_info,
    u8 require_hal,
    u8 require_ref)
{
    if (require_hal != 0U && device_info->dev_type != K22_D3DDEVTYPE_HAL) {
        return 0U;
    }
    if (require_ref != 0U && device_info->dev_type != K22_D3DDEVTYPE_REF) {
        return 0U;
    }
    return 1U;
}

/* Enumerates supported multisample types and quality levels for a D3D device combo. */
void CAcknexApp_EnumMultisampleTypes(
    K22D3DEnumeration *self,
    K22D3DDeviceCombo *device_combo)
{
    u32 ms_index;

    for (ms_index = 0U; ms_index < K22_D3D_MULTISAMPLE_COUNT; ++ms_index) {
        u32 ms_type = ms_index;
        u32 quality_levels = 0U;
        s32 status = (s32)self->d3d9->lpVtbl->CheckDeviceMultiSampleType(
            self->d3d9,
            device_combo->adapter_ordinal,
            device_combo->dev_type,
            device_combo->back_buffer_format,
            (BOOL)device_combo->is_windowed,
            ms_type,
            &quality_levels);

        if (status >= 0) {
            CAcknexApp_VectorPushBack(device_combo->multisample_types, &ms_type);
            CAcknexApp_VectorPushBack(device_combo->multisample_qualities, &quality_levels);
        }
    }
}

/* Initializes base CD3DApplication display and window state defaults. */
CAcknexApp *CAcknexApp_InitVideoDisplayConfig(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    u32 prev_count;

    app->vtable = &s_d3d_app_vtable;
    CRenderEngine_InitRenderTargetSize640x480(&app->enumeration);

    prev_count = g_app_state_178;
    g_app_state_178 = prev_count + 1U;

    app->d3d9 = NULL;
    app->d3d_device = NULL;
    app->hwnd = NULL;
    app->hwnd_focus = NULL;
    app->hmenu = NULL;
    app->device_lost = 0U;
    app->minimized = 0U;
    app->maximized = 0U;
    app->in_mode_switch = 0U;
    app->device_active = 0U;
    app->device_objects_restored = 0U;
    app->show_cursor_when_fullscreen = 0U;
    app->create_flags = 0U;
    app->stats_timer_0 = 0U;
    app->stats_timer_1 = 0U;
    app->stats_timer_2 = 0U;
    app->stats_active = 0U;
    app->device_stats_str[0] = 0U;
    app->show_cursor_fullscreen = 0U;
    app->start_fullscreen = 0U;
    app->show_cursor_option = 0U;
    app->triple_buffer_enable = 0U;
    app->triple_buffer_mode = 0U;
    app->extra_create_flags = 0U;
    app->force_software_vp = 0U;

    g_app_state_177 = (u32)(uintptr_t)app;
    app->windowed = 1U;
    app->frame_moving = 1U;
    app->window_title = "";
    app->client_width = K22_D3D_DEFAULT_WIDTH;
    app->client_height = K22_D3D_DEFAULT_HEIGHT;
    app->device_initialized = (g_app_state_178 == 0U) ? 1U : 0U;
    app->clip_cursor = 1U;
    return self;
}

/* Enumerates allowed vertex processing modes for a device combo. */
void CAcknexApp_EnumVertexProcessingTypes(
    K22D3DEnumeration *self,
    const K22D3DDeviceInfo *device_info,
    K22D3DDeviceCombo *device_combo)
{
    u32 vp_type;

    if ((device_info->caps.dev_caps & K22_D3DDEVCAPS_HWTRANSFORMANDLIGHT) != 0U) {
        if ((device_info->caps.dev_caps & K22_D3DDEVCAPS_PUREDEVICE) != 0U) {
            if (self->confirm_device_cb == NULL ||
                self->confirm_device_cb(
                    &device_info->caps,
                    K22_VP_PURE_HARDWARE,
                    device_combo->adapter_format,
                    device_combo->back_buffer_format) != 0U) {
                vp_type = K22_VP_PURE_HARDWARE;
                CAcknexApp_VectorPushBack(device_combo->vertex_processing_types, &vp_type);
            }
        }

        if (self->confirm_device_cb == NULL ||
            self->confirm_device_cb(
                &device_info->caps,
                K22_VP_HARDWARE,
                device_combo->adapter_format,
                device_combo->back_buffer_format) != 0U) {
            vp_type = K22_VP_HARDWARE;
            CAcknexApp_VectorPushBack(device_combo->vertex_processing_types, &vp_type);
        }

        if (self->app_uses_mixed_vp != 0U) {
            if (self->confirm_device_cb == NULL ||
                self->confirm_device_cb(
                    &device_info->caps,
                    K22_VP_MIXED,
                    device_combo->adapter_format,
                    device_combo->back_buffer_format) != 0U) {
                vp_type = K22_VP_MIXED;
                CAcknexApp_VectorPushBack(device_combo->vertex_processing_types, &vp_type);
            }
        }
    }

    if (self->confirm_device_cb == NULL ||
        self->confirm_device_cb(
            &device_info->caps,
            K22_VP_SOFTWARE,
            device_combo->adapter_format,
            device_combo->back_buffer_format) != 0U) {
        vp_type = K22_VP_SOFTWARE;
        CAcknexApp_VectorPushBack(device_combo->vertex_processing_types, &vp_type);
    }
}

/* Enumerates depth/stencil formats compatible with a device combo and app constraints. */
void CAcknexApp_EnumDepthStencilFormats(
    K22D3DEnumeration *self,
    K22D3DDeviceCombo *device_combo)
{
    static const u32 k_candidate_ds_formats[K22_D3D_CANDIDATE_DEPTH_COUNT] = {
        K22_D3DFMT_D16,
        K22_D3DFMT_D15S1,
        K22_D3DFMT_D24X8,
        K22_D3DFMT_D24S8,
        K22_D3DFMT_D24X4S4,
        K22_D3DFMT_D32
    };
    u32 fmt_idx;

    for (fmt_idx = 0U; fmt_idx < K22_D3D_CANDIDATE_DEPTH_COUNT; ++fmt_idx) {
        u32 ds_format = k_candidate_ds_formats[fmt_idx];
        u32 depth_bits = 0U;
        u32 stencil_bits = 0U;

        switch (ds_format) {
        case K22_D3DFMT_D32:
            depth_bits = 32U;
            break;
        case K22_D3DFMT_D15S1:
            depth_bits = 15U;
            stencil_bits = 1U;
            break;
        case K22_D3DFMT_D24S8:
            depth_bits = 24U;
            stencil_bits = 8U;
            break;
        case K22_D3DFMT_D24X8:
            depth_bits = 24U;
            break;
        case K22_D3DFMT_D24X4S4:
            depth_bits = 24U;
            stencil_bits = 4U;
            break;
        case K22_D3DFMT_D16:
            depth_bits = 16U;
            break;
        default:
            break;
        }

        if (depth_bits >= self->app_min_depth_bits &&
            stencil_bits >= self->app_min_stencil_bits) {
            s32 fmt_ok = (s32)self->d3d9->lpVtbl->CheckDeviceFormat(
                self->d3d9,
                device_combo->adapter_ordinal,
                device_combo->dev_type,
                device_combo->adapter_format,
                K22_D3DUSAGE_DEPTHSTENCIL,
                K22_D3DRTYPE_SURFACE,
                ds_format);

            if (fmt_ok >= 0) {
                s32 match_ok = (s32)self->d3d9->lpVtbl->CheckDepthStencilMatch(
                    self->d3d9,
                    device_combo->adapter_ordinal,
                    device_combo->dev_type,
                    device_combo->adapter_format,
                    device_combo->back_buffer_format,
                    ds_format);

                if (match_ok >= 0) {
                    CAcknexApp_VectorPushBack(device_combo->depth_stencil_formats, &ds_format);
                }
            }
        }
    }
}

/* Computes the upper power-of-two limit for render target sizing. */
static s32 compute_rt_power2_limit(s32 target_dim, s32 min_dim)
{
    s32 shifted;
    u32 bit_count = 0U;

    if (target_dim < min_dim) {
        return min_dim;
    }

    shifted = (target_dim - 1) >> 1;
    while (shifted != 0) {
        shifted >>= 1;
        ++bit_count;
    }
    return 1 << ((bit_count + 1U) & K22_SHIFT_MASK_31);
}

/* Creates/binds a texture render target or restores the previous main render target when NULL. */
void CAcknexApp_SetOrCreateD3DRenderTarget(void *tex_desc_arg)
{
    K22D3dTexDesc *tex_desc = (K22D3dTexDesc *)tex_desc_arg;
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;
    K22IDirect3DSurface9 *prev_target_surface = NULL;
    K22IDirect3DSurface9 *target_surface = NULL;

    if (tex_desc == NULL) {
        prev_target_surface = (K22IDirect3DSurface9 *)(uintptr_t)g_ren_state_81;
        if (prev_target_surface != NULL) {
            device->lpVtbl->SetRenderTarget(device, 0U, prev_target_surface);
            if (g_ren_state_81 != 0U) {
                prev_target_surface = (K22IDirect3DSurface9 *)(uintptr_t)g_ren_state_81;
                prev_target_surface->lpVtbl->Release(prev_target_surface);
                g_ren_state_81 = 0U;
            }
        }
        return;
    }

    if ((tex_desc->flags & K22_TEX_RENDERTARGET_FLAG) == 0U) {
        s32 min_dim = (s32)g_ren_state_20;
        s32 half_w = (s32)(g_ren_state_73 >> 1) + 1;
        s32 half_h = (s32)(g_ren_state_74 >> 1) + 1;
        s32 max_w = compute_rt_power2_limit(half_w, min_dim);
        s32 max_h = compute_rt_power2_limit(half_h, min_dim);
        s32 rt_w = (tex_desc->width < max_w)
            ? tex_desc->width
            : CAcknexApp_RoundUpPowerOfTwo(half_w);
        s32 rt_h = (tex_desc->height < max_h)
            ? tex_desc->height
            : CAcknexApp_RoundUpPowerOfTwo(half_h);
        K22IDirect3DTexture9 *new_tex = NULL;

        g_ren_state_68 = (u32)mw_proc_00481a91(
            device,
            (u32)rt_w,
            (u32)rt_h,
            1U,
            K22_D3DUSAGE_RENDERTARGET,
            tex_desc->d3d_format,
            K22_D3DPOOL_DEFAULT,
            &new_tex);
        if ((s32)g_ren_state_68 < 0) {
            const char *err_str = CAcknexApp_GetDriverErrorString((s32)g_ren_state_68);
            Acknex_DiagImpl("\nCreateTarget: %x - %s", g_ren_state_68, err_str);
            return;
        }

        if (tex_desc->d3d_tex != NULL) {
            tex_desc->d3d_tex->lpVtbl->Release(tex_desc->d3d_tex);
            tex_desc->d3d_tex = NULL;
        }
        tex_desc->d3d_tex = new_tex;
        tex_desc->width = rt_w;
        tex_desc->height = rt_h;
        tex_desc->flags |= K22_TEX_RENDERTARGET_FLAG;
    }

    g_ren_state_68 = (u32)device->lpVtbl->GetRenderTarget(device, 0U, &prev_target_surface);
    g_ren_state_81 = (u32)(uintptr_t)prev_target_surface;

    g_ren_state_68 = (u32)tex_desc->d3d_tex->lpVtbl->GetSurfaceLevel(
        tex_desc->d3d_tex, 0U, &target_surface);
    g_ren_state_80 = (u32)(uintptr_t)target_surface;

    g_ren_state_68 = (u32)device->lpVtbl->SetRenderTarget(device, 0U, target_surface);
    if ((s32)g_ren_state_68 < 0) {
        const char *err_str = CAcknexApp_GetDriverErrorString((s32)g_ren_state_68);
        Acknex_DiagImpl("\nSetTarget: %x - %s", g_ren_state_68, err_str);
    }

    if (g_ren_state_80 != 0U) {
        target_surface = (K22IDirect3DSurface9 *)(uintptr_t)g_ren_state_80;
        target_surface->lpVtbl->Release(target_surface);
        g_ren_state_80 = 0U;
    }
}

/* Finds and applies the best compatible windowed adapter/device/combo configuration. */
u8 CAcknexApp_FindBestWindowedD3DDeviceCombo(
    CAcknexApp *self,
    u8 require_hal,
    u8 require_ref)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    K22D3DDisplayMode adapter_mode;
    K22D3DAdapterInfo *best_adapter = NULL;
    K22D3DDeviceInfo *best_device = NULL;
    K22D3DDeviceCombo *best_combo = NULL;
    u32 adapter_idx;
    u8 found_ideal = 0U;

    app->d3d9->lpVtbl->GetAdapterDisplayMode(app->d3d9, 0U, &adapter_mode);

    for (adapter_idx = 0U;
         adapter_idx < app->enumeration.adapter_info_list->count && found_ideal == 0U;
         ++adapter_idx) {
        K22D3DAdapterInfo *cur_adapter = (K22D3DAdapterInfo *)CAcknexApp_GetBufferElementAddress(
            app->enumeration.adapter_info_list, (s32)adapter_idx);
        u32 dev_idx;

        for (dev_idx = 0U;
             dev_idx < cur_adapter->device_info_list->count && found_ideal == 0U;
             ++dev_idx) {
            K22D3DDeviceInfo *cur_device = (K22D3DDeviceInfo *)CAcknexApp_GetBufferElementAddress(
                cur_adapter->device_info_list, (s32)dev_idx);
            u32 combo_idx;

            if (matches_devtype_constraints(cur_device, require_hal, require_ref) == 0U) {
                continue;
            }

            for (combo_idx = 0U;
                 combo_idx < cur_device->device_combo_list->count;
                 ++combo_idx) {
                K22D3DDeviceCombo *cur_combo = (K22D3DDeviceCombo *)CAcknexApp_GetBufferElementAddress(
                    cur_device->device_combo_list, (s32)combo_idx);
                u8 same_format = (cur_combo->back_buffer_format == cur_combo->adapter_format) ? 1U : 0U;
                u8 accept_combo = 0U;

                if (cur_combo->is_windowed == 0U ||
                    cur_combo->adapter_format != adapter_mode.format) {
                    continue;
                }

                if (best_combo == NULL) {
                    accept_combo = 1U;
                } else if (best_combo->dev_type != K22_D3DDEVTYPE_HAL &&
                           cur_combo->dev_type == K22_D3DDEVTYPE_HAL) {
                    accept_combo = 1U;
                } else if (cur_combo->dev_type == K22_D3DDEVTYPE_HAL && same_format != 0U) {
                    accept_combo = 1U;
                }

                if (accept_combo != 0U) {
                    best_adapter = cur_adapter;
                    best_device = cur_device;
                    best_combo = cur_combo;
                    if (cur_combo->dev_type == K22_D3DDEVTYPE_HAL && same_format != 0U) {
                        found_ideal = 1U;
                        break;
                    }
                }
            }
        }
    }

    if (best_combo == NULL) {
        return 0U;
    }

    app->windowed_adapter_info = best_adapter;
    app->windowed_device_info = best_device;
    app->windowed_device_combo = best_combo;
    app->windowed_display_mode = adapter_mode;
    app->windowed_width = app->rc_window_client.right - app->rc_window_client.left;
    app->windowed_height = app->rc_window_client.bottom - app->rc_window_client.top;
    app->settings_is_windowed = 1U;

    if (app->enumeration.app_uses_depth_buffer != 0U) {
        const u32 *ds_ptr = (const u32 *)CAcknexApp_GetBufferElementAddress(
            best_combo->depth_stencil_formats, 0);
        app->windowed_depth_stencil_fmt = *ds_ptr;
    }
    app->windowed_multisample_type = *(const u32 *)CAcknexApp_GetBufferElementAddress(
        best_combo->multisample_types, 0);
    app->windowed_multisample_quality = 0U;
    app->windowed_vertex_processing = *(const u32 *)CAcknexApp_GetBufferElementAddress(
        best_combo->vertex_processing_types, 0);
    app->windowed_present_interval = *(const u32 *)CAcknexApp_GetBufferElementAddress(
        best_combo->present_intervals, 0);
    return 1U;
}

/* Finds and applies the best compatible fullscreen adapter/device/combo and display mode. */
u8 CAcknexApp_FindBestFullscreenD3DDeviceCombo(
    CAcknexApp *self,
    u8 require_hal,
    u8 require_ref)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    K22D3DAdapterInfo *best_adapter = NULL;
    K22D3DDeviceInfo *best_device = NULL;
    K22D3DDeviceCombo *best_combo = NULL;
    K22D3DDisplayMode best_desktop_mode;
    K22D3DDisplayMode chosen_mode;
    u32 adapter_idx;
    u32 mode_idx;
    u8 found_ideal = 0U;

    best_desktop_mode.width = 0U;
    best_desktop_mode.height = 0U;
    best_desktop_mode.refresh_rate = 0U;
    best_desktop_mode.format = 0U;

    for (adapter_idx = 0U;
         adapter_idx < app->enumeration.adapter_info_list->count && found_ideal == 0U;
         ++adapter_idx) {
        K22D3DAdapterInfo *cur_adapter = (K22D3DAdapterInfo *)CAcknexApp_GetBufferElementAddress(
            app->enumeration.adapter_info_list, (s32)adapter_idx);
        K22D3DDisplayMode desktop_mode;
        u32 dev_idx;

        g_ren_state_68 = (u32)app->d3d9->lpVtbl->GetAdapterDisplayMode(
            app->d3d9, cur_adapter->adapter_ordinal, &desktop_mode);

        for (dev_idx = 0U;
             dev_idx < cur_adapter->device_info_list->count && found_ideal == 0U;
             ++dev_idx) {
            K22D3DDeviceInfo *cur_device = (K22D3DDeviceInfo *)CAcknexApp_GetBufferElementAddress(
                cur_adapter->device_info_list, (s32)dev_idx);
            u32 combo_idx;

            if (matches_devtype_constraints(cur_device, require_hal, require_ref) == 0U) {
                continue;
            }

            for (combo_idx = 0U;
                 combo_idx < cur_device->device_combo_list->count;
                 ++combo_idx) {
                K22D3DDeviceCombo *cur_combo = (K22D3DDeviceCombo *)CAcknexApp_GetBufferElementAddress(
                    cur_device->device_combo_list, (s32)combo_idx);
                u8 same_format = (cur_combo->back_buffer_format == cur_combo->adapter_format) ? 1U : 0U;
                u8 matches_desktop_fmt = (cur_combo->adapter_format == desktop_mode.format) ? 1U : 0U;
                u8 accept_combo = 0U;

                if (cur_combo->is_windowed != 0U) {
                    continue;
                }

                if (best_combo == NULL ||
                    (best_combo->dev_type != K22_D3DDEVTYPE_HAL &&
                     cur_device->dev_type == K22_D3DDEVTYPE_HAL)) {
                    accept_combo = 1U;
                } else if (cur_combo->dev_type == K22_D3DDEVTYPE_HAL) {
                    if (best_combo->adapter_format != desktop_mode.format &&
                        matches_desktop_fmt != 0U) {
                        accept_combo = 1U;
                    } else if (matches_desktop_fmt != 0U && same_format != 0U) {
                        accept_combo = 1U;
                    }
                }

                if (accept_combo != 0U) {
                    best_desktop_mode = desktop_mode;
                    best_combo = cur_combo;
                    best_adapter = cur_adapter;
                    best_device = cur_device;
                    if (cur_device->dev_type == K22_D3DDEVTYPE_HAL &&
                        matches_desktop_fmt != 0U &&
                        same_format != 0U) {
                        found_ideal = 1U;
                        break;
                    }
                }
            }
        }
    }

    if (best_combo == NULL) {
        return 0U;
    }

    chosen_mode.width = 0U;
    chosen_mode.height = 0U;
    chosen_mode.refresh_rate = 0U;
    chosen_mode.format = 0U;

    for (mode_idx = 0U; mode_idx < best_adapter->display_mode_list->count; ++mode_idx) {
        const K22D3DDisplayMode *candidate = (const K22D3DDisplayMode *)CAcknexApp_GetBufferElementAddress(
            best_adapter->display_mode_list, (s32)mode_idx);

        if (candidate->format != best_combo->adapter_format) {
            continue;
        }
        if (candidate->width == best_desktop_mode.width) {
            if (candidate->height == best_desktop_mode.height &&
                candidate->refresh_rate == best_desktop_mode.refresh_rate) {
                chosen_mode = *candidate;
                break;
            }
            if (chosen_mode.width == 0U || candidate->height == best_desktop_mode.height) {
                chosen_mode = *candidate;
            }
        } else if (chosen_mode.width == 0U) {
            chosen_mode = *candidate;
        }
    }

    app->fullscreen_adapter_info = best_adapter;
    app->fullscreen_device_info = best_device;
    app->fullscreen_device_combo = best_combo;
    app->fullscreen_display_mode = chosen_mode;
    app->settings_is_windowed = 0U;

    if (app->enumeration.app_uses_depth_buffer != 0U) {
        app->fullscreen_depth_stencil_fmt = *(const u32 *)CAcknexApp_GetBufferElementAddress(
            best_combo->depth_stencil_formats, 0);
    }
    app->fullscreen_multisample_type = *(const u32 *)CAcknexApp_GetBufferElementAddress(
        best_combo->multisample_types, 0);
    app->fullscreen_multisample_quality = 0U;
    app->fullscreen_vertex_processing = *(const u32 *)CAcknexApp_GetBufferElementAddress(
        best_combo->vertex_processing_types, 0);
    app->fullscreen_present_interval = (app->triple_buffer_mode != 0U)
        ? K22_D3DPRESENT_INTERVAL_IMMEDIATE
        : K22_D3DPRESENT_INTERVAL_DEFAULT;
    return 1U;
}

/* Creates a Direct3D 9 2D texture for tex_desc and uploads all provided mip levels. */
void CAcknexApp_CreateAndLoadD3DTexture2D(K22D3dTexDesc *tex_desc, s32 format)
{
    const u8 *src_pixels = (const u8 *)tex_desc->src_pixels;
    u32 d3d_format = K22_D3DFMT_R5G6B5;
    u32 src_format = (u32)format;
    s32 src_pitch;
    u32 color_key = 0U;
    u32 tex_flags = tex_desc->flags & (~K22_TEX_HAS_ALPHA_MASK);
    s32 mip_count;
    s32 skip_levels = 0;
    s32 created_levels;
    K22Rect src_rect;
    K22Rect dst_rect;
    u32 filter_mode;
    K22IDirect3DDevice9 *device = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_72;
    K22IDirect3DTexture9 *new_tex = NULL;

    tex_desc->flags = tex_flags;

    if (tex_desc->bpp == 32) {
        src_pitch = tex_desc->src_pitch_pixels * 4;
        d3d_format = K22_D3DFMT_A8R8G8B8;
        src_format = K22_D3DFMT_A8R8G8B8;
        color_key = 0U;
        tex_desc->flags = tex_flags | K22_TEX_HAS_ALPHA_MASK;
    } else if (tex_desc->bpp == 24) {
        src_pitch = tex_desc->src_pitch_pixels * 3;
        src_format = K22_D3DFMT_R8G8B8;
        d3d_format = K22_D3DFMT_R8G8B8;
        if ((tex_flags & K22_TEX_COLORKEY_ALPHA_FLAG) != 0U) {
            d3d_format = K22_D3DFMT_A8R8G8B8;
            if (*g_ack_d3d_autotransparency == 0) {
                color_key = K22_COLORKEY_OPAQUE_ALPHA;
            }
        }
    } else if (tex_desc->bpp == 16) {
        src_pitch = tex_desc->src_pitch_pixels * 2;
        if ((tex_flags & K22_TEX_ARGB4444_16BIT_FLAG) != 0U) {
            d3d_format = K22_D3DFMT_A4R4G4B4;
            src_format = K22_D3DFMT_A4R4G4B4;
            color_key = 0U;
            tex_desc->flags = tex_flags | K22_TEX_HAS_ALPHA_MASK;
        } else if ((tex_flags & K22_TEX_ALPHA_CHANNEL_FLAG) != 0U) {
            src_format = K22_D3DFMT_R5G6B5;
            d3d_format = K22_D3DFMT_A4R4G4B4;
        } else if ((tex_flags & K22_TEX_COLORKEY_ALPHA_FLAG) != 0U) {
            src_format = K22_D3DFMT_R5G6B5;
            d3d_format = K22_D3DFMT_A1R5G5B5;
            if (*g_ack_d3d_autotransparency == 0) {
                color_key = K22_COLORKEY_OPAQUE_ALPHA;
            }
        } else {
            d3d_format = K22_D3DFMT_R5G6B5;
            src_format = K22_D3DFMT_R5G6B5;
        }
    } else {
        src_pitch = tex_desc->src_pitch_pixels;
        src_format = K22_D3DFMT_P8;
        if ((tex_flags & K22_TEX_ALPHA_CHANNEL_FLAG) != 0U) {
            d3d_format = K22_D3DFMT_A4R4G4B4;
        } else if ((tex_flags & K22_TEX_COLORKEY_ALPHA_FLAG) != 0U) {
            d3d_format = K22_D3DFMT_A1R5G5B5;
            if (*g_ack_d3d_autotransparency == 0) {
                color_key = K22_COLORKEY_OPAQUE_ALPHA;
            }
        } else {
            d3d_format = K22_D3DFMT_R5G6B5;
        }
    }

    if (format != 0) {
        d3d_format = (u32)format;
    }

    mip_count = 1;
    if (format == 0 && (tex_desc->flags & K22_TEX_AUTOMIP_FLAG) != 0U) {
        s32 max_dim = (tex_desc->width > tex_desc->height) ? tex_desc->width : tex_desc->height;
        mip_count = (s32)(tex_desc->flags & K22_TEX_MIPS_COUNT_MASK) + 1;
        while (max_dim > (s32)g_ren_state_19 && skip_levels < mip_count) {
            max_dim >>= 1;
            ++skip_levels;
        }
    }

    if ((tex_desc->flags & K22_TEX_BUMP_MIP_FLAG) != 0U) {
        created_levels = K22_TEX_MIPS_RESET_LEVEL;
    } else {
        created_levels = mip_count - skip_levels;
    }

    if (tex_desc->d3d_tex != NULL) {
        tex_desc->d3d_tex->lpVtbl->Release(tex_desc->d3d_tex);
        tex_desc->d3d_tex = NULL;
    }

    g_ren_state_68 = (u32)mw_proc_00481a91(
        device,
        (u32)(tex_desc->width >> ((u32)skip_levels & K22_SHIFT_MASK_31)),
        (u32)(tex_desc->height >> ((u32)skip_levels & K22_SHIFT_MASK_31)),
        (u32)created_levels,
        0U,
        d3d_format,
        K22_D3DPOOL_MANAGED,
        &new_tex);
    tex_desc->d3d_tex = new_tex;
    CAcknexApp_ReportD3DError("D3D_TexCreate", K22_D3D_DIAG_ERR_CODE, (s32)g_ren_state_68);

    src_rect.left = 0;
    src_rect.top = 0;
    src_rect.right = tex_desc->src_width;
    src_rect.bottom = tex_desc->src_height;

    dst_rect.left = 0;
    dst_rect.top = 0;
    if ((tex_desc->flags & K22_TEX_CLAMP_OR_SQUARE_FLAG) != 0U) {
        dst_rect.right = tex_desc->width;
        dst_rect.bottom = tex_desc->height;
        filter_mode = K22_D3DX_FILTER_LINEAR;
    } else {
        dst_rect.right = tex_desc->src_width;
        dst_rect.bottom = tex_desc->src_height;
        filter_mode = K22_D3DX_FILTER_NONE;
    }

    tex_desc->mip_levels = 0;
    tex_desc->d3d_format = d3d_format;

    if (src_pixels != NULL) {
        s32 remaining_mips = mip_count;
        while (remaining_mips > 0) {
            if (skip_levels == 0) {
                K22IDirect3DSurface9 *dst_surface = NULL;
                const void *active_palette = (tex_desc->palette_ptr == (void *)&g_bsp_state_97)
                    ? (const void *)&g_ren_state_76
                    : (const void *)&g_ren_state_75;
                s32 load_hr;

                g_ren_state_68 = (u32)tex_desc->d3d_tex->lpVtbl->GetSurfaceLevel(
                    tex_desc->d3d_tex, (u32)tex_desc->mip_levels, &dst_surface);

                load_hr = mw_proc_004813d1(
                    dst_surface,
                    NULL,
                    &dst_rect,
                    src_pixels,
                    src_format,
                    src_pitch,
                    active_palette,
                    &src_rect,
                    filter_mode,
                    color_key);
                g_ren_state_68 = (u32)load_hr;
                if (load_hr != 0) {
                    char *err_buf = (char *)(void *)&g_ren_state_77;
                    const char *dx_err = mw_proc_0055c152(load_hr);
                    strncpy(err_buf, dx_err, K22_D3D_ERR_BUF_MAX);
                    if (err_buf[0] == '\0') {
                        sprintf(err_buf, "driver failure %x", load_hr);
                    }
                    Acknex_DiagImpl("\nD3D_TexLoad: %x - %s", g_ren_state_68, err_buf);
                }

                dst_surface->lpVtbl->Release(dst_surface);

                if (*g_ack_d3d_autotransparency != 0 &&
                    (tex_desc->flags & K22_TEX_COLORKEY_ALPHA_FLAG) != 0U) {
                    CAcknexApp_ApplyColorKeyMask(tex_desc->mip_levels, tex_desc);
                }
                tex_desc->mip_levels += 1;
            } else {
                --skip_levels;
            }

            if (mip_count > 1) {
                src_pixels += (tex_desc->bpp >> 3) * src_rect.bottom * src_rect.right;
                src_rect.right >>= 1;
                src_rect.bottom >>= 1;
                dst_rect.right >>= 1;
                dst_rect.bottom >>= 1;
                src_pitch >>= 1;
            }
            --remaining_mips;
        }

        if (tex_desc->mip_levels < created_levels) {
            g_ren_state_68 = (u32)mw_proc_0048284f(
                tex_desc->d3d_tex,
                NULL,
                (u32)(tex_desc->mip_levels - 1),
                K22_D3DX_FILTER_DEFAULT);
            tex_desc->mip_levels = created_levels;
        }
    }
}

/* Initializes the derived CAcknexApp render device context and sets its vtable. */
CAcknexApp *CAcknexApp_InitRenderDeviceContext(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;

    CAcknexApp_InitVideoDisplayConfig(self);
    app->render_target_bound = 0U;
    app->depth_stencil_bound = 0U;
    app->surface_format = 0;
    app->render_target_surface = NULL;
    app->depth_stencil_surface = NULL;
    app->vtable = &s_acknex_app_vtable;
    app->render_state_flags = 1;
    return self;
}

/* Selects best fullscreen and windowed configurations and verifies at least one exists. */
s32 CAcknexApp_ValidateDeviceCaps(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    u8 found_fullscreen = CAcknexApp_FindBestFullscreenD3DDeviceCombo(self, 0U, 0U);
    u8 found_windowed = CAcknexApp_FindBestWindowedD3DDeviceCombo(self, 0U, 0U);

    app->windowed_mode_pad = 0U;
    if (app->start_fullscreen != 0U && found_fullscreen != 0U) {
        app->settings_is_windowed = 0U;
    }

    if (found_windowed == 0U) {
        if (found_fullscreen == 0U) {
            return K22_D3DAPPERR_NOCOMPATIBLEDEVICES;
        }
        app->settings_is_windowed = 0U;
    }

    if (found_fullscreen == 0U && found_windowed == 0U) {
        return K22_D3DAPPERR_NOCOMPATIBLEDEVICES;
    }

    return K22_D3D_OK;
}

/* Releases D3D textures/buffers registered in the linked resource node list and frees the chain. */
void CAcknexApp_ReleaseDeviceTextures(void)
{
    K22LinkedNode *node;

    for (node = (K22LinkedNode *)(uintptr_t)g_ren_state_71;
         node != NULL;
         node = node->next) {
        u32 handle_tag = node->handle & K22_RES_HANDLE_TYPE_MASK;
        if ((handle_tag == K22_RES_HANDLE_BMAP_TAG || handle_tag == K22_RES_HANDLE_MODEL_TEX_TAG) &&
            node->resource != NULL) {
            node->resource->lpVtbl->Release(node->resource);
            node->resource = NULL;
        }
    }

    CAcknexApp_FreeLinkedNodeChain((K22LinkedNode **)(void *)&g_ren_state_71);
}

/* Releases all device combos owned by a K22D3DDeviceInfo and frees its list descriptor. */
void CAcknexApp_FreeDeviceInfoList(K22D3DDeviceInfo *device_info)
{
    K22ArrayList *combo_list = device_info->device_combo_list;

    if (combo_list != NULL) {
        u32 idx;
        for (idx = 0U; idx < combo_list->count; ++idx) {
            K22D3DDeviceCombo *combo = (K22D3DDeviceCombo *)CAcknexApp_GetBufferElementAddress(
                combo_list, (s32)idx);
            if (combo != NULL) {
                CAcknexApp_FreeAdapterModeLists(combo);
                free(combo);
            }
        }
        CAcknexApp_FreeBufferDescriptorData(combo_list);
        free(combo_list);
    }
}

/* Enumerates all valid adapter/backbuffer/windowed device combos for a D3D device. */
s32 CAcknexApp_EnumerateD3DDeviceCombos(
    K22D3DEnumeration *self,
    K22D3DDeviceInfo *device_info,
    K22ArrayList *adapter_formats)
{
    static const u32 k_backbuffer_formats[K22_D3D_CANDIDATE_BACKBUF_COUNT] = {
        K22_D3DFMT_A8R8G8B8,
        K22_D3DFMT_X8R8G8B8,
        K22_D3DFMT_A2B10G10R10,
        K22_D3DFMT_R5G6B5,
        K22_D3DFMT_A1R5G5B5,
        K22_D3DFMT_X1R5G5B5
    };
    static const u8 k_windowed_choices[2] = { 0U, 1U };
    u32 fmt_idx;

    for (fmt_idx = 0U; fmt_idx < adapter_formats->count; ++fmt_idx) {
        u32 adapter_fmt = *(const u32 *)CAcknexApp_GetBufferElementAddress(
            adapter_formats, (s32)fmt_idx);
        u32 backbuf_idx;

        for (backbuf_idx = 0U; backbuf_idx < K22_D3D_CANDIDATE_BACKBUF_COUNT; ++backbuf_idx) {
            u32 backbuf_fmt = k_backbuffer_formats[backbuf_idx];
            u32 alpha_bits = 0U;
            u32 win_idx;

            switch (backbuf_fmt) {
            case K22_D3DFMT_A8R8G8B8:
            case K22_D3DFMT_A2W10V10U10:
                alpha_bits = 8U;
                break;
            case K22_D3DFMT_A1R5G5B5:
                alpha_bits = 1U;
                break;
            case K22_D3DFMT_A4R4G4B4:
                alpha_bits = 4U;
                break;
            case K22_D3DFMT_A2R10G10B10:
            case K22_D3DFMT_A2B10G10R10:
                alpha_bits = 2U;
                break;
            default:
                break;
            }

            if (alpha_bits < self->app_min_alpha_channel_bits) {
                continue;
            }

            for (win_idx = 0U; win_idx < 2U; ++win_idx) {
                u8 is_windowed = k_windowed_choices[win_idx];
                u8 skip_mode = (is_windowed == 0U)
                    ? self->app_requires_windowed
                    : self->app_requires_fullscreen;
                s32 type_ok;
                K22D3DDeviceCombo *combo;

                if (skip_mode != 0U) {
                    continue;
                }

                type_ok = (s32)self->d3d9->lpVtbl->CheckDeviceType(
                    self->d3d9,
                    device_info->adapter_ordinal,
                    device_info->dev_type,
                    adapter_fmt,
                    backbuf_fmt,
                    (BOOL)is_windowed);
                if (type_ok < 0) {
                    continue;
                }

                combo = (K22D3DDeviceCombo *)crt_operator_new((u32)sizeof(K22D3DDeviceCombo));
                if (combo == NULL) {
                    return K22_E_OUTOFMEMORY;
                }

                combo->depth_stencil_formats = alloc_array_list(K22_ARRAYLIST_VALUE_MODE, 4U);
                combo->multisample_types = alloc_array_list(K22_ARRAYLIST_VALUE_MODE, 4U);
                combo->multisample_qualities = alloc_array_list(K22_ARRAYLIST_VALUE_MODE, 4U);
                combo->ds_ms_conflicts = alloc_array_list(
                    K22_ARRAYLIST_VALUE_MODE, (u32)sizeof(K22D3DMultisampleConflict));
                combo->vertex_processing_types = alloc_array_list(K22_ARRAYLIST_VALUE_MODE, 4U);
                combo->present_intervals = alloc_array_list(K22_ARRAYLIST_VALUE_MODE, 4U);

                if (combo->depth_stencil_formats == NULL ||
                    combo->multisample_types == NULL ||
                    combo->multisample_qualities == NULL ||
                    combo->ds_ms_conflicts == NULL ||
                    combo->vertex_processing_types == NULL ||
                    combo->present_intervals == NULL) {
                    CAcknexApp_FreeAdapterModeLists(combo);
                    free(combo);
                    return K22_E_OUTOFMEMORY;
                }

                combo->adapter_ordinal = device_info->adapter_ordinal;
                combo->dev_type = device_info->dev_type;
                combo->adapter_format = adapter_fmt;
                combo->back_buffer_format = backbuf_fmt;
                combo->is_windowed = is_windowed;

                if (self->app_uses_depth_buffer != 0U) {
                    CAcknexApp_EnumDepthStencilFormats(self, combo);
                    if (combo->depth_stencil_formats->count == 0U) {
                        CAcknexApp_FreeAdapterModeLists(combo);
                        free(combo);
                        continue;
                    }
                }

                CAcknexApp_EnumMultisampleTypes(self, combo);
                if (combo->multisample_types->count == 0U) {
                    CAcknexApp_FreeAdapterModeLists(combo);
                    free(combo);
                    continue;
                }

                CAcknexApp_EnumMultisampleConflicts(self, combo);
                CAcknexApp_EnumVertexProcessingTypes(self, device_info, combo);
                if (combo->vertex_processing_types->count == 0U) {
                    CAcknexApp_FreeAdapterModeLists(combo);
                    free(combo);
                    continue;
                }

                CAcknexApp_EnumPresentIntervals(self, device_info, combo);
                CAcknexApp_VectorPushBack(device_info->device_combo_list, combo);
            }
        }
    }

    return K22_D3D_OK;
}

/* Releases render/depth surfaces, the Direct3D device, and the IDirect3D9 interface. */
void CAcknexApp_ReleaseD3DBuffers(CAcknexApp *self)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    K22IUnknown *surface;

    if (app->windowed == 0U) {
        CAcknexApp_ToggleFullscreen(self);
    }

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

    CAcknexApp_ReleaseD3DDevice(self);

    if (app->d3d9 != NULL) {
        app->d3d9->lpVtbl->Release(app->d3d9);
        app->d3d9 = NULL;
    }
}

/* Frees display mode and device info lists owned by an adapter info descriptor. */
void CAcknexApp_FreeAdapterInfo(K22D3DAdapterInfo *adapter_info)
{
    if (adapter_info->display_mode_list != NULL) {
        CAcknexApp_FreeBufferDescriptorData(adapter_info->display_mode_list);
        free(adapter_info->display_mode_list);
    }

    if (adapter_info->device_info_list != NULL) {
        u32 idx;
        for (idx = 0U; idx < adapter_info->device_info_list->count; ++idx) {
            K22D3DDeviceInfo *device_info = (K22D3DDeviceInfo *)CAcknexApp_GetBufferElementAddress(
                adapter_info->device_info_list, (s32)idx);
            if (device_info != NULL) {
                CAcknexApp_FreeDeviceInfoList(device_info);
                free(device_info);
            }
        }
        CAcknexApp_FreeBufferDescriptorData(adapter_info->device_info_list);
        free(adapter_info->device_info_list);
    }
}

/* Initializes the Direct3D 9 runtime for the target window, resolution, and mode. */
s32 CAcknexApp_InitD3D(
    CAcknexApp *self,
    s32 width,
    s32 height,
    u32 bpp,
    u32 fullscreen)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    const char *mode_label = (fullscreen != 0U) ? "Screen" : "Window";
    s32 status;

    Acknex_DiagImpl("\nD3D_Init %s: %dx%dx%d", mode_label, width, height, bpp);

    app->window_style = (s32)GetWindowLongA((HWND)(uintptr_t)g_ren_state_35, K22_GWL_STYLE_INDEX);
    app->hwnd = (K22Hwnd)(uintptr_t)g_ren_state_35;
    app->start_fullscreen = (fullscreen != 0U) ? 1U : 0U;
    g_ren_state_70 = fullscreen;
    app->show_cursor_option = 1U;
    app->triple_buffer_enable = 1U;
    app->triple_buffer_mode = (u32)(*g_ack_d3d_triplebuffer);

    if (fullscreen != 0U) {
        app->windowed = 0U;
        app->vtable->adjust_window_for_change(app);
    }

    status = CAcknexApp_ResizeWindow(self, width, height);
    g_ren_state_68 = (u32)status;
    if (status >= 0) {
        status = app->vtable->create_app(app, 0U);
        g_ren_state_68 = (u32)status;
        if (status >= 0) {
            g_d3d_device_ready = 1;
            CAcknexApp_LogDisplayMode();
            g_ren_state_67 = app->present_params.back_buffer_width;
            g_ren_state_69 = app->present_params.back_buffer_height;
            return (s32)g_ren_state_68;
        }
    }

    Acknex_DiagImpl(" failed");
    g_ren_state_67 = app->present_params.back_buffer_width;
    g_ren_state_69 = app->present_params.back_buffer_height;
    return (s32)g_ren_state_68;
}

/* Resizes the Direct3D backbuffer and switches between windowed and fullscreen modes. */
s32 CAcknexApp_ResizeD3D(
    CAcknexApp *self,
    s32 width,
    s32 height,
    s32 bpp,
    s32 fullscreen)
{
    K22D3DApplication *app = (K22D3DApplication *)self;
    const char *mode_label;
    s32 status;

    if (app->device_initialized == 0U) {
        return 0;
    }

    mode_label = (fullscreen != 0) ? "Screen" : "Window";
    Acknex_DiagImpl("\nD3D_Resize %s: %dx%dx%d", mode_label, width, height, bpp);

    g_ren_state_118 = 1U;
    g_ren_state_70 = (u32)fullscreen;

    if (app->depth_stencil_bound != 0U && app->d3d_device != NULL) {
        app->depth_stencil_bound = 0U;
        app->d3d_device->lpVtbl->EndScene(app->d3d_device);
    }

    if (fullscreen == 0) {
        if (app->windowed == 0U) {
            g_diag_first_frame_pending = 1;
            status = CAcknexApp_ToggleFullscreen(self);
            if (status >= 0) {
                status = CAcknexApp_ResizeWindow(self, width, height);
            }
        } else {
            status = CAcknexApp_ResizeWindow(self, width, height);
        }

        if (status < 0) {
            CAcknexApp_ToggleFullscreen(self);
            if (app->device_initialized != 0U) {
                CAcknexApp_OnWindowResize(self);
            }
            Acknex_DiagImpl(" failed");
        } else {
            CAcknexApp_LogDisplayMode();
        }
    } else {
        status = CAcknexApp_ResizeWindow(self, width, height);
        if (status >= 0 && app->windowed != 0U) {
            status = CAcknexApp_ToggleFullscreen(self);
            if (status < 0) {
                CAcknexApp_ToggleFullscreen(self);
            }
        }

        if (status < 0) {
            if (app->device_initialized != 0U) {
                CAcknexApp_OnWindowResize(self);
            }
            Acknex_DiagImpl(" failed");
        } else {
            CAcknexApp_LogDisplayMode();
        }
    }

    g_ren_state_67 = app->present_params.back_buffer_width;
    g_ren_state_69 = app->present_params.back_buffer_height;
    return status;
}

/* Enumerates HAL, SW, and REF device types for an adapter and records valid devices. */
s32 CAcknexApp_EnumDeviceTypes(
    K22D3DEnumeration *self,
    K22D3DAdapterInfo *adapter_info,
    K22ArrayList *adapter_formats)
{
    static const u32 k_device_types[K22_D3D_DEVTYPE_CANDIDATE_COUNT] = {
        K22_D3DDEVTYPE_HAL,
        K22_D3DDEVTYPE_SW,
        K22_D3DDEVTYPE_REF
    };
    u32 type_idx;

    for (type_idx = 0U; type_idx < K22_D3D_DEVTYPE_CANDIDATE_COUNT; ++type_idx) {
        u32 dev_type = k_device_types[type_idx];
        K22D3DDeviceInfo *device_info = (K22D3DDeviceInfo *)crt_operator_new(
            (u32)sizeof(K22D3DDeviceInfo));
        s32 status;

        if (device_info == NULL) {
            return K22_E_OUTOFMEMORY;
        }

        device_info->device_combo_list = alloc_array_list(K22_ARRAYLIST_PTR_MODE, 0U);
        if (device_info->device_combo_list == NULL) {
            CAcknexApp_FreeDeviceInfoList(device_info);
            free(device_info);
            return K22_E_OUTOFMEMORY;
        }

        device_info->adapter_ordinal = adapter_info->adapter_ordinal;
        device_info->dev_type = dev_type;

        status = (s32)self->d3d9->lpVtbl->GetDeviceCaps(
            self->d3d9,
            adapter_info->adapter_ordinal,
            dev_type,
            &device_info->caps);
        if (status < 0) {
            CAcknexApp_FreeDeviceInfoList(device_info);
            free(device_info);
            continue;
        }

        status = CAcknexApp_EnumerateD3DDeviceCombos(self, device_info, adapter_formats);
        if (status < 0) {
            CAcknexApp_FreeDeviceInfoList(device_info);
            free(device_info);
            return status;
        }

        if (device_info->device_combo_list->count == 0U) {
            CAcknexApp_FreeDeviceInfoList(device_info);
            free(device_info);
            continue;
        }

        CAcknexApp_VectorPushBack(adapter_info->device_info_list, device_info);
    }

    return K22_D3D_OK;
}

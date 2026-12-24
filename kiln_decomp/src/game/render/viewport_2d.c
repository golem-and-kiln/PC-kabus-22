/* 2D viewport setup, buffer clearing, panel quad drawing, and 3D camera view/projection matrices. */
#include "render/viewport_2d.h"

#include <math.h>
#include <string.h>

static f32 vp_read_bits_f32(u32 raw_bits)
{
    f32 result = 0.0f;
    memcpy(&result, &raw_bits, sizeof(result));
    return result;
}

static u32 vp_write_bits_f32(f32 value)
{
    u32 bits = 0U;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static f64 vp_apply_sign_f64(f64 magnitude_src, f64 sign_src)
{
    u64 mag_bits = 0ULL;
    u64 sign_bits = 0ULL;
    f64 result = 0.0;

    memcpy(&mag_bits, &magnitude_src, sizeof(mag_bits));
    memcpy(&sign_bits, &sign_src, sizeof(sign_bits));
    mag_bits = (mag_bits & ~K22_VP_U64_SIGN_BIT) | (sign_bits & K22_VP_U64_SIGN_BIT);
    memcpy(&result, &mag_bits, sizeof(result));
    return result;
}

static u32 vp_pack_fixed_bgr_color(const var *color_vec)
{
    s32 blue_green = ((color_vec[1] & K22_VP_FIXED_COLOR_BYTE_MASK) |
                      ((color_vec[0] >> K22_VP_FIXED_BLUE_PRE_SHIFT) & K22_VP_FIXED_BLUE_MASK)) >>
                     K22_VP_FIXED_BG_POST_SHIFT;
    s32 red_shifted = (color_vec[2] & K22_VP_FIXED_COLOR_BYTE_MASK) << K22_VP_FIXED_RED_SHIFT;
    return (u32)(blue_green | red_shifted);
}

static void vp_set_render_state_cached(K22ViewportD3dDevice9 *device, u32 *cache_slot, u32 state, u32 value)
{
    if (*cache_slot != value) {
        *cache_slot = value;
        device->lpVtbl->SetRenderState(device, state, value);
    }
}

static void vp_set_tss_cached(K22ViewportD3dDevice9 *device, u32 *cache_slot, u32 stage, u32 type, u32 value)
{
    if (*cache_slot != value) {
        *cache_slot = value;
        device->lpVtbl->SetTextureStageState(device, stage, type, value);
    }
}

static void vp_sync_frustum_planes_to_clip_copy(void)
{
    g_ren_state_430 = g_ren_state_405;
    g_ren_state_431 = g_ren_state_406;
    g_ren_state_432 = g_ren_state_407;
    g_ren_state_433 = g_ren_state_408;
    g_ren_state_434 = g_ren_state_409;
    g_ren_state_435 = g_ren_state_410;
    g_ren_state_436 = g_ren_state_411;
    g_ren_state_437 = g_ren_state_412;
    g_ren_state_438 = g_ren_state_413;
    g_ren_state_439 = g_ren_state_414;
    g_ren_state_440 = g_ren_state_415;
    g_ren_state_441 = g_ren_state_416;
    g_ren_state_442 = g_ren_state_417;
    g_ren_state_443 = g_ren_state_418;
    g_ren_state_444 = g_ren_state_419;
    g_ren_state_445 = g_ren_state_420;
    g_ren_state_446 = g_ren_state_421;
    g_ren_state_447 = g_ren_state_422;
    g_ren_state_448 = g_ren_state_423;
    g_ren_state_449 = g_ren_state_424;
    g_ren_state_450 = g_ren_state_425;
    g_ren_state_451 = g_ren_state_426;
    g_ren_state_452 = g_ren_state_427;
    g_ren_state_453 = g_ren_state_428;
}

static void vp_reset_panel_blend_states(K22ViewportD3dDevice9 *device, u32 blend_mode)
{
    if (g_ren_state_203 != blend_mode) {
        g_ren_state_203 = blend_mode;
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ALPHABLENDENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_SRCBLEND, K22_VP_D3DBLEND_SRCALPHA);
        device->lpVtbl->SetRenderState(
            device,
            K22_VP_D3DRS_DESTBLEND,
            (blend_mode == K22_VP_BLEND_MODE_ADDITIVE) ? K22_VP_D3DBLEND_ONE : K22_VP_D3DBLEND_INVSRCALPHA);
        if (g_ren_state_204 != 0U) {
            g_ren_state_204 = 0U;
            device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ZENABLE, 0U);
            device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ZWRITEENABLE, 0U);
        }
    }
}

static void vp_ensure_panel_alpha_op_supported(K22ViewportD3dDevice9 *device, u32 alpha_op)
{
    if (g_ren_state_214 != alpha_op) {
        g_ren_state_214 = alpha_op;
        if ((s32)g_ren_state_7 < 0) {
            s32 hr_code = 0;
            device->lpVtbl->SetTextureStageState(device, 0U, K22_VP_D3DTSS_ALPHAOP, alpha_op);
            hr_code = device->lpVtbl->ValidateDevice(device, &g_ren_state_248);
            if (hr_code == K22_VP_D3DERR_UNSUPPORTEDALPHAOP) {
                g_ren_state_7 = 0U;
                device->lpVtbl->SetTextureStageState(device, 0U, K22_VP_D3DTSS_ALPHAOP, K22_VP_D3DTOP_MODULATE);
                return;
            }
            g_ren_state_7 = 1U;
        }
        device->lpVtbl->SetTextureStageState(device, 0U, K22_VP_D3DTSS_ALPHAOP, alpha_op);
    }
}

void CRenderEngine_ClearViewportRect(const var *color_vec, const K22Rect *rect)
{
    u32 packed_color = vp_pack_fixed_bgr_color(color_vec);
    if (packed_color != 0U) {
        K22ViewportD3dDevice9 *device = (K22ViewportD3dDevice9 *)(void *)g_pD3DDevice;
        device->lpVtbl->Clear(device, 1U, rect, K22_VP_D3DCLEAR_TARGET, packed_color, 1.0f, 0U);
    }
}

void K22_FASTCALL CRenderEngine_SetD3DViewport(s32 left, s32 top, s32 right, s32 bottom)
{
    K22ViewportD3dDevice9 *device = (K22ViewportD3dDevice9 *)(uintptr_t)g_ren_state_34;
    K22D3dViewport9 viewport;
    s32 width = right - left;
    s32 height = bottom - top;

    g_ren_state_600 = (u32)left;
    g_ren_state_601 = (u32)top;
    g_ren_state_602 = (u32)width;
    g_ren_state_603 = (u32)height;
    g_ren_state_604 = 0U;
    g_ren_state_605 = K22_VP_F32_ONE_BITS;

    viewport.x = (u32)left;
    viewport.y = (u32)top;
    viewport.width = (u32)width;
    viewport.height = (u32)height;
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
    device->lpVtbl->SetViewport(device, &viewport);
}

void K22_FASTCALL CRenderEngine_ProjectPoint2DToScreen(f32 *out_x, f32 *out_y, f32 pos_x, f32 pos_y)
{
    f32 local_x = pos_x - vp_read_bits_f32(g_ren_state_180);
    f32 local_y = pos_y - vp_read_bits_f32(g_ren_state_181);
    f32 m00 = vp_read_bits_f32(g_ren_state_172);
    f32 m01 = vp_read_bits_f32(g_ren_state_169);
    f32 m10 = vp_read_bits_f32(g_ren_state_171);
    f32 m11 = vp_read_bits_f32(g_ren_state_170);

    *out_x = m00 * local_x + m01 * local_y + (f32)(s32)g_ren_state_580;
    *out_y = (m11 * local_y - m10 * local_x) + (f32)(s32)g_ren_state_581;
}

s32 K22_FASTCALL CRenderEngine_ClassifyPointToLine2D(const K22Vec2f *origin, const K22Vec2f *pt_a, const K22Vec2f *pt_b)
{
    f32 dx_a = pt_a->x - origin->x;
    f32 dx_b = pt_b->x - origin->x;
    f32 dy_a = pt_a->y - origin->y;
    f32 dy_b = pt_b->y - origin->y;
    f32 cross_left = dy_b * dx_a;
    f32 cross_right = dy_a * dx_b;

    if (cross_left > cross_right) {
        return 1;
    }
    if (cross_left < cross_right) {
        return -1;
    }
    return 0;
}

void CRenderEngine_ClearViewBuffers(u32 clear_flags)
{
    u32 d3d_flags = ((g_bsp_state_3 & K22_VP_BSP_STENCIL_BIT) != 0U) ? K22_VP_D3DCLEAR_Z_AND_STENCIL : K22_VP_D3DCLEAR_ZBUFFER;
    K22ViewportD3dDevice9 *device = (K22ViewportD3dDevice9 *)(uintptr_t)g_ren_state_34;
    const var *bg_color = (const var *)(uintptr_t)g_ren_state_62;
    K22Rect scissor_rect;

    scissor_rect.left = g_view_scissor_left;
    scissor_rect.top = g_view_scissor_top;
    scissor_rect.right = g_view_scissor_right;
    scissor_rect.bottom = g_view_scissor_bottom;

    if ((g_ren_state_86 & K22_VP_CLEAR_BG_RGB_MASK) != 0U ||
        bg_color[0] != 0 || bg_color[1] != 0 || bg_color[2] != 0) {
        u32 packed_bg = vp_pack_fixed_bgr_color(bg_color);
        device->lpVtbl->Clear(device, 1U, &scissor_rect, d3d_flags | clear_flags, packed_bg, 1.0f, 0U);
    } else {
        device->lpVtbl->Clear(device, 1U, &scissor_rect, d3d_flags, 0U, 1.0f, 0U);
    }
}

void CRenderEngine_CalculateViewViewportRect(K22View *view)
{
    s32 left = 0;
    s32 top = 0;
    s32 right = g_screen_width_px;
    s32 bottom = g_screen_height_px;

    if (view->base.size_x != 0) {
        s32 max_left = g_screen_width_px - K22_VP_VIEW_EDGE_PADDING_PX;
        left = view->base.pos_x >> K22_VP_FIXED_SHIFT;
        right = left + (view->base.size_x >> K22_VP_FIXED_SHIFT);
        if (left < 0) {
            left = 0;
        } else if (left > max_left) {
            left = max_left;
        }
        if (right < left) {
            right = left;
        } else if (right > g_screen_width_px) {
            right = g_screen_width_px;
        }
    }
    g_view_viewport_left = left;
    g_view_viewport_right = right;

    if (view->base.size_y != 0) {
        s32 max_top = g_screen_height_px - K22_VP_VIEW_EDGE_PADDING_PX;
        top = view->base.pos_y >> K22_VP_FIXED_SHIFT;
        bottom = top + (view->base.size_y >> K22_VP_FIXED_SHIFT);
        if (top < 0) {
            top = 0;
        } else if (top > max_top) {
            top = max_top;
        }
        if (bottom < top) {
            bottom = top;
        } else if (bottom > g_screen_height_px) {
            bottom = g_screen_height_px;
        }
    }
    g_view_viewport_top = top;
    g_view_viewport_bottom = bottom;

    g_view_scissor_left = left;
    g_view_scissor_top = top;
    g_view_scissor_right = right;
    g_view_scissor_bottom = bottom;
}

void CRenderEngine_Set2DOverlayRenderState(void)
{
    K22ViewportD3dDevice9 *device = (K22ViewportD3dDevice9 *)(void *)g_pD3DDevice;

    vp_set_tss_cached(device, &g_ren_state_208, 0U, K22_VP_D3DTSS_COLORARG1, K22_VP_D3DTA_DIFFUSE);
    vp_set_tss_cached(device, &g_ren_state_209, 0U, K22_VP_D3DTSS_ALPHAARG1, K22_VP_D3DTA_DIFFUSE);
    vp_set_tss_cached(device, &g_ren_state_212, 0U, K22_VP_D3DTSS_COLOROP, K22_VP_D3DTOP_SELECTARG1);
    vp_set_tss_cached(device, &g_ren_state_214, 0U, K22_VP_D3DTSS_ALPHAOP, K22_VP_D3DTOP_SELECTARG1);
    vp_set_tss_cached(device, &g_ren_state_213, 1U, K22_VP_D3DTSS_COLOROP, K22_VP_D3DTOP_DISABLE);
    vp_set_tss_cached(device, &g_ren_state_215, 1U, K22_VP_D3DTSS_ALPHAOP, K22_VP_D3DTOP_DISABLE);

    if (g_ren_state_203 != K22_VP_BLEND_MODE_ALPHA) {
        g_ren_state_203 = K22_VP_BLEND_MODE_ALPHA;
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ALPHABLENDENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_SRCBLEND, K22_VP_D3DBLEND_SRCALPHA);
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_DESTBLEND, K22_VP_D3DBLEND_INVSRCALPHA);
    }
    if (g_ren_state_204 != K22_VP_ZSTATE_NONE) {
        g_ren_state_204 = K22_VP_ZSTATE_NONE;
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ZENABLE, 0U);
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ZWRITEENABLE, 0U);
    }
    vp_set_render_state_cached(device, &g_ren_state_205, K22_VP_D3DRS_ALPHATESTENABLE, 0U);
    if ((s32)g_ren_state_207 != -1) {
        g_ren_state_207 = (u32)-1;
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_FOGENABLE, 0U);
    }
}

void CRenderEngine_Setup2DPanelRenderStates(void)
{
    K22ViewportD3dDevice9 *device = (K22ViewportD3dDevice9 *)(uintptr_t)g_ren_state_34;
    g_pD3DDevice = (K22IDirect3DDevice9 *)(void *)device;

    vp_set_tss_cached(device, &g_ren_state_213, 1U, K22_VP_D3DTSS_COLOROP, K22_VP_D3DTOP_DISABLE);
    vp_set_tss_cached(device, &g_ren_state_215, 1U, K22_VP_D3DTSS_ALPHAOP, K22_VP_D3DTOP_DISABLE);
    vp_set_tss_cached(device, &g_ren_state_212, 0U, K22_VP_D3DTSS_COLOROP, K22_VP_D3DTOP_MODULATE);
    vp_set_tss_cached(device, &g_ren_state_214, 0U, K22_VP_D3DTSS_ALPHAOP, K22_VP_D3DTOP_SELECTARG1);
    vp_set_tss_cached(device, &g_ren_state_208, 0U, K22_VP_D3DTSS_COLORARG1, K22_VP_D3DTA_TEXTURE);
    vp_set_tss_cached(device, &g_ren_state_209, 0U, K22_VP_D3DTSS_ALPHAARG1, K22_VP_D3DTA_TEXTURE);

    device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_LASTPIXEL, 0U);
    if (g_ren_state_206 != 0U) {
        g_ren_state_206 = 0U;
        device->lpVtbl->SetSamplerState(device, 0U, K22_VP_D3DSAMP_MINFILTER, K22_VP_D3DTEXF_POINT);
        device->lpVtbl->SetSamplerState(device, 0U, K22_VP_D3DSAMP_MAGFILTER, K22_VP_D3DTEXF_POINT);
    }
    if (g_ren_state_9 != 0U) {
        g_ren_state_9 = 0U;
        device->lpVtbl->SetSamplerState(device, 0U, K22_VP_D3DSAMP_ADDRESSU, K22_VP_D3DTADDRESS_CLAMP);
        device->lpVtbl->SetSamplerState(device, 0U, K22_VP_D3DSAMP_ADDRESSV, K22_VP_D3DTADDRESS_CLAMP);
    }
    if ((s32)g_ren_state_207 != -1) {
        g_ren_state_207 = (u32)-1;
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_FOGENABLE, 0U);
    }
    if (*((const u32 *)(uintptr_t)g_ack_d3d_transform) == 0U && g_ren_state_202 != 0U) {
        g_ren_state_202 = 0U;
        device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_SPECULARENABLE, 0U);
    }
    device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_CULLMODE, K22_VP_D3DCULL_NONE);
}

void CRenderEngine_ClampViewRectAndComputeFovScale(void)
{
    s32 left = g_view_viewport_left;
    s32 right = g_view_viewport_right;
    s32 top = g_view_viewport_top;
    s32 bottom = g_view_viewport_bottom;
    s32 width = 0;
    s32 height = 0;
    f32 aspect_corr = 1.0f;
    f32 clamped_fov = 0.0f;

    if (left < 0) {
        left = 0;
    } else if (left > g_screen_width_px - 1) {
        left = g_screen_width_px - 1;
    }
    g_view_viewport_left = left;

    if (right < 1) {
        right = 1;
    } else if (right > g_screen_width_px) {
        right = g_screen_width_px;
    }
    g_view_viewport_right = right;

    if (top < 0) {
        top = 0;
    } else if (top > g_screen_height_px - 1) {
        top = g_screen_height_px - 1;
    }
    g_view_viewport_top = top;

    if (bottom < 1) {
        bottom = 1;
    } else if (bottom > g_screen_height_px) {
        bottom = g_screen_height_px;
    }
    g_view_viewport_bottom = bottom;

    width = right - left;
    height = bottom - top;
    if (width < 1) {
        right += 1;
        g_view_viewport_right = right;
        width = 1;
    }
    if (height < 1) {
        bottom += 1;
        g_view_viewport_bottom = bottom;
        height = 1;
    }

    g_ren_state_527 = vp_write_bits_f32((f32)left);
    g_ren_state_529 = vp_write_bits_f32((f32)top);
    g_ren_state_528 = vp_write_bits_f32((f32)right);
    g_ren_state_530 = vp_write_bits_f32((f32)bottom);

    if (g_ren_state_625 != 0U) {
        aspect_corr = (f32)(((f64)g_screen_height_px * K22_VP_ASPECT_REF_W_D) /
                            ((f64)g_screen_width_px * K22_VP_ASPECT_REF_H_D));
    }

    g_ren_state_467 = vp_write_bits_f32((f32)fabs((f64)vp_read_bits_f32(g_ren_state_552)) * aspect_corr);
    clamped_fov = (f32)fabs((f64)vp_read_bits_f32(g_ren_state_554));
    if (clamped_fov < K22_VP_FOV_MIN_F) {
        clamped_fov = K22_VP_FOV_MIN_F;
    } else if (clamped_fov > K22_VP_FOV_MAX_F) {
        clamped_fov = K22_VP_FOV_MAX_F;
    }
    g_ren_state_461 = vp_write_bits_f32(clamped_fov);

    {
        f64 tan_half = tan((f64)clamped_fov * K22_VP_HALF_DEG_TO_RAD_D);
        f32 frustum_w = (f32)(tan_half + tan_half);
        f32 focal_x = (f32)(((f64)width + 1.0) / (f64)frustum_w);
        f32 focal_y = focal_x * vp_read_bits_f32(g_ren_state_467);
        f32 center_x = ((f32)width * vp_read_bits_f32(g_ren_state_555) + (f32)left) - (f32)K22_VP_PIXEL_CENTER_D;
        f32 center_y = ((f32)height * vp_read_bits_f32(g_ren_state_556) + (f32)top) - (f32)K22_VP_PIXEL_CENTER_D;

        g_ren_state_545 = vp_write_bits_f32(frustum_w);
        g_ren_state_563 = vp_write_bits_f32(focal_x);
        g_ren_state_564 = vp_write_bits_f32(focal_y);
        g_ren_state_561 = vp_write_bits_f32(center_x);
        g_ren_state_562 = vp_write_bits_f32(center_y);
    }
}

void CRenderEngine_ApplyViewportMode(s32 mode)
{
    if (mode == K22_VP_MODE_FULLSCREEN) {
        CRenderEngine_SetD3DViewport(0, 0, g_screen_width_px, g_screen_height_px);
        return;
    }
    if (mode == K22_VP_MODE_PORTAL) {
        s32 clip_bottom = (g_view_scissor_bottom < g_portal_clip_bottom) ? g_view_scissor_bottom : g_portal_clip_bottom;
        s32 clip_right = (g_view_scissor_right < g_portal_clip_right) ? g_view_scissor_right : g_portal_clip_right;
        s32 clip_top = (g_view_scissor_top > g_portal_clip_top) ? g_view_scissor_top : g_portal_clip_top;
        s32 clip_left = (g_view_scissor_left > g_portal_clip_left) ? g_view_scissor_left : g_portal_clip_left;
        CRenderEngine_SetD3DViewport(clip_left, clip_top, clip_right, clip_bottom);
        return;
    }
    CRenderEngine_SetD3DViewport(g_view_scissor_left, g_view_scissor_top, g_view_scissor_right, g_view_scissor_bottom);
}

void CRenderEngine_ValidateDirect3DDevice(void)
{
    if ((s32)g_bsp_state_3 > 1 && g_ren_state_11 != 0U) {
        K22ViewportD3dDevice9 *device = (K22ViewportD3dDevice9 *)(void *)g_pD3DDevice;
        s32 hr_code = device->lpVtbl->ValidateDevice(device, &g_ren_state_248);
        g_ren_state_11 = (u32)hr_code;
        if (hr_code != 0) {
            Acknex_DiagImpl("\nD3D_Validate: %s", CAcknexApp_GetDriverErrorString(hr_code));
            if ((g_bsp_state_3 & K22_VP_BSP_TRILINEAR_BIT) != 0U) {
                g_bsp_state_3 &= ~K22_VP_BSP_TRILINEAR_BIT;
                if (g_ren_state_206 != 0U) {
                    g_ren_state_206 = 0U;
                    device->lpVtbl->SetSamplerState(device, 0U, K22_VP_D3DSAMP_MINFILTER, K22_VP_D3DTEXF_POINT);
                    device->lpVtbl->SetSamplerState(device, 0U, K22_VP_D3DSAMP_MAGFILTER, K22_VP_D3DTEXF_POINT);
                }
                CRenderEngine_ApplyMipmapLodBias(0, K22_VP_MIP_BIAS_ONE);
                return;
            }
            if ((g_bsp_state_3 & K22_VP_BSP_TEXFILTER_BIT) != 0U) {
                g_bsp_state_3 &= ~K22_VP_BSP_TEXFILTER_BIT;
                CRenderEngine_ApplyMipmapLodBias(0, K22_VP_MIP_BIAS_ONE);
                return;
            }
            if ((g_bsp_state_3 & K22_VP_BSP_ANISO_OR_MIPS_MASK) != 0U) {
                g_bsp_state_3 &= ~K22_VP_BSP_ANISO_OR_MIPS_MASK;
                return;
            }
            g_ren_state_11 = 0U;
        }
    }
}

void CRenderEngine_SyncPortalViewPosition(void)
{
    g_ren_state_91 = g_ren_state_101;
    g_ren_state_92 = g_ren_state_102;
    g_ren_state_93 = g_ren_state_103;
    if (g_ren_state_481 != 0U) {
        CWorldEntityMgr_ForwardToPhysicsMgr((K22Vec3f *)(void *)&g_ren_state_91);
    }
}

void CRenderEngine_SetupSceneViewFrustumContext(void)
{
    K22Vec3f transformed_eye;

    CRenderEngine_SetupSceneViewAndFogStates();
    CRenderEngine_SetupModulatedSingleTexStates();
    g_bsp_state_43 = g_bsp_state_13;
    g_ren_state_462 = g_ren_state_475;
    g_ren_state_463 = g_ren_state_476;
    g_ren_state_464 = g_ren_state_477;

    CMath_TransformVectorToViewSpace((const K22Vec3f *)(const void *)&g_ren_state_475, &transformed_eye);
    g_ren_state_155 = vp_write_bits_f32(transformed_eye.x);
    g_ren_state_156 = vp_write_bits_f32(transformed_eye.y);
    g_ren_state_157 = vp_write_bits_f32(transformed_eye.z);
    g_ren_state_241 = g_ren_state_155;
    g_ren_state_242 = g_ren_state_156;
    g_ren_state_243 = g_ren_state_157;

    vp_sync_frustum_planes_to_clip_copy();
}

void CRenderEngine_Draw2DPanelBitmapElement(
    s32 dst_x,
    s32 dst_y,
    AcknexTypesBMAP *bmap,
    s32 src_x,
    s32 src_y,
    s32 src_w,
    s32 src_h,
    u32 flags_and_alpha,
    f32 scale_x,
    f32 scale_y)
{
    K22PanelBmap *panel_bmap = (K22PanelBmap *)(void *)bmap;

    if (g_d3d_device_ready == 0) {
        return;
    }

    if (flags_and_alpha != 1U) {
        K22ViewportD3dDevice9 *device = (K22ViewportD3dDevice9 *)(void *)(uintptr_t)Acknex_DrawBeginImpl();
        g_pD3DDevice = (K22IDirect3DDevice9 *)(void *)device;
        if (device == NULL || g_ren_state_249 == 0U) {
            return;
        }

        CRenderEngine_Setup2DPanelRenderStates();
        {
            u32 alpha_byte = flags_and_alpha & K22_VP_PANEL_ALPHA_BYTE_MASK;
            s32 alpha_test = ((flags_and_alpha & K22_VP_PANEL_ALPHATEST_MASK) != 0U) ? 1 : 0;

            if ((panel_bmap->base.flags & (s32)K22_VP_PANEL_BMAP_ALPHA_BIT) != 0) {
                vp_set_tss_cached(device, &g_ren_state_212, 0U, K22_VP_D3DTSS_COLOROP, K22_VP_D3DTOP_MODULATE);
                vp_ensure_panel_alpha_op_supported(device, K22_VP_D3DTOP_MODULATE);
                if (alpha_byte >= K22_VP_PANEL_MAX_HALF_ALPHA) {
                    alpha_byte = K22_VP_PANEL_MAX_HALF_ALPHA;
                }
                alpha_byte += alpha_byte;
                vp_reset_panel_blend_states(
                    device,
                    ((flags_and_alpha & K22_VP_PANEL_BRIGHT_BIT) != 0U) ? K22_VP_BLEND_MODE_ADDITIVE : K22_VP_BLEND_MODE_ALPHA);
            } else if ((flags_and_alpha & K22_VP_PANEL_BRIGHT_BIT) != 0U) {
                vp_set_tss_cached(device, &g_ren_state_212, 0U, K22_VP_D3DTSS_COLOROP, K22_VP_D3DTOP_MODULATE);
                vp_ensure_panel_alpha_op_supported(device, K22_VP_D3DTOP_MODULATE);
                if (alpha_byte >= K22_VP_PANEL_MAX_HALF_ALPHA) {
                    alpha_byte = K22_VP_PANEL_MAX_HALF_ALPHA;
                }
                alpha_byte += alpha_byte;
                vp_reset_panel_blend_states(device, K22_VP_BLEND_MODE_ADDITIVE);
            } else if (alpha_test != 0) {
                vp_set_tss_cached(device, &g_ren_state_212, 0U, K22_VP_D3DTSS_COLOROP, K22_VP_D3DTOP_MODULATE);
                vp_set_tss_cached(device, &g_ren_state_214, 0U, K22_VP_D3DTSS_ALPHAOP, K22_VP_D3DTOP_SELECTARG1);
                if (g_ren_state_203 != 0U) {
                    g_ren_state_203 = 0U;
                    device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ALPHABLENDENABLE, 0U);
                }
                if (g_ren_state_204 != 0U) {
                    g_ren_state_204 = 0U;
                    device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ZENABLE, 0U);
                    device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ZWRITEENABLE, 0U);
                }
            } else {
                vp_set_tss_cached(device, &g_ren_state_212, 0U, K22_VP_D3DTSS_COLOROP, K22_VP_D3DTOP_MODULATE);
                vp_set_tss_cached(device, &g_ren_state_214, 0U, K22_VP_D3DTSS_ALPHAOP, K22_VP_D3DTOP_DISABLE);
                if (g_ren_state_203 != 0U) {
                    g_ren_state_203 = 0U;
                    device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ALPHABLENDENABLE, 0U);
                }
                if (g_ren_state_204 != 0U) {
                    g_ren_state_204 = 0U;
                    device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ZENABLE, 0U);
                    device->lpVtbl->SetRenderState(device, K22_VP_D3DRS_ZWRITEENABLE, 0U);
                }
            }

            CRenderEngine_SetAlphaTestEnable(alpha_test);
            g_ren_state_174 = alpha_byte | K22_VP_PANEL_OPAQUE_WHITE_RGB;
            Acknex_BmapDispatch_BmapPreload(bmap, alpha_test);
        }
    }

    if (panel_bmap->d3dtex_extra[0] == NULL) {
        CRenderEngine_Draw2DTexturedScreenQuad(
            panel_bmap->base.d3dtex,
            dst_x,
            dst_y,
            (s32)((f32)src_w * scale_x),
            (s32)((f32)src_h * scale_y),
            src_x,
            src_y,
            src_w,
            src_h);
        return;
    }

    {
        s32 tile_size = (s32)g_ren_state_19;
        s32 y_end = src_y + src_h;
        s32 x_end = src_x + src_w;
        s32 y_cur = src_y;
        s32 dst_y_cur = dst_y;

        while (y_cur < y_end) {
            s32 x_cur = src_x;
            s32 dst_x_cur = dst_x;
            s32 tile_src_y = (y_cur == src_y) ? (src_y % tile_size) : 0;
            s32 tile_h = (y_cur + tile_size >= y_end) ? (y_end - y_cur) : tile_size;

            while (x_cur < x_end) {
                s32 tile_src_x = (x_cur == src_x) ? (src_x % tile_size) : 0;
                s32 tile_w = (x_cur + tile_size >= x_end) ? (x_end - x_cur) : tile_size;
                void *tile_tex = panel_bmap->base.d3dtex;

                if (panel_bmap->base.width > tile_size || panel_bmap->base.height > tile_size) {
                    s32 row = (((panel_bmap->base.height << K22_VP_FIXED_SHIFT) + y_cur) % panel_bmap->base.height) / tile_size;
                    s32 cols = ((panel_bmap->base.width + tile_size) - 1) / tile_size;
                    s32 col = (((panel_bmap->base.width << K22_VP_FIXED_SHIFT) + x_cur) % panel_bmap->base.width) / tile_size;
                    s32 tile_index = row * cols + col;
                    if (tile_index > 0) {
                        tile_tex = panel_bmap->d3dtex_extra[tile_index - 1];
                    }
                }

                CRenderEngine_Draw2DTexturedScreenQuad(
                    tile_tex,
                    dst_x_cur,
                    dst_y_cur,
                    (s32)((f32)tile_w * scale_x),
                    (s32)((f32)tile_h * scale_y),
                    tile_src_x,
                    tile_src_y,
                    tile_w,
                    tile_h);

                x_cur += tile_size;
                dst_x_cur += tile_size;
            }

            y_cur += tile_size;
            dst_y_cur += tile_size;
        }
    }
}

void CRenderEngine_SetupCameraViewAndProjection(void)
{
    if (g_renderer_mode == K22_VP_RENDER_MODE_CAMERA_RESET) {
        g_ren_state_458 = g_bsp_state_17;
        g_ren_state_459 = g_bsp_state_18;
        g_ren_state_460 = g_bsp_state_19;
        g_ren_state_475 = g_bsp_state_17;
        g_ren_state_476 = g_bsp_state_18;
        g_ren_state_477 = g_bsp_state_19;
        Acknex_BuildRotationMatrix3x3FromEulerDeg(
            (const K22Vec3f *)(const void *)&g_bsp_state_17,
            (K22Mat3x3 *)(void *)&g_ren_state_134);
    } else {
        g_ren_state_458 = vp_write_bits_f32(g_view_eye_pos.x);
        g_ren_state_459 = vp_write_bits_f32(g_view_eye_pos.y);
        g_ren_state_460 = vp_write_bits_f32(g_view_eye_pos.z);
        g_ren_state_475 = g_ren_state_458;
        g_ren_state_476 = g_ren_state_459;
        g_ren_state_477 = g_ren_state_460;
        Acknex_BuildRotationMatrix3x3FromEulerDeg(&g_view_eye_dir, (K22Mat3x3 *)(void *)&g_ren_state_134);
    }

    g_ren_state_469 = g_bsp_state_17;
    g_ren_state_470 = g_bsp_state_18;
    g_ren_state_471 = g_bsp_state_19;
    CRenderEngine_UpdateCollisionBoundingBox((const K22Vec3f *)(const void *)&g_bsp_state_17);
    CWorldEntityMgr_CopyMatrix3x3(
        (const K22Mat3x3 *)(const void *)&g_ren_state_134,
        (K22Mat3x3 *)(void *)&g_ent_state_95);

    CRenderEngine_ClampViewRectAndComputeFovScale();
    CRenderEngine_BuildViewFrustumClipPlanes();
    CRenderEngine_ComputeViewClipPlanesAndGuardBand();
    CRenderEngine_UpdateViewMipLodAndFogParameters();
    CRenderEngine_TransformFrustumPlanesToWorldSpace();
    CRenderEngine_ComputeFrustumAabbCornerIndices();

    if (*((const u32 *)(uintptr_t)g_ack_d3d_transform) != 0U) {
        K22ViewportD3dDevice9 *device = (K22ViewportD3dDevice9 *)(uintptr_t)g_ren_state_34;
        f32 *world_mat = (f32 *)(void *)&g_bsp_state_46;
        f32 *view_mat = (f32 *)(void *)&g_ren_state_522;
        f32 *proj_mat = (f32 *)(void *)&g_bsp_state_44;
        f32 *inv_view_mat = (f32 *)(void *)&g_scr_state_183;
        f32 fovy_rad = 0.0f;
        f32 aspect_val = 0.0f;
        f32 view_width = 0.0f;
        f32 view_height = 0.0f;
        K22Vec3f forward_local;
        K22Vec3f forward_world;

        g_ren_state_520 = 0U;
        g_ren_state_519 = 0U;
        g_ren_state_518 = 0U;
        g_ren_state_517 = 0U;
        g_ren_state_515 = 0U;
        g_ren_state_514 = 0U;
        g_ren_state_513 = 0U;
        g_ren_state_512 = 0U;
        g_ren_state_510 = 0U;
        g_ren_state_509 = 0U;
        g_ren_state_508 = 0U;
        g_ren_state_507 = 0U;
        g_ren_state_521 = K22_VP_F32_ONE_BITS;
        g_ren_state_516 = K22_VP_F32_ONE_BITS;
        g_ren_state_511 = K22_VP_F32_ONE_BITS;
        g_bsp_state_46 = K22_VP_F32_ONE_BITS;

        device->lpVtbl->SetTransform(device, K22_VP_D3DTS_WORLD, world_mat);

        if (g_renderer_mode == K22_VP_RENDER_MODE_CAMERA_RESET) {
            mw_proc_0047ddb9(view_mat, K22_VP_NEG_HALF_PI_RAD_F);
        } else {
            f32 mat_trans[16];
            f32 mat_rot[16];
            f32 mat_accum[16];
            f32 pan_rad = (f32)((f64)g_view_eye_dir.x * (f64)K22_VP_DEG_TO_RAD_F - K22_VP_HALF_PI_D);
            f32 tilt_rad = g_view_eye_dir.y * K22_VP_DEG_TO_RAD_F;
            f32 roll_rad = g_view_eye_dir.z * K22_VP_DEG_TO_RAD_F;

            mw_proc_0047dc83(mat_trans, -g_view_eye_pos.x, -g_view_eye_pos.z, -g_view_eye_pos.y);
            mw_proc_0047ddb9(mat_rot, pan_rad);
            mw_proc_0047d309(mat_accum, mat_trans, mat_rot);
            mw_proc_0047dd17(mat_rot, tilt_rad);
            mw_proc_0047d309(mat_accum, mat_accum, mat_rot);
            mw_proc_0047de5c(mat_rot, roll_rad);
            mw_proc_0047d309(view_mat, mat_accum, mat_rot);
        }

        device->lpVtbl->SetTransform(device, K22_VP_D3DTS_VIEW, view_mat);

        {
            f64 fov_atan = atan((f64)vp_read_bits_f32(g_ren_state_546) * K22_VP_PIXEL_CENTER_D);
            f32 aspect_raw = vp_read_bits_f32(g_ren_state_552);
            f32 fov_raw = vp_read_bits_f32(g_ren_state_554);
            f32 aspect_sign_src = fov_raw * aspect_raw;

            fovy_rad = (f32)vp_apply_sign_f64(fov_atan + fov_atan, (f64)aspect_raw);
            aspect_val = (f32)vp_apply_sign_f64((f64)vp_read_bits_f32(g_ren_state_553), (f64)aspect_sign_src);
            g_ren_state_548 = vp_write_bits_f32(fovy_rad);
            g_ren_state_547 = vp_write_bits_f32(aspect_val);
        }

        if (*((const u32 *)(uintptr_t)g_ack_d3d_transform) != 0U) {
            mw_proc_0047e9c9(
                proj_mat,
                fovy_rad,
                aspect_val,
                vp_read_bits_f32(g_ren_state_596),
                vp_read_bits_f32(g_ren_state_597));
            device->lpVtbl->SetTransform(device, K22_VP_D3DTS_PROJECTION, proj_mat);
        }

        mw_proc_0047d82f(inv_view_mat, NULL, view_mat);

        view_width = (f32)(g_view_viewport_right - g_view_viewport_left);
        view_height = (f32)(g_view_viewport_bottom - g_view_viewport_top);
        g_ren_state_612 = vp_write_bits_f32(view_width);
        g_ren_state_613 = vp_write_bits_f32(view_height);
        g_ren_state_614 = vp_write_bits_f32((view_width > 0.0f) ? (1.0f / view_width) : 1.0f);
        g_ren_state_615 = vp_write_bits_f32((view_height > 0.0f) ? (1.0f / view_height) : 1.0f);

        g_ren_state_606 = vp_write_bits_f32(g_view_eye_pos.x);
        g_ren_state_607 = vp_write_bits_f32(g_view_eye_pos.z);
        g_ren_state_608 = vp_write_bits_f32(g_view_eye_pos.y);

        forward_local.x = 1.0f;
        forward_local.y = 0.0f;
        forward_local.z = 0.0f;
        CBspCollisionTree_TransformVectorByMatrix3x3(
            &forward_local,
            (const K22Mat3x3 *)(const void *)&g_ren_state_134,
            &forward_world);
        g_ren_state_609 = vp_write_bits_f32(forward_world.x);
        g_ren_state_610 = vp_write_bits_f32(forward_world.z);
        g_ren_state_611 = vp_write_bits_f32(forward_world.y);
    }
}

void CRenderEngine_InitViewDefaults(K22ViewTextDefaults *text_obj)
{
    memset(text_obj, 0, K22_VP_TEXT_DEFAULT_SIZE_BYTES);
    text_obj->strings = K22_VP_TEXT_DEFAULT_STRINGS_MAX;
    text_obj->layer = K22_VP_TEXT_DEFAULT_LAYER;
    text_obj->pos_y = 1;
    text_obj->pstring = Acknex_AllocZeroMemory(K22_VP_TEXT_ALLOC_BYTES);
    text_obj->scale_x = K22_VP_TEXT_DEFAULT_SCALE;
    text_obj->scale_y = K22_VP_TEXT_DEFAULT_SCALE;
    text_obj->alpha = K22_VP_TEXT_DEFAULT_SCALE;
    text_obj->blue = K22_VP_TEXT_DEFAULT_COLOR;
    text_obj->green = K22_VP_TEXT_DEFAULT_COLOR;
    text_obj->red = K22_VP_TEXT_DEFAULT_COLOR;
    text_obj->pos_x = (s32)g_ren_state_39;
}

/* Render pipeline D3D9 state setup, matrix builders, frustum AABB corner indexing, and temp/scratch memory management. */

#include "render/render_pipeline_ops.h"

#include <string.h>

static u32 ops_f32_to_bits(f32 value)
{
    u32 bits = 0U;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static u8 ops_read_u8_flag(const u32 *storage)
{
    const u8 *byte_ptr = (const u8 *)(const void *)storage;

    return *byte_ptr;
}

static void ops_write_u8_flag(u32 *storage, u8 value)
{
    u8 *byte_ptr = (u8 *)(void *)storage;

    *byte_ptr = value;
}

static void ops_set_cached_tss(u32 *cache, u32 target, u32 stage, u32 type, u32 value)
{
    if (*cache != target) {
        K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

        *cache = target;
        device->lpVtbl->SetTextureStageState(device, stage, type, value);
    }
}

static void ops_set_cached_rs(u32 *cache, u32 target, u32 state, u32 value)
{
    if (*cache != target) {
        K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

        *cache = target;
        device->lpVtbl->SetRenderState(device, state, value);
    }
}

static void ops_set_cached_sampler_wrap(u32 *cache, u32 sampler)
{
    if (*cache != K22_D3DTADDRESS_WRAP) {
        K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

        *cache = K22_D3DTADDRESS_WRAP;
        device->lpVtbl->SetSamplerState(device, sampler, K22_D3DSAMP_ADDRESSU, K22_D3DTADDRESS_WRAP);
        device->lpVtbl->SetSamplerState(device, sampler, K22_D3DSAMP_ADDRESSV, K22_D3DTADDRESS_WRAP);
    }
}

static s32 ops_clamp_rgb_channel(s32 channel)
{
    if (channel < 0) {
        return 0;
    }
    if (channel > K22_RGB_CHANNEL_MAX) {
        return K22_RGB_CHANNEL_MAX;
    }
    return channel;
}

static void ops_set_identity_mat4x4(K22Mat4x4 *mat)
{
    memset(mat, 0, sizeof(*mat));
    mat->m[0][0] = 1.0f;
    mat->m[1][1] = 1.0f;
    mat->m[2][2] = 1.0f;
    mat->m[3][3] = 1.0f;
}

/* Transforms a 3D point using the active 3x4 row-major view/model matrix. */
void CRenderEngine_TransformPointByMatrix(const K22Vec3f *src_vec, K22Vec3f *dst_vec)
{
    const K22Mat4x3 *mat = (const K22Mat4x3 *)(const void *)&g_ren_state_287;

    dst_vec->x = mat->m[0][1] * src_vec->y + mat->m[0][2] * src_vec->z + mat->m[0][0] * src_vec->x + mat->m[0][3];
    dst_vec->y = mat->m[1][1] * src_vec->y + mat->m[1][2] * src_vec->z + mat->m[1][0] * src_vec->x + mat->m[1][3];
    dst_vec->z = mat->m[2][1] * src_vec->y + mat->m[2][2] * src_vec->z + mat->m[2][0] * src_vec->x + mat->m[2][3];
}

/* Clamps, optionally gamma-maps, and packs RGB channels into 0x00RRGGBB format. */
u32 K22_FASTCALL CRenderEngine_PackGammaRgbColor(s32 red, s32 green, s32 blue, s32 apply_gamma)
{
    if (*g_ack_d3d_transform == 0) {
        red = ops_clamp_rgb_channel(red);
        green = ops_clamp_rgb_channel(green);
        blue = ops_clamp_rgb_channel(blue);
    }

    if (apply_gamma != 0 && (g_bsp_state_3 & K22_RENDER_FLAG_NO_GAMMA) == 0U) {
        const u8 *gamma_lut = (const u8 *)(const void *)&g_bsp_state_95;

        red = (s32)gamma_lut[red];
        green = (s32)gamma_lut[green];
        blue = (s32)gamma_lut[blue];
    }

    return ((((u32)red << 8) | (u32)green) << 8) | (u32)blue;
}

/* Precomputes min/max AABB corner index pairs for the 4 view frustum planes. */
void CRenderEngine_ComputeFrustumAabbCornerIndices(void)
{
    const K22FrustumPlaneEntry *planes = (const K22FrustumPlaneEntry *)(const void *)&g_ren_state_405;
    K22FrustumAabbCorners *corners_table = (K22FrustumAabbCorners *)(void *)(&g_ren_state_457 - 1);
    K22FrustumAabbCorners **corner_ptrs = (K22FrustumAabbCorners **)(void *)&g_ren_state_465;
    s32 idx;

    for (idx = 0; idx < K22_FRUSTUM_PLANE_COUNT; idx += 1) {
        const K22FrustumPlaneEntry *plane = &planes[idx];
        K22FrustumAabbCorners *corners = &corners_table[idx];

        if (plane->normal.x >= 0.0f) {
            corners->idx[0] = 3U;
            corners->idx[3] = 0U;
        } else {
            corners->idx[0] = 0U;
            corners->idx[3] = 3U;
        }

        if (plane->normal.y >= 0.0f) {
            corners->idx[1] = 4U;
            corners->idx[4] = 1U;
        } else {
            corners->idx[1] = 1U;
            corners->idx[4] = 4U;
        }

        if (plane->normal.z >= 0.0f) {
            corners->idx[2] = 5U;
            corners->idx[5] = 2U;
        } else {
            corners->idx[2] = 2U;
            corners->idx[5] = 5U;
        }

        corner_ptrs[idx] = corners;
    }
}

/* Configures D3D9 render and texture-stage states for opaque no-Z-write unlit surface passes. */
void CRenderEngine_SetOpaqueNoZWriteRenderState(void)
{
    K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

    ops_set_cached_tss(&g_ren_state_212, K22_D3DTOP_SELECTARG2, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_SELECTARG2);
    ops_set_cached_tss(&g_ren_state_214, K22_D3DTOP_DISABLE, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
    ops_set_cached_rs(&g_ren_state_203, K22_BLEND_MODE_OPAQUE, K22_D3DRS_ALPHABLENDENABLE, 0U);

    if (g_ren_state_204 != (u32)K22_DEPTH_MODE_READ_ONLY) {
        g_ren_state_204 = (u32)K22_DEPTH_MODE_READ_ONLY;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 0U);
    }

    ops_set_cached_rs(&g_ren_state_207, K22_D3D_STATE_CACHE_UNSET, K22_D3DRS_FOGENABLE, 0U);
}

/* Applies point, linear, or anisotropic sampler filtering across texture stages 0 and 1. */
void K22_FASTCALL CRenderEngine_ApplySamplerFilterState(u32 filter_mode)
{
    if (filter_mode != g_ren_state_206) {
        K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

        g_ren_state_206 = filter_mode;
        if (filter_mode == 0U) {
            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MINFILTER, K22_D3DTEXF_POINT);
            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MAGFILTER, K22_D3DTEXF_POINT);
            return;
        }

        if ((g_bsp_state_3 & K22_RENDER_FLAG_ANISOTROPY_OK) != 0U &&
            *g_ack_d3d_anisotropy != 0) {
            f32 aniso_level = (f32)(*g_ack_d3d_anisotropy) / ACKNEX_FIXED_SCALE_F;
            u32 aniso_bits = ops_f32_to_bits(aniso_level);

            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MINFILTER, K22_D3DTEXF_ANISOTROPIC);
            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MAGFILTER, K22_D3DTEXF_ANISOTROPIC);
            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MAXANISOTROPY, aniso_bits);
            device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_MINFILTER, K22_D3DTEXF_ANISOTROPIC);
            device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_MAGFILTER, K22_D3DTEXF_ANISOTROPIC);
            device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_MAXANISOTROPY, aniso_bits);
            return;
        }

        device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MINFILTER, K22_D3DTEXF_LINEAR);
        device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MAGFILTER, K22_D3DTEXF_LINEAR);
        device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_MINFILTER, K22_D3DTEXF_LINEAR);
        device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_MAGFILTER, K22_D3DTEXF_LINEAR);
    }
}

/* Sets texture-stage, alpha-blend, depth, and cull states for immediate wireframe/debug rendering. */
void CRenderEngine_SetWireframeRenderState(void)
{
    K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

    ops_set_cached_tss(&g_ren_state_208, K22_D3DTA_TFACTOR, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TFACTOR);
    ops_set_cached_tss(&g_ren_state_209, K22_D3DTA_DIFFUSE, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_DIFFUSE);
    ops_set_cached_tss(&g_ren_state_212, K22_D3DTOP_MODULATE, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
    ops_set_cached_tss(&g_ren_state_214, K22_D3DTOP_SELECTARG1, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_SELECTARG1);
    ops_set_cached_tss(&g_ren_state_213, K22_D3DTOP_DISABLE, 1U, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
    ops_set_cached_tss(&g_ren_state_215, K22_D3DTOP_DISABLE, 1U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);

    if (g_ren_state_203 != K22_BLEND_MODE_ALPHA) {
        g_ren_state_203 = K22_BLEND_MODE_ALPHA;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_INVSRCALPHA);
    }

    if (g_ren_state_204 != (u32)K22_DEPTH_MODE_READ_WRITE) {
        g_ren_state_204 = (u32)K22_DEPTH_MODE_READ_WRITE;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
    }

    ops_set_cached_rs(&g_ren_state_205, 0U, K22_D3DRS_ALPHATESTENABLE, 0U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_CULLMODE, K22_D3DCULL_NONE);
}

/* Updates cached alpha-blend mode and Z-buffer enable/write states on the D3D9 device. */
void K22_FASTCALL CRenderEngine_SetBlendAndDepthStates(u32 blend_mode, s32 depth_mode)
{
    K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

    if (blend_mode != g_ren_state_203) {
        g_ren_state_203 = blend_mode;
        if (blend_mode <= K22_BLEND_MODE_MAX) {
            switch (blend_mode) {
            case K22_BLEND_MODE_OPAQUE:
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
                break;
            case K22_BLEND_MODE_ALPHA:
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_INVSRCALPHA);
                break;
            case K22_BLEND_MODE_ADDITIVE_ALPHA:
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_ONE);
                break;
            case K22_BLEND_MODE_DESTCOLOR_INV:
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
                device->lpVtbl->SetRenderState(
                    device,
                    K22_D3DRS_SRCBLEND,
                    ((g_bsp_state_3 & K22_RENDER_FLAG_INVSRCALPHA_ADD) != 0U)
                        ? K22_D3DBLEND_DESTCOLOR
                        : K22_D3DBLEND_INVDESTCOLOR);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_ZERO);
                break;
            case K22_BLEND_MODE_ADDITIVE_ONE:
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_SRCBLEND, K22_D3DBLEND_ONE);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_ONE);
                break;
            default:
                break;
            }
        }
    }

    if (depth_mode != (s32)g_ren_state_204) {
        g_ren_state_204 = (u32)depth_mode;
        if (depth_mode == K22_DEPTH_MODE_OFF) {
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 0U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 0U);
        } else if (depth_mode == K22_DEPTH_MODE_READ_WRITE) {
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
        } else if (depth_mode == K22_DEPTH_MODE_READ_ONLY) {
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 0U);
        }
    }
}

/* Builds a 4x4 D3D world matrix from Acknex position, Euler angles [pan, tilt, roll], and scale. */
K22Mat4x4 *CRenderEngine_BuildWorldMatrixFromPosAnglesScale(
    const K22Vec3f *pos,
    const K22Vec3f *angles,
    const K22Vec3f *scale,
    s32 unused_flags)
{
    K22Mat4x4 *world_mat = (K22Mat4x4 *)(void *)&g_bsp_state_46;
    K22Mat4x4 *step_mat = (K22Mat4x4 *)(void *)&g_ren_state_616;
    K22Mat4x4 product_mat;

    (void)unused_flags;

    if ((g_ren_state_617 & K22_WORLD_MAT_INIT_BIT) == 0U) {
        g_ren_state_617 |= K22_WORLD_MAT_INIT_BIT;
    }

    if (scale == NULL) {
        ops_set_identity_mat4x4(world_mat);
    } else {
        mw_proc_0047dbef(&world_mat->m[0][0], scale->x, scale->z, scale->y);
    }

    if (angles->z != 0.0f) {
        mw_proc_0047dd17(&step_mat->m[0][0], angles->z * K22_WORLD_DEG_TO_RAD_NEG);
        mw_proc_0047d309(&product_mat.m[0][0], &world_mat->m[0][0], &step_mat->m[0][0]);
        *world_mat = product_mat;
    }

    if (angles->y != 0.0f) {
        mw_proc_0047de5c(&step_mat->m[0][0], angles->y * K22_WORLD_DEG_TO_RAD_POS);
        mw_proc_0047d309(&product_mat.m[0][0], &world_mat->m[0][0], &step_mat->m[0][0]);
        *world_mat = product_mat;
    }

    if (angles->x != 0.0f) {
        mw_proc_0047ddb9(&step_mat->m[0][0], angles->x * K22_WORLD_DEG_TO_RAD_NEG);
        mw_proc_0047d309(&product_mat.m[0][0], &world_mat->m[0][0], &step_mat->m[0][0]);
        *world_mat = product_mat;
    }

    if (pos != NULL) {
        mw_proc_0047dc83(&step_mat->m[0][0], pos->x, pos->z, pos->y);
        mw_proc_0047d309(&product_mat.m[0][0], &world_mat->m[0][0], &step_mat->m[0][0]);
        *world_mat = product_mat;
    }

    return world_mat;
}

/* Sets single-texture modulated stage, wrap addressing, depth, and unlit states. */
void CRenderEngine_SetupModulatedSingleTexStates(void)
{
    K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

    ops_set_cached_tss(&g_ren_state_208, K22_D3DTA_TEXTURE, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    ops_set_cached_tss(&g_ren_state_209, K22_D3DTA_TEXTURE, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);
    ops_set_cached_tss(&g_ren_state_212, K22_D3DTOP_MODULATE, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
    ops_set_cached_tss(&g_ren_state_214, K22_D3DTOP_SELECTARG1, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_SELECTARG1);
    ops_set_cached_tss(&g_ren_state_213, K22_D3DTOP_DISABLE, 1U, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
    ops_set_cached_tss(&g_ren_state_215, K22_D3DTOP_DISABLE, 1U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
    ops_set_cached_sampler_wrap(&g_ren_state_9, 0U);
    ops_set_cached_sampler_wrap(&g_ren_state_10, 1U);
    ops_set_cached_rs(&g_ren_state_207, K22_D3D_STATE_CACHE_UNSET, K22_D3DRS_FOGENABLE, 0U);
    ops_set_cached_rs(&g_ren_state_203, K22_BLEND_MODE_OPAQUE, K22_D3DRS_ALPHABLENDENABLE, 0U);

    if (g_ren_state_204 != (u32)K22_DEPTH_MODE_READ_WRITE) {
        g_ren_state_204 = (u32)K22_DEPTH_MODE_READ_WRITE;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
    }

    if (*g_ack_d3d_transform == 0) {
        ops_set_cached_rs(&g_ren_state_202, 0U, K22_D3DRS_SPECULARENABLE, 0U);
    }

    device->lpVtbl->SetRenderState(device, K22_D3DRS_CULLMODE, K22_D3DCULL_NONE);
}

/* Sets overbright (MODULATE2X when supported) single-texture states for sky rendering passes. */
void CRenderEngine_SetupOverbrightModulate2xStates(void)
{
    K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

    ops_set_cached_tss(&g_ren_state_208, K22_D3DTA_TEXTURE, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    ops_set_cached_tss(&g_ren_state_209, K22_D3DTA_TEXTURE, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);

    if (g_ren_state_212 != K22_D3DTOP_MODULATE2X) {
        s32 modulate2x_cap = (s32)g_ren_state_8;

        g_ren_state_212 = K22_D3DTOP_MODULATE2X;
        if (modulate2x_cap < 0) {
            HRESULT validate_hr;

            device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE2X);
            validate_hr = device->lpVtbl->ValidateDevice(device, &g_ren_state_248);
            if (validate_hr != K22_D3DERR_UNSUPPORTEDCOLOROP) {
                g_bsp_state_3 |= K22_RENDER_FLAG_MODULATE2X_OK;
                g_ren_state_8 = 1U;
                device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE2X);
            } else {
                g_bsp_state_3 &= ~K22_RENDER_FLAG_MODULATE2X_OK;
                g_ren_state_8 = 0U;
                device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
            }
        } else if (modulate2x_cap != 0) {
            device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE2X);
        } else {
            device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
        }
    }

    ops_set_cached_tss(&g_ren_state_214, K22_D3DTOP_SELECTARG1, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_SELECTARG1);
    ops_set_cached_tss(&g_ren_state_213, K22_D3DTOP_DISABLE, 1U, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
    ops_set_cached_tss(&g_ren_state_215, K22_D3DTOP_DISABLE, 1U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
    ops_set_cached_rs(&g_ren_state_205, 0U, K22_D3DRS_ALPHATESTENABLE, 0U);
    ops_set_cached_rs(&g_ren_state_207, K22_D3D_STATE_CACHE_UNSET, K22_D3DRS_FOGENABLE, 0U);
    ops_set_cached_sampler_wrap(&g_ren_state_9, 0U);
    ops_set_cached_sampler_wrap(&g_ren_state_10, 1U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_CULLMODE, K22_D3DCULL_NONE);
}

/* Resets Direct3D 9 device render, sampler, and texture-stage states and invalidates state caches. */
void CRenderEngine_InitDefaultD3DRenderStates(void)
{
    K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

    device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 0U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_CULLMODE, K22_D3DCULL_NONE);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_SPECULARENABLE, 1U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGENABLE, 0U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_LOCALVIEWER, 0U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_LASTPIXEL, 1U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_AMBIENT, 0U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_TEXTUREFACTOR, K22_D3D_TFACTOR_WHITE);

    if (*g_ack_d3d_transform == 0) {
        device->lpVtbl->SetRenderState(device, K22_D3DRS_LIGHTING, 0U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_COLORVERTEX, 1U);
    } else {
        device->lpVtbl->SetRenderState(device, K22_D3DRS_NORMALIZENORMALS, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_LIGHTING, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_COLORVERTEX, 0U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_AMBIENTMATERIALSOURCE, 0U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_DIFFUSEMATERIALSOURCE, 0U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_SPECULARMATERIALSOURCE, 0U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_EMISSIVEMATERIALSOURCE, 0U);
    }

    device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHAREF, K22_D3D_ALPHAREF_DEFAULT);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHAFUNC, K22_D3DCMP_GREATEREQUAL);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_ZFUNC, K22_D3DCMP_LESSEQUAL);

    device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_MINFILTER, K22_D3DTEXF_LINEAR);
    device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_MAGFILTER, K22_D3DTEXF_LINEAR);
    device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_ADDRESSU, K22_D3DTADDRESS_WRAP);
    device->lpVtbl->SetSamplerState(device, 1U, K22_D3DSAMP_ADDRESSV, K22_D3DTADDRESS_WRAP);

    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_TEXCOORDINDEX, 1U);
    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_COLORARG2, K22_D3DTA_CURRENT);
    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);
    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_ALPHAARG2, K22_D3DTA_CURRENT);
    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_BUMPENVMAT00, K22_D3D_FLOAT_ONE_BITS);
    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_BUMPENVMAT01, 0U);
    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_BUMPENVMAT10, 0U);
    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_BUMPENVMAT11, K22_D3D_FLOAT_ONE_BITS);

    device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MINFILTER, K22_D3DTEXF_LINEAR);
    device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_MAGFILTER, K22_D3DTEXF_LINEAR);
    device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSU, K22_D3DTADDRESS_WRAP);
    device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSV, K22_D3DTADDRESS_WRAP);

    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_TEXCOORDINDEX, 0U);
    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLORARG2, K22_D3DTA_DIFFUSE);
    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);
    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAARG2, K22_D3DTA_DIFFUSE);
    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_BUMPENVMAT00, K22_D3D_FLOAT_ONE_BITS);
    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_BUMPENVMAT01, 0U);
    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_BUMPENVMAT10, 0U);
    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_BUMPENVMAT11, K22_D3D_FLOAT_ONE_BITS);

    g_ren_state_202 = K22_D3D_STATE_CACHE_UNSET;
    g_ren_state_203 = K22_D3D_STATE_CACHE_UNSET;
    g_ren_state_204 = K22_D3D_STATE_CACHE_UNSET;
    g_ren_state_205 = K22_D3D_STATE_CACHE_UNSET;
    g_ren_state_206 = K22_D3D_STATE_CACHE_UNSET;
    g_ren_state_207 = K22_D3D_STATE_CACHE_UNSET;
    g_ren_state_210 = K22_D3D_STATE_CACHE_UNSET;
    g_ren_state_211 = K22_D3D_STATE_CACHE_UNSET;
    g_ren_state_212 = K22_D3D_TSS_CACHE_UNSET;
    g_ren_state_213 = K22_D3D_TSS_CACHE_UNSET;
    g_ren_state_214 = K22_D3D_TSS_CACHE_UNSET;
    g_ren_state_215 = K22_D3D_TSS_CACHE_UNSET;
    g_ren_state_208 = K22_D3D_TSS_CACHE_UNSET;
    g_ren_state_209 = K22_D3D_TSS_CACHE_UNSET;
    g_ren_state_216 = 0U;
}

/* Rebuilds the active camera/collision 3x3 rotation matrix from Euler angles in degrees. */
void CRenderEngine_UpdateCollisionBoundingBox(const K22Vec3f *angles_deg)
{
    Acknex_BuildRotationMatrix3x3FromEulerDeg(angles_deg, (K22Mat3x3 *)(void *)&g_ren_state_404);
}

/* Frees the dynamic render scratch arena if allocated and clears its base pointer. */
void CRenderEngine_FreeDynamicBuffer(void)
{
    if (g_ren_state_148 != 0U) {
        Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_148);
        g_ren_state_148 = 0U;
    }
}

/* Releases any prior transient scratch block and allocates a 16-byte aligned scratch buffer. */
void *CRenderEngine_AllocRenderScratchBuffer(u32 size_bytes)
{
    u32 aligned_size = (size_bytes + K22_TEMP_MEM_ALIGN_MASK) & ~K22_TEMP_MEM_ALIGN_MASK;
    void *result;

    if (ops_read_u8_flag(&g_ren_state_145) != 0U) {
        CRenderEngine_FreeTempMemory((s32)g_ren_state_144);
        ops_write_u8_flag(&g_ren_state_145, K22_BYTE_FLAG_CLEAR);
    }

    g_ren_state_144 = g_ren_state_147;
    result = CRenderEngine_AllocTempMemory((s32)aligned_size);
    ops_write_u8_flag(&g_ren_state_145, K22_BYTE_FLAG_SET);
    return result;
}

/* Frees any allocated render queue buffers and clears their global pointers. */
void CRenderEngine_FreeRenderQueues(void)
{
    if (g_ren_state_50 != 0U) {
        Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_50);
        g_ren_state_50 = 0U;
        Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_51);
        g_ren_state_51 = 0U;
    }
    if (g_ren_state_49 != 0U) {
        Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_49);
        g_ren_state_49 = 0U;
    }
}

/* Restores renderer resources, D3DX fonts, effects, and render-target surfaces after device reset. */
s32 CRenderEngine_OnD3DDeviceLost(CAcknexApp *self)
{
    K22RenderD3dxFont *surface;

    g_ren_state_34 = (u32)(uintptr_t)self->d3d_device;
    self->render_state_flags = 1;
    g_ren_state_118 = 1U;
    CRenderEngine_ReleaseDefaultPoolTextures();
    CRenderEngine_BroadcastDeviceReset();
    CRenderEngine_BroadcastDeviceStateChange(1);

    surface = (K22RenderD3dxFont *)self->render_target_surface;
    if (surface != NULL) {
        surface->lpVtbl->OnResetDevice(surface);
    }
    surface = (K22RenderD3dxFont *)self->depth_stencil_surface;
    if (surface != NULL) {
        surface->lpVtbl->OnResetDevice(surface);
    }
    if (g_ren_state_22 != 0U) {
        CCScriptVM_ExecuteFunction(g_ren_state_22);
    }
    return 0;
}

/* Allocates zeroed 16-byte aligned temporary memory from the top of the dynamic arena. */
void *CRenderEngine_AllocTempMemory(s32 size_bytes)
{
    u32 alloc_bytes;
    u8 *buffer_base;
    u32 *header;

    if (ops_read_u8_flag(&g_ren_state_145) != 0U) {
        CRenderEngine_FreeTempMemory((s32)g_ren_state_144);
        ops_write_u8_flag(&g_ren_state_145, K22_BYTE_FLAG_CLEAR);
    }

    alloc_bytes = (((u32)size_bytes + K22_TEMP_MEM_ALIGN_MASK) & ~K22_TEMP_MEM_ALIGN_MASK) +
                  K22_TEMP_MEM_HEADER_BYTES;
    if ((s32)((g_ren_state_146 - g_ren_state_147) - g_ren_state_143) < (s32)alloc_bytes) {
        Acknex_ErrorDispatch_Error(K22_ERR_TEMP_ALLOC_OOM, NULL, (s32)alloc_bytes);
    }

    g_ren_state_147 += alloc_bytes;
    *g_ack_nexus = (var)(g_ren_state_147 + g_ren_state_143);
    buffer_base = (u8 *)(uintptr_t)g_ren_state_148;
    header = (u32 *)(void *)&buffer_base[g_ren_state_146 - g_ren_state_147];
    memset(header, 0, alloc_bytes);
    header[1] = alloc_bytes;
    header[0] = K22_TEMP_MEM_MAGIC;
    return header + 2;
}

/* Configures texture-stage args, mipmap LOD bias, and culling for transparent sprite passes. */
void CRenderEngine_SetupTransparentRenderState(void)
{
    K22RenderOpsD3dDevice9 *device = (K22RenderOpsD3dDevice9 *)(void *)g_pD3DDevice;

    ops_set_cached_tss(&g_ren_state_208, K22_D3DTA_TEXTURE, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    ops_set_cached_tss(&g_ren_state_209, K22_D3DTA_TEXTURE, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);
    ops_set_cached_tss(&g_ren_state_213, K22_D3DTOP_DISABLE, 1U, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
    ops_set_cached_tss(&g_ren_state_215, K22_D3DTOP_DISABLE, 1U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);

    if (*g_ack_d3d_transform == 0) {
        ops_set_cached_rs(&g_ren_state_202, 0U, K22_D3DRS_SPECULARENABLE, 0U);
    }

    CRenderEngine_ApplyMipmapLodBias(*g_ack_d3d_mipmapping, *g_ack_mip_sprites);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_CULLMODE, K22_D3DCULL_NONE);
}

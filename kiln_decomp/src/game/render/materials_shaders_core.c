#include "app/d3d9_device_core.h"
/* Direct3D 9 render-state caching, texture stage filtering, mipmap bias, and shader material helpers. */

#include "render/materials_shaders_core.h"

#include <string.h>

/* Returns the light-slot position vector for dynamic light index, or the zero fallback vector. */
const K22Vec4f *K22_FASTCALL CRenderEngine_GetSkinTexturePtr(s32 light_index)
{
    const K22D3dLightSlot *slots = (const K22D3dLightSlot *)(uintptr_t)g_ren_state_89;
    const K22D3dLightSlot *end_slot = (const K22D3dLightSlot *)(uintptr_t)g_ren_state_119;
    const K22D3dLightSlot *slot = &slots[light_index];

    if (slot == end_slot || slot->active == 0) {
        return (const K22Vec4f *)(const void *)&g_ren_state_120;
    }
    return &slot->light_pos;
}

/* Binds a texture descriptor to the given D3D texture stage when the cached stage binding changes. */
void K22_FASTCALL CRenderEngine_SetCachedTextureStage(s32 stage, MaterialsShadersCoreK22D3dTexDesc *tex_desc)
{
    u32 *stage_cache = &g_ren_state_251;
    u32 target_handle = (u32)(uintptr_t)tex_desc;

    if (stage_cache[stage] != target_handle) {
        stage_cache[stage] = target_handle;
        g_ren_state_68 = (u32)g_pD3DDevice->lpVtbl->SetTexture(
            g_pD3DDevice, (u32)stage, tex_desc->d3d_tex);
    }
}

/* Toggles Direct3D alpha testing only when the requested enable state differs from the cached value. */
void K22_FASTCALL CRenderEngine_SetAlphaTestEnable(s32 enable)
{
    if ((u32)enable != g_ren_state_205) {
        g_ren_state_205 = (u32)enable;
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_ALPHATESTENABLE, (enable != 0) ? 1U : 0U);
    }
}

/* Locks the requested mip level of a D3D9 texture, caches its pitch and pixel pointer, and returns bits. */
u8 *CRenderEngine_LockTextureLevel(MaterialsShadersCoreK22D3dTexDesc *tex_desc, u32 level)
{
    K22D3DLockedRect locked_rect;
    s32 status_hr;

    if (tex_desc->d3d_tex == NULL) {
        return NULL;
    }

    status_hr = tex_desc->d3d_tex->lpVtbl->LockRect(
        tex_desc->d3d_tex, level, &locked_rect, NULL, 0U);
    g_ren_state_68 = (u32)status_hr;
    if (status_hr != 0) {
        return NULL;
    }

    tex_desc->tex_state_2c = (u32)locked_rect.pitch;
    tex_desc->tex_state_30 = (u32)(uintptr_t)locked_rect.bits;
    return (u8 *)locked_rect.bits;
}

/* Releases all default-pool render-target textures in the global texture descriptor list before device reset. */
void CRenderEngine_ReleaseDefaultPoolTextures(void)
{
    K22D3dTexListNode *node = (K22D3dTexListNode *)(uintptr_t)g_ren_state_71;

    while (node != NULL) {
        if (((u32)node->link.index & K22_TEX_HANDLE_POOL_MASK) == K22_TEX_HANDLE_BMAP_TAG &&
            (node->desc.base.flags & K22_TEX_DESC_FLAG_RENDERTARGET) != 0U) {
            if (node->desc.base.d3d_tex != NULL) {
                node->desc.base.d3d_tex->lpVtbl->Release(node->desc.base.d3d_tex);
                node->desc.base.d3d_tex = NULL;
            }
            node->desc.base.flags &= ~K22_TEX_DESC_FLAG_RENDERTARGET;
        }
        node = (K22D3dTexListNode *)node->link.next;
    }
}

/* Sets COLORARG1 and ALPHAARG1 on texture stage 0 using the engine's cached render-state shadow variables. */
void K22_FASTCALL CRenderEngine_SetTextureStage0Ops(s32 color_arg1, s32 alpha_arg1)
{
    if ((s32)g_ren_state_208 != color_arg1) {
        g_ren_state_208 = (u32)color_arg1;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_COLORARG1, (u32)color_arg1);
    }
    if ((s32)g_ren_state_209 != alpha_arg1) {
        g_ren_state_209 = (u32)alpha_arg1;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_ALPHAARG1, (u32)alpha_arg1);
    }
}

/* Selects the active fog color register from the fog palette table or disables fog when out of range. */
u32 CRenderEngine_SetTextureFilterMode(s32 fog_index)
{
    const u32 *fog_table = &g_ren_state_619;
    s32 override_index = (s32)g_ren_state_116;

    if (fog_index < 1 || fog_index > K22_TEXTURE_STAGE_MAX_FILTER) {
        if (override_index == 0) {
            g_ren_state_110 = 0xFFFFFFFFU;
            return 0U;
        }
        g_ren_state_110 = fog_table[override_index];
        return 1U;
    }

    if (override_index != 0) {
        g_ren_state_110 = fog_table[override_index];
        return 1U;
    }

    g_ren_state_110 = fog_table[fog_index];
    return 1U;
}

/* Advances through an animated BSP surface texture chain based on global texture cycle time. */
K22ShaderBmapAnimNode *CRenderEngine_SelectTextureVariationFrame(K22ShaderBmapAnimNode *anim_node)
{
    const K22ShaderEntity *current_entity = (const K22ShaderEntity *)(uintptr_t)g_bsp_state_43;
    s32 total_duration;

    if (current_entity->skin_frame_index != 0 && anim_node->alt_group != NULL) {
        K22ShaderBmapAnimNode *alt_node = anim_node->alt_group;
        anim_node = alt_node;
    }

    total_duration = anim_node->total_duration;
    if (total_duration != 0) {
        f32 cycle_rate = (f32)(*g_ack_tex_cycles) / ACKNEX_FIXED_SCALE_F;
        s32 cycle_tick = (s32)((f64)cycle_rate * g_sim_clock_seconds) % total_duration;

        while (cycle_tick < anim_node->frame_start || cycle_tick >= anim_node->frame_end) {
            K22ShaderBmapAnimNode *next_node = anim_node->next;
            anim_node = next_node;
        }
    }

    return anim_node;
}

/* Computes entity UV scroll offsets in normalized or fixed-point units into global scratch floats. */
void CRenderEngine_CalculateMaterialTextureUVOffsets(void)
{
    const K22ShaderEntity *current_entity = (const K22ShaderEntity *)(uintptr_t)g_bsp_state_43;
    f32 *out_u = (f32 *)(void *)&g_ren_state_178;
    f32 *out_v = (f32 *)(void *)&g_ren_state_179;
    f32 uv_scale;

    if ((current_entity->render_flags & K22_ENT_FLAG_UV_SCROLL_SCALED) == 0U) {
        *out_u = (f32)current_entity->base.intern1[0] / ACKNEX_FIXED_SCALE_F;
        *out_v = (f32)current_entity->base.intern1[1] / ACKNEX_FIXED_SCALE_F;
        return;
    }

    uv_scale = *(const f32 *)(const void *)&g_ren_state_87;
    *out_u = (f32)current_entity->base.intern1[0] * uv_scale;
    *out_v = (f32)current_entity->base.intern1[1] * uv_scale;
}

/* Disables color/alpha operations and clears the bound texture on the given texture stage. */
void CRenderEngine_ResetTextureStage(s32 stage)
{
    s32 *stage_color_ops = (s32 *)(void *)&g_ren_state_212;
    s32 *stage_alpha_ops = (s32 *)(void *)&g_ren_state_214;
    u32 *stage_textures = &g_ren_state_251;

    if (stage_color_ops[stage] != K22_D3DTOP_DISABLE) {
        stage_color_ops[stage] = K22_D3DTOP_DISABLE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, (u32)stage, K22_D3DTSS_COLOROP, (u32)K22_D3DTOP_DISABLE);
    }
    if (stage_alpha_ops[stage] != K22_D3DTOP_DISABLE) {
        stage_alpha_ops[stage] = K22_D3DTOP_DISABLE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, (u32)stage, K22_D3DTSS_ALPHAOP, (u32)K22_D3DTOP_DISABLE);
    }

    stage_textures[stage] = 0U;
    g_pD3DDevice->lpVtbl->SetTexture(g_pD3DDevice, (u32)stage, NULL);
}

/* Appends one textured 3D/projected vertex into the dynamic vertex stream and advances the write cursor. */
void CRenderEngine_AppendTexturedVertex(
    f32 x,
    f32 y,
    f32 rhw,
    f32 z,
    f32 u,
    f32 v,
    u32 diffuse_rgb,
    u32 specular)
{
    u32 *vertex = (u32 *)(uintptr_t)g_ren_state_245;
    u32 x_bits;
    u32 y_bits;
    u32 z_bits;
    u32 rhw_bits;
    u32 u_bits;
    u32 v_bits;

    memcpy(&x_bits, &x, sizeof(x_bits));
    memcpy(&y_bits, &y, sizeof(y_bits));
    memcpy(&z_bits, &z, sizeof(z_bits));
    memcpy(&rhw_bits, &rhw, sizeof(rhw_bits));
    memcpy(&u_bits, &u, sizeof(u_bits));
    memcpy(&v_bits, &v, sizeof(v_bits));

    vertex[0] = x_bits;
    vertex[1] = y_bits;
    vertex[2] = z_bits;
    vertex[3] = rhw_bits;
    vertex[4] = g_ren_state_174 | diffuse_rgb;

    if (g_ren_state_173 == 0U) {
        vertex[5] = specular;
    } else {
        f32 fog_scale = *(const f32 *)(const void *)&g_ren_state_100;
        u32 fog_alpha = (u32)(s32)(fog_scale * rhw);

        if (fog_alpha > K22_ALPHA_MASK_BYTE) {
            fog_alpha = K22_ALPHA_MASK_BYTE;
        }
        vertex[5] = fog_alpha << K22_ALPHA_SHIFT;
    }

    vertex[6] = u_bits;
    vertex[7] = v_bits;
    g_ren_state_245 += K22_VERTEX_TEX_OFFSET_STRIDE;
}

/* Selects the sprite skin frame descriptor for the active entity using either static frame or animated clock. */
MaterialsShadersCoreK22D3dTexDesc *CRenderEngine_SelectSkinFrameTexture(const K22ShaderSpriteSkinSet *skin_set)
{
    const K22ShaderEntity *current_entity = (const K22ShaderEntity *)(uintptr_t)g_bsp_state_43;
    s32 frame_index;
    s32 max_index;

    if (((u8)current_entity->render_flags & K22_ENT_FLAG_SPRITE_ANIM_BIT) == 0U) {
        frame_index = (s32)current_entity->skin_frame_index;
    } else {
        f32 elapsed = (f32)((f64)current_entity->anim_time_offset + g_sim_clock_seconds);
        f32 cycle_len = (f32)((f64)skin_set->frame_count * K22_SPRITE_CYCLE_SECONDS);
        s32 cycles = (s32)(elapsed / cycle_len);
        f32 phase = elapsed - (f32)cycles * cycle_len;
        frame_index = (s32)(phase * K22_SPRITE_FPS_F);
    }

    if (frame_index < 0) {
        return skin_set->frames[0];
    }

    max_index = skin_set->frame_count - 1;
    if (frame_index > max_index) {
        return skin_set->frames[max_index];
    }
    return skin_set->frames[frame_index];
}

/* Configures alpha or additive blending and disables depth writes for translucent/bright geometry. */
void K22_FASTCALL CRenderEngine_SetAlphaOrAdditiveBlendState(s32 is_bright)
{
    if (is_bright == 0 || (s32)g_ren_state_550 != K22_ALPHA_OPAQUE_BYTE) {
        if (g_ren_state_203 != K22_BLEND_STATE_ALPHA) {
            g_ren_state_203 = K22_BLEND_STATE_ALPHA;
            g_pD3DDevice->lpVtbl->SetRenderState(
                g_pD3DDevice, K22_D3DRS_ALPHABLENDENABLE, 1U);
            g_pD3DDevice->lpVtbl->SetRenderState(
                g_pD3DDevice, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
            g_pD3DDevice->lpVtbl->SetRenderState(
                g_pD3DDevice, K22_D3DRS_DESTBLEND, K22_D3DBLEND_INVSRCALPHA);
        }
    } else if (g_ren_state_203 != K22_BLEND_STATE_ADDITIVE) {
        g_ren_state_203 = K22_BLEND_STATE_ADDITIVE;
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_ALPHABLENDENABLE, 1U);
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_DESTBLEND, K22_D3DBLEND_ONE);
    }

    if (g_ren_state_204 != K22_ZSTATE_READONLY) {
        g_ren_state_204 = K22_ZSTATE_READONLY;
        g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_ZENABLE, 1U);
        g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_ZWRITEENABLE, 0U);
    }
}

/* Applies mipmap filter mode (none/point/linear) and sampler LOD bias to texture samplers 0 and 1. */
void K22_FASTCALL CRenderEngine_ApplyMipmapLodBias(s32 mipmapping_mode, s32 lod_bias_fixed)
{
    if ((u32)mipmapping_mode != g_ren_state_210) {
        u32 mip_filter;

        g_ren_state_210 = (u32)mipmapping_mode;
        if (mipmapping_mode > K22_MIP_BIAS_THRESHOLD_HIGH &&
            (g_bsp_state_3 & K22_BSP_TRILINEAR_BIT) != 0U) {
            mip_filter = K22_D3DTEXF_LINEAR;
        } else if (mipmapping_mode >= K22_MIP_BIAS_THRESHOLD_LOW) {
            mip_filter = K22_D3DTEXF_POINT;
        } else {
            mip_filter = K22_D3DTEXF_NONE;
        }

        g_pD3DDevice->lpVtbl->SetSamplerState(
            g_pD3DDevice, 0U, K22_D3DSAMP_MIPFILTER, mip_filter);
        g_pD3DDevice->lpVtbl->SetSamplerState(
            g_pD3DDevice, 1U, K22_D3DSAMP_MIPFILTER, mip_filter);
    }

    if ((u32)lod_bias_fixed != g_ren_state_211) {
        f32 bias_value = (f32)lod_bias_fixed / ACKNEX_FIXED_SCALE_F;
        u32 bias_bits;

        if (bias_value < 1.0f) {
            if (bias_value > 0.1f) {
                bias_value = 0.1f;
            }
            bias_value = 1.0f / bias_value;
        } else {
            bias_value = 1.0f - bias_value;
        }

        g_ren_state_211 = (u32)lod_bias_fixed;
        memcpy(&bias_bits, &bias_value, sizeof(bias_bits));
        g_pD3DDevice->lpVtbl->SetSamplerState(
            g_pD3DDevice, 0U, K22_D3DSAMP_MIPMAPLODBIAS, bias_bits);
        g_pD3DDevice->lpVtbl->SetSamplerState(
            g_pD3DDevice, 1U, K22_D3DSAMP_MIPMAPLODBIAS, bias_bits);
    }
}

/* Sets color and alpha texture stage ops with hardware ValidateDevice fallback for 4x/2x modulation. */
void K22_FASTCALL CRenderEngine_SetTextureFilteringState(s32 stage, s32 color_op, s32 alpha_op)
{
    s32 *stage_color_ops = (s32 *)(void *)&g_ren_state_212;
    s32 *stage_alpha_ops = (s32 *)(void *)&g_ren_state_214;

    if (color_op != K22_D3DTSS_NOCHANGE && stage_color_ops[stage] != color_op) {
        s32 color_cap = (s32)g_ren_state_8;
        s32 resolved_color_op = color_op;

        stage_color_ops[stage] = color_op;
        if (color_cap < 0 && color_op == K22_D3DTOP_MODULATE4X) {
            g_pD3DDevice->lpVtbl->SetTextureStageState(
                g_pD3DDevice, (u32)stage, K22_D3DTSS_COLOROP, (u32)K22_D3DTOP_MODULATE4X);
            if (g_pD3DDevice->lpVtbl->ValidateDevice(g_pD3DDevice, &g_ren_state_248) ==
                K22_D3DERR_UNSUPPORTEDCOLOROP) {
                g_bsp_state_3 &= ~K22_BSP_TEXFILTER_CAP_BIT;
                g_ren_state_8 = 0U;
                resolved_color_op = K22_D3DTOP_MODULATE2X;
            } else {
                g_bsp_state_3 |= K22_BSP_TEXFILTER_CAP_BIT;
                g_ren_state_8 = 1U;
            }
        } else if (color_cap == 0 && color_op == K22_D3DTOP_MODULATE4X) {
            resolved_color_op = K22_D3DTOP_MODULATE2X;
        }

        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, (u32)stage, K22_D3DTSS_COLOROP, (u32)resolved_color_op);
    }

    if (alpha_op != K22_D3DTSS_NOCHANGE && stage_alpha_ops[stage] != alpha_op) {
        s32 alpha_cap = (s32)g_ren_state_7;
        s32 resolved_alpha_op = alpha_op;

        stage_alpha_ops[stage] = alpha_op;
        if (alpha_cap < 0 && alpha_op == K22_D3DTOP_MODULATE2X) {
            g_pD3DDevice->lpVtbl->SetTextureStageState(
                g_pD3DDevice, (u32)stage, K22_D3DTSS_ALPHAOP, (u32)K22_D3DTOP_MODULATE2X);
            if (g_pD3DDevice->lpVtbl->ValidateDevice(g_pD3DDevice, &g_ren_state_248) ==
                K22_D3DERR_UNSUPPORTEDALPHAOP) {
                g_ren_state_7 = 0U;
                resolved_alpha_op = K22_D3DTOP_MODULATE;
            } else {
                g_ren_state_7 = 1U;
            }
        } else if (alpha_cap == 0 && alpha_op == K22_D3DTOP_MODULATE2X) {
            resolved_alpha_op = K22_D3DTOP_MODULATE;
        }

        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, (u32)stage, K22_D3DTSS_ALPHAOP, (u32)resolved_alpha_op);
    }
}

/* Configures Direct3D stages, blending, depth, and fog states for untextured shadow/wireframe geometry. */
void CRenderEngine_SetupUntexturedColorRenderStates(void)
{
    if (g_ren_state_208 != K22_D3DTA_DIFFUSE) {
        g_ren_state_208 = K22_D3DTA_DIFFUSE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_DIFFUSE);
    }
    if (g_ren_state_209 != K22_D3DTA_DIFFUSE) {
        g_ren_state_209 = K22_D3DTA_DIFFUSE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_DIFFUSE);
    }
    if ((s32)g_ren_state_212 != K22_D3DTOP_SELECTARG1) {
        g_ren_state_212 = (u32)K22_D3DTOP_SELECTARG1;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_COLOROP, (u32)K22_D3DTOP_SELECTARG1);
    }
    if ((s32)g_ren_state_214 != K22_D3DTOP_SELECTARG1) {
        g_ren_state_214 = (u32)K22_D3DTOP_SELECTARG1;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_ALPHAOP, (u32)K22_D3DTOP_SELECTARG1);
    }
    if ((s32)g_ren_state_213 != K22_D3DTOP_DISABLE) {
        g_ren_state_213 = (u32)K22_D3DTOP_DISABLE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 1U, K22_D3DTSS_COLOROP, (u32)K22_D3DTOP_DISABLE);
    }
    if ((s32)g_ren_state_215 != K22_D3DTOP_DISABLE) {
        g_ren_state_215 = (u32)K22_D3DTOP_DISABLE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 1U, K22_D3DTSS_ALPHAOP, (u32)K22_D3DTOP_DISABLE);
    }
    if (g_ren_state_203 != K22_BLEND_STATE_UNTEXTURED) {
        g_ren_state_203 = K22_BLEND_STATE_UNTEXTURED;
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_ALPHABLENDENABLE, 1U);
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_SRCBLEND, K22_D3DBLEND_ZERO);
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_DESTBLEND, K22_D3DBLEND_ONE);
    }
    if (g_ren_state_204 != K22_ZSTATE_READONLY) {
        g_ren_state_204 = K22_ZSTATE_READONLY;
        g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_ZENABLE, 1U);
        g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_ZWRITEENABLE, 0U);
    }
    if (g_ren_state_205 != 0U) {
        g_ren_state_205 = 0U;
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_ALPHATESTENABLE, 0U);
    }
    if ((s32)g_ren_state_207 != -1) {
        g_ren_state_207 = 0xFFFFFFFFU;
        g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_FOGENABLE, 0U);
    }
}

/* Applies the current entity's fog color state unless NOFOG or unlit-bypass flags are active. */
u32 CRenderEngine_ApplyMaterialTextureFilterState(void)
{
    const K22ShaderEntity *current_entity = (const K22ShaderEntity *)(uintptr_t)g_bsp_state_43;
    u32 fog_enabled;

    if ((current_entity->render_flags & K22_ENT_FLAG_NOFILTER_NOFOG_MASK) == 0U) {
        fog_enabled = CRenderEngine_SetTextureFilterMode((s32)current_entity->fog_color_index);
        CRenderEngine_SetFogEnableState((s32)g_ren_state_110);
        return fog_enabled;
    }

    g_ren_state_110 = 0xFFFFFFFFU;
    CRenderEngine_SetFogEnableState(-1);
    return 0U;
}

/* Frees dynamically allocated material effect string buffers and releases any compiled ID3DXEffect. */
void CRenderEngine_ReleaseEntitySkinResources(K22ShaderMaterial *material)
{
    if (material->base.effect != NULL &&
        ((u32)material->base.flags & K22_MTL_FLAG_EVENT_ALLOC) != 0U) {
        Acknex_StrForNumImpl(material->base.effect);
        material->base.effect = NULL;
    }

    if (material->d3dx_effect != NULL) {
        material->d3dx_effect->lpVtbl->Release(material->d3dx_effect);
        material->d3dx_effect = NULL;
    }
}

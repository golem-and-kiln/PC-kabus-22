/* Particle/beam quad rendering, BSP traversal, terrain/mesh vertex projection, and hardware mesh/sprite draws. */
#include "render/world_geometry_ops.h"

#include <math.h>
#include <string.h>

static f32 wgo_read_bits_f32(u32 raw_bits)
{
    f32 result = 0.0f;
    memcpy(&result, &raw_bits, sizeof(result));
    return result;
}

static u32 wgo_write_bits_f32(f32 value)
{
    u32 bits = 0U;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void wgo_set_render_state_cached(K22WgoD3dDevice9 *device, u32 *cache_slot, u32 state, u32 value)
{
    if (*cache_slot != value) {
        *cache_slot = value;
        device->lpVtbl->SetRenderState(device, state, value);
    }
}

static void wgo_set_tss_cached(K22WgoD3dDevice9 *device, u32 *cache_slot, u32 stage, u32 type, u32 value)
{
    if (*cache_slot != value) {
        *cache_slot = value;
        device->lpVtbl->SetTextureStageState(device, stage, type, value);
    }
}

static u32 wgo_pack_particle_rgb(const AcknexTypesPARTICLE *particle)
{
    s32 blue_green = ((particle->green & K22_WGO_FIXED_COLOR_BYTE_MASK) |
                      ((particle->blue >> K22_WGO_FIXED_BLUE_PRE_SHIFT) & K22_WGO_FIXED_BLUE_MASK)) >>
                     K22_WGO_FIXED_BG_POST_SHIFT;
    s32 red_shifted = (particle->red & K22_WGO_FIXED_COLOR_BYTE_MASK) << K22_WGO_FIXED_RED_SHIFT;
    return (u32)(blue_green | red_shifted);
}

static void wgo_apply_particle_color_alpha(
    K22WgoD3dDevice9 *device,
    AcknexTypesPARTICLE *particle,
    u32 bmap_flags)
{
    K22WgoParticleBmap *part_bmap = (K22WgoParticleBmap *)(void *)particle->bmap;
    u32 pflags = (u32)particle->flags;

    if (part_bmap != NULL) {
        if ((bmap_flags & K22_WGO_TEX_DESC_ALPHA_CHANNEL_BIT) != 0U) {
            pflags |= K22_WGO_PARTICLE_HIGH_ALPHA_BIT;
            particle->flags = (s32)pflags;
            wgo_set_render_state_cached(device, &g_ren_state_205, K22_WGO_D3DRS_ALPHATESTENABLE, 0U);
        } else {
            wgo_set_render_state_cached(device, &g_ren_state_205, K22_WGO_D3DRS_ALPHATESTENABLE, 1U);
        }

        CRenderEngine_SetCachedTextureStage(0, (MaterialsShadersCoreK22D3dTexDesc *)part_bmap->base.d3dtex);
        CRenderEngine_SetTextureStage0Ops(K22_D3DTA_TEXTURE, K22_D3DTA_TEXTURE);

        if ((pflags & K22_WGO_PARTICLE_COLORED_WORLD_BIT) != 0U) {
            g_ren_state_174 = wgo_pack_particle_rgb(particle);
        } else {
            g_ren_state_174 = K22_WGO_OPAQUE_WHITE_RGB;
        }

        {
            s32 color_op = ((pflags & K22_WGO_PARTICLE_COLORED_WORLD_BIT) != 0U) ?
                           (s32)K22_WGO_D3DTOP_MODULATE2X :
                           (s32)K22_WGO_D3DTOP_MODULATE;

            if ((pflags & K22_WGO_PARTICLE_HIGH_ALPHA_BIT) != 0U) {
                s32 alpha_val = (particle->alpha * 10) >> 11;
                CRenderEngine_SetTextureFilteringState(0, color_op, (s32)K22_WGO_D3DTOP_MODULATE);
                CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(pflags & K22_WGO_PARTICLE_BRIGHT_BIT));
                if (alpha_val > K22_WGO_BYTE_MAX) {
                    alpha_val = K22_WGO_BYTE_MAX;
                }
                g_ren_state_174 |= (u32)alpha_val << K22_WGO_ALPHA_SHIFT;
            } else if ((pflags & K22_WGO_PARTICLE_ALPHA_OR_BRIGHT) != 0U) {
                s32 alpha_val = (particle->alpha * 10) >> 12;
                CRenderEngine_SetTextureFilteringState(0, color_op, (s32)K22_WGO_D3DTOP_MODULATE);
                CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(pflags & K22_WGO_PARTICLE_BRIGHT_BIT));
                if (alpha_val > K22_WGO_BYTE_MAX) {
                    alpha_val = K22_WGO_BYTE_MAX;
                }
                g_ren_state_174 |= (u32)alpha_val << K22_WGO_ALPHA_SHIFT;
            } else {
                CRenderEngine_SetTextureFilteringState(0, color_op, (s32)K22_WGO_D3DTOP_SELECTARG1);
                wgo_set_render_state_cached(device, &g_ren_state_203, K22_WGO_D3DRS_ALPHABLENDENABLE, 0U);
                if (g_ren_state_204 != 1U) {
                    g_ren_state_204 = 1U;
                    device->lpVtbl->SetRenderState(device, K22_WGO_D3DRS_ZENABLE, 1U);
                    device->lpVtbl->SetRenderState(device, K22_WGO_D3DRS_ZWRITEENABLE, 1U);
                }
                g_ren_state_174 |= K22_WGO_OPAQUE_ALPHA_DWORD;
            }
        }
        return;
    }

    CRenderEngine_SetCachedTextureStage(0, (MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_250);
    g_ren_state_174 = wgo_pack_particle_rgb(particle);
    CRenderEngine_SetTextureStage0Ops(K22_D3DTA_TEXTURE, K22_D3DTA_TEXTURE);

    if ((pflags & K22_WGO_PARTICLE_ALPHA_OR_BRIGHT) == 0U) {
        wgo_set_tss_cached(device, &g_ren_state_212, 0U, K22_WGO_D3DTSS_COLOROP, K22_WGO_D3DTOP_MODULATE);
        wgo_set_tss_cached(device, &g_ren_state_214, 0U, K22_WGO_D3DTSS_ALPHAOP, K22_WGO_D3DTOP_SELECTARG1);
        wgo_set_render_state_cached(device, &g_ren_state_203, K22_WGO_D3DRS_ALPHABLENDENABLE, 0U);
        if (g_ren_state_204 != 1U) {
            g_ren_state_204 = 1U;
            device->lpVtbl->SetRenderState(device, K22_WGO_D3DRS_ZENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_WGO_D3DRS_ZWRITEENABLE, 1U);
        }
        g_ren_state_174 |= K22_WGO_OPAQUE_ALPHA_DWORD;
        return;
    }

    wgo_set_tss_cached(device, &g_ren_state_212, 0U, K22_WGO_D3DTSS_COLOROP, K22_WGO_D3DTOP_MODULATE);
    if (g_ren_state_214 != K22_WGO_D3DTOP_MODULATE) {
        g_ren_state_214 = K22_WGO_D3DTOP_MODULATE;
        if ((s32)g_ren_state_7 < 0) {
            s32 hr_code = 0;
            device->lpVtbl->SetTextureStageState(device, 0U, K22_WGO_D3DTSS_ALPHAOP, K22_WGO_D3DTOP_MODULATE);
            hr_code = device->lpVtbl->ValidateDevice(device, &g_ren_state_248);
            if (hr_code == K22_WGO_D3DERR_UNSUPPORTEDALPHAOP) {
                g_ren_state_7 = 0U;
                device->lpVtbl->SetTextureStageState(device, 0U, K22_WGO_D3DTSS_ALPHAOP, K22_WGO_D3DTOP_SELECTARG2);
            } else {
                g_ren_state_7 = 1U;
                device->lpVtbl->SetTextureStageState(device, 0U, K22_WGO_D3DTSS_ALPHAOP, K22_WGO_D3DTOP_MODULATE);
            }
        } else if (g_ren_state_7 != 0U) {
            device->lpVtbl->SetTextureStageState(device, 0U, K22_WGO_D3DTSS_ALPHAOP, K22_WGO_D3DTOP_MODULATE);
        } else {
            device->lpVtbl->SetTextureStageState(device, 0U, K22_WGO_D3DTSS_ALPHAOP, K22_WGO_D3DTOP_SELECTARG2);
        }
    }

    CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(pflags & K22_WGO_PARTICLE_BRIGHT_BIT));
    {
        s32 alpha_val = (particle->alpha * 10) >> 12;
        if (alpha_val > K22_WGO_BYTE_MAX) {
            alpha_val = K22_WGO_BYTE_MAX;
        }
        g_ren_state_174 |= (u32)alpha_val << K22_WGO_ALPHA_SHIFT;
    }
}

static u32 wgo_compute_guard_outcode(f32 screen_x, f32 screen_y)
{
    u32 outcode = 0U;
    if (screen_x < wgo_read_bits_f32(g_ren_state_531)) {
        outcode = K22_WGO_OUTCODE_LEFT;
    } else if (screen_x > wgo_read_bits_f32(g_ren_state_532)) {
        outcode = K22_WGO_OUTCODE_RIGHT;
    }
    if (screen_y < wgo_read_bits_f32(g_ren_state_533)) {
        outcode |= K22_WGO_OUTCODE_TOP;
    } else if (screen_y > wgo_read_bits_f32(g_ren_state_534)) {
        outcode |= K22_WGO_OUTCODE_BOTTOM;
    }
    return outcode;
}

static void wgo_setup_entity_alpha_tex(K22WgoEntity *entity, MaterialsShadersCoreK22D3dTexDesc *tex_desc)
{
    if ((tex_desc->flags & K22_WGO_TEX_DESC_UPLOADED_BIT) == 0U) {
        u32 flags = entity->render_flags;
        if ((flags & K22_WGO_ENT_FLAG_HIGH_ALPHA_BIT) != 0U) {
            s32 alpha_mode = ((flags & K22_WGO_ENT_FLAG_ALPHA_BIT) != 0U) ?
                             K22_WGO_ALPHA_MODE_BRIGHT :
                             K22_WGO_ALPHA_MODE_BLEND;
            CRenderEngine_EnsureBmapD3DTextureAndAlpha(tex_desc, alpha_mode);
        } else if ((flags & K22_WGO_ENT_FLAG_OVERLAY_BIT) != 0U) {
            CRenderEngine_EnsureBmapD3DTextureAndAlpha(tex_desc, K22_WGO_ALPHA_MODE_OVERLAY);
        }
    }
}

void K22_THISCALL CRenderEngine_RenderParticleOrBeamQuad(AcknexTypesPARTICLE *particle)
{
    K22WgoD3dDevice9 *device = (K22WgoD3dDevice9 *)(void *)g_pD3DDevice;
    K22Vec3f world_pos;
    K22Vec3f view_pos1;
    K22Vec3f view_pos2;
    f32 near_z = wgo_read_bits_f32(g_ren_state_596);
    f32 far_z = wgo_read_bits_f32(g_ren_state_479);
    f32 center_x = wgo_read_bits_f32(g_ren_state_561);
    f32 center_y = wgo_read_bits_f32(g_ren_state_562);
    f32 focal_x = wgo_read_bits_f32(g_ren_state_563);
    f32 size_scaled = 0.0f;
    f32 screen_x1 = 0.0f;
    f32 screen_y1 = 0.0f;
    f32 delta_x = 0.0f;
    f32 delta_y = 0.0f;
    f32 inv_z1 = 0.0f;
    f32 inv_z2 = 0.0f;
    f32 d_inv_z = 0.0f;
    f32 quad_size1 = 0.0f;
    f32 quad_size2 = 0.0f;
    f32 d_size = 0.0f;
    s32 step_count = 1;
    f32 u_min = 0.0f;
    f32 v_min = 0.0f;
    f32 u_max = 0.0f;
    f32 v_max = 0.0f;
    u32 bmap_flags = 0U;

    *g_ack_num_vistriangles += K22_WGO_VIS_COUNTER_DOUBLE_STEP;
    if (g_bsp_state_2 == 0U) {
        return;
    }

    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&particle->x, &world_pos);
    if (CRenderEngine_TestPointAgainstClipPlane(&world_pos) != 0) {
        return;
    }

    size_scaled = ((f32)particle->size / K22_WGO_FIXED_UNIT_F) * focal_x;
    {
        K22Vec3f rel_pos;
        rel_pos.x = world_pos.x - wgo_read_bits_f32(g_ren_state_458);
        rel_pos.y = world_pos.y - wgo_read_bits_f32(g_ren_state_459);
        rel_pos.z = world_pos.z - wgo_read_bits_f32(g_ren_state_460);
        CMath_TransformVectorToViewSpace(&rel_pos, &view_pos1);

        if (((u32)particle->flags & K22_WGO_PARTICLE_BEAM_MASK) == 0U) {
            s32 screen_xi = 0;
            s32 screen_yi = 0;

            if (view_pos1.z < near_z || view_pos1.z > far_z) {
                return;
            }
            inv_z1 = (f32)(1.0 / (f64)view_pos1.z);
            g_ren_state_177 = wgo_write_bits_f32(inv_z1);
            screen_x1 = inv_z1 * view_pos1.x + center_x;
            screen_y1 = center_y - inv_z1 * view_pos1.y;
            screen_xi = (s32)screen_x1;
            screen_yi = (s32)screen_y1;
            if (screen_yi >= (s32)g_ren_state_526 || screen_xi >= (s32)g_ren_state_525 ||
                screen_yi < (s32)g_ren_state_524 || screen_xi < (s32)g_ren_state_523) {
                return;
            }

            if (((u32)particle->flags & K22_WGO_PARTICLE_COLORED_WORLD_BIT) != 0U) {
                quad_size1 = inv_z1 * size_scaled;
            } else {
                s32 inv_z_fixed = (s32)(inv_z1 * K22_WGO_PARTICLE_SCALE_FIXED_F);
                s64 product = (s64)inv_z_fixed * (s64)particle->size;
                s32 shifted = (s32)(product >> K22_WGO_FIXED_SHIFT) + (s32)((product >> K22_WGO_FIXED_ROUND_BIT) & 1);
                quad_size1 = (f32)(shifted >> (g_ren_state_230 & K22_WGO_SHIFT_BITS_MASK));
            }
            screen_x1 -= quad_size1 * K22_WGO_HALF_F;
            screen_y1 -= quad_size1 * K22_WGO_HALF_F;
            step_count = 1;
        } else {
            K22Vec3f vel_world;
            f32 screen_x2 = 0.0f;
            f32 screen_y2 = 0.0f;
            f32 orig_len = 0.0f;
            f32 clipped_len = 0.0f;
            f32 len_ratio = 1.0f;

            Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&particle->vel_x, &vel_world);
            rel_pos.x += vel_world.x;
            rel_pos.y += vel_world.y;
            rel_pos.z += vel_world.z;
            CMath_TransformVectorToViewSpace(&rel_pos, &view_pos2);

            if (view_pos1.z > far_z && view_pos2.z > far_z) {
                return;
            }
            inv_z1 = (f32)(1.0 / (f64)view_pos1.z);
            inv_z2 = (f32)(1.0 / (f64)view_pos2.z);
            g_ren_state_177 = wgo_write_bits_f32(inv_z1);
            quad_size1 = inv_z1 * size_scaled;
            quad_size2 = inv_z2 * size_scaled;

            if (view_pos1.z < near_z) {
                f32 clip_t = 0.0f;
                if (view_pos2.z < near_z) {
                    return;
                }
                clip_t = (near_z - view_pos1.z) / (view_pos2.z - view_pos1.z);
                view_pos1.x = (view_pos2.x - view_pos1.x) * clip_t + view_pos1.x;
                view_pos1.y = (view_pos2.y - view_pos1.y) * clip_t + view_pos1.y;
                inv_z1 = (f32)(1.0 / (f64)near_z);
                g_ren_state_177 = wgo_write_bits_f32(inv_z1);
                quad_size1 = quad_size2;
            } else if (view_pos2.z < near_z) {
                f32 clip_t = 0.0f;
                if (view_pos1.z < near_z) {
                    return;
                }
                clip_t = (near_z - view_pos2.z) / (view_pos1.z - view_pos2.z);
                view_pos2.x = (view_pos1.x - view_pos2.x) * clip_t + view_pos2.x;
                view_pos2.y = (view_pos1.y - view_pos2.y) * clip_t + view_pos2.y;
                inv_z2 = (f32)(1.0 / (f64)near_z);
                quad_size2 = quad_size1;
            }

            screen_x1 = inv_z1 * view_pos1.x + center_x;
            screen_y1 = center_y - inv_z1 * view_pos1.y;
            screen_x2 = view_pos2.x * inv_z2 + center_x;
            screen_y2 = center_y - view_pos2.y * inv_z2;

            orig_len = fabsf(screen_x1 - screen_x2) + fabsf(screen_y1 - screen_y2);
            clipped_len = orig_len;
            if ((f64)orig_len > K22_WGO_BEAM_LEN_THRESH_D) {
                if (CRenderEngine_Clip2DLineSegmentToViewport(&screen_x1, &screen_y1, &screen_x2, &screen_y2) == 0U) {
                    return;
                }
                clipped_len = fabsf(screen_x1 - screen_x2) + fabsf(screen_y1 - screen_y2);
                len_ratio = clipped_len / orig_len;
            } else if (CRenderEngine_ComputeClipRectOutcode(screen_x1, screen_y1) != 0U) {
                return;
            }

            delta_x = screen_x2 - screen_x1;
            delta_y = screen_y2 - screen_y1;
            d_inv_z = inv_z2 - inv_z1;

            if (((u32)particle->flags & K22_WGO_PARTICLE_BEAM_STREAK_BIT) == 0U) {
                step_count = 1;
                d_size = quad_size2;
            } else {
                f32 half_size = quad_size1 * K22_WGO_HALF_F;
                s32 seg_base = (s32)(((f64)clipped_len * K22_WGO_BEAM_STEP_MULT_D) / (f64)(quad_size1 + quad_size2));
                f32 inv_segs = (f32)(1.0 / (f64)seg_base);

                screen_x1 -= half_size;
                screen_y1 -= half_size;
                step_count = seg_base + 1;
                delta_x *= inv_segs;
                delta_y *= inv_segs;
                d_inv_z *= inv_segs * len_ratio;
                d_size = (quad_size2 - quad_size1) * inv_segs * len_ratio;
            }
        }
    }

    if (particle->bmap != NULL) {
        K22WgoParticleBmap *part_bmap = (K22WgoParticleBmap *)(void *)particle->bmap;
        MaterialsShadersCoreK22D3dTexDesc *tex_desc = (MaterialsShadersCoreK22D3dTexDesc *)part_bmap->base.d3dtex;

        if (tex_desc == NULL) {
            u32 pflags = (u32)particle->flags;
            s32 alpha_mode = K22_WGO_ALPHA_MODE_OVERLAY;
            if ((pflags & K22_WGO_PARTICLE_HIGH_ALPHA_BIT) != 0U) {
                alpha_mode = ((pflags & K22_WGO_ENT_FLAG_ALPHA_BIT) != 0U) ?
                             K22_WGO_ALPHA_MODE_BRIGHT :
                             K22_WGO_ALPHA_MODE_BLEND;
            }
            tex_desc = Acknex_BmapDispatch_BmapPreload(particle->bmap, alpha_mode);
            part_bmap->uv_u0 = (f32)(K22_WGO_HALF_D / (f64)tex_desc->width);
            part_bmap->uv_v0 = (f32)(K22_WGO_HALF_D / (f64)tex_desc->height);
            part_bmap->uv_u1 = (f32)(((f64)tex_desc->src_width - K22_WGO_HALF_D) / (f64)tex_desc->width);
            part_bmap->uv_v1 = (f32)(((f64)tex_desc->src_height - K22_WGO_HALF_D) / (f64)tex_desc->height);
        }

        u_min = part_bmap->uv_u0;
        v_min = part_bmap->uv_v0;
        u_max = part_bmap->uv_u1;
        v_max = part_bmap->uv_v1;
        bmap_flags = tex_desc->flags;
    }

    wgo_apply_particle_color_alpha(device, particle, bmap_flags);
    CRenderEngine_Set2DVertexFVFAndResetBuffer();

    while (step_count > 0) {
        if (((u32)particle->flags & K22_WGO_PARTICLE_BEAM_MASK) == 0U ||
            inv_z1 <= (f32)(1.0 / (f64)near_z)) {
            g_ren_state_176 = wgo_write_bits_f32(
                wgo_read_bits_f32(g_ren_state_599) - wgo_read_bits_f32(g_ren_state_598) * inv_z1);

            if (((u32)particle->flags & K22_WGO_PARTICLE_BEAM_STRETCH_BIT) != 0U &&
                (fabsf(delta_x) > quad_size1 || fabsf(delta_y) > quad_size1)) {
                f64 half_width = (f64)(quad_size1 * K22_WGO_HALF_F);
                f32 seg_len = sqrtf(delta_x * delta_x + delta_y * delta_y);
                f32 scale1 = (f32)(half_width / (f64)seg_len);
                f32 perp_x1 = scale1 * delta_y;
                f32 perp_y1 = -(scale1 * delta_x);
                f32 scale2 = (d_size / quad_size1) * scale1;
                f32 perp_x2 = scale2 * delta_y;
                f32 perp_y2 = -(scale2 * delta_x);

                CRenderEngine_Emit2DQuadVertex(screen_x1 - perp_x1, screen_y1 - perp_y1, u_min, v_min);
                CRenderEngine_Emit2DQuadVertex(screen_x1 + perp_x1, screen_y1 + perp_y1, u_min, v_max);
                inv_z1 += d_inv_z;
                screen_x1 += delta_x;
                screen_y1 += delta_y;
                g_ren_state_177 = wgo_write_bits_f32(inv_z1);
                g_ren_state_176 = wgo_write_bits_f32(
                    wgo_read_bits_f32(g_ren_state_599) - wgo_read_bits_f32(g_ren_state_598) * inv_z1);
                CRenderEngine_Emit2DQuadVertex(screen_x1 - perp_x2, screen_y1 - perp_y2, u_max, v_min);
                CRenderEngine_Emit2DQuadVertex(screen_x1 + perp_x2, screen_y1 + perp_y2, u_max, v_max);
                CRenderEngine_DrawDynamicTriangleStrip(4, K22_WGO_VERTEX_STRIDE_2D);
                return;
            }

            if (((u32)particle->flags & K22_WGO_PARTICLE_BEAM_STREAK_BIT) == 0U) {
                CRenderEngine_Emit2DQuadVertex(screen_x1, screen_y1, u_min, v_min);
                CRenderEngine_Emit2DQuadVertex(screen_x1 + quad_size1, screen_y1, u_max, v_min);
                CRenderEngine_Emit2DQuadVertex(screen_x1, screen_y1 + quad_size1, u_min, v_max);
                CRenderEngine_Emit2DQuadVertex(screen_x1 + quad_size1, screen_y1 + quad_size1, u_max, v_max);
                CRenderEngine_DrawDynamicTriangleStrip(4, K22_WGO_VERTEX_STRIDE_2D);
                return;
            }

            CRenderEngine_Emit2DQuadVertex(screen_x1, screen_y1, u_min, v_min);
            CRenderEngine_Emit2DQuadVertex(screen_x1 + quad_size1, screen_y1, u_max, v_min);
            CRenderEngine_Emit2DQuadVertex(screen_x1 + quad_size1, screen_y1 + quad_size1, u_max, v_max);
            g_ren_state_158 += 1U;
            CRenderEngine_EmitDegenerateStripVertex(3);
            CRenderEngine_EmitDegenerateStripVertex(2);
            CRenderEngine_Emit2DQuadVertex(screen_x1, screen_y1 + quad_size1, u_min, v_max);
            CRenderEngine_FlushPrimitiveBatchIfFull();

            screen_x1 += delta_x;
            screen_y1 += delta_y;
            inv_z1 += d_inv_z;
            g_ren_state_177 = wgo_write_bits_f32(inv_z1);
            quad_size1 += d_size;
        }
        step_count -= 1;
    }

    CRenderEngine_FlushDrawPrimitiveUP();
}

f32 CRenderEngine_AppendScreenProjectedVertex(f32 screen_x, f32 screen_y, s32 max_alpha)
{
    K22WgoScreenVertex2D *vertex = (K22WgoScreenVertex2D *)(uintptr_t)g_ren_state_245;
    f32 ray_z = 0.0f;
    f32 fade_delta = 0.0f;

    vertex->x = screen_x;
    vertex->y = screen_y;
    vertex->z = wgo_read_bits_f32(g_ren_state_176);
    ray_z = CRenderEngine_ScreenToWorldPoint(&vertex->u0, &vertex->v0, screen_x, screen_y);
    vertex->rhw = 1.0f;
    vertex->specular = 0U;

    fade_delta = ray_z - wgo_read_bits_f32(g_ren_state_235);
    if (*g_ack_sky_blend != 0 && (f64)fade_delta <= 1.0) {
        f32 alpha_scaled = (f32)max_alpha * fade_delta;
        if (alpha_scaled < 0.0f) {
            alpha_scaled = 0.0f;
        }
        vertex->diffuse = ((u32)(s32)alpha_scaled << K22_WGO_ALPHA_SHIFT) | g_ren_state_159;
    } else {
        vertex->diffuse = g_ren_state_174;
    }

    g_ren_state_245 = (u32)(uintptr_t)(vertex + 1);
    return ray_z;
}

void CRenderEngine_RenderWorldBspSurfaces(void)
{
    const K22WgoBspWorldData *world_data = NULL;

    g_bsp_state_43 = g_bsp_state_13;
    g_ren_state_482 = (u32)g_level_render_ready;
    g_ren_state_469 = g_bsp_state_17;
    g_ren_state_470 = g_bsp_state_18;
    g_ren_state_471 = g_bsp_state_19;
    g_bsp_state_41 = 0U;
    g_ren_state_481 = 0U;
    g_ren_state_475 = g_ren_state_458;
    g_ren_state_476 = g_ren_state_459;
    g_ren_state_477 = g_ren_state_460;
    CRenderEngine_SyncPortalViewPosition();

    world_data = (const K22WgoBspWorldData *)(uintptr_t)g_bsp_state_14;
    g_ren_state_478 = world_data->world_flags;

    if (*g_ack_d3d_nobsp == 0 && world_data->root_node != NULL) {
        CRenderEngine_TraverseAndRenderBspTreeNodes(world_data->root_node, K22_WGO_BSP_FRUSTUM_ALL_MASK);
    } else {
        const K22WgoBspAssetDesc *asset = (const K22WgoBspAssetDesc *)(uintptr_t)g_ren_state_482;
        K22ParticleBspData *bsp_data = asset->bsp_data;
        s32 surface_count = bsp_data->num_surfaces;
        K22ParticleBspSurface *surface = bsp_data->surfaces;
        s32 index = 0;

        for (index = 0; index < surface_count; index += 1) {
            Acknex_RenderBspSurfacePolygon(&surface[index]);
        }
    }

    if (g_tex_filter_flags != 0U) {
        CRenderEngine_SetupDecalDepthBiasAndLighting();
    }
}

void CRenderEngine_TransformAndRenderTerrainOrMesh(void)
{
    const K22WgoModelSourceVert *src_verts = (const K22WgoModelSourceVert *)(uintptr_t)g_ren_state_330;
    K22WgoProjectedVertex *dst_verts = (K22WgoProjectedVertex *)(uintptr_t)g_ren_state_270;
    const K22WgoModelMetrics *metrics = (const K22WgoModelMetrics *)(uintptr_t)g_ren_state_299;
    const K22WgoModelMetrics *terrain_metrics = (const K22WgoModelMetrics *)(uintptr_t)g_ren_state_332;
    const K22WgoEntity *entity = (const K22WgoEntity *)(uintptr_t)g_bsp_state_43;
    s32 vert_count = metrics->num_verts;
    f32 scale_x = entity->scale_f.x;
    f32 pos_x = entity->pos_f.x;
    f32 scale_y = entity->scale_f.y;
    f32 pos_y = entity->pos_f.y;
    f32 scale_z = entity->scale_f.z;
    f32 pos_z = entity->pos_f.z;
    f32 lod_margin = 0.0f;
    s32 vert_idx = 0;

    CRenderEngine_ComputeDepthScaleCoefficients(0.0f);

    {
        f32 span_x = (scale_x * src_verts[vert_count - 1].pos.x + pos_x) - (scale_x * src_verts[0].pos.x + pos_x);
        f32 span_y = (scale_y * src_verts[vert_count - 1].pos.y + pos_y) - (scale_y * src_verts[0].pos.y + pos_y);
        f64 step_x = fabs((f64)(span_x / (f32)(terrain_metrics->terrain_verts_x - 1)));
        f64 step_y = fabs((f64)(span_y / (f32)(terrain_metrics->terrain_verts_y - 1)));
        lod_margin = ((f32)step_x + (f32)step_y) * K22_WGO_TERRAIN_LOD_MARGIN_MULT_F;
    }

    for (vert_idx = 0; vert_idx < vert_count; vert_idx += 1) {
        const K22WgoModelSourceVert *src = &src_verts[vert_idx];
        K22WgoProjectedVertex *dst = &dst_verts[vert_idx];
        f32 view_z = wgo_read_bits_f32(g_ren_state_282) * src->pos.x +
                     wgo_read_bits_f32(g_ren_state_283) * src->pos.y +
                     wgo_read_bits_f32(g_ren_state_284) * src->pos.z +
                     wgo_read_bits_f32(g_ren_state_285);
        f32 inv_w = K22_WGO_TERRAIN_DEFAULT_INV_W_F;
        u32 flags = 0U;
        s32 skip_project = 0;

        dst->clip_flags = 0U;

        if (view_z >= 1.0f) {
            if (view_z <= wgo_read_bits_f32(g_ren_state_474)) {
                if (view_z > wgo_read_bits_f32(g_ren_state_480)) {
                    flags = K22_WGO_PROJ_FLAG_LIGHT_FAR_BIT;
                }
            } else {
                flags = K22_WGO_PROJ_FLAG_BEHIND_NEAR_BIT;
                if (view_z > wgo_read_bits_f32(g_ren_state_474) + lod_margin) {
                    dst->clip_flags = flags;
                    skip_project = 1;
                }
            }
            if (skip_project == 0) {
                inv_w = 1.0f / view_z;
            }
        } else {
            flags = K22_WGO_PROJ_FLAG_BEHIND_NEAR_BIT;
            if (view_z < -lod_margin) {
                flags = K22_WGO_PROJ_FLAG_CULLED_FAR_BIT;
                skip_project = 1;
            } else if (view_z > K22_WGO_TERRAIN_MIN_W_F) {
                inv_w = 1.0f / view_z;
            } else if (view_z < K22_WGO_TERRAIN_NEG_MIN_W_F) {
                inv_w = -1.0f / view_z;
            }
            dst->clip_flags = flags;
        }

        if (skip_project == 0) {
            f32 view_x = wgo_read_bits_f32(g_ren_state_274) * src->pos.x +
                         wgo_read_bits_f32(g_ren_state_275) * src->pos.y +
                         wgo_read_bits_f32(g_ren_state_276) * src->pos.z +
                         wgo_read_bits_f32(g_ren_state_277);
            f32 view_y = wgo_read_bits_f32(g_ren_state_278) * src->pos.x +
                         wgo_read_bits_f32(g_ren_state_279) * src->pos.y +
                         wgo_read_bits_f32(g_ren_state_280) * src->pos.z +
                         wgo_read_bits_f32(g_ren_state_281);

            dst->clip_flags = flags;
            dst->inv_w = inv_w;
            dst->z = wgo_read_bits_f32(g_ren_state_599) - wgo_read_bits_f32(g_ren_state_598) * inv_w;
            dst->x = view_x * inv_w + wgo_read_bits_f32(g_ren_state_561);
            dst->y = view_y * inv_w + wgo_read_bits_f32(g_ren_state_562);

            if (g_ren_state_152 != 0U || (entity->render_flags & K22_WGO_ENT_FLAG_DYNAMIC_LIGHT_BIT) != 0U) {
                K22Vec3f world_pt;
                world_pt.x = scale_x * src->pos.x + pos_x;
                world_pt.y = scale_y * src->pos.y + pos_y;
                world_pt.z = scale_z * src->pos.z + pos_z;
                CRenderEngine_AccumulateDynamicPointLightsAtPos(&world_pt.x, 0U);
            }

            CRenderEngine_CalculateVertexDiffuseAndSpecular(dst, (const K22Vec3f *)&src->pos);
            dst->clip_flags |= wgo_compute_guard_outcode(dst->x, dst->y);
        } else {
            dst->clip_flags = flags;
        }
    }

    CRenderEngine_RenderSoftwareLitModelMesh(0);
    if (*g_ack_d3d_lines != 0) {
        CRenderEngine_RenderSoftwareLitModelMesh(1);
    }
}

void CRenderEngine_RenderProjectedMeshTriangles(void)
{
    K22WgoD3dDevice9 *device = (K22WgoD3dDevice9 *)(void *)g_pD3DDevice;
    K22WgoEntity *entity = NULL;
    MaterialsShadersCoreK22D3dTexDesc *tex_desc = NULL;
    const K22WgoModelTri *tris = NULL;
    const K22WgoProjectedVertex *proj_verts = NULL;
    s32 tri_count = 0;
    f32 area_threshold = 0.0f;
    s32 tri_idx = 0;

    CRenderEngine_SetupAlphaBlendRenderState();
    tex_desc = Acknex_BmapDispatch_BmapPreload((AcknexTypesBMAP *)(uintptr_t)g_ren_state_26, 0);
    g_ren_state_160 = (u32)(uintptr_t)tex_desc;
    entity = (K22WgoEntity *)(uintptr_t)g_bsp_state_43;

    wgo_setup_entity_alpha_tex(entity, tex_desc);
    tex_desc = (MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_160;

    if (g_ren_state_251 != (u32)(uintptr_t)tex_desc) {
        g_ren_state_251 = (u32)(uintptr_t)tex_desc;
        g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 0U, tex_desc->d3d_tex);
    }

    g_ren_state_163 = wgo_write_bits_f32(1.0f / (f32)tex_desc->width);
    g_ren_state_164 = wgo_write_bits_f32(1.0f / (f32)tex_desc->height);

    if ((entity->render_flags & K22_WGO_ENT_FLAG_OVERLAY_BIT) == 0U) {
        wgo_set_render_state_cached(device, &g_ren_state_205, K22_WGO_D3DRS_ALPHATESTENABLE, 0U);
    } else {
        if ((tex_desc->flags & K22_WGO_TEX_DESC_UPLOADED_BIT) == 0U) {
            CRenderEngine_EnsureBmapD3DTextureAndAlpha(tex_desc, K22_WGO_ALPHA_MODE_OVERLAY);
        }
        wgo_set_render_state_cached(device, &g_ren_state_205, K22_WGO_D3DRS_ALPHATESTENABLE, 1U);
    }

    tris = (const K22WgoModelTri *)(uintptr_t)g_ren_state_302;
    proj_verts = (const K22WgoProjectedVertex *)(uintptr_t)g_ren_state_303;
    tri_count = (s32)g_ren_state_300;
    CRenderEngine_ComputeNormalizedTextureUVOffsets();
    area_threshold = ((f32)*g_ack_clip_size / K22_WGO_FIXED_UNIT_F) * K22_WGO_CLIP_AREA_SCALE_F;

    g_ren_state_173 = CRenderEngine_UpdateViewFogState();
    entity = (K22WgoEntity *)(uintptr_t)g_bsp_state_43;
    CRenderEngine_ApplySamplerFilterState(((entity->render_flags & K22_WGO_ENT_FLAG_NOFILTER_BIT) == 0U) ? 1U : 0U);
    g_ren_state_174 = CRenderEngine_SetupEntityBlendStatesAndAlpha();

    entity = (K22WgoEntity *)(uintptr_t)g_bsp_state_43;
    if ((entity->base.flags2 & (s32)K22_WGO_ENT_FLAG_SKIN_ALPHA_BIT) != 0) {
        CRenderEngine_SetBlendAndDepthStates(g_ren_state_203, K22_WGO_BLEND_MODE_ALPHA_OR_DEPTH);
        entity = (K22WgoEntity *)(uintptr_t)g_bsp_state_43;
    }

    if ((entity->render_flags & K22_WGO_ENT_FLAG_SPECULAR_BIT) != 0U) {
        if (*((const u32 *)(uintptr_t)g_ack_d3d_transform) == 0U) {
            wgo_set_render_state_cached(device, &g_ren_state_202, K22_WGO_D3DRS_SPECULARENABLE, 1U);
        }
    } else if (*((const u32 *)(uintptr_t)g_ack_d3d_transform) == 0U) {
        wgo_set_render_state_cached(device, &g_ren_state_202, K22_WGO_D3DRS_SPECULARENABLE, 0U);
    }

    device->lpVtbl->SetFVF(device, K22_WGO_FVF_2D_SCREEN_TEX2);
    g_ren_state_245 = g_ren_state_249;
    g_ren_state_158 = 0U;

    {
        f32 uv_off_u = wgo_read_bits_f32(g_ren_state_178);
        f32 uv_off_v = wgo_read_bits_f32(g_ren_state_179);

        for (tri_idx = 0; tri_idx < tri_count; tri_idx += 1) {
            const K22WgoModelTri *tri = &tris[tri_idx];
            const K22WgoProjectedVertex *vert0 = &proj_verts[tri->vert_indices[0]];
            const K22WgoProjectedVertex *vert1 = &proj_verts[tri->vert_indices[1]];
            const K22WgoProjectedVertex *vert2 = &proj_verts[tri->vert_indices[2]];

            if ((vert0->clip_flags & vert1->clip_flags & vert2->clip_flags & K22_WGO_PROJ_FLAG_CLIP_MASK) == 0U) {
                f32 signed_area = (vert0->y - vert1->y) * (vert0->x - vert2->x) -
                                  (vert0->x - vert1->x) * (vert0->y - vert2->y);
                s32 passes_cull = (g_ren_state_12 == 0U) ?
                                  (signed_area >= area_threshold) :
                                  (signed_area <= area_threshold);

                if (passes_cull != 0) {
                    *g_ack_num_visentpolys += K22_WGO_VIS_COUNTER_STEP;
                    *g_ack_num_vistriangles += K22_WGO_VIS_COUNTER_STEP;

                    if (g_ren_state_330 == 0U && g_view_cursor_hover_active != 0) {
                        const K22WgoEntity *pick_ent = (const K22WgoEntity *)(uintptr_t)g_bsp_state_43;
                        if ((pick_ent->base.flags2 & (s32)K22_WGO_ENT_FLAG_PICK_HIDE_BIT) == 0) {
                            K22Vec3f pick_tri[3];
                            pick_tri[0].x = vert0->x;
                            pick_tri[0].y = vert0->y;
                            pick_tri[1].x = vert1->x;
                            pick_tri[1].y = vert1->y;
                            pick_tri[2].x = vert2->x;
                            pick_tri[2].y = vert2->y;
                            if (CRenderEngine_IsPolygonConvex2D(&pick_tri[0].y, sizeof(K22Vec3f), 3) != 0U) {
                                pick_tri[0].z = (f32)(1.0 / (f64)vert0->inv_w);
                                pick_tri[1].z = (f32)(1.0 / (f64)vert1->inv_w);
                                pick_tri[2].z = (f32)(1.0 / (f64)vert2->inv_w);
                                CCollisionBsp_UpdateBspPickHit(pick_tri);
                            }
                        }
                    }

                    CRenderEngine_AppendTexturedVertex(
                        vert0->x, vert0->y, vert0->inv_w, vert0->z,
                        uv_off_u + tri->u[0], uv_off_v + tri->v[0],
                        vert0->color, vert0->pad_0x0C);
                    CRenderEngine_AppendTexturedVertex(
                        vert1->x, vert1->y, vert1->inv_w, vert1->z,
                        uv_off_u + tri->u[1], uv_off_v + tri->v[1],
                        vert1->color, vert1->pad_0x0C);
                    CRenderEngine_AppendTexturedVertex(
                        vert2->x, vert2->y, vert2->inv_w, vert2->z,
                        uv_off_u + tri->u[2], uv_off_v + tri->v[2],
                        vert2->color, vert2->pad_0x0C);
                    CRenderEngine_FlushPrimitiveBatchIfFull();
                }
            }
        }
    }

    if (g_ren_state_158 != 0U) {
        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_WGO_D3DPT_TRIANGLELIST,
            g_ren_state_158,
            (const void *)(uintptr_t)g_ren_state_249,
            K22_WGO_VERTEX_STRIDE_2D);
    }
}

void CRenderEngine_RenderHardwareIndexedModelMesh(void)
{
    K22WgoD3dDevice9 *device = (K22WgoD3dDevice9 *)(void *)g_pD3DDevice;
    K22WgoD3dxMesh *mesh = (K22WgoD3dxMesh *)(uintptr_t)g_ren_state_30;
    K22WgoEntity *entity = NULL;
    const u8 *model_bytes = NULL;

    *g_ack_num_visentpolys += (s32)(g_ren_state_300 << K22_WGO_FIXED_SHIFT) >> 1;
    *g_ack_num_vistriangles += (s32)(g_ren_state_300 << K22_WGO_FIXED_SHIFT) >> 1;

    CRenderEngine_SetupAlphaBlendRenderState();
    device->lpVtbl->SetRenderState(
        device,
        K22_WGO_D3DRS_CULLMODE,
        (g_ren_state_12 != 0U) ? K22_WGO_D3DCULL_CCW : K22_WGO_D3DCULL_CW);

    entity = (K22WgoEntity *)(uintptr_t)g_bsp_state_43;
    model_bytes = (const u8 *)(uintptr_t)g_ren_state_482;
    if ((model_bytes[0x20] & K22_WGO_MODEL_DATA_HW_VTX_BIT) != 0U) {
        CRenderEngine_SetupHardwareMeshMaterialStates((void *)(uintptr_t)g_ren_state_26, entity->render_flags);
    } else {
        CRenderEngine_SetupHardwareMeshMaterialStates((void *)(uintptr_t)g_ren_state_26, entity->render_flags);
        if ((entity->base.flags2 & (s32)K22_WGO_ENT_FLAG_SKIN_ALPHA_BIT) != 0) {
            CRenderEngine_SetBlendAndDepthStates(g_ren_state_203, K22_WGO_BLEND_MODE_ALPHA_OR_DEPTH);
        }
    }

    if (g_ren_state_301 != 0U) {
        MaterialsShadersCoreK22D3dTexDesc *detail_tex = Acknex_BmapDispatch_BmapPreload((AcknexTypesBMAP *)(uintptr_t)g_ren_state_301, 0);
        wgo_set_tss_cached(device, &g_ren_state_213, 1U, K22_WGO_D3DTSS_COLOROP, K22_WGO_D3DTOP_ADDSIGNED);
        wgo_set_tss_cached(device, &g_ren_state_215, 1U, K22_WGO_D3DTSS_ALPHAOP, K22_WGO_D3DTOP_DISABLE);
        if (g_ren_state_252 != (u32)(uintptr_t)detail_tex) {
            g_ren_state_252 = (u32)(uintptr_t)detail_tex;
            g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 1U, detail_tex->d3d_tex);
        }
    } else {
        CRenderEngine_ResetTextureStage(1);
    }

    CCollisionBsp_TestPickRayIndexedMesh(mesh);

    if (g_pActiveEffect != NULL) {
        s32 bind_status = CRenderEngine_BindD3DXEffectSkinsAndConstants(NULL, 0);
        if (bind_status >= 0) {
            K22WgoD3dxEffect *effect = (K22WgoD3dxEffect *)(void *)g_pActiveEffect;
            void *vertex_buf = NULL;
            void *index_buf = NULL;
            u32 fvf = 0U;
            u32 stride = 0U;
            u32 pass_idx = 0U;

            if (bind_status == 1) {
                return;
            }

            mesh->lpVtbl->GetVertexBuffer(mesh, &vertex_buf);
            mesh->lpVtbl->GetIndexBuffer(mesh, &index_buf);
            fvf = mesh->lpVtbl->GetFVF(mesh);
            device->lpVtbl->SetFVF(device, fvf);
            stride = mw_proc_00483a1f(fvf);
            device->lpVtbl->SetStreamSource(device, 0U, vertex_buf, 0U, stride);
            device->lpVtbl->SetIndices(device, index_buf);

            g_ren_state_68 = (u32)effect->lpVtbl->Begin(effect, &g_ren_state_218, 0U);
            for (pass_idx = 0U; pass_idx < g_ren_state_218; pass_idx += 1U) {
                u32 num_faces = 0U;
                u32 num_verts = 0U;
                effect->lpVtbl->BeginPass(effect, pass_idx);
                num_faces = mesh->lpVtbl->GetNumFaces(mesh);
                num_verts = mesh->lpVtbl->GetNumVertices(mesh);
                g_ren_state_68 = (u32)device->lpVtbl->DrawIndexedPrimitive(
                    device,
                    K22_WGO_D3DPT_TRIANGLELIST,
                    0,
                    0U,
                    num_verts,
                    0U,
                    num_faces);
                effect->lpVtbl->EndPass(effect);
            }
            effect->lpVtbl->End(effect);

            ((K22WgoD3dResource *)index_buf)->lpVtbl->Release((K22WgoD3dResource *)index_buf);
            ((K22WgoD3dResource *)vertex_buf)->lpVtbl->Release((K22WgoD3dResource *)vertex_buf);
            return;
        }
    }

    g_ren_state_68 = (u32)mesh->lpVtbl->DrawSubset(mesh, 0U);
}

void CRenderEngine_RenderHardwareSpriteQuad(void)
{
    K22WgoD3dDevice9 *device = (K22WgoD3dDevice9 *)(void *)g_pD3DDevice;
    K22WgoEntity *entity = (K22WgoEntity *)(uintptr_t)g_bsp_state_43;
    const MaterialsShadersCoreK22D3dTexDesc *tex_desc = NULL;
    const K22WgoSpriteSrcVertex *src_verts = NULL;
    K22WgoSpriteHwVertex *dst_verts = NULL;
    f32 inv_w = 0.0f;
    f32 inv_h = 0.0f;
    f32 uv_off_u = 0.0f;
    f32 uv_off_v = 0.0f;
    s32 corner_idx = 0;

    *g_ack_num_visentpolys += K22_WGO_VIS_COUNTER_STEP;
    *g_ack_num_vistriangles += K22_WGO_VIS_COUNTER_DOUBLE_STEP;

    CRenderEngine_SetupTransparentRenderState();

    if (entity->base.intern1[0] == 0 && entity->base.intern1[1] == 0) {
        if (g_ren_state_9 != 0U) {
            g_ren_state_9 = 0U;
            device->lpVtbl->SetSamplerState(device, 0U, K22_WGO_D3DSAMP_ADDRESSU, K22_WGO_D3DTADDRESS_CLAMP);
            device->lpVtbl->SetSamplerState(device, 0U, K22_WGO_D3DSAMP_ADDRESSV, K22_WGO_D3DTADDRESS_CLAMP);
        }
        g_ren_state_178 = 0U;
        g_ren_state_179 = 0U;
    } else {
        if (g_ren_state_9 != 1U) {
            g_ren_state_9 = 1U;
            device->lpVtbl->SetSamplerState(device, 0U, K22_WGO_D3DSAMP_ADDRESSU, K22_WGO_D3DTADDRESS_WRAP);
            device->lpVtbl->SetSamplerState(device, 0U, K22_WGO_D3DSAMP_ADDRESSV, K22_WGO_D3DTADDRESS_WRAP);
        }
        CRenderEngine_CalculateMaterialTextureUVOffsets();
    }

    CRenderEngine_SetupHardwareMeshMaterialStates(
        (void *)(uintptr_t)g_ren_state_318,
        entity->render_flags | K22_WGO_ENT_FLAG_OVERLAY_BIT);

    if ((entity->base.flags2 & (s32)K22_WGO_ENT_FLAG_SPRITE_BLEND_BIT) != 0) {
        CRenderEngine_SetBlendAndDepthStates(g_ren_state_203, K22_WGO_BLEND_MODE_ALPHA_OR_DEPTH);
    }

    tex_desc = (const MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_160;
    inv_w = 1.0f / (f32)tex_desc->width;
    inv_h = 1.0f / (f32)tex_desc->height;
    g_ren_state_163 = wgo_write_bits_f32(inv_w);
    g_ren_state_164 = wgo_write_bits_f32(inv_h);

    device->lpVtbl->SetFVF(device, K22_WGO_FVF_SPRITE_3D);
    g_ren_state_158 = 0U;

    src_verts = (const K22WgoSpriteSrcVertex *)(uintptr_t)g_ren_state_317;
    dst_verts = (K22WgoSpriteHwVertex *)(uintptr_t)g_ren_state_249;
    uv_off_u = wgo_read_bits_f32(g_ren_state_178);
    uv_off_v = wgo_read_bits_f32(g_ren_state_179);

    for (corner_idx = 0; corner_idx < 4; corner_idx += 1) {
        dst_verts[corner_idx].x = src_verts[corner_idx].x;
        dst_verts[corner_idx].y = src_verts[corner_idx].z;
        dst_verts[corner_idx].z = src_verts[corner_idx].y;
        dst_verts[corner_idx].nx = 1.0f;
        dst_verts[corner_idx].ny = 0.0f;
        dst_verts[corner_idx].nz = 0.0f;
        dst_verts[corner_idx].u0 = (uv_off_u + src_verts[corner_idx].u) * inv_w;
        dst_verts[corner_idx].v0 = (uv_off_v + src_verts[corner_idx].v) * inv_h;
    }
    g_ren_state_237 = (u32)(uintptr_t)(dst_verts + 4);

    CCollisionBsp_TestPickRayPolygonFan(dst_verts, 2U);

    if (g_pActiveEffect != NULL) {
        void *preloaded = Acknex_BmapDispatch_BmapPreload((AcknexTypesBMAP *)(uintptr_t)g_ren_state_318, 0);
        s32 bind_status = CRenderEngine_BindD3DXEffectSkinsAndConstants(preloaded, 0);
        if (bind_status >= 0) {
            const K22ShaderMaterial *material = (const K22ShaderMaterial *)(uintptr_t)g_ren_state_31;
            K22WgoD3dxEffect *effect = (K22WgoD3dxEffect *)(void *)g_pActiveEffect;
            f32 scale_1 = material->scale_pair[0];
            f32 scale_2 = material->scale_pair[1];
            u32 pass_idx = 0U;

            if (bind_status == 1) {
                return;
            }

            for (corner_idx = 0; corner_idx < 4; corner_idx += 1) {
                dst_verts[corner_idx].u1 = scale_2 * dst_verts[corner_idx].u0;
                dst_verts[corner_idx].v1 = scale_2 * dst_verts[corner_idx].v0;
                dst_verts[corner_idx].u0 *= scale_1;
                dst_verts[corner_idx].v0 *= scale_1;
            }

            g_ren_state_68 = (u32)effect->lpVtbl->Begin(effect, &g_ren_state_218, 0U);
            for (pass_idx = 0U; pass_idx < g_ren_state_218; pass_idx += 1U) {
                effect->lpVtbl->BeginPass(effect, pass_idx);
                g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
                    device,
                    K22_WGO_D3DPT_TRIANGLEFAN,
                    2U,
                    (const void *)(uintptr_t)g_ren_state_249,
                    K22_WGO_VERTEX_STRIDE_SPRITE);
                effect->lpVtbl->EndPass(effect);
            }
            effect->lpVtbl->End(effect);
            return;
        }
    }

    g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
        device,
        K22_WGO_D3DPT_TRIANGLEFAN,
        2U,
        (const void *)(uintptr_t)g_ren_state_249,
        K22_WGO_VERTEX_STRIDE_SPRITE);
}

void CRenderEngine_RenderModelMeshWithTransform(
    s32 frame_idx,
    f32 pan,
    f32 tilt,
    f32 roll,
    f32 offset_x,
    f32 offset_y,
    f32 offset_z)
{
    K22WgoEntity *entity = (K22WgoEntity *)(uintptr_t)g_bsp_state_43;
    const K22WgoBspAssetDesc *asset = (const K22WgoBspAssetDesc *)entity->asset;
    s32 max_frame = asset->frame_count - 1;
    s32 clamped_frame = (frame_idx < max_frame) ? frame_idx : max_frame;

    entity->render_flags |= K22_WGO_ENT_FLAG_TRANSFORM_MASK;
    entity->frame = (s16)clamped_frame;
    entity->pan_f = pan;
    entity->tilt_f = tilt;
    entity->roll_f = roll;

    g_ren_state_469 = wgo_write_bits_f32(wgo_read_bits_f32(g_ren_state_458) + offset_x);
    g_ren_state_470 = wgo_write_bits_f32(wgo_read_bits_f32(g_ren_state_459) + offset_y);
    g_ren_state_471 = wgo_write_bits_f32(
        entity->scale_f.y * entity->pos_f.z + wgo_read_bits_f32(g_ren_state_460) + offset_z);

    CRenderEngine_OrientClipAndRenderSpriteEntity();
}

void K22_FASTCALL CRenderEngine_TraverseAndRenderBspTreeNodes(void *bsp_node, u32 frustum_mask)
{
    K22WgoBspNode *node = (K22WgoBspNode *)bsp_node;
    const K22WgoFrustumPlaneEntry *planes = (const K22WgoFrustumPlaneEntry *)(const void *)&g_ren_state_405;
    const K22WgoFrustumAabbCorners *const *corner_ptrs = (const K22WgoFrustumAabbCorners *const *)(const void *)&g_ren_state_465;

    while (node->contents != K22_WGO_BSP_CONTENTS_SOLID && node->visframe == g_ren_state_18) {
        if (frustum_mask != 0U) {
            u32 plane_idx = 0U;
            for (plane_idx = 0U; plane_idx < K22_WGO_BSP_FRUSTUM_PLANE_COUNT; plane_idx += 1U) {
                u32 mask_bit = 1U << plane_idx;
                if ((frustum_mask & mask_bit) != 0U) {
                    const K22WgoFrustumAabbCorners *corners = corner_ptrs[plane_idx];
                    const K22WgoFrustumPlaneEntry *plane = &planes[plane_idx];
                    f64 dot_min = (f64)(node->bounds[corners->idx[0]] * plane->normal.x +
                                        node->bounds[corners->idx[1]] * plane->normal.y +
                                        node->bounds[corners->idx[2]] * plane->normal.z);

                    if (dot_min != 0.0) {
                        if ((f64)plane->dist >= dot_min) {
                            return;
                        }
                        {
                            f64 dot_max = (f64)((node->bounds[corners->idx[3]] * plane->normal.x +
                                                 node->bounds[corners->idx[4]] * plane->normal.y +
                                                 node->bounds[corners->idx[5]] * plane->normal.z) -
                                                plane->dist);
                            if (dot_max >= 0.0) {
                                frustum_mask &= ~mask_bit;
                            }
                        }
                    }
                }
            }
        }

        if (node->contents < 0) {
            s32 surf_count = node->node_data.leaf.num_mark_surfaces;
            K22WgoBspSurface **surfaces = node->node_data.leaf.first_mark_surface;
            s32 idx = 0;

            for (idx = 0; idx < surf_count; idx += 1) {
                K22WgoBspSurface *surf = surfaces[idx];
                if (surf->visframe != g_ren_state_17) {
                    Acknex_RenderBspSurfacePolygon((K22ParticleBspSurface *)surf);
                    surf->visframe = g_ren_state_17;
                }
            }
            node->node_data.leaf.cluster_order = g_ren_state_456;
            g_ren_state_456 += 1U;
            return;
        }

        {
            const K22WgoBspPlane *split = node->node_data.branch.plane;
            f32 eye_dot = 0.0f;
            s32 near_side = 0;

            if (split->type < K22_WGO_BSP_PLANE_AXIAL_MAX) {
                const u32 *eye_slots = &g_ren_state_475;
                eye_dot = wgo_read_bits_f32(eye_slots[split->type]);
            } else {
                eye_dot = wgo_read_bits_f32(g_ren_state_477) * split->normal.z +
                          wgo_read_bits_f32(g_ren_state_476) * split->normal.y +
                          wgo_read_bits_f32(g_ren_state_475) * split->normal.x;
            }

            near_side = ((eye_dot - split->dist) < 0.0f) ? 1 : 0;
            CRenderEngine_TraverseAndRenderBspTreeNodes(node->node_data.branch.children[near_side], frustum_mask);
            {
                K22WgoBspNode *far_child = node->node_data.branch.children[near_side ^ 1];
                node = far_child;
            }
        }
    }
}

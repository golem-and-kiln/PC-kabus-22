/* Implements special/sky/portal BSP surface rendering, curved sky dome tessellation, cloud layers, and sky layer dispatch. */
#include "render/sky_fog_ext.h"

#include <string.h>

static f32 read_state_f32(const void *slot)
{
    f32 value = 0.0f;
    memcpy(&value, slot, sizeof(value));
    return value;
}

static void write_state_f32(void *slot, f32 value)
{
    memcpy(slot, &value, sizeof(value));
}

static void update_portal_bounds_from_face(K22SkyExtView *view, const K22SkyExtBspFace *face, const K22SkyExtBspVert *verts, s32 vert_count)
{
    const K22Vec3f *entity_pos = (const K22Vec3f *)(const void *)&g_ren_state_469;
    s32 index;

    if (view->portal_axis == 0U) {
        f32 plane_px = entity_pos->x + verts[0].pos.x;
        f32 plane_py = entity_pos->y + verts[0].pos.y;
        f32 plane_pz = entity_pos->z + verts[0].pos.z;
        f32 plane_nx = face->plane->normal.x;
        f32 plane_ny = face->plane->normal.y;
        f32 plane_nz = face->plane->normal.z;

        g_portal_clip_plane[0] = plane_px;
        write_state_f32(&g_ren_state_572, plane_py);
        write_state_f32(&g_ren_state_573, plane_pz);
        write_state_f32(&g_ren_state_574, plane_nx);
        write_state_f32(&g_ren_state_575, plane_ny);
        write_state_f32(&g_ren_state_576, plane_nz);
        write_state_f32(&g_ren_state_577, plane_nx * plane_px + plane_ny * plane_py + plane_nz * plane_pz);

        if (plane_nx > K22_SKY_PORTAL_AXIS_THRESH) {
            view->portal_axis = 2U;
            view->portal_dist = plane_px;
        } else if (plane_nx < -K22_SKY_PORTAL_AXIS_THRESH) {
            view->portal_axis = 1U;
            view->portal_dist = plane_px;
        } else if (plane_ny > K22_SKY_PORTAL_AXIS_THRESH) {
            view->portal_axis = 4U;
            view->portal_dist = plane_py;
        } else if (plane_ny < -K22_SKY_PORTAL_AXIS_THRESH) {
            view->portal_axis = 3U;
            view->portal_dist = plane_py;
        } else if (plane_nz > K22_SKY_PORTAL_AXIS_THRESH) {
            view->portal_axis = 6U;
            view->portal_dist = plane_pz;
        } else if (plane_nz < -K22_SKY_PORTAL_AXIS_THRESH) {
            view->portal_axis = 5U;
            view->portal_dist = plane_pz;
        }
    }

    for (index = 0; index < vert_count; index++) {
        if (verts[index].sx < (f32)view->portal_left) {
            view->portal_left = (s32)verts[index].sx;
        }
        if ((f32)view->portal_right < verts[index].sx) {
            view->portal_right = (s32)verts[index].sx;
        }
        if (verts[index].sy < (f32)view->portal_top) {
            view->portal_top = (s32)verts[index].sy;
        }
        if ((f32)view->portal_bottom < verts[index].sy) {
            view->portal_bottom = (s32)verts[index].sy;
        }
    }
}

static void update_turb_water_texture(K22SkyExtTexAsset *tex_asset, K22SkyExtTexDesc *tex_desc, s32 mip_level)
{
    u32 mask_w = (u32)(tex_asset->width - 1);
    u32 mask_h = (u32)(tex_asset->height - 1);
    u32 log2_w = (u32)CMath_CalcLog2(tex_asset->width);
    f64 width_d = (f64)tex_asset->width;
    s32 phase_base = (s32)(((f64)(*g_ack_turb_speed) / ACKNEX_FIXED_SCALE_F) * width_d * g_sim_clock_seconds);
    u32 phase_u = (u32)phase_base & mask_w;
    f32 turb_amp = ((f32)(*g_ack_turb_range) / ACKNEX_FIXED_SCALE_F) * (f32)tex_asset->width * 0.05f;
    f32 phase_step = (f32)(K22_SKY_TURB_TWO_PI / (f64)mask_w);
    s32 *trig_lut = (s32 *)(void *)&g_render_trig_lut;
    u16 *dst_pixels;
    s32 index_x;
    s32 index_y;

    tex_asset->turb_frame_stamp = g_ren_state_17;

    for (index_x = 0; index_x < tex_asset->width; index_x++) {
        f32 angle = (f32)(phase_u + (u32)index_x) * phase_step;

        trig_lut[index_x] = (s32)((CMath_MathCos(angle) + 1.0f) * turb_amp);
    }

    dst_pixels = (u16 *)CRenderEngine_LockTextureLevel(tex_desc, 0U);
    if (dst_pixels != NULL && tex_asset->bytes_per_pixel == 2) {
        const u8 *src_bytes = (const u8 *)tex_asset + tex_asset->mip_offsets[mip_level];
        const u16 *src_pixels = (const u16 *)(const void *)src_bytes;

        for (index_x = 0; index_x < tex_asset->width; index_x++) {
            s32 lut_y = trig_lut[index_x];

            for (index_y = 0; index_y < tex_asset->height; index_y++) {
                u32 sample_x = ((u32)trig_lut[index_y] + (u32)index_x) & mask_w;
                u32 sample_y = ((u32)lut_y + (u32)index_y) & mask_h;

                *dst_pixels = src_pixels[sample_x + (sample_y << (log2_w & K22_SKY_SHIFT_MASK_5BIT))];
                dst_pixels++;
            }
        }
    }
    CRenderEngine_ResetRenderTargetSurface(tex_desc);
}

static void setup_tss_stage_cached(K22SkyExtD3dDevice9 *device, s32 stage, u32 *cache_slot, u32 tss_type, u32 value)
{
    if (*cache_slot != value) {
        *cache_slot = value;
        device->lpVtbl->SetTextureStageState(device, (u32)stage, tss_type, value);
    }
}

static void setup_blend_alpha_z_states(
    K22SkyExtD3dDevice9 *device,
    u32 face_alpha,
    u32 texinfo_flags,
    s32 alpha_test_enabled)
{
    if (face_alpha < 255U) {
        if (g_ren_state_205 != 0) {
            g_ren_state_205 = 0;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHATESTENABLE, 0U);
        }
        setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);

        if (g_ren_state_214 != (s32)K22_D3DTOP_MODULATE) {
            u32 alpha_op = K22_D3DTOP_SELECTARG2;

            g_ren_state_214 = (s32)K22_D3DTOP_MODULATE;
            if (g_ren_state_7 < 0) {
                u32 num_passes = 0U;

                device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_MODULATE);
                if (device->lpVtbl->ValidateDevice(device, &num_passes) == K22_D3DERR_CONFLICTINGALPHA_VAL) {
                    g_ren_state_7 = 0;
                    alpha_op = K22_D3DTOP_SELECTARG2;
                } else {
                    g_ren_state_7 = 1;
                    alpha_op = K22_D3DTOP_MODULATE;
                }
            } else if (g_ren_state_7 != 0) {
                alpha_op = K22_D3DTOP_MODULATE;
            }
            device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAOP, alpha_op);
        }

        if (g_ren_state_203 != 2) {
            g_ren_state_203 = 2;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_INVSRCALPHA);
        }

        if (face_alpha != g_ren_state_550 && (texinfo_flags & K22_BSP_TEXINFO_FLAG_PORTAL) == 0U) {
            if (g_ren_state_204 != 2) {
                g_ren_state_204 = 2;
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 0U);
            }
        } else if (g_ren_state_204 != 1) {
            g_ren_state_204 = 1;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
        }
        return;
    }

    if (alpha_test_enabled != 0) {
        if (g_ren_state_205 != 1) {
            g_ren_state_205 = 1;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHATESTENABLE, 1U);
        }
        setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
        setup_tss_stage_cached(device, 0, &g_ren_state_214, K22_D3DTSS_ALPHAOP, K22_D3DTOP_SELECTARG1);
        return;
    }

    if (g_ren_state_205 != 0) {
        g_ren_state_205 = 0;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHATESTENABLE, 0U);
    }
}

/* Renders sky, portal, turbulent water, detail-mapped, or wireframe BSP surface polygons. */
void CRenderEngine_RenderSpecialOrSkyBspSurface(void)
{
    K22SkyExtD3dDevice9 *device = *(K22SkyExtD3dDevice9 **)(void *)&g_pD3DDevice;
    K22SkyExtBspFace *face = (K22SkyExtBspFace *)(uintptr_t)g_ren_state_401;
    K22SkyExtBspVert *bsp_verts = (K22SkyExtBspVert *)(uintptr_t)g_ren_state_402;
    s32 vert_count = g_ren_state_395;
    K22SkyExtBspTexInfo *tex_info;
    K22SkyExtEntity *entity;
    K22SkyExtTexAsset *tex_asset;
    K22SkyExtTexDesc *tex_desc;
    K22SkyExtRenderEngineExt *engine_ext = (K22SkyExtRenderEngineExt *)(void *)&g_render_engine;
    u32 face_alpha;
    s32 fog_enabled;
    s32 alpha_test_enabled = 0;
    s32 use_lightmap_pass = 0;
    s32 invert_color = 0;
    s32 lightmap_pass_mode = 1;
    K22SkyExtTexDesc *lightmap_tex = NULL;
    f32 detail_scale = K22_SKY_DETAIL_DEFAULT_SCALE;
    f32 detail_size = 0.0f;
    f32 detail_inv = 0.0f;
    f32 detail_off_u = 0.0f;
    f32 detail_off_v = 0.0f;
    s32 mip_level = 0;
    s32 tex_w_mip;
    s32 tex_h_mip;
    s32 mip_mode;
    s32 mip_bias;
    K22SkyExtD3dVertex *out_verts;
    f32 z_bias;
    f32 z_scale;
    f32 fog_scale;
    s32 index;

    if ((face->flags & K22_BSP_FACE_FLAG_INVISIBLE) != 0U) {
        return;
    }

    *g_ack_num_vismappolys += (s32)ACKNEX_FIXED_SCALE_F;
    *g_ack_num_vistriangles += vert_count * (s32)ACKNEX_FIXED_SCALE_F;

    tex_info = face->tex_info;
    if (tex_info->tex_anim == NULL) {
        return;
    }

    face_alpha = g_ren_state_550;

    if ((face->flags & K22_BSP_FACE_FLAG_SKY) != 0U) {
        if (g_ren_state_481 == 0) {
            CRenderEngine_AccumulateSkySurfaceBounds(vert_count, bsp_verts);
            g_tex_filter_flags = 1;
        }
        return;
    }

    if ((tex_info->flags & K22_BSP_TEXINFO_FLAG_PORTAL) != 0U) {
        K22SkyExtView *active_view;

        if (g_portal_pass_active != 0) {
            return;
        }

        active_view = (K22SkyExtView *)g_active_view;
        update_portal_bounds_from_face(active_view, face, bsp_verts, vert_count);

        if (active_view->clip_far != 0) {
            s32 portal_alpha;

            if (g_ren_state_481 == 0) {
                portal_alpha = (s32)((f64)tex_info->alpha_or_fog * 2.55);
            } else {
                const K22SkyExtEntity *ent_view = (const K22SkyExtEntity *)(uintptr_t)g_bsp_state_43;

                portal_alpha = (s32)((f64)ent_view->alpha_byte_2 * (f64)tex_info->alpha_or_fog * 0.051);
            }
            face_alpha = (u32)(255 - portal_alpha);
        }

        if (*g_ack_d3d_transform != 0) {
            CRenderEngine_RenderLightmappedBspSurface();
            return;
        }
    }

    if ((face->flags & K22_BSP_FACE_FLAG_SKIP_MASK) != 0U) {
        return;
    }

    entity = (K22SkyExtEntity *)(uintptr_t)g_bsp_state_43;

    if (*g_ack_d3d_transform == 0 && g_view_cursor_hover_active != 0 &&
        (entity->flags2 & K22_SKY_ENT_FLAG_PASSABLE) == 0U) {
        if (CRenderEngine_IsPolygonConvex2D(&bsp_verts[0].sx, (s32)sizeof(K22SkyExtBspVert), vert_count) != 0) {
            s32 pick_depth;
            f32 inv_w_cursor =
                (f32)g_view_cursor_y * read_state_f32(&g_ren_state_403) +
                (f32)g_view_cursor_x * read_state_f32(&g_ren_state_454) +
                read_state_f32(&g_ren_state_455);

            CRenderEngine_CalculateBspPlaneProjectionGradients(face->plane);
            pick_depth = (s32)(inv_w_cursor * K22_SKY_PICK_DEPTH_SCALE);
            if ((s32)g_bsp_state_26 < pick_depth) {
                g_mouse_pick_handle = g_ren_state_481;
                g_bsp_state_26 = (u32)pick_depth;
            }
        }
    }

    if (g_ren_state_481 == 0) {
        g_ren_state_106 = g_ren_state_549 + 128;
        CRenderEngine_ApplySamplerFilterState(1U);
        fog_enabled = (s32)CRenderEngine_SetTextureFilterMode(tex_info->alpha_or_fog);
        CRenderEngine_SetFogEnableState(g_ren_state_110);
    } else {
        if (g_ren_state_226 != (u32)g_bsp_state_43) {
            CMath_TransformVectorToViewSpace(
                (const K22Vec3f *)(const void *)&g_ren_state_475,
                (K22Vec3f *)(void *)&g_ren_state_155);
            if (entity->u_speed == 0 && entity->v_speed == 0) {
                write_state_f32(&g_ren_state_178, 0.0f);
                write_state_f32(&g_ren_state_179, 0.0f);
            } else {
                CRenderEngine_CalculateMaterialTextureUVOffsets();
                face->flags &= ~K22_BSP_FACE_FLAG_SCROLL_DIRTY;
            }
        }

        g_ren_state_106 = CRenderEngine_GetEffectiveAmbientLight();
        CRenderEngine_ApplySamplerFilterState(((u32)(~(entity->flags_dw >> 16))) & K22_SKY_ENT_FLAG_UNFILTERED);
        alpha_test_enabled = ((entity->render_flags & K22_SKY_ENT_FLAG_OVERLAY) != 0U) ? 1 : 0;
        if ((entity->render_flags & K22_SKY_ENT_FLAG_TRANSLUCENT) != 0U && (u32)entity->alpha_byte <= face_alpha) {
            face_alpha = (u32)entity->alpha_byte;
        }
        fog_enabled = (s32)CRenderEngine_ApplyMaterialTextureFilterState();
    }

    g_ren_state_226 = (u32)g_bsp_state_43;

    tex_asset = (K22SkyExtTexAsset *)CRenderEngine_SelectTextureVariationFrame(tex_info->tex_anim);
    if (tex_asset->mip_descs[0] == NULL) {
        CWorldEntityMgr_CreateTextureMipmaps(tex_asset);
    }

    if (*g_ack_d3d_mipmapping > 0 && *g_ack_d3d_mipmapping <= (s32)ACKNEX_FIXED_SCALE_F) {
        if ((face->flags & K22_BSP_FACE_FLAG_TURB) == 0U) {
            const f32 *lod_table = ((face->flags & K22_BSP_FACE_FLAG_FLAT_MIP) != 0U)
                ? engine_ext->sky_lod_table_secondary
                : engine_ext->sky_lod_table_primary;

            mip_level = (s32)CRenderEngine_SelectLodIndex(
                lod_table,
                read_state_f32(&g_ren_state_396) * tex_info->lod_scale);
        }
        if (mip_level < tex_asset->min_mip_level) {
            mip_level = tex_asset->min_mip_level;
        }
    }

    if ((face->flags & K22_BSP_FACE_FLAG_TURB) != 0U) {
        mip_mode = 0;
        mip_bias = *g_ack_mip_shaded;
    } else {
        mip_mode = *g_ack_d3d_mipmapping;
        mip_bias = ((face->flags & K22_BSP_FACE_FLAG_FLAT_MIP) != 0U) ? *g_ack_mip_flat : *g_ack_mip_shaded;
    }
    CRenderEngine_ApplyMipmapLodBias(mip_mode, mip_bias);

    tex_desc = tex_asset->mip_descs[mip_level];
    if (tex_desc == NULL) {
        mip_level = 0;
        tex_desc = tex_asset->mip_descs[0];
        if (tex_desc == NULL) {
            g_ren_state_160 = 0U;
            return;
        }
    }
    g_ren_state_160 = (u32)(uintptr_t)tex_desc;

    tex_w_mip = tex_desc->mip_width << ((u32)mip_level & K22_SKY_SHIFT_MASK_5BIT);
    tex_h_mip = tex_desc->mip_height << ((u32)mip_level & K22_SKY_SHIFT_MASK_5BIT);

    if ((face->flags & K22_BSP_FACE_FLAG_TURB) != 0U && tex_asset->turb_frame_stamp != g_ren_state_17) {
        update_turb_water_texture(tex_asset, tex_desc, mip_level);
    }

    if ((tex_info->flags & K22_BSP_TEXINFO_FLAG_ALPHA) != 0U) {
        alpha_test_enabled = 1;
    }
    if (alpha_test_enabled != 0 && (tex_desc->flags & K22_SKY_TEX_FLAG_UPLOADED) == 0U) {
        CRenderEngine_EnsureBmapD3DTextureAndAlpha(tex_desc, 1);
    }

    if ((face->flags & K22_BSP_FACE_FLAG_FLAT_MIP) == 0U &&
        g_ren_state_623 != 0 &&
        alpha_test_enabled == 0 &&
        face_alpha >= 255U) {
        const f32 *detail_scale_lut = (const f32 *)(const void *)&g_ren_state_187;
        const f32 *detail_size_lut = (const f32 *)(const void *)&g_ren_state_192;
        const f32 *detail_inv_lut = (const f32 *)(const void *)&g_ren_state_197;
        s32 ambient_base = CRenderEngine_ComputeAmbientLightIntensity(
            tex_info,
            NULL,
            0);

        if (g_ren_state_481 != 0) {
            ambient_base += 63;
        }
        g_ren_state_174 = (u32)ambient_base;
        use_lightmap_pass = 1;
        lightmap_tex = face->lightmap_tex;

        if (lightmap_tex == NULL) {
            g_ren_state_174 = (u32)((s32)g_ren_state_174 + g_ren_state_397);

            if ((g_bsp_state_3 & K22_BSP_RENDER_CAP_MODULATE2X_BIT) == 0U) {
                setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
            } else if (g_ren_state_212 != (s32)K22_D3DTOP_MODULATE2X) {
                u32 stage0_op = K22_D3DTOP_MODULATE;

                g_ren_state_212 = (s32)K22_D3DTOP_MODULATE2X;
                if (g_ren_state_8 < 0) {
                    u32 num_passes = 0U;

                    device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE2X);
                    if (device->lpVtbl->ValidateDevice(device, &num_passes) == K22_D3DERR_UNSUPPORTEDALPHAOP_VAL) {
                        g_bsp_state_3 &= ~K22_BSP_RENDER_CAP_MODULATE2X_BIT;
                        g_ren_state_8 = 0;
                        stage0_op = K22_D3DTOP_MODULATE;
                    } else {
                        g_bsp_state_3 |= K22_BSP_RENDER_CAP_MODULATE2X_BIT;
                        g_ren_state_8 = 1;
                        stage0_op = K22_D3DTOP_MODULATE2X;
                    }
                } else if (g_ren_state_8 != 0) {
                    stage0_op = K22_D3DTOP_MODULATE2X;
                }
                device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, stage0_op);
            }

            setup_tss_stage_cached(device, 0, &g_ren_state_214, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
            setup_tss_stage_cached(device, 1, &g_ren_state_213, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
            setup_tss_stage_cached(device, 1, &g_ren_state_215, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
            CRenderEngine_SetTextureStage0Ops(2, 2);
            CRenderEngine_SetCachedTextureStage(0, tex_desc);

            if (g_ren_state_203 != 0) {
                g_ren_state_203 = 0;
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
            }
            if (g_ren_state_204 != 1) {
                g_ren_state_204 = 1;
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
                device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
            }
            CRenderEngine_SetFogEnableState(g_ren_state_110);
        } else {
            detail_scale = detail_scale_lut[face->detail_index];
            detail_size = detail_size_lut[face->detail_index];
            detail_inv = detail_inv_lut[face->detail_index];
            detail_off_u = (f32)(face->u_extent - face->u_min);
            detail_off_v = (f32)(face->v_extent - face->v_min);

            if ((g_bsp_state_3 & K22_BSP_RENDER_CAP_LIGHTMAP_BIT) != 0U) {
                setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_ADDSIGNED);
                setup_tss_stage_cached(device, 0, &g_ren_state_214, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);

                if (g_ren_state_213 != (s32)K22_D3DTOP_MODULATE2X) {
                    u32 stage1_op = K22_D3DTOP_MODULATE;

                    g_ren_state_213 = (s32)K22_D3DTOP_MODULATE2X;
                    if (g_ren_state_8 < 0) {
                        u32 num_passes = 0U;

                        device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE2X);
                        if (device->lpVtbl->ValidateDevice(device, &num_passes) == K22_D3DERR_UNSUPPORTEDALPHAOP_VAL) {
                            g_bsp_state_3 &= ~K22_BSP_RENDER_CAP_MODULATE2X_BIT;
                            g_ren_state_8 = 0;
                            stage1_op = K22_D3DTOP_MODULATE;
                        } else {
                            g_bsp_state_3 |= K22_BSP_RENDER_CAP_MODULATE2X_BIT;
                            g_ren_state_8 = 1;
                            stage1_op = K22_D3DTOP_MODULATE2X;
                        }
                    } else if (g_ren_state_8 != 0) {
                        stage1_op = K22_D3DTOP_MODULATE2X;
                    }
                    device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_COLOROP, stage1_op);
                }

                setup_tss_stage_cached(device, 1, &g_ren_state_215, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
                CRenderEngine_SetTextureStage0Ops(2, 2);
                CRenderEngine_SetCachedTextureStage(1, lightmap_tex);
                CRenderEngine_SetCachedTextureStage(0, tex_desc);

                if (g_ren_state_203 != 0) {
                    g_ren_state_203 = 0;
                    device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
                }
                if (g_ren_state_204 != 1) {
                    g_ren_state_204 = 1;
                    device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
                    device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
                }
                CRenderEngine_SetFogEnableState(g_ren_state_110);
            } else {
                lightmap_pass_mode = 2;
                if ((g_bsp_state_3 & K22_BSP_RENDER_CAP_DARKLIGHTMAP_BIT) != 0U) {
                    setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_ADDSIGNED);
                } else {
                    invert_color = 1;
                    setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
                }
                setup_tss_stage_cached(device, 0, &g_ren_state_214, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
                setup_tss_stage_cached(device, 1, &g_ren_state_213, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
                setup_tss_stage_cached(device, 1, &g_ren_state_215, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
                CRenderEngine_SetTextureStage0Ops(2, 2);
                CRenderEngine_SetCachedTextureStage(0, lightmap_tex);

                if (g_ren_state_203 != 0) {
                    g_ren_state_203 = 0;
                    device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
                }
                if (g_ren_state_204 != 2) {
                    g_ren_state_204 = 2;
                    device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
                    device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 0U);
                }
                if (fog_enabled == 0 || g_ren_state_110 == 0) {
                    if (g_ren_state_207 != K22_SKY_FOG_DISABLED_SENTINEL) {
                        g_ren_state_207 = K22_SKY_FOG_DISABLED_SENTINEL;
                        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGENABLE, 0U);
                    }
                } else {
                    s32 pass1_fog = (invert_color != 0)
                        ? (s32)((u32)g_ren_state_110 ^ K22_SKY_COLOR_RGB_INVERT_MASK)
                        : g_ren_state_110;

                    CRenderEngine_SetFogEnableState(pass1_fog);
                }
            }
        }
    } else {
        s32 ambient_base = CRenderEngine_ComputeAmbientLightIntensity(
            tex_info,
            face->plane,
            (s32)(face->flags & K22_BSP_FACE_FLAG_AMBIENT_BIT));

        if (g_ren_state_481 == 0) {
            ambient_base += 63;
        }
        g_ren_state_174 = (u32)ambient_base;

        setup_tss_stage_cached(device, 1, &g_ren_state_213, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
        setup_tss_stage_cached(device, 1, &g_ren_state_215, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
        setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
        setup_tss_stage_cached(device, 0, &g_ren_state_214, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
        CRenderEngine_SetTextureStage0Ops(2, 2);
        CRenderEngine_SetCachedTextureStage(0, tex_desc);

        if (g_ren_state_203 != 0) {
            g_ren_state_203 = 0;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
        }
        if (g_ren_state_204 != 1) {
            g_ren_state_204 = 1;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
        }
        CRenderEngine_SetFogEnableState(g_ren_state_110);
    }

    setup_blend_alpha_z_states(device, face_alpha, tex_info->flags, alpha_test_enabled);
    CRenderEngine_ValidateDirect3DDevice();

    if (use_lightmap_pass != 0) {
        g_ren_state_174 = (u32)((s32)g_ren_state_174 - 128);
    }
    if ((s32)g_ren_state_174 < 0) {
        g_ren_state_174 = 0U;
    } else if ((s32)g_ren_state_174 > 255) {
        g_ren_state_174 = 255U;
    }

    if (g_ren_state_481 == 0) {
        u32 ambient_byte = g_ren_state_174 & 0xFFU;

        g_ren_state_174 = (face_alpha << 24) | (ambient_byte << 16) | (ambient_byte << 8) | ambient_byte;
    } else {
        CRenderEngine_AccumulateDynamicPointLightsAtPos(&entity->world_pos, (u32)g_ren_state_109);
        g_ren_state_174 = CRenderEngine_ComputeVertexLightingColor((s32)g_ren_state_174, 0) | (face_alpha << 24);
    }

    CRenderEngine_ComputeDepthScaleCoefficients(read_state_f32(&g_ren_state_396));
    CRenderEngine_Set2DVertexFVFAndResetBuffer();

    out_verts = (K22SkyExtD3dVertex *)(void *)(uintptr_t)g_ren_state_245;
    z_bias = read_state_f32(&g_ren_state_599);
    z_scale = read_state_f32(&g_ren_state_598);
    fog_scale = read_state_f32(&g_ren_state_100);

    for (index = 0; index < vert_count; index++) {
        const K22SkyExtBspVert *src = &bsp_verts[index];
        K22SkyExtD3dVertex *dst = &out_verts[index];
        f32 raw_u;
        f32 raw_v;
        f32 norm_u;
        f32 norm_v;
        u32 vertex_diffuse;

        dst->sx = src->sx;
        dst->sy = src->sy;
        dst->sz = z_bias - z_scale * src->rhw;
        dst->rhw = src->rhw;

        raw_u =
            src->pos.x * tex_info->u_axis[0] +
            src->pos.y * tex_info->u_axis[1] +
            src->pos.z * tex_info->u_axis[2] +
            tex_info->u_axis[3];
        raw_v =
            src->pos.x * tex_info->v_axis[0] +
            src->pos.y * tex_info->v_axis[1] +
            src->pos.z * tex_info->v_axis[2] +
            tex_info->v_axis[3];

        norm_u = raw_u;
        norm_v = raw_v;
        if (g_ren_state_481 != 0) {
            norm_u += read_state_f32(&g_ren_state_178);
            norm_v += read_state_f32(&g_ren_state_179);
        }

        norm_u /= (f32)tex_w_mip;
        norm_v /= (f32)tex_h_mip;

        if (lightmap_tex == NULL) {
            dst->tu0 = norm_u;
            dst->tv0 = norm_v;
        } else {
            f32 shifted_u = raw_u - detail_off_u;
            f32 shifted_v = raw_v - detail_off_v;

            dst->tu1 = norm_u;
            dst->tv1 = norm_v;
            dst->tu0 = ((shifted_u - shifted_u * detail_inv) + detail_scale) / detail_size;
            dst->tv0 = ((shifted_v - shifted_v * detail_inv) + detail_scale) / detail_size;
        }

        if (g_ren_state_481 == 0) {
            u32 vert_mask = (face->light_group == g_ren_state_104) ? face->light_mask : 0U;

            CRenderEngine_AccumulateDynamicPointLightsAtPos(&src->pos, vert_mask);
            vertex_diffuse = CRenderEngine_ComputeVertexLightingColor((s32)(g_ren_state_174 & 0xFFU), 0) |
                (face_alpha << 24);
        } else {
            vertex_diffuse = g_ren_state_174;
        }

        if (invert_color != 0) {
            vertex_diffuse ^= K22_SKY_COLOR_RGB_INVERT_MASK;
        }
        dst->diffuse = vertex_diffuse;

        if (fog_enabled == 0) {
            dst->specular = 0U;
        } else {
            u32 fog_factor = (u32)(s32)(fog_scale * src->rhw);

            if (fog_factor > 255U) {
                fog_factor = 255U;
            }
            dst->specular = fog_factor << 24;
        }
    }

    g_ren_state_245 = (u32)(uintptr_t)&out_verts[vert_count];
    g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
        device,
        K22_D3DPT_TRIANGLEFAN,
        (u32)(vert_count - 2),
        (const void *)(uintptr_t)g_ren_state_249,
        K22_D3D_VERTEX_STRIDE);

    if (lightmap_pass_mode == 2 && *g_ack_d3d_shadowsonly == 0) {
        K22SkyExtD3dVertex *base_verts = (K22SkyExtD3dVertex *)(void *)(uintptr_t)g_ren_state_249;

        setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
        setup_tss_stage_cached(device, 0, &g_ren_state_214, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);

        if (g_ren_state_203 != 4) {
            u32 src_blend = ((g_bsp_state_3 & K22_BSP_RENDER_CAP_DARKLIGHTMAP_BIT) != 0U)
                ? K22_D3DBLEND_DESTCOLOR
                : K22_D3DBLEND_INVDESTCOLOR;

            g_ren_state_203 = 4;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_SRCBLEND, src_blend);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_ONE);
        }

        if (g_ren_state_204 != 1) {
            g_ren_state_204 = 1;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
        }

        if (g_ren_state_251 != g_ren_state_160) {
            g_ren_state_251 = g_ren_state_160;
            g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 0U, tex_desc->d3d_tex);
        }

        CRenderEngine_SetFogEnableState(g_ren_state_110);
        device->lpVtbl->SetFVF(device, K22_D3DFVF_TLVERTEX_TEX1);
        g_ren_state_158 = 0U;

        for (index = 0; index < vert_count; index++) {
            base_verts[index].tu0 = base_verts[index].tu1;
            base_verts[index].tv0 = base_verts[index].tv1;
            base_verts[index].diffuse = K22_SKY_COLOR_WHITE_OPAQUE;
        }
        g_ren_state_245 = (u32)(uintptr_t)&base_verts[vert_count];

        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_D3DPT_TRIANGLEFAN,
            (u32)(vert_count - 2),
            base_verts,
            K22_D3D_VERTEX_STRIDE);
    }

    if (*g_ack_d3d_lines != 0) {
        K22SkyExtD3dVertex *base_verts = (K22SkyExtD3dVertex *)(void *)(uintptr_t)g_ren_state_249;

        setup_tss_stage_cached(device, 0, &g_ren_state_212, K22_D3DTSS_COLOROP, K22_D3DTOP_SELECTARG2);
        setup_tss_stage_cached(device, 0, &g_ren_state_214, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);

        if (g_ren_state_203 != 0) {
            g_ren_state_203 = 0;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
        }
        if (g_ren_state_204 != 2) {
            g_ren_state_204 = 2;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 0U);
        }
        if (g_ren_state_207 != K22_SKY_FOG_DISABLED_SENTINEL) {
            g_ren_state_207 = K22_SKY_FOG_DISABLED_SENTINEL;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGENABLE, 0U);
        }

        device->lpVtbl->SetFVF(device, K22_D3DFVF_TLVERTEX_TEX1);
        g_ren_state_158 = 0U;

        for (index = 0; index < vert_count; index++) {
            base_verts[index].diffuse = K22_SKY_COLOR_WIREFRAME_RED;
            base_verts[index].sz -= (f32)K22_SKY_WIREFRAME_Z_BIAS;
        }
        base_verts[vert_count] = base_verts[0];
        g_ren_state_245 = (u32)(uintptr_t)&base_verts[vert_count + 1];

        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_D3DPT_LINESTRIP,
            (u32)vert_count,
            base_verts,
            K22_D3D_VERTEX_STRIDE);
    }
}

/* Tessellates and draws a curved sky dome grid of triangle pairs clipped against the sky horizon angle. */
void CRenderEngine_RenderCurvedSkyDomeLayer(s32 alpha)
{
    K22SkyExtD3dDevice9 *device = *(K22SkyExtD3dDevice9 **)(void *)&g_pD3DDevice;
    f32 step_x = read_state_f32(&g_ren_state_149);
    f32 step_y = read_state_f32(&g_ren_state_233);
    f32 sky_clip_cos = read_state_f32(&g_ren_state_235);
    s32 row_idx;
    s32 end_row = (s32)g_ren_state_227;
    s32 start_col = (s32)g_ren_state_232;
    s32 end_col = (s32)g_ren_state_236;
    f32 cur_y;

    g_ren_state_176 = g_ren_state_240;
    g_ren_state_174 = ((u32)alpha << 24) | g_ren_state_159;

    device->lpVtbl->SetFVF(device, K22_D3DFVF_TLVERTEX_TEX1);
    g_ren_state_245 = g_ren_state_249;
    g_ren_state_158 = 0U;

    cur_y = (f32)(s32)g_ren_state_222 * step_y;
    for (row_idx = (s32)g_ren_state_222; row_idx < end_row; row_idx++) {
        f32 cur_x = (f32)start_col * step_x;
        s32 col_idx;

        for (col_idx = start_col; col_idx < end_col; col_idx++) {
            f32 next_y = cur_y + step_y;
            f32 ray_z = CRenderEngine_AppendScreenProjectedVertex(cur_x, cur_y, alpha);

            if (ray_z >= sky_clip_cos) {
                K22SkyExtD3dVertex *vert_cursor;

                CRenderEngine_AppendScreenProjectedVertex(cur_x + step_x, cur_y, alpha);
                CRenderEngine_AppendScreenProjectedVertex(cur_x + step_x, next_y, alpha);
                g_ren_state_158++;

                vert_cursor = (K22SkyExtD3dVertex *)(void *)(uintptr_t)g_ren_state_245;
                vert_cursor[0] = vert_cursor[-3];
                vert_cursor[1] = vert_cursor[-1];
                g_ren_state_245 = (u32)(uintptr_t)&vert_cursor[2];

                CRenderEngine_AppendScreenProjectedVertex(cur_x, next_y, alpha);
                g_ren_state_158++;

                if ((s32)g_ren_state_186 <= (s32)g_ren_state_158) {
                    if (g_ren_state_158 != 0U) {
                        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
                            device,
                            K22_D3DPT_TRIANGLELIST,
                            g_ren_state_158,
                            (const void *)(uintptr_t)g_ren_state_249,
                            K22_D3D_VERTEX_STRIDE);
                    }
                    device->lpVtbl->SetFVF(device, K22_D3DFVF_TLVERTEX_TEX1);
                    g_ren_state_245 = g_ren_state_249;
                    g_ren_state_158 = 0U;
                }
            } else {
                K22SkyExtD3dVertex *vert_cursor = (K22SkyExtD3dVertex *)(void *)(uintptr_t)g_ren_state_245;

                g_ren_state_245 = (u32)(uintptr_t)&vert_cursor[-1];
            }

            cur_x += step_x;
        }

        cur_y += step_y;
    }

    if (g_ren_state_158 != 0U) {
        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_D3DPT_TRIANGLELIST,
            g_ren_state_158,
            (const void *)(uintptr_t)g_ren_state_249,
            K22_D3D_VERTEX_STRIDE);
    }
}

/* Dispatches rendering for sky/scene entities (dome clouds, horizon backdrop, skybox cube, models, sprites). */
void CRenderEngine_RenderSkyEntityLayers(AcknexTypesENTITY *sky_entity, var layer)
{
    K22SkyExtEntity *ent = (K22SkyExtEntity *)sky_entity;
    const K22Vec3f *cam_pos = (const K22Vec3f *)(const void *)&g_ren_state_458;
    const K22Vec3f *view_eye = (const K22Vec3f *)(const void *)&g_bsp_state_17;
    K22Vec3f *entity_pos = (K22Vec3f *)(void *)&g_ren_state_469;
    K22Vec3f *rel_eye_pos = (K22Vec3f *)(void *)&g_ren_state_475;
    f32 z_far;

    if (ent == NULL) {
        g_ren_state_466 = (u32)K22_SKY_LAYER_SENTINEL_UNSET;
        return;
    }

    if ((ent->flags2 & K22_SKY_EFLAG2_SKY) == 0U ||
        (ent->flags_dw & K22_SKY_ENT_FLAG_INVISIBLE) != 0U ||
        ent->asset == NULL) {
        return;
    }

    g_bsp_state_43 = (u32)(uintptr_t)ent;
    CWorldEntityMgr_SnapshotEntityState(sky_entity);

    ent->asset->flags |= K22_SKY_ASSET_FLAG_SKY;
    ent->render_flags |= K22_SKY_ENT_FLAG_NO_LIGHT;
    ent->render_flags &= ~K22_SKY_ENT_FLAG_LIGHT_SPEC_BIT;

    g_ren_state_108 = ent->red >> 10;
    g_ren_state_105 = ent->green >> 10;
    g_ren_state_115 = ent->blue >> 10;

    if (ent->material == NULL) {
        *(u32 *)(void *)&ent->material = CWorldEntityMgr_GetEntityRenderTechnique(ent);
    }

    z_far = read_state_f32(&g_ren_state_597);

    if ((ent->flags2 & K22_SKY_EFLAG2_SCENE) == 0U) {
        K22View *target_view;
        u32 asset_flags;

        g_renderer_mode = 1;
        target_view = (K22View *)(uintptr_t)ent->flags_dw;
        if (target_view == NULL) {
            target_view = (K22View *)(uintptr_t)g_ren_state_23;
        }
        CRenderEngine_CalculateViewViewportRect(target_view);
        CWorldEntityMgr_SetActiveView(target_view);

        g_ren_state_88 = 0;
        g_view_cursor_hover_active = 0;
        CRenderEngine_SetupCameraViewAndProjection();

        entity_pos->x = ent->world_pos.x;
        entity_pos->y = ent->world_pos.y;
        entity_pos->z = ent->world_pos.z;
        rel_eye_pos->x = view_eye->x - entity_pos->x;
        rel_eye_pos->y = view_eye->y - entity_pos->y;
        rel_eye_pos->z = view_eye->z - entity_pos->z;

        if ((u32)layer != g_ren_state_466) {
            CRenderEngine_ClearViewBuffers(2U);
            g_ren_state_466 = (u32)layer;
        }

        asset_flags = ent->asset->flags;
        if ((asset_flags & K22_SKY_ASSET_FLAG_SPRITE_OR_SKY) != 0U) {
            CRenderEngine_ApplyViewportMode(0);
            CRenderEngine_OrientClipAndRenderSpriteEntity();
            CRenderEngine_ApplyViewportMode(2);
            return;
        }
        if ((asset_flags & K22_SKY_ASSET_FLAG_MODEL) != 0U) {
            CWorldEntityMgr_UpdateEntityAmbientJitter();
            if (CRenderEngine_PrepareModelFrameBoundsAndLOD() != 0U) {
                CRenderEngine_ApplyViewportMode(0);
                g_ren_state_330 = 0;
                CWorldEntityMgr_RenderModelEntity();
                CRenderEngine_ApplyViewportMode(2);
            }
        }
        return;
    }

    entity_pos->x = cam_pos->x + ent->world_pos.x;
    entity_pos->y = cam_pos->y + ent->world_pos.y;
    entity_pos->z = cam_pos->z + ent->world_pos.z;
    rel_eye_pos->x = cam_pos->x - entity_pos->x;
    rel_eye_pos->y = cam_pos->y - entity_pos->y;
    rel_eye_pos->z = cam_pos->z - entity_pos->z;

    if ((ent->asset->flags & K22_SKY_ASSET_FLAG_SPRITE_OR_SKY) == 0U) {
        if ((ent->asset->flags & K22_SKY_ASSET_FLAG_MODEL) != 0U) {
            if ((ent->flags2 & K22_SKY_EFLAG2_DOME_CURVED) != 0U &&
                (ent->flags_dw & K22_SKY_ENT_FLAG_ALPHA_CLEAR_MASK) == 0U) {
                g_ren_state_25 = 0U;
                g_ren_state_24 = 0U;
            }
            g_ren_state_330 = 0;
            CWorldEntityMgr_RenderModelEntity();
        }
        return;
    }

    if ((ent->flags2 & K22_SKY_EFLAG2_DOME) != 0U) {
        s32 layer_idx;

        if ((ent->flags_dw & K22_SKY_ENT_FLAG_ALPHA_CLEAR_MASK) == 0U) {
            if ((u32)(uintptr_t)ent != g_ren_state_25) {
                g_ren_state_25 = 0U;
            }
            g_ren_state_24 = 0U;
        }
        for (layer_idx = 0; layer_idx < ent->asset->layer_count; layer_idx++) {
            CRenderEngine_RenderScrollingSkyCloudLayer(sky_entity, layer_idx);
        }
        return;
    }

    if ((ent->flags2 & K22_SKY_EFLAG2_SKY_LAYER_MASK) != 0U) {
        s32 *sky_arc_var = (s32 *)(uintptr_t)g_ren_state_60;
        s32 *sky_dir_var = (s32 *)(uintptr_t)g_ren_state_58;

        if ((ent->flags2 & K22_SKY_EFLAG2_DOME_CURVED) != 0U) {
            ent->flags_dw |= K22_SKY_ENT_FLAG_OVERLAY;
        }

        *sky_arc_var = ent->scale_x * 360;
        if (*sky_arc_var < K22_SKY_MIN_ARC_FIXED) {
            *sky_arc_var = K22_SKY_MIN_ARC_FIXED;
        } else if (*sky_arc_var > K22_SKY_MAX_ARC_FIXED) {
            *sky_arc_var = K22_SKY_MAX_ARC_FIXED;
        }

        sky_dir_var[0] = ent->pan;
        sky_dir_var[1] = ent->tilt;
        sky_dir_var[2] = ent->roll;
        CRenderEngine_RenderSkyBackdropEntity(sky_entity);
        return;
    }

    if ((ent->flags2 & K22_SKY_EFLAG2_CUBE) == 0U) {
        CRenderEngine_OrientClipAndRenderSpriteEntity();
        return;
    }

    if ((ent->flags_dw & K22_SKY_ENT_FLAG_ALPHA_CLEAR_MASK) == 0U) {
        if ((u32)(uintptr_t)ent != g_ren_state_24) {
            g_ren_state_24 = 0U;
        }
        g_ren_state_25 = 0U;
    }

    {
        K22SkyExtBmap *face_bmap = ent->asset->skin_table->layers[0];
        f32 box_scale = (z_far + z_far) / (f32)face_bmap->width;

        ent->scale_vec_y = box_scale;
        ent->scale_vec_x = box_scale;
    }

    CRenderEngine_SetD3DUserClipPlane3(0);
    CRenderEngine_RenderModelMeshWithTransform(0, 0.0f, 0.0f, 0.0f, -z_far, 0.0f, 0.0f);
    CRenderEngine_RenderModelMeshWithTransform(1, 270.0f, 0.0f, 0.0f, 0.0f, z_far, 0.0f);
    CRenderEngine_RenderModelMeshWithTransform(2, 180.0f, 0.0f, 0.0f, z_far, 0.0f, 0.0f);
    CRenderEngine_RenderModelMeshWithTransform(3, 90.0f, 0.0f, 0.0f, 0.0f, -z_far, 0.0f);
    CRenderEngine_RenderModelMeshWithTransform(4, 0.0f, 90.0f, -90.0f, 0.0f, 0.0f, -z_far);
    CRenderEngine_RenderModelMeshWithTransform(5, 0.0f, -90.0f, 90.0f, 0.0f, 0.0f, z_far);
    CRenderEngine_SetD3DUserClipPlane3(1);
}

/* Sets UV scrolling, color tint, blend states, and renders a single scrolling sky cloud layer. */
void CRenderEngine_RenderScrollingSkyCloudLayer(AcknexTypesENTITY *entity, s32 layer_idx)
{
    K22SkyExtD3dDevice9 *device = *(K22SkyExtD3dDevice9 **)(void *)&g_pD3DDevice;
    K22SkyExtEntity *sky_ent = (K22SkyExtEntity *)entity;
    K22SkyExtBmap *layer_bmap;
    K22SkyExtTexDesc *tex_desc;
    s32 preload_flags = 0;
    s32 ent_alpha = 255;
    s32 final_alpha;
    s32 layer_mul;
    f32 sky_time;

    CRenderEngine_SetupOverbrightModulate2xStates();

    layer_bmap = sky_ent->asset->skin_table->layers[layer_idx];
    if ((sky_ent->flags_dw & K22_SKY_ENT_FLAG_OVERLAY) != 0U || layer_idx > 0) {
        preload_flags = K22_SKY_BMAP_PRELOAD_CLOUDS;
    }

    if ((sky_ent->flags_dw & K22_SKY_ENT_FLAG_TRANSLUCENT) != 0U) {
        ent_alpha = (s32)(((s64)sky_ent->alpha * 0x0A33 + 512) >> 20);
    }

    final_alpha = ent_alpha;
    if ((s32)g_ren_state_550 < 255) {
        final_alpha = ent_alpha * 2;
        if ((s32)g_ren_state_550 <= final_alpha) {
            final_alpha = (s32)g_ren_state_550;
        }
    }

    tex_desc = (K22SkyExtTexDesc *)Acknex_BmapDispatch_BmapPreload(layer_bmap, preload_flags);
    g_ren_state_160 = (u32)(uintptr_t)tex_desc;
    if (tex_desc == NULL) {
        return;
    }

    if (g_ren_state_251 != g_ren_state_160) {
        g_ren_state_251 = g_ren_state_160;
        g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 0U, tex_desc->d3d_tex);
    }

    write_state_f32(&g_ren_state_161, (f32)(tex_desc->width << 16));
    write_state_f32(&g_ren_state_162, (f32)(tex_desc->height << 16));

    layer_mul = layer_idx + 1;
    sky_time = read_state_f32(&g_ren_state_579);
    write_state_f32(
        &g_ren_state_182,
        (((f32)(sky_ent->u_speed * layer_mul) / ACKNEX_FIXED_SCALE_F) * sky_time) /
            read_state_f32(&g_ren_state_161));
    write_state_f32(
        &g_ren_state_183,
        (((f32)(sky_ent->v_speed * layer_mul) / ACKNEX_FIXED_SCALE_F) * sky_time) /
            read_state_f32(&g_ren_state_162));
    write_state_f32(
        &g_ren_state_184,
        read_state_f32(&g_ren_state_225) / ((f32)(sky_ent->scale_x << 1) / ACKNEX_FIXED_SCALE_F));

    g_ren_state_159 = CRenderEngine_PackGammaRgbColor(
        sky_ent->red >> 10,
        sky_ent->green >> 10,
        sky_ent->blue >> 10,
        1);

    if (g_ren_state_214 != (s32)K22_D3DTOP_MODULATE) {
        u32 alpha_op = K22_D3DTOP_SELECTARG2;

        g_ren_state_214 = (s32)K22_D3DTOP_MODULATE;
        if (g_ren_state_7 < 0) {
            u32 num_passes = 0U;

            device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_MODULATE);
            if (device->lpVtbl->ValidateDevice(device, &num_passes) == K22_D3DERR_UNSUPPORTEDALPHAOP_VAL) {
                g_ren_state_7 = 0;
                alpha_op = K22_D3DTOP_SELECTARG2;
            } else {
                g_ren_state_7 = 1;
                alpha_op = K22_D3DTOP_MODULATE;
            }
        } else if (g_ren_state_7 != 0) {
            alpha_op = K22_D3DTOP_MODULATE;
        }
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAOP, alpha_op);
    }

    if (g_ren_state_203 != 2) {
        g_ren_state_203 = 2;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_INVSRCALPHA);
    }
    if (g_ren_state_204 != 1) {
        g_ren_state_204 = 1;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
    }

    CRenderEngine_ApplySamplerFilterState(1U);
    CRenderEngine_RenderCurvedSkyDomeLayer(final_alpha);
}

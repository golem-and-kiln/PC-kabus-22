#include "types/win32_compat.h"
/* Acknex render API operations: post-frame overlays, material shader sync, BSP polygon clipping/render, BMAP lifecycle, and scene passes. */

#include "render/acknex_render_api_ops.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static const K22ShaderSemanticEntry s_material_shader_semantics[] = {
    { "matWorldView",     K22_MTL_SEM_MAT_WORLD_VIEW },
    { "matWorldViewProj", K22_MTL_SEM_MAT_WORLD_VIEW_PROJ },
    { "matWorldInv",      K22_MTL_SEM_MAT_WORLD_INV },
    { "matViewInv",       K22_MTL_SEM_MAT_VIEW_INV },
    { "vecLight",         K22_MTL_SEM_VEC_LIGHT },
    { "vecFog",           K22_MTL_SEM_VEC_FOG },
    { "vecTime",          K22_MTL_SEM_VEC_TIME },
    { "vecCycle",         K22_MTL_SEM_VEC_CYCLE },
    { "matMtl",           K22_MTL_SEM_MAT_MTL },
    { "matWorld",         K22_MTL_SEM_MAT_GLOBAL },
    { "matView",          K22_MTL_SEM_MAT_GLOBAL },
    { "matProj",          K22_MTL_SEM_MAT_GLOBAL },
    { "mtlSkill1",        K22_MTL_SEM_MTL_SKILL },
    { "mtlSkill2",        K22_MTL_SEM_MTL_SKILL },
    { "mtlSkill3",        K22_MTL_SEM_MTL_SKILL },
    { "mtlSkill4",        K22_MTL_SEM_MTL_SKILL },
    { "mtlSkill5",        K22_MTL_SEM_MTL_SKILL },
    { "mtlSkill6",        K22_MTL_SEM_MTL_SKILL },
    { "mtlSkill7",        K22_MTL_SEM_MTL_SKILL },
    { "mtlSkill8",        K22_MTL_SEM_MTL_SKILL },
    { "vecSkill1",        K22_MTL_SEM_VEC_SKILL_BANK },
    { "vecSkill5",        K22_MTL_SEM_VEC_SKILL_BANK },
    { "vecSkill9",        K22_MTL_SEM_VEC_SKILL_BANK },
    { "vecSkill13",       K22_MTL_SEM_VEC_SKILL_BANK },
    { "vecSkill17",       K22_MTL_SEM_VEC_SKILL_BANK },
    { "entSkill41",       K22_MTL_SEM_ENT_SKILL41_VEC },
    { "entSkill42",       K22_MTL_SEM_ENT_SKILL41_VEC },
    { "entSkill43",       K22_MTL_SEM_ENT_SKILL41_VEC },
    { "entSkill44",       K22_MTL_SEM_ENT_SKILL41_VEC },
    { "vecSkill41",       K22_MTL_SEM_ENT_SKILL41_VEC }
};

static const char *const s_ent_skin_param_names[8] = {
    "entSkin1", "entSkin2", "entSkin3", "entSkin4",
    "entSkin5", "entSkin6", "entSkin7", "entSkin8"
};

/* Reads a 32-bit float stored in a u32 global slot without strict-aliasing UB. */
static f32 read_f32_slot(const u32 *slot)
{
    f32 result_val = 0.0f;

    memcpy(&result_val, slot, sizeof(result_val));
    return result_val;
}

/* Writes a 32-bit float into a u32 global slot without strict-aliasing UB. */
static void write_f32_slot(u32 *slot, f32 value)
{
    memcpy(slot, &value, sizeof(value));
}

/* Clamps a float value to the closed interval [min_val, max_val]. */
static f32 clamp_f32_bounds(f32 value, f32 min_val, f32 max_val)
{
    if (value < min_val) {
        return min_val;
    }
    if (value > max_val) {
        return max_val;
    }
    return value;
}

/* Synchronizes material D3D color vectors, specular power, and inverse scale factors. */
static void sync_material_colors_and_scales(AcknexTypesMATERIAL *mat, K22MaterialRuntime *mat_rt)
{
    f32 inv_scale;

    mat_rt->ambient.a = 1.0f;
    mat_rt->specular.a = 1.0f;
    mat_rt->ambient.r = ((f32)mat->ambient_red / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->ambient.g = ((f32)mat->ambient_green / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->ambient.b = ((f32)mat->ambient_blue / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->diffuse.a = ((f32)mat->alpha / ACKNEX_FIXED_SCALE_F) * K22_MTL_ALPHA_INV_100_F;
    mat_rt->diffuse.r = ((f32)mat->diffuse_red / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->diffuse.g = ((f32)mat->diffuse_green / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->diffuse.b = ((f32)mat->diffuse_blue / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->specular.r = ((f32)mat->specular_red / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->specular.g = ((f32)mat->specular_green / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->specular.b = ((f32)mat->specular_blue / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->emissive.a = 1.0f;
    mat_rt->emissive.r = ((f32)mat->emissive_red / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->emissive.g = ((f32)mat->emissive_green / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->emissive.b = ((f32)mat->emissive_blue / ACKNEX_FIXED_SCALE_F) * K22_MTL_COLOR_INV_255_F;
    mat_rt->power = (f32)mat->power / ACKNEX_FIXED_SCALE_F;

    if (mat->scale1 == 0) {
        inv_scale = 1.0f;
    } else {
        inv_scale = 1.0f / ((f32)mat->scale1 / ACKNEX_FIXED_SCALE_F);
    }
    mat_rt->inv_scale1 = inv_scale;

    if (mat->scale2 == 0) {
        inv_scale = 1.0f;
    } else {
        inv_scale = 1.0f / ((f32)mat->scale2 / ACKNEX_FIXED_SCALE_F);
    }
    mat_rt->inv_scale2 = inv_scale;
}

/* Queries compiled D3DXEffect parameter usage bits and standard texture/light handles. */
static void query_effect_semantics_and_handles(AcknexTypesMATERIAL *mat, K22MaterialRuntime *mat_rt)
{
    K22D3dxEffectOps *effect = mat_rt->effect_com;
    size_t idx;
    size_t semantic_count = sizeof(s_material_shader_semantics) / sizeof(s_material_shader_semantics[0]);

    if (effect == NULL) {
        return;
    }

    for (idx = 0U; idx < semantic_count; idx += 1U) {
        const char *param_handle = effect->lpVtbl->GetParameterByName(
            effect, NULL, s_material_shader_semantics[idx].param_name);

        if (effect->lpVtbl->IsParameterUsed(effect, param_handle, NULL) != 0) {
            mat->unused |= (s32)s_material_shader_semantics[idx].semantic_bit;
        }
    }

    for (idx = 0U; idx < 8U; idx += 1U) {
        mat_rt->ent_skin_handles[idx] = effect->lpVtbl->GetParameterByName(
            effect, NULL, s_ent_skin_param_names[idx]);
    }

    mat_rt->vec_sun_diffuse_handle = effect->lpVtbl->GetParameterByName(effect, NULL, "vecSunDiffuse");
    mat_rt->vec_light_color_handle = effect->lpVtbl->GetParameterByName(effect, NULL, "vecLightColor");
    mat_rt->vec_light_pos_handle = effect->lpVtbl->GetParameterByName(effect, NULL, "vecLightPos");
}

/* Resolves a BSP surface vertex coordinate from the WMB surfedge and edge tables. */
static K22Vec3f fetch_bsp_surface_vertex(
    const K22WmbRenderLevel *level,
    const K22Vec3f *vertex_pool,
    const K22BspRenderSurface *surface,
    s32 vert_idx)
{
    s32 surfedge = level->surfedges[surface->first_surfedge + vert_idx];
    const K22WmbEdge *edge_ptr;
    s32 resolved_index;

    if (surfedge > 0) {
        edge_ptr = &level->edges[surfedge];
        g_core_state_210 = (u32)(uintptr_t)edge_ptr;
        resolved_index = edge_ptr->v0;
    } else {
        edge_ptr = &level->edges[-surfedge];
        g_core_state_210 = (u32)(uintptr_t)edge_ptr;
        resolved_index = edge_ptr->v1;
    }

    return vertex_pool[resolved_index];
}

/* Clips a 3D polygon vertex buffer against a single half-space plane. */
static s32 clip_polygon_against_plane(
    const K22Vec3f *src_verts,
    s32 src_count,
    K22Vec3f *dst_verts,
    const AcknexRenderApiK22BspClipPlane *plane,
    s32 *out_any_inside)
{
    s32 dst_count = 0;
    s32 prev_idx = src_count - 1;
    f32 prev_dist = src_verts[prev_idx].x * plane->nx +
                    src_verts[prev_idx].y * plane->ny +
                    src_verts[prev_idx].z * plane->nz - plane->dist;
    s32 cur_idx;

    *out_any_inside = 0;

    for (cur_idx = 0; cur_idx < src_count; cur_idx += 1) {
        f32 cur_dist = src_verts[cur_idx].x * plane->nx +
                       src_verts[cur_idx].y * plane->ny +
                       src_verts[cur_idx].z * plane->nz - plane->dist;

        if ((prev_dist > 0.0f) != (cur_dist > 0.0f)) {
            f32 interp = cur_dist / (cur_dist - prev_dist);

            dst_verts[dst_count].x = (src_verts[prev_idx].x - src_verts[cur_idx].x) * interp + src_verts[cur_idx].x;
            dst_verts[dst_count].y = (src_verts[prev_idx].y - src_verts[cur_idx].y) * interp + src_verts[cur_idx].y;
            dst_verts[dst_count].z = (src_verts[prev_idx].z - src_verts[cur_idx].z) * interp + src_verts[cur_idx].z;
            dst_count += 1;
        }

        if (cur_dist >= 0.0f) {
            dst_verts[dst_count] = src_verts[cur_idx];
            dst_count += 1;
            *out_any_inside = 1;
        }

        prev_idx = cur_idx;
        prev_dist = cur_dist;
    }

    return dst_count;
}

/* Starts or replaces an ambient sound slot inside the 4-channel active pool. */
static void activate_ambient_sound_slot(
    K22WmbAmbientSoundSlot **active_slots,
    f32 *active_dists,
    s32 slot_idx,
    K22WmbAmbientSoundSlot *candidate,
    f32 dist)
{
    active_slots[slot_idx] = candidate;
    active_dists[slot_idx] = dist;
    CAudioMgr_PlayOrUpdateSoundChannel(
        candidate->sound,
        (s32)(intptr_t)candidate,
        (var)(candidate->volume * ACKNEX_FIXED_SCALE_F),
        &candidate->pos,
        NULL,
        candidate->range,
        1U
    );
}

/* Renders mouse cursor, optional framebuffer capture BMAP, Acknex watermark logo, and screenshot capture. */
void Acknex_RenderPostFrameOverlays(void)
{
    AcknexTypesBMAP *capture_bmap;
    s32 logo_mode;

    Acknex_RenderMouseCursor();

    capture_bmap = (AcknexTypesBMAP *)(uintptr_t)g_ren_state_38;
    if (capture_bmap != NULL) {
        struct K22D3dTexDesc *tex_desc = (struct K22D3dTexDesc *)Acknex_BmapDispatch_BmapPreload(capture_bmap, 0);
        K22CaptureTexDesc *capture_desc = (K22CaptureTexDesc *)tex_desc;
        u8 *locked_bits;

        CAcknexApp_CaptureScreenToTexture(tex_desc, NULL);
        locked_bits = CRenderEngine_LockTextureLevel(tex_desc, 0U);
        capture_bmap = (AcknexTypesBMAP *)(uintptr_t)g_ren_state_38;

        if (((u32)capture_bmap->flags & K22_BMAP_FLAG_SYSMEM_COPY) == 0U) {
            capture_bmap->bytespp = 2;
            capture_bmap->flags |= (s32)K22_BMAP_FLAG_SYSMEM_COPY;
            capture_bmap->pixels = (u8 *)Acknex_EngineAllocAligned(
                (u32)(capture_bmap->width * capture_bmap->height * 2));
        }

        if (locked_bits != NULL) {
            CAssetLoader_CopyImageScanlines(
                capture_bmap->pixels,
                locked_bits,
                (u32)(capture_bmap->bytespp * capture_bmap->width),
                capture_bmap->height,
                capture_desc->pitch
            );
        }

        CRenderEngine_ResetRenderTargetSurface(tex_desc);
        capture_bmap = (AcknexTypesBMAP *)(uintptr_t)g_ren_state_38;
        capture_bmap->flags |= (s32)K22_BMAP_FLAG_DIRTY_SCREENSHOT;
        g_ren_state_38 = 0U;
    }

    logo_mode = *g_ack_logo;
    if (g_core_state_75 != 0U && logo_mode != 0) {
        s32 dst_x;
        s32 dst_y;
        s32 src_x;
        s32 src_w;
        u32 draw_flags;

        if (logo_mode <= K22_LOGO_POS_TOP_RIGHT_MAX) {
            dst_x = g_screen_width_px - K22_LOGO_MARGIN_RIGHT_PX;
            dst_y = K22_LOGO_MARGIN_TOP_LEFT_PX;
        } else if (logo_mode <= K22_LOGO_POS_BOT_RIGHT_MAX) {
            dst_x = g_screen_width_px - K22_LOGO_MARGIN_RIGHT_PX;
            dst_y = g_screen_height_px - K22_LOGO_MARGIN_BOTTOM_PX;
        } else {
            dst_x = K22_LOGO_MARGIN_TOP_LEFT_PX;
            if (logo_mode <= K22_LOGO_POS_BOT_LEFT_MAX) {
                dst_y = g_screen_height_px - K22_LOGO_MARGIN_BOTTOM_PX;
            } else {
                dst_y = K22_LOGO_MARGIN_TOP_LEFT_PX;
            }
        }

        if (*g_ack_d3d_transform == 0) {
            draw_flags = K22_LOGO_FLAGS_LEGACY;
            src_w = K22_LOGO_WIDTH_LEGACY;
            src_x = K22_LOGO_SRC_X_LEGACY;
        } else {
            draw_flags = K22_LOGO_FLAGS_TRANSFORM;
            src_w = K22_LOGO_WIDTH_TRANSFORM;
            src_x = 0;
        }

        CRenderEngine_Draw2DPanelBitmapElement(
            dst_x,
            dst_y,
            (AcknexTypesBMAP *)(uintptr_t)g_core_state_75,
            src_x,
            K22_LOGO_SRC_Y,
            src_w,
            K22_LOGO_HEIGHT,
            draw_flags,
            1.0f,
            1.0f
        );
    }

    if ((u8)g_core_state_74 != 0U) {
        const char *shot_name = (const char *)(void *)&g_core_state_74;

        CAcknexApp_CaptureScreenshotToFile(shot_name);
        *(u8 *)(void *)&g_core_state_74 = 0U;
    }
}

/* Synchronizes material colors/scales, compiles any pending D3DXEffect, and updates cycle trig terms. */
void Acknex_CompileMaterialEffectAndSyncColors(AcknexTypesMATERIAL *mat)
{
    K22MaterialRuntime *mat_rt = (K22MaterialRuntime *)mat;
    const char *effect_source = mat->effect;

    sync_material_colors_and_scales(mat, mat_rt);

    if (effect_source != NULL && mat_rt->effect_com == NULL && g_ren_state_34 != 0U) {
        K22D3dxBufferOps *err_buffer = NULL;
        u32 source_len = (u32)strlen(effect_source);
        s32 compile_hr;

        mat->unused = 0;
        if ((s32)source_len < K22_SHADER_MAX_EMBEDDED_LEN && strstr(effect_source, ".fx") != NULL) {
            source_len = 0U;
            effect_source = (const char *)Acknex_FileLoadImpl(mat->effect, &source_len, NULL, 1);
        }

        compile_hr = mw_proc_00481008(
            (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_34,
            effect_source,
            source_len,
            NULL,
            NULL,
            0U,
            NULL,
            &mat_rt->effect_com,
            &err_buffer
        );

        if (effect_source != mat->effect) {
            Acknex_StrForNumImpl((void *)(uintptr_t)(const void *)effect_source);
        }

        if (compile_hr < 0) {
            char err_msg[K22_SHADER_ERR_BUF_SIZE];

            memset(err_msg, 0, sizeof(err_msg));
            if (mat->link.name != NULL) {
                strcpy(err_msg, mat->link.name);
            }
            if (err_buffer != NULL) {
                size_t used_len = strlen(err_msg);
                const char *compiler_text = err_buffer->lpVtbl->GetBufferPointer(err_buffer);

                strncat(err_msg, compiler_text, (sizeof(err_msg) - 1U) - used_len);
            }
            Acknex_ErrorDispatch_Error(K22_ERR_SHADER_COMPILE, err_msg, 0);
            Acknex_StrForNumImpl(mat->effect);
            mat->effect = NULL;
        } else {
            query_effect_semantics_and_handles(mat, mat_rt);
        }
    }

    if (((u32)mat->unused & K22_MTL_SEM_VEC_CYCLE) != 0U) {
        f32 cycle_ticks = (f32)(*g_ack_total_ticks % mat->cycle) / ACKNEX_FIXED_SCALE_F;
        f32 cycle_period = (f32)mat->cycle / ACKNEX_FIXED_SCALE_F;
        f32 phase = cycle_ticks / cycle_period;
        f32 angle_rad = phase * K22_TWO_PI_F;

        mat_rt->cycle_phase = phase;
        mat_rt->cycle_sin = sinf(angle_rad);
        mat_rt->cycle_cos = cosf(angle_rad);
        mat_rt->cycle_tan = tanf(angle_rad);
    }
}

/* Culls, clips, transforms, optionally subdivides, and dispatches a BSP surface polygon for drawing. */
void Acknex_RenderBspSurfacePolygon(K22BspRenderSurface *surface)
{
    const K22Vec3f *vertex_pool = (const K22Vec3f *)(uintptr_t)g_ren_state_478;
    const f32 *cam_pos = (const f32 *)(void *)&g_ren_state_475;
    const K22BspPlane *plane = surface->plane;
    const K22RenderAssetOps *level_asset = ((const K22RenderEntityOps *)(uintptr_t)g_ren_state_482)->asset;
    const K22WmbRenderLevel *level = (const K22WmbRenderLevel *)level_asset->model_data;
    const K22ViewFlagsOnly *active_view = (const K22ViewFlagsOnly *)(uintptr_t)g_active_view;
    const AcknexRenderApiK22BspClipPlane *clip_plane;
    K22BspVertOut *bsp_verts = (K22BspVertOut *)(void *)&g_core_state_212;
    K22Vec3f (*clip_bufs)[K22_BSP_CLIP_MAX_VERTS] = (K22Vec3f (*)[K22_BSP_CLIP_MAX_VERTS])(void *)&g_core_state_221;
    s32 invert_portal_clip;
    s32 num_verts = surface->num_verts;
    s32 vert_idx;
    s32 src_buf = 0;
    f32 cam_dot;

    if (plane->axis_type < 3) {
        cam_dot = cam_pos[plane->axis_type];
    } else {
        cam_dot = cam_pos[0] * plane->nx + cam_pos[1] * plane->ny + cam_pos[2] * plane->nz;
    }

    if ((surface->flags & K22_BSP_SURF_FLIPPED) == 0U) {
        if (cam_dot - plane->dist < -K22_BSP_PLANE_EPSILON_F) {
            return;
        }
    } else if (cam_dot - plane->dist > K22_BSP_PLANE_EPSILON_F) {
        return;
    }

    if (g_portal_pass_active != 0U && (active_view->flags & K22_VIEW_PORTAL_CLIP_FLAG) != 0U) {
        clip_plane = (const AcknexRenderApiK22BspClipPlane *)(uintptr_t)&g_ren_state_425;
        invert_portal_clip = 1;
    } else {
        clip_plane = (const AcknexRenderApiK22BspClipPlane *)(uintptr_t)&g_ren_state_405;
        invert_portal_clip = 0;
    }

    if (*g_ack_d3d_transform != 0 && (surface->flags & K22_BSP_SURF_NO_HW_TNL) == 0U) {
        const AcknexRenderApiK22BspClipPlane *near_plane = (const AcknexRenderApiK22BspClipPlane *)(uintptr_t)&g_ren_state_421;
        const AcknexRenderApiK22BspClipPlane *test_plane = clip_plane;
        s32 portal_first = invert_portal_clip;

        for (vert_idx = 0; vert_idx < num_verts; vert_idx += 1) {
            K22Vec3f pos = fetch_bsp_surface_vertex(level, vertex_pool, surface, vert_idx);

            bsp_verts[vert_idx].world_x = pos.x;
            bsp_verts[vert_idx].world_y = pos.y;
            bsp_verts[vert_idx].world_z = pos.z;
        }

        while (test_plane != NULL) {
            s32 outside_count = 0;

            for (vert_idx = 0; vert_idx < num_verts; vert_idx += 1) {
                f32 side = bsp_verts[vert_idx].world_x * test_plane->nx +
                           bsp_verts[vert_idx].world_y * test_plane->ny +
                           bsp_verts[vert_idx].world_z * test_plane->nz - test_plane->dist;

                if (side < 0.0f) {
                    if (portal_first != 0) {
                        return;
                    }
                    outside_count += 1;
                } else if (portal_first == 0) {
                    break;
                }
            }

            if (outside_count == num_verts && portal_first == 0) {
                return;
            }
            portal_first = 0;
            {
                const AcknexRenderApiK22BspClipPlane *next_plane = test_plane->next;

                test_plane = next_plane;
            }
        }

        for (vert_idx = 0; vert_idx < num_verts; vert_idx += 1) {
            f32 near_side = bsp_verts[vert_idx].world_x * near_plane->nx +
                            bsp_verts[vert_idx].world_y * near_plane->ny +
                            bsp_verts[vert_idx].world_z * near_plane->nz - near_plane->dist;

            if (near_side >= 0.0f) {
                break;
            }
        }
        if (vert_idx == num_verts) {
            return;
        }

        g_ren_state_402 = (u32)(uintptr_t)bsp_verts;
        if ((surface->flags & K22_BSP_SURF_FLIPPED) == 0U) {
            write_f32_slot(&g_ren_state_398, plane->nx);
            write_f32_slot(&g_ren_state_399, plane->ny);
            write_f32_slot(&g_ren_state_400, plane->nz);
        } else {
            write_f32_slot(&g_ren_state_398, -plane->nx);
            write_f32_slot(&g_ren_state_399, -plane->ny);
            write_f32_slot(&g_ren_state_400, -plane->nz);
        }
        g_ren_state_401 = (u32)(uintptr_t)surface;
        write_f32_slot(&g_ren_state_397, level->scale);
        g_ren_state_395 = (u32)num_verts;

        if ((surface->texinfo->flags & K22_TEXINFO_SPECIAL_OR_SKY) == 0U) {
            if ((active_view->flags & K22_VIEW_SKY_OR_MIRROR_FLAG) != 0U) {
                surface->flags |= K22_BSP_SURF_VIEW_MARK;
            }
            CRenderEngine_RenderLightmappedBspSurface();
            return;
        }
        clip_plane = NULL;
    }

    for (vert_idx = 0; vert_idx < num_verts; vert_idx += 1) {
        clip_bufs[0][vert_idx] = fetch_bsp_surface_vertex(level, vertex_pool, surface, vert_idx);
    }

    while (clip_plane != NULL) {
        s32 any_inside = 0;
        s32 dst_buf = src_buf ^ 1;
        s32 out_count;

        if (num_verts < 1) {
            return;
        }
        out_count = clip_polygon_against_plane(
            clip_bufs[src_buf],
            num_verts,
            clip_bufs[dst_buf],
            clip_plane,
            &any_inside
        );
        if (any_inside == 0 || out_count < 3) {
            return;
        }
        {
            const AcknexRenderApiK22BspClipPlane *next_plane = clip_plane->next;

            clip_plane = next_plane;
        }
        num_verts = out_count;
        src_buf = dst_buf;
    }

    {
        f32 sum_screen_x = 0.0f;
        f32 sum_screen_y = 0.0f;
        f32 max_inv_z = 0.0f;
        s32 subdivide = 0;
        s32 center_active = 0;
        K22BspVertOut *out_vert = bsp_verts;
        f32 min_x = read_f32_slot(&g_ren_state_527);
        f32 max_x = read_f32_slot(&g_ren_state_528);
        f32 min_y = read_f32_slot(&g_ren_state_529);
        f32 max_y = read_f32_slot(&g_ren_state_530);
        f32 vp_cx = read_f32_slot(&g_ren_state_561);
        f32 vp_cy = read_f32_slot(&g_ren_state_562);
        f32 vp_sx = read_f32_slot(&g_ren_state_563);
        f32 vp_sy = read_f32_slot(&g_ren_state_564);

        if (*g_ack_d3d_lightres != 0 &&
            g_ren_state_481 == 0U &&
            surface->tex_flag_0c != 0U &&
            surface->tex_slot_08 == g_ren_state_104) {
            memset(&bsp_verts[0], 0, sizeof(bsp_verts[0]));
            subdivide = 1;
            center_active = 1;
            out_vert = &bsp_verts[1];
        }

        for (vert_idx = 0; vert_idx < num_verts; vert_idx += 1) {
            K22Vec3f world_delta;
            K22Vec3f view_vec;
            f32 inv_z;
            f32 screen_x;
            f32 screen_y;
            K22Vec3f src_pos = clip_bufs[src_buf][vert_idx];

            world_delta.x = src_pos.x - cam_pos[0];
            world_delta.y = src_pos.y - cam_pos[1];
            world_delta.z = src_pos.z - cam_pos[2];
            CMath_TransformVectorToViewSpace(&world_delta, &view_vec);
            if (view_vec.z < K22_BSP_MIN_VIEW_Z_F) {
                view_vec.z = K22_BSP_MIN_VIEW_Z_F;
            }

            inv_z = 1.0f / view_vec.z;
            screen_x = vp_sx * view_vec.x * inv_z + vp_cx;
            screen_y = vp_cy - view_vec.y * vp_sy * inv_z;

            if (g_render_inflate_px > 0.0f) {
                sum_screen_x += screen_x;
                sum_screen_y += screen_y;
            }

            if (inv_z > max_inv_z) {
                max_inv_z = inv_z;
                center_active = subdivide;
            }

            out_vert->world_x = src_pos.x;
            out_vert->world_y = src_pos.y;
            out_vert->world_z = src_pos.z;
            out_vert->screen_x = clamp_f32_bounds(screen_x, min_x, max_x);
            out_vert->screen_y = clamp_f32_bounds(screen_y, min_y, max_y);
            out_vert->inv_z = inv_z;

            if (center_active != 0) {
                bsp_verts[0].world_x += src_pos.x;
                bsp_verts[0].world_y += src_pos.y;
                bsp_verts[0].world_z += src_pos.z;
            }

            out_vert += 1;
        }

        if (max_inv_z < read_f32_slot(&g_ren_state_503) &&
            (surface->flags & K22_BSP_SURF_NO_HW_TNL) == 0U) {
            return;
        }

        if (g_render_inflate_px > 0.0f && num_verts > 0) {
            f32 center_sx = sum_screen_x / (f32)num_verts;
            f32 center_sy = sum_screen_y / (f32)num_verts;
            f32 clamp_x0 = read_f32_slot(&g_ren_state_531);
            f32 clamp_x1 = read_f32_slot(&g_ren_state_532);
            f32 clamp_y0 = read_f32_slot(&g_ren_state_533);
            f32 clamp_y1 = read_f32_slot(&g_ren_state_534);

            for (vert_idx = 0; vert_idx < num_verts; vert_idx += 1) {
                f32 delta_x = bsp_verts[vert_idx].screen_x - center_sx;
                f32 delta_y = bsp_verts[vert_idx].screen_y - center_sy;
                f32 radial_len = sqrtf(delta_x * delta_x + delta_y * delta_y);
                f32 scale_step = g_render_inflate_px / radial_len;
                f32 inflated_x = scale_step * delta_x + bsp_verts[vert_idx].screen_x;
                f32 inflated_y = scale_step * delta_y + bsp_verts[vert_idx].screen_y;

                bsp_verts[vert_idx].screen_x = clamp_f32_bounds(inflated_x, clamp_x0, clamp_x1);
                bsp_verts[vert_idx].screen_y = clamp_f32_bounds(inflated_y, clamp_y0, clamp_y1);
            }
        }

        if (center_active != 0) {
            f32 inv_count = 1.0f / (f32)num_verts;
            K22Vec3f center_delta;
            K22Vec3f center_view;

            bsp_verts[0].world_x *= inv_count;
            bsp_verts[0].world_y *= inv_count;
            bsp_verts[0].world_z *= inv_count;

            center_delta.x = bsp_verts[0].world_x - cam_pos[0];
            center_delta.y = bsp_verts[0].world_y - cam_pos[1];
            center_delta.z = bsp_verts[0].world_z - cam_pos[2];
            CMath_TransformVectorToViewSpace(&center_delta, &center_view);
            if (center_view.z < K22_BSP_MIN_VIEW_Z_F) {
                center_view.z = K22_BSP_MIN_VIEW_Z_F;
            }

            bsp_verts[0].inv_z = 1.0f / center_view.z;
            bsp_verts[0].screen_x = vp_sx * center_view.x * bsp_verts[0].inv_z + vp_cx;
            bsp_verts[0].screen_y = vp_cy - center_view.y * vp_sy * bsp_verts[0].inv_z;
            *out_vert = bsp_verts[1];
            num_verts += 2;
        }

        write_f32_slot(&g_ren_state_396, max_inv_z);
        g_ren_state_395 = (u32)num_verts;
        g_ren_state_401 = (u32)(uintptr_t)surface;
        g_ren_state_402 = (u32)(uintptr_t)bsp_verts;

        if ((active_view->flags & K22_VIEW_SKY_OR_MIRROR_FLAG) != 0U) {
            surface->flags |= K22_BSP_SURF_VIEW_MARK;
        }

        CRenderEngine_RenderSpecialOrSkyBspSurface();
    }
}

/* Sanitizes black entries in a 256-color palette and uploads it to Direct3D. */
void Acknex_SetEngineColorPalette(void *palette)
{
    if (palette != NULL) {
        Acknex_SanitizePaletteBlackEntries((u32)(uintptr_t)palette);
        CAcknexApp_SetD3DPaletteEntries(palette);
    }
}

/* Completes post-frame overlays, closes the D3D scene pass, and restores window focus state. */
void Acknex_FinishFrameRenderingPass(void)
{
    g_core_state_224 = 0U;
    if (g_d3d_device_ready == 0U || g_bsp_state_2 == 0U || g_ren_state_624 == 0U) {
        return;
    }

    Acknex_RenderPostFrameOverlays();
    CRenderEngine_FinishD3DScenePass();
    CAcknexApp_RestoreAppFocus();
}

/* Selects up to 4 nearest in-range WMB ambient sound emitters and updates their audio channels. */
void Acknex_SelectAndBindActiveHardwareLights(void)
{
    K22WmbAmbientSoundSlot **active_slots = (K22WmbAmbientSoundSlot **)(void *)&g_ent_state_44;
    const K22WmbSceneHeader *scene_hdr = (const K22WmbSceneHeader *)(uintptr_t)g_bsp_state_14;
    f32 active_dists[K22_ACTIVE_AMBIENT_SLOT_COUNT];
    f32 cutoff_dist = K22_AMBIENT_MAX_DIST_INIT_F;
    f32 farthest_active_dist = 0.0f;
    s32 farthest_slot_idx = -1;
    s32 slot_idx;
    s32 sound_idx;

    for (slot_idx = 0; slot_idx < K22_ACTIVE_AMBIENT_SLOT_COUNT; slot_idx += 1) {
        K22WmbAmbientSoundSlot *slot = active_slots[slot_idx];

        active_dists[slot_idx] = 0.0f;
        if (slot != NULL) {
            f32 dist = CAudioMgr_ComputeManhattanDistanceToListener(&slot->pos);

            if (dist <= slot->range) {
                active_dists[slot_idx] = dist;
                if (dist > cutoff_dist) {
                    cutoff_dist = dist;
                }
                if (dist > farthest_active_dist) {
                    farthest_active_dist = dist;
                    farthest_slot_idx = slot_idx;
                }
            } else {
                CAudioMgr_PlayOrUpdateSoundChannel(NULL, (s32)(intptr_t)slot, 0, NULL, NULL, 0.0f, 0U);
                active_slots[slot_idx] = NULL;
            }
        }
    }

    for (sound_idx = 0; sound_idx < scene_hdr->num_ambient_sounds; sound_idx += 1) {
        K22WmbAmbientSoundSlot *candidate = &scene_hdr->ambient_sounds[sound_idx];
        f32 dist = CAudioMgr_ComputeManhattanDistanceToListener(&candidate->pos);

        if (dist <= cutoff_dist && dist <= candidate->range) {
            s32 already_active = 0;

            for (slot_idx = 0; slot_idx < K22_ACTIVE_AMBIENT_SLOT_COUNT; slot_idx += 1) {
                if (candidate == active_slots[slot_idx]) {
                    already_active = 1;
                    break;
                }
            }

            if (already_active == 0) {
                s32 placed = 0;

                for (slot_idx = 0; slot_idx < K22_ACTIVE_AMBIENT_SLOT_COUNT; slot_idx += 1) {
                    if (active_slots[slot_idx] == NULL) {
                        activate_ambient_sound_slot(active_slots, active_dists, slot_idx, candidate, dist);
                        placed = 1;
                        break;
                    }
                }

                if (placed == 0 && farthest_slot_idx >= 0 && dist < active_dists[farthest_slot_idx]) {
                    CAudioMgr_PlayOrUpdateSoundChannel(
                        NULL, (s32)(intptr_t)active_slots[farthest_slot_idx], 0, NULL, NULL, 0.0f, 0U);
                    activate_ambient_sound_slot(active_slots, active_dists, farthest_slot_idx, candidate, dist);
                    farthest_slot_idx = -1;
                }
            }
        }
    }
}

/* Releases all D3D texture slots associated with a BMAP and clears its loaded flags. */
void Acknex_BmapPurgeImpl(AcknexTypesBMAP *bmap)
{
    K22Bmap *bmap_ext = (K22Bmap *)bmap;
    s32 tile_idx;

    if (bmap_ext == NULL) {
        return;
    }

    if (bmap_ext->base.d3dtex != NULL) {
        CRenderEngine_PurgeDeviceTextures((u32)(uintptr_t)bmap_ext->base.d3dtex);
        bmap_ext->base.d3dtex = NULL;

        for (tile_idx = 0; tile_idx < BMAP_MAX_TEX_TILES - 1; tile_idx += 1) {
            if (bmap_ext->d3dtex_extra[tile_idx] == NULL) {
                break;
            }
            CRenderEngine_PurgeDeviceTextures((u32)(uintptr_t)bmap_ext->d3dtex_extra[tile_idx]);
            bmap_ext->d3dtex_extra[tile_idx] = NULL;
        }
    }

    bmap_ext->base.flags &= (s32)K22_BMAP_PURGE_CLEAR_MASK;
}

/* Configures stencil shadow mode for the active view, collects entities, and renders the scene pass. */
void Acknex_ExecuteSceneRenderPass(void)
{
    const K22ViewFlagsOnly *active_view = (const K22ViewFlagsOnly *)(uintptr_t)g_active_view;

    if ((active_view->flags & K22_VIEW_NO_SHADOWS_FLAG) != 0U) {
        g_ent_state_97 = 0U;
    } else if (*g_ack_shadow_stencil == 0 || (g_bsp_state_3 & K22_SHADOW_STENCIL_WORLD_BIT) == 0U) {
        g_ent_state_97 = 1U;
    } else {
        g_ent_state_97 = 2U;
    }

    CWorldEntityMgr_CollectAndDepthSortVisibleEntities();
    CWorldEntityMgr_RenderAllViewsAndSceneFrame();
}

/* Frees the cached level/render string buffer and resets the Direct3D render pipeline. */
void Acknex_ResetRenderPipelineAndFlags(void)
{
    if (g_bsp_state_100 != 0U) {
        Acknex_StrForNumImpl((void *)(uintptr_t)g_bsp_state_100);
        g_bsp_state_100 = 0U;
    }

    CAcknexApp_ResetRenderPipeline();
}

/* Parses a WDL BMAP declaration with optional x/y/w/h crop arguments and creates the BMAP. */
s32 Acknex_ParseScriptBmapDeclaration(const char *bmap_name)
{
    const char *image_filename;
    s32 crop_x;
    s32 crop_y;
    s32 crop_w;
    s32 crop_h;

    if (CScriptCompiler_ExpectParameterToken() != 0U) {
        return -1;
    }

    image_filename = (const char *)(uintptr_t)g_ren_state_56;
    g_ren_state_55 = 0U;

    if (Acknex_ParseIntegerParameter() != 0) {
        if ((g_ren_state_57 & K22_PARSER_SKIP_EXEC_FLAG) == 0U) {
            return (Acknex_BmapCreateImpl(image_filename, bmap_name, 0, 0, 0, 0, 0) != NULL) ? 1 : -1;
        }
        return 1;
    }

    crop_x = (s32)g_ren_state_54;
    if (Acknex_ParseIntegerParameter() != 0) {
        return -1;
    }
    crop_y = (s32)g_ren_state_54;
    if (Acknex_ParseIntegerParameter() != 0) {
        return -1;
    }
    crop_w = (s32)g_ren_state_54;
    if (Acknex_ParseIntegerParameter() != 0) {
        return -1;
    }
    crop_h = (s32)g_ren_state_54;

    if ((g_ren_state_57 & K22_PARSER_SKIP_EXEC_FLAG) == 0U) {
        return (Acknex_BmapCreateImpl(image_filename, bmap_name, crop_x, crop_y, crop_w, crop_h, 0) != NULL) ? 1 : -1;
    }
    return 1;
}

/* Allocates or redefines a BMAP object and optionally loads a cropped region from disk. */
K22Bmap *Acknex_BmapCreateImpl(
    const char *filename,
    const char *name,
    s32 crop_x,
    s32 crop_y,
    s32 crop_w,
    s32 crop_h,
    s32 create_mode)
{
    K22Bmap *bmap_obj = NULL;
    K22SymbolNode *sym_node = NULL;
    s32 reuse_existing = 0;

    if (name != NULL) {
        g_ren_state_53 = 2U;
        if (Acknex_RegisterSymbol(name, K22_SYM_BMAP_TYPE, NULL, 0) == K22_SYM_DUPLICATE_ABORT) {
            return NULL;
        }
        sym_node = (K22SymbolNode *)(uintptr_t)g_ren_state_48;
        if (sym_node == NULL) {
            return NULL;
        }

        bmap_obj = (K22Bmap *)sym_node->obj_ptr;
        if (bmap_obj != NULL) {
            if ((g_ren_state_57 & K22_PARSER_REDEFINE_ALLOW_FLAG) == 0U) {
                const char *type_desc = Acknex_LookupTypeDescriptor(sym_node->sym_type);

                CScriptCompiler_ReportScriptError("Double definition", name, type_desc, type_desc, "182");
                return NULL;
            }

            Acknex_BmapPurgeImpl(&bmap_obj->base);
            if (((u32)bmap_obj->base.flags & K22_BMAP_FLAG_SYSMEM_COPY) != 0U &&
                bmap_obj->base.pixels != NULL) {
                Acknex_StrForNumImpl(bmap_obj->base.pixels);
                bmap_obj->base.pixels = NULL;
            }
            bmap_obj->base.width = 0;
            bmap_obj->base.height = 0;
            bmap_obj->base.flags = 0;
            reuse_existing = 1;
        }
    }

    if (reuse_existing == 0) {
        K22Bmap *list_head = (K22Bmap *)(uintptr_t)g_ren_state_46;

        bmap_obj = (K22Bmap *)Acknex_AllocZeroMemory((u32)sizeof(K22Bmap));
        if (list_head == NULL) {
            bmap_obj->base.link.index = (s32)K22_BMAP_HANDLE_BASE;
        } else {
            bmap_obj->base.link.index = list_head->base.link.index + 1;
        }

        bmap_obj->base.link.next = &list_head->base.link;
        g_ren_state_46 = (u32)(uintptr_t)bmap_obj;

        if (name != NULL) {
            sym_node->obj_ptr = bmap_obj;
            bmap_obj->base.link.name = sym_node->sym_name;
        }
    }

    if ((g_ren_state_57 & K22_PARSER_NO_LOAD_FLAG) != 0U) {
        return NULL;
    }

    if (create_mode == 0) {
        g_ren_state_1 = 1U;
        g_ren_state_53 = 3U;
        CAssetLoader_LoadBmapRegionFromImageFile(&bmap_obj->base, filename, crop_x, crop_y, crop_w, crop_h);
        return bmap_obj;
    }

    bmap_obj->base.bytespp = create_mode;
    bmap_obj->base.pixels = (u8 *)(uintptr_t)(const void *)filename;
    bmap_obj->base.width = crop_w;
    bmap_obj->base.height = crop_h;
    return bmap_obj;
}

/* Updates material color parameters and shader state across every registered material. */
void Acknex_UpdateAllMaterials(void)
{
    AcknexTypesMATERIAL *mat = (AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_52;

    while (mat != NULL) {
        Acknex_CompileMaterialEffectAndSyncColors(mat);
        mat = (AcknexTypesMATERIAL *)mat->link.next;
    }
}

/* Ensures the D3D renderer is initialized and opens a device scene for rendering. */
s32 Acknex_BeginRenderScenePass(void)
{
    if (g_bsp_state_2 == 0U) {
        return 1;
    }

    if (g_ren_state_624 == 0U) {
        Acknex_InitD3DRendererSubsystem();
        g_ren_state_624 = 1U;
    }

    g_pD3DDevice = (K22IDirect3DDevice9 *)(intptr_t)Acknex_DrawBeginImpl();
    return (g_pD3DDevice != NULL) ? 1 : 0;
}

/* Recovers any lost D3D device and calls BeginScene if not already inside a scene. */
s32 Acknex_DrawBeginImpl(void)
{
    K22DeviceBeginSceneOps *device = (K22DeviceBeginSceneOps *)(uintptr_t)g_ren_state_72;

    if ((u8)g_ren_state_79 != 0U) {
        return (s32)(intptr_t)device;
    }

    if (device == NULL ||
        CAcknexApp_HandleDeviceLost((struct CAcknexApp *)(void *)&g_acknex_app) < 0 ||
        device->lpVtbl->BeginScene(device) < 0) {
        return 0;
    }

    *(u8 *)(void *)&g_ren_state_79 = 1U;
    return (s32)(intptr_t)device;
}

/* Allocates and initializes a new MATERIAL object with default Acknex lighting values. */
AcknexTypesMATERIAL *Acknex_MtlCreateImpl(const char *name)
{
    AcknexTypesMATERIAL *mat = (AcknexTypesMATERIAL *)Acknex_AllocateObjectHeader(
        name,
        K22_MTL_SYMBOL_TYPE,
        K22_MTL_HANDLE_TYPE_TAG,
        K22_MTL_STRUCT_ALLOC_SIZE,
        (void **)(void *)&g_ren_state_52
    );

    g_core_state_94 = (u32)(uintptr_t)mat;
    mat->diffuse_blue = K22_MTL_DEF_COLOR_255;
    mat->diffuse_green = K22_MTL_DEF_COLOR_255;
    mat->diffuse_red = K22_MTL_DEF_COLOR_255;
    mat->ambient_blue = K22_MTL_DEF_COLOR_255;
    mat->ambient_green = K22_MTL_DEF_COLOR_255;
    mat->ambient_red = K22_MTL_DEF_COLOR_255;
    mat->map_blue = K22_MTL_DEF_COLOR_255;
    mat->map_green = K22_MTL_DEF_COLOR_255;
    mat->map_red = K22_MTL_DEF_COLOR_255;
    mat->alpha = K22_MTL_DEF_ALPHA_100;
    mat->sun_albedo = K22_MTL_DEF_SUN_ALBEDO;
    mat->cycle = K22_MTL_DEF_CYCLE_480;
    return mat;
}

/* Registers the 256 builtin legacy color index script variables (_loc255 .. _loc0). */
void Acknex_RegisterBuiltinColorVariables(void)
{
    char color_var_name[16];
    s32 color_index;

    memcpy(color_var_name, "_loc256", 8);
    for (color_index = K22_BUILTIN_COLOR_COUNT - 1; color_index >= 0; color_index -= 1) {
        _itoa(color_index, &color_var_name[4], 10);
        Acknex_DefineGlobalScriptVarOrArray(color_var_name, K22_COLOR_VAR_TYPE, K22_COLOR_VAR_FLAGS, 0, NULL);
    }

    g_scr_state_177 = g_core_state_154;
}

/* Updates mouse touch/enable flags and draws the hardware/software mouse cursor bitmap. */
void Acknex_RenderMouseCursor(void)
{
    AcknexTypesBMAP *cursor_bmap;

    if (*g_ack_mouse_mode == 0) {
        return;
    }

    if (g_mouse_picked_entity != NULL &&
        ((u32)g_mouse_picked_entity->flags & K22_CURSOR_HIT_ENTITY_FLAG) != 0U) {
        *g_ack_touch_state |= (var)K22_CURSOR_TOUCH_HIT_BIT;
    } else {
        *g_ack_touch_state &= (var)(~K22_CURSOR_TOUCH_HIT_BIT);
    }
    *g_ack_touch_state &= (var)K22_CURSOR_TOUCH_CLEAR_MASK;

    cursor_bmap = (AcknexTypesBMAP *)(uintptr_t)g_app_state_22;
    if (cursor_bmap != NULL && *g_ack_mouse_sync == 0) {
        CRenderEngine_Draw2DPanelBitmapElement(
            g_ack_mouse_pos[0] >> ACK_FIXED_SHIFT,
            g_ack_mouse_pos[1] >> ACK_FIXED_SHIFT,
            cursor_bmap,
            0,
            0,
            cursor_bmap->width,
            cursor_bmap->height,
            K22_CURSOR_DRAW_FLAGS,
            1.0f,
            1.0f
        );
    }
}

/* Returns the BMAP corresponding to a sprite entity frame or a model entity skin index. */
AcknexTypesBMAP *Acknex_BmapForEntityImpl(AcknexTypesENTITY *entity, var frame)
{
    K22RenderEntityOps *entity_ops = (K22RenderEntityOps *)entity;
    const K22RenderAssetOps *asset;
    s32 target_index;

    if (entity_ops == NULL) {
        return NULL;
    }

    asset = entity_ops->lod_asset;
    if (asset == NULL) {
        asset = entity_ops->asset;
        if (asset == NULL) {
            return NULL;
        }
    }

    target_index = frame >> ACK_FIXED_SHIFT;

    if ((asset->flags & K22_ASSET_SPRITE_FLAG) != 0U) {
        const K22SpriteData *sprite_data;
        s32 frame_idx;

        Acknex_EntPreloadImpl(entity);
        if (target_index == 0) {
            target_index = entity->frame >> ACK_FIXED_SHIFT;
        }
        sprite_data = (const K22SpriteData *)asset->model_data;
        frame_idx = target_index - 1;
        if (frame_idx < 0) {
            return &sprite_data->frames[0]->base;
        }
        if (frame_idx > sprite_data->frame_count - 1) {
            frame_idx = sprite_data->frame_count - 1;
        }
        return &sprite_data->frames[frame_idx]->base;
    }

    if ((asset->flags & K22_ASSET_MODEL_OR_TERRAIN_FLAG) != 0U) {
        const K22ModelSkinData *model_data;
        const u8 *skin_table;
        s32 skin_idx;

        Acknex_EntPreloadImpl(entity);
        model_data = (const K22ModelSkinData *)asset->model_data;
        if (target_index == 0) {
            target_index = entity->skin >> ACK_FIXED_SHIFT;
        }
        skin_table = (const u8 *)model_data + model_data->skin_offset;
        skin_idx = target_index - 1;
        if (skin_idx < 0) {
            return (AcknexTypesBMAP *)(uintptr_t)(const void *)skin_table;
        }
        if (skin_idx > model_data->skin_count - 1) {
            skin_idx = model_data->skin_count - 1;
        }
        return (AcknexTypesBMAP *)(uintptr_t)(const void *)(skin_table + (size_t)skin_idx * sizeof(K22Bmap));
    }

    return NULL;
}

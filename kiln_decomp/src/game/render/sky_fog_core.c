/* Implements D3D fog states, viewport/clip-plane clipping, sky projection setup, and clipped sprite polygon rasterization. */
#include "render/sky_fog_core.h"

#include <math.h>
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

static void accumulate_sky_vertex_bounds(const K22SkyScreenVert *vert)
{
    f32 min_sx = read_state_f32(&g_ren_state_238);
    f32 max_sx = read_state_f32(&g_ren_state_150);
    f32 min_sy = read_state_f32(&g_ren_state_239);
    f32 max_sy = read_state_f32(&g_ren_state_151);
    f32 min_rhw = read_state_f32(&g_ren_state_240);
    f32 max_rhw = read_state_f32(&g_ren_state_152);

    if (vert->sx < min_sx) {
        write_state_f32(&g_ren_state_238, vert->sx);
    }
    if (max_sx < vert->sx) {
        write_state_f32(&g_ren_state_150, vert->sx);
    }
    if (vert->sy < min_sy) {
        write_state_f32(&g_ren_state_239, vert->sy);
    }
    if (max_sy < vert->sy) {
        write_state_f32(&g_ren_state_151, vert->sy);
    }
    if (vert->rhw < min_rhw) {
        write_state_f32(&g_ren_state_240, vert->rhw);
    }
    if (max_rhw < vert->rhw) {
        write_state_f32(&g_ren_state_152, vert->rhw);
    }
}

/* Sets cached D3D fog enable state and fog color (negative fog_color disables fog). */
void K22_FASTCALL CRenderEngine_SetFogEnableState(s32 fog_color)
{
    K22SkyCoreD3dDevice9 *device;

    if ((u32)fog_color == g_ren_state_207) {
        return;
    }

    device = *(K22SkyCoreD3dDevice9 **)(void *)&g_pD3DDevice;
    g_ren_state_207 = (u32)fog_color;

    if (fog_color < 0) {
        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGENABLE, 0U);
        return;
    }

    device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGENABLE, 1U);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGCOLOR, (u32)fog_color);
}

/* Updates the D3D projection matrix for near/far or doubled-far skybox rendering. */
void CRenderEngine_SetD3DUserClipPlane3(s32 far_mode)
{
    K22SkyCoreD3dDevice9 *primary_device;
    K22Mat4x4 *proj_matrix;
    f32 z_far;

    if (*g_ack_d3d_transform == 0) {
        return;
    }

    z_far = read_state_f32(&g_ren_state_597);
    if (far_mode == 0) {
        z_far += z_far;
    }

    proj_matrix = (K22Mat4x4 *)(void *)&g_bsp_state_44;
    mw_proc_0047e9c9(
        proj_matrix,
        read_state_f32(&g_ren_state_548),
        read_state_f32(&g_ren_state_547),
        read_state_f32(&g_ren_state_596),
        z_far);

    primary_device = *(K22SkyCoreD3dDevice9 **)(void *)&g_ren_state_34;
    primary_device->lpVtbl->SetTransform(primary_device, K22_D3DTS_PROJECTION, proj_matrix);
}

/* Computes Cohen-Sutherland 2D viewport clip outcode bits for screen point (pos_x, pos_y). */
u32 K22_COM_CALL CRenderEngine_ComputeClipRectOutcode(f32 pos_x, f32 pos_y)
{
    f32 left = read_state_f32(&g_ren_state_535);
    f32 right = read_state_f32(&g_ren_state_536);
    f32 top = read_state_f32(&g_ren_state_537);
    f32 bottom = read_state_f32(&g_ren_state_538);
    u32 outcode = 0U;

    if (pos_y > bottom) {
        outcode = K22_CLIP_OUT_BOTTOM;
    } else if (pos_y < top) {
        outcode = K22_CLIP_OUT_TOP;
    }

    if (pos_x > right) {
        return outcode | K22_CLIP_OUT_RIGHT;
    }
    if (pos_x < left) {
        outcode |= K22_CLIP_OUT_LEFT;
    }
    return outcode;
}

/* Tests a 3D world point against the active axis-aligned portal clip plane. */
s32 CRenderEngine_TestPointAgainstClipPlane(const K22Vec3f *point)
{
    const K22SkyFogView *active_view = (const K22SkyFogView *)g_active_view;
    f32 coord;

    if ((active_view->flags & K22_SKY_PORTAL_CLIP_VIEW_BIT) == 0U) {
        return 0;
    }

    switch (g_portal_viewport_x) {
    case 1:
        coord = point->x;
        return (g_portal_viewport_y <= coord) ? 1 : 0;
    case 2:
        coord = point->x;
        return (coord <= g_portal_viewport_y) ? 1 : 0;
    case 3:
        coord = point->y;
        return (g_portal_viewport_y <= coord) ? 1 : 0;
    case 4:
        coord = point->y;
        return (coord <= g_portal_viewport_y) ? 1 : 0;
    case 5:
        coord = point->z;
        return (g_portal_viewport_y <= coord) ? 1 : 0;
    case 6:
        coord = point->z;
        return (coord <= g_portal_viewport_y) ? 1 : 0;
    default:
        return 0;
    }
}

/* Expands the cached sky screen bounding box and reciprocal-W range over projected BSP vertices. */
void CRenderEngine_AccumulateSkySurfaceBounds(s32 vertex_count, const K22SkyScreenVert *verts)
{
    s32 index;

    for (index = 0; index < vertex_count; index++) {
        accumulate_sky_vertex_bounds(&verts[index]);
    }
}

/* Applies or disables fog for the active entity using the per-index view fog color palette. */
u32 CRenderEngine_UpdateViewFogState(void)
{
    const K22SkyEntity *entity = (const K22SkyEntity *)(uintptr_t)g_bsp_state_43;
    const s32 *fog_palette = (const s32 *)(const void *)&g_ren_state_619;

    if (g_ren_state_107 != 0 && (entity->render_flags & K22_SKY_ENT_FLAG_INVISIBLE_OR_NOFOG) == 0U) {
        g_ren_state_110 = fog_palette[g_ren_state_107];
        CRenderEngine_SetFogEnableState(g_ren_state_110);
        return 1U;
    }

    if (g_ren_state_207 != K22_SKY_FOG_DISABLED_SENTINEL) {
        K22SkyCoreD3dDevice9 *device = *(K22SkyCoreD3dDevice9 **)(void *)&g_pD3DDevice;

        g_ren_state_207 = K22_SKY_FOG_DISABLED_SENTINEL;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGENABLE, 0U);
    }
    return 0U;
}

/* Rotates the view basis and eye offset by the mirror entity's orientation and updates world transform. */
void CRenderEngine_SetupMirrorReflectionClipPlane(void)
{
    K22SkyEntity *entity = (K22SkyEntity *)(uintptr_t)g_bsp_state_43;
    K22Mat3x3 *mirror_rot = (K22Mat3x3 *)(void *)&g_ren_state_404;
    K22Vec3f *rel_eye_pos = (K22Vec3f *)(void *)&g_ren_state_475;
    K22Vec3f *view_basis = (K22Vec3f *)(void *)&g_ren_state_134;

    if ((entity->render_flags & K22_SKY_ENT_FLAG_ROT_DIRTY) != 0U) {
        Acknex_BuildRotationMatrix3x3FromEulerDeg(&entity->angles_deg, mirror_rot);
        CWorldEntityMgr_CopyMatrix3x3(mirror_rot, &entity->rot_matrix);
        entity->render_flags &= ~K22_SKY_ENT_FLAG_ROT_DIRTY;
    } else {
        CWorldEntityMgr_CopyMatrix3x3(&entity->rot_matrix, mirror_rot);
    }

    CMath_TransformVectorByMatrix3x3(rel_eye_pos, mirror_rot, rel_eye_pos);
    CMath_TransformVectorByMatrix3x3(&view_basis[0], mirror_rot, &view_basis[0]);
    CMath_TransformVectorByMatrix3x3(&view_basis[1], mirror_rot, &view_basis[1]);
    CMath_TransformVectorByMatrix3x3(&view_basis[2], mirror_rot, &view_basis[2]);

    if (*g_ack_d3d_transform != 0) {
        K22SkyCoreD3dDevice9 *primary_device = *(K22SkyCoreD3dDevice9 **)(void *)&g_ren_state_34;
        const K22Vec3f *entity_pos = (const K22Vec3f *)(const void *)&g_ren_state_469;
        const K22Mat4x4 *world_mat = CRenderEngine_BuildWorldMatrixFromPosAnglesScale(
            entity_pos,
            &entity->angles_deg,
            NULL,
            0);

        primary_device->lpVtbl->SetTransform(primary_device, 256U, world_mat);
    }
}

/* Clips a 2D line segment (start_x,start_y)-(end_x,end_y) against the viewport clip rectangle using Cohen-Sutherland. */
u8 K22_FASTCALL CRenderEngine_Clip2DLineSegmentToViewport(f32 *start_x, f32 *start_y, f32 *end_x, f32 *end_y)
{
    f32 left = read_state_f32(&g_ren_state_535);
    f32 right = read_state_f32(&g_ren_state_536);
    f32 top = read_state_f32(&g_ren_state_537);
    f32 bottom = read_state_f32(&g_ren_state_538);
    u32 code0 = CRenderEngine_ComputeClipRectOutcode(*start_x, *start_y);
    u32 code1 = CRenderEngine_ComputeClipRectOutcode(*end_x, *end_y);

    while ((code0 | code1) != 0U) {
        u32 outside_code;
        f32 clipped_x;
        f32 clipped_y;
        u32 updated_code;

        if ((code0 & code1) != 0U) {
            return 0U;
        }

        outside_code = (code0 != 0U) ? code0 : code1;
        if ((outside_code & K22_CLIP_OUT_BOTTOM) != 0U) {
            clipped_y = bottom;
            clipped_x = (((*end_x - *start_x) * (clipped_y - *start_y)) / (*end_y - *start_y)) + *start_x;
        } else if ((outside_code & K22_CLIP_OUT_TOP) != 0U) {
            clipped_y = top;
            clipped_x = (((*end_x - *start_x) * (clipped_y - *start_y)) / (*end_y - *start_y)) + *start_x;
        } else {
            clipped_x = ((outside_code & K22_CLIP_OUT_RIGHT) != 0U) ? right : left;
            clipped_y = (((clipped_x - *start_x) * (*end_y - *start_y)) / (*end_x - *start_x)) + *start_y;
        }

        if (outside_code == code0) {
            *start_x = clipped_x;
            *start_y = clipped_y;
        } else {
            *end_x = clipped_x;
            *end_y = clipped_y;
        }

        updated_code = 0U;
        if (clipped_y > bottom) {
            updated_code = K22_CLIP_OUT_BOTTOM;
        } else if (clipped_y < top) {
            updated_code = K22_CLIP_OUT_TOP;
        }
        if (clipped_x > right) {
            updated_code |= K22_CLIP_OUT_RIGHT;
        } else if (clipped_x < left) {
            updated_code |= K22_CLIP_OUT_LEFT;
        }

        if (outside_code == code0) {
            code0 = updated_code;
        } else {
            code1 = updated_code;
        }
    }

    return 1U;
}

/* Initializes default D3D pipeline states, sampler wrapping, dithering, and table/vertex fog bounds. */
void CRenderEngine_SetupSceneViewAndFogStates(void)
{
    K22SkyCoreD3dDevice9 *device;
    const K22SkyFogView *active_view;
    f32 fog_start;
    f32 fog_end;

    g_ren_state_10 = -1;
    g_ren_state_9 = -1;
    memcpy(&g_pD3DDevice, &g_ren_state_34, sizeof(g_pD3DDevice));
    device = *(K22SkyCoreD3dDevice9 **)(void *)&g_pD3DDevice;

    CRenderEngine_InitDefaultD3DRenderStates();

    if (g_ren_state_208 != K22_D3DTA_TEXTURE) {
        g_ren_state_208 = K22_D3DTA_TEXTURE;
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    }
    if (g_ren_state_209 != K22_D3DTA_TEXTURE) {
        g_ren_state_209 = K22_D3DTA_TEXTURE;
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);
    }
    if (g_ren_state_9 != 1) {
        g_ren_state_9 = 1;
        device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSU, K22_D3DTADDRESS_WRAP);
        device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSV, K22_D3DTADDRESS_WRAP);
    }

    CRenderEngine_ApplyMipmapLodBias(-1, 0);

    if (*g_ack_d3d_transform == 0 && g_ren_state_202 != 0) {
        g_ren_state_202 = 0;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_SPECULARENABLE, 0U);
    }

    device->lpVtbl->SetRenderState(device, K22_D3DRS_DITHERENABLE, (*g_ack_d3d_dither < 1) ? 0U : 1U);

    active_view = (const K22SkyFogView *)g_active_view;
    if (active_view == NULL) {
        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGTABLEMODE, K22_D3DFOG_NONE);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGVERTEXMODE, K22_D3DFOG_NONE);
        return;
    }

    if (*g_ack_d3d_transform == 0) {
        if ((active_view->fog_end & K22_SKY_FOG_VAR_MASK) == K22_SKY_FOG_OFF_SENTINEL ||
            (g_bsp_state_3 & K22_SKY_FOG_HW_ENABLE_BIT) == 0U) {
            device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGTABLEMODE, K22_D3DFOG_NONE);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGVERTEXMODE, K22_D3DFOG_NONE);
            return;
        }

        fog_start = 0.0f;
        if (active_view->fog_start > (s32)ACKNEX_FIXED_SCALE_F) {
            fog_start = (f32)(1.0 - 10.0 / ((f64)active_view->fog_start / ACKNEX_FIXED_SCALE_F));
        }
        fog_end = (f32)(1.0 - 10.0 / ((f64)active_view->fog_end / ACKNEX_FIXED_SCALE_F));
        write_state_f32(&g_ren_state_220, fog_start);
        write_state_f32(&g_ren_state_221, fog_end);

        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGVERTEXMODE, K22_D3DFOG_NONE);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGTABLEMODE, K22_D3DFOG_LINEAR);
    } else {
        f32 clip_near = read_state_f32(&g_ren_state_596);

        fog_end = (f32)active_view->fog_end / ACKNEX_FIXED_SCALE_F + clip_near;
        fog_start = (f32)active_view->fog_start / ACKNEX_FIXED_SCALE_F + clip_near;
        write_state_f32(&g_ren_state_221, fog_end);
        write_state_f32(&g_ren_state_220, fog_start);

        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGTABLEMODE, K22_D3DFOG_NONE);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGVERTEXMODE, K22_D3DFOG_LINEAR);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_RANGEFOGENABLE, 1U);
    }

    device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGSTART, g_ren_state_220);
    device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGEND, g_ren_state_221);
}

/* Computes sky dome/cloud grid projection bounds, wrapped time tick, and scaled frustum basis rays. */
void CRenderEngine_InitViewSkyProjectionBounds(void)
{
    const K22SkyEntity *sun_entity = (const K22SkyEntity *)(uintptr_t)g_bsp_state_14;
    const K22Vec3f *view_basis = (const K22Vec3f *)(const void *)&g_ren_state_134;
    K22Vec3f *sky_basis_rays = (K22Vec3f *)(void *)&g_ren_state_586;
    s32 view_width = g_view_viewport_right - g_view_viewport_left;
    s32 view_height = g_view_viewport_bottom - g_view_viewport_top;
    s32 wrapped_block;
    f32 sky_scale_x;
    f32 sky_scale_y;
    f32 sky_curve_scaled;
    f32 sky_clip_cos;
    f32 grid_step_x;
    f32 grid_step_y;

    if (sun_entity == NULL || sun_entity->red == 0) {
        g_tex_filter_flags = 1;
    } else {
        g_tex_filter_flags = 0;
    }

    wrapped_block = (s32)(g_sim_clock_seconds / (f64)ACKNEX_FIXED_SCALE_F - (f64)ACKNEX_FIXED_SCALE_F);
    write_state_f32(
        &g_ren_state_579,
        (f32)((g_sim_clock_seconds - (f64)wrapped_block) * 65536.0));

    g_ren_state_580 = (g_view_viewport_right + g_view_viewport_left) >> 1;
    g_ren_state_581 = (g_view_viewport_bottom + g_view_viewport_top) >> 1;

    sky_scale_x = (f32)(8192.0 / (f64)view_width);
    if (read_state_f32(&g_ren_state_563) < 0.0f) {
        sky_scale_x = -sky_scale_x;
    }
    write_state_f32(&g_ren_state_223, sky_scale_x);

    sky_scale_y = (f32)(8192.0 / (f64)view_height);
    if (read_state_f32(&g_ren_state_564) < 0.0f) {
        sky_scale_y = -sky_scale_y;
    }
    write_state_f32(&g_ren_state_153, sky_scale_y);

    sky_curve_scaled = (f32)(*g_ack_sky_curve << 2) / ACKNEX_FIXED_SCALE_F;
    write_state_f32(&g_ren_state_225, sky_curve_scaled);

    sky_clip_cos = cosf(((f32)(*g_ack_sky_clip) / ACKNEX_FIXED_SCALE_F) * K22_SKY_DEG_TO_RAD);
    write_state_f32(&g_ren_state_235, sky_clip_cos);

    CMath_VecScale(&view_basis[0], &sky_basis_rays[0], 8192.0f);
    CMath_VecScale(&view_basis[1], &sky_basis_rays[1], sky_scale_x);
    CMath_VecScale(&view_basis[2], &sky_basis_rays[2], sky_scale_y);

    write_state_f32(&g_ren_state_588, read_state_f32(&g_ren_state_588) * sky_curve_scaled);
    write_state_f32(&g_ren_state_591, read_state_f32(&g_ren_state_591) * sky_curve_scaled);
    write_state_f32(&g_ren_state_594, read_state_f32(&g_ren_state_594) * sky_curve_scaled);

    write_state_f32(&g_ren_state_240, 99999.0f);
    write_state_f32(&g_ren_state_239, 99999.0f);
    write_state_f32(&g_ren_state_238, 99999.0f);
    write_state_f32(&g_ren_state_152, -99999.0f);
    write_state_f32(&g_ren_state_151, -99999.0f);
    write_state_f32(&g_ren_state_150, -99999.0f);

    write_state_f32(&g_ren_state_235, (f32)(sky_clip_cos - 0.1));

    grid_step_x = (f32)(((f64)view_width - 0.001) / 10.0);
    grid_step_y = (f32)(((f64)view_height - 0.001) / 20.0);
    write_state_f32(&g_ren_state_149, grid_step_x);
    write_state_f32(&g_ren_state_233, grid_step_y);

    g_ren_state_154 = (s32)((f32)g_view_viewport_left / grid_step_x);
    g_ren_state_224 = (s32)((f32)g_view_viewport_top / grid_step_y);
}

/* Computes viewport guard-band bounds, near/far clip planes, and particle/LOD clip thresholds. */
void CRenderEngine_ComputeViewClipPlanesAndGuardBand(void)
{
    const K22SkyFogView *active_view = (const K22SkyFogView *)g_active_view;
    f32 left_f = (f32)g_view_scissor_left;
    f32 top_f = (f32)g_view_scissor_top;
    f32 right_f = (f32)g_view_scissor_right;
    f32 bottom_f = (f32)g_view_scissor_bottom;
    f32 view_far;
    f32 clip_near;
    f32 clip_far;
    f32 inv_far;
    f32 clip_factor;

    write_state_f32(&g_ren_state_531, left_f);
    write_state_f32(&g_ren_state_539, left_f + 1.0f);
    write_state_f32(&g_ren_state_533, top_f);
    write_state_f32(&g_ren_state_540, top_f + 1.0f);
    write_state_f32(&g_ren_state_532, right_f);
    write_state_f32(&g_ren_state_543, right_f - 1.0f);
    write_state_f32(&g_ren_state_534, bottom_f);
    write_state_f32(&g_ren_state_544, bottom_f - 1.0f);

    g_ren_state_523 = g_view_scissor_left - 16;
    g_ren_state_524 = g_view_scissor_top - 16;
    g_ren_state_525 = g_view_scissor_right + 16;
    g_ren_state_526 = g_view_scissor_bottom + 16;

    write_state_f32(&g_ren_state_535, (f32)g_ren_state_523);
    write_state_f32(&g_ren_state_536, (f32)g_ren_state_525);
    write_state_f32(&g_ren_state_537, (f32)g_ren_state_524);
    write_state_f32(&g_ren_state_538, (f32)g_ren_state_526);

    g_ren_state_541 = (g_view_scissor_left << 20) + 0x7FFFF;
    g_ren_state_542 = (g_view_scissor_right << 20) + 0x7FFFF;

    if (*g_ack_d3d_transform == 0 && (active_view->clip_far & K22_SKY_FOG_VAR_MASK) == K22_SKY_FOG_OFF_SENTINEL) {
        const s32 *clip_far_var = (const s32 *)(uintptr_t)g_ren_state_63;
        f32 fallback_far = (f32)(*clip_far_var) / ACKNEX_FIXED_SCALE_F;

        g_ren_state_595 = 0;
        view_far = (fallback_far < 10.0f) ? 10.0f : fallback_far;
    } else {
        f32 near_f = (f32)active_view->clip_near / ACKNEX_FIXED_SCALE_F;
        f32 far_f = (f32)active_view->clip_far / ACKNEX_FIXED_SCALE_F;

        g_ren_state_595 = 1;
        view_far = (near_f < far_f) ? far_f : near_f;
    }
    write_state_f32(&g_ren_state_468, view_far);

    clip_near = (f32)active_view->clip_near / ACKNEX_FIXED_SCALE_F;
    if (clip_near < 1.0f) {
        clip_near = 1.0f;
    }
    write_state_f32(&g_ren_state_596, clip_near);

    clip_far = (f32)active_view->clip_far / ACKNEX_FIXED_SCALE_F;
    if (clip_far < clip_near + 1.0f) {
        clip_far = clip_near + 1.0f;
    }
    write_state_f32(&g_ren_state_597, clip_far);

    CRenderEngine_ComputeDepthScaleCoefficients(0.0f);

    write_state_f32(&g_ren_state_480, view_far * 0.5f);
    write_state_f32(&g_ren_state_479, ((f32)(*g_ack_clip_particles) / ACKNEX_FIXED_SCALE_F) * view_far);

    inv_far = 1.0f / view_far;
    write_state_f32(&g_ren_state_472, inv_far);

    clip_factor = (f32)(*g_ack_clip_factor) / ACKNEX_FIXED_SCALE_F;
    if (clip_factor < 0.1f) {
        clip_factor = 0.1f;
    }
    write_state_f32(&g_ren_state_503, inv_far / clip_factor);
}

/* Computes panoramic sky UV mapping basis vectors, scroll offsets, and inverse affine Jacobian. */
void CRenderEngine_ComputeSkyPanoramaUvBasis(const K22SkyBmap *bmap)
{
    const f32 *eye_dir_f = (const f32 *)(const void *)g_view_eye_dir;
    const s32 *sky_arc_var = (const s32 *)(uintptr_t)g_ren_state_60;
    s32 arc_divisor;
    s32 arc_degrees;
    f32 scale_u_raw;
    f32 scale_v_raw;
    s32 wrapped_pan16;
    f32 wrapped_pan_deg;
    s32 fixed_u;
    s32 fixed_v;
    f32 scale_u;
    f32 scale_v;
    f32 roll_rad;
    f32 cos_roll;
    f32 sin_roll;
    f32 proj_x;
    f32 proj_y;
    f32 basis_00;
    f32 basis_01;
    f32 basis_10;
    f32 basis_11;
    f32 inv_det;

    arc_divisor = (s32)((f32)(*sky_arc_var) / ACKNEX_FIXED_SCALE_F);
    if (arc_divisor == 0) {
        arc_divisor = 1;
    } else {
        arc_divisor = 360 / arc_divisor;
    }

    arc_degrees = 360 / arc_divisor;
    scale_u_raw = ((f32)bmap->width * 65536.0f) / (f32)arc_degrees;
    scale_v_raw = ((f32)bmap->width * 65536.0f) / ((f32)(*sky_arc_var) / ACKNEX_FIXED_SCALE_F);

    wrapped_pan16 = (s32)(s16)(s32)(((f64)((f32)g_ack_sky_speed[0] / ACKNEX_FIXED_SCALE_F + eye_dir_f[0])) *
        K22_SKY_TURN_TO_FIXED16);
    wrapped_pan_deg = 360.0f - (f32)((f64)wrapped_pan16 * K22_SKY_FIXED16_TO_DEG);

    proj_x = read_state_f32(&g_ren_state_567);
    proj_y = read_state_f32(&g_ren_state_568);

    fixed_u = (s32)(wrapped_pan_deg * scale_u_raw);
    g_ren_state_584 = fixed_u;

    fixed_v = (s32)(((((f32)(*sky_arc_var) / ACKNEX_FIXED_SCALE_F) * (f32)bmap->height / (f32)bmap->width +
        (f32)g_ack_sky_speed[1] / ACKNEX_FIXED_SCALE_F) -
        CMath_GetRandomSignedAngleDeg(eye_dir_f[1])) * scale_v_raw);
    g_ren_state_585 = fixed_v;

    scale_u = proj_x * scale_u_raw;
    scale_v = proj_y * scale_v_raw;
    write_state_f32(&g_ren_state_582, scale_u);
    write_state_f32(&g_ren_state_583, scale_v);

    roll_rad = eye_dir_f[2] * K22_SKY_DEG_TO_RAD;
    cos_roll = cosf(roll_rad);
    sin_roll = sinf(roll_rad);
    if (read_state_f32(&g_ren_state_564) * read_state_f32(&g_ren_state_563) < 0.0f) {
        cos_roll = -cos_roll;
    }
    write_state_f32(&g_ren_state_569, cos_roll);
    write_state_f32(&g_ren_state_570, sin_roll);

    if (g_bsp_state_2 != 0) {
        write_state_f32(&g_ren_state_244, 0.5f);

        basis_00 = cos_roll * (scale_u / 65536.0f);
        basis_10 = cos_roll * (scale_v / 65536.0f);
        basis_01 = sin_roll * (scale_u / 65536.0f);
        basis_11 = sin_roll * (scale_v / 65536.0f);
        write_state_f32(&g_ren_state_165, basis_00);
        write_state_f32(&g_ren_state_166, basis_01);
        write_state_f32(&g_ren_state_167, basis_10);
        write_state_f32(&g_ren_state_168, basis_11);

        write_state_f32(&g_ren_state_180, (f32)fixed_u / 65536.0f);
        write_state_f32(&g_ren_state_181, (f32)fixed_v / 65536.0f);

        inv_det = 1.0f / (basis_10 * basis_00 + basis_11 * basis_01);
        write_state_f32(&g_ren_state_169, basis_00 * inv_det);
        write_state_f32(&g_ren_state_170, basis_01 * inv_det);
        write_state_f32(&g_ren_state_171, basis_10 * inv_det);
        write_state_f32(&g_ren_state_172, basis_11 * inv_det);

        write_state_f32(&g_ren_state_234, (f32)bmap->height - 0.5f);
    }
}

/* Builds normalized view-space frustum clipping planes and applies viewport mirror flips. */
void CRenderEngine_BuildViewFrustumClipPlanes(void)
{
    K22SkyViewFrustumDir *frustum_dirs = (K22SkyViewFrustumDir *)(void *)&g_ren_state_483;
    f32 aspect = read_state_f32(&g_ren_state_467);
    f32 fov_tan_h = read_state_f32(&g_ren_state_545);
    f32 center_u = read_state_f32(&g_ren_state_555);
    f32 center_v = read_state_f32(&g_ren_state_556);
    f32 proj_scale_x = read_state_f32(&g_ren_state_461) / (f32)(g_view_viewport_right - g_view_viewport_left);
    f32 proj_scale_y = proj_scale_x / aspect;
    f32 fov_tan_v;
    f32 view_aspect;
    s32 index;

    write_state_f32(&g_ren_state_567, proj_scale_x);
    write_state_f32(&g_ren_state_568, proj_scale_y);

    frustum_dirs[0].dir.y = 0.0f;
    frustum_dirs[0].dir.z = 1.0f;
    frustum_dirs[0].plane_type = K22_SKY_PLANE_TYPE_VIEW;

    frustum_dirs[1].dir.y = 0.0f;
    frustum_dirs[1].dir.z = 1.0f;
    frustum_dirs[1].plane_type = K22_SKY_PLANE_TYPE_VIEW;

    frustum_dirs[2].dir.x = 0.0f;
    frustum_dirs[2].dir.z = 1.0f;
    frustum_dirs[2].plane_type = K22_SKY_PLANE_TYPE_VIEW;

    frustum_dirs[3].dir.x = 0.0f;
    frustum_dirs[3].dir.z = 1.0f;
    frustum_dirs[3].plane_type = K22_SKY_PLANE_TYPE_VIEW;

    frustum_dirs[4].dir.x = 0.0f;
    frustum_dirs[4].dir.y = 0.0f;
    frustum_dirs[4].dir.z = -1.0f;
    frustum_dirs[4].plane_type = K22_SKY_PLANE_TYPE_VIEW;

    view_aspect = ((f32)(g_view_viewport_right - g_view_viewport_left) * aspect) /
        (f32)(g_view_viewport_bottom - g_view_viewport_top);
    write_state_f32(&g_ren_state_553, view_aspect);

    fov_tan_v = (f32)(((f64)fov_tan_h / (f64)view_aspect) * K22_SKY_FRUSTUM_VERT_BIAS);
    write_state_f32(&g_ren_state_546, fov_tan_v);

    frustum_dirs[0].dir.x = (f32)(-1.0 / (center_u * fov_tan_h));
    frustum_dirs[1].dir.x = (f32)(1.0 / ((1.0 - center_u) * fov_tan_h));
    frustum_dirs[2].dir.y = (f32)(-1.0 / (center_v * fov_tan_v));
    frustum_dirs[3].dir.y = (f32)(1.0 / ((1.0 - center_v) * fov_tan_v));

    for (index = 0; index < 4; index++) {
        CMath_VecNormalize(&frustum_dirs[index].dir);
    }

    write_state_f32(&g_ren_state_565, 1.0f / read_state_f32(&g_ren_state_563));
    write_state_f32(&g_ren_state_566, 1.0f / read_state_f32(&g_ren_state_564));

    if (g_bsp_state_2 != 0) {
        if (read_state_f32(&g_ren_state_554) < 0.0f) {
            write_state_f32(&g_ren_state_567, -proj_scale_x);
            write_state_f32(&g_ren_state_563, -read_state_f32(&g_ren_state_563));
        }
        if (read_state_f32(&g_ren_state_552) < 0.0f) {
            write_state_f32(&g_ren_state_568, -proj_scale_y);
            write_state_f32(&g_ren_state_564, -read_state_f32(&g_ren_state_564));
        }
    }
}

/* Sets blend, alpha test, and filter states for a panoramic sky backdrop entity and draws it. */
void CRenderEngine_RenderSkyBackdropEntity(AcknexTypesENTITY *entity)
{
    K22SkyCoreD3dDevice9 *device = *(K22SkyCoreD3dDevice9 **)(void *)&g_pD3DDevice;
    K22SkyEntity *sky_ent = (K22SkyEntity *)entity;
    K22SkyBmap *bmap = sky_ent->asset->bmap_list[0];
    s32 ent_alpha = 255;
    s32 final_alpha;
    u32 nofilter_enable;

    CRenderEngine_SetupOverbrightModulate2xStates();
    CRenderEngine_ComputeSkyPanoramaUvBasis(bmap);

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

    g_ren_state_231 = CRenderEngine_PackGammaRgbColor(
        sky_ent->red >> 10,
        sky_ent->green >> 10,
        sky_ent->blue >> 10,
        1);

    if ((bmap->flags & K22_SKY_BMAP_FLAG_ALPHA_BLEND) == 0U && final_alpha >= 255) {
        if (g_ren_state_203 != 0) {
            g_ren_state_203 = 0;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
        }
    } else {
        if (g_ren_state_203 != 2) {
            g_ren_state_203 = 2;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_INVSRCALPHA);
        }
    }

    if (g_ren_state_204 != 1) {
        g_ren_state_204 = 1;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
    }

    if (final_alpha >= 255) {
        if (g_ren_state_214 != (s32)K22_D3DTOP_SELECTARG1) {
            g_ren_state_214 = (s32)K22_D3DTOP_SELECTARG1;
            device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_SELECTARG1);
        }
    } else if (g_ren_state_214 != (s32)K22_D3DTOP_MODULATE) {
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

    nofilter_enable = ((u32)(~(sky_ent->flags_dw >> 16))) & K22_SKY_ENT_FLAG_NOFILTER;
    CRenderEngine_ApplySamplerFilterState(nofilter_enable);

    if ((bmap->flags & K22_SKY_BMAP_FLAG_ALPHA_BLEND) == 0U &&
        (sky_ent->flags_dw & K22_SKY_ENT_FLAG_OVERLAY) != 0U) {
        if (g_ren_state_205 != 1) {
            g_ren_state_205 = 1;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHATESTENABLE, 1U);
        }
    } else if (g_ren_state_205 != 0) {
        g_ren_state_205 = 0;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHATESTENABLE, 0U);
    }

    CRenderEngine_RenderPanoramicSkyBackdrop(bmap, final_alpha);
}

/* Recomputes mipmap LOD threshold tables, detail UV scales, and lighting parameters for the view. */
void CRenderEngine_UpdateViewMipLodAndFogParameters(void)
{
    K22SkyCoreRenderEngineExt *engine_ext = (K22SkyCoreRenderEngineExt *)(void *)&g_render_engine;
    const f32 *mip_dist_factors = (const f32 *)(const void *)&g_ren_state_13;
    f32 *detail_scales = (f32 *)(void *)&g_ren_state_187;
    f32 *detail_sizes = (f32 *)(void *)&g_ren_state_192;
    f32 *detail_inv = (f32 *)(void *)&g_ren_state_197;
    f32 scale_x = read_state_f32(&g_ren_state_563);
    f32 scale_y = read_state_f32(&g_ren_state_564);
    f32 abs_x = (f32)fabs((f64)scale_x);
    f32 abs_y = (f32)fabs((f64)scale_y);
    f32 shadow_filter = (f32)(*g_ack_d3d_shadowfilter) / ACKNEX_FIXED_SCALE_F;
    f32 shaded_mip = (f32)(*g_ack_mip_shaded) / ACKNEX_FIXED_SCALE_F;
    f32 flat_mip = (f32)(*g_ack_mip_flat) / ACKNEX_FIXED_SCALE_F;
    s32 mip_bias_shift;
    s32 index;

    write_state_f32(&g_ren_state_571, (abs_y <= abs_x) ? abs_x : abs_y);
    g_ren_state_12 = (scale_x * scale_y > 0.0f) ? 1 : 0;

    mip_bias_shift = (s32)(((f64)(g_view_viewport_right - g_view_viewport_left) / 320.0) + 0.5);
    g_ren_state_230 = 14 - mip_bias_shift;

    CRenderEngine_InitViewSkyProjectionBounds();

    g_ren_state_226 = 0U;

    detail_sizes[1] = 512.0f;
    detail_scales[1] = shadow_filter;
    detail_inv[1] = shadow_filter / 512.0f;

    detail_sizes[2] = 1024.0f;
    detail_scales[2] = shadow_filter + shadow_filter;
    detail_inv[2] = shadow_filter / 1024.0f;

    detail_sizes[3] = 2048.0f;
    detail_scales[3] = shadow_filter * 4.0f;
    detail_inv[3] = shadow_filter / 2048.0f;

    detail_sizes[4] = 4096.0f;
    detail_scales[4] = shadow_filter * 8.0f;
    detail_inv[4] = shadow_filter / 4096.0f;

    for (index = 0; index < 3; index++) {
        engine_ext->sky_lod_table_primary[index] = shaded_mip * mip_dist_factors[index];
        engine_ext->sky_lod_table_secondary[index] = flat_mip * mip_dist_factors[index];
    }

    g_ren_state_578 = ((u32)(s32)(((f32)(*g_ack_turb_speed << K22_SKY_TURB_STEP_SHIFT) /
        ACKNEX_FIXED_SCALE_F) * g_sim_clock_seconds)) & K22_SKY_MIP_FILTER_BIAS_SHIFT;

    CRenderEngine_UpdateSceneLightingParameters();
}

/* Shades and emits a clipped sprite polygon fan to Direct3D with fog, lighting, and blend states. */
void CRenderEngine_RenderClippedSpritePolygon(void)
{
    K22SkyCoreD3dDevice9 *device = *(K22SkyCoreD3dDevice9 **)(void *)&g_pD3DDevice;
    const K22SkyEntity *entity = (const K22SkyEntity *)(uintptr_t)g_bsp_state_43;
    K22SkyScreenVert *clipped_verts = (K22SkyScreenVert *)(void *)(uintptr_t)g_ren_state_317;
    s32 vert_count = g_ren_state_316;
    const K22SkyTexDesc *tex_desc;
    K22SkyD3dVertex *out_verts;
    u32 stage_color_op;
    u32 fog_enabled;
    u32 alpha_byte;
    u32 nofilter_enable;
    f32 z_scale;
    f32 z_bias;
    f32 tex_u_off;
    f32 tex_v_off;
    f32 fog_scale;
    s32 index;

    *g_ack_num_visentpolys += (s32)ACKNEX_FIXED_SCALE_F;
    *g_ack_num_vistriangles += (s32)ACKNEX_FIXED_SCALE_F * 2;

    clipped_verts[vert_count] = clipped_verts[0];

    if (g_view_cursor_hover_active != 0 && (entity->inner_flags & K22_SKY_ENT_FLAG_PASSABLE) == 0U) {
        if (CRenderEngine_IsPolygonConvex2D(&clipped_verts[0].sx, (s32)sizeof(K22SkyScreenVert), vert_count) != 0) {
            s32 pick_depth = (s32)(clipped_verts[0].rhw * K22_SKY_PICK_DEPTH_SCALE);

            if ((s32)g_bsp_state_26 < pick_depth) {
                g_mouse_pick_handle = g_bsp_state_41;
                g_bsp_state_26 = (u32)pick_depth;
            }
        }
    }

    CRenderEngine_SetupTransparentRenderState();

    g_ren_state_160 = (u32)(uintptr_t)Acknex_BmapDispatch_BmapPreload((void *)(uintptr_t)g_ren_state_318, 0);
    tex_desc = (const K22SkyTexDesc *)(uintptr_t)g_ren_state_160;

    if (entity->u_speed == 0 && entity->v_speed == 0) {
        if (g_ren_state_9 != 0) {
            g_ren_state_9 = 0;
            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSU, K22_D3DTADDRESS_CLAMP);
            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSV, K22_D3DTADDRESS_CLAMP);
        }
        write_state_f32(&g_ren_state_178, 0.0f);
        write_state_f32(&g_ren_state_179, 0.0f);
    } else {
        if (g_ren_state_9 != 1) {
            g_ren_state_9 = 1;
            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSU, K22_D3DTADDRESS_WRAP);
            device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSV, K22_D3DTADDRESS_WRAP);
        }
        CRenderEngine_CalculateMaterialTextureUVOffsets();
        entity = (const K22SkyEntity *)(uintptr_t)g_bsp_state_43;
    }

    if ((entity->inner_flags & K22_SKY_ENT_FLAG_UNLIT_ZMODE) == 0U) {
        s32 ambient_val = CRenderEngine_GetEffectiveAmbientLight() + 64;

        if (ambient_val < 0) {
            ambient_val = 0;
        } else if (ambient_val > 255) {
            ambient_val = 255;
        }
        g_ren_state_174 = (u32)ambient_val;
        stage_color_op = K22_D3DTOP_MODULATE;
    } else {
        g_ren_state_174 = 0U;
        stage_color_op = K22_D3DTOP_MODULATE2X;
    }

    if ((entity->render_flags & K22_SKY_ENT_FLAG_INVISIBLE_OR_NOFOG) == 0U) {
        fog_enabled = CRenderEngine_SetTextureFilterMode((s32)entity->fog_color_index);
        CRenderEngine_SetFogEnableState(g_ren_state_110);
    } else {
        g_ren_state_110 = (s32)K22_SKY_FOG_DISABLED_SENTINEL;
        CRenderEngine_SetFogEnableState(g_ren_state_110);
        fog_enabled = 0U;
    }
    g_ren_state_173 = fog_enabled;

    if ((entity->render_flags & K22_SKY_ENT_FLAG_NO_SHADOW_LIGHT) == 0U) {
        CRenderEngine_AccumulateDynamicPointLightsAtPos(&entity->world_pos, (u32)g_ren_state_109);
    }

    g_ren_state_174 = CRenderEngine_ComputeVertexLightingColor((s32)g_ren_state_174, 0);

    nofilter_enable = ((u32)(~(entity->flags_dw >> 16))) & K22_SKY_ENT_FLAG_NOFILTER;
    CRenderEngine_ApplySamplerFilterState(nofilter_enable);

    if ((tex_desc->flags & K22_SKY_TEX_FLAG_UPLOADED) == 0U) {
        s32 alpha_mode = 1;

        if (((entity->render_flags >> K22_SKY_ENT_FLAG_TRANSLUCENT_SHIFT) & K22_SKY_ENT_FLAG_SIGN_ALPHA_MASK) != 0U) {
            alpha_mode = ((entity->render_flags & K22_SKY_ENT_FLAG_TRANSLUCENT) == 0U) ? 16 : -10;
        }
        CRenderEngine_EnsureBmapD3DTextureAndAlpha((void *)(uintptr_t)g_ren_state_160, alpha_mode);
    }

    if (g_ren_state_251 != g_ren_state_160) {
        g_ren_state_251 = g_ren_state_160;
        g_ren_state_68 = device->lpVtbl->SetTexture(device, 0U, tex_desc->d3d_tex);
    }

    if (((entity->render_flags >> K22_SKY_ENT_FLAG_TRANSLUCENT_SHIFT) & K22_SKY_ENT_FLAG_SIGN_ALPHA_MASK) != 0U) {
        CRenderEngine_SetTextureFilteringState(0, (s32)stage_color_op, (s32)K22_D3DTOP_MODULATE);
        CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(entity->render_flags & K22_SKY_ENT_FLAG_BRIGHT));
        alpha_byte = (u32)entity->alpha_byte * 2U;
        if (g_ren_state_550 < alpha_byte) {
            alpha_byte = g_ren_state_550;
        }
        g_ren_state_174 |= alpha_byte << 24;
    } else if ((entity->render_flags & K22_SKY_ENT_FLAG_ALPHA_8400) != 0U) {
        CRenderEngine_SetTextureFilteringState(0, (s32)stage_color_op, (s32)K22_D3DTOP_MODULATE);
        CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(entity->render_flags & K22_SKY_ENT_FLAG_BRIGHT));
        alpha_byte = (u32)entity->alpha_byte;
        if (g_ren_state_550 < alpha_byte) {
            alpha_byte = g_ren_state_550;
        }
        g_ren_state_174 |= alpha_byte << 24;
    } else if ((s32)g_ren_state_550 < 255) {
        CRenderEngine_SetTextureFilteringState(0, (s32)stage_color_op, (s32)K22_D3DTOP_MODULATE);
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
        g_ren_state_174 |= g_ren_state_550 << 24;
    } else {
        CRenderEngine_SetTextureFilteringState(0, (s32)stage_color_op, (s32)K22_D3DTOP_SELECTARG1);
        if (g_ren_state_203 != 0) {
            g_ren_state_203 = 0;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
        }
        if (g_ren_state_204 != 1) {
            g_ren_state_204 = 1;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
        }
        g_ren_state_174 |= K22_SKY_ALPHA_OPAQUE_MASK;
    }

    if ((tex_desc->flags & K22_SKY_TEX_FLAG_NO_ALPHATEST) == 0U) {
        if (g_ren_state_205 != 1) {
            g_ren_state_205 = 1;
            device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHATESTENABLE, 1U);
        }
    } else if (g_ren_state_205 != 0) {
        g_ren_state_205 = 0;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHATESTENABLE, 0U);
    }

    if ((entity->inner_flags & K22_SKY_ENT_FLAG_UNLIT_ZMODE) != 0U) {
        CRenderEngine_SetBlendAndDepthStates((u32)g_ren_state_203, 2);
        write_state_f32(&g_ren_state_599, read_state_f32(&g_ren_state_6));
        write_state_f32(&g_ren_state_598, 0.0f);
    } else if ((entity->render_flags & K22_SKY_ENT_FLAG_NO_SHADOW_LIGHT) != 0U) {
        write_state_f32(&g_ren_state_599, 0.0f);
        write_state_f32(&g_ren_state_598, 0.0f);
    } else {
        f32 depth_bias_mul;

        CRenderEngine_ComputeDepthScaleCoefficients(read_state_f32(&g_ren_state_328));
        depth_bias_mul = ((entity->render_flags & K22_SKY_ENT_FLAG_NO_ZBIAS) != 0U) ? 1.05f : 1.001f;
        write_state_f32(&g_ren_state_598, read_state_f32(&g_ren_state_598) * depth_bias_mul);
    }

    device->lpVtbl->SetFVF(device, K22_D3DFVF_TLVERTEX_TEX1);
    out_verts = (K22SkyD3dVertex *)(void *)(uintptr_t)g_ren_state_249;
    g_ren_state_245 = g_ren_state_249;
    g_ren_state_158 = 0U;

    z_bias = read_state_f32(&g_ren_state_599);
    z_scale = read_state_f32(&g_ren_state_598);
    tex_u_off = read_state_f32(&g_ren_state_178);
    tex_v_off = read_state_f32(&g_ren_state_179);
    fog_scale = read_state_f32(&g_ren_state_100);

    for (index = 0; index < vert_count; index++) {
        const K22SkyScreenVert *src = &clipped_verts[index];
        K22SkyD3dVertex *dst = &out_verts[index];

        dst->sx = src->sx;
        dst->sy = src->sy;
        dst->rhw = src->rhw;
        dst->sz = z_bias - z_scale * src->rhw;
        dst->tu0 = (tex_u_off + src->u) / (f32)tex_desc->width;
        dst->tv0 = (tex_v_off + src->v) / (f32)tex_desc->height;
        dst->diffuse = g_ren_state_174;

        if (g_ren_state_173 == 0U) {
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
        out_verts,
        K22_D3D_VERTEX_STRIDE);
}

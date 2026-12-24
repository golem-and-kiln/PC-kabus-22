/* Active view traversal, portal rendering passes, 3D audio listener sync, and mouse picking. */

#include "render/view_render.h"

K22View    *g_view_list_head = NULL;
K22View    *g_active_view = NULL;
s32         g_render_freeze_flag = 0;
s32         g_d3d_device_ready = 0;
s32         g_level_render_ready = 0;
s32         g_renderer_mode = 0;
f32         g_render_inflate_px = 0.0f;
f32         g_pixel_center_offset = 0.0f;
s32         g_portal_pass_active = 0;
s32         g_portal_depth_bias = 0;
s32         g_render_in_portal_view = 0;
s32         g_portal_viewport_x = 0;
s32         g_portal_viewport_y = 0;
s32         g_portal_clip_left = 0;
s32         g_portal_clip_top = 0;
s32         g_portal_clip_right = 0;
s32         g_portal_clip_bottom = 0;
f32         g_portal_clip_plane[6];
s32         g_diag_first_frame_pending = 0;
s32         g_view_cursor_hover_active = 0;
s32         g_view_cursor_x = 0;
s32         g_view_cursor_y = 0;
s32         g_view_viewport_left = 0;
s32         g_view_viewport_top = 0;
s32         g_view_viewport_right = 0;
s32         g_view_viewport_bottom = 0;
s32         g_view_scissor_left = 0;
s32         g_view_scissor_top = 0;
s32         g_view_scissor_right = 0;
s32         g_view_scissor_bottom = 0;
s32         g_screen_width_px = 0;
s32         g_screen_height_px = 0;
u32         g_render_fog_packed[4];
s32         g_video_total_mem_kb = 0;
s32         g_video_free_mem_kb = 0;
s32         g_num_loaded_entities = 0;
s32         g_stat_surface_tex_bytes = 0;
s32         g_stat_shadow_tex_bytes = 0;
s32         g_stat_bmap_tex_bytes = 0;
s32         g_stat_skin_tex_bytes = 0;
s32         g_tex_filter_flags = 0;
s32         g_mouse_pick_handle = 0;
AcknexTypesENTITY     *g_mouse_picked_entity = NULL;
s32         g_audio_devices_active = 0;
f64         g_sim_clock_seconds = 0.0;
K22Vec3f    g_listener_pos = { 0.0f, 0.0f, 0.0f };
K22Vec3f    g_listener_prev_pos = { 0.0f, 0.0f, 0.0f };
f32         g_listener_curr_time = 0.0f;
f32         g_listener_prev_time = 0.0f;
K22Vec3f    g_view_eye_pos = { 0.0f, 0.0f, 0.0f };
K22Vec3f    g_view_eye_dir = { 0.0f, 0.0f, 0.0f };

static void render_view_portal_pass(K22View *view)
{
    if (g_render_in_portal_view != 0 ||
        view->portal_left >= view->portal_right ||
        view->portal_top >= view->portal_bottom) {
        g_portal_pass_active = 0;
        view->base.flags &= ~VIEW_PORTAL_ACTIVE_FLAG;
        return;
    }

    view->base.flags |= VIEW_PORTAL_ACTIVE_FLAG;
    view->base.portal_x = (var)(g_portal_clip_plane[0] * ACKNEX_FIXED_SCALE_F);
    view->base.portal_y = (var)(g_portal_clip_plane[1] * ACKNEX_FIXED_SCALE_F);
    view->base.portal_z = (var)(g_portal_clip_plane[2] * ACKNEX_FIXED_SCALE_F);
    view->base.pnormal_x = (var)(g_portal_clip_plane[3] * ACKNEX_FIXED_SCALE_F);
    view->base.pnormal_y = (var)(g_portal_clip_plane[4] * ACKNEX_FIXED_SCALE_F);
    view->base.pnormal_z = (var)(g_portal_clip_plane[5] * ACKNEX_FIXED_SCALE_F);

    if (view->base.portal != NULL) {
        g_portal_pass_active = 1;
        CWorldEntityMgr_SetActiveView((K22View *)view->base.portal);
        g_portal_viewport_x = view->portal_origin_x;
        g_portal_viewport_y = view->portal_origin_y;
        g_portal_clip_left = view->portal_left;
        g_portal_clip_top = view->portal_top;
        g_portal_clip_right = view->portal_right;
        g_portal_clip_bottom = view->portal_bottom;

        if (*g_ack_d3d_transform == 0) {
            CRenderEngine_ApplyViewportMode(VIEW_PASS_PORTAL_TRANSFORM);
        } else if ((g_active_view->base.flags & VIEW_PORTAL_TRANSFORM_FLAG) != 0) {
            Acknex_NoOpPortalHook(&g_portal_clip_plane[0], &g_portal_clip_plane[3]);
        }

        Acknex_ExecuteSceneRenderPass();
        g_portal_pass_active = 0;
        Acknex_NoOpPortalHook(NULL, NULL);
        CWorldEntityMgr_SetActiveView(view);
        CRenderEngine_CalculateViewViewportRect(view);
        CRenderEngine_ApplyViewportMode(VIEW_PASS_PRIMARY);
    }

    g_portal_pass_active = 0;
    view->base.flags &= ~VIEW_PORTAL_ACTIVE_FLAG;
}

static void update_audible_listener(const K22View *view)
{
    K22Vec3f prev_pos = g_listener_pos;
    K22Vec3f velocity = { 0.0f, 0.0f, 0.0f };
    f32 curr_time;

    if (g_audio_devices_active == 0 || (view->base.flags & AUDIBLE) == 0) {
        return;
    }

    g_listener_prev_pos = prev_pos;
    g_listener_pos = g_view_eye_pos;
    curr_time = (f32)g_sim_clock_seconds;
    g_listener_prev_time = g_listener_curr_time;
    g_listener_curr_time = curr_time;

    if (curr_time > g_listener_prev_time) {
        f32 inv_dt = (f32)(1.0 / (f64)(curr_time - g_listener_prev_time));
        velocity.x = g_listener_pos.x - prev_pos.x;
        velocity.y = g_listener_pos.y - prev_pos.y;
        velocity.z = g_listener_pos.z - prev_pos.z;
        CMath_VecScale(&velocity, &velocity, inv_dt);
    }

    CAudioMgr_UpdateDirectSound3DListener(&g_view_eye_pos, &velocity, &g_view_eye_dir);
    Acknex_SelectAndBindActiveHardwareLights();
    CAudioMgr_UpdateSoundChannels();
}

static void update_view_mouse_pick_range(const K22View *view)
{
    s32 delta_x;
    s32 delta_y;
    s32 delta_z;

    if (g_view_cursor_hover_active == 0) {
        return;
    }
    if (g_mouse_pick_handle == 0) {
        g_mouse_picked_entity = NULL;
        return;
    }

    g_mouse_picked_entity = CWorldEntityMgr_ResolveEntityHandle(g_mouse_pick_handle);
    delta_x = view->base.x - g_mouse_picked_entity->x;
    delta_y = view->base.y - g_mouse_picked_entity->y;
    delta_z = view->base.z - g_mouse_picked_entity->z;
    if (delta_x < 0) {
        delta_x = -delta_x;
    }
    if (delta_y < 0) {
        delta_y = -delta_y;
    }
    if (delta_z < 0) {
        delta_z = -delta_z;
    }

    if ((delta_x + delta_y + delta_z) > *g_ack_mouse_range) {
        g_mouse_picked_entity = NULL;
    }
}

/* Walks all visible Acknex VIEWs, renders portals and render-target BMAPs, and updates audio/cursor state. */
void CRenderEngine_RenderAllActiveViewsFrame(void)
{
    K22View *view;
    s32 rendered_count = 0;

    if (g_render_freeze_flag == 1 || g_d3d_device_ready == 0) {
        return;
    }
    if (!Acknex_BeginRenderScenePass()) {
        return;
    }
    if (g_level_render_ready == 0) {
        Acknex_ClearFullScreenViewport();
        CRenderEngine_ApplyViewportMode(VIEW_PASS_UI_RESTORE);
        return;
    }

    g_renderer_mode = 2;
    g_render_inflate_px = (f32)(*g_ack_render_inflate) / ACKNEX_FIXED_SCALE_F;
    g_pixel_center_offset = (f32)(*g_ack_pixel_center) / ACKNEX_FIXED_SCALE_F;

    *g_ack_num_vismappolys = 0;
    *g_ack_num_visentpolys = 0;
    *g_ack_num_visents = 0;
    *g_ack_num_vistriangles = 0;
    *g_ack_num_entities = ACK_VAR_FROM_INT(g_num_loaded_entities);

    g_ack_d3d_texsize[0] = g_stat_surface_tex_bytes;
    *g_ack_d3d_texsurfs = g_stat_surface_tex_bytes;
    g_ack_d3d_texsize[1] = g_stat_shadow_tex_bytes;
    *g_ack_d3d_texsmaps = g_stat_shadow_tex_bytes;
    g_ack_d3d_texsize[2] = g_stat_bmap_tex_bytes;
    *g_ack_d3d_texbmaps = g_stat_bmap_tex_bytes;
    *g_ack_d3d_texskins = g_stat_skin_tex_bytes;

    CAcknexApp_QueryVideoMemory();
    *g_ack_d3d_textotal = g_video_total_mem_kb - g_video_free_mem_kb;
    *g_ack_d3d_texfree = g_video_free_mem_kb;

    g_render_fog_packed[0] = Acknex_PackFixedPointRgbColor(g_ack_d3d_fogcolor1);
    g_render_fog_packed[1] = Acknex_PackFixedPointRgbColor(g_ack_d3d_fogcolor2);
    g_render_fog_packed[2] = Acknex_PackFixedPointRgbColor(g_ack_d3d_fogcolor3);
    g_render_fog_packed[3] = Acknex_PackFixedPointRgbColor(g_ack_d3d_fogcolor4);

    if (g_diag_first_frame_pending != 0) {
        Acknex_DiagImpl("\n1st frame - %dK..", ACK_INT_FROM_VAR(g_video_total_mem_kb));
    }

    g_view_cursor_x = ACK_INT_FROM_VAR(g_ack_mouse_spot[0] + g_ack_mouse_pos[0]);
    g_view_cursor_y = ACK_INT_FROM_VAR(g_ack_mouse_spot[1] + g_ack_mouse_pos[1]);

    CRenderEngine_SyncSceneLightsToD3DDevice();
    CMath_BuildTrigLookupTable();

    for (view = g_view_list_head; view != NULL; view = (K22View *)view->base.link.next) {
        u32 clear_flags;

        if ((view->base.flags & VISIBLE) == 0) {
            continue;
        }

        if (g_diag_first_frame_pending != 0) {
            Acknex_DiagImpl(".");
        }

        CRenderEngine_CalculateViewViewportRect(view);
        if (rendered_count == 0 &&
            (g_view_viewport_left > 0 ||
             g_view_viewport_right < g_screen_width_px ||
             g_view_viewport_top > 0 ||
             g_view_viewport_bottom < g_screen_height_px)) {
            Acknex_ClearFullScreenViewport();
        }

        if (view->base.bmap != NULL) {
            void *tex_desc;
            CAcknexApp_EndD3DScene();
            tex_desc = Acknex_BmapDispatch_BmapPreload(view->base.bmap, 0);
            CAcknexApp_SetOrCreateD3DRenderTarget(tex_desc);
            if (Acknex_DrawBeginImpl() == 0) {
                continue;
            }
        }

        CRenderEngine_ApplyViewportMode(VIEW_PASS_PRIMARY);
        clear_flags = ((view->base.flags & VIEW_CLEAR_COLOR_SKIP_MASK) == 0)
            ? VIEW_CLEAR_COLOR_Z
            : VIEW_CLEAR_Z_ONLY;
        CRenderEngine_ClearViewBuffers(clear_flags);

        g_view_cursor_hover_active = 0;
        render_view_portal_pass(view);

        view->portal_origin_x = 0;
        view->portal_left = VIEW_PORTAL_MIN_INIT;
        view->portal_right = VIEW_PORTAL_MAX_INIT;
        view->portal_top = VIEW_PORTAL_MIN_INIT;
        view->portal_bottom = VIEW_PORTAL_MAX_INIT;

        CWorldEntityMgr_SetActiveView(view);
        if (*g_ack_mouse_mode > 0 &&
            g_view_scissor_left <= g_view_cursor_x &&
            g_view_cursor_x < g_view_scissor_right &&
            g_view_scissor_top <= g_view_cursor_y &&
            g_view_cursor_y < g_view_scissor_bottom) {
            g_view_cursor_hover_active = 1;
        }

        Acknex_ExecuteSceneRenderPass();
        update_audible_listener(view);
        update_view_mouse_pick_range(view);

        if (g_tex_filter_flags != 0) {
            view->base.flags |= VIEW_D3D_ALPHA_TEX_FLAG;
        } else {
            view->base.flags &= ~VIEW_D3D_ALPHA_TEX_FLAG;
        }

        if (view->base.bmap != NULL) {
            CAcknexApp_EndD3DScene();
            CAcknexApp_SetOrCreateD3DRenderTarget(NULL);
            if (Acknex_DrawBeginImpl() == 0) {
                return;
            }
        }

        rendered_count += 1;
    }

    if (rendered_count == 0) {
        Acknex_ClearFullScreenViewport();
    }

    CRenderEngine_ApplyViewportMode(VIEW_PASS_UI_RESTORE);
    g_render_in_portal_view = 0;
    if (g_diag_first_frame_pending != 0) {
        g_diag_first_frame_pending = 0;
        Acknex_DiagImpl(" ok");
    }
}

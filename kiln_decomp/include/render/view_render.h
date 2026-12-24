#ifndef K22_RENDER_VIEW_RENDER_H
#define K22_RENDER_VIEW_RENDER_H

/* =========================================================================
 * Kabus 22 Active View List & Portal Scene Frame Dispatcher
 * ========================================================================= */

#include "engine_api.h"

#ifndef K22_FASTCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif
#endif

#define VIEW_PASS_PRIMARY              0
#define VIEW_PASS_PORTAL_TRANSFORM     1
#define VIEW_PASS_UI_RESTORE           2

#define VIEW_CLEAR_COLOR_Z             3
#define VIEW_CLEAR_Z_ONLY              2

#define VIEW_CLEAR_COLOR_SKIP_MASK     0x00080410
#define VIEW_D3D_ALPHA_TEX_FLAG        (1 << 20)
#define VIEW_PORTAL_ACTIVE_FLAG        (1 << 25)
#define VIEW_PORTAL_TRANSFORM_FLAG     (1 << 21)

#define VIEW_PORTAL_MIN_INIT           9999
#define VIEW_PORTAL_MAX_INIT           (-9999)

extern K22View    *g_view_list_head;
extern K22View    *g_active_view;
extern s32         g_render_freeze_flag;
extern s32         g_d3d_device_ready;
extern s32         g_level_render_ready;
extern s32         g_renderer_mode;
extern f32         g_render_inflate_px;
extern f32         g_pixel_center_offset;
extern s32         g_portal_pass_active;
extern s32         g_portal_depth_bias;
extern s32         g_render_in_portal_view;
extern s32         g_portal_viewport_x;
extern s32         g_portal_viewport_y;
extern s32         g_portal_clip_left;
extern s32         g_portal_clip_top;
extern s32         g_portal_clip_right;
extern s32         g_portal_clip_bottom;
extern f32         g_portal_clip_plane[6];
extern s32         g_diag_first_frame_pending;
extern s32         g_view_cursor_hover_active;
extern s32         g_view_cursor_x;
extern s32         g_view_cursor_y;
extern s32         g_view_viewport_left;
extern s32         g_view_viewport_top;
extern s32         g_view_viewport_right;
extern s32         g_view_viewport_bottom;
extern s32         g_view_scissor_left;
extern s32         g_view_scissor_top;
extern s32         g_view_scissor_right;
extern s32         g_view_scissor_bottom;
extern s32         g_screen_width_px;
extern s32         g_screen_height_px;
extern u32         g_render_fog_packed[4];
extern s32         g_video_total_mem_kb;
extern s32         g_video_free_mem_kb;
extern s32         g_num_loaded_entities;
extern s32         g_stat_surface_tex_bytes;
extern s32         g_stat_shadow_tex_bytes;
extern s32         g_stat_bmap_tex_bytes;
extern s32         g_stat_skin_tex_bytes;
extern s32         g_tex_filter_flags;

extern s32         g_mouse_pick_handle;
extern AcknexTypesENTITY     *g_mouse_picked_entity;
extern s32         g_audio_devices_active;
extern f64         g_sim_clock_seconds;
extern K22Vec3f    g_listener_pos;
extern K22Vec3f    g_listener_prev_pos;
extern f32         g_listener_curr_time;
extern f32         g_listener_prev_time;
extern K22Vec3f    g_view_eye_pos;
extern K22Vec3f    g_view_eye_dir;

extern var        *g_ack_render_inflate;
extern var        *g_ack_pixel_center;
extern var        *g_ack_num_vismappolys;
extern var        *g_ack_num_visentpolys;
extern var        *g_ack_num_visents;
extern var        *g_ack_num_vistriangles;
extern var        *g_ack_num_entities;
extern var        *g_ack_d3d_texsize;
extern var        *g_ack_d3d_texsurfs;
extern var        *g_ack_d3d_texsmaps;
extern var        *g_ack_d3d_texbmaps;
extern var        *g_ack_d3d_texskins;
extern var        *g_ack_d3d_textotal;
extern var        *g_ack_d3d_texfree;
extern var        *g_ack_d3d_fogcolor1;
extern var        *g_ack_d3d_fogcolor2;
extern var        *g_ack_d3d_fogcolor3;
extern var        *g_ack_d3d_fogcolor4;
extern var        *g_ack_mouse_spot;
extern var        *g_ack_mouse_pos;
extern var        *g_ack_mouse_mode;
extern var        *g_ack_mouse_range;
extern var        *g_ack_d3d_transform;

s32     Acknex_BeginRenderScenePass(void);
void    Acknex_ClearFullScreenViewport(void);
void    Acknex_NoOpPortalHook(f32 *clip_a, f32 *clip_b);
u32     Acknex_PackFixedPointRgbColor(var *color_vec);
void   *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags);
s32     Acknex_DrawBeginImpl(void);
void    Acknex_ExecuteSceneRenderPass(void);
void    Acknex_SelectAndBindActiveHardwareLights(void);

void    CAcknexApp_QueryVideoMemory(void);
void    CAcknexApp_EndD3DScene(void);
void    CAcknexApp_SetOrCreateD3DRenderTarget(void *tex_desc);

void    CRenderEngine_ApplyViewportMode(s32 mode);
void    CRenderEngine_SyncSceneLightsToD3DDevice(void);
void    CRenderEngine_CalculateViewViewportRect(K22View *view);
void    CRenderEngine_ClearViewBuffers(u32 clear_flags);

void    CWorldEntityMgr_SetActiveView(K22View *view);
AcknexTypesENTITY *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);

void    CMath_BuildTrigLookupTable(void);
void    CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale);

u32     CAudioMgr_UpdateDirectSound3DListener(const K22Vec3f *pos, const K22Vec3f *vel, const K22Vec3f *dir);
void    CAudioMgr_UpdateSoundChannels(void);

void    CRenderEngine_RenderAllActiveViewsFrame(void);

#endif /* K22_RENDER_VIEW_RENDER_H */

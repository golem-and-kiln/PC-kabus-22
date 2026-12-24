/* Core Acknex render API: material/bmap lookup, vertex bounds access, GDI borders, and D3D init. */

#include "render/acknex_render_api_core.h"
#include "types/win32_compat.h"
#include <string.h>

#ifdef _WIN32
#define k22_stricmp _stricmp
#else
#define k22_stricmp strcasecmp
#endif

static void s_video_filter_dtor_noop(void)
{
}

static const void *const s_video_filter_dtor_vtbl_base[1] = {
    (const void *)&s_video_filter_dtor_noop
};

static const void *const s_video_filter_dtor_vtbl_filter[1] = {
    (const void *)&s_video_filter_dtor_noop
};

static const void *const s_video_filter_dtor_vtbl_pin_setup[1] = {
    (const void *)&s_video_filter_dtor_noop
};

static const void *const s_video_filter_dtor_vtbl_qual_prop[1] = {
    (const void *)&s_video_filter_dtor_noop
};

static const void *const s_video_filter_dtor_vtbl_quality_ctrl[1] = {
    (const void *)&s_video_filter_dtor_noop
};

static const char *const s_overlay_default_string_tag = "_str";

static void s_overlay_register_var_cb(void)
{
}

static void *s_overlay_find_var_cb(const char *name)
{
    (void)name;
    return NULL;
}

static s32 s_overlay_call_script_cb(void *func_ptr, s32 arg_a, s32 arg_b, s32 arg_c, s32 arg_d)
{
    (void)func_ptr;
    (void)arg_a;
    (void)arg_b;
    (void)arg_c;
    (void)arg_d;
    return 0;
}

static s32 s_overlay_return_true_cb(void)
{
    return 1;
}

static void s_overlay_dispatch_render_cb(s32 slot_index, s32 arg_a, s32 arg_b, s32 arg_c)
{
    (void)slot_index;
    (void)arg_a;
    (void)arg_b;
    (void)arg_c;
}

/* Clamps an entity animation frame index to the valid [0, num_frames - 1] range. */
static s32 clamp_entity_anim_frame_index(const K22RenderEntityView *entity_view)
{
    s32 frame_idx = (entity_view->base.frame >> ACK_FIXED_SHIFT) - 1;
    s32 max_frame;

    if (frame_idx < 0) {
        return 0;
    }

    max_frame = entity_view->asset->num_frames - 1;
    if (frame_idx > max_frame) {
        frame_idx = max_frame;
    }

    return frame_idx;
}

/* Computes total serialized save buffer size across the registered material linked list. */
s32 Acknex_GetTotalMaterialsBufferSize(void)
{
    AcknexTypesMATERIAL *mat = (AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_52;
    s32 total_bytes = 0;

    while (mat != NULL) {
        mat = (AcknexTypesMATERIAL *)mat->link.next;
        total_bytes += K22_MATERIAL_SAVE_RECORD_SIZE;
    }

    return total_bytes;
}

/* Computes the byte address of the active frame vertex array for a mesh collider proxy. */
void *K22_THISCALL Acknex_ComputeMeshVertexAddress(K22MeshColliderProxy *self)
{
    K22RenderEntityView *entity_view = self->lpVtbl->get_entity(self);
    AcknexRenderApiK22AnimModelData *model_data = entity_view->asset->model_data;
    s32 frame_offset = self->frame_index * model_data->frame_stride + model_data->first_frame_offset;
    u8 *frame_base = (u8 *)model_data + frame_offset;

    return frame_base + sizeof(K22AnimFrameHeader);
}

/* Packs a 3-component fixed-point [0..255] vector into an 8-bit BGR/RGB dword. */
u32 Acknex_PackFixedPointRgbColor(var *color_vec)
{
    u32 blue_part = ((u32)(color_vec[0] >> 8)) & K22_PACKED_BLUE_MASK;
    u32 green_part = ((u32)color_vec[1]) & K22_PACKED_GC_MASK;
    u32 red_part = ((u32)color_vec[2]) & K22_PACKED_GC_MASK;
    u32 packed_gb = (u32)((s32)(green_part | blue_part) >> 2);

    return packed_gb | (red_part << 6);
}

/* Restores base vtable pointers on the DirectShow video texture filter before destruction. */
void Acknex_DestructVideoRendererFilter(void *self)
{
    K22VideoFilterLayout *filter = (K22VideoFilterLayout *)self;

    filter->vtable_base = s_video_filter_dtor_vtbl_base;
    filter->vtable_filter = s_video_filter_dtor_vtbl_filter;
    filter->vtable_pin_setup = s_video_filter_dtor_vtbl_pin_setup;
    filter->vtable_qual_prop = s_video_filter_dtor_vtbl_qual_prop;
    filter->vtable_quality_ctrl = s_video_filter_dtor_vtbl_quality_ctrl;
    mw_proc_0057f2b0(self);
}

/* Finds a registered bitmap in the global BMAP list by its masked handle index. */
AcknexTypesBMAP *Acknex_FindBmapById(u32 bmap_id)
{
    AcknexTypesBMAP *entry = (AcknexTypesBMAP *)(uintptr_t)g_ren_state_46;
    u32 target_index;

    if ((s32)bmap_id <= 0) {
        return NULL;
    }

    target_index = bmap_id & K22_HANDLE_INDEX_MASK;
    while (entry != NULL) {
        if (((u32)entry->link.index & K22_HANDLE_INDEX_MASK) == target_index) {
            return entry;
        }
        entry = (AcknexTypesBMAP *)entry->link.next;
    }

    return NULL;
}

/* Finds a registered material in the legacy material list by its masked handle index. */
AcknexTypesMATERIAL *Acknex_FindMaterialById(u32 material_id)
{
    AcknexTypesMATERIAL *entry = (AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_47;
    u32 target_index;

    if ((s32)material_id <= 0) {
        return NULL;
    }

    target_index = material_id & K22_HANDLE_INDEX_MASK;
    while (entry != NULL) {
        if (((u32)entry->link.index & K22_HANDLE_INDEX_MASK) == target_index) {
            return entry;
        }
        entry = (AcknexTypesMATERIAL *)entry->link.next;
    }

    return NULL;
}

/* Finds a registered material in the active material list by case-insensitive name. */
AcknexTypesMATERIAL *Acknex_FindMaterialByName(const char *name)
{
    AcknexTypesMATERIAL *entry = (AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_52;

    while (entry != NULL) {
        if (entry->link.name != NULL && k22_stricmp(entry->link.name, name) == 0) {
            return entry;
        }
        entry = (AcknexTypesMATERIAL *)entry->link.next;
    }

    return NULL;
}

/* Queues a bitmap to capture the current framebuffer region on the next post-frame pass. */
void Acknex_BmapForScreenImpl(AcknexTypesBMAP *bmap, s32 pos_x, s32 pos_y)
{
    g_ren_state_38 = (u32)(uintptr_t)bmap;
    g_ren_state_37 = (u32)pos_y;
    g_ren_state_36 = (pos_x < 1) ? 1U : (u32)pos_x;
}

/* Converts a fixed-point VECTOR into floating-point world coordinates. */
void Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec)
{
    dst_vec->x = (f32)src_vec->x / ACKNEX_FIXED_SCALE_F;
    dst_vec->y = (f32)src_vec->y / ACKNEX_FIXED_SCALE_F;
    dst_vec->z = (f32)src_vec->z / ACKNEX_FIXED_SCALE_F;
}

/* Reads a model vertex position for the entity's current animation frame from the global mesh buffer. */
void Acknex_GetEntityVertexPosition(K22Vec3f *out_pos, const AcknexTypesENTITY *entity, s32 vert_index)
{
    const K22RenderEntityView *entity_view = (const K22RenderEntityView *)entity;
    const AcknexRenderApiK22AnimModelData *model_data = (const AcknexRenderApiK22AnimModelData *)(uintptr_t)g_ren_state_332;
    s32 frame_idx = clamp_entity_anim_frame_index(entity_view);
    s32 frame_offset = model_data->frame_stride * frame_idx + model_data->first_frame_offset;
    const u8 *frame_base = (const u8 *)model_data + frame_offset;
    const K22AnimVertex *verts = (const K22AnimVertex *)(frame_base + sizeof(K22AnimFrameHeader));

    out_pos->x = verts[vert_index].x;
    out_pos->y = verts[vert_index].y;
    out_pos->z = verts[vert_index].z;
}

/* Draws a 1-pixel GDI rectangle outline in the system button shadow color. */
void Acknex_DrawRectangleBorder(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom)
{
    HDC win_hdc = (HDC)hdc;
    u32 pen_color = (u32)GetSysColor(K22_GDI_COLOR_BTNSHADOW);
    HPEN border_pen = CreatePen(PS_SOLID, 1, pen_color);
    HGDIOBJ prev_pen = SelectObject(win_hdc, border_pen);

    MoveToEx(win_hdc, left, bottom, NULL);
    LineTo(win_hdc, left, top);
    LineTo(win_hdc, right, top);
    LineTo(win_hdc, right, bottom);
    LineTo(win_hdc, left, bottom);
    SelectObject(win_hdc, prev_pen);
    DeleteObject(border_pen);
}

/* Initializes the Acknex plugin/overlay SDK dispatch table and callback pointers. */
void Acknex_InitOverlayRenderCallbacks(void)
{
    u32 *state_cursor = &g_core_state_32;
    s32 remaining;

    for (remaining = K22_CORE_OVERLAY_STATE_DWORDS; remaining != 0; remaining -= 1) {
        *state_cursor = 0U;
        state_cursor += 1;
    }

    g_core_state_65 = K22_OVERLAY_SDK_VERSION;
    g_core_state_66 = (u32)(uintptr_t)&g_core_state_59;
    g_core_state_59 = (u32)(uintptr_t)&s_overlay_register_var_cb;
    g_core_state_60 = (u32)(uintptr_t)&s_overlay_find_var_cb;
    g_core_state_63 = (u32)(uintptr_t)&s_overlay_call_script_cb;
    g_core_state_64 = (u32)(uintptr_t)&s_overlay_default_string_tag;
    g_core_state_61 = (u32)(uintptr_t)&g_bsp_state_4;
    g_core_state_62 = (u32)(uintptr_t)&g_bsp_state_5;
    g_core_state_67 = (u32)(uintptr_t)&g_d3d_device_ready;
    g_core_state_72 = (u32)(uintptr_t)&s_overlay_return_true_cb;
    g_core_state_73 = (u32)(uintptr_t)&Acknex_NoOpPortalHook;
    g_core_state_68 = (u32)(uintptr_t)&g_app_state_10;
    g_core_state_69 = (u32)(uintptr_t)&g_core_state_56;
    g_core_state_57 = (u32)(uintptr_t)&s_overlay_dispatch_render_cb;
}

/* Updates a model/terrain vertex position and expands the current frame bounding box. */
void Acknex_SetEntityVertexPositionAndUpdateBounds(const K22Vec3f *pos, AcknexTypesENTITY *entity, s32 vert_index)
{
    const K22RenderEntityView *entity_view = (const K22RenderEntityView *)entity;
    K22RenderAssetHeader *asset = (K22RenderAssetHeader *)(uintptr_t)g_ren_state_482;
    AcknexRenderApiK22AnimModelData *asset_model = asset->model_data;
    AcknexRenderApiK22AnimModelData *shared_model = (AcknexRenderApiK22AnimModelData *)(uintptr_t)g_ren_state_332;
    s32 frame_idx = clamp_entity_anim_frame_index(entity_view);
    s32 asset_offset = asset_model->frame_stride * frame_idx + asset_model->first_frame_offset;
    K22AnimFrameHeader *frame_hdr = (K22AnimFrameHeader *)((u8 *)asset_model + asset_offset);
    s32 shared_offset = shared_model->frame_stride * frame_idx + shared_model->first_frame_offset;
    u8 *shared_base = (u8 *)shared_model + shared_offset;
    K22AnimVertex *verts = (K22AnimVertex *)(shared_base + sizeof(K22AnimFrameHeader));
    K22AnimVertex *target_vert = &verts[vert_index];

    asset->flags |= K22_ASSET_FLAG_DYNAMIC_DIRTY;

    if ((asset->flags & K22_ASSET_FLAG_TERRAIN) == 0U) {
        target_vert->x = pos->x;
        if (pos->x > frame_hdr->max_x) {
            frame_hdr->max_x = pos->x;
        }
        if (pos->x < frame_hdr->min_x) {
            frame_hdr->min_x = pos->x;
        }

        target_vert->y = pos->y;
        if (pos->y > frame_hdr->max_y) {
            frame_hdr->max_y = pos->y;
        }
        if (pos->y < frame_hdr->min_y) {
            frame_hdr->min_y = pos->y;
        }
    }

    target_vert->z = pos->z;
    if (pos->z > frame_hdr->max_z) {
        frame_hdr->max_z = pos->z;
    }
    if (pos->z < frame_hdr->min_z) {
        frame_hdr->min_z = pos->z;
    }
}

/* Draws a 3-pixel beveled 3D border frame in the given GDI device context. */
void Acknex_Draw3DBorderRect(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom)
{
    HDC win_hdc = (HDC)hdc;
    HPEN pen_highlight = CreatePen(PS_SOLID, 1, (u32)GetSysColor(K22_GDI_COLOR_BTNHIGHLIGHT));
    HPEN pen_face = CreatePen(PS_SOLID, 1, (u32)GetSysColor(K22_GDI_COLOR_BTNFACE));
    HPEN pen_shadow = CreatePen(PS_SOLID, 1, (u32)GetSysColor(K22_GDI_COLOR_BTNSHADOW));
    HGDIOBJ prev_pen = SelectObject(win_hdc, pen_highlight);
    s32 inner_left;
    s32 inner_bottom;

    MoveToEx(win_hdc, left, bottom, NULL);
    LineTo(win_hdc, left, top);
    LineTo(win_hdc, right, top);
    SelectObject(win_hdc, pen_shadow);
    LineTo(win_hdc, right, bottom);
    LineTo(win_hdc, left, bottom);

    SelectObject(win_hdc, pen_face);
    inner_left = left + 1;
    inner_bottom = bottom - 1;
    MoveToEx(win_hdc, inner_left, inner_bottom, NULL);
    LineTo(win_hdc, inner_left, top + 1);
    LineTo(win_hdc, right - 1, top + 1);
    LineTo(win_hdc, right - 1, inner_bottom);
    LineTo(win_hdc, inner_left, inner_bottom);

    SelectObject(win_hdc, pen_shadow);
    left += 2;
    bottom -= 2;
    MoveToEx(win_hdc, left, bottom, NULL);
    LineTo(win_hdc, left, top + 2);
    LineTo(win_hdc, right - 2, top + 2);
    SelectObject(win_hdc, pen_highlight);
    LineTo(win_hdc, right - 2, bottom);
    LineTo(win_hdc, left, bottom);

    SelectObject(win_hdc, prev_pen);
    DeleteObject(pen_highlight);
    DeleteObject(pen_face);
    DeleteObject(pen_shadow);
}

/* Clears the full screen viewport using the active background color. */
void Acknex_ClearFullScreenViewport(void)
{
    K22Rect viewport_rect;

    viewport_rect.left = 0;
    viewport_rect.top = 0;
    viewport_rect.right = g_screen_width_px;
    viewport_rect.bottom = g_screen_height_px;
    CRenderEngine_ClearViewportRect(g_ack_screen_color, &viewport_rect);
}

/* Resets client render target metrics when a capability code is reported. */
s32 Acknex_ResetRenderTargetMetrics(void)
{
    u32 cap_code = CAudioMgr_GetClientRenderTargetCapabilityCode();

    if (cap_code == 0U) {
        g_aud_state_1 = 0U;
        return 0;
    }

    g_aud_state_12 = 0U;
    g_core_state_137 = 0U;
    g_core_state_138 = 0U;
    g_core_state_139 = 0U;
    g_core_state_140 = 0U;
    g_core_state_141 = 0U;
    g_core_state_142 = 0U;
    g_core_state_143 = 0U;
    return (s32)g_aud_state_1;
}

/* Allocates and resets the primary/secondary render queues and compiler state. */
void Acknex_AllocateRenderQueues(void)
{
    u32 *queue_primary = (u32 *)(uintptr_t)g_ren_state_50;
    u32 *queue_secondary;

    if (queue_primary == NULL) {
        g_scr_state_125 = g_ent_state_1 * K22_RENDER_QUEUE_STRIDE;
        queue_primary = (u32 *)Acknex_EngineAllocAligned(g_scr_state_125);
        g_ren_state_50 = (u32)(uintptr_t)queue_primary;
        queue_secondary = (u32 *)Acknex_EngineAllocAligned(g_scr_state_125);
        g_ren_state_51 = (u32)(uintptr_t)queue_secondary;
    } else {
        queue_secondary = (u32 *)(uintptr_t)g_ren_state_51;
    }

    g_scr_state_112 = (u32)(uintptr_t)queue_secondary;
    g_scr_state_114 = (u32)(uintptr_t)queue_primary;
    g_scr_state_115 = (u32)(uintptr_t)queue_primary;
    g_scr_state_117 = (u32)(uintptr_t)queue_secondary;

    queue_secondary[0] = 0U;
    queue_primary[0] = 0U;
    queue_secondary[1] = 0U;
    queue_primary[1] = 0U;

    CScriptCompiler_ResetCompilerState();
}

/* Initializes default D3D render states, the 8x8 white fallback texture, and vertex buffers. */
u32 Acknex_InitD3DRendererSubsystem(void)
{
    const var *max_verts_var;
    s32 max_verts;

    g_pD3DDevice = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_34;
    if (g_pD3DDevice == NULL) {
        Acknex_ErrorDispatch_Error(K22_ERR_D3D_NO_DEVICE, NULL, 0);
    }

    CRenderEngine_InitDefaultD3DRenderStates();

    if (g_ren_state_250 == 0U) {
        u32 *pixel_cursor = &g_ren_state_254;
        s32 remaining;

        for (remaining = K22_WHITE_TEX_DWORDS; remaining != 0; remaining -= 1) {
            *pixel_cursor = K22_WHITE_TEX_PIXEL_FILL;
            pixel_cursor += 1;
        }

        CRenderEngine_AllocManagedTextureAndTrackBytes(
            (void **)(void *)&g_ren_state_250,
            (const u8 *)&g_ren_state_254,
            K22_WHITE_TEX_SIZE_PX,
            K22_WHITE_TEX_SIZE_PX,
            K22_WHITE_TEX_BPP_BITS,
            0,
            K22_WHITE_TEX_UPLOAD_FLAGS
        );
    }

    if ((g_bsp_state_3 & K22_TEX_STAGE_DISABLE_FLAG) == 0U) {
        g_ren_state_8 = 0U;
    }

    max_verts_var = (const var *)(uintptr_t)g_ren_state_61;
    max_verts = *max_verts_var >> ACK_FIXED_SHIFT;
    if (max_verts < K22_VERTS_CAP_MIN) {
        max_verts = K22_VERTS_CAP_MIN;
    } else if (max_verts > K22_VERTS_CAP_MAX) {
        max_verts = K22_VERTS_CAP_MAX;
    }

    g_ren_state_185 = (u32)max_verts;
    g_ren_state_186 = (u32)((max_verts / 3) - 3);

    if (g_ren_state_249 == 0U) {
        g_ren_state_249 = (u32)(uintptr_t)Acknex_EngineAllocAligned((u32)(max_verts * K22_VERT_RECORD_BYTES));
    }

    return 1U;
}

/* Core render pipeline buffers, D3D primitive flushing, device lost/reset hooks, entity defaults, and LOD selection. */

#include "render/render_pipeline_core.h"

#include <stdlib.h>
#include <string.h>

static f32 core_bits_to_f32(u32 bits)
{
    f32 result = 0.0f;

    memcpy(&result, &bits, sizeof(result));
    return result;
}

static u32 core_f32_to_bits(f32 value)
{
    u32 bits = 0U;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void core_write_u8_flag(u32 *storage, u8 value)
{
    u8 *byte_ptr = (u8 *)(void *)storage;

    *byte_ptr = value;
}

static u8 core_read_u8_flag(const u32 *storage)
{
    const u8 *byte_ptr = (const u8 *)(const void *)storage;

    return *byte_ptr;
}

/* Returns the current allocated offset within the dynamic render buffer. */
s32 CRenderEngine_GetDynamicBufferSize(void)
{
    return (s32)g_ren_state_143;
}

/* Resets per-level skin, shadow map, and surface texture memory counters to zero. */
void CRenderEngine_ResetRenderCounters(void)
{
    g_stat_skin_tex_bytes = 0;
    g_stat_shadow_tex_bytes = 0;
    g_stat_surface_tex_bytes = 0;
}

/* Resolves the active MATERIAL for a BSP surface from the active entity, surface override, or fallback. */
AcknexTypesMATERIAL *K22_FASTCALL CRenderEngine_NullRenderStateHook(
    const K22BspSurfaceMatSlot *surface,
    AcknexTypesMATERIAL *fallback_mat)
{
    if (g_ren_state_481 != 0U) {
        const AcknexTypesENTITY *active_entity = (const AcknexTypesENTITY *)(uintptr_t)g_bsp_state_43;

        if (active_entity->material != NULL) {
            return active_entity->material;
        }
    }
    if (surface->material != NULL) {
        return surface->material;
    }
    return fallback_mat;
}

/* Submits the dynamic scratch vertex buffer as a D3DPT_TRIANGLESTRIP via DrawPrimitiveUP. */
void K22_FASTCALL CRenderEngine_DrawDynamicTriangleStrip(s32 vertex_count, u32 vertex_stride)
{
    K22RenderD3dDevice9 *device = (K22RenderD3dDevice9 *)(void *)g_pD3DDevice;
    const void *vert_data = (const void *)(uintptr_t)g_ren_state_249;

    g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
        device,
        K22_D3DPT_TRIANGLESTRIP,
        (u32)(vertex_count - 2),
        vert_data,
        vertex_stride);
}

/* Notifies all active TrueType ID3DXFont objects that the Direct3D device was lost. */
void CRenderEngine_BroadcastDeviceLost(void)
{
    K22RenderFont *font = (K22RenderFont *)(uintptr_t)g_ren_state_47;

    while (font != NULL) {
        if (font->cpl == K22_FONT_TRUETYPE_CPL && font->bmap.ptr != NULL) {
            K22RenderD3dxFont *d3dx_font = (K22RenderD3dxFont *)font->bmap.ptr;

            d3dx_font->lpVtbl->OnLostDevice(d3dx_font);
        }
        font = (K22RenderFont *)font->link.next;
    }
}

/* Notifies all active TrueType ID3DXFont objects that the Direct3D device was reset. */
void CRenderEngine_BroadcastDeviceReset(void)
{
    K22RenderFont *font = (K22RenderFont *)(uintptr_t)g_ren_state_47;

    while (font != NULL) {
        if (font->cpl == K22_FONT_TRUETYPE_CPL && font->bmap.ptr != NULL) {
            K22RenderD3dxFont *d3dx_font = (K22RenderD3dxFont *)font->bmap.ptr;

            d3dx_font->lpVtbl->OnResetDevice(d3dx_font);
        }
        font = (K22RenderFont *)font->link.next;
    }
}

/* Resets an entity render slot's lighting color and ambient byte back to neutral defaults. */
void CRenderEngine_ResetRenderTargetParams(void *render_slot)
{
    K22EntityRenderSlot *slot = (K22EntityRenderSlot *)render_slot;

    slot->color_blue = (u16)K22_ENT_SLOT_BLUE_DEFAULT;
    slot->ambient_byte = (u8)K22_ENT_SLOT_AMBIENT_DEFAULT;
    slot->color_green = 0U;
    slot->color_red = 0U;
    slot->light_extra = 0U;
}

/* Flushes any queued triangles in the dynamic scratch buffer using DrawPrimitiveUP. */
void CRenderEngine_FlushDrawPrimitiveUP(void)
{
    if (g_ren_state_158 != 0U) {
        K22RenderD3dDevice9 *device = (K22RenderD3dDevice9 *)(void *)g_pD3DDevice;
        const void *vert_data = (const void *)(uintptr_t)g_ren_state_249;

        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_D3DPT_TRIANGLELIST,
            g_ren_state_158,
            vert_data,
            K22_DYNAMIC_VERTEX_STRIDE);
    }
}

/* Invokes a __thiscall element constructor/destructor callback across a contiguous array. */
void K22_COM_CALL CRenderEngine_InvokeCallbackNTimes(
    void *array_base,
    u32 elem_stride,
    s32 count,
    void (K22_THISCALL *elem_fn)(void *))
{
    u8 *cursor = (u8 *)array_base;
    s32 remaining = count;

    while (remaining > 0) {
        elem_fn(cursor);
        cursor += elem_stride;
        remaining -= 1;
    }
}

/* Initializes a K22D3DEnumeration block with 640x480 minimum fullscreen constraints. */
void CRenderEngine_InitRenderTargetSize640x480(K22D3DEnumeration *enumeration)
{
    enumeration->adapter_info_list = NULL;
    enumeration->allowed_adapter_format_list = NULL;
    enumeration->app_min_fullscreen_width = K22_ENUM_DEFAULT_WIDTH;
    enumeration->app_min_fullscreen_height = K22_ENUM_DEFAULT_HEIGHT;
    enumeration->app_min_color_channel_bits = K22_ENUM_DEFAULT_COLOR_BITS;
    enumeration->app_min_alpha_channel_bits = 0U;
    enumeration->app_min_depth_bits = K22_ENUM_DEFAULT_DEPTH_BITS;
    enumeration->app_min_stencil_bits = 0U;
    enumeration->app_uses_depth_buffer = 0U;
    enumeration->app_uses_mixed_vp = 0U;
    enumeration->app_requires_windowed = 0U;
    enumeration->app_requires_fullscreen = 0U;
}

/* Broadcasts device lost (state == 0) or reset (state != 0) to all material ID3DXEffect objects. */
void CRenderEngine_BroadcastDeviceStateChange(s32 state)
{
    K22RenderMaterialNode *material = (K22RenderMaterialNode *)(uintptr_t)g_ren_state_52;

    while (material != NULL) {
        if (material->effect != NULL) {
            if (state == 0) {
                material->effect->lpVtbl->OnLostDevice(material->effect);
            } else {
                material->effect->lpVtbl->OnResetDevice(material->effect);
            }
        }
        material = (K22RenderMaterialNode *)material->link.next;
    }
}

/* Zeroes a K22RenderPanel descriptor and sets default alpha, scale, color, and position sentinels. */
void CRenderEngine_InitializeDefaultRenderParams(K22RenderPanel *panel)
{
    memset(panel, 0, sizeof(*panel));
    panel->prev_pos_x = K22_PANEL_PREV_COORD_UNSET;
    panel->prev_pos_y = K22_PANEL_PREV_COORD_UNSET;
    panel->base.scale_x = K22_PANEL_DEFAULT_SCALE;
    panel->base.scale_y = K22_PANEL_DEFAULT_SCALE;
    panel->base.alpha = K22_PANEL_DEFAULT_ALPHA;
    panel->base.blue = K22_PANEL_DEFAULT_COLOR;
    panel->base.green = K22_PANEL_DEFAULT_COLOR;
    panel->base.red = K22_PANEL_DEFAULT_COLOR;
}

/* Rewinds the dynamic buffer cursor to buffer_pos, zeroes the reclaimed tail, and updates nexus. */
void CRenderEngine_ResetDynamicBufferPosition(s32 buffer_pos)
{
    u8 *buffer_base = (u8 *)(uintptr_t)g_ren_state_148;
    u32 clear_bytes = g_ren_state_143 - (u32)buffer_pos;

    memset(&buffer_base[buffer_pos], 0, clear_bytes);
    g_ren_state_143 = (u32)buffer_pos;
    *g_ack_nexus = (var)(g_ren_state_147 + (u32)buffer_pos);
}

/* Selects a 0..3 LOD index by comparing scaled view distance against three threshold values. */
u32 K22_THISCALL CRenderEngine_SelectLodIndex(const f32 *lod_thresholds, f32 distance)
{
    f32 scaled_dist = core_bits_to_f32(g_ren_state_571) * distance;

    if (lod_thresholds[0] <= scaled_dist) {
        return 0U;
    }
    if (lod_thresholds[1] <= scaled_dist) {
        return 1U;
    }
    return (scaled_dist < lod_thresholds[2]) ? 3U : 2U;
}

/* Increments the dynamic triangle count and flushes/resets the batch once full. */
void CRenderEngine_FlushPrimitiveBatchIfFull(void)
{
    g_ren_state_158 += 1U;
    if ((s32)g_ren_state_186 <= (s32)g_ren_state_158) {
        K22RenderD3dDevice9 *device = (K22RenderD3dDevice9 *)(void *)g_pD3DDevice;
        const void *vert_data = (const void *)(uintptr_t)g_ren_state_249;

        if (g_ren_state_158 != 0U) {
            g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
                device,
                K22_D3DPT_TRIANGLELIST,
                g_ren_state_158,
                vert_data,
                K22_DYNAMIC_VERTEX_STRIDE);
        }
        device->lpVtbl->SetFVF(device, K22_D3DFVF_PARTICLE_VERTEX);
        g_ren_state_245 = g_ren_state_249;
        g_ren_state_158 = 0U;
    }
}

/* Frees temporary scratch memory back to target_offset, zeroing the released arena region. */
void CRenderEngine_FreeTempMemory(s32 target_offset)
{
    u8 *buffer_base = (u8 *)(uintptr_t)g_ren_state_148;
    u32 clear_bytes;
    u32 start_offset;

    if (core_read_u8_flag(&g_ren_state_145) != 0U) {
        core_write_u8_flag(&g_ren_state_145, K22_BYTE_FLAG_CLEAR);
        CRenderEngine_FreeTempMemory((s32)g_ren_state_144);
    }

    clear_bytes = g_ren_state_147 - (u32)target_offset;
    start_offset = g_ren_state_146 - g_ren_state_147;
    memset(&buffer_base[start_offset], 0, clear_bytes);
    g_ren_state_147 = (u32)target_offset;
    *g_ack_nexus = (var)(g_ren_state_143 + (u32)target_offset);
}

/* Initializes an entity's render slot with unit scale, default lighting/alpha bytes, and random phase. */
void CRenderEngine_InitEntityVisualProperties(void *render_slot)
{
    K22EntityRenderSlot *slot = (K22EntityRenderSlot *)render_slot;
    s32 rand_sample;

    slot->scale.z = 1.0f;
    slot->scale.y = 1.0f;
    slot->scale.x = 1.0f;
    slot->color_blue = (u16)K22_ENT_SLOT_BLUE_DEFAULT;
    slot->ambient_byte = (u8)K22_ENT_SLOT_AMBIENT_DEFAULT;
    slot->color_green = 0U;
    slot->color_red = 0U;
    slot->light_extra = 0U;

    rand_sample = rand();
    slot->alpha_byte = (u8)K22_ENT_SLOT_ALPHA_DEFAULT;
    slot->albedo_byte = (u8)K22_ENT_SLOT_ALBEDO_DEFAULT;
    slot->internal_flags = K22_ENT_SLOT_FLAGS_DEFAULT;
    slot->phase_offset = (f32)((f64)(f32)rand_sample * K22_ENT_PHASE_RAND_SCALE);
}

/* Computes projection depth-scale and bias coefficients from clip planes or depth threshold. */
void K22_COM_CALL CRenderEngine_ComputeDepthScaleCoefficients(f32 depth_arg)
{
    if (g_ren_state_595 != 0U) {
        f32 near_z = core_bits_to_f32(g_ren_state_596);
        f32 far_z = core_bits_to_f32(g_ren_state_597);
        f32 depth_scale = far_z / (far_z - near_z);

        g_ren_state_599 = core_f32_to_bits(depth_scale);
        g_ren_state_598 = core_f32_to_bits(depth_scale * near_z);
        return;
    }

    if ((f64)depth_arg >= K22_DEPTH_NEAR_CLIP_THRESHOLD) {
        g_ren_state_599 = core_f32_to_bits(K22_DEPTH_SCALE_HIGH);
        g_ren_state_598 = core_f32_to_bits(K22_DEPTH_BIAS_HIGH);
    } else {
        g_ren_state_599 = core_f32_to_bits(K22_DEPTH_SCALE_LOW);
        g_ren_state_598 = core_f32_to_bits(K22_DEPTH_BIAS_LOW);
    }
}

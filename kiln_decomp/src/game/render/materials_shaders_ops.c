#include "app/d3d9_device_core.h"
/* Texture descriptor management, D3D9 material/blend setup, and D3DX effect constant binding. */

#include "render/materials_shaders_ops.h"

/* Rounds a texture dimension up to the next power of two, clamped below by min_dim. */
static s32 round_up_tex_dim_pow2(s32 dim, s32 min_dim)
{
    s32 shift = 0;
    s32 adjusted;

    if (dim < min_dim) {
        return min_dim;
    }

    adjusted = dim - 1;
    for (adjusted >>= 1; adjusted != 0; adjusted >>= 1) {
        shift += 1;
    }
    return 1 << ((u32)(shift + 1) & K22_SHIFT_BITS_MASK);
}

/* Releases the underlying D3D texture interface on a list node if it belongs to a known pool. */
static void release_tex_node_d3d_interface(K22D3dTexListNode *node)
{
    u32 pool_tag = (u32)node->link.index & K22_TEX_HANDLE_TYPE_MASK;

    if ((pool_tag == K22_TEX_HANDLE_BMAP_TAG || pool_tag == K22_TEX_HANDLE_MODEL_TAG) &&
        node->desc.base.d3d_tex != NULL) {
        node->desc.base.d3d_tex->lpVtbl->Release(node->desc.base.d3d_tex);
        node->desc.base.d3d_tex = NULL;
    }
}

/* Computes estimated VRAM footprint in bytes for a texture descriptor, including mip chain overhead. */
static s32 compute_tex_footprint_bytes(const MaterialsShadersCoreK22D3dTexDesc *tex_desc, u32 tex_flags)
{
    s32 tex_bytes = (tex_desc->bpp >> 3) * tex_desc->height * tex_desc->width;

    if ((tex_flags & K22_TEX_ALLOC_AUTOMIP_FLAG) != 0U) {
        tex_bytes = (tex_bytes >> 2) + tex_bytes + (tex_bytes >> 6) + (tex_bytes >> 4);
    }
    return tex_bytes;
}

/* Sets standard alpha blending and Z-write render states for translucent or opaque mesh passes. */
static void set_mesh_alpha_blend_and_zwrite(s32 blend_state, s32 z_state, u32 z_write_enable)
{
    if ((s32)g_ren_state_203 != blend_state) {
        g_ren_state_203 = (u32)blend_state;
        if (blend_state == K22_BLEND_STATE_OPAQUE) {
            g_pD3DDevice->lpVtbl->SetRenderState(
                g_pD3DDevice, K22_D3DRS_ALPHABLENDENABLE, 0U);
        } else {
            g_pD3DDevice->lpVtbl->SetRenderState(
                g_pD3DDevice, K22_D3DRS_ALPHABLENDENABLE, 1U);
            g_pD3DDevice->lpVtbl->SetRenderState(
                g_pD3DDevice, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
            g_pD3DDevice->lpVtbl->SetRenderState(
                g_pD3DDevice, K22_D3DRS_DESTBLEND, K22_D3DBLEND_INVSRCALPHA);
        }
    }

    if ((s32)g_ren_state_204 != z_state) {
        g_ren_state_204 = (u32)z_state;
        g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_ZENABLE, 1U);
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_ZWRITEENABLE, z_write_enable);
    }
}

/* Preloads a material skin bitmap, binds it to the active D3DX effect, and updates fallback slot. */
static void bind_material_skin_slot(
    AcknexTypesBMAP *skin_bmap,
    const char *param_name,
    u32 *fallback_ent_skin)
{
    if (skin_bmap != NULL) {
        const MaterialsShadersCoreK22D3dTexDesc *tex_desc = (const MaterialsShadersCoreK22D3dTexDesc *)Acknex_BmapDispatch_BmapPreload(
            skin_bmap, 0);
        g_ren_state_68 = (u32)g_pActiveEffect->lpVtbl->SetTexture(
            g_pActiveEffect, param_name, tex_desc->d3d_tex);
        if (*fallback_ent_skin == 0U) {
            *fallback_ent_skin = (u32)(uintptr_t)skin_bmap;
        }
    }
}

/* Preloads an entity skin bitmap handle and binds it to the active D3DX effect sampler parameter. */
static void bind_entity_skin_slot(u32 bmap_handle, const char *param_name)
{
    if (bmap_handle != 0U) {
        const MaterialsShadersCoreK22D3dTexDesc *tex_desc = (const MaterialsShadersCoreK22D3dTexDesc *)Acknex_BmapDispatch_BmapPreload(
            (AcknexTypesBMAP *)(uintptr_t)bmap_handle, 0);
        g_ren_state_68 = (u32)g_pActiveEffect->lpVtbl->SetTexture(
            g_pActiveEffect, param_name, tex_desc->d3d_tex);
    }
}

/* Trivial constructor callback passed to InvokeCallbackNTimes when initializing shader light arrays. */
static void K22_THISCALL init_vec4_array_elem_noop(void *elem)
{
    (void)elem;
}

/* Computes normalized UV scroll offsets by dividing entity scroll values by the active texture size. */
void CRenderEngine_ComputeNormalizedTextureUVOffsets(void)
{
    const K22ShaderEntity *current_entity = (const K22ShaderEntity *)(uintptr_t)g_bsp_state_43;
    const MaterialsShadersCoreK22D3dTexDesc *current_tex;
    f32 *out_u = (f32 *)(void *)&g_ren_state_178;
    f32 *out_v = (f32 *)(void *)&g_ren_state_179;

    if (current_entity->base.intern1[0] == 0 && current_entity->base.intern1[1] == 0) {
        *out_u = 0.0f;
        *out_v = 0.0f;
        return;
    }

    CRenderEngine_CalculateMaterialTextureUVOffsets();
    current_tex = (const MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_160;
    *out_u /= (f32)current_tex->width;
    *out_v /= (f32)current_tex->height;
}

/* Allocates or updates a texture descriptor node, rounds dimensions to power-of-two, and uploads D3D9 texture. */
MaterialsShadersCoreK22D3dTexDesc *CRenderEngine_CreateTextureDescriptor(
    const void *src_pixels,
    const void *palette,
    s32 width,
    s32 height,
    s32 bpp,
    s32 pitch_pixels,
    u32 flags,
    MaterialsShadersCoreK22D3dTexDesc *tex_desc)
{
    K22D3dTexDescExt *desc_ext = (K22D3dTexDescExt *)tex_desc;
    s32 min_dim;

    if (desc_ext == NULL) {
        K22D3dTexListNode *node = (K22D3dTexListNode *)Acknex_AllocZeroMemory(
            (u32)sizeof(K22D3dTexListNode));
        u32 node_tag = ((flags & K22_TEX_ALLOC_BMAP_FLAG) | K22_TEX_ALLOC_TAG_BASE) <<
            K22_TEX_ALLOC_BMAP_SHIFT;
        Acknex_InsertTextureDescriptor(node, (void **)(void *)&g_ren_state_71, node_tag);
        desc_ext = &node->desc;
    }

    desc_ext->base.palette_ptr = (void *)(uintptr_t)palette;
    desc_ext->alpha_mode = -1;
    desc_ext->base.src_pixels = (void *)(uintptr_t)src_pixels;
    desc_ext->base.src_width = width;
    desc_ext->base.src_height = height;
    desc_ext->base.src_pitch_pixels = pitch_pixels;

    min_dim = (s32)g_ren_state_20;
    desc_ext->base.width = round_up_tex_dim_pow2(width, min_dim);
    desc_ext->base.height = round_up_tex_dim_pow2(height, min_dim);
    desc_ext->base.bpp = bpp;
    desc_ext->base.flags = flags;

    if (src_pixels != NULL) {
        CAcknexApp_CreateAndLoadD3DTexture2D(&desc_ext->base, 0);
    }

    return &desc_ext->base;
}

/* Releases and frees all unreferenced texture descriptor nodes from the global texture list. */
void CRenderEngine_PurgeUnreferencedTextures(void)
{
    K22D3dTexListNode *prev_node;
    K22D3dTexListNode *head_node = (K22D3dTexListNode *)(uintptr_t)g_ren_state_71;

    while (head_node != NULL && ((u32)head_node->link.index & K22_TEX_HANDLE_KEEP_BIT) == 0U) {
        K22D3dTexListNode *next_node = (K22D3dTexListNode *)head_node->link.next;

        g_ren_state_71 = (u32)(uintptr_t)next_node;
        release_tex_node_d3d_interface(head_node);
        Acknex_StrForNumImpl(head_node);
        head_node = (K22D3dTexListNode *)(uintptr_t)g_ren_state_71;
    }

    if (head_node == NULL) {
        return;
    }

    prev_node = head_node;
    while (prev_node->link.next != NULL) {
        K22D3dTexListNode *curr_node = (K22D3dTexListNode *)prev_node->link.next;

        if (((u32)curr_node->link.index & K22_TEX_HANDLE_KEEP_BIT) == 0U) {
            prev_node->link.next = curr_node->link.next;
            release_tex_node_d3d_interface(curr_node);
            Acknex_StrForNumImpl(curr_node);
        } else {
            prev_node = curr_node;
        }
    }
}

/* Configures stage 0/1 ops, wrap addressing, mipmap LOD bias, and disables culling for mesh rendering. */
void CRenderEngine_SetupAlphaBlendRenderState(void)
{
    if (g_ren_state_208 != K22_D3DTA_TEXTURE) {
        g_ren_state_208 = K22_D3DTA_TEXTURE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    }
    if (g_ren_state_209 != K22_D3DTA_TEXTURE) {
        g_ren_state_209 = K22_D3DTA_TEXTURE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);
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
    if (g_ren_state_9 != 1U) {
        g_ren_state_9 = 1U;
        g_pD3DDevice->lpVtbl->SetSamplerState(
            g_pD3DDevice, 0U, K22_D3DSAMP_ADDRESSU, K22_D3DTADDRESS_WRAP);
        g_pD3DDevice->lpVtbl->SetSamplerState(
            g_pD3DDevice, 0U, K22_D3DSAMP_ADDRESSV, K22_D3DTADDRESS_WRAP);
    }

    CRenderEngine_ApplyMipmapLodBias(*g_ack_d3d_mipmapping, *g_ack_mip_flat);
    g_pD3DDevice->lpVtbl->SetRenderState(
        g_pD3DDevice, K22_D3DRS_CULLMODE, K22_D3DCULL_NONE);
}

/* Draws a 2D textured screen-aligned quad with optional sub-rectangle cropping and pixel-center UV bias. */
void CRenderEngine_Draw2DTexturedScreenQuad(
    MaterialsShadersCoreK22D3dTexDesc *tex_desc,
    s32 x,
    s32 y,
    s32 width,
    s32 height,
    s32 src_x,
    s32 src_y,
    s32 src_w,
    s32 src_h)
{
    RECT quad_rect;
    s32 right_x;
    s32 bottom_y;
    f32 inv_tex_w;
    f32 inv_tex_h;
    f32 u_left;
    f32 u_right;
    f32 v_top;
    f32 v_bottom;

    if (x >= g_screen_width_px || y >= g_screen_height_px) {
        return;
    }

    if (src_w == 0 || src_h == 0) {
        src_w = tex_desc->src_width;
        src_h = tex_desc->src_height;
        src_x = 0;
        src_y = 0;
    }

    if (width == 0 || height == 0) {
        width = src_w;
        height = src_h;
    }

    right_x = x + width;
    bottom_y = y + height;
    SetRect(&quad_rect, x, y, right_x - 1, bottom_y - 1);
    if (quad_rect.right < 0 || quad_rect.bottom < 0) {
        return;
    }

    inv_tex_w = (f32)(1.0 / (f64)tex_desc->width);
    u_left = ((f32)src_x + K22_2D_PIXEL_CENTER_BIAS_F) * inv_tex_w;
    u_right = ((f32)(src_x + src_w) + K22_2D_PIXEL_CENTER_BIAS_F) * inv_tex_w;

    inv_tex_h = (f32)(1.0 / (f64)tex_desc->height);
    v_top = ((f32)src_y + K22_2D_PIXEL_CENTER_BIAS_F) * inv_tex_h;
    v_bottom = ((f32)(src_y + src_h) + K22_2D_PIXEL_CENTER_BIAS_F) * inv_tex_h;

    CRenderEngine_SetCachedTextureStage(0, tex_desc);
    CRenderEngine_Set2DVertexFVFAndResetBuffer();
    CRenderEngine_AppendTransformedVertex2D(x, y, u_left, v_top);
    CRenderEngine_AppendTransformedVertex2D(right_x, y, u_right, v_top);
    CRenderEngine_AppendTransformedVertex2D(x, bottom_y, u_left, v_bottom);
    CRenderEngine_AppendTransformedVertex2D(right_x, bottom_y, u_right, v_bottom);
    CRenderEngine_DrawDynamicTriangleStrip(K22_2D_QUAD_VERTEX_COUNT, K22_2D_QUAD_VERTEX_BYTES);
}

/* Sets stage 0 texture ops, alpha/additive blend states, and returns packed entity vertex alpha. */
u32 CRenderEngine_SetupEntityBlendStatesAndAlpha(void)
{
    const K22ShaderEntity *current_entity = (const K22ShaderEntity *)(uintptr_t)g_bsp_state_43;
    u32 render_flags = current_entity->render_flags;
    s32 alpha_level;

    if (g_ren_state_208 != K22_D3DTA_TEXTURE) {
        g_ren_state_208 = K22_D3DTA_TEXTURE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    }
    if (g_ren_state_209 != K22_D3DTA_TEXTURE) {
        g_ren_state_209 = K22_D3DTA_TEXTURE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);
    }

    if ((render_flags & K22_ENT_FLAG_PASSABLE_ALPHA) != 0U) {
        CRenderEngine_SetTextureFilteringState(
            0, K22_D3DTOP_MODULATE4X, K22_D3DTOP_MODULATE2X);
        CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(render_flags & K22_ENT_FLAG_BRIGHT));
        alpha_level = (s32)current_entity->alpha_byte * 2;
    } else if ((render_flags & K22_ENT_FLAG_TRANSPARENT_MASK) == 0U) {
        if ((s32)g_ren_state_550 < K22_ALPHA_OPAQUE_BYTE) {
            CRenderEngine_SetTextureFilteringState(
                0, K22_D3DTOP_MODULATE4X, K22_D3DTOP_MODULATE2X);
            set_mesh_alpha_blend_and_zwrite(K22_BLEND_STATE_ALPHA, K22_ZSTATE_WRITE, 1U);
            return g_ren_state_550 << K22_ENT_ALPHA_SHIFT;
        }
        CRenderEngine_SetTextureFilteringState(
            0, K22_D3DTOP_MODULATE4X, K22_D3DTOP_SELECTARG1);
        set_mesh_alpha_blend_and_zwrite(K22_BLEND_STATE_OPAQUE, K22_ZSTATE_WRITE, 1U);
        return K22_ENT_OPAQUE_ALPHA_DWORD;
    } else {
        CRenderEngine_SetTextureFilteringState(
            0, K22_D3DTOP_MODULATE4X, K22_D3DTOP_MODULATE2X);
        CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(render_flags & K22_ENT_FLAG_BRIGHT));
        alpha_level = (s32)current_entity->alpha_byte;
    }

    if ((s32)g_ren_state_550 < alpha_level) {
        alpha_level = (s32)g_ren_state_550;
    }
    return (u32)alpha_level << K22_ENT_ALPHA_SHIFT;
}

/* Allocates/uploads a managed D3D9 texture descriptor and adds its memory footprint to engine stats. */
void CRenderEngine_AllocManagedTextureAndTrackBytes(
    void **d3dtex_out,
    const void *pixels,
    s32 width,
    s32 height,
    s32 bpp_bits,
    s32 pitch_width,
    u32 flags)
{
    MaterialsShadersCoreK22D3dTexDesc *tex_desc;
    u32 alloc_flags = 0U;
    s32 total_bytes;
    s32 effective_pitch;
    s32 effective_bpp;
    const void *palette_ptr;
    s32 tex_bytes;

    if (pixels == NULL || g_bsp_state_2 == 0U) {
        *d3dtex_out = CRenderEngine_CreateTextureDescriptor(
            NULL, NULL, 0, 0, 0, 0, 0U, NULL);
        return;
    }

    if ((flags & K22_TEX_ALLOC_RENDERTARGET_REQ) != 0U) {
        alloc_flags = K22_TEX_DESC_FLAG_CLAMP;
    }
    if ((flags & K22_TEX_ALLOC_AUTOMIP_FLAG) != 0U && *g_ack_d3d_mipmapping > 0) {
        alloc_flags |= (flags & K22_TEX_ALLOC_MIP_COUNT_MASK) | K22_TEX_DESC_FLAG_AUTOMIP;
    }
    alloc_flags |= flags & K22_TEX_DESC_FLAG_KEEP_MASK;

    total_bytes = g_stat_skin_tex_bytes + g_stat_bmap_tex_bytes +
        g_stat_shadow_tex_bytes + g_stat_surface_tex_bytes;
    effective_pitch = (pitch_width != 0) ? pitch_width : width;

    if (bpp_bits == 0) {
        effective_bpp = 8;
        palette_ptr = (const void *)&g_bsp_state_97;
    } else {
        effective_bpp = bpp_bits;
        palette_ptr = (const void *)(uintptr_t)g_bsp_state_100;
    }

    tex_desc = CRenderEngine_CreateTextureDescriptor(
        pixels,
        palette_ptr,
        width,
        height,
        effective_bpp,
        effective_pitch,
        alloc_flags,
        (MaterialsShadersCoreK22D3dTexDesc *)*d3dtex_out);
    *d3dtex_out = tex_desc;

    if (tex_desc == NULL || tex_desc->d3d_tex == NULL) {
        const s32 *tex_free_var = (const s32 *)(uintptr_t)g_ren_state_64;
        s32 total_kb = total_bytes / 1024;

        Acknex_DiagImpl(
            "\nTexalloc failed at %ix%i flags %x.%x total %d res %d",
            width,
            height,
            flags,
            alloc_flags,
            total_kb,
            *tex_free_var >> 10);
        Acknex_ErrorDispatch_Error(K22_TEX_ERR_ALLOC_FAILED, NULL, total_kb);
    }

    tex_bytes = compute_tex_footprint_bytes(tex_desc, flags);
    if ((flags & K22_TEX_ALLOC_BMAP_FLAG) != 0U) {
        g_stat_bmap_tex_bytes += tex_bytes;
    } else if ((flags & K22_TEX_ALLOC_RENDERTARGET_REQ) != 0U) {
        g_stat_surface_tex_bytes += tex_bytes;
    } else if ((flags & K22_TEX_ALLOC_SHADOW_FLAG) != 0U) {
        g_stat_shadow_tex_bytes += tex_bytes;
    } else {
        g_stat_skin_tex_bytes += tex_bytes;
    }
}

/* Releases a texture descriptor's D3D texture interface and unlinks its owning list node. */
void CRenderEngine_ReleaseD3DTexture(MaterialsShadersCoreK22D3dTexDesc *tex_desc)
{
    K22D3dTexListNode *node = (K22D3dTexListNode *)((AcknexTypesC_LINK *)tex_desc - 1);

    release_tex_node_d3d_interface(node);
    Acknex_RemoveTextureDescriptor(node, (void **)(void *)&g_ren_state_71);
}

/* Renders the cached default fullscreen texture across the entire viewport in UI/post-frame pass. */
void CRenderEngine_RenderFullscreenTexturedQuad(void)
{
    MaterialsShadersCoreK22D3dTexDesc *default_tex = (MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_253;

    if (default_tex == NULL) {
        return;
    }

    CRenderEngine_Setup2DPanelRenderStates();
    if ((s32)g_ren_state_212 != K22_D3DTOP_SELECTARG1) {
        g_ren_state_212 = (u32)K22_D3DTOP_SELECTARG1;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_COLOROP, (u32)K22_D3DTOP_SELECTARG1);
    }
    if ((s32)g_ren_state_214 != K22_D3DTOP_DISABLE) {
        g_ren_state_214 = (u32)K22_D3DTOP_DISABLE;
        g_pD3DDevice->lpVtbl->SetTextureStageState(
            g_pD3DDevice, 0U, K22_D3DTSS_ALPHAOP, (u32)K22_D3DTOP_DISABLE);
    }
    if (g_ren_state_203 != K22_BLEND_STATE_OPAQUE) {
        g_ren_state_203 = K22_BLEND_STATE_OPAQUE;
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_ALPHABLENDENABLE, 0U);
    }
    if (g_ren_state_204 != K22_ZSTATE_NONE) {
        g_ren_state_204 = K22_ZSTATE_NONE;
        g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_ZENABLE, 0U);
        g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_ZWRITEENABLE, 0U);
    }
    if (g_ren_state_205 != 0U) {
        g_ren_state_205 = 0U;
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_ALPHATESTENABLE, 0U);
    }

    g_ren_state_174 = 0xFFFFFFFFU;
    CRenderEngine_Draw2DTexturedScreenQuad(
        default_tex, 0, 0, g_screen_width_px, g_screen_height_px, 0, 0, 0, 0);
}

/* Sets lighting, fog, blend/Z, material, sampler filter, alpha test, and stage 0 texture for hardware meshes. */
void K22_FASTCALL CRenderEngine_SetupHardwareMeshMaterialStates(AcknexTypesBMAP *bmap, u32 entity_flags)
{
    const K22ShaderEntity *current_entity = (const K22ShaderEntity *)(uintptr_t)g_bsp_state_43;
    K22ShaderMaterial *material;
    u32 ambient_color;
    f32 alpha_f;
    s32 alpha_test;

    if ((entity_flags & K22_ENT_FLAG_LIGHT_SPEC_BIT) != 0U) {
        ambient_color = CRenderEngine_PackGammaRgbColor(
            (s32)g_ren_state_108, (s32)g_ren_state_105, (s32)g_ren_state_115, 1);
        if ((s32)g_ren_state_207 != -1) {
            g_ren_state_207 = 0xFFFFFFFFU;
            g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_FOGENABLE, 0U);
        }
    } else {
        s32 effective_ambient;

        CRenderEngine_AccumulateDynamicPointLightsAtPos(NULL, 0U);
        effective_ambient = CRenderEngine_GetEffectiveAmbientLight();
        ambient_color = CRenderEngine_ComputeVertexLightingColor(effective_ambient, 1);
        if ((current_entity->render_flags & K22_ENT_FLAG_NOFOG) != 0U) {
            if ((s32)g_ren_state_207 != -1) {
                g_ren_state_207 = 0xFFFFFFFFU;
                g_pD3DDevice->lpVtbl->SetRenderState(g_pD3DDevice, K22_D3DRS_FOGENABLE, 0U);
            }
        } else {
            CRenderEngine_SetTextureFilterMode((s32)current_entity->fog_color_index);
            CRenderEngine_SetFogEnableState((s32)g_ren_state_110);
        }
    }

    if ((entity_flags & K22_ENT_FLAG_PASSABLE_ALPHA) != 0U) {
        CRenderEngine_SetTextureFilteringState(
            0, K22_D3DTOP_MODULATE4X, K22_D3DTOP_MODULATE2X);
        CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(entity_flags & K22_ENT_FLAG_BRIGHT));
        if ((entity_flags & K22_ENT_FLAG_TRANSLUCENT) != 0U) {
            s32 clamped_alpha = (s32)g_ren_state_550;
            if ((s32)current_entity->alpha_byte <= clamped_alpha) {
                clamped_alpha = (s32)current_entity->alpha_byte;
            }
            alpha_f = (f32)clamped_alpha * K22_COLOR_INV_255_F;
        } else {
            alpha_f = (f32)(s32)g_ren_state_550 * K22_COLOR_INV_255_F;
        }
    } else if ((entity_flags & K22_ENT_FLAG_TRANSLUCENT) != 0U) {
        s32 clamped_alpha = (s32)g_ren_state_550;

        CRenderEngine_SetTextureFilteringState(
            0, K22_D3DTOP_MODULATE4X, K22_D3DTOP_MODULATE2X);
        CRenderEngine_SetAlphaOrAdditiveBlendState((s32)(entity_flags & K22_ENT_FLAG_BRIGHT));
        if ((s32)current_entity->alpha_byte <= clamped_alpha) {
            clamped_alpha = (s32)current_entity->alpha_byte;
        }
        alpha_f = (f32)clamped_alpha * K22_COLOR_INV_255_F;
    } else if ((s32)g_ren_state_550 < K22_ALPHA_OPAQUE_BYTE) {
        CRenderEngine_SetTextureFilteringState(
            0, K22_D3DTOP_MODULATE4X, K22_D3DTOP_MODULATE2X);
        set_mesh_alpha_blend_and_zwrite(K22_BLEND_STATE_ALPHA, K22_ZSTATE_WRITE, 1U);
        alpha_f = (f32)(s32)g_ren_state_550 * K22_COLOR_INV_255_F;
    } else {
        CRenderEngine_SetTextureFilteringState(
            0, K22_D3DTOP_MODULATE4X, K22_D3DTOP_SELECTARG1);
        set_mesh_alpha_blend_and_zwrite(K22_BLEND_STATE_OPAQUE, K22_ZSTATE_WRITE, 1U);
        alpha_f = 1.0f;
    }

    if (ambient_color != g_ren_state_216) {
        g_ren_state_216 = ambient_color;
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_AMBIENT, ambient_color);
    }

    material = (K22ShaderMaterial *)current_entity->base.material;
    if (material == NULL) {
        material = (K22ShaderMaterial *)(uintptr_t)g_ren_state_33;
    }
    g_ren_state_31 = (u32)(uintptr_t)material;
    g_pActiveEffect = material->d3dx_effect;
    g_ren_state_217 = (u32)(uintptr_t)&material->d3d_material;
    material->d3d_material.diffuse.a = alpha_f;

    g_pD3DDevice->lpVtbl->SetMaterial(g_pD3DDevice, &material->d3d_material);
    CRenderEngine_UpdateActiveD3DLight(material->base.sun_albedo, (s32)current_entity->ambient_s16);
    CRenderEngine_ApplySamplerFilterState((~(entity_flags >> 16)) & 1U);

    if ((entity_flags & K22_ENT_FLAG_OVERLAY) != 0U &&
        ((u32)bmap->flags & K22_BMAP_FLAG_ALPHA_CHANNEL) == 0U) {
        alpha_test = 1;
    } else {
        alpha_test = 0;
    }
    if ((u32)alpha_test != g_ren_state_205) {
        g_ren_state_205 = (u32)alpha_test;
        g_pD3DDevice->lpVtbl->SetRenderState(
            g_pD3DDevice, K22_D3DRS_ALPHATESTENABLE, (u32)alpha_test);
    }

    if (bmap != NULL) {
        s32 preload_mode = ((entity_flags & K22_ENT_FLAG_PASSABLE_ALPHA) != 0U)
            ? K22_PRELOAD_MODE_ALPHA
            : (((entity_flags & K22_ENT_FLAG_OVERLAY) != 0U) ? K22_PRELOAD_MODE_COLORKEY : 0);
        const MaterialsShadersCoreK22D3dTexDesc *tex_desc = (const MaterialsShadersCoreK22D3dTexDesc *)Acknex_BmapDispatch_BmapPreload(
            bmap, preload_mode);

        g_ren_state_160 = (u32)(uintptr_t)tex_desc;
        if (g_ren_state_251 != g_ren_state_160) {
            g_ren_state_251 = g_ren_state_160;
            g_ren_state_68 = (u32)g_pD3DDevice->lpVtbl->SetTexture(
                g_pD3DDevice, 0U, tex_desc->d3d_tex);
        }
    }
}

/* Validates/selects the D3DX effect technique and binds skin textures, matrices, and shader vectors. */
s32 CRenderEngine_BindD3DXEffectSkinsAndConstants(
    MaterialsShadersCoreK22D3dTexDesc *ent_skin1,
    MaterialsShadersCoreK22D3dTexDesc *ent_skin2)
{
    K22ShaderMaterial *material = (K22ShaderMaterial *)(uintptr_t)g_ren_state_31;
    const K22ShaderEntity *current_entity = (const K22ShaderEntity *)(uintptr_t)g_bsp_state_43;
    const K22D3DMaterial9 *d3d_mat;
    u32 param_flags;
    s32 status_hr;

    g_ren_state_218 = 0U;
    status_hr = g_pActiveEffect->lpVtbl->FindNextValidTechnique(
        g_pActiveEffect, NULL, (const char **)(void *)&g_ren_state_219);
    g_ren_state_68 = (u32)status_hr;
    if (status_hr < 0) {
        CRenderEngine_ReleaseEntitySkinResources(material);
        return status_hr;
    }

    g_ren_state_68 = (u32)g_pActiveEffect->lpVtbl->SetTechnique(
        g_pActiveEffect, (const char *)(uintptr_t)g_ren_state_219);

    if (((u32)material->base.flags & K22_MTL_FLAG_ENABLE_RENDER) != 0U &&
        material->base.event != NULL &&
        *g_ack_debug_mode <= 0) {
        g_bsp_state_4 = g_bsp_state_43;
        if (CCScriptVM_ExecuteFunction((u32)(uintptr_t)material->base.event) ==
            K22_MTL_SHADER_EVENT_RET_ABORT) {
            return 1;
        }
    }

    bind_material_skin_slot(material->base.skin[0], "mtlSkin1", &g_ren_state_26);
    bind_material_skin_slot(material->base.skin[1], "mtlSkin2", &g_ren_state_27);
    bind_material_skin_slot(material->base.skin[2], "mtlSkin3", &g_ren_state_28);
    bind_material_skin_slot(material->base.skin[3], "mtlSkin4", &g_ren_state_29);

    if (ent_skin1 != NULL) {
        g_ren_state_68 = (u32)g_pActiveEffect->lpVtbl->SetTexture(
            g_pActiveEffect, "entSkin1", ent_skin1->d3d_tex);
        if (ent_skin2 != NULL) {
            g_ren_state_68 = (u32)g_pActiveEffect->lpVtbl->SetTexture(
                g_pActiveEffect, "entSkin2", ent_skin2->d3d_tex);
        }
    } else {
        bind_entity_skin_slot(g_ren_state_26, "entSkin1");
        bind_entity_skin_slot(g_ren_state_27, "entSkin2");
        bind_entity_skin_slot(g_ren_state_28, "entSkin3");
        bind_entity_skin_slot(g_ren_state_29, "entSkin4");
    }

    param_flags = (u32)material->base.unused;
    if ((param_flags & K22_MTL_PARAM_MTL_SKILLS) != 0U) {
        g_pActiveEffect->lpVtbl->SetInt(g_pActiveEffect, "mtlSkill1", material->base.skill[0]);
        g_pActiveEffect->lpVtbl->SetInt(g_pActiveEffect, "mtlSkill2", material->base.skill[1]);
        g_pActiveEffect->lpVtbl->SetInt(g_pActiveEffect, "mtlSkill3", material->base.skill[2]);
        g_pActiveEffect->lpVtbl->SetInt(g_pActiveEffect, "mtlSkill4", material->base.skill[3]);
        g_pActiveEffect->lpVtbl->SetInt(g_pActiveEffect, "mtlSkill5", material->base.skill[4]);
        g_pActiveEffect->lpVtbl->SetInt(g_pActiveEffect, "mtlSkill6", material->base.skill[5]);
        g_pActiveEffect->lpVtbl->SetInt(g_pActiveEffect, "mtlSkill7", material->base.skill[6]);
        g_pActiveEffect->lpVtbl->SetInt(g_pActiveEffect, "mtlSkill8", material->base.skill[7]);
    }
    if ((param_flags & K22_MTL_PARAM_VEC_SKILLS) != 0U) {
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecSkill1", &material->base.skill[0]);
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecSkill5", &material->base.skill[4]);
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecSkill9", &material->base.skill[8]);
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecSkill13", &material->base.skill[12]);
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecSkill17", &material->base.skill[16]);
    }
    if ((param_flags & K22_MTL_PARAM_ENT_SKILLS) != 0U) {
        g_pActiveEffect->lpVtbl->SetInt(
            g_pActiveEffect, "entSkill41", current_entity->base.skill[40]);
        g_pActiveEffect->lpVtbl->SetInt(
            g_pActiveEffect, "entSkill42", current_entity->base.skill[41]);
        g_pActiveEffect->lpVtbl->SetInt(
            g_pActiveEffect, "entSkill43", current_entity->base.skill[42]);
        g_pActiveEffect->lpVtbl->SetInt(
            g_pActiveEffect, "entSkill44", current_entity->base.skill[43]);
        g_pActiveEffect->lpVtbl->SetVector(
            g_pActiveEffect, "vecSkill41", &current_entity->base.skill[40]);
    }
    if ((param_flags & K22_MTL_PARAM_MAT_WORLD_VIEW_PROJ) != 0U) {
        g_pActiveEffect->lpVtbl->SetMatrix(g_pActiveEffect, "matWorld", &g_bsp_state_46);
        g_pActiveEffect->lpVtbl->SetMatrix(g_pActiveEffect, "matView", &g_ren_state_522);
        g_pActiveEffect->lpVtbl->SetMatrix(g_pActiveEffect, "matProj", &g_bsp_state_44);
    }
    if ((param_flags & K22_MTL_PARAM_VIEW_INV) != 0U) {
        g_pActiveEffect->lpVtbl->SetMatrix(g_pActiveEffect, "matViewInv", &g_scr_state_183);
    }
    if ((param_flags & K22_MTL_PARAM_WORLD_INV) != 0U) {
        mw_proc_0047d82f(
            (f32 *)(void *)&g_ren_state_506,
            NULL,
            (const f32 *)(const void *)&g_bsp_state_46);
        g_pActiveEffect->lpVtbl->SetMatrix(g_pActiveEffect, "matWorldInv", &g_ren_state_506);
    }
    if ((param_flags & K22_MTL_PARAM_MAT_MTL) != 0U) {
        g_pActiveEffect->lpVtbl->SetMatrix(g_pActiveEffect, "matMtl", material->base.matrix);
    }
    if ((param_flags & K22_MTL_PARAM_WORLD_VIEW_MASK) != 0U) {
        K22Mat4x4 mat_world_view;

        mw_proc_0047d309(
            &mat_world_view.m[0][0],
            (const f32 *)(const void *)&g_bsp_state_46,
            (const f32 *)(const void *)&g_ren_state_522);
        g_pActiveEffect->lpVtbl->SetMatrix(g_pActiveEffect, "matWorldView", &mat_world_view);
        if ((param_flags & K22_MTL_PARAM_WORLD_VIEW_PROJ) != 0U) {
            K22Mat4x4 mat_world_view_proj;

            mw_proc_0047d309(
                &mat_world_view_proj.m[0][0],
                &mat_world_view.m[0][0],
                (const f32 *)(const void *)&g_bsp_state_44);
            g_pActiveEffect->lpVtbl->SetMatrix(
                g_pActiveEffect, "matWorldViewProj", &mat_world_view_proj);
        }
    }

    d3d_mat = (const K22D3DMaterial9 *)(uintptr_t)g_ren_state_217;
    g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecAmbient", &d3d_mat->ambient);
    g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecDiffuse", &d3d_mat->diffuse);
    g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecEmissive", &d3d_mat->emissive);
    g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecSpecular", &d3d_mat->specular);

    if ((param_flags & K22_MTL_PARAM_VEC_TIME) != 0U) {
        f32 *vec_time = (f32 *)(void *)&g_ren_state_271;

        g_ren_state_275 |= K22_MTL_CACHE_TIME_BIT;
        vec_time[0] = (f32)g_ack_time[0] / ACKNEX_FIXED_SCALE_F;
        vec_time[1] = (f32)g_ack_time[1];
        vec_time[2] = (f32)g_ack_time[2];
        vec_time[3] = (f32)(*g_ack_total_ticks) / ACKNEX_FIXED_SCALE_F;
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecTime", vec_time);
    }
    if ((param_flags & K22_MTL_PARAM_VEC_CYCLE) != 0U) {
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecCycle", &material->vec_cycle);
    }
    if ((param_flags & K22_MTL_PARAM_VEC_FOG) != 0U) {
        f32 fog_start = *(const f32 *)(const void *)&g_ren_state_220;
        f32 fog_end = *(const f32 *)(const void *)&g_ren_state_221;
        f32 *vec_fog = (f32 *)(void *)&g_ren_state_267;

        g_ren_state_275 |= K22_MTL_CACHE_FOG_BIT;
        vec_fog[0] = fog_start;
        vec_fog[1] = fog_end;
        vec_fog[2] = 1.0f / (fog_end - fog_start);
        vec_fog[3] = 1.0f;
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecFog", vec_fog);
    }
    if ((param_flags & K22_MTL_PARAM_VEC_LIGHT) != 0U) {
        u32 ambient_argb = g_ren_state_216;
        f32 *vec_light = (f32 *)(void *)&g_ren_state_263;

        vec_light[0] = (f32)((ambient_argb >> 16) & K22_ALPHA_MASK_BYTE) * K22_COLOR_INV_255_F;
        vec_light[1] = (f32)((ambient_argb >> 8) & K22_ALPHA_MASK_BYTE) * K22_COLOR_INV_255_F;
        vec_light[2] = (f32)(ambient_argb & K22_ALPHA_MASK_BYTE) * K22_COLOR_INV_255_F;
        vec_light[3] = (f32)(ambient_argb >> K22_ALPHA_SHIFT) * K22_COLOR_INV_255_F;
        g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecLight", vec_light);
    }

    g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecSunDir", &g_ren_state_125);
    g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecViewPort", &g_ren_state_612);
    g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecViewPos", &g_ren_state_606);
    g_pActiveEffect->lpVtbl->SetVector(g_pActiveEffect, "vecViewDir", &g_ren_state_609);

    if (material->vec_light_color_handle != NULL || material->vec_light_pos_handle != NULL) {
        K22Vec4f *light_colors = (K22Vec4f *)(void *)&g_ren_state_259;
        K22Vec4f *light_positions = (K22Vec4f *)(void *)&g_ren_state_255;
        u32 light_idx;

        if ((g_ren_state_275 & K22_MTL_CACHE_LIGHT_COLOR_BIT) == 0U) {
            g_ren_state_275 |= K22_MTL_CACHE_LIGHT_COLOR_BIT;
            CRenderEngine_InvokeCallbackNTimes(
                light_colors,
                (u32)sizeof(K22Vec4f),
                (s32)K22_DYNAMIC_LIGHT_COUNT,
                init_vec4_array_elem_noop);
        }
        if ((g_ren_state_275 & K22_MTL_CACHE_LIGHT_POS_BIT) == 0U) {
            g_ren_state_275 |= K22_MTL_CACHE_LIGHT_POS_BIT;
            CRenderEngine_InvokeCallbackNTimes(
                light_positions,
                (u32)sizeof(K22Vec4f),
                (s32)K22_DYNAMIC_LIGHT_COUNT,
                init_vec4_array_elem_noop);
        }

        for (light_idx = 0U; light_idx < K22_DYNAMIC_LIGHT_COUNT; light_idx += 1U) {
            light_colors[light_idx] = *CRenderEngine_GetDynamicLightColor((s32)light_idx);
            light_positions[light_idx] = *CRenderEngine_GetSkinTexturePtr((s32)light_idx);
        }

        g_pActiveEffect->lpVtbl->SetVectorArray(
            g_pActiveEffect,
            material->vec_light_color_handle,
            light_colors,
            K22_DYNAMIC_LIGHT_COUNT);
        g_pActiveEffect->lpVtbl->SetVectorArray(
            g_pActiveEffect,
            material->vec_light_pos_handle,
            light_positions,
            K22_DYNAMIC_LIGHT_COUNT);
    }

    return 0;
}

/* Unbinds device texture stages and releases either one texture descriptor or all unreferenced textures. */
void CRenderEngine_PurgeDeviceTextures(u32 texture_handle)
{
    g_pD3DDevice = (K22IDirect3DDevice9 *)(uintptr_t)g_ren_state_34;
    if (g_pD3DDevice == NULL) {
        return;
    }

    g_pD3DDevice->lpVtbl->SetTexture(g_pD3DDevice, 0U, NULL);
    g_pD3DDevice->lpVtbl->SetTexture(g_pD3DDevice, 1U, NULL);
    g_ren_state_252 = 0U;
    g_ren_state_251 = 0U;

    if (texture_handle != 0U) {
        MaterialsShadersCoreK22D3dTexDesc *tex_desc = (MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)texture_handle;
        u32 tex_flags = tex_desc->flags;
        s32 tex_bytes = compute_tex_footprint_bytes(tex_desc, tex_flags);

        if ((tex_flags & K22_TEX_ALLOC_BMAP_FLAG) != 0U) {
            g_stat_bmap_tex_bytes -= tex_bytes;
        } else if ((tex_flags & K22_TEX_ALLOC_RENDERTARGET_REQ) != 0U) {
            g_stat_surface_tex_bytes -= tex_bytes;
        } else if ((tex_flags & K22_TEX_ALLOC_SHADOW_FLAG) != 0U) {
            g_stat_shadow_tex_bytes -= tex_bytes;
        } else {
            g_stat_skin_tex_bytes -= tex_bytes;
        }
        CRenderEngine_ReleaseD3DTexture(tex_desc);
        return;
    }

    CRenderEngine_PurgeUnreferencedTextures();
    g_stat_skin_tex_bytes = 0;
    g_stat_shadow_tex_bytes = 0;
    g_stat_surface_tex_bytes = 0;
}

/* Lazily creates and returns the shared default/fallback D3D9 texture used for 2D overlay passes. */
K22IDirect3DTexture9 *CRenderEngine_GetOrCreateDefaultTexture(s32 width, s32 height, s32 bpp)
{
    MaterialsShadersCoreK22D3dTexDesc *default_tex;

    if (g_bsp_state_2 == 0U) {
        return NULL;
    }

    default_tex = (MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_253;
    if (default_tex == NULL) {
        default_tex = CRenderEngine_CreateTextureDescriptor(
            NULL, NULL, width, height, bpp, 0, 0U, NULL);
        g_ren_state_253 = (u32)(uintptr_t)default_tex;
        CAcknexApp_CreateAndLoadD3DTexture2D(default_tex, 0);
    }

    return default_tex->d3d_tex;
}

/* Ensures a bitmap's D3D9 texture is uploaded and updates A4R4G4B4 mip alpha nibbles from luminance. */
MaterialsShadersCoreK22D3dTexDesc *CRenderEngine_EnsureBmapD3DTextureAndAlpha(MaterialsShadersCoreK22D3dTexDesc *tex_desc, s32 alpha_mode)
{
    K22D3dTexDescExt *desc_ext = (K22D3dTexDescExt *)tex_desc;
    s32 level;
    s32 abs_mode;

    desc_ext->alpha_mode = alpha_mode;
    if (alpha_mode == 1) {
        if ((desc_ext->base.flags & K22_TEX_DESC_FLAG_COLORKEY) == 0U) {
            desc_ext->base.flags |= K22_TEX_DESC_FLAG_COLORKEY;
            CAcknexApp_CreateAndLoadD3DTexture2D(&desc_ext->base, 0);
        }
        desc_ext->base.flags |= K22_TEX_DESC_FLAG_UPLOADED;
        return &desc_ext->base;
    }

    if ((desc_ext->base.flags & K22_TEX_DESC_FLAG_ALPHA) == 0U) {
        desc_ext->base.flags |= K22_TEX_DESC_FLAG_ALPHA;
        CAcknexApp_CreateAndLoadD3DTexture2D(&desc_ext->base, 0);
    }

    abs_mode = alpha_mode;
    for (level = 0; level < desc_ext->base.mip_levels; level += 1) {
        K22D3DSurfaceDesc surface_desc;
        K22D3DLockedRect locked_rect;
        s32 invert_limit;
        f32 lum_scale;
        s32 status_hr;

        desc_ext->base.d3d_tex->lpVtbl->GetLevelDesc(
            desc_ext->base.d3d_tex, (u32)level, &surface_desc);
        if (surface_desc.format != K22_D3DFMT_A4R4G4B4) {
            continue;
        }

        invert_limit = 0;
        if (abs_mode < 0) {
            abs_mode = -abs_mode;
            invert_limit = (abs_mode <= K22_ALPHA_4444_MAX_NIBBLE)
                ? abs_mode
                : K22_ALPHA_4444_MAX_NIBBLE;
        }
        lum_scale = (f32)abs_mode / K22_ALPHA_4444_SCALE_DIV_F;

        status_hr = desc_ext->base.d3d_tex->lpVtbl->LockRect(
            desc_ext->base.d3d_tex, (u32)level, &locked_rect, NULL, 0U);
        g_ren_state_68 = (u32)status_hr;
        if (status_hr == 0) {
            u32 row;

            for (row = 0U; row < surface_desc.height; row += 1U) {
                u16 *pixel_row = (u16 *)(void *)((u8 *)locked_rect.bits + row * (u32)locked_rect.pitch);
                u32 col;

                for (col = 0U; col < surface_desc.width; col += 1U) {
                    u16 pixel = pixel_row[col];
                    s32 rgb_sum = (((s32)pixel >> 8) & K22_NIBBLE_MASK) +
                        (((s32)pixel >> 4) & K22_NIBBLE_MASK) +
                        ((s32)pixel & K22_NIBBLE_MASK);
                    s32 alpha_nibble = (s32)((f32)rgb_sum * lum_scale);

                    if (alpha_nibble > K22_ALPHA_4444_MAX_NIBBLE) {
                        alpha_nibble = K22_ALPHA_4444_MAX_NIBBLE;
                    }
                    if (invert_limit != 0) {
                        alpha_nibble = invert_limit - alpha_nibble;
                    }
                    pixel_row[col] = (u16)(((u32)pixel & K22_ALPHA_4444_RGB_MASK) |
                        ((u32)alpha_nibble << K22_ALPHA_4444_SHIFT));
                }
            }

            desc_ext->base.d3d_tex->lpVtbl->UnlockRect(desc_ext->base.d3d_tex, (u32)level);
        }
    }

    desc_ext->base.flags |= K22_TEX_DESC_FLAG_UPLOADED;
    return &desc_ext->base;
}

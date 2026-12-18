/* WMB lightmap atlas rectangle packing and level texture mipmap D3D upload helpers. */

#include "entity/entity_lifecycle_ops.h"

/* Packs a width-by-height lightmap block into the 256x256 skyline atlas pages and returns the page index. */
s32 CWorldEntityMgr_AllocateLightmapRect(s32 width, s32 height, s32 *out_x, s32 *out_y)
{
    s32 *skyline = (s32 *)&g_ent_state_112;
    s32 page_idx = 0;
    s32 page_base = 0;

    for (;;) {
        s32 best_y = K22_LMAP_ATLAS_SIZE;
        s32 max_col = K22_LMAP_ATLAS_SIZE - width;
        s32 col;
        s32 span_idx;

        for (col = 0; col < max_col; col += 1) {
            s32 best_in_span = 0;

            for (span_idx = 0; span_idx < width; span_idx += 1) {
                s32 row_height = skyline[page_base + col + span_idx];

                if (row_height >= best_y) {
                    break;
                }
                if (row_height > best_in_span) {
                    best_in_span = row_height;
                }
            }

            if (span_idx == width) {
                *out_x = col;
                *out_y = best_in_span;
                best_y = best_in_span;
            }
        }

        if (best_y + height <= K22_LMAP_ATLAS_SIZE) {
            s32 row_offset = page_idx * K22_LMAP_ATLAS_SIZE;

            for (span_idx = 0; span_idx < width; span_idx += 1) {
                skyline[*out_x + row_offset + span_idx] = best_y + height;
            }
            return page_idx;
        }

        page_base += K22_LMAP_ATLAS_SIZE;
        page_idx += 1;
        if (page_base >= K22_LMAP_SKYLINE_CELLS) {
            Acknex_ErrorDispatch_Error(K22_ERR_LIGHTMAP_OR_TEX_ALLOC, "lightmap", 0);
            return 0;
        }
    }
}

/* Uploads D3D9 mipmap levels for a WMB level texture and fills any skipped higher-res slots. */
void CWorldEntityMgr_CreateTextureMipmaps(K22WmbMipTexture *tex)
{
    const var *tex_max_var = (const var *)(uintptr_t)g_ent_state_24;
    const var *mipmapping_var = (const var *)(uintptr_t)g_ack_d3d_mipmapping;
    const var *transform_var = (const var *)(uintptr_t)g_ack_d3d_transform;
    const u8 *tex_bytes = (const u8 *)tex;
    s32 max_tex_dim = (*tex_max_var) >> ACK_FIXED_SHIFT;
    s32 max_dim;
    s32 mip_idx;

    tex->mip_start = 0;
    max_dim = tex->height;
    if (tex->width > tex->height) {
        max_dim = tex->width;
    }

    if (max_dim > max_tex_dim) {
        s32 skip_levels = 0;

        do {
            max_dim >>= 1;
            skip_levels += 1;
        } while (max_dim > max_tex_dim);
        tex->mip_start = skip_levels;
    }

    for (mip_idx = tex->mip_start; mip_idx < K22_WMB_MIP_LEVEL_COUNT; mip_idx += 1) {
        u32 tex_flags = K22_WMB_MIP_BASE_FLAGS - (u32)tex->mip_start;
        u8 shift_amt = (u8)((u32)mip_idx & K22_WMB_TEX_SHIFT_MASK);
        const u8 *mip_pixels = tex_bytes + tex->mip_offsets[mip_idx];

        if (*mipmapping_var > 0) {
            tex_flags |= K22_WMB_MIP_ENABLE_FLAG;
        }
        if ((tex->flags & K22_WMB_TEX_ALPHA_FLAG) != 0U) {
            tex_flags |= K22_WMB_MIP_ALPHA_FLAG;
        }

        CRenderEngine_AllocManagedTextureAndTrackBytes(
            &tex->mip_d3dtex[mip_idx],
            mip_pixels,
            tex->width >> shift_amt,
            tex->height >> shift_amt,
            tex->bytespp << 3,
            0,
            tex_flags);

        if (tex->mip_d3dtex[mip_idx] == NULL) {
            Acknex_ErrorDispatch_Error(K22_ERR_LIGHTMAP_OR_TEX_ALLOC, tex->name, 0);
        }
        if (*transform_var != 0 || *mipmapping_var > ACK_FIXED_SCALE) {
            break;
        }
    }

    for (mip_idx = 0; mip_idx < tex->mip_start; mip_idx += 1) {
        tex->mip_d3dtex[mip_idx] = tex->mip_d3dtex[tex->mip_start];
    }
}

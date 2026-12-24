/* File-load thunk, built-in system font/sprite setup, entity/bitmap preloading, and WMB lump loaders. */

#include "vfs/acknex_save_io_helpers.h"

/* Loads filename into a newly allocated buffer with error reporting enabled. */
u8 *Acknex_Thunk_FileLoadImpl(const char *filename, u32 *out_size)
{
    return Acknex_FileLoadImpl(filename, out_size, NULL, 1);
}

/* Initializes the built-in _a4font bitmap font and _a4spr sprite from the embedded PCX data. */
void Acknex_LoadSystemFontAndSprite(void)
{
    if (g_system_font_pcx_data != NULL && g_core_state_75 == 0U) {
        if (*g_system_font_pcx_data != 0U) {
            AcknexSaveIoK22Font *sys_font = Acknex_CreateBitmapFontAsset(
                (const char *)g_system_font_pcx_data,
                "_a4font",
                6,
                9
            );
            K22Bmap *sys_sprite = Acknex_BmapCreateImpl(
                (const char *)g_system_font_pcx_data,
                "_a4spr",
                100,
                0x38,
                0x10,
                0x10,
                0
            );
            g_ren_state_39 = (u32)(uintptr_t)sys_font;
            g_core_state_76 = (u32)(uintptr_t)sys_sprite;
        }
        if (g_ren_state_39 != 0U) {
            AcknexSaveIoK22Font *sys_font = (AcknexSaveIoK22Font *)(uintptr_t)g_ren_state_39;
            g_core_state_75 = (u32)(uintptr_t)&sys_font->bmap;
        }
    }
}

/* Uploads uncached D3D textures for a sprite or model entity's asset frames/skins. */
u32 Acknex_EntPreloadImpl(AcknexTypesENTITY *entity)
{
    const K22Entity *ext_entity = (const K22Entity *)entity;
    K22AssetResource *asset;

    if (ext_entity == NULL) {
        return 0U;
    }
    asset = ext_entity->asset;
    if (asset == NULL) {
        return 0U;
    }
    if (g_bsp_state_2 == 0U) {
        return ENT_PRELOAD_OK;
    }

    if ((asset->flags & ASSET_FLAG_SPRITE) != 0U) {
        const K22SpriteData *sprite = (const K22SpriteData *)asset->data;
        s32 frame_idx;

        for (frame_idx = 0; frame_idx < sprite->frame_count; ++frame_idx) {
            K22Bmap *frame_bmap = sprite->frames[frame_idx];
            if (frame_bmap->base.d3dtex == NULL) {
                CAssetLoader_UploadSpriteFrameTextureToD3D(asset, frame_bmap);
            }
        }
    } else if ((asset->flags & ASSET_FLAG_MODEL_MASK) != 0U) {
        const K22ModelData *model = (const K22ModelData *)asset->data;
        const K22Bmap *first_skin = (const K22Bmap *)((const u8 *)model + model->skin_offset);

        if (first_skin->base.d3dtex == NULL) {
            CAssetLoader_UploadModelSkinTexturesToD3D(
                asset,
                ext_entity->internal_flags & ENT_INTERNAL_MIP_FLAG
            );
        }
    }

    return ENT_PRELOAD_OK;
}

/* Parses the WMB polygon surface-index lump and marks referenced surfaces. */
void Acknex_LoadWmbPolyIndexLump(const K22WmbLump *lump)
{
    K22WmbLevel *level = (K22WmbLevel *)(uintptr_t)g_bsp_state_102;
    const u8 *raw_data = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;
    u32 lump_bytes = lump->size;
    u32 index_count;
    K22WmbSurface **surface_ptrs;
    const s16 *indices_16;
    const s32 *indices_32;
    s32 idx;

    if (lump_bytes == 0U) {
        return;
    }

    if ((s32)g_bsp_state_103 < WMB_VERSION_32BIT_LUMPS) {
        if ((lump_bytes & 1U) != 0U) {
            Acknex_ErrorDispatch_Error(
                WMB_ERR_BAD_LUMP_SIZE,
                (const char *)(uintptr_t)g_ren_state_627,
                0
            );
        }
        index_count = lump_bytes >> 1U;
    } else {
        if ((lump_bytes & 3U) != 0U) {
            Acknex_ErrorDispatch_Error(
                WMB_ERR_BAD_LUMP_SIZE,
                (const char *)(uintptr_t)g_ren_state_627,
                0
            );
        }
        index_count = lump_bytes >> 2U;
    }

    surface_ptrs = (K22WmbSurface **)CRenderEngine_AllocLevelMemory(index_count * 4U);
    level->poly_surfaces = surface_ptrs;
    level->poly_index_count = (s32)index_count;

    indices_16 = (const s16 *)raw_data;
    indices_32 = (const s32 *)raw_data;
    for (idx = 0; idx < (s32)index_count; ++idx) {
        s32 surf_index;
        K22WmbSurface *surface;

        if ((s32)g_bsp_state_103 < WMB_VERSION_32BIT_LUMPS) {
            surf_index = (s32)(*indices_16);
            indices_16 += 1;
        } else {
            surf_index = *indices_32;
            indices_32 += 1;
        }

        surface = &level->surfaces[surf_index];
        surface_ptrs[idx] = surface;
        surface->flags |= WMB_SURFACE_POLY_MARK;
    }
}

/* Parses the WMB polygon vertex lump (vertex index and U/V coordinates) into level memory. */
void Acknex_LoadWmbVertexLump(const K22WmbLump *lump)
{
    K22WmbLevel *level = (K22WmbLevel *)(uintptr_t)g_bsp_state_102;
    const u8 *src = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;
    u32 lump_bytes = lump->size;
    u32 vert_count;
    K22WmbPolyVertex *verts;
    u32 remaining;

    if (lump_bytes == 0U) {
        return;
    }

    if ((s32)g_bsp_state_103 < WMB_VERSION_32BIT_LUMPS) {
        if ((lump_bytes & 7U) != 0U) {
            Acknex_ErrorDispatch_Error(
                WMB_ERR_BAD_LUMP_SIZE,
                (const char *)(uintptr_t)g_ren_state_627,
                0
            );
        }
        vert_count = lump_bytes >> 3U;
    } else {
        if ((lump_bytes & WMB_VERTEX_LUMP_ALIGN_MASK) != 0U) {
            Acknex_ErrorDispatch_Error(
                WMB_ERR_BAD_LUMP_SIZE,
                (const char *)(uintptr_t)g_ren_state_627,
                0
            );
        }
        vert_count = lump_bytes >> 4U;
    }

    verts = (K22WmbPolyVertex *)CRenderEngine_AllocLevelMemory(vert_count << 4U);
    level->poly_verts = verts;
    level->poly_vert_count = (s32)vert_count;

    for (remaining = vert_count; remaining != 0U; --remaining) {
        const s32 *src_i32 = (const s32 *)src;
        const s16 *src_i16 = (const s16 *)src;

        verts->vert_index = src_i32[0];
        if ((s32)g_bsp_state_103 < WMB_VERSION_32BIT_LUMPS) {
            verts->u = (s32)src_i16[2];
            verts->v = (s32)src_i16[3];
            src += 8;
        } else {
            verts->u = src_i32[2];
            verts->v = src_i32[3];
            src += 16;
        }
        verts += 1;
    }

    level->poly_verts_dup1 = level->poly_verts;
    level->mesh_vertex_count = level->vertex_count;
    level->poly_verts_dup2 = level->poly_verts;
    level->hull_vertex_count = level->vertex_count;
}

/* Allocates and uploads D3D textures (splitting large bitmaps into up to 8 tiles) for bmap. */
void *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags)
{
    K22Bmap *ext_bmap = (K22Bmap *)bmap;
    void **tex_slots = &ext_bmap->base.d3dtex;
    s32 max_dim;
    s32 full_cols;
    s32 rem_w;
    s32 extra_col;
    s32 full_rows;
    s32 rem_h;
    s32 extra_row;
    s32 total_cols;
    s32 total_rows;
    s32 bits_pp;
    u32 tex_flags;
    s32 preload_mode;
    s32 tile_idx;
    s32 row;
    s32 col;

    if (tex_slots[0] != NULL) {
        K22TexDesc *first_desc = (K22TexDesc *)tex_slots[0];

        if (unused_flags != 0 && (first_desc->flags & TEXDESC_FLAG_UPLOADED) == 0U) {
            for (tile_idx = 0; tile_idx < BMAP_MAX_TEX_TILES; ++tile_idx) {
                if (tex_slots[tile_idx] == NULL) {
                    break;
                }
                CRenderEngine_EnsureBmapD3DTextureAndAlpha(
                    (K22TexDesc *)tex_slots[tile_idx],
                    unused_flags
                );
            }
        }
        return tex_slots[0];
    }

    if (g_bsp_state_2 == 0U) {
        return NULL;
    }

    tex_slots[1] = NULL;
    bits_pp = ext_bmap->base.bytespp << 3;
    max_dim = (s32)g_ren_state_19;
    tex_flags = TEX_ALLOC_BMAP_BASE;

    if (((u32)ext_bmap->base.flags & BMAP_FLAG_DDS) != 0U) {
        tex_flags = TEX_ALLOC_BMAP_DDS;
        full_cols = 0;
        extra_col = 1;
        full_rows = 0;
        extra_row = 1;
        rem_w = 0;
        rem_h = 0;
    } else {
        full_cols = ext_bmap->base.width / max_dim;
        rem_w = ext_bmap->base.width % max_dim;
        extra_col = (rem_w != 0) ? 1 : 0;
        full_rows = ext_bmap->base.height / max_dim;
        rem_h = ext_bmap->base.height % max_dim;
        extra_row = (rem_h != 0) ? 1 : 0;
    }

    if (((u32)ext_bmap->base.flags & BMAP_FLAG_ALPHA) != 0U) {
        tex_flags |= TEX_ALLOC_ALPHA;
        preload_mode = 0;
    } else if (unused_flags == 1) {
        tex_flags |= TEX_ALLOC_RENDERTARGET;
        preload_mode = 0;
    } else {
        preload_mode = unused_flags;
    }

    total_cols = full_cols + extra_col;
    total_rows = full_rows + extra_row;
    tile_idx = 0;

    for (row = 0; row < total_rows; ++row) {
        for (col = 0; col < total_cols; ++col) {
            s32 tile_w;
            s32 tile_h;
            const u8 *tile_pixels;
            K22TexDesc *tile_desc;

            if (tile_idx >= BMAP_MAX_TEX_TILES) {
                Acknex_ErrorDispatch_Error(BMAP_ERR_TOO_MANY_TILES, ext_bmap->base.link.name, 0);
                max_dim = (s32)g_ren_state_19;
            }

            tile_w = (col == full_cols) ? rem_w : max_dim;
            tile_h = (row == full_rows) ? rem_h : max_dim;
            tile_pixels = ext_bmap->base.pixels +
                (((row * ext_bmap->base.width) + col) * max_dim * ext_bmap->base.bytespp);

            CRenderEngine_AllocManagedTextureAndTrackBytes(
                &tex_slots[tile_idx],
                tile_pixels,
                tile_w,
                tile_h,
                bits_pp,
                ext_bmap->base.width,
                tex_flags
            );

            tile_desc = (K22TexDesc *)tex_slots[tile_idx];
            if (preload_mode != 0 && (tile_desc->flags & TEXDESC_FLAG_UPLOADED) == 0U) {
                CRenderEngine_EnsureBmapD3DTextureAndAlpha(tile_desc, preload_mode);
            }
            tile_idx += 1;
        }
    }

    return tex_slots[0];
}

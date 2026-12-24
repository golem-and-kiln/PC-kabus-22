/* WMB2-6 BSP level loading, vertex/plane/edge/face/node/leaf parsing, lightmap pages, and collision hulls. */

#include "vfs/wmb_loader.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static f32 decode_bsp_coord(s16 raw_coord)
{
    s32 scaled;

    if (raw_coord > K22_WMB_BSP_COORD_LARGE) {
        scaled = (s32)raw_coord * 0x400 - K22_WMB_BSP_COORD_LARGE_BIAS;
    } else if (raw_coord < -K22_WMB_BSP_COORD_LARGE) {
        scaled = (s32)raw_coord * 0x400 + K22_WMB_BSP_COORD_LARGE_BIAS;
    } else {
        scaled = (s32)raw_coord;
    }
    return (f32)scaled;
}

static u16 pack_lightmap_rgb565(u32 raw_rgb)
{
    u32 blue5 = (raw_rgb >> 19) & K22_RGB5_MASK;
    u32 green5 = (raw_rgb >> 11) & K22_RGB5_MASK;
    u32 green_lsb = (raw_rgb >> 8) & 1U;
    u32 red5 = (raw_rgb >> 3) & K22_RGB5_MASK;

    return (u16)((blue5 << 11) | (green5 << 6) | (green_lsb << 5) | red5);
}

static u32 pack_fog_color_components(u32 color_val, var *out_color)
{
    out_color[0] = (var)((color_val & K22_WMB_FOG_MASK_R) << 10);
    out_color[1] = (var)((color_val & K22_WMB_FOG_MASK_G) << 2);
    out_color[2] = (var)(((s32)color_val >> 6) & K22_WMB_FOG_MASK_B_SHIFTED);
    return color_val;
}

static void update_wmb_bounds(f32 vec_x, f32 vec_y, f32 vec_z, f32 *min_bounds, f32 *max_bounds)
{
    if (max_bounds[0] < vec_x) {
        max_bounds[0] = vec_x;
    }
    if (vec_x < min_bounds[0]) {
        min_bounds[0] = vec_x;
    }
    if (max_bounds[1] < vec_y) {
        max_bounds[1] = vec_y;
    }
    if (vec_y < min_bounds[1]) {
        min_bounds[1] = vec_y;
    }
    if (max_bounds[2] < vec_z) {
        max_bounds[2] = vec_z;
    }
    if (vec_z < min_bounds[2]) {
        min_bounds[2] = vec_z;
    }
}

void CAssetLoader_ConvertBspNodePointersToIndices(WmbLoaderK22WmbBspNode *node, K22RuntimeBspNode *out_entry)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    s32 axis;

    out_entry->node_ptr = node;
    for (axis = 0; axis < 2; ++axis) {
        WmbLoaderK22WmbBspNode *child = node->children[axis];
        if (child->contents < 0) {
            out_entry->child_index[axis] = child->contents;
        } else {
            out_entry->child_index[axis] = (s32)((const u8 *)child - (const u8 *)bsp->bsp_nodes) / (s32)sizeof(WmbLoaderK22WmbBspNode);
        }
    }
}

void CAssetLoader_LinkAnimatedWmbTextureSequences(void)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    s32 tex_count = bsp->hull_tex.tex.num_textures;
    s32 tex_idx;

    for (tex_idx = 0; tex_idx < tex_count; ++tex_idx) {
        K22WmbTexture *base_tex = bsp->hull_tex.tex.textures[tex_idx];
        K22WmbTexture *seq[K22_WMB_ANIM_SEQ_MAX];
        s32 frame_num;
        s32 seq_count;
        s32 name_offset;
        s32 scan_idx;
        s32 step;

        if (base_tex == NULL || base_tex->name[0] != '+' || base_tex->anim_next != NULL) {
            continue;
        }

        memset(seq, 0, sizeof(seq));
        frame_num = (s32)atol(&base_tex->name[1]);
        seq[frame_num] = base_tex;
        seq_count = frame_num + 1;
        name_offset = (base_tex->name[2] >= '0' && base_tex->name[2] <= '9') ? 3 : 2;

        for (scan_idx = tex_idx + 1; scan_idx < tex_count; ++scan_idx) {
            K22WmbTexture *other = bsp->hull_tex.tex.textures[scan_idx];
            if (other != NULL && other->name[0] == '+' &&
                strcmp(&other->name[name_offset], &base_tex->name[name_offset]) == 0) {
                s32 other_num = (s32)atol(&other->name[1]);
                seq[other_num] = other;
                if (seq_count < other_num + 1) {
                    seq_count = other_num + 1;
                }
            }
        }

        for (step = 0; step < seq_count; ++step) {
            K22WmbTexture *tex = seq[step];
            tex->anim_min = step * 2;
            tex->anim_max = step * 2 + 2;
            tex->anim_total = seq_count * 2;
            tex->anim_next = seq[(step + 1) % seq_count];
        }
    }
}

void CAssetLoader_BuildBspRuntimeNodeTable(void)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    WmbLoaderK22WmbBspNode *src_node = bsp->bsp_nodes;
    s32 node_count = bsp->num_bsp_nodes;
    K22RuntimeBspNode *dst_entry;
    s32 idx;

    bsp->runtime_planes = bsp->planes;
    bsp->hull0_headnode = 0;
    memset(bsp->runtime_reserved, 0, sizeof(bsp->runtime_reserved));

    dst_entry = (K22RuntimeBspNode *)CRenderEngine_AllocLevelMemory((u32)(node_count << 4));
    bsp->last_bsp_node_index = node_count - 1;
    bsp->runtime_nodes = dst_entry;

    for (idx = 0; idx < node_count; ++idx) {
        dst_entry[idx].plane_index = (s32)((const u8 *)src_node[idx].plane - (const u8 *)bsp->planes) / (s32)sizeof(K22WmbPlane);
        CAssetLoader_ConvertBspNodePointersToIndices(&src_node[idx], &dst_entry[idx]);
    }
}

void CAssetLoader_ConstructEmptyWmbLevel(char *level_name_out, const char *sky_name)
{
    K22WmbEmptyLevelBuf *empty_wmb = (K22WmbEmptyLevelBuf *)(void *)&g_vfs_state_6;

    memcpy(level_name_out, "EMPTY", 6);
    memset(empty_wmb, 0, sizeof(K22WmbEmptyLevelBuf));
    memcpy(empty_wmb->magic, "WMB6", 4);

    if (sky_name[0] != '\0') {
        empty_wmb->entity_count = 2;
        empty_wmb->entity_offsets[0] = 0x0C;
        empty_wmb->entity_offsets[1] = 0x180;
        empty_wmb->sky_type = 7;
        CAssetLoader_CopyStringBounded(empty_wmb->sky_name2, sky_name, 0x21);
        CAssetLoader_CopyStringBounded(empty_wmb->sky_name1, sky_name, 0x21);
        empty_wmb->sky_scale[0] = 1.0f;
        empty_wmb->sky_scale[1] = 1.0f;
        empty_wmb->sky_scale[2] = 1.0f;
        empty_wmb->sky_ambient = 50.0f;
        empty_wmb->start_unused = 50.0f;
        empty_wmb->entities.size = empty_wmb->entity_offsets[1] + 0x38;
        empty_wmb->start_type = 1;
        empty_wmb->start_pan = -180.0f;
        empty_wmb->start_pos_x = 200.0f;
        empty_wmb->entities.offset = 0x84;
    }

    CAssetLoader_LoadWmbLevelBspFile((K22AssetDesc *)level_name_out, empty_wmb);
}

u32 CAssetLoader_CalcSurfaceLightmapExtents(WmbLoaderK22WmbSurface *surface)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    f32 uv_min[2];
    f32 uv_max[2];
    s32 edge_idx;
    s32 lmap_step;
    s32 axis;

    uv_min[0] = K22_MODEL_BOUNDS_INIT;
    uv_min[1] = K22_MODEL_BOUNDS_INIT;
    uv_max[0] = -K22_MODEL_BOUNDS_INIT;
    uv_max[1] = -K22_MODEL_BOUNDS_INIT;

    for (edge_idx = 0; edge_idx < surface->numedges; ++edge_idx) {
        s32 surf_edge = bsp->surfedges[surface->firstedge + edge_idx];
        u32 vert_index = (surf_edge < 0) ? bsp->edges[-surf_edge].v[1] : bsp->edges[surf_edge].v[0];
        const K22Vec3f *vert = &bsp->vertices[vert_index];

        for (axis = 0; axis < 2; ++axis) {
            f32 projected = CAssetLoader_ProjectVertexOntoTexVector(vert, surface->texinfo->vecs[axis]);
            if (projected < uv_min[axis]) {
                uv_min[axis] = projected;
            }
            if (uv_max[axis] < projected) {
                uv_max[axis] = projected;
            }
        }
    }

    lmap_step = 1 << (surface->lightmap_shift & K22_WMB_SHIFT_MASK);
    for (axis = 0; axis < 2; ++axis) {
        s32 min_cell = (s32)floor((f64)(uv_min[axis] / (f32)lmap_step));
        s32 max_cell = (s32)ceil((f64)(uv_max[axis] / (f32)lmap_step));
        s32 extent = (max_cell - min_cell) * lmap_step;

        surface->tex_mins[axis] = min_cell * lmap_step;
        surface->extents[axis] = extent;
        if (extent < 0) {
            return 0;
        }
    }

    return 1;
}

void CAssetLoader_LoadWmbFacesAndBuildSurfaces(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const u8 *cursor = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;
    u32 lump_size = (u32)lump->size;
    s32 wmb_version = (s32)g_bsp_state_103;
    s32 face_stride;
    s32 face_count;
    WmbLoaderK22WmbSurface *surfaces;
    s32 face_idx;

    if (lump_size == 0) {
        return;
    }

    if (wmb_version < 3) {
        face_stride = (s32)sizeof(K22WmbFileFaceV2);
    } else {
        face_stride = (s32)sizeof(K22WmbFileFaceV3);
    }

    if (lump_size % (u32)face_stride != 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
    }

    face_count = (s32)(lump_size / (u32)face_stride);
    surfaces = (WmbLoaderK22WmbSurface *)CRenderEngine_AllocLevelMemory((u32)(face_count * (s32)sizeof(WmbLoaderK22WmbSurface)));
    bsp->num_surfaces = face_count;
    bsp->surfaces = surfaces;

    for (face_idx = 0; face_idx < face_count; ++face_idx) {
        WmbLoaderK22WmbSurface *surf = &surfaces[face_idx];
        s32 plane_num;
        s16 side;
        s32 firstedge;
        s16 numedges;
        s16 texinfo_idx;
        u8 lmap_shift_flag;
        u8 lmap_page;
        u8 lmap_x;
        u8 lmap_y;
        s32 lightofs;
        u32 has_extents;
        u32 tex_flags;

        if (wmb_version < 3) {
            const K22WmbFileFaceV2 *face_v2 = (const K22WmbFileFaceV2 *)cursor;
            plane_num = (s32)face_v2->planenum;
            side = face_v2->side;
            firstedge = face_v2->firstedge;
            numedges = face_v2->numedges;
            texinfo_idx = face_v2->texinfo;
            lmap_shift_flag = face_v2->styles[0];
            lmap_page = face_v2->styles[1];
            lmap_x = face_v2->styles[2];
            lmap_y = face_v2->styles[3];
            lightofs = face_v2->lightofs;
        } else {
            const K22WmbFileFaceV3 *face_v3 = (const K22WmbFileFaceV3 *)cursor;
            plane_num = face_v3->planenum;
            side = face_v3->side;
            firstedge = face_v3->firstedge;
            numedges = face_v3->numedges;
            texinfo_idx = face_v3->texinfo;
            lmap_shift_flag = face_v3->lmap_shift_flag;
            lmap_page = face_v3->lmap_page;
            lmap_x = face_v3->lmap_x;
            lmap_y = face_v3->lmap_y;
            lightofs = face_v3->lightofs;
        }

        surf->firstedge = firstedge;
        surf->numedges = (s32)numedges;
        surf->flags = (side != 0) ? K22_WMB_SURF_MIRROR_OR_FLIP : 0U;
        surf->lightmap_shift = ((u8)g_bsp_state_101 != 0 && lmap_shift_flag == 3U) ? 3U : 4U;
        surf->plane = &bsp->planes[plane_num];
        surf->texinfo = &bsp->texinfo[texinfo_idx];
        surf->samples = NULL;
        surf->lightmap_pixels = NULL;
        surf->lightmap_d3dtex = NULL;

        has_extents = CAssetLoader_CalcSurfaceLightmapExtents(surf);
        tex_flags = surf->texinfo->flags;
        if ((tex_flags & K22_WMB_TEX_FLAG_ALPHA) != 0) {
            surf->flags |= K22_WMB_SURF_ALPHA_FLAG;
        }

        if ((tex_flags & K22_WMB_TEX_FLAG_SKY) != 0) {
            surf->flags |= K22_WMB_SURF_SKY_FLAGS;
        } else if ((tex_flags & K22_WMB_TEX_FLAG_MASK_A) == K22_WMB_TEX_FLAG_MASK_A) {
            surf->flags |= K22_WMB_SURF_NOLIGHT_A;
        } else if ((tex_flags & K22_WMB_TEX_FLAG_TRANS) != 0) {
            surf->flags |= K22_WMB_SURF_TRANS_FLAGS;
        } else if ((tex_flags & K22_WMB_TEX_FLAG_WARP_OR_SPEC) != 0 || bsp->lightdata_v3 == NULL) {
            surf->flags |= K22_WMB_SURF_NOLIGHT_B;
        } else if (has_extents == 0) {
            surf->flags = K22_WMB_SURF_NOLIGHT_A;
        } else if (lightofs >= 0) {
            if (surf->extents[0] > K22_WMB_LMAP_MAX_EXTENT || surf->extents[1] > K22_WMB_LMAP_MAX_EXTENT) {
                surf->flags |= K22_WMB_SURF_LARGE_LMAP;
            }
            if ((u8)g_bsp_state_101 == 0) {
                if (wmb_version < 3) {
                    surf->samples = bsp->lightdata_v3 + lightofs;
                } else {
                    surf->samples = bsp->lightdata_v3 + (lightofs / 2);
                    if (wmb_version > 3) {
                        surf->lightmap_pixels = bsp->lightmap_atlas_pixels + lightofs;
                    }
                }
            } else {
                u32 page_offset = ((u32)lmap_page << 16) | ((u32)lmap_y << 8) | (u32)lmap_x;
                surf->samples = bsp->lightdata_v3 + lightofs;
                surf->lightmap_pixels = bsp->lightmap_atlas_pixels + (s32)page_offset * bsp->lightmap_bytespp;
                surf->lightmap_x = (u32)lmap_x << (surf->lightmap_shift & K22_WMB_SHIFT_MASK);
                surf->lightmap_y = (u32)lmap_y << (surf->lightmap_shift & K22_WMB_SHIFT_MASK);
                if (g_bsp_state_2 != 0) {
                    surf->lightmap_d3dtex = bsp->lightmap_d3d_textures[lmap_page];
                }
            }
        }

        cursor += face_stride;
    }
}

void CAssetLoader_LoadWmbLightingAndSunColors(const K22WmbLumpRef *lump)
{
    void *palette_dst = (void *)(uintptr_t)g_bsp_state_100;

    if (lump->size != 0) {
        const K22WmbPaletteLump *pal_lump = (const K22WmbPaletteLump *)((const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset);

        memcpy(palette_dst, pal_lump->palette, K22_WMB_PALETTE_DWORDS * sizeof(u32));
        if (pal_lump->version > 6U) {
            g_render_fog_packed[0] = pack_fog_color_components(pal_lump->fog_colors[0], g_ack_d3d_fogcolor1);
            g_render_fog_packed[1] = pack_fog_color_components(pal_lump->fog_colors[1], g_ack_d3d_fogcolor2);
            g_render_fog_packed[2] = pack_fog_color_components(pal_lump->fog_colors[2], g_ack_d3d_fogcolor3);
            g_render_fog_packed[3] = pack_fog_color_components(pal_lump->fog_colors[3], g_ack_d3d_fogcolor4);
        }
    }

    Acknex_SetEngineColorPalette(palette_dst);
}

void CAssetLoader_LoadWmbVisDataLump(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    const u8 *src = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;

    if (lump->size == 0) {
        bsp->visdata = NULL;
        return;
    }

    bsp->visdata = (u8 *)CRenderEngine_AllocLevelMemory((u32)lump->size);
    memcpy(bsp->visdata, src, (size_t)lump->size);
}

void CAssetLoader_LoadWmbSurfedgesLump(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const s32 *src = (const s32 *)((const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset);
    s32 count;

    if (((u32)lump->size & 3U) != 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
    }

    count = (s32)((u32)lump->size >> 2);
    bsp->surfedges = (s32 *)CRenderEngine_AllocLevelMemory((u32)(count * 4));
    bsp->num_surfedges = count;
    if (count > 0) {
        memcpy(bsp->surfedges, src, (size_t)count * sizeof(s32));
    }
}

void CAssetLoader_LoadWmbEdgesLump(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const u8 *src = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;
    u32 lump_size = (u32)lump->size;
    s32 wmb_version = (s32)g_bsp_state_103;
    s32 edge_count;
    WmbLoaderK22WmbEdge *dst_edges;
    s32 idx;

    if (lump_size == 0) {
        return;
    }

    if (wmb_version < 3) {
        if ((lump_size & 3U) != 0) {
            Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
        }
        edge_count = (s32)(lump_size >> 2);
    } else {
        if ((lump_size & 7U) != 0) {
            Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
        }
        edge_count = (s32)(lump_size >> 3);
    }

    dst_edges = (WmbLoaderK22WmbEdge *)CRenderEngine_AllocLevelMemory((u32)(edge_count * (s32)sizeof(WmbLoaderK22WmbEdge) + 8));
    bsp->edges = dst_edges;
    bsp->num_edges = edge_count;

    if (wmb_version < 3) {
        const K22WmbFileEdgeV2 *edges_v2 = (const K22WmbFileEdgeV2 *)src;
        for (idx = 0; idx < edge_count; ++idx) {
            dst_edges[idx].v[0] = (u32)edges_v2[idx].v[0];
            dst_edges[idx].v[1] = (u32)edges_v2[idx].v[1];
        }
    } else {
        const WmbLoaderK22WmbEdge *edges_v3 = (const WmbLoaderK22WmbEdge *)src;
        for (idx = 0; idx < edge_count; ++idx) {
            dst_edges[idx].v[0] = edges_v3[idx].v[0];
            dst_edges[idx].v[1] = edges_v3[idx].v[1];
        }
    }
}

void CAssetLoader_LoadWmbPlanesLump(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const K22WmbFilePlane *src_planes = (const K22WmbFilePlane *)((const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset);
    u32 lump_size = (u32)lump->size;
    s32 plane_count;
    K22WmbPlane *dst_planes;
    s32 idx;

    if (lump_size % (u32)sizeof(K22WmbFilePlane) != 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
    }

    plane_count = (s32)(lump_size / (u32)sizeof(K22WmbFilePlane));
    dst_planes = (K22WmbPlane *)CRenderEngine_AllocLevelMemory((u32)(plane_count * (s32)sizeof(K22WmbPlane)));
    bsp->planes = dst_planes;
    bsp->num_planes = plane_count;

    for (idx = 0; idx < plane_count; ++idx) {
        u8 signbits = 0;
        f32 norm_x = src_planes[idx].normal[0];
        f32 norm_y = src_planes[idx].normal[1];
        f32 norm_z = src_planes[idx].normal[2];

        if (norm_x < 0.0f) {
            signbits |= 1U;
        }
        if (norm_y < 0.0f) {
            signbits |= 2U;
        }
        if (norm_z < 0.0f) {
            signbits |= 4U;
        }

        dst_planes[idx].normal[0] = norm_x;
        dst_planes[idx].normal[1] = norm_y;
        dst_planes[idx].normal[2] = norm_z;
        dst_planes[idx].signbits = signbits;
        dst_planes[idx].dist = src_planes[idx].dist;
        dst_planes[idx].type = (u8)src_planes[idx].type;
    }
}

void CAssetLoader_LoadWmbCollisionHullsHeader(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const K22WmbFileModelHdr *hull_hdr = (const K22WmbFileModelHdr *)((const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset);
    s32 hull_idx;

    if ((u32)lump->size % (u32)sizeof(K22WmbFileModelHdr) != 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
    }

    bsp->num_nodes = hull_hdr->visleafs;
    bsp->hull0_headnode = hull_hdr->hull0_headnode;

    for (hull_idx = 0; hull_idx < 3; ++hull_idx) {
        K22WmbHull *hull = &bsp->hull_tex.hulls[hull_idx];
        s32 axis;

        hull->first_clipnode = hull_hdr->headnode[hull_idx];
        hull->last_clipnode = bsp->num_clip_hulls - 1;
        hull->is_point_hull = 0;
        for (axis = 0; axis < 3; ++axis) {
            hull->mins[axis] = (f32)hull_hdr->hull_mins[hull_idx][axis];
            hull->maxs[axis] = (f32)hull_hdr->hull_maxs[hull_idx][axis];
        }
    }

    bsp->hull_tex.hulls[0].is_point_hull = 1;
    if ((bsp->hull_tex.hulls[0].mins[0] != 0.0f && bsp->hull_tex.hulls[0].maxs[0] != 0.0f) ||
        (bsp->hull_tex.hulls[0].mins[1] != 0.0f && bsp->hull_tex.hulls[0].maxs[1] != 0.0f) ||
        (bsp->hull_tex.hulls[0].mins[2] != 0.0f && bsp->hull_tex.hulls[0].maxs[2] != 0.0f)) {
        bsp->hull_tex.hulls[0].is_point_hull = 0;
    }
}

void CAssetLoader_LoadWmbLightmapPages(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    s32 page_count;
    s32 page_idx;

    if ((u8)g_bsp_state_101 == 0 || lump->size == 0) {
        bsp->lightmap_bytespp = 1;
        return;
    }

    page_count = lump->size / K22_WMB_LMAP_PAGE_BYTES;
    bsp->lightmap_d3d_textures = (void **)CRenderEngine_AllocLevelMemory((u32)(page_count * 4));

    if ((g_bsp_state_3 & 1U) == 0 || *g_ack_d3d_shadowdepth < K22_WMB_SHADOW_DEPTH_24BIT) {
        s32 out_bytes = (lump->size * 2) / 3;
        const u8 *src_rgb = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;
        const u16 *rgb16_gamma_lut = (const u16 *)(const void *)&g_bsp_state_93;
        u16 *dst_16;
        s32 pixel_count = (out_bytes > 0) ? ((out_bytes - 1) / 2 + 1) : 0;
        s32 pix_idx;

        bsp->lightmap_bytespp = 2;
        dst_16 = (u16 *)CRenderEngine_AllocLevelMemory((u32)out_bytes);
        bsp->lightmap_atlas_pixels = (u8 *)dst_16;

        for (pix_idx = 0; pix_idx < pixel_count; ++pix_idx) {
            u32 raw_rgb = (u32)src_rgb[0] | ((u32)src_rgb[1] << 8) | ((u32)src_rgb[2] << 16);
            u16 packed = pack_lightmap_rgb565(raw_rgb);
            dst_16[pix_idx] = rgb16_gamma_lut[packed];
            src_rgb += 3;
        }

        for (page_idx = 0; page_idx < page_count; ++page_idx) {
            CRenderEngine_AllocManagedTextureAndTrackBytes(
                &bsp->lightmap_d3d_textures[page_idx],
                bsp->lightmap_atlas_pixels + page_idx * K22_WMB_LMAP_16BIT_PAGE_BYTES,
                K22_WMB_LMAP_PAGE_SIZE,
                K22_WMB_LMAP_PAGE_SIZE,
                16,
                0,
                K22_WMB_LMAP_TEX_FLAGS);
        }
    } else {
        const u8 *src_rgb = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;

        bsp->lightmap_bytespp = 3;
        bsp->lightmap_atlas_pixels = (u8 *)CRenderEngine_AllocLevelMemory((u32)lump->size);
        memcpy(bsp->lightmap_atlas_pixels, src_rgb, (size_t)lump->size);

        for (page_idx = 0; page_idx < page_count; ++page_idx) {
            CRenderEngine_AllocManagedTextureAndTrackBytes(
                &bsp->lightmap_d3d_textures[page_idx],
                bsp->lightmap_atlas_pixels + page_idx * K22_WMB_LMAP_PAGE_BYTES,
                K22_WMB_LMAP_PAGE_SIZE,
                K22_WMB_LMAP_PAGE_SIZE,
                24,
                0,
                K22_WMB_LMAP_TEX_FLAGS);
        }
    }
}

void CAssetLoader_LoadWmbTexInfoVectors(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const K22WmbFileTexInfo *src_info = (const K22WmbFileTexInfo *)((const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset);
    s32 texinfo_count;
    K22WmbTexInfo *dst_info;
    s32 idx;

    if (((u32)lump->size & K22_WMB_TEXINFO_ALIGN_MASK) != 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
    }

    texinfo_count = (s32)((u32)lump->size >> 6);
    dst_info = (K22WmbTexInfo *)CRenderEngine_AllocLevelMemory((u32)(texinfo_count * (s32)sizeof(K22WmbTexInfo)));
    bsp->texinfo = dst_info;
    bsp->num_texinfo = texinfo_count;

    for (idx = 0; idx < texinfo_count; ++idx) {
        K22WmbTexInfo *dst = &dst_info[idx];
        const K22WmbFileTexInfo *src = &src_info[idx];
        f32 len_u;
        f32 len_v;
        f32 len_sum;
        K22WmbTexture *tex;

        memcpy(dst->vecs, src->vecs, sizeof(dst->vecs));
        len_u = (f32)sqrt((f64)(dst->vecs[0][0] * dst->vecs[0][0] +
                                dst->vecs[0][1] * dst->vecs[0][1] +
                                dst->vecs[0][2] * dst->vecs[0][2]));
        len_v = (f32)sqrt((f64)(dst->vecs[1][0] * dst->vecs[1][0] +
                                dst->vecs[1][1] * dst->vecs[1][1] +
                                dst->vecs[1][2] * dst->vecs[1][2]));
        len_sum = len_u + len_v;

        if ((f64)len_sum < 0.4) {
            dst->mip_scale = 5.0f;
        } else if ((f64)len_sum < 2.0) {
            dst->mip_scale = (f32)(2.0 / (f64)len_sum);
        } else {
            dst->mip_scale = 1.0f;
        }

        dst->flags = src->flags;
        tex = bsp->hull_tex.tex.textures[src->miptex];
        dst->texture = tex;
        if (tex == NULL) {
            dst->texture = bsp->hull_tex.tex.textures[0];
            dst->flags = 0U;
            tex = dst->texture;
        }

        dst->anim_a = (f32)src->anim_a;
        dst->anim_b = (f32)src->anim_b;

        if (tex != NULL) {
            if ((dst->flags & K22_WMB_TEX_FLAG_ALPHA) != 0) {
                tex->flags |= K22_WMB_TEX_FLAG_ALPHA;
            }
            if ((dst->flags & K22_WMB_TEX_FLAG_SKY) != 0 && (tex->flags & K22_WMB_TEX_FLAG_SKY) == 0) {
                CAssetLoader_CreateSkyEntityFromLevelSkins((K22ModelBmap *)tex);
            }
            if ((dst->flags & K22_WMB_TEX_FLAG_TRANS) != 0) {
                tex->flags |= K22_WMB_TEX_FLAG_TRANS;
            }
        }
    }
}

void CAssetLoader_LoadWmbBspLeaves(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const u8 *cursor = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;
    u32 lump_size = (u32)lump->size;
    s32 wmb_version = (s32)g_bsp_state_103;
    s32 node_stride;
    s32 node_count;
    WmbLoaderK22WmbBspNode *dst_nodes;
    s32 idx;

    if (lump_size == 0) {
        return;
    }

    node_stride = (wmb_version < 3) ? (s32)sizeof(K22WmbFileNodeV2) : (s32)sizeof(K22WmbFileNodeV3);
    if (lump_size % (u32)node_stride != 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
    }

    node_count = (s32)(lump_size / (u32)node_stride);
    dst_nodes = (WmbLoaderK22WmbBspNode *)CRenderEngine_AllocLevelMemory((u32)(node_count * (s32)sizeof(WmbLoaderK22WmbBspNode)));
    bsp->bsp_nodes = dst_nodes;
    bsp->num_bsp_nodes = node_count;

    for (idx = 0; idx < node_count; ++idx) {
        WmbLoaderK22WmbBspNode *dst = &dst_nodes[idx];
        s32 planenum;
        const s16 *mins_src;
        const s16 *maxs_src;
        s32 child_idx[2];
        s32 axis;

        if (wmb_version < 3) {
            const K22WmbFileNodeV2 *src_v2 = (const K22WmbFileNodeV2 *)cursor;
            planenum = src_v2->planenum;
            mins_src = src_v2->mins;
            maxs_src = src_v2->maxs;
            dst->firstface = (u32)src_v2->firstface;
            dst->numfaces = (u32)src_v2->numfaces;
            child_idx[0] = (s32)src_v2->children[0];
            child_idx[1] = (s32)src_v2->children[1];
        } else {
            const K22WmbFileNodeV3 *src_v3 = (const K22WmbFileNodeV3 *)cursor;
            planenum = src_v3->planenum;
            mins_src = src_v3->mins;
            maxs_src = src_v3->maxs;
            dst->firstface = src_v3->firstface;
            dst->numfaces = src_v3->numfaces;
            child_idx[0] = src_v3->children[0];
            child_idx[1] = src_v3->children[1];
        }

        for (axis = 0; axis < 3; ++axis) {
            if (mins_src[axis] > K22_WMB_BSP_COORD_MAX || mins_src[axis] < -K22_WMB_BSP_COORD_MAX ||
                maxs_src[axis] > K22_WMB_BSP_COORD_MAX || maxs_src[axis] < -K22_WMB_BSP_COORD_MAX) {
                dst->mins[0] = 0.0f;
                dst->mins[1] = 0.0f;
                dst->mins[2] = 0.0f;
                dst->maxs[0] = 0.0f;
                dst->maxs[1] = 0.0f;
                dst->maxs[2] = 0.0f;
                break;
            }
            dst->mins[axis] = decode_bsp_coord(mins_src[axis]);
            dst->maxs[axis] = decode_bsp_coord(maxs_src[axis]);
        }

        dst->plane = &bsp->planes[planenum];

        for (axis = 0; axis < 2; ++axis) {
            s32 child = child_idx[axis];
            if (child < 0) {
                dst->children[axis] = (WmbLoaderK22WmbBspNode *)(bsp->leaves_as_nodes + (-1 - child));
            } else {
                dst->children[axis] = &bsp->bsp_nodes[child];
            }
        }

        cursor += node_stride;
    }

    Acknex_LinkBspTreeNodeParents(bsp->bsp_nodes, NULL);
}

void CAssetLoader_LoadWmbBspNodes(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const u8 *cursor = (const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset;
    u32 lump_size = (u32)lump->size;
    s32 wmb_version = (s32)g_bsp_state_103;
    s32 leaf_stride;
    s32 leaf_count;
    K22WmbBspLeaf *dst_leaves;
    s32 idx;

    if (lump_size == 0) {
        return;
    }

    leaf_stride = (wmb_version < 3) ? (s32)sizeof(K22WmbFileLeafV2) : (s32)sizeof(K22WmbFileLeafV3);
    if (lump_size % (u32)leaf_stride != 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_LUMP, owner->name, 0);
    }

    leaf_count = (s32)(lump_size / (u32)leaf_stride);
    dst_leaves = (K22WmbBspLeaf *)CRenderEngine_AllocLevelMemory((u32)(leaf_count * (s32)sizeof(K22WmbBspLeaf)));
    bsp->leaves_as_nodes = dst_leaves;
    bsp->num_nodes = leaf_count;

    for (idx = 0; idx < leaf_count; ++idx) {
        K22WmbBspLeaf *dst = &dst_leaves[idx];
        s32 contents;
        s32 visofs;
        const s16 *mins_src;
        const s16 *maxs_src;
        u32 firstmark;
        u32 nummark;
        s32 axis;

        if (wmb_version < 3) {
            const K22WmbFileLeafV2 *src_v2 = (const K22WmbFileLeafV2 *)cursor;
            contents = src_v2->contents;
            visofs = src_v2->visofs;
            mins_src = src_v2->mins;
            maxs_src = src_v2->maxs;
            firstmark = (u32)src_v2->firstmarksurface;
            nummark = (u32)src_v2->nummarksurfaces;
        } else {
            const K22WmbFileLeafV3 *src_v3 = (const K22WmbFileLeafV3 *)cursor;
            contents = src_v3->contents;
            visofs = src_v3->visofs;
            mins_src = src_v3->mins;
            maxs_src = src_v3->maxs;
            firstmark = src_v3->firstmarksurface;
            nummark = src_v3->nummarksurfaces;
        }

        for (axis = 0; axis < 3; ++axis) {
            dst->mins[axis] = decode_bsp_coord(mins_src[axis]);
            dst->maxs[axis] = decode_bsp_coord(maxs_src[axis]);
        }

        if (contents < 0) {
            u32 masked = (u32)contents & K22_WMB_LEAF_CLIP_MASK;
            if ((contents & (s32)K22_WMB_LEAF_SOLID_TEST) != 0) {
                masked = K22_WMB_LEAF_CONTENTS_WATER;
            }
            contents = (s32)masked;
        }
        dst->contents = contents;
        dst->first_marksurface = (u8 *)bsp->marksurfaces + firstmark * 4U;
        dst->num_marksurfaces = nummark;
        dst->vis_ptr = (visofs == -1) ? NULL : (bsp->visdata + visofs);

        cursor += leaf_stride;
    }
}

void CAssetLoader_LoadWmbVertexArrayAndBounds(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const K22Vec3f *src_verts = (const K22Vec3f *)((const u8 *)(uintptr_t)g_bsp_state_104 + lump->offset);
    s32 vert_count = (s32)((u32)lump->size / (u32)sizeof(K22Vec3f));
    K22Vec3f *dst_verts = (K22Vec3f *)CRenderEngine_AllocLevelMemory((u32)(vert_count * (s32)sizeof(K22Vec3f)));
    f32 min_bounds[3];
    f32 max_bounds[3];
    s32 idx;

    min_bounds[0] = K22_MODEL_BOUNDS_INIT;
    min_bounds[1] = K22_MODEL_BOUNDS_INIT;
    min_bounds[2] = K22_MODEL_BOUNDS_INIT;
    max_bounds[0] = -K22_MODEL_BOUNDS_INIT;
    max_bounds[1] = -K22_MODEL_BOUNDS_INIT;
    max_bounds[2] = -K22_MODEL_BOUNDS_INIT;

    bsp->vertices = dst_verts;
    bsp->num_vertices = vert_count;

    for (idx = 0; idx < vert_count; ++idx) {
        f32 vec_x = src_verts[idx].x;
        f32 vec_y = src_verts[idx].y;
        f32 vec_z = src_verts[idx].z;

        dst_verts[idx].x = vec_x;
        dst_verts[idx].y = vec_y;
        dst_verts[idx].z = vec_z;
        update_wmb_bounds(vec_x, vec_y, vec_z, min_bounds, max_bounds);
    }

    owner->min_x = min_bounds[0];
    owner->min_y = min_bounds[1];
    owner->min_z = min_bounds[2];
    owner->max_x = max_bounds[0];
    owner->max_y = max_bounds[1];
    owner->max_z = max_bounds[2];
}

static s32 detect_wmb_version(const char *magic)
{
    if (strncmp("WMB6", magic, 4) == 0) {
        return 6;
    }
    if (strncmp("WMB5", magic, 4) == 0) {
        return 5;
    }
    if (strncmp("WMB4", magic, 4) == 0) {
        return 4;
    }
    if (strncmp("WMB3", magic, 4) == 0) {
        return 3;
    }
    if (strncmp("WMB2", magic, 4) == 0) {
        return 1;
    }
    return -1;
}

void CAssetLoader_LoadWmbLevelBspFile(K22AssetDesc *asset, const void *file_data)
{
    K22AssetDesc *active_asset = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    const K22WmbFileHdr *hdr = (const K22WmbFileHdr *)file_data;
    K22WmbLevelData *bsp;
    s32 wmb_version;
    u8 diag_enabled;

    active_asset->flags |= K22_ASSET_FLAG_WMB;
    g_bsp_state_104 = (u32)(uintptr_t)file_data;

    wmb_version = detect_wmb_version(hdr->magic);
    if (wmb_version < 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_WMB_MAGIC, active_asset->name, 0);
    } else {
        g_bsp_state_103 = (u32)wmb_version;
    }

    bsp = (K22WmbLevelData *)CRenderEngine_AllocLevelMemory((u32)sizeof(K22WmbLevelData));
    g_bsp_state_102 = (u32)(uintptr_t)bsp;
    asset->data = bsp;

    if ((u8)g_ent_state_103 != 0) {
        Acknex_DiagImpl("...cmap");
        CAssetLoader_LoadWmbLightingAndSunColors(&hdr->palette);
    }

    CWorldEntityMgr_LoadWmbObjectListEntitiesLightsPaths(&hdr->entities);
    if ((u8)g_ent_state_103 != 0) {
        Acknex_DiagImpl(",%d ents", bsp->num_entities);
    }

    CAssetLoader_LoadWmbVertexArrayAndBounds(&hdr->vertices);
    if ((u8)g_ent_state_103 != 0) {
        Acknex_DiagImpl(",%d verts", bsp->num_vertices);
    }

    CAssetLoader_LoadWmbEdgesLump(&hdr->edges);
    CAssetLoader_LoadWmbSurfedgesLump(&hdr->surfedges);
    CWorldEntityMgr_LoadWmbTexturesAndLightmaps(&hdr->textures);
    CBspCollisionTree_UnpackPalettedTexturePixels(&hdr->lightmaps_raw);
    if ((u8)g_ent_state_103 != 0) {
        Acknex_DiagImpl(",lmaps");
    }

    CAssetLoader_LoadWmbLightmapPages(&hdr->lightmap_pages);
    CAssetLoader_LoadWmbPlanesLump(&hdr->planes);
    CAssetLoader_LoadWmbTexInfoVectors(&hdr->texinfo);
    if ((u8)g_ent_state_103 != 0) {
        Acknex_DiagImpl(",%d tex", bsp->num_texinfo);
    }

    CAssetLoader_LoadWmbFacesAndBuildSurfaces(&hdr->faces);
    Acknex_LoadWmbPolyIndexLump(&hdr->poly_indices);
    CAssetLoader_LoadWmbVisDataLump(&hdr->visdata);
    if ((u8)g_ent_state_103 != 0) {
        Acknex_DiagImpl(",ptls");
    }

    CAssetLoader_LoadWmbBspNodes(&hdr->nodes);
    CAssetLoader_LoadWmbBspLeaves(&hdr->leaves);
    Acknex_LoadWmbVertexLump(&hdr->bsp_verts);
    if ((u8)g_ent_state_103 != 0) {
        Acknex_DiagImpl(",hull");
    }

    CAssetLoader_LoadWmbCollisionHullsHeader(&hdr->hulls);

    if (g_bsp_state_2 != 0 && (u8)g_bsp_state_101 == 0) {
        if ((s32)g_bsp_state_103 < 4) {
            CWorldEntityMgr_InitSurfaceLightmaps();
        } else {
            CWorldEntityMgr_BuildLightmapAtlases();
            if ((u8)g_ent_state_106 != 0) {
                CWorldEntityMgr_UploadLightmapTextures();
            }
        }
    }

    CAssetLoader_LinkAnimatedWmbTextureSequences();
    CAssetLoader_BuildBspRuntimeNodeTable();

    diag_enabled = (u8)g_ent_state_103;
    asset->num_frames = 2;

    if (diag_enabled != 0 && bsp->hull_tex.hulls[0].is_point_hull == 0 && bsp->num_clip_hulls > 0) {
        var *hull_narrow_min = (var *)(uintptr_t)g_bsp_state_9;
        var *hull_fat_min = (var *)(uintptr_t)g_bsp_state_8;
        s32 axis;

        for (axis = 0; axis < 3; ++axis) {
            hull_narrow_min[axis] = (var)(s32)(bsp->hull_tex.hulls[0].maxs[axis] * K22_WMB_HULL_NEG_FIXED_SCALE);
            g_ack_hull_narrowmax[axis] = (var)(s32)(bsp->hull_tex.hulls[0].mins[axis] * K22_WMB_HULL_NEG_FIXED_SCALE);
            hull_fat_min[axis] = (var)(s32)(bsp->hull_tex.hulls[1].maxs[axis] * K22_WMB_HULL_NEG_FIXED_SCALE);
            g_ack_hull_fatmax[axis] = (var)(s32)(bsp->hull_tex.hulls[1].mins[axis] * K22_WMB_HULL_NEG_FIXED_SCALE);
        }
    }
}

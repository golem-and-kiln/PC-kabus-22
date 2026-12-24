/* MDL2-7, HMP2-7, and sprite frame asset loading, decompression, UV deduplication, and D3D texture upload. */

#include "vfs/model_loader.h"
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define mdl_stricmp _stricmp
#else
#include <strings.h>
#define mdl_stricmp strcasecmp
#endif

static void copy_string_bytes(char *dst, const char *src, s32 max_bytes)
{
    CAssetLoader_CopyStringBounded(dst, src, max_bytes);
}

static u16 clamp_normal_index(u32 raw_idx)
{
    if (raw_idx > K22_MAX_NORMAL_INDEX) {
        return (u16)K22_MAX_NORMAL_INDEX;
    }
    return (u16)raw_idx;
}

static void update_frame_bounds(K22ModelAnimFrame *frame, f32 pos_x, f32 pos_y, f32 pos_z)
{
    if (frame->max_x < pos_x) {
        frame->max_x = pos_x;
    }
    if (pos_x < frame->min_x) {
        frame->min_x = pos_x;
    }
    if (frame->max_y < pos_y) {
        frame->max_y = pos_y;
    }
    if (pos_y < frame->min_y) {
        frame->min_y = pos_y;
    }
    if (frame->max_z < pos_z) {
        frame->max_z = pos_z;
    }
    if (pos_z < frame->min_z) {
        frame->min_z = pos_z;
    }
}

void CAssetLoader_CreateSpriteFrameFromImage(K22ModelBmap **frame_out, s32 width, s32 height, s32 bytespp, u32 flags, const u8 *src_pixels, s32 src_stride)
{
    K22ModelBmap *bmap = (K22ModelBmap *)CRenderEngine_AllocLevelMemory((u32)(width * height * bytespp + (s32)sizeof(K22ModelBmap)));
    K22AssetDesc *owner = (K22AssetDesc *)(uintptr_t)g_ren_state_627;

    bmap->id_or_invalid = 0xFFFFFFFFU;
    bmap->owner_asset = owner;
    bmap->width = width;
    bmap->height = height;
    bmap->bytespp = bytespp;
    bmap->flags = flags | K22_BMAP_FLAG_MANAGED_TEX;
    bmap->pixels = (u8 *)(bmap + 1);
    CAssetLoader_CopyImageScanlines(bmap->pixels, src_pixels, width * bytespp, height, src_stride);
    bmap->d3dtex = NULL;

    if (g_bsp_state_2 != 0 && g_ent_state_113 != 0) {
        CAssetLoader_UploadSpriteFrameTextureToD3D(owner, bmap);
    }
    *frame_out = bmap;
}

void CAssetLoader_LinkModelAnimationFrame(K22ModelAnimFrame *frame)
{
    ModelLoaderK22ModelData *model = (ModelLoaderK22ModelData *)(uintptr_t)g_ren_state_626;
    K22ModelAnimFrame *prev_frame = (K22ModelAnimFrame *)(uintptr_t)g_vfs_state_4;
    char *anim_name_cache = (char *)&g_physics_and_asset_mgr;
    char candidate_name[20];

    if (prev_frame == NULL) {
        g_vfs_state_5 = 0;
        copy_string_bytes(anim_name_cache, frame->name, K22_FRAME_NAME_LEN);
        CAssetLoader_ReplaceNonAlphaWithSpace(anim_name_cache);
    } else {
        copy_string_bytes(candidate_name, frame->name, K22_FRAME_NAME_LEN);
        CAssetLoader_ReplaceNonAlphaWithSpace(candidate_name);
        if (mdl_stricmp(candidate_name, anim_name_cache) != 0) {
            g_vfs_state_5 = (u32)model->num_frames;
            copy_string_bytes(anim_name_cache, candidate_name, K22_FRAME_NAME_LEN);
        }
        prev_frame->next_offset = (s32)((const u8 *)frame - (const u8 *)prev_frame);
    }

    frame->pose_id = (s32)g_vfs_state_5;
    model->num_frames += 1;
    g_vfs_state_4 = (u32)(uintptr_t)frame;
}

void CAssetLoader_LoadSpriteFramesFromImage(K22AssetDesc *asset, const void *image_arg, s32 asset_type)
{
    const char *plus_pos = strchr(asset->name, '+');
    s32 frame_count = (plus_pos != NULL) ? (s32)atol(plus_pos) : 0;
    K22SpriteSet *sprite_set;
    s32 img_width = 0;
    s32 img_height = 0;
    s32 img_bytespp = 0;
    u32 img_flags = 0;
    const u8 *src_pixels = NULL;
    u8 *owned_pixels = NULL;
    s32 frame_idx;

    if (frame_count < 1) {
        frame_count = 1;
    }

    g_ren_state_627 = (u32)(uintptr_t)asset;
    sprite_set = (K22SpriteSet *)CRenderEngine_AllocLevelMemory((u32)(frame_count * 4 + 0x10));
    asset->data = sprite_set;
    asset->flags |= K22_ASSET_FLAG_SPRITE;

    if (asset_type != 3) {
        owned_pixels = CAssetLoader_LoadImageBufferFromPcxBmpTgaDds(asset->name, &img_width, &img_height, &img_bytespp, &img_flags);
        src_pixels = owned_pixels;
    } else {
        const K22InlineImageHeader *inline_img = (const K22InlineImageHeader *)image_arg;
        img_width = inline_img->width;
        img_height = inline_img->height;
        img_bytespp = inline_img->bytespp;
        src_pixels = inline_img->pixels;
        asset->flags |= K22_ASSET_FLAG_FROM_BMAP;
    }

    if (img_width % frame_count == 0) {
        f32 half_width;
        f32 half_height;

        sprite_set->asset_type = asset_type;
        sprite_set->frame_width = img_width / frame_count;
        sprite_set->frame_height = img_height;

        half_width = (f32)(-sprite_set->frame_width) / 2.0f;
        asset->min_x = half_width;
        asset->min_y = half_width;
        asset->max_x = (f32)sprite_set->frame_width + half_width;
        asset->max_y = (f32)sprite_set->frame_width + half_width;

        half_height = (f32)(-sprite_set->frame_height) / 2.0f;
        asset->min_z = half_height;
        asset->max_z = (f32)sprite_set->frame_height + half_height;

        sprite_set->frame_count = frame_count;
        asset->num_frames = frame_count;
        if ((img_flags & K22_BMAP_FLAG_ALPHA) != 0) {
            asset->flags |= K22_ASSET_FLAG_ALPHA_CHANNEL;
        }

        for (frame_idx = 0; frame_idx < asset->num_frames; ++frame_idx) {
            const u8 *frame_src = src_pixels + (sprite_set->frame_width * frame_idx * img_bytespp);
            CAssetLoader_CreateSpriteFrameFromImage(
                &sprite_set->frames[frame_idx],
                sprite_set->frame_width,
                sprite_set->frame_height,
                img_bytespp,
                img_flags,
                frame_src,
                img_bytespp * img_width);
        }
    }

    if (owned_pixels != NULL) {
        Acknex_StrForNumImpl(owned_pixels);
    }
}

K22ModelAnimFrame *CAssetLoader_AllocModelAnimationFrameBuffer(s32 vert_count)
{
    ModelLoaderK22ModelData *model = (ModelLoaderK22ModelData *)(uintptr_t)g_ren_state_626;
    K22ModelAnimFrame *frame = (K22ModelAnimFrame *)CRenderEngine_AllocLevelMemory((u32)(vert_count * (s32)sizeof(K22ModelVertex) + 0x38));

    frame->min_x = K22_MODEL_BOUNDS_INIT;
    frame->max_x = -K22_MODEL_BOUNDS_INIT;
    frame->min_y = K22_MODEL_BOUNDS_INIT;
    frame->max_y = -K22_MODEL_BOUNDS_INIT;
    frame->min_z = K22_MODEL_BOUNDS_INIT;
    frame->max_z = -K22_MODEL_BOUNDS_INIT;

    if (model->first_frame_offset == 0) {
        model->first_frame_offset = (s32)((const u8 *)frame - (const u8 *)model);
    } else if (model->second_frame_offset == 0) {
        model->second_frame_offset = (s32)((const u8 *)frame - model->first_frame_offset - (const u8 *)model);
    }

    return frame;
}

const u8 *CAssetLoader_DecompressMdl8BitVertexFrame(const u8 *frame_data, s32 vert_count)
{
    K22ModelMetrics *metrics = (K22ModelMetrics *)(uintptr_t)g_ren_state_628;
    const K22Mdl8BitVertex *src_verts = (const K22Mdl8BitVertex *)(frame_data + 0x18);
    K22ModelAnimFrame *frame = CAssetLoader_AllocModelAnimationFrameBuffer(vert_count);
    s32 idx;

    for (idx = 0; idx < vert_count; ++idx) {
        K22ModelVertex *dst = &frame->verts[idx];
        f32 pos_x = (f32)src_verts[idx].x * metrics->scale[0] + metrics->origin[0];
        f32 pos_y = (f32)src_verts[idx].y * metrics->scale[1] + metrics->origin[1];
        f32 pos_z = (f32)src_verts[idx].z * metrics->scale[2] + metrics->origin[2];

        dst->normal_idx = clamp_normal_index((u32)src_verts[idx].normal_idx);
        dst->x = pos_x;
        dst->y = pos_y;
        dst->z = pos_z;
        update_frame_bounds(frame, pos_x, pos_y, pos_z);
    }

    copy_string_bytes(frame->name, (const char *)(frame_data + 0x08), K22_FRAME_NAME_LEN);
    CAssetLoader_LinkModelAnimationFrame(frame);
    return (const u8 *)(src_verts + vert_count);
}

const u8 *CAssetLoader_DecompressMdl16BitVertexFrame(const u8 *frame_data, s32 vert_count)
{
    K22ModelMetrics *metrics = (K22ModelMetrics *)(uintptr_t)g_ren_state_628;
    const K22Mdl16BitVertex *src_verts = (const K22Mdl16BitVertex *)(frame_data + 0x20);
    K22ModelAnimFrame *frame = CAssetLoader_AllocModelAnimationFrameBuffer(vert_count);
    s32 idx;

    for (idx = 0; idx < vert_count; ++idx) {
        K22ModelVertex *dst = &frame->verts[idx];
        f32 pos_x = (f32)src_verts[idx].x * metrics->scale[0] + metrics->origin[0];
        f32 pos_y = (f32)src_verts[idx].y * metrics->scale[1] + metrics->origin[1];
        f32 pos_z = (f32)src_verts[idx].z * metrics->scale[2] + metrics->origin[2];

        dst->normal_idx = clamp_normal_index((u32)(src_verts[idx].normal_idx & 0xFFU));
        dst->x = pos_x;
        dst->y = pos_y;
        dst->z = pos_z;
        update_frame_bounds(frame, pos_x, pos_y, pos_z);
    }

    copy_string_bytes(frame->name, (const char *)(frame_data + 0x10), K22_FRAME_NAME_LEN);
    CAssetLoader_LinkModelAnimationFrame(frame);
    return (const u8 *)(src_verts + vert_count);
}

const u8 *CAssetLoader_BuildHmpTerrainGridVertices(const u8 *frame_data, s32 width_verts, s32 height_verts)
{
    K22ModelMetrics *metrics = (K22ModelMetrics *)(uintptr_t)g_ren_state_628;
    const K22HmpGridVertex *src_verts = (const K22HmpGridVertex *)(frame_data + 0x20);
    K22ModelAnimFrame *frame = CAssetLoader_AllocModelAnimationFrameBuffer(width_verts * height_verts);
    K22ModelVertex *dst = frame->verts;
    f32 step_x;
    f32 step_y;
    f32 cur_y;
    s32 row;

    frame->min_x = metrics->origin[0];
    frame->min_y = metrics->origin[1];
    frame->min_z = metrics->origin[2];
    frame->max_x = metrics->scale[0] * K22_HMP_HEIGHT_SCALE_MAX + metrics->origin[0];
    frame->max_y = metrics->scale[1] * K22_HMP_HEIGHT_SCALE_MAX + metrics->origin[1];
    frame->max_z = metrics->scale[2] * K22_HMP_HEIGHT_SCALE_MAX + metrics->origin[2];

    step_x = (metrics->scale[0] * K22_HMP_HEIGHT_SCALE_MAX) / (f32)(width_verts - 1);
    step_y = (metrics->scale[1] * K22_HMP_HEIGHT_SCALE_MAX) / (f32)(height_verts - 1);
    cur_y = frame->max_y;

    for (row = 0; row < height_verts; ++row) {
        f32 cur_x = frame->min_x;
        s32 col;

        for (col = 0; col < width_verts; ++col) {
            dst->normal_idx = clamp_normal_index((u32)src_verts->normal_idx);
            dst->x = cur_x;
            dst->y = cur_y;
            dst->z = (f32)src_verts->z * metrics->scale[2] + metrics->origin[2];
            cur_x += step_x;
            src_verts += 1;
            dst += 1;
        }
        cur_y -= step_y;
    }

    copy_string_bytes(frame->name, (const char *)(frame_data + 0x10), K22_FRAME_NAME_LEN);
    CAssetLoader_LinkModelAnimationFrame(frame);
    return (const u8 *)src_verts;
}

void CAssetLoader_UploadSpriteFrameTextureToD3D(K22AssetDesc *asset, K22ModelBmap *bmap)
{
    u32 upload_flags = 0;

    if ((bmap->flags & K22_BMAP_FLAG_ALPHA) != 0) {
        upload_flags = K22_TEX_UPLOAD_ALPHA;
    } else if ((asset->flags & K22_ASSET_FLAG_FROM_BMAP) == 0) {
        upload_flags = K22_TEX_UPLOAD_NO_ALPHA;
    }

    if (*g_ack_mip_sprites != 0) {
        upload_flags |= K22_TEX_UPLOAD_MIPMAP;
    }
    if ((asset->flags & K22_ASSET_FLAG_NO_MIP) != 0) {
        upload_flags |= K22_TEX_UPLOAD_NO_MIP;
    }

    CRenderEngine_AllocManagedTextureAndTrackBytes(
        &bmap->d3dtex,
        bmap->pixels,
        bmap->width,
        bmap->height,
        bmap->bytespp << 3,
        0,
        upload_flags);
}

const u8 *CAssetLoader_LoadModelSkinPixelBuffer(const u8 *src_pixels, K22ModelBmap *skin)
{
    K22AssetDesc *asset = (K22AssetDesc *)(uintptr_t)g_ren_state_627;
    u32 byte_count;

    skin->id_or_invalid = 0xFFFFFFFFU;
    skin->owner_asset = asset;
    if ((skin->flags & K22_BMAP_FLAG_ALPHA) != 0) {
        asset->flags |= K22_ASSET_FLAG_ALPHA_CHANNEL;
    }

    byte_count = (u32)(skin->bytespp * skin->height * skin->width);
    if ((skin->flags & K22_BMAP_FLAG_COMPRESSED_DDS) != 0) {
        s32 signed_bytes = (s32)byte_count;
        byte_count = (u32)((signed_bytes >> 2) + signed_bytes + (signed_bytes >> 6) + (signed_bytes >> 4));
    }

    skin->pixels = (u8 *)CRenderEngine_AllocLevelMemory(byte_count);
    memcpy(skin->pixels, src_pixels, byte_count);
    return src_pixels + byte_count;
}

void CAssetLoader_UploadModelSkinTexturesToD3D(K22AssetDesc *asset, s32 force_no_alpha_flag)
{
    ModelLoaderK22ModelData *model = (ModelLoaderK22ModelData *)asset->data;
    K22ModelMetrics *metrics = &model->info;
    K22ModelBmap *skins;
    s32 idx;

    g_ren_state_627 = (u32)(uintptr_t)asset;
    g_ren_state_626 = (u32)(uintptr_t)model;
    g_ren_state_628 = (u32)(uintptr_t)metrics;

    skins = (K22ModelBmap *)((u8 *)model + model->skins_offset);
    for (idx = 0; idx < metrics->num_skins; ++idx) {
        K22ModelBmap *skin = &skins[idx];
        u32 skin_flags = skin->flags;
        u32 upload_flags = (asset->flags & K22_ASSET_FLAG_NO_MIP) << 20;

        skin->flags = skin_flags | K22_BMAP_FLAG_MANAGED_TEX;
        if ((skin_flags & K22_BMAP_FLAG_ALPHA) != 0) {
            upload_flags |= K22_TEX_UPLOAD_ALPHA;
        } else if (force_no_alpha_flag != 0) {
            upload_flags |= K22_TEX_UPLOAD_NO_ALPHA;
        }
        if ((skin_flags & K22_BMAP_FLAG_COMPRESSED_DDS) != 0) {
            upload_flags |= K22_TEX_UPLOAD_COMPRESSED;
        }

        CRenderEngine_AllocManagedTextureAndTrackBytes(
            &skin->d3dtex,
            skin->pixels,
            skin->width,
            skin->height,
            skin->bytespp << 3,
            0,
            upload_flags);
    }
}

void CAssetLoader_CreateSkyEntityFromLevelSkins(K22ModelBmap *sky_bmap)
{
    char *name_buf = (char *)sky_bmap;

    if (sky_bmap->height == sky_bmap->bytespp * 6) {
        AcknexTypesENTITY *sky_ent;
        memcpy(name_buf, "*skycube+6", 11);
        sky_ent = CWorldEntityMgr_CreateEntityFromModel(sky_bmap, 1);
        g_ren_state_24 = (u32)(uintptr_t)sky_ent;
        sky_ent->flags2 |= (s32)K22_SKY_CUBE_FLAGS2;
        sky_bmap->flags |= K22_ASSET_FLAG_ALPHA_CHANNEL;
        return;
    }

    if (sky_bmap->height == sky_bmap->bytespp * 2) {
        AcknexTypesENTITY *sky_ent;
        memcpy(name_buf, "*skydome+2", 11);
        sky_ent = CWorldEntityMgr_CreateEntityFromModel(sky_bmap, 1);
        g_ren_state_25 = (u32)(uintptr_t)sky_ent;
        sky_ent->flags2 |= (s32)K22_SKY_DOME_FLAGS2;
        sky_ent->intern1[0] = g_ack_sky_speed[0];
        sky_ent->intern1[1] = g_ack_sky_speed[1];
    }

    sky_bmap->flags |= K22_ASSET_FLAG_ALPHA_CHANNEL;
}

static s32 detect_model_version(const char *magic)
{
    if (strncmp("IDPO", magic, 4) == 0) {
        return 0;
    }
    if ((strncmp("MDL", magic, 3) == 0 || strncmp("HMP", magic, 3) == 0) &&
        magic[3] >= '2' && magic[3] <= '7') {
        return (s32)(magic[3] - '0');
    }
    return -1;
}

static void populate_legacy_skin_dimensions(ModelLoaderK22ModelData *model, const K22MdlFileHeader *mdl_hdr, const u8 *cursor, s32 model_version, s32 skin_idx, K22ModelBmap *skin, const u8 **pixels_out)
{
    if (model_version < 5) {
        skin->width = mdl_hdr->skin_width;
        skin->height = mdl_hdr->skin_height;
        model->info.primary_skin_width = mdl_hdr->skin_width;
        model->info.primary_skin_height = mdl_hdr->skin_height;
        *pixels_out = cursor + 4;
    } else {
        const s32 *dims = (const s32 *)(cursor + 4);
        skin->width = dims[0];
        skin->height = dims[1];
        if (skin_idx == 0) {
            model->info.primary_skin_width = skin->width;
            model->info.primary_skin_height = skin->height;
        }
        *pixels_out = cursor + 12;
    }
}

static const u8 *load_model_skins(K22AssetDesc *asset, ModelLoaderK22ModelData *model, K22Mdl7Reader *reader, const K22MdlFileHeader *mdl_hdr, const u8 *cursor, s32 model_version, s32 num_skins)
{
    K22ModelBmap *skins = (K22ModelBmap *)CRenderEngine_AllocLevelMemory((u32)(num_skins * (s32)sizeof(K22ModelBmap)));
    s32 skin_idx;

    model->skins_offset = (s32)((const u8 *)skins - (const u8 *)model);

    for (skin_idx = 0; skin_idx < num_skins; ++skin_idx) {
        K22ModelBmap *skin = &skins[skin_idx];
        const u8 *skin_pixels = NULL;
        u32 skin_type = 0;
        u32 skin_fmt;

        skin->d3dtex = NULL;

        if (model_version < 7) {
            skin_type = *(const u32 *)cursor;
            populate_legacy_skin_dimensions(model, mdl_hdr, cursor, model_version, skin_idx, skin, &skin_pixels);
        } else {
            u8 raw_skin_type = 0;
            u8 has_mips = 0;
            s32 fmt_unused = 0;

            if (crt_proc_005b67f0(reader, &raw_skin_type, NULL) == 0 ||
                (raw_skin_type & K22_MDL7_SKIN_INVALID_MASK) != 0) {
                Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
            }
            skin_type = (u32)raw_skin_type;
            crt_proc_005b6860(reader, &skin->width, &skin->height, &fmt_unused, &has_mips);
            if (skin_idx == 0) {
                model->info.primary_skin_width = skin->width;
                model->info.primary_skin_height = skin->height;
            }
            crt_proc_005b6920(reader, &skin_pixels, NULL, NULL, NULL);
        }

        skin_fmt = skin_type & K22_MDL_SKIN_FMT_MASK;
        if (skin_fmt < 4U) {
            skin->bytespp = (skin_fmt >= 2U) ? 2 : 1;
        } else if (skin_fmt == 4U) {
            skin->bytespp = 3;
        } else {
            skin->bytespp = 4;
        }

        skin->flags = (skin_fmt == 3U || skin_fmt == 5U) ? K22_BMAP_FLAG_ALPHA : 0U;
        if ((skin_type & K22_MDL_SKIN_DDS_FLAG) != 0) {
            skin->flags |= K22_BMAP_FLAG_COMPRESSED_DDS;
        }

        if (skin_fmt == 1U) {
            Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
        } else {
            cursor = CAssetLoader_LoadModelSkinPixelBuffer(skin_pixels, skin);
        }
    }

    return cursor;
}

static const u8 *load_model_triangles(ModelLoaderK22ModelData *model, K22Mdl7Reader *reader, const K22MdlFileHeader *mdl_hdr, const u8 *cursor, s32 model_version, u32 load_flags, s32 num_texverts, s32 terrain_x, s32 terrain_y)
{
    K22ModelTri *tris = (K22ModelTri *)CRenderEngine_AllocLevelMemory((u32)(model->info.num_tris << 5));
    f32 inv_pow2_w = (f32)(1.0 / (f64)(f32)CAcknexApp_RoundUpPowerOfTwo(model->info.primary_skin_width));
    f32 inv_pow2_h = (f32)(1.0 / (f64)(f32)CAcknexApp_RoundUpPowerOfTwo(model->info.primary_skin_height));
    f64 u_scale = (f64)((f32)model->info.primary_skin_width / (f32)CAcknexApp_RoundUpPowerOfTwo(model->info.primary_skin_width));
    f64 v_scale = (f64)((f32)model->info.primary_skin_height / (f32)CAcknexApp_RoundUpPowerOfTwo(model->info.primary_skin_height));
    s32 tri_count = model->info.num_tris;
    s32 tri_idx;

    model->tris_offset = (s32)((const u8 *)tris - (const u8 *)model);

    if (model_version >= 7) {
        f32 *uv_pool = (f32 *)CRenderEngine_AllocRenderScratchBuffer((u32)(num_texverts * 8));
        s32 uv_idx;

        for (uv_idx = 0; uv_idx < num_texverts; ++uv_idx) {
            f32 raw_u = 0.0f;
            f32 raw_v = 0.0f;
            crt_proc_005b6a30(reader, &raw_u, &raw_v);
            uv_pool[uv_idx * 2] = (f32)((f64)raw_u * u_scale);
            uv_pool[uv_idx * 2 + 1] = (f32)((f64)raw_v * v_scale);
        }

        for (tri_idx = 0; tri_idx < tri_count; ++tri_idx) {
            u32 vert0 = 0;
            u32 vert1 = 0;
            u32 vert2 = 0;
            s32 uv0 = 0;
            s32 uv1 = 0;
            s32 uv2 = 0;

            crt_proc_005b6a80(reader, &vert0, &vert1, &vert2, &uv0, &uv1, &uv2);
            tris[tri_idx].vert_indices[0] = (u16)vert0;
            tris[tri_idx].vert_indices[1] = (u16)vert1;
            tris[tri_idx].vert_indices[2] = (u16)vert2;
            tris[tri_idx].u[0] = uv_pool[uv0 * 2];
            tris[tri_idx].v[0] = uv_pool[uv0 * 2 + 1];
            tris[tri_idx].u[1] = uv_pool[uv1 * 2];
            tris[tri_idx].v[1] = uv_pool[uv1 * 2 + 1];
            tris[tri_idx].u[2] = uv_pool[uv2 * 2];
            tris[tri_idx].v[2] = uv_pool[uv2 * 2 + 1];
        }
        return cursor;
    }

    if ((load_flags & K22_LOAD_MODE_TERRAIN) != 0) {
        const u8 *grid_frames_base = cursor + mdl_hdr->num_texverts * (s32)sizeof(K22Mdl5TexCoord);
        f64 half_u = (f64)inv_pow2_w * 0.5;
        f64 half_v = (f64)inv_pow2_h * 0.5;
        s32 cells_x = terrain_x - 1;
        s32 cells_y = terrain_y - 1;
        f64 step_u = (u_scale - (f64)inv_pow2_w) / (f64)cells_x;
        f64 step_v = (v_scale - (f64)inv_pow2_h) / (f64)cells_y;
        K22ModelTri *tri_dst = tris;
        u16 base_vert = 0;
        s32 row;

        for (row = 0; row < cells_y; ++row) {
            f32 v_top = (f32)((f64)row * step_v + half_v);
            f32 v_bot = v_top + (f32)step_v;
            s32 col;

            for (col = 0; col < cells_x; ++col) {
                f32 u_left = (f32)((f64)col * step_u + half_u);
                f32 u_right = u_left + (f32)step_u;
                u16 next_row_vert = (u16)(base_vert + (u16)terrain_x);

                tri_dst[0].vert_indices[0] = base_vert;
                tri_dst[0].vert_indices[1] = (u16)(base_vert + 1);
                tri_dst[0].vert_indices[2] = next_row_vert;
                tri_dst[0].u[0] = u_left;
                tri_dst[0].v[0] = v_top;
                tri_dst[0].u[1] = u_right;
                tri_dst[0].v[1] = v_top;
                tri_dst[0].u[2] = u_left;
                tri_dst[0].v[2] = v_bot;

                tri_dst[1].vert_indices[0] = (u16)(base_vert + 1);
                tri_dst[1].vert_indices[1] = (u16)(next_row_vert + 1);
                tri_dst[1].vert_indices[2] = next_row_vert;
                tri_dst[1].u[0] = u_right;
                tri_dst[1].v[0] = v_top;
                tri_dst[1].u[1] = u_right;
                tri_dst[1].v[1] = v_bot;
                tri_dst[1].u[2] = u_left;
                tri_dst[1].v[2] = v_bot;

                tri_dst += 2;
                base_vert += 1;
            }
            base_vert += 1;
        }
        return grid_frames_base + mdl_hdr->num_tris * (s32)sizeof(K22Mdl5Tri);
    }

    if (model_version < 3) {
        const K22MdlLegacyTexVert *texverts = (const K22MdlLegacyTexVert *)cursor;
        const K22MdlLegacyTri *legacy_tris = (const K22MdlLegacyTri *)(texverts + model->info.num_verts);

        for (tri_idx = 0; tri_idx < tri_count; ++tri_idx) {
            s32 corner;
            for (corner = 0; corner < 3; ++corner) {
                s32 vert_idx = legacy_tris[tri_idx].vert_indices[corner];
                f32 u_coord = (f32)texverts[vert_idx].s * inv_pow2_w;
                f32 v_coord = (f32)texverts[vert_idx].t * inv_pow2_h;

                if (legacy_tris[tri_idx].facesfront == 0 && texverts[vert_idx].onseam != 0) {
                    u_coord += (f32)(u_scale * 0.5);
                }
                tris[tri_idx].vert_indices[corner] = (u16)vert_idx;
                tris[tri_idx].u[corner] = u_coord;
                tris[tri_idx].v[corner] = v_coord;
            }
        }
        return (const u8 *)(legacy_tris + tri_count);
    }

    {
        const K22Mdl5TexCoord *texcoords = (const K22Mdl5TexCoord *)cursor;
        const K22Mdl5Tri *mdl5_tris = (const K22Mdl5Tri *)(cursor + num_texverts * (s32)sizeof(K22Mdl5TexCoord));

        for (tri_idx = 0; tri_idx < tri_count; ++tri_idx) {
            s32 corner;
            for (corner = 0; corner < 3; ++corner) {
                u16 uv_idx = mdl5_tris[tri_idx].uv_indices[corner];
                tris[tri_idx].vert_indices[corner] = mdl5_tris[tri_idx].vert_indices[corner];
                tris[tri_idx].u[corner] = (f32)texcoords[uv_idx].s * inv_pow2_w;
                tris[tri_idx].v[corner] = (f32)texcoords[uv_idx].t * inv_pow2_h;
            }
        }
        return (const u8 *)(mdl5_tris + tri_count);
    }
}

static void build_dedup_uv_table(K22AssetDesc *asset, ModelLoaderK22ModelData *model)
{
    s32 tri_count = model->info.num_tris;
    s32 vert_count = model->info.num_verts;
    u16 *remap_out;
    u16 *orig_out;
    K22ModelUvEntry *uv_table = (K22ModelUvEntry *)(uintptr_t)g_ent_state_105;
    K22ModelTri *tris = (K22ModelTri *)((u8 *)model + model->tris_offset);
    s32 next_uv_vert = vert_count;
    s32 tri_idx;
    K22ModelUvEntry *final_entries;

    if (tri_count >= K22_MAX_MODEL_VERTS || vert_count >= K22_MAX_SKIN_VERTS_LEGACY) {
        Acknex_ErrorDispatch_Error(K22_ERR_TOO_MANY_TRIS, asset->name, 0);
    }

    remap_out = (u16 *)CRenderEngine_AllocLevelMemory((u32)(tri_count * 6));
    model->uv_remap_indices = remap_out;
    orig_out = (u16 *)CRenderEngine_AllocLevelMemory((u32)(tri_count * 6));
    model->orig_indices = orig_out;

    memset(uv_table, 0, K22_UV_HASH_CLEAR_DWORDS * sizeof(u32));

    for (tri_idx = 0; tri_idx < tri_count; ++tri_idx) {
        s32 corner;
        for (corner = 0; corner < 3; ++corner) {
            u16 vert_idx = tris[tri_idx].vert_indices[corner];
            u32 slot_idx = (u32)vert_idx;
            f32 tri_u = tris[tri_idx].u[corner];
            f32 tri_v = tris[tri_idx].v[corner];

            if (orig_out != NULL) {
                *orig_out = vert_idx;
                orig_out += 1;
            }

            while (uv_table[slot_idx].tri_corner_tag != 0) {
                if (uv_table[slot_idx].u == tri_u && uv_table[slot_idx].v == tri_v) {
                    break;
                }
                if (uv_table[slot_idx].next_dup_idx == 0) {
                    if (next_uv_vert >= K22_MAX_MODEL_VERTS) {
                        Acknex_ErrorDispatch_Error(K22_ERR_TOO_MANY_TRIS, asset->name, 0);
                    }
                    uv_table[slot_idx].next_dup_idx = (u32)next_uv_vert & 0xFFFFU;
                    slot_idx = (u32)next_uv_vert;
                    next_uv_vert += 1;
                    break;
                }
                slot_idx = uv_table[slot_idx].next_dup_idx & 0xFFFFU;
            }

            if (uv_table[slot_idx].tri_corner_tag == 0) {
                uv_table[slot_idx].u = tri_u;
                uv_table[slot_idx].v = tri_v;
                uv_table[slot_idx].tri_corner_tag = (u32)(corner + 1 + tri_idx * 4);
            }

            *remap_out = (u16)slot_idx;
            remap_out += 1;
        }
    }

    model->num_uv_verts = next_uv_vert;
    final_entries = (K22ModelUvEntry *)CRenderEngine_AllocLevelMemory((u32)(next_uv_vert << 4));
    model->uv_entries = final_entries;
    memcpy(final_entries, uv_table, (size_t)next_uv_vert * sizeof(K22ModelUvEntry));
}

static void load_mdl7_frames_and_bones(ModelLoaderK22ModelData *model, K22Mdl7Reader *reader, s32 num_verts, s32 num_frames)
{
    K22ModelVertex *base_verts = (K22ModelVertex *)CRenderEngine_AllocRenderScratchBuffer((u32)(num_verts * (s32)sizeof(K22ModelVertex)));
    s32 vert_idx;
    s32 frame_idx;

    model->info.num_frames = 0;

    for (vert_idx = 0; vert_idx < num_verts; ++vert_idx) {
        u32 bone_idx = 0;
        u32 normal_idx = 0;

        crt_proc_005b6b10(reader, &base_verts[vert_idx].x, &base_verts[vert_idx].y, &base_verts[vert_idx].z, &bone_idx, &normal_idx);
        base_verts[vert_idx].bone_idx = (u16)bone_idx;
        base_verts[vert_idx].normal_idx = (u16)normal_idx;
    }

    for (frame_idx = 0; frame_idx < num_frames; ++frame_idx) {
        s32 delta_count = 0;
        s32 bone_count = 0;
        char frame_name[20];

        crt_proc_005b6bb0(reader, &delta_count, &bone_count, frame_name);

        if (delta_count != 0 || bone_count == 0 || frame_idx == 0) {
            if (model->num_bone_frames == 0) {
                K22ModelAnimFrame *frame = (K22ModelAnimFrame *)CRenderEngine_AllocLevelMemory((u32)(num_verts * (s32)sizeof(K22ModelVertex) + 0x38));
                s32 delta_idx;

                frame->min_x = K22_MODEL_BOUNDS_INIT;
                frame->max_x = -K22_MODEL_BOUNDS_INIT;
                frame->min_y = K22_MODEL_BOUNDS_INIT;
                frame->max_y = -K22_MODEL_BOUNDS_INIT;
                frame->min_z = K22_MODEL_BOUNDS_INIT;
                frame->max_z = -K22_MODEL_BOUNDS_INIT;

                if (model->first_frame_offset == 0) {
                    model->first_frame_offset = (s32)((const u8 *)frame - (const u8 *)model);
                } else if (model->second_frame_offset == 0) {
                    model->second_frame_offset = (s32)((const u8 *)frame - model->first_frame_offset - (const u8 *)model);
                }

                memcpy(frame->verts, base_verts, (size_t)num_verts * sizeof(K22ModelVertex));

                if (bone_count != 0 && frame_idx == 0) {
                    copy_string_bytes(frame->name, "_base", K22_FRAME_NAME_LEN);
                } else {
                    copy_string_bytes(frame->name, frame_name, K22_FRAME_NAME_LEN);
                }
                CAssetLoader_LinkModelAnimationFrame(frame);
                model->info.num_frames += 1;

                for (delta_idx = 0; delta_idx < delta_count; ++delta_idx) {
                    s32 target_vert = 0;
                    f32 delta_x = 0.0f;
                    f32 delta_y = 0.0f;
                    f32 delta_z = 0.0f;
                    u32 dnormal = 0;

                    crt_proc_005b6c30(reader, &target_vert, &delta_x, &delta_y, &delta_z, &dnormal);
                    frame->verts[target_vert].x = delta_x;
                    frame->verts[target_vert].y = delta_y;
                    frame->verts[target_vert].z = delta_z;
                    frame->verts[target_vert].normal_idx = (u16)dnormal;
                }

                for (vert_idx = 0; vert_idx < num_verts; ++vert_idx) {
                    update_frame_bounds(frame, frame->verts[vert_idx].x, frame->verts[vert_idx].y, frame->verts[vert_idx].z);
                }
            } else {
                s32 skip_idx;
                for (skip_idx = 0; skip_idx < delta_count; ++skip_idx) {
                    s32 scratch_vert = 0;
                    f32 scratch_x = 0.0f;
                    f32 scratch_y = 0.0f;
                    f32 scratch_z = 0.0f;
                    u32 scratch_norm = 0;
                    crt_proc_005b6c30(reader, &scratch_vert, &scratch_x, &scratch_y, &scratch_z, &scratch_norm);
                }
            }
        }

        if (bone_count != 0) {
            K22ModelAnimFrame *bone_frame = (K22ModelAnimFrame *)CRenderEngine_AllocLevelMemory((u32)(bone_count * (s32)sizeof(K22ModelBoneTransform) + 0x38));
            K22ModelBoneTransform *bone_xforms = (K22ModelBoneTransform *)&bone_frame->verts[0];
            s32 bone_idx;

            bone_frame->bone_count = bone_count;
            copy_string_bytes(bone_frame->name, frame_name, K22_FRAME_NAME_LEN);
            CAssetLoader_LinkModelAnimationFrame(bone_frame);
            model->num_bone_frames += 1;
            if (model->first_bone_frame_offset == 0) {
                model->first_bone_frame_offset = (s32)((const u8 *)bone_frame - (const u8 *)model);
            }

            for (bone_idx = 0; bone_idx < bone_count; ++bone_idx) {
                f32 mat_buf[16];
                s32 target_bone = 0;
                crt_proc_005b6ce0(reader, &target_bone, mat_buf);
                bone_xforms[bone_idx].bone_index = target_bone;
                memcpy(bone_xforms[bone_idx].matrix, mat_buf, sizeof(mat_buf));
            }
        }
    }

    crt_proc_005b65d0(reader);
}

void CAssetLoader_LoadMdlOrHmpModelAsset(K22AssetDesc *asset, const void *file_data, u32 load_flags)
{
    K22Mdl7Reader reader;
    const K22MdlFileHeader *mdl_hdr = (const K22MdlFileHeader *)file_data;
    ModelLoaderK22ModelData *model;
    K22ModelAnimFrame *first_frame;
    const u8 *cursor = NULL;
    s32 model_version;
    s32 terrain_x = 1;
    s32 terrain_y = 1;
    s32 num_texverts = 0;
    s32 num_verts = 0;
    s32 num_frames = 0;
    s32 num_skins = 0;
    s32 num_tris = 0;
    s32 axis;
    s32 frame_idx;

    crt_proc_005b64e0(&reader);
    CRenderEngine_GetDynamicBufferSize();

    model_version = detect_model_version(mdl_hdr->magic);
    if (model_version < 0) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
        crt_proc_005b65d0(&reader);
        return;
    }

    g_vfs_state_3 = (u32)model_version;
    g_ren_state_627 = (u32)(uintptr_t)asset;
    model = (ModelLoaderK22ModelData *)CRenderEngine_AllocLevelMemory((u32)sizeof(ModelLoaderK22ModelData));
    g_ren_state_626 = (u32)(uintptr_t)model;
    asset->data = model;
    g_ren_state_628 = (u32)(uintptr_t)&model->info;
    model->metrics_offset = (s32)((const u8 *)&model->info - (const u8 *)model);

    if (model_version < 7) {
        if ((load_flags & K22_LOAD_MODE_TERRAIN) != 0) {
            asset->flags |= K22_ASSET_FLAG_TERRAIN;
        } else {
            asset->flags |= K22_ASSET_FLAG_MODEL;
        }

        num_texverts = (model_version < 3) ? (mdl_hdr->num_verts * 2) : mdl_hdr->num_texverts;
        num_frames = mdl_hdr->num_frames;
        num_verts = mdl_hdr->num_verts;

        if ((load_flags & K22_LOAD_MODE_TERRAIN) != 0) {
            if (mdl_hdr->terrain_params[2] < 2.0f) {
                Acknex_ErrorDispatch_Error(K22_ERR_BAD_TERRAIN_GRID, asset->name, 0);
            }
            terrain_x = (s32)mdl_hdr->terrain_params[2];
            terrain_y = num_verts / terrain_x;
            num_tris = (terrain_y * 2 - 2) * (terrain_x - 1);
            num_skins = mdl_hdr->num_skins;
        } else {
            num_tris = mdl_hdr->num_tris;
            if (num_tris < 1) {
                Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
            }
            if (num_texverts < 1) {
                Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
            }
            num_skins = mdl_hdr->num_skins;
        }
    } else {
        s32 num_bones = 0;
        void *mesh_list = NULL;
        s32 mesh_count = 0;
        void *extra_a = NULL;
        void *extra_b = NULL;

        if (crt_proc_005b6580(&reader, file_data) < 0) {
            Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
        }
        asset->flags |= K22_ASSET_FLAG_MODEL;

        crt_proc_005b6630(&reader, &num_bones, &mesh_list, &mesh_count, &extra_a, &extra_b);
        if (num_bones != 0) {
            K22ModelBone *bones = (K22ModelBone *)CRenderEngine_AllocLevelMemory((u32)(num_bones * (s32)sizeof(K22ModelBone)));
            s32 bone_idx;

            model->bones_offset = (s32)((const u8 *)bones - (const u8 *)model);
            model->num_bones = num_bones;
            for (bone_idx = 0; bone_idx < num_bones; ++bone_idx) {
                s32 parent_idx = 0;
                if (crt_proc_005b6680(&reader, &parent_idx, &bones[bone_idx].x, &bones[bone_idx].y, &bones[bone_idx].flags, bones[bone_idx].name) == 0) {
                    Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
                }
                bones[bone_idx].parent_index = parent_idx;
            }
        }

        if (mesh_list == NULL) {
            Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
        } else {
            u8 mesh_type = 0;
            u32 mesh_hdr_val = 0;
            if (crt_proc_005b6730(&reader, &mesh_type, &mesh_hdr_val, NULL) == 0 || mesh_type != 1U) {
                Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
            }
            crt_proc_005b67a0(&reader, &num_skins, &num_texverts, &num_tris, &num_verts, &num_frames);
        }
    }

    model->info.num_skins = num_skins;
    model->num_skins = num_skins;
    model->info.num_verts = num_verts;
    model->info.num_tris = num_tris;
    model->info.num_frames = num_frames;

    if (num_verts < 1 || num_verts >= K22_MAX_MODEL_VERTS ||
        num_skins < 1 || num_skins > K22_MAX_MODEL_SKINS ||
        num_frames < 1 || num_frames > K22_MAX_MODEL_FRAMES ||
        model->num_bones > K22_MAX_MODEL_BONES) {
        Acknex_ErrorDispatch_Error(K22_ERR_BAD_MODEL_DATA, asset->name, 0);
    }

    if (model_version < 7) {
        for (axis = 0; axis < 3; ++axis) {
            model->info.origin[axis] = mdl_hdr->origin[axis];
            model->info.scale[axis] = (mdl_hdr->scale[axis] == 0.0f) ? 1.0f : mdl_hdr->scale[axis];
        }
        model->info.skin_width = mdl_hdr->skin_width;
        model->info.skin_height = mdl_hdr->skin_height;
        if ((load_flags & K22_LOAD_MODE_TERRAIN) != 0) {
            model->terrain_verts_y = terrain_y;
            model->terrain_verts_x = terrain_x;
        }
        cursor = (const u8 *)(mdl_hdr + 1);
    }

    cursor = load_model_skins(asset, model, &reader, mdl_hdr, cursor, model_version, num_skins);
    cursor = load_model_triangles(model, &reader, mdl_hdr, cursor, model_version, load_flags, num_texverts, terrain_x, terrain_y);
    build_dedup_uv_table(asset, model);

    model->first_frame_offset = 0;
    model->second_frame_offset = 0;
    model->num_frames = 0;
    g_vfs_state_4 = 0;

    if (model_version < 7) {
        for (frame_idx = 0; frame_idx < num_frames; ++frame_idx) {
            s32 frame_type = *(const s32 *)cursor;

            if (frame_type == 0) {
                cursor = CAssetLoader_DecompressMdl8BitVertexFrame(cursor + 4, model->info.num_verts);
            } else if ((load_flags & K22_LOAD_MODE_TERRAIN) != 0 && model_version >= 5) {
                cursor = CAssetLoader_BuildHmpTerrainGridVertices(cursor + 4, terrain_x, terrain_y);
            } else if (frame_type == 2) {
                cursor = CAssetLoader_DecompressMdl16BitVertexFrame(cursor + 4, model->info.num_verts);
            } else {
                s32 group_count = ((const s32 *)cursor)[1];
                s32 sub_idx;

                cursor += group_count * 4 + 0x10;
                for (sub_idx = 0; sub_idx < group_count; ++sub_idx) {
                    cursor = CAssetLoader_DecompressMdl8BitVertexFrame(cursor, model->info.num_verts);
                }
            }
        }
    } else {
        load_mdl7_frames_and_bones(model, &reader, num_verts, num_frames);
    }

    first_frame = (K22ModelAnimFrame *)((u8 *)model + model->first_frame_offset);
    asset->min_x = first_frame->min_x;
    asset->min_y = first_frame->min_y;
    asset->min_z = first_frame->min_z;
    asset->max_x = first_frame->max_x;
    asset->max_y = first_frame->max_y;
    asset->max_z = first_frame->max_z;
    asset->num_frames = model->info.num_frames;

    for (frame_idx = 0; frame_idx < model->info.num_frames; ++frame_idx) {
        CRenderEngine_ComputeModelFrameVertexNormals((K22AssetDesc *)(uintptr_t)g_ren_state_627, frame_idx);
    }

    if (g_ent_state_113 != 0) {
        CAssetLoader_UploadModelSkinTexturesToD3D((K22AssetDesc *)(uintptr_t)g_ren_state_627, 0);
    }

    crt_proc_005b65d0(&reader);
}

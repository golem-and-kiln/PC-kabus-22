/* Implements sprite billboard orientation, frustum clipping, and untiled/tiled panoramic sky rendering. */
#include "render/sky_fog_ops.h"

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

static void project_sky_tile_vertex(
    K22SkyOpsD3dVertex *out_vert,
    f32 grid_u,
    f32 grid_v,
    f32 tex_u_px,
    f32 tex_v_px,
    f32 inv_w,
    f32 inv_h)
{
    f32 delta_u = grid_u - read_state_f32(&g_ren_state_180);
    f32 delta_v = grid_v - read_state_f32(&g_ren_state_181);
    f32 jac_00 = read_state_f32(&g_ren_state_169);
    f32 jac_01 = read_state_f32(&g_ren_state_170);
    f32 jac_10 = read_state_f32(&g_ren_state_171);
    f32 jac_11 = read_state_f32(&g_ren_state_172);
    f32 center_x = (f32)(s32)g_ren_state_580;
    f32 center_y = (f32)(s32)g_ren_state_581;

    out_vert->sx = delta_v * jac_00 + delta_u * jac_11 + center_x;
    out_vert->sy = (delta_v * jac_01 - delta_u * jac_10) + center_y;
    out_vert->sz = read_state_f32(&g_ren_state_176);
    out_vert->rhw = 1.0f;
    out_vert->diffuse = g_ren_state_174;
    out_vert->specular = 0U;
    out_vert->tu0 = tex_u_px * inv_w;
    out_vert->tv0 = tex_v_px * inv_h;
}

/* Orients a sprite quad in hardware or software space, clips it against frustum planes, and renders it. */
void CRenderEngine_OrientClipAndRenderSpriteEntity(void)
{
    K22SkyOpsAssetDesc *asset;
    K22SkyOpsSkinFrame *frame;
    K22SkyOpsEntity *entity;
    const f32 *eye_dir_f = (const f32 *)(const void *)g_view_eye_dir;
    const K22Vec3f *view_basis = (const K22Vec3f *)(const void *)&g_ren_state_134;
    K22Vec3f *sprite_up = (K22Vec3f *)(void *)&g_ren_state_319;
    K22Vec3f *sprite_right = (K22Vec3f *)(void *)&g_ren_state_322;
    K22Vec3f *sprite_normal = (K22Vec3f *)(void *)&g_ren_state_325;
    K22SkyOpsClipScreenVert *screen_verts = (K22SkyOpsClipScreenVert *)(void *)&g_ren_state_375;
    K22SkyOpsClipWorldVert *pingpong_bufs = (K22SkyOpsClipWorldVert *)(void *)&g_ren_state_333;
    const K22SkyOpsFrustumPlane *frustum_planes = (const K22SkyOpsFrustumPlane *)(const void *)&g_ren_state_405;
    const K22Vec3f *rel_eye_pos = (const K22Vec3f *)(const void *)&g_ren_state_475;
    const K22Vec3f *entity_pos = (const K22Vec3f *)(const void *)&g_ren_state_469;
    const K22Vec3f *cam_pos = (const K22Vec3f *)(const void *)&g_ren_state_458;
    f32 tex_w;
    f32 tex_h;
    f32 half_w;
    f32 half_h;
    f32 neg_half_w;
    f32 neg_half_h;
    f32 right_pos_scale;
    f32 right_neg_scale;
    f32 facing_dot;
    f32 max_rhw;
    f32 scale_x;
    f32 scale_y;
    f32 center_x;
    f32 center_y;
    K22Vec3f vec_r_pos;
    K22Vec3f vec_r_neg;
    K22Vec3f vec_u_pos;
    K22Vec3f vec_u_neg;
    K22SkyOpsClipWorldVert *clipped_src;
    s32 flip_u;
    s32 vert_count;
    s32 plane_idx;
    s32 index;

    if (Acknex_ResolveActiveEntityLODMesh() == NULL) {
        return;
    }

    asset = (K22SkyOpsAssetDesc *)(uintptr_t)g_ren_state_482;
    frame = CRenderEngine_SelectSkinFrameTexture(asset->skin_table);
    g_ren_state_318 = (u32)(uintptr_t)frame;

    entity = (K22SkyOpsEntity *)(uintptr_t)g_bsp_state_43;
    tex_w = (f32)frame->width;
    tex_h = (f32)frame->height;
    half_w = tex_w * entity->scale.x * 0.5f;
    neg_half_w = -half_w;
    half_h = tex_h * entity->scale.y * 0.5f;
    neg_half_h = -half_h;

    if (*g_ack_d3d_transform != 0) {
        K22SkyOpsD3dDevice9 *primary_device = *(K22SkyOpsD3dDevice9 **)(void *)&g_ren_state_34;
        const K22Mat4x4 *d3d_world;

        if ((entity->render_flags & K22_SPRITE_FLAG_ORIENTED) == 0U ||
            (entity->render_flags & K22_SPRITE_FLAG_FACING) != 0U) {
            if ((entity->eflags2 & K22_SPRITE_EFLAGS2_KEEP_ANGLES) == 0U) {
                entity->angles_deg.x = eye_dir_f[0] + 180.0f;
                if ((entity->render_flags & K22_SPRITE_FLAG_FACING) == 0U) {
                    entity->angles_deg.y = 0.0f;
                } else {
                    entity->angles_deg.y = -CMath_GetRandomSignedAngleDeg(eye_dir_f[1]);
                }
            } else {
                entity->angles_deg.x += 180.0f;
            }
        }

        d3d_world = CRenderEngine_BuildWorldMatrixFromPosAnglesScale(entity_pos, &entity->angles_deg, NULL, 0);
        primary_device->lpVtbl->SetTransform(primary_device, K22_D3DTS_WORLD, d3d_world);

        memset(screen_verts, 0, sizeof(K22SkyOpsClipScreenVert) * 4U);
        screen_verts[0].y = neg_half_w;
        screen_verts[0].z = half_h;
        screen_verts[0].u = 0.0f;
        screen_verts[0].v = 0.0f;

        screen_verts[1].y = half_w;
        screen_verts[1].z = half_h;
        screen_verts[1].u = tex_w;
        screen_verts[1].v = 0.0f;

        screen_verts[2].y = half_w;
        screen_verts[2].z = neg_half_h;
        screen_verts[2].u = tex_w;
        screen_verts[2].v = tex_h;

        screen_verts[3].y = neg_half_w;
        screen_verts[3].z = neg_half_h;
        screen_verts[3].u = 0.0f;
        screen_verts[3].v = tex_h;

        g_ren_state_316 = 4;
        *(K22SkyOpsClipScreenVert **)(void *)&g_ren_state_317 = screen_verts;

        if (frame->d3d_tex_desc == NULL) {
            CAssetLoader_UploadSpriteFrameTextureToD3D(asset, frame);
        }
        CRenderEngine_ComputeEntityAmbientBrightness();
        *g_ack_num_visents += (s32)ACKNEX_FIXED_SCALE_F;
        CRenderEngine_RenderHardwareSpriteQuad();
        return;
    }

    if ((entity->render_flags & K22_SPRITE_FLAG_FACING) != 0U) {
        if (entity->angles_deg.z == 0.0f) {
            sprite_right->x = -view_basis[1].x;
            sprite_right->y = -view_basis[1].y;
            sprite_right->z = -view_basis[1].z;
            sprite_up->x = view_basis[2].x;
            sprite_up->y = view_basis[2].y;
            sprite_up->z = view_basis[2].z;
            sprite_normal->x = -view_basis[0].x;
            sprite_normal->y = -view_basis[0].y;
            sprite_normal->z = -view_basis[0].z;
        } else {
            f32 roll_rad = entity->angles_deg.z * K22_SPRITE_DEG_TO_RAD;
            f32 cos_roll = CMath_MathCos(roll_rad);
            f32 sin_roll = CMath_MathSin(roll_rad);

            sprite_up->x = view_basis[2].x * cos_roll + view_basis[1].x * sin_roll;
            sprite_up->y = view_basis[2].y * cos_roll + view_basis[1].y * sin_roll;
            sprite_up->z = view_basis[2].z * cos_roll + view_basis[1].z * sin_roll;

            sprite_right->x = view_basis[2].x * sin_roll - view_basis[1].x * cos_roll;
            sprite_right->y = view_basis[2].y * sin_roll - view_basis[1].y * cos_roll;
            sprite_right->z = view_basis[2].z * sin_roll - view_basis[1].z * cos_roll;

            sprite_normal->x = -view_basis[0].x;
            sprite_normal->y = -view_basis[0].y;
            sprite_normal->z = -view_basis[0].z;
        }
    } else if ((entity->render_flags & K22_SPRITE_FLAG_ORIENTED) != 0U) {
        if ((entity->render_flags & K22_SPRITE_FLAG_ROT_DIRTY) != 0U) {
            Acknex_BuildRotationMatrix3x3FromEulerDeg(&entity->angles_deg, &entity->rot_matrix);
            entity->render_flags &= ~K22_SPRITE_FLAG_ROT_DIRTY;
        }
        sprite_up->x = entity->rot_matrix.m[2][0];
        sprite_up->y = entity->rot_matrix.m[2][1];
        sprite_up->z = entity->rot_matrix.m[2][2];
        sprite_right->x = entity->rot_matrix.m[1][0];
        sprite_right->y = entity->rot_matrix.m[1][1];
        sprite_right->z = entity->rot_matrix.m[1][2];
        sprite_normal->x = entity->rot_matrix.m[0][0];
        sprite_normal->y = entity->rot_matrix.m[0][1];
        sprite_normal->z = entity->rot_matrix.m[0][2];
    } else {
        if (view_basis[0].z > 0.999f || view_basis[0].z < -0.999f) {
            return;
        }
        sprite_up->x = 0.0f;
        sprite_up->y = 0.0f;
        sprite_up->z = 1.0f;
        sprite_right->x = view_basis[0].y;
        sprite_right->y = -view_basis[0].x;
        sprite_right->z = 0.0f;
        CMath_VecNormalize(sprite_right);
        sprite_normal->x = -sprite_right->y;
        sprite_normal->y = sprite_right->x;
        sprite_normal->z = 0.0f;
    }

    facing_dot =
        rel_eye_pos->z * sprite_normal->z +
        rel_eye_pos->y * sprite_normal->y +
        rel_eye_pos->x * sprite_normal->x;

    flip_u = 0;
    right_pos_scale = half_w;
    right_neg_scale = neg_half_w;
    if ((entity->render_flags & K22_SPRITE_FLAG_ONE_SIDED) != 0U) {
        if (facing_dot >= 0.0f) {
            return;
        }
    } else if (facing_dot >= 0.0f) {
        flip_u = 1;
        right_pos_scale = neg_half_w;
        right_neg_scale = half_w;
    }

    CMath_VecScale(sprite_right, &vec_r_pos, right_pos_scale);
    CMath_VecScale(sprite_up, &vec_u_pos, half_h);
    CMath_VecScale(sprite_right, &vec_r_neg, right_neg_scale);
    CMath_VecScale(sprite_up, &vec_u_neg, neg_half_h);

    pingpong_bufs[0].pos.x = entity_pos->x + vec_r_neg.x + vec_u_pos.x;
    pingpong_bufs[0].pos.y = entity_pos->y + vec_r_neg.y + vec_u_pos.y;
    pingpong_bufs[0].pos.z = entity_pos->z + vec_r_neg.z + vec_u_pos.z;

    pingpong_bufs[1].pos.x = entity_pos->x + vec_r_pos.x + vec_u_pos.x;
    pingpong_bufs[1].pos.y = entity_pos->y + vec_r_pos.y + vec_u_pos.y;
    pingpong_bufs[1].pos.z = entity_pos->z + vec_r_pos.z + vec_u_pos.z;

    pingpong_bufs[2].pos.x = (entity_pos->x + vec_u_neg.x) + vec_r_pos.x;
    pingpong_bufs[2].pos.y = (entity_pos->y + vec_u_neg.y) + vec_r_pos.y;
    pingpong_bufs[2].pos.z = (entity_pos->z + vec_u_neg.z) + vec_r_pos.z;

    pingpong_bufs[3].pos.x = (entity_pos->x + vec_u_neg.x) + vec_r_neg.x;
    pingpong_bufs[3].pos.y = (entity_pos->y + vec_u_neg.y) + vec_r_neg.y;
    pingpong_bufs[3].pos.z = (entity_pos->z + vec_u_neg.z) + vec_r_neg.z;

    if (flip_u == 0) {
        pingpong_bufs[0].u = 0.0f;
        pingpong_bufs[1].u = tex_w;
        pingpong_bufs[2].u = tex_w;
        pingpong_bufs[3].u = 0.0f;
    } else {
        pingpong_bufs[0].u = tex_w;
        pingpong_bufs[1].u = 0.0f;
        pingpong_bufs[2].u = 0.0f;
        pingpong_bufs[3].u = tex_w;
    }
    pingpong_bufs[0].v = 0.0f;
    pingpong_bufs[1].v = 0.0f;
    pingpong_bufs[2].v = tex_h;
    pingpong_bufs[3].v = tex_h;

    vert_count = 4;
    g_ren_state_276 = 0;
    for (plane_idx = 0; plane_idx < K22_SPRITE_CLIP_PLANE_COUNT; plane_idx++) {
        vert_count = Acknex_ClipPolygonVerticesAgainstPlane(
            vert_count,
            (const K22Plane *)(const void *)&frustum_planes[plane_idx]);
        if (vert_count < 3) {
            return;
        }
    }

    clipped_src = &pingpong_bufs[g_ren_state_276 * K22_SPRITE_MAX_CLIP_VERTS];
    *g_ack_num_visents += (s32)ACKNEX_FIXED_SCALE_F;
    max_rhw = K22_SPRITE_INIT_MAX_RHW;

    scale_x = read_state_f32(&g_ren_state_563);
    scale_y = read_state_f32(&g_ren_state_564);
    center_x = read_state_f32(&g_ren_state_561);
    center_y = read_state_f32(&g_ren_state_562);

    for (index = 0; index < vert_count; index++) {
        K22Vec3f rel_world;
        K22Vec3f view_pos;
        f32 rhw;

        rel_world.x = clipped_src[index].pos.x - cam_pos->x;
        rel_world.y = clipped_src[index].pos.y - cam_pos->y;
        rel_world.z = clipped_src[index].pos.z - cam_pos->z;
        CMath_TransformVectorToViewSpace(&rel_world, &view_pos);

        if (view_pos.z < K22_SPRITE_MIN_VIEW_Z) {
            view_pos.z = K22_SPRITE_MIN_VIEW_Z;
        }
        rhw = 1.0f / view_pos.z;
        if (max_rhw < rhw) {
            max_rhw = rhw;
        }

        screen_verts[index].rhw = rhw;
        screen_verts[index].u = clipped_src[index].u;
        screen_verts[index].v = clipped_src[index].v;
        screen_verts[index].sx = rhw * view_pos.x * scale_x + center_x;
        screen_verts[index].sy = center_y - rhw * view_pos.y * scale_y;
    }

    write_state_f32(&g_ren_state_328, max_rhw);
    g_ren_state_316 = vert_count;
    *(K22SkyOpsClipScreenVert **)(void *)&g_ren_state_317 = screen_verts;

    if (frame->d3d_tex_desc == NULL) {
        CAssetLoader_UploadSpriteFrameTextureToD3D(asset, frame);
    }
    CRenderEngine_ComputeEntityAmbientBrightness();
    CRenderEngine_RenderClippedSpritePolygon();
}

/* Projects and rasterizes a single-tile or multi-tile panoramic sky layer over the visible sky grid. */
void CRenderEngine_RenderPanoramicSkyBackdrop(K22SkyOpsBmap *bmap, s32 alpha)
{
    K22SkyOpsD3dDevice9 *device = *(K22SkyOpsD3dDevice9 **)(void *)&g_pD3DDevice;
    f32 grid_step_x = read_state_f32(&g_ren_state_149);
    f32 grid_step_y = read_state_f32(&g_ren_state_233);
    f32 center_x = (f32)(s32)g_ren_state_580;
    f32 center_y = (f32)(s32)g_ren_state_581;
    f32 basis_00 = read_state_f32(&g_ren_state_165);
    f32 basis_01 = read_state_f32(&g_ren_state_166);
    f32 basis_10 = read_state_f32(&g_ren_state_167);
    f32 basis_11 = read_state_f32(&g_ren_state_168);
    f32 off_u = read_state_f32(&g_ren_state_180);
    f32 off_v = read_state_f32(&g_ren_state_181);
    f32 max_sky_v;
    f32 corner_x[4];
    f32 corner_y[4];
    f32 min_u = 99999.0f;
    f32 max_u = -99999.0f;
    f32 min_v = 99999.0f;
    f32 max_v = -99999.0f;
    K22SkyOpsTexDesc *tex_desc;
    f32 v_start;
    f32 u_start;
    f32 cur_v;
    s32 tile_size;
    s32 corner_idx;

    write_state_f32(&g_ren_state_244, K22_SKY_TILE_BORDER_HALF);
    max_sky_v = (f32)bmap->height - K22_SKY_TILE_BORDER_HALF;
    write_state_f32(&g_ren_state_234, max_sky_v);

    corner_x[0] = (f32)(s32)g_ren_state_232 * grid_step_x - center_x;
    corner_y[0] = (f32)(s32)g_ren_state_222 * grid_step_y - center_y;
    corner_x[1] = (f32)(s32)g_ren_state_236 * grid_step_x - center_x;
    corner_y[1] = corner_y[0];
    corner_x[2] = corner_x[1];
    corner_y[2] = (f32)(s32)g_ren_state_227 * grid_step_y - center_y;
    corner_x[3] = corner_x[0];
    corner_y[3] = corner_y[2];

    for (corner_idx = 0; corner_idx < 4; corner_idx++) {
        f32 sky_u = (basis_01 * corner_x[corner_idx] - basis_00 * corner_y[corner_idx]) + off_u;
        f32 sky_v = basis_11 * corner_y[corner_idx] + basis_10 * corner_x[corner_idx] + off_v;

        if (sky_v < min_v) {
            min_v = sky_v;
        }
        if (sky_v > max_v) {
            max_v = sky_v;
        }
        if (sky_u < min_u) {
            min_u = sky_u;
        }
        if (sky_u > max_u) {
            max_u = sky_u;
        }
    }

    if (max_v < K22_SKY_TILE_BORDER_HALF || min_v > max_sky_v) {
        return;
    }

    if (min_v < K22_SKY_TILE_BORDER_HALF) {
        min_v = K22_SKY_TILE_BORDER_HALF;
    }
    if (max_v > max_sky_v) {
        max_v = max_sky_v;
    }

    g_ren_state_174 = ((u32)alpha << 24) | g_ren_state_231;
    g_ren_state_176 = g_ren_state_240;

    tex_desc = (K22SkyOpsTexDesc *)Acknex_BmapDispatch_BmapPreload(bmap, 1);
    g_ren_state_160 = (u32)(uintptr_t)tex_desc;

    if (bmap->tiles[1] == NULL) {
        if (g_ren_state_251 != g_ren_state_160) {
            g_ren_state_251 = g_ren_state_160;
            g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 0U, tex_desc->d3d_tex);
        }

        write_state_f32(&g_ren_state_163, 1.0f / (f32)tex_desc->width);
        write_state_f32(&g_ren_state_164, 1.0f / (f32)tex_desc->height);

        device->lpVtbl->SetFVF(device, K22_D3DFVF_TLVERTEX_TEX1);
        g_ren_state_245 = g_ren_state_249;
        g_ren_state_158 = 0U;

        CRenderEngine_AppendTransformedSpriteVertex(min_u, min_v, min_u, min_v);
        CRenderEngine_AppendTransformedSpriteVertex(max_u, min_v, max_u, min_v);
        CRenderEngine_AppendTransformedSpriteVertex(min_u, max_v, min_u, max_v);
        CRenderEngine_AppendTransformedSpriteVertex(max_u, max_v, max_u, max_v);

        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_D3DPT_TRIANGLESTRIP,
            2U,
            (const void *)(uintptr_t)g_ren_state_249,
            K22_D3D_VERTEX_STRIDE);
        return;
    }

    tile_size = g_ren_state_19;
    v_start = (f32)(tile_size * (s32)floorf(min_v / (f32)tile_size));
    u_start = (f32)(tile_size * (s32)floorf(min_u / (f32)tile_size));

    for (cur_v = v_start; cur_v < max_v; cur_v += (f32)tile_size) {
        f32 cur_u;

        for (cur_u = u_start; cur_u < max_u; cur_u += (f32)tile_size) {
            s32 v_int = (s32)cur_v;
            s32 u_int = (s32)cur_u;
            K22SkyOpsD3dVertex *out_verts;
            f32 inv_tile_w;
            f32 inv_tile_h;
            f32 tile_w_f = (f32)tile_size;
            f32 right_u = cur_u + tile_w_f;
            f32 bottom_v = cur_v + tile_w_f;

            if (bmap->width > tile_size || bmap->height > tile_size) {
                s32 row = ((bmap->height * (s32)ACKNEX_FIXED_SCALE_F + v_int) % bmap->height) / tile_size;
                s32 stride = (bmap->width + tile_size - 1) / tile_size;
                s32 col = ((bmap->width * (s32)ACKNEX_FIXED_SCALE_F + u_int) % bmap->width) / tile_size;

                tex_desc = bmap->tiles[row * stride + col];
            } else {
                tex_desc = bmap->tiles[0];
            }

            g_ren_state_160 = (u32)(uintptr_t)tex_desc;
            if (g_ren_state_251 != g_ren_state_160) {
                g_ren_state_251 = g_ren_state_160;
                g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 0U, tex_desc->d3d_tex);
            }

            inv_tile_w = 1.0f / (f32)tex_desc->width;
            inv_tile_h = 1.0f / (f32)tex_desc->height;
            write_state_f32(&g_ren_state_163, inv_tile_w);
            write_state_f32(&g_ren_state_164, inv_tile_h);

            device->lpVtbl->SetFVF(device, K22_D3DFVF_TLVERTEX_TEX1);
            out_verts = (K22SkyOpsD3dVertex *)(void *)(uintptr_t)g_ren_state_249;
            g_ren_state_158 = 0U;

            project_sky_tile_vertex(
                &out_verts[0],
                cur_u,
                cur_v,
                cur_u + K22_SKY_TILE_BORDER_HALF,
                cur_v,
                inv_tile_w,
                inv_tile_h);
            project_sky_tile_vertex(
                &out_verts[1],
                right_u,
                cur_v,
                right_u - K22_SKY_TILE_BORDER_HALF,
                cur_v,
                inv_tile_w,
                inv_tile_h);
            project_sky_tile_vertex(
                &out_verts[2],
                cur_u,
                bottom_v,
                cur_u + K22_SKY_TILE_BORDER_HALF,
                bottom_v,
                inv_tile_w,
                inv_tile_h);
            project_sky_tile_vertex(
                &out_verts[3],
                right_u,
                bottom_v,
                right_u - K22_SKY_TILE_BORDER_HALF,
                bottom_v,
                inv_tile_w,
                inv_tile_h);

            g_ren_state_245 = (u32)(uintptr_t)&out_verts[4];
            g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
                device,
                K22_D3DPT_TRIANGLESTRIP,
                2U,
                out_verts,
                K22_D3D_VERTEX_STRIDE);
        }
    }
}

#include "app/d3d9_device_core.h"
/* Render vertex buffer emission, 2D polygon checks, mesh normals/tangents, and model culling/draw loops. */
#include "render/world_geometry_core.h"

#include <string.h>

static f32 wgc_read_bits_f32(u32 raw_bits)
{
    f32 result = 0.0f;
    memcpy(&result, &raw_bits, sizeof(result));
    return result;
}

static u32 wgc_write_bits_f32(f32 value)
{
    u32 bits = 0U;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void wgc_set_render_state_cached(K22GeomD3dDevice9 *device, u32 *cache_slot, u32 state, u32 value)
{
    if (*cache_slot != value) {
        *cache_slot = value;
        device->lpVtbl->SetRenderState(device, state, value);
    }
}

static void wgc_set_tss_cached(K22GeomD3dDevice9 *device, u32 *cache_slot, u32 stage, u32 type, u32 value)
{
    if (*cache_slot != value) {
        *cache_slot = value;
        device->lpVtbl->SetTextureStageState(device, stage, type, value);
    }
}

static u32 wgc_compute_screen_outcode(f32 screen_x, f32 screen_y)
{
    u32 outcode = 0U;
    if (screen_x < wgc_read_bits_f32(g_ren_state_531)) {
        outcode = K22_WGC_OUTCODE_LEFT;
    } else if (screen_x > wgc_read_bits_f32(g_ren_state_532)) {
        outcode = K22_WGC_OUTCODE_RIGHT;
    }
    if (screen_y < wgc_read_bits_f32(g_ren_state_533)) {
        outcode |= K22_WGC_OUTCODE_TOP;
    } else if (screen_y > wgc_read_bits_f32(g_ren_state_534)) {
        outcode |= K22_WGC_OUTCODE_BOTTOM;
    }
    return outcode;
}

void CRenderEngine_ResetRenderTargetSurface(MaterialsShadersCoreK22D3dTexDesc *tex_desc)
{
    tex_desc->tex_state_30 = 0U;
    if (tex_desc->d3d_tex != NULL) {
        tex_desc->d3d_tex->lpVtbl->UnlockRect(tex_desc->d3d_tex, 0U);
    }
}

void CRenderEngine_Set2DVertexFVFAndResetBuffer(void)
{
    K22GeomD3dDevice9 *device = (K22GeomD3dDevice9 *)(void *)g_pD3DDevice;
    device->lpVtbl->SetFVF(device, K22_WGC_FVF_2D_SCREEN_TEX2);
    g_ren_state_245 = g_ren_state_249;
    g_ren_state_158 = 0U;
}

void CRenderEngine_EmitDegenerateStripVertex(s32 back_count)
{
    K22GeomHwVertex *write_cursor = (K22GeomHwVertex *)(uintptr_t)g_ren_state_245;
    const K22GeomHwVertex *src_vertex = write_cursor - back_count;
    memcpy(write_cursor, src_vertex, sizeof(K22GeomHwVertex));
    g_ren_state_245 = (u32)(uintptr_t)(write_cursor + 1);
}

void CRenderEngine_AppendTransformedVertex2D(s32 x_px, s32 y_px, f32 tex_u, f32 tex_v)
{
    K22GeomHwVertex *vertex = (K22GeomHwVertex *)(uintptr_t)g_ren_state_245;
    vertex->x = (f32)x_px;
    vertex->y = (f32)y_px;
    vertex->z = 0.0f;
    vertex->rhw = 1.0f;
    vertex->diffuse = g_ren_state_174;
    vertex->specular = 0U;
    vertex->u0 = tex_u;
    vertex->v0 = tex_v;
    g_ren_state_245 = (u32)(uintptr_t)(vertex + 1);
}

void CRenderEngine_AppendColoredVertex(f32 x_pos, f32 y_pos, f32 inv_w, f32 z_pos)
{
    K22GeomHwVertex *vertex = (K22GeomHwVertex *)(uintptr_t)g_ren_state_245;
    vertex->x = x_pos;
    vertex->y = y_pos;
    vertex->z = z_pos;
    vertex->rhw = inv_w;
    vertex->diffuse = g_ren_state_174;
    if (g_ren_state_173 != 0U) {
        u32 fog_alpha = (u32)(s32)(wgc_read_bits_f32(g_ren_state_100) * inv_w);
        if (fog_alpha > K22_WGC_BYTE_MAX) {
            fog_alpha = K22_WGC_BYTE_MAX;
        }
        vertex->specular = fog_alpha << K22_WGC_ALPHA_SHIFT;
    } else {
        vertex->specular = 0U;
    }
    g_ren_state_245 = (u32)(uintptr_t)(vertex + 1);
}

void CRenderEngine_AccumulateVertexTangentFromTriangleUV(
    K22MeshVertex52 *vert_a,
    const K22MeshVertex52 *vert_b,
    const K22MeshVertex52 *vert_c)
{
    f32 edge1_x = vert_b->pos.x - vert_a->pos.x;
    f32 edge1_y = vert_b->pos.y - vert_a->pos.y;
    f32 edge1_z = vert_b->pos.z - vert_a->pos.z;
    f32 edge2_x = vert_c->pos.x - vert_a->pos.x;
    f32 edge2_y = vert_c->pos.y - vert_a->pos.y;
    f32 edge2_z = vert_c->pos.z - vert_a->pos.z;

    f32 normal_x = vert_a->normal.x;
    f32 normal_y = vert_a->normal.y;
    f32 normal_z = vert_a->normal.z;

    f32 proj1_dot = normal_y * edge1_y + normal_z * edge1_z + normal_x * edge1_x;
    f32 proj1_x = edge1_x - normal_x * proj1_dot;
    f32 proj1_y = edge1_y - normal_y * proj1_dot;
    f32 proj1_z = edge1_z - normal_z * proj1_dot;

    f32 proj2_dot = normal_y * edge2_y + normal_z * edge2_z + normal_x * edge2_x;
    f32 proj2_x = edge2_x - normal_x * proj2_dot;
    f32 proj2_y = edge2_y - normal_y * proj2_dot;
    f32 proj2_z = edge2_z - normal_z * proj2_dot;

    f32 du1 = vert_b->u - vert_a->u;
    f32 du2 = vert_c->u - vert_a->u;
    f32 dv1 = vert_b->v - vert_a->v;
    f32 dv2 = vert_c->v - vert_a->v;
    K22Vec3f tangent_dir;

    if (dv2 * du1 < dv1 * du2) {
        du2 = -du2;
        du1 = -du1;
    }

    tangent_dir.x = proj1_x * du2 - proj2_x * du1;
    tangent_dir.y = proj1_y * du2 - proj2_y * du1;
    tangent_dir.z = proj1_z * du2 - proj2_z * du1;
    CMath_VecNormalize(&tangent_dir);

    vert_a->tangent.x += tangent_dir.x;
    vert_a->tangent.y += tangent_dir.y;
    vert_a->tangent.z += tangent_dir.z;
}

u32 K22_FASTCALL CRenderEngine_TestPointIn2DPolygonBounds(
    const K22Vec2f *test_pt,
    const void *verts,
    s32 stride,
    s32 vert_count)
{
    const u8 *cursor = (const u8 *)verts;
    const K22Vec2f *first_pt = (const K22Vec2f *)(const void *)cursor;
    f32 min_x = first_pt->x;
    f32 max_x = min_x;
    f32 min_y = first_pt->y;
    f32 max_y = min_y;
    s32 index = 1;

    while (index < vert_count) {
        const K22Vec2f *cur_pt = NULL;
        cursor += stride;
        cur_pt = (const K22Vec2f *)(const void *)cursor;
        if (cur_pt->x < min_x) {
            min_x = cur_pt->x;
        }
        if (cur_pt->x > max_x) {
            max_x = cur_pt->x;
        }
        if (cur_pt->y < min_y) {
            min_y = cur_pt->y;
        }
        if (cur_pt->y > max_y) {
            max_y = cur_pt->y;
        }
        index += 1;
    }

    if (test_pt->x < min_x || test_pt->x > max_x || test_pt->y < min_y || test_pt->y > max_y) {
        return K22_WGC_POLY_BOUNDS_OUTSIDE;
    }
    if (max_x == min_x && max_y == min_y) {
        return K22_WGC_POLY_BOUNDS_DEGENERATE;
    }
    return K22_WGC_POLY_BOUNDS_INSIDE;
}

void CRenderEngine_Emit2DQuadVertex(f32 x_pos, f32 y_pos, f32 tex_u, f32 tex_v)
{
    CRenderEngine_AppendTexturedVertex(
        x_pos,
        y_pos,
        wgc_read_bits_f32(g_ren_state_177),
        wgc_read_bits_f32(g_ren_state_176),
        tex_u,
        tex_v,
        g_ren_state_174,
        0U);
}

void CRenderEngine_DrawModelMesh(void)
{
    K22GeomEntity *entity = (K22GeomEntity *)(uintptr_t)g_bsp_state_43;
    const K22GeomFrameExtra *frame_extra = (const K22GeomFrameExtra *)(uintptr_t)g_ren_state_332;
    const K22Vec3f *light_dir = NULL;

    CRenderEngine_SetupUntexturedColorRenderStates();
    light_dir = CRenderEngine_FindNearestDynamicLightVector(&entity->light_pos);
    CRenderEngine_RenderModelStencilShadowVolume(
        g_pD3DDevice,
        g_ren_state_30,
        frame_extra->shadow_tris,
        light_dir);
}

void CRenderEngine_AppendTransformedSpriteVertex(
    f32 pos_x,
    f32 pos_y_unused,
    f32 world_x,
    f32 world_y)
{
    K22GeomHwVertex *vertex = (K22GeomHwVertex *)(uintptr_t)g_ren_state_245;
    (void)pos_y_unused;
    CRenderEngine_ProjectPoint2DToScreen(&vertex->x, &vertex->y, world_x, world_y);
    vertex->z = wgc_read_bits_f32(g_ren_state_176);
    vertex->rhw = 1.0f;
    vertex->diffuse = g_ren_state_174;
    vertex->specular = 0U;
    vertex->u0 = wgc_read_bits_f32(g_ren_state_163) * pos_x;
    vertex->v0 = wgc_read_bits_f32(g_ren_state_164) * world_y;
    g_ren_state_245 = (u32)(uintptr_t)(vertex + 1);
}

void CRenderEngine_ComputePolygonVertexNormals(K22MeshVertex52 *verts, u32 vert_count)
{
    u32 index = 0U;
    u32 last_index = vert_count - 1U;

    for (index = 0U; index < vert_count; index += 1U) {
        verts[index].tangent.x = 0.0f;
        verts[index].tangent.y = 0.0f;
        verts[index].tangent.z = 0.0f;
    }

    for (index = 0U; index < vert_count; index += 1U) {
        u32 prev_idx = (index == 0U) ? last_index : (index - 1U);
        u32 next_idx = (index == last_index) ? 0U : (index + 1U);
        CRenderEngine_AccumulateVertexTangentFromTriangleUV(
            &verts[index],
            &verts[prev_idx],
            &verts[next_idx]);
    }
}

void K22_THISCALL CRenderEngine_CalculateBspPlaneProjectionGradients(const K22GeomBspPlane *plane)
{
    K22Vec3f view_normal;
    f32 eye_dot = 0.0f;
    f32 inv_neg_dist = 0.0f;
    f32 grad_x = 0.0f;
    f32 grad_y = 0.0f;

    CMath_TransformVectorToViewSpace(&plane->normal, &view_normal);

    if (plane->type < 3) {
        const u32 *eye_slots = &g_ren_state_475;
        eye_dot = wgc_read_bits_f32(eye_slots[plane->type]);
    } else {
        eye_dot = wgc_read_bits_f32(g_ren_state_475) * plane->normal.x +
                  wgc_read_bits_f32(g_ren_state_476) * plane->normal.y +
                  wgc_read_bits_f32(g_ren_state_477) * plane->normal.z;
    }

    inv_neg_dist = (f32)(-1.0 / (f64)(eye_dot - plane->dist));
    grad_x = wgc_read_bits_f32(g_ren_state_565) * view_normal.x * inv_neg_dist;
    grad_y = -(wgc_read_bits_f32(g_ren_state_566) * view_normal.y * inv_neg_dist);
    g_ren_state_454 = wgc_write_bits_f32(grad_x);
    g_ren_state_403 = wgc_write_bits_f32(grad_y);
    g_ren_state_455 = wgc_write_bits_f32(
        ((view_normal.z * inv_neg_dist) - wgc_read_bits_f32(g_ren_state_561) * grad_x) -
        wgc_read_bits_f32(g_ren_state_562) * grad_y);
}

u32 K22_FASTCALL CRenderEngine_IsPolygonConvex2D(const void *verts, s32 stride, s32 vert_count)
{
    const K22Vec2f *test_pt = (const K22Vec2f *)(const void *)&g_ren_state_150;
    u32 bounds_status = CRenderEngine_TestPointIn2DPolygonBounds(test_pt, verts, stride, vert_count);
    const u8 *base_ptr = (const u8 *)verts;
    const u8 *cur_ptr = base_ptr + stride;
    s32 initial_side = 0;
    s32 edge_idx = 1;

    if (bounds_status == K22_WGC_POLY_BOUNDS_OUTSIDE) {
        return 0U;
    }
    if (bounds_status == K22_WGC_POLY_BOUNDS_DEGENERATE) {
        return 1U;
    }

    initial_side = CRenderEngine_ClassifyPointToLine2D(
        test_pt,
        (const K22Vec2f *)(const void *)base_ptr,
        (const K22Vec2f *)(const void *)cur_ptr);
    if (initial_side == 0) {
        return 1U;
    }

    while (edge_idx < vert_count) {
        const u8 *prev_ptr = cur_ptr;
        s32 side = 0;
        if (edge_idx == vert_count - 1) {
            cur_ptr = base_ptr;
        } else {
            cur_ptr += stride;
        }
        side = CRenderEngine_ClassifyPointToLine2D(
            test_pt,
            (const K22Vec2f *)(const void *)prev_ptr,
            (const K22Vec2f *)(const void *)cur_ptr);
        if (side == 0) {
            return 1U;
        }
        if (side != initial_side) {
            return 0U;
        }
        edge_idx += 1;
    }
    return 1U;
}

void CRenderEngine_ComputeModelFrameVertexNormals(K22AssetDesc *asset, s32 frame_index)
{
    K22GeomAssetDesc *geom_asset = (K22GeomAssetDesc *)(void *)asset;
    ModelLoaderK22ModelData *model = geom_asset->model_data;
    const u8 *model_bytes = (const u8 *)model;
    K22ModelMetrics *metrics = (K22ModelMetrics *)(void *)(model_bytes + model->metrics_offset);
    K22ModelAnimFrame *frame = (K22ModelAnimFrame *)(void *)(model_bytes + model->second_frame_offset * frame_index + model->first_frame_offset);
    K22ModelVertex *frame_verts = frame->verts;
    const K22ModelTri *tris = (const K22ModelTri *)(const void *)(model_bytes + model->tris_offset);
    s32 vert_idx = 0;
    s32 tri_idx = 0;

    g_ren_state_332 = (u32)(uintptr_t)model;
    g_ren_state_299 = (u32)(uintptr_t)metrics;

    for (vert_idx = 0; vert_idx < metrics->num_verts; vert_idx += 1) {
        frame_verts[vert_idx].nx = wgc_read_bits_f32(g_bsp_state_17);
        frame_verts[vert_idx].ny = wgc_read_bits_f32(g_bsp_state_18);
        frame_verts[vert_idx].nz = wgc_read_bits_f32(g_bsp_state_19);
    }

    for (tri_idx = 0; tri_idx < metrics->num_tris; tri_idx += 1) {
        const K22ModelTri *tri = &tris[tri_idx];
        K22ModelVertex *vert0 = &frame_verts[tri->vert_indices[0]];
        K22ModelVertex *vert1 = &frame_verts[tri->vert_indices[1]];
        K22ModelVertex *vert2 = &frame_verts[tri->vert_indices[2]];
        K22Vec3f edge1;
        K22Vec3f edge2;
        K22Vec3f face_normal;

        edge1.x = vert1->x - vert0->x;
        edge1.y = vert1->y - vert0->y;
        edge1.z = vert1->z - vert0->z;
        edge2.x = vert2->x - vert0->x;
        edge2.y = vert2->y - vert0->y;
        edge2.z = vert2->z - vert0->z;

        CMath_VecCrossProduct(&edge2, &edge1, &face_normal);
        CMath_VecNormalize(&face_normal);

        vert0->nx += face_normal.x;
        vert0->ny += face_normal.y;
        vert0->nz += face_normal.z;
        vert1->nx += face_normal.x;
        vert1->ny += face_normal.y;
        vert1->nz += face_normal.z;
        vert2->nx += face_normal.x;
        vert2->ny += face_normal.y;
        vert2->nz += face_normal.z;
    }

    for (vert_idx = 0; vert_idx < metrics->num_verts; vert_idx += 1) {
        CMath_VecNormalize((K22Vec3f *)(void *)&frame_verts[vert_idx].nx);
    }
}

void CRenderEngine_RenderModelTrianglesImmediate(void)
{
    K22GeomD3dDevice9 *device = (K22GeomD3dDevice9 *)(void *)g_pD3DDevice;
    const K22GeomCoreState38 *core_state = (const K22GeomCoreState38 *)(uintptr_t)g_core_state_38;
    const K22ModelTri *tris = (const K22ModelTri *)(uintptr_t)g_ren_state_302;
    const K22GeomProjectedVertex *proj_verts = (const K22GeomProjectedVertex *)(uintptr_t)g_ren_state_303;
    s32 tri_count = (s32)g_ren_state_300;
    f32 area_threshold = ((f32)*g_ack_clip_size / K22_WGC_FIXED_UNIT) * K22_WGC_CLIP_AREA_SCALE_F;
    s32 tri_idx = 0;
    s32 vert_count = 0;

    CRenderEngine_SetWireframeRenderState();
    g_ren_state_173 = CRenderEngine_UpdateViewFogState();
    {
        u32 alpha_byte = (u32)(s32)(((f32)core_state->alpha / K22_WGC_FIXED_UNIT) *
                                      K22_WGC_ALPHA_PERCENT_TO_BYTE_F *
                                      (f32)(s32)g_ren_state_550);
        g_ren_state_174 = alpha_byte << K22_WGC_ALPHA_SHIFT;
    }

    device->lpVtbl->SetFVF(device, K22_WGC_FVF_2D_SCREEN_TEX2);
    g_ren_state_245 = g_ren_state_249;
    g_ren_state_158 = 0U;

    for (tri_idx = 0; tri_idx < tri_count; tri_idx += 1) {
        const K22ModelTri *tri = &tris[tri_idx];
        const K22GeomProjectedVertex *vert0 = &proj_verts[tri->vert_indices[0]];
        const K22GeomProjectedVertex *vert1 = &proj_verts[tri->vert_indices[1]];
        const K22GeomProjectedVertex *vert2 = &proj_verts[tri->vert_indices[2]];

        if ((vert0->clip_flags & vert1->clip_flags & vert2->clip_flags & K22_WGC_CLIP_FRUSTUM_MASK) == 0U) {
            f32 signed_area = (vert0->y - vert1->y) * (vert0->x - vert2->x) - (vert0->x - vert1->x) * (vert0->y - vert2->y);
            s32 passes_cull = (g_ren_state_12 == 0U) ? (signed_area >= area_threshold) : (signed_area <= area_threshold);
            if (passes_cull != 0) {
                K22GeomHwVertex *dup_dst = NULL;
                const K22GeomHwVertex *dup_src = NULL;
                f32 z_bias = wgc_read_bits_f32(g_ren_state_5);
                s32 copy_idx = 0;

                *g_ack_num_visentpolys += K22_WGC_VIS_COUNTER_STEP;
                *g_ack_num_vistriangles += K22_WGC_VIS_COUNTER_STEP;

                CRenderEngine_AppendColoredVertex(vert0->x, vert0->y, vert0->inv_w, vert0->z);
                CRenderEngine_AppendColoredVertex(vert1->x, vert1->y, vert1->inv_w, vert1->z);
                CRenderEngine_AppendColoredVertex(vert2->x, vert2->y, vert2->inv_w, vert2->z);

                dup_dst = (K22GeomHwVertex *)(uintptr_t)g_ren_state_245;
                dup_src = dup_dst - 3;
                memcpy(dup_dst, dup_src, 3U * sizeof(K22GeomHwVertex));
                for (copy_idx = 0; copy_idx < 3; copy_idx += 1) {
                    dup_dst[copy_idx].z -= z_bias;
                    dup_dst[copy_idx].diffuse = 0U;
                    dup_dst[copy_idx].specular = K22_WGC_OPAQUE_BLACK_ARGB;
                }
                g_ren_state_245 = (u32)(uintptr_t)(dup_dst + 3);
                vert_count += 2;
                g_ren_state_158 = (u32)vert_count;

                if (vert_count >= (s32)g_ren_state_186) {
                    if (vert_count != 0) {
                        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
                            device,
                            K22_WGC_D3DPT_TRIANGLELIST,
                            (u32)vert_count,
                            (const void *)(uintptr_t)g_ren_state_249,
                            K22_WGC_VERTEX_STRIDE_BYTES);
                    }
                    device->lpVtbl->SetFVF(device, K22_WGC_FVF_2D_SCREEN_TEX2);
                    g_ren_state_245 = g_ren_state_249;
                    vert_count = 0;
                    g_ren_state_158 = 0U;
                }
            }
        }
    }

    if (vert_count != 0) {
        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_WGC_D3DPT_TRIANGLELIST,
            (u32)vert_count,
            (const void *)(uintptr_t)g_ren_state_249,
            K22_WGC_VERTEX_STRIDE_BYTES);
    }
}

void CRenderEngine_RenderSoftwareLitModelMesh(s32 skip_detail_tex)
{
    K22GeomD3dDevice9 *device = (K22GeomD3dDevice9 *)(void *)g_pD3DDevice;
    K22GeomEntity *entity = NULL;
    MaterialsShadersCoreK22D3dTexDesc *main_tex = NULL;
    const K22GeomModelTriPair *tri_pairs = NULL;
    const K22GeomProjectedVertex *proj_verts = NULL;
    s32 tri_count = 0;

    CRenderEngine_SetupAlphaBlendRenderState();
    main_tex = (MaterialsShadersCoreK22D3dTexDesc *)Acknex_BmapDispatch_BmapPreload((AcknexTypesBMAP *)(uintptr_t)g_ren_state_26, 0);
    g_ren_state_160 = (u32)(uintptr_t)main_tex;

    entity = (K22GeomEntity *)(uintptr_t)g_bsp_state_43;
    if ((main_tex->flags & K22_WGC_TEX_FLAG_UPLOADED) == 0U) {
        u32 flags = entity->render_flags;
        if ((flags & K22_WGC_ENT_FLAG_HIGH_ALPHA_BIT) != 0U) {
            s32 alpha_mode = ((flags & K22_WGC_ENT_FLAG_ALPHA_BIT) != 0U) ? K22_WGC_ALPHA_MODE_BRIGHT : K22_WGC_ALPHA_MODE_BLEND;
            CRenderEngine_EnsureBmapD3DTextureAndAlpha(main_tex, alpha_mode);
            main_tex = (MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_160;
        } else if ((flags & K22_WGC_ENT_FLAG_OVERLAY_BIT) != 0U) {
            CRenderEngine_EnsureBmapD3DTextureAndAlpha(main_tex, K22_WGC_ALPHA_MODE_OVERLAY);
            main_tex = (MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_160;
        }
    }

    if (g_ren_state_251 != (u32)(uintptr_t)main_tex) {
        g_ren_state_251 = (u32)(uintptr_t)main_tex;
        g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 0U, main_tex->d3d_tex);
    }

    if (skip_detail_tex == 0 && g_ren_state_301 != 0U) {
        const K22GeomDetailTexDesc *detail_info = (const K22GeomDetailTexDesc *)(uintptr_t)g_ren_state_301;
        MaterialsShadersCoreK22D3dTexDesc *detail_tex = (MaterialsShadersCoreK22D3dTexDesc *)Acknex_BmapDispatch_BmapPreload((AcknexTypesBMAP *)(void *)detail_info, 0);
        wgc_set_tss_cached(device, &g_ren_state_213, 1U, K22_WGC_D3DTSS_COLOROP, K22_WGC_D3DTOP_ADDSIGNED);
        wgc_set_tss_cached(device, &g_ren_state_215, 1U, K22_WGC_D3DTSS_ALPHAOP, K22_WGC_D3DTOP_DISABLE);
        if (g_ren_state_252 != (u32)(uintptr_t)detail_tex) {
            g_ren_state_252 = (u32)(uintptr_t)detail_tex;
            g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 1U, detail_tex->d3d_tex);
        }
        {
            f32 detail_scale = ((((f32)*g_ack_detail_size / K22_WGC_FIXED_UNIT) * (f32)main_tex->width)) /
                               (f32)detail_info->detail_scale_div;
            g_ren_state_175 = wgc_write_bits_f32(detail_scale);
        }
    } else {
        g_ren_state_175 = 0U;
        CRenderEngine_ResetTextureStage(1);
        main_tex = (MaterialsShadersCoreK22D3dTexDesc *)(uintptr_t)g_ren_state_160;
    }

    entity = (K22GeomEntity *)(uintptr_t)g_bsp_state_43;
    if ((f64)entity->terrain_scale >= K22_WGC_TERRAIN_SPAN_EPSILON_D) {
        f32 inv_span = entity->terrain_scale / (entity->max_x - entity->min_x);
        f32 width_f = (f32)main_tex->width;
        f32 height_f = (f32)main_tex->height;
        g_ren_state_163 = wgc_write_bits_f32(1.0f / (width_f * width_f * inv_span));
        g_ren_state_164 = wgc_write_bits_f32(1.0f / (height_f * height_f * inv_span));
    } else {
        g_ren_state_163 = wgc_write_bits_f32(1.0f / (f32)main_tex->width);
        g_ren_state_164 = wgc_write_bits_f32(1.0f / (f32)main_tex->height);
    }

    proj_verts = (const K22GeomProjectedVertex *)(uintptr_t)g_ren_state_303;
    tri_pairs = (const K22GeomModelTriPair *)(uintptr_t)g_ren_state_302;
    tri_count = (s32)g_ren_state_300;
    g_ren_state_174 = 0U;
    g_ren_state_173 = CRenderEngine_UpdateViewFogState();
    CRenderEngine_ComputeNormalizedTextureUVOffsets();

    device->lpVtbl->SetRenderState(
        device,
        K22_WGC_D3DRS_CULLMODE,
        (g_ren_state_12 != 0U) ? K22_WGC_D3DCULL_CCW : K22_WGC_D3DCULL_CW);
    wgc_set_render_state_cached(device, &g_ren_state_205, K22_WGC_D3DRS_ALPHATESTENABLE, 0U);
    CRenderEngine_ApplySamplerFilterState(((entity->render_flags & K22_WGC_ENT_FLAG_NOFILTER_BIT) == 0U) ? 1U : 0U);
    g_ren_state_174 = CRenderEngine_SetupEntityBlendStatesAndAlpha();
    device->lpVtbl->SetFVF(device, K22_WGC_FVF_2D_SCREEN_TEX2);

    g_ren_state_245 = g_ren_state_249;
    g_ren_state_158 = 0U;

    if (tri_count > 0) {
        s32 quad_count = (s32)(((u32)(tri_count - 1) >> 1) + 1U);
        s32 quad_idx = 0;

        for (quad_idx = 0; quad_idx < quad_count; quad_idx += 1) {
            const K22GeomModelTriPair *quad = &tri_pairs[quad_idx];
            const K22GeomProjectedVertex *vert0 = &proj_verts[quad->tri0_idx[0]];
            const K22GeomProjectedVertex *vert1 = &proj_verts[quad->tri0_idx[1]];
            const K22GeomProjectedVertex *vert2 = &proj_verts[quad->tri0_idx[2]];
            const K22GeomProjectedVertex *vert3 = &proj_verts[quad->tri1_idx3];

            if ((vert0->clip_flags & vert1->clip_flags & vert2->clip_flags & vert3->clip_flags & K22_WGC_CLIP_FRUSTUM_MASK) == 0U &&
                ((vert0->clip_flags | vert1->clip_flags | vert2->clip_flags | vert3->clip_flags) & K22_WGC_CLIP_BACKFACE_BIT) == 0U) {
                K22GeomHwVertex *dup_cursor = NULL;

                *g_ack_num_visentpolys += K22_WGC_VIS_COUNTER_STEP;
                *g_ack_num_vistriangles += K22_WGC_VIS_COUNTER_DOUBLE_STEP;

                CRenderEngine_AppendLightmappedVertex(vert0->x, vert0->y, vert0->inv_w, vert0->z, quad->tri0_u[0], quad->tri0_v[0], vert0->color, 0U);
                CRenderEngine_AppendLightmappedVertex(vert1->x, vert1->y, vert1->inv_w, vert1->z, quad->tri0_u[1], quad->tri0_v[1], vert1->color, 0U);
                CRenderEngine_AppendLightmappedVertex(vert2->x, vert2->y, vert2->inv_w, vert2->z, quad->tri0_u[2], quad->tri0_v[2], vert2->color, 0U);

                g_ren_state_158 += 1U;
                dup_cursor = (K22GeomHwVertex *)(uintptr_t)g_ren_state_245;
                memcpy(dup_cursor, dup_cursor - 1, sizeof(K22GeomHwVertex));
                memcpy(dup_cursor + 1, dup_cursor - 3, sizeof(K22GeomHwVertex));
                g_ren_state_245 = (u32)(uintptr_t)(dup_cursor + 2);

                CRenderEngine_AppendLightmappedVertex(vert3->x, vert3->y, vert3->inv_w, vert3->z, quad->tri1_u3, quad->tri1_v3, vert3->color, 0U);
                CRenderEngine_FlushPrimitiveBatchIfFull();
            }
        }
    }

    if (g_ren_state_158 != 0U) {
        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_WGC_D3DPT_TRIANGLELIST,
            g_ren_state_158,
            (const void *)(uintptr_t)g_ren_state_249,
            K22_WGC_VERTEX_STRIDE_BYTES);
    }
}

u8 CRenderEngine_PrepareModelFrameBoundsAndLOD(void)
{
    static const s32 k_aabb_edges[K22_WGC_BBOX_EDGE_COUNT][2] = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0},
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 5}, {1, 4}, {2, 7}, {3, 6}
    };
    K22GeomAssetDesc *asset = NULL;
    ModelLoaderK22ModelData *model = NULL;
    const u8 *model_bytes = NULL;
    K22GeomEntity *entity = NULL;
    const K22ModelAnimFrame *frame_a = NULL;
    s32 frame_idx = 0;
    s32 next_idx = 0;
    f32 min_x = 0.0f;
    f32 min_y = 0.0f;
    f32 min_z = 0.0f;
    f32 max_x = 0.0f;
    f32 max_y = 0.0f;
    f32 max_z = 0.0f;
    K22Vec3f corners[K22_WGC_BBOX_CORNER_COUNT];
    K22GeomBboxClippedVert view_verts[K22_WGC_BBOX_CLIPPED_CAP];
    u32 clip_flags[K22_WGC_BBOX_CLIPPED_CAP];
    u8 all_behind = 1U;
    u8 any_behind = 0U;
    f32 near_z = wgc_read_bits_f32(g_ren_state_596);
    s32 total_verts = K22_WGC_BBOX_CORNER_COUNT;
    s32 min_z_int = K22_WGC_BBOX_INIT_MIN_Z;
    s32 corner_idx = 0;

    if (Acknex_ResolveActiveEntityLODMesh() == NULL) {
        return 0U;
    }

    asset = (K22GeomAssetDesc *)(uintptr_t)g_ren_state_482;
    model = asset->model_data;
    model_bytes = (const u8 *)model;
    g_ren_state_299 = (u32)(uintptr_t)(model_bytes + model->metrics_offset);
    CRenderEngine_SetupEntityWorldTransformMatrix(0);

    entity = (K22GeomEntity *)(uintptr_t)g_bsp_state_43;
    if (entity->frame < 0) {
        entity->frame = 0;
    } else if ((s32)entity->frame > asset->frame_count - 1) {
        entity->frame = (s16)(asset->frame_count - 1);
    }

    frame_idx = (s32)entity->frame;
    frame_a = (const K22ModelAnimFrame *)(const void *)(model_bytes + model->second_frame_offset * frame_idx + model->first_frame_offset);
    min_x = frame_a->min_x;
    min_y = frame_a->min_y;
    min_z = frame_a->min_z;
    max_x = frame_a->max_x;
    max_y = frame_a->max_y;
    max_z = frame_a->max_z;

    next_idx = (entity->next_frame == 0) ? (frame_idx + 1) : ((s32)entity->next_frame - 1);
    if (next_idx > asset->frame_count - 1) {
        next_idx = 0;
    }
    if (next_idx != frame_idx) {
        const K22ModelAnimFrame *frame_b = (const K22ModelAnimFrame *)(const void *)(model_bytes + model->second_frame_offset * next_idx + model->first_frame_offset);
        if (frame_b->min_x < min_x) {
            min_x = frame_b->min_x;
        }
        if (frame_b->max_x > max_x) {
            max_x = frame_b->max_x;
        }
        if (frame_b->min_y < min_y) {
            min_y = frame_b->min_y;
        }
        if (frame_b->max_y > max_y) {
            max_y = frame_b->max_y;
        }
        if (frame_b->min_z < min_z) {
            min_z = frame_b->min_z;
        }
        if (frame_b->max_z > max_z) {
            max_z = frame_b->max_z;
        }
    }

    corners[0].x = min_x; corners[0].y = min_y; corners[0].z = min_z;
    corners[1].x = min_x; corners[1].y = max_y; corners[1].z = min_z;
    corners[2].x = min_x; corners[2].y = max_y; corners[2].z = max_z;
    corners[3].x = min_x; corners[3].y = min_y; corners[3].z = max_z;
    corners[4].x = max_x; corners[4].y = max_y; corners[4].z = min_z;
    corners[5].x = max_x; corners[5].y = min_y; corners[5].z = min_z;
    corners[6].x = max_x; corners[6].y = min_y; corners[6].z = max_z;
    corners[7].x = max_x; corners[7].y = max_y; corners[7].z = max_z;

    for (corner_idx = 0; corner_idx < K22_WGC_BBOX_CORNER_COUNT; corner_idx += 1) {
        CRenderEngine_TransformPointByMatrix(&corners[corner_idx], &view_verts[corner_idx].pos);
        if (view_verts[corner_idx].pos.z < near_z) {
            clip_flags[corner_idx] = K22_WGC_CLIP_BEHIND_NEAR_BIT;
            any_behind = 1U;
        } else {
            if (view_verts[corner_idx].pos.z < (f32)min_z_int) {
                min_z_int = (s32)view_verts[corner_idx].pos.z;
            }
            clip_flags[corner_idx] = 0U;
            all_behind = 0U;
        }
    }

    if (all_behind != 0U) {
        return 0U;
    }

    if (any_behind != 0U) {
        s32 edge_idx = 0;
        for (edge_idx = 0; edge_idx < K22_WGC_BBOX_EDGE_COUNT; edge_idx += 1) {
            s32 idx_a = k_aabb_edges[edge_idx][0];
            s32 idx_b = k_aabb_edges[edge_idx][1];
            if (clip_flags[idx_a] != clip_flags[idx_b]) {
                f32 ratio = (near_z - view_verts[idx_a].pos.z) /
                            (view_verts[idx_b].pos.z - view_verts[idx_a].pos.z);
                view_verts[total_verts].pos.x =
                    (view_verts[idx_b].pos.x - view_verts[idx_a].pos.x) * ratio + view_verts[idx_a].pos.x;
                view_verts[total_verts].pos.y =
                    (view_verts[idx_b].pos.y - view_verts[idx_a].pos.y) * ratio + view_verts[idx_a].pos.y;
                view_verts[total_verts].pos.z = near_z;
                clip_flags[total_verts] = 0U;
                total_verts += 1;
            }
        }
    }

    g_bsp_state_37 = (u32)K22_WGC_SCREEN_RECT_MIN_INIT;
    g_bsp_state_38 = (u32)K22_WGC_SCREEN_RECT_MIN_INIT;
    g_bsp_state_39 = (u32)K22_WGC_SCREEN_RECT_MAX_INIT;
    g_bsp_state_40 = (u32)K22_WGC_SCREEN_RECT_MAX_INIT;

    if (total_verts <= 0) {
        return 0U;
    }

    {
        u32 combined_outcode = K22_WGC_OUTCODE_ALL_GUARD;
        f32 focal_x = wgc_read_bits_f32(g_ren_state_563);
        f32 focal_y = wgc_read_bits_f32(g_ren_state_564);
        f32 center_x = wgc_read_bits_f32(g_ren_state_561);
        f32 center_y = wgc_read_bits_f32(g_ren_state_562);
        s32 vert_idx = 0;

        for (vert_idx = 0; vert_idx < total_verts; vert_idx += 1) {
            if ((clip_flags[vert_idx] & K22_WGC_CLIP_BEHIND_NEAR_BIT) == 0U) {
                f32 inv_z = (f32)(1.0 / (f64)view_verts[vert_idx].pos.z);
                f32 screen_x = inv_z * view_verts[vert_idx].pos.x * focal_x + center_x;
                f32 screen_y = inv_z * view_verts[vert_idx].pos.y * focal_y + center_y;
                u32 outcode = wgc_compute_screen_outcode(screen_x, screen_y);

                if (screen_x < (f32)(s32)g_bsp_state_37) {
                    g_bsp_state_37 = (u32)(s32)screen_x;
                }
                if (screen_y < (f32)(s32)g_bsp_state_38) {
                    g_bsp_state_38 = (u32)(s32)screen_y;
                }
                if (screen_x > (f32)(s32)g_bsp_state_39) {
                    g_bsp_state_39 = (u32)(s32)screen_x;
                }
                if (screen_y > (f32)(s32)g_bsp_state_40) {
                    g_bsp_state_40 = (u32)(s32)screen_y;
                }
                combined_outcode &= outcode;
            }
        }

        return (combined_outcode == 0U) ? 1U : 0U;
    }
}

/* Entity BSP visibility decompression, swept bounds, hull sizing, and pass/subview rendering. */

#include "entity/entity_spatial_core.h"
#include <string.h>

static void compute_swept_axis(f32 start, f32 end, f32 bmin, f32 bmax, f32 *out_min, f32 *out_max)
{
    if (end > start) {
        *out_min = (start + bmin) - K22_SWEPT_BOUNDS_PAD;
        *out_max = (bmax + end) + K22_SWEPT_BOUNDS_PAD;
    } else {
        *out_min = (bmin + end) - K22_SWEPT_BOUNDS_PAD;
        *out_max = (start + bmax) + K22_SWEPT_BOUNDS_PAD;
    }
}

s32 CWorldEntityMgr_CalcBspCollisionDataSize(void)
{
    const K22EntityBspState *bsp = (const K22EntityBspState *)(uintptr_t)g_bsp_state_14;
    const K22EntityBspRegion *region;
    s32 total_bytes;
    s32 idx;

    if (bsp == NULL || bsp->region_count == 0) {
        return 0;
    }
    if (g_bsp_state_15 == 0U) {
        return K22_BSP_COLLISION_HEADER_BYTES;
    }

    total_bytes = K22_BSP_COLLISION_HEADER_BYTES;
    region = bsp->regions_base;
    for (idx = 0; idx < bsp->region_count; ++idx) {
        s32 region_bytes = region->count_a * K22_BSP_REGION_ELEM_A_BYTES +
                           region->count_b * K22_BSP_REGION_ELEM_B_BYTES;
        total_bytes += region_bytes;
        region = (const K22EntityBspRegion *)(region->payload + region_bytes);
    }
    return total_bytes;
}

void CWorldEntityMgr_GetEntityBoundingBoxCenter(const K22SpatialEntity *entity, K22Vec3f *out_center)
{
    out_center->x = (entity->render.vis_bmax.x + entity->render.vis_bmin.x) * 0.5f + entity->render.world_pos.x;
    out_center->y = (entity->render.vis_bmax.y + entity->render.vis_bmin.y) * 0.5f + entity->render.world_pos.y;
    out_center->z = (entity->render.vis_bmax.z + entity->render.vis_bmin.z) * 0.5f + entity->render.world_pos.z;
}

u32 CWorldEntityMgr_TestEntityLeafVisibility(const u8 *pvs_bitset, const K22EntityRenderState *render_state)
{
    u8 leaf_count;
    s32 idx;

    if (*g_ack_d3d_nobsp != 0) {
        return 1U;
    }
    if (g_active_view != NULL && (g_active_view->base.flags & K22_VIEW_FLAG_NOCULL) != 0) {
        return 1U;
    }
    leaf_count = render_state->touched_leaf_count;
    if (leaf_count == K22_LEAF_PVS_OVERFLOW) {
        return 1U;
    }
    for (idx = 0; idx < (s32)leaf_count; ++idx) {
        s16 leaf_idx = render_state->touched_leaves[idx];
        u8 bit_mask = (u8)(1U << ((u8)leaf_idx & 7U));
        if ((pvs_bitset[leaf_idx >> 3] & bit_mask) != 0U) {
            return 1U;
        }
    }
    return 0U;
}

u8 *CWorldEntityMgr_DecompressLeafPvs(const u8 *compressed_pvs, const K22SpatialAssetDesc *level_asset)
{
    const K22WmbLevelData *bsp = (const K22WmbLevelData *)level_asset->data;
    s32 pvs_bytes = (bsp->num_nodes + 7) >> 3;
    u8 *pvs_dst = (u8 *)(void *)&g_ent_state_101;
    u8 *cursor = pvs_dst;
    const u8 *src = compressed_pvs;

    if (*g_ack_d3d_nobsp != 0 ||
        (g_active_view != NULL && (g_active_view->base.flags & K22_VIEW_FLAG_NOCULL) != 0) ||
        compressed_pvs == NULL) {
        if (pvs_bytes != 0) {
            memset(pvs_dst, K22_ENTITY_LOOKUP_FILL_BYTE, (size_t)pvs_bytes);
        }
        return pvs_dst;
    }

    do {
        if (*src == 0U) {
            u32 zero_count = (u32)src[1];
            src += 2;
            if (zero_count != 0U) {
                memset(cursor, 0, zero_count);
                cursor += zero_count;
            }
        } else {
            *cursor = *src;
            ++cursor;
            ++src;
        }
    } while ((s32)(cursor - pvs_dst) < pvs_bytes);

    return pvs_dst;
}

void CWorldEntityMgr_ComputeSweptBoxBounds(
    const K22Vec3f *start_pos,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs,
    const K22Vec3f *end_pos,
    K22Vec3f *out_mins,
    K22Vec3f *out_maxs)
{
    compute_swept_axis(start_pos->x, end_pos->x, box_mins->x, box_maxs->x, &out_mins->x, &out_maxs->x);
    compute_swept_axis(start_pos->y, end_pos->y, box_mins->y, box_maxs->y, &out_mins->y, &out_maxs->y);
    compute_swept_axis(start_pos->z, end_pos->z, box_mins->z, box_maxs->z, &out_mins->z, &out_maxs->z);
}

u8 CWorldEntityMgr_ClassifyBoxToPlane(
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs,
    const K22WmbPlane *plane)
{
    f32 dist_front = 0.0f;
    f32 dist_back = 0.0f;
    u8 sides = 0U;

    if (plane->signbits <= K22_PLANE_SIGNBITS_MAX) {
        f32 front_x = ((plane->signbits & K22_PLANE_SIGNBIT_X) != 0U) ? box_mins->x : box_maxs->x;
        f32 front_y = ((plane->signbits & K22_PLANE_SIGNBIT_Y) != 0U) ? box_mins->y : box_maxs->y;
        f32 front_z = ((plane->signbits & K22_PLANE_SIGNBIT_Z) != 0U) ? box_mins->z : box_maxs->z;
        f32 back_x = ((plane->signbits & K22_PLANE_SIGNBIT_X) != 0U) ? box_maxs->x : box_mins->x;
        f32 back_y = ((plane->signbits & K22_PLANE_SIGNBIT_Y) != 0U) ? box_maxs->y : box_mins->y;
        f32 back_z = ((plane->signbits & K22_PLANE_SIGNBIT_Z) != 0U) ? box_maxs->z : box_mins->z;

        dist_front = front_x * plane->normal[0] + front_y * plane->normal[1] + front_z * plane->normal[2];
        dist_back = back_x * plane->normal[0] + back_y * plane->normal[1] + back_z * plane->normal[2];
    }

    if (dist_front >= plane->dist) {
        sides = K22_BOX_PLANE_FRONT;
    }
    if (dist_back < plane->dist) {
        sides |= K22_BOX_PLANE_BACK;
    }
    return sides;
}

void CWorldEntityMgr_InsertionSort64(K22Record64 *first, K22Record64 *last, K22CompareRecord64Fn cmp)
{
    K22Record64 *cur;

    if (first == last) {
        return;
    }
    for (cur = first + 1; cur != last; ++cur) {
        if (cmp(cur, first) != 0U) {
            if (first != cur && cur != cur + 1) {
                CWorldEntityMgr_RotateRange64(first, cur, cur + 1);
            }
        } else {
            K22Record64 *prev = cur - 1;
            if (cmp(cur, prev) != 0U) {
                K22Record64 *insert_pos = prev;
                while (cmp(cur, insert_pos - 1) != 0U) {
                    --insert_pos;
                }
                if (insert_pos != cur && cur != cur + 1) {
                    CWorldEntityMgr_RotateRange64(insert_pos, cur, cur + 1);
                }
            }
        }
    }
}

void CWorldEntityMgr_MergeLeavesPvsForPoint(const K22Vec3f *point, const WmbLoaderK22WmbBspNode *node)
{
    const K22WmbBspLeaf *leaf;

    while (node->contents >= 0) {
        const K22WmbPlane *plane = node->plane;
        const WmbLoaderK22WmbBspNode *front_child = node->children[0];
        const WmbLoaderK22WmbBspNode *back_child = node->children[1];
        f32 dist = (plane->normal[0] * point->x +
                    plane->normal[1] * point->y +
                    plane->normal[2] * point->z) - plane->dist;

        if (dist > K22_BSP_PVS_DIST_EPSILON) {
            node = front_child;
        } else {
            if (dist >= -K22_BSP_PVS_DIST_EPSILON) {
                CWorldEntityMgr_MergeLeavesPvsForPoint(point, front_child);
            }
            node = back_child;
        }
    }

    leaf = (const K22WmbBspLeaf *)(const void *)node;
    if (leaf->contents != K22_BSP_CONTENTS_SOLID) {
        const K22SpatialAssetDesc *level_asset = (const K22SpatialAssetDesc *)(uintptr_t)(u32)g_level_render_ready;
        const K22WmbLevelData *bsp = (const K22WmbLevelData *)level_asset->data;
        const u8 *leaf_pvs = (leaf == bsp->leaves_as_nodes)
            ? (const u8 *)(const void *)&g_bsp_state_42
            : CWorldEntityMgr_DecompressLeafPvs(leaf->vis_ptr, level_asset);
        u8 *merged_pvs = (u8 *)(void *)&g_ent_state_98;
        s32 byte_count = (s32)g_ent_state_96;
        s32 idx;

        for (idx = 0; idx < byte_count; ++idx) {
            merged_pvs[idx] |= leaf_pvs[idx];
        }
    }
}

void CWorldEntityMgr_MarkPvsVisibleEntities(void)
{
    const K22SpatialAssetDesc *level_asset;
    const K22WmbLevelData *level_bsp;
    const K22WmbBspLeaf *curr_leaf;
    const u8 *pvs_bits;
    K22WmbLevelData *bsp;
    s32 leaf_count;
    s32 idx;

    if (g_ent_state_100 == g_ent_state_99 &&
        *g_ack_d3d_nobsp == 0 &&
        (g_active_view == NULL || (g_active_view->base.flags & K22_VIEW_FLAG_NOCULL) == 0)) {
        return;
    }

    level_asset = (const K22SpatialAssetDesc *)(uintptr_t)(u32)g_level_render_ready;
    level_bsp = (const K22WmbLevelData *)level_asset->data;
    g_ren_state_18 += 1U;
    g_ent_state_100 = g_ent_state_99;

    curr_leaf = (const K22WmbBspLeaf *)(uintptr_t)g_ent_state_99;
    pvs_bits = (curr_leaf == level_bsp->leaves_as_nodes)
        ? (const u8 *)(const void *)&g_bsp_state_42
        : CWorldEntityMgr_DecompressLeafPvs(curr_leaf->vis_ptr, level_asset);

    bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_14;
    leaf_count = bsp->num_nodes;
    for (idx = 0; idx < leaf_count; ++idx) {
        u8 bit_mask = (u8)(1U << ((u8)idx & 7U));
        if ((pvs_bits[idx >> 3] & bit_mask) != 0U) {
            WmbLoaderK22WmbBspNode *walk_node = (WmbLoaderK22WmbBspNode *)(void *)&bsp->leaves_as_nodes[idx + 1];
            while (walk_node != NULL && walk_node->pad_0x0004 != g_ren_state_18) {
                walk_node->pad_0x0004 = g_ren_state_18;
                walk_node = (WmbLoaderK22WmbBspNode *)walk_node->parent;
            }
        }
    }
}

void CWorldEntityMgr_FindTouchedBspLeaves(
    K22EntityRenderState *render_state,
    const WmbLoaderK22WmbBspNode *node,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs)
{
    if (node->contents == K22_BSP_CONTENTS_SOLID) {
        return;
    }

    while (node->contents >= 0) {
        const K22WmbPlane *plane = node->plane;
        u8 sides;

        if ((s8)plane->type < K22_PLANE_AXIAL_LIMIT) {
            const f32 *mins_arr = &box_mins->x;
            const f32 *maxs_arr = &box_maxs->x;
            s32 axis = (s32)(s8)plane->type;

            if (plane->dist <= mins_arr[axis]) {
                sides = K22_BOX_PLANE_FRONT;
            } else if (plane->dist < maxs_arr[axis]) {
                sides = K22_BOX_PLANE_BOTH;
            } else {
                sides = K22_BOX_PLANE_BACK;
            }
        } else {
            sides = CWorldEntityMgr_ClassifyBoxToPlane(box_mins, box_maxs, plane);
        }

        const WmbLoaderK22WmbBspNode *back_child = node->children[1];

        if ((sides & K22_BOX_PLANE_FRONT) != 0U) {
            CWorldEntityMgr_FindTouchedBspLeaves(render_state, node->children[0], box_mins, box_maxs);
        }
        if ((sides & K22_BOX_PLANE_BACK) == 0U) {
            return;
        }
        node = back_child;
        if (node->contents == K22_BSP_CONTENTS_SOLID) {
            return;
        }
    }

    if (render_state->touched_leaf_count < K22_LEAF_PVS_MAX) {
        const K22WmbLevelData *bsp = (const K22WmbLevelData *)(uintptr_t)g_bsp_state_14;
        const K22WmbBspLeaf *leaf = (const K22WmbBspLeaf *)(const void *)node;
        s32 leaf_idx = (s32)(leaf - bsp->leaves_as_nodes) - 1;

        render_state->touched_leaves[render_state->touched_leaf_count] = (s16)leaf_idx;
        render_state->touched_leaf_count = (u8)(render_state->touched_leaf_count + 1U);
    } else if (render_state->touched_leaf_count != K22_LEAF_PVS_OVERFLOW) {
        render_state->touched_leaf_count = K22_LEAF_PVS_OVERFLOW;
    }
}

void CWorldEntityMgr_UpdateEntityVisualBoundingBox(K22SpatialEntity *entity)
{
    const K22SpatialAssetDesc *asset = entity->asset;

    if (asset == NULL) {
        return;
    }

    if ((asset->flags & K22_ASSET_TYPE_WMB) == 0U) {
        CWorldEntityMgr_MultiplyVec3ComponentWise(&asset->min_bounds, &entity->render.world_scale, &entity->render.vis_bmin);
        CWorldEntityMgr_MultiplyVec3ComponentWise(&asset->max_bounds, &entity->render.world_scale, &entity->render.vis_bmax);
    } else {
        entity->render.vis_bmin = asset->min_bounds;
        entity->render.vis_bmax = asset->max_bounds;
    }

    if ((asset->flags & K22_ASSET_TYPE_TERRAIN) == 0U) {
        f32 min_ext = entity->render.vis_bmin.x;
        f32 max_ext = entity->render.vis_bmax.x;
        f32 sym_min;
        f32 sym_max;

        if (entity->render.vis_bmin.y <= min_ext) {
            min_ext = entity->render.vis_bmin.y;
        }
        if (entity->render.vis_bmin.z <= min_ext) {
            min_ext = entity->render.vis_bmin.z;
        }
        if (max_ext <= entity->render.vis_bmax.y) {
            max_ext = entity->render.vis_bmax.y;
        }
        if (max_ext <= entity->render.vis_bmax.z) {
            max_ext = entity->render.vis_bmax.z;
        }

        sym_min = (min_ext < -max_ext) ? min_ext : -max_ext;
        sym_max = (-min_ext <= max_ext) ? max_ext : -min_ext;

        entity->render.vis_bmin.x = sym_min;
        entity->render.vis_bmin.y = sym_min;
        entity->render.vis_bmin.z = sym_min;
        entity->render.vis_bmax.x = sym_max;
        entity->render.vis_bmax.y = sym_max;
        entity->render.vis_bmax.z = sym_max;
    }
}

u8 K22_THISCALL CWorldEntityMgr_TestRayAgainstBspLeafPolygons(
    K22MeshBindingObj *self,
    const K22Vec3f *ray_pos,
    K22BspLeafHolder *leaf_holder)
{
    const K22WmbBspLeaf *leaf;
    const WmbLoaderK22WmbSurface *const *surf_list;
    const void *bsp_data;
    s32 surf_count;
    s32 idx;

    if (leaf_holder->leaf_index == -1) {
        return 0U;
    }

    leaf = leaf_holder->leaf;
    surf_list = (const WmbLoaderK22WmbSurface *const *)leaf->first_marksurface;
    bsp_data = self->vptr->get_bsp_data(self);
    surf_count = (s32)leaf->num_marksurfaces;

    for (idx = 0; idx < surf_count; ++idx) {
        const WmbLoaderK22WmbSurface *surf = surf_list[idx];
        const K22WmbPlane *plane = surf->plane;
        f32 dist = (plane->normal[0] * ray_pos->x +
                    plane->normal[1] * ray_pos->y +
                    plane->normal[2] * ray_pos->z) - plane->dist;

        if (dist >= -K22_LEAF_RAY_PLANE_EPSILON && dist <= K22_LEAF_RAY_PLANE_EPSILON) {
            const K22WmbTexInfo *texinfo = surf->texinfo;
            f32 u_val = texinfo->vecs[0][0] * ray_pos->x +
                        texinfo->vecs[0][1] * ray_pos->y +
                        texinfo->vecs[0][2] * ray_pos->z +
                        texinfo->vecs[0][3];
            f32 v_val = texinfo->vecs[1][0] * ray_pos->x +
                        texinfo->vecs[1][1] * ray_pos->y +
                        texinfo->vecs[1][2] * ray_pos->z +
                        texinfo->vecs[1][3];
            s32 u_coord = (s32)(u_val - (f32)surf->tex_mins[0]);
            s32 v_coord = (s32)(v_val - (f32)surf->tex_mins[1]);

            if (u_coord >= 0 && v_coord >= 0 &&
                u_coord <= surf->extents[0] && v_coord <= surf->extents[1]) {
                CCollisionBsp_SampleBspFaceLightmap(leaf_holder, bsp_data, surf, texinfo, u_coord, v_coord);
                return 1U;
            }
        }
    }

    return 0U;
}

void CWorldEntityMgr_InitEntityCollisionHullMinMax(K22SpatialEntity *entity)
{
    const K22SpatialAssetDesc *asset = entity->asset;
    K22Vec3f bmin;
    K22Vec3f bmax;
    u32 hull_mode;

    if (asset == NULL) {
        return;
    }

    if ((asset->flags & K22_ASSET_TYPE_MESH_SCALE_MASK) == 0U) {
        bmin = asset->min_bounds;
        bmax = asset->max_bounds;
    } else {
        K22Vec3f scale_vec;
        scale_vec.x = (f32)entity->base.scale_x / ACKNEX_FIXED_SCALE_F;
        scale_vec.y = (f32)entity->base.scale_y / ACKNEX_FIXED_SCALE_F;
        scale_vec.z = (f32)entity->base.scale_z / ACKNEX_FIXED_SCALE_F;
        CWorldEntityMgr_MultiplyVec3ComponentWise(&asset->min_bounds, &scale_vec, &bmin);
        CWorldEntityMgr_MultiplyVec3ComponentWise(&asset->max_bounds, &scale_vec, &bmax);
    }

    hull_mode = (u32)entity->base.eflags & K22_HULL_MODE_MASK;
    if (hull_mode == 0U) {
        f32 footprint_span = (bmax.y - bmin.y) + (bmax.x - bmin.x);

        if (*g_ack_enable_polycollision < K22_HULL_POLY_THRESHOLD) {
            f32 narrow_max = (f32)g_ack_hull_narrowmax[1] / ACKNEX_FIXED_SCALE_F;
            if (footprint_span >= narrow_max * K22_HULL_NARROW_SCALE) {
                hull_mode = K22_HULL_MODE_NARROW;
            } else if (footprint_span >= narrow_max) {
                hull_mode = K22_HULL_MODE_FAT;
            }
        } else {
            hull_mode = K22_HULL_MODE_POLY;
        }
        entity->base.eflags |= (s32)hull_mode;
    }

    if (hull_mode != K22_HULL_MODE_POLY) {
        asset = entity->asset;
        if ((asset->flags & K22_ASSET_TYPE_WMB) != 0U) {
            f32 min_xy = (asset->min_bounds.x <= asset->min_bounds.y) ? asset->min_bounds.x : asset->min_bounds.y;
            f32 min_z_pad = asset->min_bounds.z - K22_HULL_WMB_PAD_Z;
            f32 min_xy_pad = min_xy - K22_HULL_WMB_PAD_XY;
            f32 min_bound = (min_xy_pad <= min_z_pad) ? min_xy_pad : min_z_pad;

            f32 max_xy = (asset->max_bounds.x <= asset->max_bounds.y) ? asset->max_bounds.y : asset->max_bounds.x;
            f32 max_z_pad = asset->max_bounds.z + K22_HULL_WMB_PAD_Z;
            f32 max_xy_pad = max_xy + K22_HULL_WMB_PAD_XY;
            f32 max_bound = (max_xy_pad <= max_z_pad) ? max_z_pad : max_xy_pad;

            f32 sym_min = (min_bound < -max_bound) ? min_bound : -max_bound;
            f32 sym_max = (-min_bound <= max_bound) ? max_bound : -min_bound;

            bmin.x = sym_min;
            bmin.y = sym_min;
            bmin.z = sym_min;
            bmax.x = sym_max;
            bmax.y = sym_max;
            bmax.z = sym_max;
        } else if ((asset->flags & K22_ASSET_TYPE_MODSPR_MASK) != 0U) {
            f32 center_x = (bmax.x + bmin.x) * 0.5f;
            f32 center_y = (bmax.y + bmin.y) * 0.5f;
            f32 half_lo = (bmin.y + bmin.x) * 0.5f;
            f32 half_hi = (bmax.y + bmax.x) * 0.5f;

            if (half_hi > K22_HULL_MODEL_CLAMP) {
                half_hi -= (half_hi - K22_HULL_MODEL_CLAMP) * 0.5f;
            }
            if (half_lo < -K22_HULL_MODEL_CLAMP) {
                half_lo -= (half_lo + K22_HULL_MODEL_CLAMP) * 0.5f;
            }
            bmin.x = half_lo + center_x;
            bmin.y = half_lo + center_y;
            bmax.x = half_hi + center_x;
            bmax.y = half_hi + center_y;
        }
    }

    entity->base.bmin.x = (var)(s32)(bmin.x * ACKNEX_FIXED_SCALE_F);
    entity->base.bmin.y = (var)(s32)(bmin.y * ACKNEX_FIXED_SCALE_F);
    entity->base.bmin.z = (var)(s32)(bmin.z * ACKNEX_FIXED_SCALE_F);
    entity->base.bmax.x = (var)(s32)(bmax.x * ACKNEX_FIXED_SCALE_F);
    entity->base.bmax.y = (var)(s32)(bmax.y * ACKNEX_FIXED_SCALE_F);
    entity->base.bmax.z = (var)(s32)(bmax.z * ACKNEX_FIXED_SCALE_F);
}

u8 *CWorldEntityMgr_BuildVisibleLeafBitset(const K22Vec3f *eye_pos)
{
    const K22WmbLevelData *bsp = (const K22WmbLevelData *)(uintptr_t)g_bsp_state_14;
    s32 bitset_bytes;
    u8 *bitset_buf;

    if (bsp->bsp_nodes == NULL) {
        return NULL;
    }

    bitset_bytes = (bsp->num_nodes + 0x1F) >> 3;
    g_ent_state_96 = (u32)bitset_bytes;
    bitset_buf = (u8 *)(void *)&g_ent_state_98;
    memset(bitset_buf, 0, (size_t)bitset_bytes);
    CWorldEntityMgr_MergeLeavesPvsForPoint(eye_pos, bsp->bsp_nodes);
    return bitset_buf;
}

void CWorldEntityMgr_UpdateEntityCollisionBounds(K22SpatialEntity *entity, K22Vec3f *vec_a, K22Vec3f *vec_b)
{
    K22Mat3x3 *shared_rot = (K22Mat3x3 *)(void *)&g_ren_state_404;

    if (entity == (K22SpatialEntity *)(uintptr_t)g_bsp_state_13) {
        return;
    }
    if (entity->base.pan == 0 && entity->base.tilt == 0 && entity->base.roll == 0) {
        return;
    }

    if ((entity->base.eflags & K22_EFLAG_ROT_DIRTY) == 0) {
        CWorldEntityMgr_CopyMatrix3x3(&entity->rot_mat, shared_rot);
    } else {
        K22Vec3f angles_deg;
        Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->base.pan, &angles_deg);
        CRenderEngine_UpdateCollisionBoundingBox(&angles_deg);
        CWorldEntityMgr_CopyMatrix3x3(shared_rot, &entity->rot_mat);
        entity->base.eflags &= ~K22_EFLAG_ROT_DIRTY;
    }

    CWorldEntityMgr_ForwardToPhysicsMgr(vec_a);
    CWorldEntityMgr_ForwardToPhysicsMgr(vec_b);
}

void CWorldEntityMgr_UpdateWorldBspTree(K22EntityRenderState *render_state)
{
    K22Vec3f world_mins;
    K22Vec3f world_maxs;
    const K22WmbLevelData *bsp;

    world_mins.x = render_state->vis_bmin.x + render_state->world_pos.x;
    world_mins.y = render_state->vis_bmin.y + render_state->world_pos.y;
    world_mins.z = render_state->vis_bmin.z + render_state->world_pos.z;
    world_maxs.x = render_state->vis_bmax.x + render_state->world_pos.x;
    world_maxs.y = render_state->vis_bmax.y + render_state->world_pos.y;
    world_maxs.z = render_state->vis_bmax.z + render_state->world_pos.z;

    bsp = (const K22WmbLevelData *)(uintptr_t)g_bsp_state_14;
    if (bsp != NULL) {
        CWorldEntityMgr_SetEntityLODState(render_state, bsp->bsp_nodes, &world_mins, &world_maxs);
    }
}

void CWorldEntityMgr_RenderVisibleEntitiesByPass(s32 pass_mode)
{
    K22SpatialEntity **ent_list;
    s32 ent_count;
    s32 idx;

    if ((g_active_view->base.flags & K22_VIEW_FLAG_SKIP_ENTS) != 0 ||
        *g_ack_draw_entities == 0 ||
        (s32)g_ent_state_70 <= 0) {
        return;
    }

    ent_list = (K22SpatialEntity **)(uintptr_t)g_ent_state_68;
    ent_count = (s32)g_ent_state_70;
    for (idx = 0; idx < ent_count; ++idx) {
        K22SpatialEntity *ent = ent_list[idx];
        u32 asset_flags;
        bool should_render = true;

        g_bsp_state_43 = (u32)(uintptr_t)ent;
        if (pass_mode == K22_RENDER_PASS_OPAQUE) {
            if ((ent->render.internal_flags & K22_ENT_IFLAG_CAST_ONLY) != 0U) {
                should_render = false;
            }
        } else if (pass_mode == K22_RENDER_PASS_SHADOW) {
            if ((ent->render.internal_flags & K22_ENT_IFLAG_SHADOW_CAST) == 0U) {
                should_render = false;
            }
        } else if (pass_mode == K22_RENDER_PASS_CAST) {
            if ((ent->render.internal_flags & K22_ENT_IFLAG_CAST_ONLY) == 0U) {
                should_render = false;
            }
        }

        if (!should_render) {
            continue;
        }

        g_bsp_state_41 = (u32)ent->base.link.index;
        CWorldEntityMgr_CalcEntityCameraVector();
        asset_flags = ent->render.active_asset->flags;

        if ((asset_flags & K22_ASSET_TYPE_SPRITE) != 0U) {
            if (CWorldEntityMgr_CullEntityFrustum() != K22_FRUSTUM_CULLED) {
                CRenderEngine_OrientClipAndRenderSpriteEntity();
            }
        } else if ((asset_flags & K22_ASSET_TYPE_MODEL_TERRAIN_MASK) != 0U) {
            const K22SpatialEntity *active_ent;

            CWorldEntityMgr_UpdateEntityAmbientJitter();
            CRenderEngine_TraceEntityFloorHeightAndLight();
            active_ent = (const K22SpatialEntity *)(uintptr_t)g_bsp_state_43;

            if (pass_mode == K22_RENDER_PASS_SHADOW) {
                if ((active_ent->render.internal_flags & K22_ENT_IFLAG_IN_BBOX) == 0U) {
                    g_ren_state_330 = g_ent_state_97;
                    if (CRenderEngine_PrepareModelFrameBoundsAndLOD() != 0U) {
                        CWorldEntityMgr_RenderModelEntity();
                    }
                    g_ren_state_330 = 0U;
                }
            } else if ((active_ent->render.internal_flags & K22_ENT_IFLAG_SKIP_RENDER) == 0U) {
                if (CRenderEngine_PrepareModelFrameBoundsAndLOD() != 0U) {
                    CWorldEntityMgr_RenderModelEntity();
                }
            }
        } else if ((asset_flags & K22_ASSET_TYPE_WMB) != 0U) {
            CWorldEntityMgr_RenderPortalOrMirrorSubView();
        }
    }
}

void CWorldEntityMgr_RenderPortalOrMirrorSubView(void)
{
    const K22SpatialEntity *ent;
    const K22SpatialAssetDesc *sub_asset;
    const K22WmbLevelData *sub_bsp;
    u32 entity_handle;

    if (Acknex_ResolveActiveEntityLODMesh() == NULL) {
        return;
    }
    if (CWorldEntityMgr_CullEntityFrustum() == K22_FRUSTUM_CULLED) {
        return;
    }

    ent = (const K22SpatialEntity *)(uintptr_t)g_bsp_state_43;
    entity_handle = (u32)ent->base.link.index;
    g_ren_state_481 = entity_handle;
    g_bsp_state_41 = entity_handle;

    sub_asset = (const K22SpatialAssetDesc *)(uintptr_t)g_ren_state_482;
    sub_bsp = (const K22WmbLevelData *)sub_asset->data;
    *g_ack_num_visents += K22_VISENT_PORTAL_INC;
    g_ren_state_478 = (u32)(uintptr_t)sub_bsp->vertices;

    CWorldEntityMgr_CalcEntityCameraVector();
    CRenderEngine_SetupMirrorReflectionClipPlane();
    CRenderEngine_SyncPortalViewPosition();
    CRenderEngine_TransformFrustumPlanesToWorldSpace();
    CRenderEngine_ComputeEntityAmbientBrightness();
    CRenderEngine_SetupModulatedSingleTexStates();
    CParticlePoolMgr_RenderParticleBatches((void *)(uintptr_t)g_ren_state_482);
    CWorldEntityMgr_CopyMatrix3x3(
        (const K22Mat3x3 *)(const void *)&g_ent_state_95,
        (K22Mat3x3 *)(void *)&g_ren_state_134);

    g_ren_state_475 = g_ren_state_462;
    g_ren_state_476 = g_ren_state_463;
    g_ren_state_477 = g_ren_state_464;

    g_ren_state_405 = g_ren_state_430;
    g_ren_state_406 = g_ren_state_431;
    g_ren_state_407 = g_ren_state_432;
    g_ren_state_408 = g_ren_state_433;
    g_ren_state_409 = g_ren_state_434;
    g_ren_state_410 = g_ren_state_435;
    g_ren_state_411 = g_ren_state_436;
    g_ren_state_412 = g_ren_state_437;
    g_ren_state_413 = g_ren_state_438;
    g_ren_state_414 = g_ren_state_439;
    g_ren_state_415 = g_ren_state_440;
    g_ren_state_416 = g_ren_state_441;
    g_ren_state_417 = g_ren_state_442;
    g_ren_state_418 = g_ren_state_443;
    g_ren_state_419 = g_ren_state_444;
    g_ren_state_420 = g_ren_state_445;
    g_ren_state_421 = g_ren_state_446;
    g_ren_state_422 = g_ren_state_447;
    g_ren_state_423 = g_ren_state_448;
    g_ren_state_424 = g_ren_state_449;
    g_ren_state_425 = g_ren_state_450;
    g_ren_state_426 = g_ren_state_451;
    g_ren_state_427 = g_ren_state_452;
    g_ren_state_428 = g_ren_state_453;

    g_ren_state_481 = 0U;
}

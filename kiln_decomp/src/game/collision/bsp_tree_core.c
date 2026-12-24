/* Core BSP collision hull queries, triangle ray intersection, sector KD-tree, and gamma LUT builders. */

#include "collision/bsp_tree_core.h"
#include <math.h>
#include <string.h>

s32 CBspCollisionTree_ClampEntityFrameIndex(const K22BspColliderEntity *entity)
{
    s32 frame_idx;
    s32 max_frame;
    const K22BspAssetHeader *asset;

    frame_idx = (entity->base.frame >> 10) - 1;
    if (frame_idx < 0) {
        return 0;
    }

    asset = (const K22BspAssetHeader *)entity->asset;
    max_frame = asset->num_frames - 1;
    if (max_frame < frame_idx) {
        frame_idx = max_frame;
    }
    return frame_idx;
}

void K22_THISCALL CBspCollisionTree_TransformNodeByEntity(K22BspNodeTransformPair *node_pair)
{
    const K22BspEntityBoneHolder *bone_holder;
    const K22BspBoneEntry *bone_entry;

    if (node_pair->bone_index < 0) {
        return;
    }

    bone_holder = (const K22BspEntityBoneHolder *)(uintptr_t)g_bsp_state_43;
    bone_entry = &bone_holder->bones[node_pair->bone_index];
    if (bone_holder->bones == NULL || bone_entry->type != K22_BSP_BONE_TYPE_ATTACHED) {
        return;
    }

    mw_proc_0047ca34(&node_pair->pos, &node_pair->pos, &bone_entry->world_mat);
    mw_proc_0047cb47(&node_pair->normal, &node_pair->normal, &bone_entry->world_mat);
}

void CBspCollisionTree_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec)
{
    f32 in_x;
    f32 in_y;
    f32 in_z;

    in_x = in_vec->x;
    in_y = in_vec->y;
    in_z = in_vec->z;

    out_vec->x = in_x * mat->m[0][0] + in_y * mat->m[1][0] + in_z * mat->m[2][0];
    out_vec->y = in_x * mat->m[0][1] + in_y * mat->m[1][1] + in_z * mat->m[2][1];
    out_vec->z = in_x * mat->m[0][2] + in_y * mat->m[1][2] + in_z * mat->m[2][2];
}

void K22_FASTCALL CBspCollisionTree_CalcBoundingRadius(K22Vec3f *vec)
{
    const K22Mat3x3 *rot_matrix;

    rot_matrix = (const K22Mat3x3 *)(const void *)&g_ren_state_404;
    CBspCollisionTree_TransformVectorByMatrix3x3(vec, rot_matrix, vec);
}

f32 CBspCollisionTree_ComputePlaneBoxOffset(const K22BspClipPlane *plane)
{
    const K22BspTraceGlobalBlock *trace_state;
    f32 corner_x;
    f32 corner_y;
    f32 corner_z;
    f32 adjusted_dist;

    trace_state = (const K22BspTraceGlobalBlock *)(const void *)&g_bsp_state_66;

    if (plane->normal.x <= 0.0f) {
        corner_x = trace_state->hull_maxs[0];
    } else {
        corner_x = trace_state->hull_mins[0];
    }

    if (plane->normal.y <= 0.0f) {
        corner_y = trace_state->hull_maxs[1];
    } else {
        corner_y = trace_state->hull_mins[1];
    }

    adjusted_dist = (plane->dist - corner_x * plane->normal.x) - corner_y * plane->normal.y;

    if (0.0f < plane->normal.z) {
        corner_z = trace_state->hull_mins[2];
    } else {
        corner_z = trace_state->hull_maxs[2];
    }

    return adjusted_dist - corner_z * plane->normal.z;
}

s32 K22_FASTCALL CBspCollisionTree_TestPointContents(CBspCollisionTree *tree, s32 node_idx, const K22Vec3f *point)
{
    const K22BspHullTree *hull;
    const K22BspClipNode *nodes;
    const K22BspClipPlane *planes;
    const f32 *point_coords;

    hull = (const K22BspHullTree *)tree;
    if (hull->last_clipnode < 0) {
        return K22_BSP_CONTENTS_EMPTY_NODE;
    }

    nodes = hull->nodes;
    planes = hull->planes;
    point_coords = &point->x;

    while (node_idx >= 0) {
        const K22BspClipNode *node;
        const K22BspClipPlane *plane;
        s8 plane_type;
        f32 dot_val;

        node = &nodes[node_idx];
        plane = &planes[node->plane_index];
        plane_type = (s8)plane->type;

        if (plane_type < 3) {
            dot_val = point_coords[plane_type];
        } else {
            dot_val = plane->normal.x * point->x + plane->normal.y * point->y + plane->normal.z * point->z;
        }

        if (0.0f <= dot_val - plane->dist) {
            node_idx = node->children[0];
        } else {
            node_idx = node->children[1];
        }
    }

    g_bsp_state_65 = (u32)node_idx;
    return node_idx;
}

s32 K22_FASTCALL CBspCollisionTree_TestBoxContents(CBspCollisionTree *tree, s32 node_idx, const K22Vec3f *point)
{
    const K22BspTraceGlobalBlock *trace_state;
    const K22BspHullTree *hull;
    const K22BspClipNode *nodes;
    const K22BspClipPlane *planes;
    const f32 *point_coords;
    s32 is_box_hull;

    hull = (const K22BspHullTree *)tree;
    if (hull->last_clipnode < 0) {
        return K22_BSP_CONTENTS_EMPTY_NODE;
    }

    trace_state = (const K22BspTraceGlobalBlock *)(const void *)&g_bsp_state_66;
    nodes = hull->nodes;
    planes = hull->planes;
    point_coords = &point->x;
    is_box_hull = hull->is_box_hull;

    while (node_idx >= 0) {
        const K22BspClipNode *node;
        const K22BspClipPlane *plane;
        s32 plane_type;
        f64 signed_dist;

        node = &nodes[node_idx];
        plane = &planes[node->plane_index];
        plane_type = (s32)(s8)plane->type;

        if ((u8)is_box_hull == 0U) {
            f64 dot_val;

            if (plane_type < 3) {
                dot_val = (f64)point_coords[plane_type];
            } else {
                dot_val = (f64)plane->normal.x * (f64)point->x +
                          (f64)plane->normal.y * (f64)point->y +
                          (f64)plane->normal.z * (f64)point->z;
            }
            signed_dist = dot_val - (f64)plane->dist;
        } else if (plane_type < 3) {
            if (plane_type < 0) {
                signed_dist = -(f64)point_coords[plane_type + 3] -
                              ((f64)trace_state->hull_maxs[plane_type + 3] + (f64)plane->dist);
            } else {
                signed_dist = (f64)point_coords[plane_type] -
                              ((f64)plane->dist - (f64)trace_state->hull_mins[plane_type]);
            }
        } else {
            f32 box_offset;
            f32 plane_dot;

            box_offset = CBspCollisionTree_ComputePlaneBoxOffset(plane);
            plane_dot = plane->normal.x * point->x + plane->normal.y * point->y + plane->normal.z * point->z;
            signed_dist = (f64)plane_dot - (f64)box_offset;
        }

        if (0.0f <= (f32)signed_dist) {
            node_idx = node->children[0];
        } else {
            node_idx = node->children[1];
        }
    }

    g_bsp_state_65 = (u32)node_idx;
    return node_idx;
}

u8 K22_FASTCALL CBspCollisionTree_TraceSegmentAgainstBspHull(
    s32 node_idx,
    const K22Vec3f *start_pos,
    f32 start_frac,
    f32 end_frac,
    const K22Vec3f *end_pos)
{
    K22BspTraceGlobalBlock *trace_state;
    K22BspHullTree *hull_tree;
    const K22BspClipNode *node;
    const K22BspClipPlane *plane;
    const f32 *start_coords;
    const f32 *end_coords;
    f32 offset_dist;
    f32 start_dist;
    f32 end_dist;
    f32 split_num;
    f32 split_frac;
    f32 mid_frac;
    s32 front_side;
    s32 back_contents;
    K22Vec3f mid_point;
    const K22Vec3f *zero_vec;

    trace_state = (K22BspTraceGlobalBlock *)(void *)&g_bsp_state_66;

    if (node_idx < 0) {
        if (node_idx == K22_BSP_CONTENTS_SOLID_NODE) {
            trace_state->hit_flags |= K22_BSP_HIT_ANY_SOLID_MASK;
            return 1U;
        }
        trace_state->hit_flags &= K22_BSP_HIT_CLEAR_SOLID_MASK;
        if (node_idx != K22_BSP_CONTENTS_PASSABLE_NODE) {
            trace_state->hit_flags |= K22_BSP_HIT_START_PASSABLE_BIT;
            return 1U;
        }
        if ((trace_state->hit_flags & K22_BSP_HIT_INIT_PASSABLE_MASK) == 0U) {
            trace_state->hit_flags |= K22_BSP_HIT_PASSABLE_EX_BIT;
        }
        trace_state->hit_flags |= K22_BSP_HIT_ENTITY_BIT;
        return 1U;
    }

    hull_tree = (K22BspHullTree *)(uintptr_t)g_bsp_state_90;
    node = &hull_tree->nodes[node_idx];
    plane = &hull_tree->planes[node->plane_index];
    start_coords = &start_pos->x;
    end_coords = &end_pos->x;

    if ((u8)hull_tree->is_box_hull == 0U) {
        s8 plane_type;

        offset_dist = plane->dist;
        plane_type = (s8)plane->type;
        if (plane_type < 3) {
            start_dist = start_coords[plane_type] - offset_dist;
            end_dist = end_coords[plane_type];
        } else {
            start_dist = (plane->normal.x * start_pos->x +
                          plane->normal.y * start_pos->y +
                          plane->normal.z * start_pos->z) - offset_dist;
            end_dist = plane->normal.x * end_pos->x +
                       plane->normal.y * end_pos->y +
                       plane->normal.z * end_pos->z;
        }
    } else {
        s32 plane_type;

        plane_type = (s32)(s8)plane->type;
        if (plane_type < 3) {
            if (plane_type < 0) {
                offset_dist = trace_state->hull_maxs[plane_type + 3] + plane->dist;
                start_dist = -start_coords[plane_type + 3] - offset_dist;
                end_dist = -end_coords[plane_type + 3];
            } else {
                offset_dist = plane->dist - trace_state->hull_mins[plane_type];
                start_dist = start_coords[plane_type] - offset_dist;
                end_dist = end_coords[plane_type];
            }
        } else {
            offset_dist = CBspCollisionTree_ComputePlaneBoxOffset(plane);
            start_dist = (plane->normal.x * start_pos->x +
                          plane->normal.y * start_pos->y +
                          plane->normal.z * start_pos->z) - offset_dist;
            end_dist = plane->normal.x * end_pos->x +
                       plane->normal.y * end_pos->y +
                       plane->normal.z * end_pos->z;
        }
    }

    end_dist -= offset_dist;

    if (0.0f <= start_dist && 0.0f <= end_dist) {
        return CBspCollisionTree_TraceSegmentAgainstBspHull(node->children[0], start_pos, start_frac, end_frac, end_pos);
    }

    if (start_dist >= 0.0f) {
        front_side = 0;
        split_num = (f32)((f64)start_dist - (f64)K22_BSP_PLANE_EPSILON);
    } else {
        if (end_dist < 0.0f) {
            return CBspCollisionTree_TraceSegmentAgainstBspHull(node->children[1], start_pos, start_frac, end_frac, end_pos);
        }
        front_side = 1;
        split_num = (f32)((f64)start_dist + (f64)K22_BSP_PLANE_EPSILON);
    }

    split_frac = split_num / (start_dist - end_dist);
    if (split_frac < 0.0f) {
        split_frac = 0.0f;
    } else if (1.0f < split_frac) {
        split_frac = 1.0f;
    }

    mid_frac = (end_frac - start_frac) * split_frac + start_frac;
    mid_point.x = (end_pos->x - start_pos->x) * split_frac + start_pos->x;
    mid_point.y = (end_pos->y - start_pos->y) * split_frac + start_pos->y;
    mid_point.z = (end_pos->z - start_pos->z) * split_frac + start_pos->z;

    if (CBspCollisionTree_TraceSegmentAgainstBspHull(
            node->children[front_side], start_pos, start_frac, mid_frac, &mid_point) == 0U) {
        return 0U;
    }

    back_contents = CBspCollisionTree_TestBoxContents(
        (CBspCollisionTree *)(void *)hull_tree, node->children[front_side ^ 1], &mid_point);
    if ((back_contents & trace_state->solid_mask) != K22_BSP_CONTENTS_SOLID_NODE) {
        return CBspCollisionTree_TraceSegmentAgainstBspHull(
            node->children[front_side ^ 1], &mid_point, mid_frac, end_frac, end_pos);
    }

    if ((s32)g_bsp_state_65 == K22_BSP_CONTENTS_PASSABLE_NODE) {
        trace_state->hit_flags |= K22_BSP_HIT_EXTRA_PASSABLE_BIT;
    } else if ((s32)g_bsp_state_65 == K22_BSP_CONTENTS_SOLID_NODE) {
        trace_state->hit_flags |= K22_BSP_HIT_SOLID_BIT;
    }

    if ((trace_state->hit_flags & K22_BSP_HIT_ALL_SOLID_BIT) != 0U) {
        return 0U;
    }

    zero_vec = (const K22Vec3f *)(const void *)&g_bsp_state_17;
    if (front_side == 0) {
        trace_state->hit_plane.normal = plane->normal;
        trace_state->hit_plane.dist = plane->dist;
    } else {
        trace_state->hit_plane.normal.x = zero_vec->x - plane->normal.x;
        trace_state->hit_plane.normal.y = zero_vec->y - plane->normal.y;
        trace_state->hit_plane.normal.z = zero_vec->z - plane->normal.z;
        trace_state->hit_plane.dist = -plane->dist;
    }

    while (CBspCollisionTree_TestBoxContents(
               (CBspCollisionTree *)(void *)hull_tree, hull_tree->first_clipnode, &mid_point) == K22_BSP_CONTENTS_SOLID_NODE) {
        split_frac = (f32)((f64)split_frac - 0.1);
        if (split_frac < 0.0f) {
            break;
        }
        mid_frac = (end_frac - start_frac) * split_frac + start_frac;
        mid_point.x = (end_pos->x - start_pos->x) * split_frac + start_pos->x;
        mid_point.y = (end_pos->y - start_pos->y) * split_frac + start_pos->y;
        mid_point.z = (end_pos->z - start_pos->z) * split_frac + start_pos->z;
    }

    trace_state->hit_node = node->node_ptr;
    trace_state->fraction = mid_frac;
    trace_state->hit_pos = mid_point;
    trace_state->end_pos = mid_point;
    return 0U;
}

f32 K22_FASTCALL CBspCollisionTree_IntersectRayCollisionTriangle(
    const K22Vec3f *tri_verts,
    const K22Vec3f *ray_origin,
    const K22Vec3f *ray_dir)
{
    K22BspTraceGlobalBlock *trace_state;
    K22Vec3f edge1;
    K22Vec3f edge2;
    K22Vec3f pvec;
    K22Vec3f tvec;
    K22Vec3f qvec;
    f64 det_val;
    f64 inv_det;
    f32 bary_u;
    f32 bary_v;
    f32 hit_dist;

    edge1.x = tri_verts[1].x - tri_verts[0].x;
    edge1.y = tri_verts[1].y - tri_verts[0].y;
    edge1.z = tri_verts[1].z - tri_verts[0].z;

    edge2.x = tri_verts[2].x - tri_verts[0].x;
    edge2.y = tri_verts[2].y - tri_verts[0].y;
    edge2.z = tri_verts[2].z - tri_verts[0].z;

    CMath_VecCrossProduct(ray_dir, &edge2, &pvec);

    det_val = (f64)(pvec.z * edge1.z + pvec.y * edge1.y + pvec.x * edge1.x);
    if (det_val > K22_BSP_TRI_MIN_DENOM) {
        return 0.0f;
    }

    inv_det = 1.0 / det_val;
    tvec.x = ray_origin->x - tri_verts[0].x;
    tvec.y = ray_origin->y - tri_verts[0].y;
    tvec.z = ray_origin->z - tri_verts[0].z;

    bary_u = (f32)((f64)(tvec.z * pvec.z + tvec.y * pvec.y + tvec.x * pvec.x) * inv_det);
    if ((f64)bary_u < K22_BSP_TRI_BARY_MIN || (f64)bary_u > K22_BSP_TRI_BARY_MAX) {
        return 0.0f;
    }

    CMath_VecCrossProduct(&tvec, &edge1, &qvec);

    bary_v = (f32)((f64)(qvec.z * ray_dir->z + qvec.y * ray_dir->y + qvec.x * ray_dir->x) * inv_det);
    if ((f64)bary_v < K22_BSP_TRI_BARY_MIN || (f64)(bary_v + bary_u) > K22_BSP_TRI_BARY_MAX) {
        return 0.0f;
    }

    hit_dist = (f32)((f64)(qvec.z * edge2.z + qvec.y * edge2.y + qvec.x * edge2.x) * inv_det);
    trace_state = (K22BspTraceGlobalBlock *)(void *)&g_bsp_state_66;

    if (hit_dist < trace_state->fraction) {
        trace_state->fraction = (f32)fabs((f64)hit_dist * K22_BSP_HIT_FRACTION_SCALE);
        if (trace_state->fraction < 0.0f) {
            trace_state->fraction = 0.0f;
        }
        CMath_VecCrossProduct(&edge1, &edge2, &trace_state->hit_plane.normal);
    }

    return hit_dist;
}

K22BspSectorNode *CBspCollisionTree_BuildKdTreeRecursive(s32 depth, const K22Vec3f *mins, const K22Vec3f *maxs)
{
    K22BspSectorNode *sector_nodes;
    K22BspSectorNode *sector;
    s32 axis_idx;
    f32 split_val;
    K22Vec3f child1_mins;
    K22Vec3f child1_maxs;
    K22Vec3f child2_mins;
    K22Vec3f child2_maxs;

    sector_nodes = (K22BspSectorNode *)(void *)&g_bsp_collision_tree;
    sector = &sector_nodes[g_bsp_state_63];
    g_bsp_state_63 += 1U;

    sector->entities_head.next = &sector->entities_head;
    sector->entities_head.prev_ptr = &sector->entities_head.next;

    if (depth == K22_BSP_KDTREE_MAX_DEPTH) {
        sector->children[0] = NULL;
        sector->children[1] = NULL;
        sector->axis = K22_BSP_LEAF_MASK_ALL;
        return sector;
    }

    if (maxs->x - mins->x <= maxs->y - mins->y) {
        axis_idx = 1;
    } else {
        axis_idx = 0;
    }

    sector->axis = axis_idx;
    if (axis_idx == 0) {
        split_val = (f32)((f64)(mins->x + maxs->x) * 0.5);
    } else {
        split_val = (f32)((f64)(mins->y + maxs->y) * 0.5);
    }
    sector->dist = split_val;

    child1_mins = *mins;
    child1_maxs = *maxs;
    child2_mins = *mins;
    child2_maxs = *maxs;

    if (axis_idx == 0) {
        child2_mins.x = split_val;
        child1_maxs.x = split_val;
    } else {
        child2_mins.y = split_val;
        child1_maxs.y = split_val;
    }

    sector->children[0] = CBspCollisionTree_BuildKdTreeRecursive(depth + 1, &child2_mins, &child2_maxs);
    sector->children[1] = CBspCollisionTree_BuildKdTreeRecursive(depth + 1, &child1_mins, &child1_maxs);
    return sector;
}

void CBspCollisionTree_InitLevelCollisionTree(void)
{
    K22BspSectorNode *sector_nodes;
    const K22BspLevelBoundsHolder *level_bounds;

    sector_nodes = (K22BspSectorNode *)(void *)&g_bsp_collision_tree;
    memset(sector_nodes, 0, K22_BSP_SECTOR_NODE_COUNT * sizeof(K22BspSectorNode));
    g_bsp_state_63 = 0U;
    level_bounds = (const K22BspLevelBoundsHolder *)(uintptr_t)g_level_render_ready;
    CBspCollisionTree_BuildKdTreeRecursive(0, &level_bounds->mins, &level_bounds->maxs);
}

u32 K22_FASTCALL CBspCollisionTree_SampleHitSurfaceTextureAndPixel(
    K22WmbLevelData *bsp_data,
    WmbLoaderK22WmbBspNode *leaf_node,
    const K22Vec3f *hit_pos)
{
    WmbLoaderK22WmbSurface *surface;
    K22WmbTexInfo *last_texinfo;
    K22BspSampledRgb *sampled_rgb;
    s32 surf_idx;
    s32 tex_u;
    s32 tex_v;

    surface = &bsp_data->surfaces[leaf_node->firstface];
    g_bsp_state_49 = (u32)(uintptr_t)surface;
    last_texinfo = NULL;
    g_bsp_state_50 = 0U;
    tex_u = 0;
    tex_v = 0;
    sampled_rgb = (K22BspSampledRgb *)(void *)&g_bsp_state_53;

    for (surf_idx = 0; surf_idx < (s32)leaf_node->numfaces; surf_idx += 1) {
        K22WmbTexInfo *texinfo;

        texinfo = surface->texinfo;
        if (texinfo->texture != NULL) {
            s32 local_u;
            s32 local_v;

            g_bsp_state_64 = leaf_node->firstface + (u32)surf_idx;
            if (last_texinfo != texinfo) {
                last_texinfo = texinfo;
                g_bsp_state_48 = *(const u32 *)(const void *)&texinfo->anim_a;
                g_bsp_state_57 = *(const u32 *)(const void *)&texinfo->anim_b;
                g_bsp_state_56 = texinfo->flags;
                g_bsp_state_50 = (u32)(uintptr_t)texinfo;

                tex_u = (s32)(texinfo->vecs[0][0] * hit_pos->x +
                              texinfo->vecs[0][1] * hit_pos->y +
                              texinfo->vecs[0][2] * hit_pos->z +
                              texinfo->vecs[0][3]);
                tex_v = (s32)(texinfo->vecs[1][0] * hit_pos->x +
                              texinfo->vecs[1][1] * hit_pos->y +
                              texinfo->vecs[1][2] * hit_pos->z +
                              texinfo->vecs[1][3]);
            }

            local_u = tex_u - surface->tex_mins[0];
            local_v = tex_v - surface->tex_mins[1];
            if (local_u >= 0 && local_v >= 0 &&
                local_u <= surface->extents[0] && local_v <= surface->extents[1]) {
                if ((surface->flags & K22_BSP_SURF_SKY_OR_NODRAW) != 0U) {
                    g_bsp_state_89 = g_bsp_state_48 + 0x80U;
                    sampled_rgb->red = 0U;
                    sampled_rgb->green = 0U;
                    sampled_rgb->blue = 0U;
                    return g_bsp_state_89;
                }

                if (surface->samples == NULL) {
                    g_bsp_state_89 = 0U;
                    sampled_rgb->red = 0U;
                    sampled_rgb->green = 0U;
                    sampled_rgb->blue = 0U;
                    return 0U;
                }

                {
                    u32 shift_amt;
                    s32 shift_u;
                    s32 shift_v;

                    shift_amt = (u32)(surface->lightmap_shift & K22_BSP_SHIFT_MASK_5BIT);
                    shift_u = local_u >> shift_amt;
                    shift_v = local_v >> shift_amt;

                    if (bsp_data->lightmap_bytespp == 3) {
                        const u8 *pixel_rgb;
                        u32 avg_luma;

                        pixel_rgb = &surface->lightmap_pixels[(shift_v * 0x100 + shift_u) * 3];
                        sampled_rgb->red = pixel_rgb[0];
                        sampled_rgb->green = pixel_rgb[1];
                        sampled_rgb->blue = pixel_rgb[2];
                        avg_luma = ((u32)pixel_rgb[0] + (u32)pixel_rgb[1] + (u32)pixel_rgb[2]) / 3U;
                        g_bsp_state_89 = avg_luma + g_bsp_state_48;
                        return g_bsp_state_89;
                    }

                    if (bsp_data->lightmap_bytespp == 2) {
                        const u8 *pixel_bytes;
                        u16 pixel_565;
                        u8 chan_r;
                        u8 chan_g;
                        u8 chan_b;
                        u32 avg_luma;

                        pixel_bytes = &surface->lightmap_pixels[(shift_v * 0x100 + shift_u) * 2];
                        pixel_565 = *(const u16 *)(const void *)pixel_bytes;
                        chan_r = (u8)(pixel_bytes[0] << 3);
                        chan_g = (u8)((pixel_565 >> 3) & K22_RGB565_GREEN_SHIFT_MASK);
                        chan_b = (u8)(pixel_bytes[1] & K22_RGB565_GREEN_EXTRACT_MASK);
                        sampled_rgb->red = chan_r;
                        sampled_rgb->green = chan_g;
                        sampled_rgb->blue = chan_b;
                        avg_luma = ((u32)chan_r + (u32)chan_g + (u32)chan_b) / 3U;
                        g_bsp_state_89 = avg_luma + g_bsp_state_48;
                        return g_bsp_state_89;
                    }

                    {
                        s32 row_stride;
                        u8 pixel_gray;

                        row_stride = (surface->extents[0] >> shift_amt) + 1;
                        pixel_gray = surface->samples[row_stride * shift_v + shift_u];
                        sampled_rgb->red = pixel_gray;
                        sampled_rgb->green = pixel_gray;
                        sampled_rgb->blue = pixel_gray;
                        g_bsp_state_89 = (u32)pixel_gray + g_bsp_state_48;
                        return g_bsp_state_89;
                    }
                }
            }
        }

        surface += 1;
        g_bsp_state_49 = (u32)(uintptr_t)surface;
    }

    return 0U;
}

K22BspTraceResult *CBspCollisionTree_TraceBoxAgainstSingleEntity(
    K22BspTraceResult *out_result,
    const K22BspColliderEntity *entity,
    const K22Vec3f *start_pos,
    const K22Vec3f *end_pos,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs)
{
    K22BspTraceGlobalBlock *trace_state;
    const K22BspAssetHeader *asset;
    K22Vec3f entity_pos;
    K22Vec3f local_start;
    K22Vec3f local_end;
    K22BspClipPlane *box_planes;

    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->base.x, &entity_pos);

    trace_state = (K22BspTraceGlobalBlock *)(void *)&g_bsp_state_66;
    memset(trace_state, 0, sizeof(K22BspTraceResult));

    asset = (const K22BspAssetHeader *)entity->asset;

    if ((s8)(u8)asset->flags >= 0) {
        if ((asset->flags & K22_BSP_ASSET_BOX_HULL_MASK) == 0U) {
            u8 *model_base;
            u32 hull_offset;

            model_base = (u8 *)asset->model_data;
            hull_offset = 0x7CU;
            if ((g_bsp_state_52 & K22_BSP_TRACE_MODE_ENTITY_OFFS) != 0U && g_bsp_state_4 != 0U) {
                const K22BspOffsetStateEnt *off_ent;
                u32 hull_idx;

                off_ent = (const K22BspOffsetStateEnt *)(uintptr_t)g_bsp_state_4;
                hull_idx = off_ent->mode_flags & K22_BSP_TRACE_MODE_BITS_MASK;
                if (hull_idx > 2U) {
                    hull_idx = 2U;
                }
                hull_offset += hull_idx * sizeof(CBspCollisionTree);
            }
            g_bsp_state_90 = (u32)(uintptr_t)(model_base + hull_offset);

            local_start.x = start_pos->x - entity_pos.x;
            local_start.y = start_pos->y - entity_pos.y;
            local_start.z = start_pos->z - entity_pos.z;

            local_end.x = end_pos->x - entity_pos.x;
            local_end.y = end_pos->y - entity_pos.y;
            local_end.z = end_pos->z - entity_pos.z;

            CWorldEntityMgr_UpdateEntityCollisionBounds(
                (K22BspColliderEntity *)(uintptr_t)entity, &local_start, &local_end);
        } else {
            K22Vec3f ent_bmin;
            K22Vec3f ent_bmax;

            Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->base.bmin, &ent_bmin);
            Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->base.bmax, &ent_bmax);

            box_planes = (K22BspClipPlane *)trace_state->box_hull_tree.planes;
            box_planes[0].dist = ent_bmax.x - box_mins->x;
            box_planes[1].dist = ent_bmin.x - box_maxs->x;
            box_planes[2].dist = ent_bmax.y - box_mins->y;
            box_planes[3].dist = ent_bmin.y - box_maxs->y;
            box_planes[4].dist = ent_bmax.z - box_mins->z;
            box_planes[5].dist = ent_bmin.z - box_maxs->z;

            g_bsp_state_90 = (u32)(uintptr_t)&trace_state->box_hull_tree;

            local_start.x = start_pos->x - entity_pos.x;
            local_start.y = start_pos->y - entity_pos.y;
            local_start.z = start_pos->z - entity_pos.z;

            local_end.x = end_pos->x - entity_pos.x;
            local_end.y = end_pos->y - entity_pos.y;
            local_end.z = end_pos->z - entity_pos.z;
        }

        trace_state->fraction = 1.0f;
        trace_state->hit_pos = *end_pos;
        trace_state->hit_flags |= K22_BSP_HIT_ALL_SOLID_BIT;

        {
            const K22BspHullTree *active_hull;

            active_hull = (const K22BspHullTree *)(uintptr_t)g_bsp_state_90;
            if (active_hull->last_clipnode < 0) {
                trace_state->hit_flags = K22_BSP_HIT_START_PASSABLE_BIT;
            } else {
                u32 mask_bit;

                mask_bit = ((u32)(s32)(s8)(u8)g_bsp_state_52 & K22_BSP_TRACE_PASSABLE_BIT) >> 1;
                trace_state->solid_mask = (s32)(mask_bit | K22_BSP_SOLID_MASK_BASE);
                CBspCollisionTree_TraceSegmentAgainstBspHull(
                    active_hull->first_clipnode, &local_start, 0.0f, 1.0f, &local_end);

                if ((trace_state->hit_flags & K22_BSP_HIT_ALL_SOLID_BIT) != 0U) {
                    trace_state->hit_entity = (K22BspColliderEntity *)(uintptr_t)entity;
                }
                if ((trace_state->hit_flags & K22_BSP_HIT_ENTITY_BIT) != 0U &&
                    (g_bsp_state_52 & K22_BSP_TRACE_PASSABLE_BIT) == 0U) {
                    trace_state->hit_entity = (K22BspColliderEntity *)(uintptr_t)entity;
                }
                if (trace_state->fraction != 1.0f) {
                    trace_state->hit_entity = (K22BspColliderEntity *)(uintptr_t)entity;
                    if ((asset->flags & K22_BSP_ASSET_WMB_FLAG) == 0U ||
                        (u32)(uintptr_t)asset == (u32)g_level_render_ready ||
                        (entity->base.pan == 0 && entity->base.tilt == 0 && entity->base.roll == 0)) {
                        trace_state->hit_pos.x += entity_pos.x;
                        trace_state->hit_pos.y += entity_pos.y;
                        trace_state->hit_pos.z += entity_pos.z;
                    } else {
                        CBspCollisionTree_CalcBoundingRadius(&trace_state->hit_plane.normal);
                        trace_state->hit_pos.x = (end_pos->x - start_pos->x) * trace_state->fraction + start_pos->x;
                        trace_state->hit_pos.y = (end_pos->y - start_pos->y) * trace_state->fraction + start_pos->y;
                        trace_state->hit_pos.z = (end_pos->z - start_pos->z) * trace_state->fraction + start_pos->z;
                    }
                }
            }
        }

        memcpy(out_result, trace_state, sizeof(K22BspTraceResult));
        return out_result;
    }

    {
        const K22BspTerrainHeader *terrain;
        const u8 *terrain_bytes;
        const K22BspTerrainGridInfo *grid_info;
        const K22BspTerrainTri *tris_base;
        const K22BspTerrainVertex *verts;
        s32 frame_idx;
        f32 scale_x;
        f32 scale_y;
        f32 scale_z;
        K22Vec3f ray_dir;
        f32 grid_x_min;
        f32 grid_x_max;
        f32 grid_y_min;
        f32 grid_y_max;
        s32 idx_x0;
        s32 idx_x1;
        s32 idx_y0;
        s32 idx_y1;
        s32 col_min;
        s32 col_max;
        s32 row_min;
        s32 row_max;
        s32 row_stride;

        terrain = (const K22BspTerrainHeader *)asset->model_data;
        terrain_bytes = (const u8 *)terrain;
        grid_info = (const K22BspTerrainGridInfo *)(terrain_bytes + terrain->grid_info_offset);
        tris_base = (const K22BspTerrainTri *)(terrain_bytes + terrain->tris_offset);
        frame_idx = CBspCollisionTree_ClampEntityFrameIndex(entity);
        verts = (const K22BspTerrainVertex *)(terrain_bytes + terrain->verts_offset +
                                              frame_idx * terrain->frame_stride + 0x38);

        if ((g_bsp_state_52 & K22_BSP_TRACE_MODE_ENTITY_OFFS) != 0U && g_bsp_state_4 != 0U) {
            const K22BspOffsetStateEnt *off_ent;
            u32 mode_sel;
            f32 z_offset_val;

            off_ent = (const K22BspOffsetStateEnt *)(uintptr_t)g_bsp_state_4;
            mode_sel = off_ent->mode_flags & K22_BSP_TRACE_MODE_BITS_MASK;
            if (mode_sel == 1U) {
                const K22BspVarVectorPtr *vec_ptr;

                vec_ptr = (const K22BspVarVectorPtr *)(uintptr_t)g_bsp_state_9;
                z_offset_val = (f32)vec_ptr->z;
                entity_pos.z -= z_offset_val / ACKNEX_FIXED_SCALE_F;
            } else if (mode_sel == 2U) {
                const K22BspVarVectorPtr *vec_ptr;

                vec_ptr = (const K22BspVarVectorPtr *)(uintptr_t)g_bsp_state_8;
                z_offset_val = (f32)vec_ptr->z;
                entity_pos.z -= z_offset_val / ACKNEX_FIXED_SCALE_F;
            } else if (mode_sel == 3U) {
                z_offset_val = (f32)off_ent->offset_z_fixed;
                entity_pos.z -= z_offset_val / ACKNEX_FIXED_SCALE_F;
            }
        }

        scale_x = (f32)entity->base.scale_x / ACKNEX_FIXED_SCALE_F;
        scale_y = (f32)entity->base.scale_y / ACKNEX_FIXED_SCALE_F;
        scale_z = (f32)entity->base.scale_z / ACKNEX_FIXED_SCALE_F;

        trace_state->fraction = 1.0f;
        ray_dir.x = end_pos->x - start_pos->x;
        ray_dir.y = end_pos->y - start_pos->y;
        ray_dir.z = end_pos->z - start_pos->z;

        grid_x_min = scale_x * verts[0].pos.x + entity_pos.x;
        grid_x_max = scale_x * verts[grid_info->row_vertex_count - 1].pos.x + entity_pos.x;
        grid_y_min = scale_y * verts[0].pos.y + entity_pos.y;
        grid_y_max = scale_y * verts[grid_info->row_vertex_count - 1].pos.y + entity_pos.y;

        if (verts[0].pos.x == verts[1].pos.x) {
            f32 cols_span;
            f32 rows_span;

            cols_span = (f32)(terrain->cols - 1);
            idx_x0 = (s32)((start_pos->x - grid_x_min) * cols_span / (grid_x_max - grid_x_min));
            idx_x1 = (s32)((end_pos->x - grid_x_min) * cols_span / (grid_x_max - grid_x_min));

            rows_span = (f32)(terrain->rows - 1);
            idx_y0 = (s32)((start_pos->y - grid_y_min) * rows_span / (grid_y_max - grid_y_min));
            idx_y1 = (s32)((end_pos->y - grid_y_min) * rows_span / (grid_y_max - grid_y_min));
        } else {
            f32 cols_span;
            f32 rows_span;

            cols_span = (f32)(terrain->cols - 1);
            idx_y0 = (s32)((start_pos->x - grid_x_min) * cols_span / (grid_x_max - grid_x_min));
            idx_y1 = (s32)((end_pos->x - grid_x_min) * cols_span / (grid_x_max - grid_x_min));

            rows_span = (f32)(terrain->rows - 1);
            idx_x0 = (s32)((start_pos->y - grid_y_min) * rows_span / (grid_y_max - grid_y_min));
            idx_x1 = (s32)((end_pos->y - grid_y_min) * rows_span / (grid_y_max - grid_y_min));
        }

        col_min = (idx_x0 < idx_x1 ? idx_x0 : idx_x1) * 2;
        col_max = (idx_x0 > idx_x1 ? idx_x0 : idx_x1) * 2 + 2;

        row_stride = terrain->cols * 2 - 2;
        row_min = (idx_y0 < idx_y1 ? idx_y0 : idx_y1) * row_stride;
        row_max = ((idx_y0 > idx_y1 ? idx_y0 : idx_y1) + 1) * row_stride;

        if (col_min < 0) {
            col_min = 0;
        } else if (col_min > row_stride) {
            col_min = row_stride;
        }

        if (col_max < 0) {
            col_max = 0;
        } else if (col_max > row_stride) {
            col_max = row_stride;
        }

        if (row_min < 0) {
            row_min = 0;
        } else if (row_min > grid_info->max_row_offset) {
            row_min = grid_info->max_row_offset;
        }

        if (row_max < 0) {
            row_max = 0;
        } else if (row_max > grid_info->max_row_offset) {
            row_max = grid_info->max_row_offset;
        }

        if (row_min < row_max) {
            s32 row_off;

            for (row_off = row_min; row_off < row_max; row_off += row_stride) {
                s32 col_off;

                for (col_off = col_min; col_off < col_max; col_off += 1) {
                    const K22BspTerrainTri *tri;
                    K22Vec3f tri_verts[3];
                    s32 vert_i;

                    tri = &tris_base[row_off + col_off];
                    for (vert_i = 0; vert_i < 3; vert_i += 1) {
                        u16 v_idx;

                        v_idx = tri->indices[vert_i];
                        tri_verts[vert_i].x = scale_x * verts[v_idx].pos.x + entity_pos.x;
                        tri_verts[vert_i].y = scale_y * verts[v_idx].pos.y + entity_pos.y;
                        tri_verts[vert_i].z = scale_z * verts[v_idx].pos.z + entity_pos.z;
                    }
                    CBspCollisionTree_IntersectRayCollisionTriangle(tri_verts, start_pos, &ray_dir);
                }
            }
        }

        if (trace_state->fraction == 1.0f) {
            trace_state->hit_flags = K22_BSP_HIT_START_PASSABLE_BIT;
            trace_state->hit_pos = *end_pos;
        } else {
            trace_state->hit_flags = K22_BSP_HIT_START_PASSABLE_BIT | K22_BSP_HIT_SOLID_BIT;
            CMath_VecNormalize(&trace_state->hit_plane.normal);
            trace_state->hit_entity = (K22BspColliderEntity *)(uintptr_t)entity;
            trace_state->hit_pos.x = ray_dir.x * trace_state->fraction + start_pos->x;
            trace_state->hit_pos.y = ray_dir.y * trace_state->fraction + start_pos->y;
            trace_state->hit_pos.z = ray_dir.z * trace_state->fraction + start_pos->z;
        }

        memcpy(out_result, trace_state, sizeof(K22BspTraceResult));
        return out_result;
    }
}

void K22_FASTCALL CBspCollisionTree_TraceVerticalSectorTreeEntities(
    K22BspSectorNode *sector,
    K22BspTraceBoxContext *context)
{
    if (context->content_result == K22_BSP_CONTENTS_SOLID_NODE) {
        return;
    }

    while (1) {
        K22BspSectorLink *link;

        for (link = sector->entities_head.next; link != &sector->entities_head;) {
            K22BspSectorLink *next_link;
            K22BspColliderEntity *entity;
            const K22BspAssetHeader *asset;

            next_link = link->next;
            entity = (K22BspColliderEntity *)((u8 *)link - offsetof(K22BspColliderEntity, bsp_link));
            asset = (const K22BspAssetHeader *)entity->asset;

            if ((asset->flags & K22_BSP_ENTITY_SURFACE_FLAG) != 0U &&
                entity != context->ignore_entity &&
                context->swept_mins[0] <= entity->world_bmax.x &&
                context->swept_mins[1] <= entity->world_bmax.y &&
                context->swept_mins[2] <= entity->world_bmax.z &&
                entity->world_bmin.x <= context->swept_maxs[0] &&
                entity->world_bmin.y <= context->swept_maxs[1] &&
                entity->world_bmin.z <= context->swept_maxs[2]) {

                if ((asset->flags & K22_BSP_ASSET_WMB_FLAG) == 0U) {
                    K22Vec3f seg_start;
                    K22Vec3f seg_end;
                    const K22Vec3f *zero_vec;
                    K22BspTraceResult trace_res;

                    seg_start.x = context->start_pos->x;
                    seg_start.y = context->start_pos->y;
                    seg_start.z = context->start_pos->z + K22_BSP_TERRAIN_INF_Z;
                    seg_end = *context->end_pos;
                    zero_vec = (const K22Vec3f *)(const void *)&g_bsp_state_17;

                    CBspCollisionTree_TraceBoxAgainstSingleEntity(
                        &trace_res, entity, &seg_start, &seg_end, zero_vec, zero_vec);

                    if ((trace_res.hit_flags & K22_BSP_HIT_SOLID_BIT) != 0U) {
                        context->result.hit_entity = entity;
                        if ((entity->base.flags & K22_BSP_ENTITY_PASSABLE_FLAG) == 0) {
                            context->content_result = K22_BSP_CONTENTS_SOLID_NODE;
                            return;
                        }
                        context->content_result = K22_BSP_CONTENTS_PASSABLE_NODE;
                    }
                } else {
                    K22Vec3f entity_pos;
                    K22Vec3f local_start;
                    K22Vec3f local_end;
                    CBspCollisionTree *ent_hull;
                    s32 point_contents;

                    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->base.x, &entity_pos);

                    local_start.x = context->start_pos->x - entity_pos.x;
                    local_start.y = context->start_pos->y - entity_pos.y;
                    local_start.z = context->start_pos->z - entity_pos.z;

                    local_end.x = context->end_pos->x - entity_pos.x;
                    local_end.y = context->end_pos->y - entity_pos.y;
                    local_end.z = context->end_pos->z - entity_pos.z;

                    CWorldEntityMgr_UpdateEntityCollisionBounds(entity, &local_end, &local_start);

                    ent_hull = (CBspCollisionTree *)((u8 *)asset->model_data + 0x7C);
                    point_contents = CBspCollisionTree_TestPointContents(ent_hull, 0, &local_start);

                    if ((entity->base.flags & K22_BSP_ENTITY_PASSABLE_FLAG) == 0) {
                        if (point_contents == K22_BSP_CONTENTS_SOLID_NODE) {
                            context->result.hit_entity = entity;
                            context->content_result = K22_BSP_CONTENTS_SOLID_NODE;
                            return;
                        }
                        if (point_contents == K22_BSP_CONTENTS_PASSABLE_NODE) {
                            context->content_result = K22_BSP_CONTENTS_PASSABLE_NODE;
                            context->result.hit_entity = entity;
                        }
                    } else if (point_contents == K22_BSP_CONTENTS_SOLID_NODE ||
                               point_contents == K22_BSP_CONTENTS_PASSABLE_NODE) {
                        context->content_result = K22_BSP_CONTENTS_PASSABLE_NODE;
                        context->result.hit_entity = entity;
                    }
                }
            }

            link = next_link;
        }

        if (sector->axis == K22_BSP_LEAF_MASK_ALL) {
            return;
        }

        {
            const f32 *bounds_maxs;
            const f32 *bounds_mins;
            K22BspSectorNode *next_sector;

            bounds_maxs = &context->swept_maxs[0];
            bounds_mins = &context->swept_mins[0];

            if (sector->dist < bounds_maxs[sector->axis]) {
                CBspCollisionTree_TraceVerticalSectorTreeEntities(sector->children[0], context);
            }
            if (sector->dist <= bounds_mins[sector->axis]) {
                return;
            }
            next_sector = sector->children[1];
            sector = next_sector;
            if (context->content_result == K22_BSP_CONTENTS_SOLID_NODE) {
                return;
            }
        }
    }
}

void CBspCollisionTree_GenerateGammaCorrectionRamp(u8 *out_ramp, f32 gamma)
{
    f32 norm_level;
    s32 idx;

    if ((f64)gamma < 1.005 && 0.995 < (f64)gamma) {
        for (idx = 0; idx < K22_BSP_GAMMA_RAMP_LEN; idx += 1) {
            out_ramp[idx] = (u8)idx;
        }
        return;
    }

    norm_level = 0.001f;
    for (idx = 0; idx < K22_BSP_GAMMA_RAMP_LEN; idx += 1) {
        s32 ramp_val;

        ramp_val = (s32)(pow((f64)norm_level, 1.0 / (f64)gamma) * 255.0);
        if (ramp_val < 0) {
            ramp_val = 0;
        } else if (ramp_val > 255) {
            ramp_val = 255;
        }
        out_ramp[idx] = (u8)ramp_val;
        norm_level = (f32)((f64)norm_level + 0.00392156862745098);
    }
}

void CBspCollisionTree_LoadPaletteRawAndBuildGammaTables(void)
{
    u8 *gamma_ramp;
    u8 *display_ramp;
    u8 *rgb565_to_bright;
    u8 *rgb555_to_bright;
    s32 idx;
    s32 red_idx;

    if (g_bsp_state_100 == 0U) {
        const char *app_name;

        app_name = (const char *)(const void *)&g_bsp_state_12;
        if (app_name[0] != '\0') {
            char pal_path[34];

            strncpy(pal_path, app_name, 0x1CU);
            pal_path[0x1CU] = '\0';
            strcat(pal_path, ".raw");
            g_bsp_state_100 = (u32)(uintptr_t)Acknex_FileLoadImpl(pal_path, NULL, NULL, 0);
        }

        if (g_bsp_state_100 == 0U) {
            g_bsp_state_100 = (u32)(uintptr_t)Acknex_FileLoadImpl("palette.raw", NULL, NULL, 0);
            if (g_bsp_state_100 == 0U) {
                u8 *pal_buf;

                pal_buf = (u8 *)Acknex_EngineAllocAligned(K22_BSP_PALETTE_BYTES);
                g_bsp_state_100 = (u32)(uintptr_t)pal_buf;
                for (idx = 0; idx < K22_BSP_GAMMA_RAMP_LEN; idx += 1) {
                    u8 color_byte;

                    color_byte = (u8)idx;
                    pal_buf[idx * 3 + 0] = (u8)(color_byte & K22_BSP_PAL_HIGH3_MASK);
                    pal_buf[idx * 3 + 1] = (u8)((color_byte & K22_BSP_PAL_HIGH6_MASK) << 3);
                    pal_buf[idx * 3 + 2] = (u8)(color_byte << 6);
                }
            }
        }
    }

    g_bsp_state_6 = g_bsp_state_100;

    gamma_ramp = (u8 *)(void *)&g_bsp_state_94;
    display_ramp = (u8 *)(void *)&g_bsp_state_95;
    rgb565_to_bright = (u8 *)(void *)&g_bsp_state_91;
    rgb555_to_bright = (u8 *)(void *)&g_bsp_state_96;

    {
        f32 gamma_base;

        gamma_base = (f32)*g_ack_gamma / ACKNEX_FIXED_SCALE_F;
        CBspCollisionTree_GenerateGammaCorrectionRamp(display_ramp, gamma_base + gamma_base);
    }
    CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, (f32)(2.0 / 3.0));

    for (red_idx = 0; red_idx < K22_RGB565_RED_STEPS; red_idx += 1) {
        s32 green_idx;

        for (green_idx = 0; green_idx < K22_RGB565_GREEN_STEPS; green_idx += 1) {
            s32 blue_idx;
            s32 channel_sum;
            s32 row_base;

            channel_sum = green_idx + red_idx * 2;
            row_base = ((red_idx << 6) | green_idx) << 5;
            for (blue_idx = 0; blue_idx < K22_RGB565_BLUE_STEPS; blue_idx += 1) {
                s32 ramp_idx;

                ramp_idx = -(s32)((f32)channel_sum * (-1.3641711229946525));
                rgb565_to_bright[row_base | blue_idx] = gamma_ramp[ramp_idx];
                channel_sum += 2;
            }
        }
    }

    for (red_idx = 0; red_idx < K22_RGB555_CHANNEL_STEPS; red_idx += 1) {
        s32 green_idx;

        for (green_idx = 0; green_idx < K22_RGB555_CHANNEL_STEPS; green_idx += 1) {
            s32 blue_idx;
            s32 channel_sum;
            s32 row_base;

            channel_sum = green_idx + red_idx;
            row_base = ((red_idx << 5) | green_idx) << 5;
            for (blue_idx = 0; blue_idx < K22_RGB555_CHANNEL_STEPS; blue_idx += 1) {
                rgb555_to_bright[row_base | blue_idx] = (u8)(s32)((f32)channel_sum * 2.743010752688172);
                channel_sum += 1;
            }
        }
    }
}

static void CBspCollisionTree_FillRampRgbTriples(
    K22BspSampledRgb *rgb_table,
    const u8 *ramp,
    s32 invert_output)
{
    u8 *out_bytes;
    s32 idx;

    out_bytes = (u8 *)rgb_table;
    for (idx = 0; idx < K22_BSP_GAMMA_RAMP_LEN; idx += 1) {
        u8 ramp_byte;

        ramp_byte = ramp[idx];
        if (invert_output != 0) {
            ramp_byte = (u8)(0xFFU - ramp_byte);
        }
        out_bytes[idx * 3 + 0] = ramp_byte;
        out_bytes[idx * 3 + 1] = ramp_byte;
        out_bytes[idx * 3 + 2] = ramp_byte;
    }
}

void CBspCollisionTree_RebuildGammaAndRgb565LookupTables(void)
{
    u8 *gamma_ramp;
    K22BspSampledRgb *palette_ramp;
    u16 *rgb565_lut;
    u16 *rgb555_lut;
    s32 red_idx;
    f32 gamma_base;
    u32 d3d_flags;

    if (g_bsp_state_2 == 0U) {
        return;
    }

    gamma_ramp = (u8 *)(void *)&g_bsp_state_94;
    palette_ramp = (K22BspSampledRgb *)(void *)&g_bsp_state_97;
    rgb565_lut = (u16 *)(void *)&g_bsp_state_93;
    rgb555_lut = (u16 *)(void *)&g_bsp_state_92;
    gamma_base = (f32)*g_ack_gamma / ACKNEX_FIXED_SCALE_F;
    d3d_flags = g_bsp_state_3;

    if ((d3d_flags & K22_BSP_D3D_GAMMA_ENABLE_BIT) != 0U &&
        (d3d_flags & K22_BSP_D3D_GAMMA_HW_BIT) != 0U) {
        CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, (f32)((f64)gamma_base / 1.5));
        CBspCollisionTree_FillRampRgbTriples(palette_ramp, gamma_ramp, 0);
    } else if ((d3d_flags & K22_BSP_D3D_GAMMA_ENABLE_BIT) != 0U) {
        CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, (f32)((f64)gamma_base * 1.5 / 1.5));
        CBspCollisionTree_FillRampRgbTriples(palette_ramp, gamma_ramp, 0);
    } else if ((d3d_flags & K22_BSP_D3D_GAMMA_ALT_BIT) != 0U) {
        CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, (f32)((f64)gamma_base * 1.5 / 1.5));
        CBspCollisionTree_FillRampRgbTriples(palette_ramp, gamma_ramp, 0);
    } else {
        CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, (f32)((f64)gamma_base * 1.55 / 1.5));
        CBspCollisionTree_FillRampRgbTriples(palette_ramp, gamma_ramp, 1);
    }

    {
        const u8 *ramp_bytes;

        ramp_bytes = (const u8 *)palette_ramp;
        if (*g_ack_d3d_monochrome == 0) {
            for (red_idx = 0; red_idx < K22_RGB565_RED_STEPS; red_idx += 1) {
                s32 r_pal_idx;
                u32 red_bits;
                s32 green_idx;

                r_pal_idx = (s32)((f32)red_idx * (255.0 / 31.0));
                red_bits = ((u32)ramp_bytes[r_pal_idx * 3 + 0] & K22_RGB565_RED_SHIFT_MASK) << 5;
                for (green_idx = 0; green_idx < K22_RGB565_GREEN_STEPS; green_idx += 1) {
                    s32 g_pal_idx;
                    u32 green_bits;
                    u32 rg_bits;
                    s32 row_base;
                    s32 blue_idx;

                    g_pal_idx = (s32)((f32)green_idx * (255.0 / 63.0));
                    green_bits = (u32)(ramp_bytes[g_pal_idx * 3 + 1] & K22_RGB565_GREEN_SHIFT_MASK);
                    rg_bits = (red_bits | green_bits) << 3;
                    row_base = ((red_idx << 6) | green_idx) << 5;

                    for (blue_idx = 0; blue_idx < K22_RGB565_BLUE_STEPS; blue_idx += 1) {
                        s32 b_pal_idx;
                        u32 blue_bits;

                        b_pal_idx = -(s32)((f32)blue_idx * (-255.0 / 31.0));
                        blue_bits = (u32)(ramp_bytes[b_pal_idx * 3 + 2] >> 3);
                        rgb565_lut[row_base | blue_idx] = (u16)(rg_bits | blue_bits);
                    }
                }
            }
        } else {
            for (red_idx = 0; red_idx < K22_RGB565_RED_STEPS; red_idx += 1) {
                s32 red_scaled;
                s32 green_idx;

                red_scaled = (s32)((f32)red_idx * (255.0 / 31.0));
                for (green_idx = 0; green_idx < K22_RGB565_GREEN_STEPS; green_idx += 1) {
                    s32 green_scaled;
                    s32 row_base;
                    s32 blue_idx;

                    green_scaled = (s32)((f32)green_idx * (255.0 / 63.0));
                    row_base = ((red_idx << 6) | green_idx) << 5;
                    for (blue_idx = 0; blue_idx < K22_RGB565_BLUE_STEPS; blue_idx += 1) {
                        s32 neg_blue;
                        s32 gray_idx;
                        u32 r_bits;
                        u32 g_bits;
                        u32 b_bits;

                        neg_blue = (s32)((f32)blue_idx * (-255.0 / 31.0));
                        gray_idx = (s32)((f32)(green_scaled - neg_blue + red_scaled) * 0.33);
                        r_bits = ((u32)ramp_bytes[gray_idx * 3 + 0] & K22_RGB565_RED_SHIFT_MASK) << 5;
                        g_bits = (u32)(ramp_bytes[gray_idx * 3 + 1] & K22_RGB565_GREEN_SHIFT_MASK);
                        b_bits = (u32)(ramp_bytes[gray_idx * 3 + 2] >> 3);
                        rgb565_lut[row_base | blue_idx] = (u16)(((r_bits | g_bits) << 3) | b_bits);
                    }
                }
            }
        }
    }

    if ((d3d_flags & K22_BSP_D3D_GAMMA_ENABLE_BIT) != 0U &&
        (d3d_flags & K22_BSP_D3D_GAMMA_HW_BIT) != 0U) {
        u8 *out_bytes;
        s32 idx;

        CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, gamma_base);
        out_bytes = (u8 *)palette_ramp;
        for (idx = 0; idx < K22_BSP_GAMMA_RAMP_LEN; idx += 1) {
            out_bytes[idx * 3 + 0] = (u8)idx;
            out_bytes[idx * 3 + 1] = (u8)idx;
            out_bytes[idx * 3 + 2] = (u8)idx;
        }
    } else if ((d3d_flags & K22_BSP_D3D_GAMMA_ENABLE_BIT) != 0U) {
        CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, (f32)((f64)gamma_base * 1.5));
        CBspCollisionTree_FillRampRgbTriples(palette_ramp, gamma_ramp, 0);
    } else if ((d3d_flags & K22_BSP_D3D_GAMMA_ALT_BIT) != 0U) {
        CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, (f32)((f64)gamma_base * 1.5));
        CBspCollisionTree_FillRampRgbTriples(palette_ramp, gamma_ramp, 0);
    } else {
        CBspCollisionTree_GenerateGammaCorrectionRamp(gamma_ramp, (f32)((f64)gamma_base * 1.55));
        CBspCollisionTree_FillRampRgbTriples(palette_ramp, gamma_ramp, 1);
    }

    {
        const u8 *ramp_bytes;

        ramp_bytes = (const u8 *)palette_ramp;
        if (*g_ack_d3d_monochrome == 0) {
            for (red_idx = 0; red_idx < K22_RGB555_CHANNEL_STEPS; red_idx += 1) {
                s32 r_pal_idx;
                u32 red_bits;
                s32 green_idx;

                r_pal_idx = (s32)((f32)red_idx * (255.0 / 31.0));
                red_bits = ((u32)ramp_bytes[r_pal_idx * 3 + 0] & K22_RGB565_RED_SHIFT_MASK) << 5;
                for (green_idx = 0; green_idx < K22_RGB555_CHANNEL_STEPS; green_idx += 1) {
                    s32 g_pal_idx;
                    u32 green_bits;
                    u32 rg_bits;
                    s32 row_base;
                    s32 blue_idx;

                    g_pal_idx = (s32)((f32)green_idx * (255.0 / 31.0));
                    green_bits = (u32)(ramp_bytes[g_pal_idx * 3 + 1] & K22_RGB565_GREEN_SHIFT_MASK);
                    rg_bits = (red_bits | green_bits) << 3;
                    row_base = ((red_idx << 5) | green_idx) << 5;

                    for (blue_idx = 0; blue_idx < K22_RGB555_CHANNEL_STEPS; blue_idx += 1) {
                        s32 b_pal_idx;
                        u32 blue_bits;

                        b_pal_idx = -(s32)((f32)blue_idx * (-255.0 / 31.0));
                        blue_bits = (u32)(ramp_bytes[b_pal_idx * 3 + 2] >> 3);
                        rgb555_lut[row_base | blue_idx] = (u16)(rg_bits | blue_bits);
                    }
                }
            }
        } else {
            for (red_idx = 0; red_idx < K22_RGB555_CHANNEL_STEPS; red_idx += 1) {
                s32 red_scaled;
                s32 green_idx;

                red_scaled = (s32)((f32)red_idx * (255.0 / 31.0));
                for (green_idx = 0; green_idx < K22_RGB555_CHANNEL_STEPS; green_idx += 1) {
                    s32 green_scaled;
                    s32 row_base;
                    s32 blue_idx;

                    green_scaled = (s32)((f32)green_idx * (255.0 / 31.0));
                    row_base = ((red_idx << 5) | green_idx) << 5;
                    for (blue_idx = 0; blue_idx < K22_RGB555_CHANNEL_STEPS; blue_idx += 1) {
                        s32 neg_blue;
                        s32 gray_idx;
                        u32 r_bits;
                        u32 g_bits;
                        u32 b_bits;

                        neg_blue = (s32)((f32)blue_idx * (-255.0 / 31.0));
                        gray_idx = (s32)((f32)(green_scaled - neg_blue + red_scaled) * 0.33);
                        r_bits = ((u32)ramp_bytes[gray_idx * 3 + 0] & K22_RGB565_RED_SHIFT_MASK) << 5;
                        g_bits = (u32)(ramp_bytes[gray_idx * 3 + 1] & K22_RGB565_GREEN_SHIFT_MASK);
                        b_bits = (u32)(ramp_bytes[gray_idx * 3 + 2] >> 3);
                        rgb555_lut[row_base | blue_idx] = (u16)(((r_bits | g_bits) << 3) | b_bits);
                    }
                }
            }
        }
    }
}

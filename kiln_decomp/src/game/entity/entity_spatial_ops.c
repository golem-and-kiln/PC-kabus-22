/* Entity PVS culling, LOD hysteresis, depth-sorting, BSP linking, and swept-box tracing. */

#include "entity/entity_spatial_ops.h"
#include <stdlib.h>
#include <string.h>

static int compare_entities_by_depth_desc(const void *lhs, const void *rhs)
{
    const K22SpatialEntity *ent_a = *(const K22SpatialEntity *const *)lhs;
    const K22SpatialEntity *ent_b = *(const K22SpatialEntity *const *)rhs;

    if (ent_a->render.sort_dist_sq < ent_b->render.sort_dist_sq) {
        return 1;
    }
    return -1;
}

static void select_entity_lod_level(
    K22SpatialEntity *entity,
    const K22SpatialAssetDesc *asset,
    f32 lod_dist_sq,
    const K22Vec3f *thresh,
    const K22Vec3f *hyst)
{
    if (lod_dist_sq > thresh->z) {
        if (lod_dist_sq > hyst->z || entity->render.lod_level != 2U) {
            entity->render.lod_level = 3U;
            entity->render.active_asset = asset->lod_next[2];
        }
    } else if (lod_dist_sq > thresh->y) {
        if (lod_dist_sq > hyst->y || entity->render.lod_level != 1U) {
            entity->render.lod_level = 2U;
            entity->render.active_asset = asset->lod_next[1];
        }
    } else if (lod_dist_sq > thresh->x) {
        if (lod_dist_sq > hyst->x || entity->render.lod_level != 0U) {
            entity->render.lod_level = 1U;
            entity->render.active_asset = asset->lod_next[0];
        }
    } else {
        entity->render.lod_level = 0U;
        entity->render.active_asset = entity->asset;
    }
}

void CWorldEntityMgr_CollectAndDepthSortVisibleEntities(void)
{
    const K22SpatialEntity *cam_ent = (const K22SpatialEntity *)(uintptr_t)g_ren_state_88;
    const K22Vec3f *pvs_origin = (cam_ent != NULL) ? &cam_ent->render.world_pos : &g_view_eye_pos;
    const u8 *pvs_bitset = CWorldEntityMgr_BuildVisibleLeafBitset(pvs_origin);
    f32 clip_far = 0.0f;
    f32 clip_far_sq;
    K22Vec3f lod_factors;
    K22Vec3f lod_thresh;
    K22Vec3f lod_hyst;
    K22SpatialEntity *entity;

    memcpy(&clip_far, &g_ren_state_468, sizeof(clip_far));
    clip_far_sq = clip_far * clip_far;

    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)g_ack_d3d_lodfactor, &lod_factors);
    CWorldEntityMgr_MultiplyVec3ComponentWise(&lod_factors, &lod_factors, &lod_factors);
    CMath_VecScale(&lod_factors, &lod_factors, K22_LOD_FACTOR_INV_SCALE);

    lod_thresh.z = lod_factors.z * clip_far_sq;
    lod_hyst.z = (f32)((f64)lod_thresh.z * K22_LOD_HYSTERESIS_FACTOR);
    lod_thresh.y = lod_factors.y * clip_far_sq;
    lod_hyst.y = (f32)((f64)lod_thresh.y * K22_LOD_HYSTERESIS_FACTOR);
    lod_thresh.x = lod_factors.x * clip_far_sq;
    lod_hyst.x = (f32)((f64)lod_thresh.x * K22_LOD_HYSTERESIS_FACTOR);

    g_ent_state_71 = 0U;
    g_ent_state_70 = 0U;

    if (*g_ack_d3d_noents > 0) {
        return;
    }

    for (entity = (K22SpatialEntity *)g_pEntityListHead;
         entity != NULL;
         entity = (K22SpatialEntity *)entity->base.link.next) {
        const K22SpatialAssetDesc *asset;
        f32 delta_x;
        f32 delta_y;
        f32 delta_z;
        f32 dist_sq;
        f32 lod_dist_sq;

        if ((entity->base.flags & K22_ENT_INVIS_SHADOW_MASK) == INVISIBLE) {
            continue;
        }
        if ((entity->base.flags2 & K22_ENT_FLAG2_SKY) != 0) {
            continue;
        }
        asset = entity->asset;
        if (asset == NULL) {
            continue;
        }
        if (CWorldEntityMgr_TestEntityLeafVisibility(pvs_bitset, &entity->render) == 0U) {
            continue;
        }
        if ((asset->flags & K22_ASSET_TYPE_MODSPR_MASK) != 0U &&
            CRenderEngine_TestPointAgainstClipPlane(&entity->render.world_pos) != 0) {
            continue;
        }

        entity->render.internal_flags &= ~K22_ENT_IFLAG_IN_BBOX;
        delta_x = g_view_eye_pos.x - entity->render.world_pos.x;
        delta_y = g_view_eye_pos.y - entity->render.world_pos.y;
        delta_z = g_view_eye_pos.z - entity->render.world_pos.z;

        if (entity == cam_ent) {
            if (entity->render.vis_bmin.x < delta_x && delta_x < entity->render.vis_bmax.x &&
                entity->render.vis_bmin.y < delta_y && delta_y < entity->render.vis_bmax.y &&
                entity->render.vis_bmin.z < delta_z && delta_z < entity->render.vis_bmax.z) {
                entity->render.internal_flags |= K22_ENT_IFLAG_IN_BBOX;
            }
        }

        if (*g_ack_d3d_entsort <= K22_ENTSORT_3D_MAX) {
            dist_sq = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;
        } else {
            dist_sq = delta_x * delta_x + delta_y * delta_y;
        }

        lod_dist_sq = dist_sq;
        if ((asset->flags & K22_ASSET_TYPE_TERRAIN) != 0U) {
            lod_dist_sq = dist_sq - (entity->render.vis_bmax.x * entity->render.vis_bmax.x +
                                     entity->render.vis_bmax.y * entity->render.vis_bmax.y +
                                     entity->render.vis_bmax.z * entity->render.vis_bmax.z);
        }

        if (lod_dist_sq > clip_far_sq) {
            continue;
        }

        select_entity_lod_level(entity, asset, lod_dist_sq, &lod_thresh, &lod_hyst);
        if (entity->render.active_asset != NULL) {
            u32 alpha_flags = entity->render.internal_flags & K22_ENT_SORT_ALPHA_MASK;
            bool is_shadow = ((entity->render.internal_flags & K22_ENT_IFLAG_SHADOW_CAST) != 0U &&
                              g_ent_state_97 != 0U);

            entity->render.sort_dist_sq = dist_sq;
            if (alpha_flags != 0U || is_shadow) {
                K22SpatialEntity **sorted_list = (K22SpatialEntity **)(uintptr_t)g_ent_state_69;
                sorted_list[g_ent_state_71] = entity;
                g_ent_state_71 += 1U;
            }
            if (alpha_flags == 0U) {
                K22SpatialEntity **opaque_list = (K22SpatialEntity **)(uintptr_t)g_ent_state_68;
                opaque_list[g_ent_state_70] = entity;
                g_ent_state_70 += 1U;
            }
        }
    }

    if (*g_ack_d3d_entsort != 0 && (s32)g_ent_state_71 > 1) {
        qsort(
            (void *)(uintptr_t)g_ent_state_69,
            (size_t)g_ent_state_71,
            sizeof(K22SpatialEntity *),
            compare_entities_by_depth_desc);
    }
}

K22EntityRenderState *CWorldEntityMgr_LinkEntityToBsp(K22SpatialEntity *entity)
{
    K22Vec3f world_mins;
    K22Vec3f world_maxs;
    const K22WmbLevelData *bsp;

    CWorldEntityMgr_SnapshotEntityState(&entity->base);
    world_mins.x = entity->render.vis_bmin.x + entity->render.world_pos.x;
    world_mins.y = entity->render.vis_bmin.y + entity->render.world_pos.y;
    world_mins.z = entity->render.vis_bmin.z + entity->render.world_pos.z;
    world_maxs.x = entity->render.vis_bmax.x + entity->render.world_pos.x;
    world_maxs.y = entity->render.vis_bmax.y + entity->render.world_pos.y;
    world_maxs.z = entity->render.vis_bmax.z + entity->render.world_pos.z;

    bsp = (const K22WmbLevelData *)(uintptr_t)g_bsp_state_14;
    CWorldEntityMgr_SetEntityLODState(&entity->render, bsp->bsp_nodes, &world_mins, &world_maxs);
    return &entity->render;
}

K22TraceResult *CWorldEntityMgr_TraceBox(
    K22TraceResult *out_result,
    const K22Vec3f *start_pos,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs,
    const K22Vec3f *end_pos,
    u32 trace_flags,
    const K22SpatialEntity *ignore_entity)
{
    K22TraceBoxContext trace_ctx;

    memset(&trace_ctx, 0, sizeof(trace_ctx));

    if (ignore_entity == NULL || ignore_entity->base.push < 1) {
        K22TraceResult world_hit;
        const K22SpatialEntity *world_entity = (const K22SpatialEntity *)(uintptr_t)g_bsp_state_13;

        CBspCollisionTree_TraceBoxAgainstSingleEntity(
            &world_hit,
            world_entity,
            start_pos,
            end_pos,
            box_mins,
            box_maxs);
        trace_ctx.result = world_hit;
    } else {
        trace_ctx.result.fraction = 1.0f;
        trace_ctx.result.hit_pos = *end_pos;
        trace_ctx.result.hit_flags = 0U;
    }

    if ((trace_ctx.result.hit_flags & K22_TRACE_HIT_START_SOLID) != 0U) {
        trace_ctx.result.fraction = 0.0f;
    } else {
        trace_ctx.start_pos = start_pos;
        trace_ctx.end_pos = end_pos;
        trace_ctx.box_mins = box_mins;
        trace_ctx.box_maxs = box_maxs;
        trace_ctx.trace_flags = trace_flags;
        trace_ctx.ignore_entity = ignore_entity;

        if (ignore_entity != NULL && ignore_entity->base.trigger_range > 0) {
            f32 range = (f32)ignore_entity->base.trigger_range / ACKNEX_FIXED_SCALE_F;

            trace_ctx.trigger_mins.x = end_pos->x - range;
            trace_ctx.trigger_mins.y = end_pos->y - range;
            trace_ctx.trigger_mins.z = end_pos->z - range;
            trace_ctx.trigger_maxs.x = end_pos->x + range;
            trace_ctx.trigger_maxs.y = end_pos->y + range;
            trace_ctx.trigger_maxs.z = end_pos->z + range;
        }

        CWorldEntityMgr_ComputeSweptBoxBounds(
            start_pos,
            box_mins,
            box_maxs,
            end_pos,
            &trace_ctx.swept_mins,
            &trace_ctx.swept_maxs);
        CBspCollisionTree_TraverseSectorTreeEntityCollisions(&g_bsp_collision_tree, &trace_ctx);
    }

    *out_result = trace_ctx.result;
    return out_result;
}

void CWorldEntityMgr_RenderPortalViews(void)
{
    K22EntityNode *node;

    if (g_ent_state_22 == 0U) {
        return;
    }

    for (node = (K22EntityNode *)(uintptr_t)g_ent_state_21;
         node != NULL;
         node = node->next) {
        if ((node->node_flags & K22_SKY_NODE_VISIBLE_FLAG) != 0U &&
            node->node_kind == K22_SKY_LAYER_NODE_KIND &&
            (node->entity.base.flags2 & K22_ENT_FLAG2_SKY) != 0) {
            CRenderEngine_RenderSkyEntityLayers(&node->entity.base, node->layer);
        }
    }
}

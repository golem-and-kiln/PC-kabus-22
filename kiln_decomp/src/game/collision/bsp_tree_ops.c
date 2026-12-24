/* BSP sector tree entity collision traversal, box hull setup, and lightmap pixel unpacking. */

#include "collision/bsp_tree_ops.h"
#include <string.h>

static bool entity_overlaps_trigger_box(const K22BspColliderEntity *entity, const K22BspTraceBoxContext *context)
{
    f32 range;

    if ((entity->base.emask & ENABLE_TRIGGER) == 0) {
        return false;
    }
    if (context->trace_flags != K22_TRACE_QUERY_TRIGGER_ONLY && context->trace_flags != K22_TRACE_QUERY_MOVE) {
        return false;
    }
    if ((g_bsp_state_52 & ACTIVATE_TRIGGER) == 0U || context->trigger_mins.x == 0.0f) {
        return false;
    }

    range = (f32)entity->base.trigger_range / ACKNEX_FIXED_SCALE_F;
    if (context->trigger_mins.x > range + entity->world_bmax.x ||
        context->trigger_mins.y > range + entity->world_bmax.y ||
        context->trigger_mins.z > range + entity->world_bmax.z) {
        return false;
    }
    if (entity->world_bmin.x - range >= context->trigger_maxs.x ||
        entity->world_bmin.y - range >= context->trigger_maxs.y ||
        entity->world_bmin.z - range >= context->trigger_maxs.z) {
        return false;
    }
    return true;
}

static bool should_test_sector_entity(
    const K22BspColliderEntity *entity,
    const K22BspTraceBoxContext *context,
    u32 trace_flags)
{
    u32 asset_flags = entity->asset->flags;
    s32 ent_flags = entity->base.flags;

    if (context->trace_flags == K22_TRACE_QUERY_TRIGGER_ONLY) {
        return false;
    }
    if (context->trace_flags == K22_TRACE_QUERY_MOVE && entity->collision_group == g_bsp_state_51) {
        return false;
    }
    if (context->trace_flags == K22_TRACE_QUERY_PUSH && (trace_flags & IGNORE_PUSH) != 0U) {
        const AcknexTypesENTITY *self_entity = (const AcknexTypesENTITY *)(uintptr_t)g_bsp_state_4;
        if (self_entity != NULL && entity->base.push < self_entity->push) {
            return false;
        }
    }
    if ((trace_flags & IGNORE_YOU) != 0U &&
        entity == (const K22BspColliderEntity *)(uintptr_t)g_bsp_state_5) {
        return false;
    }
    if ((trace_flags & IGNORE_PASSABLE) != 0U && (ent_flags & PASSABLE) != 0) {
        return false;
    }
    if ((trace_flags & K22_TRACE_IGNORE_INVISIBLE_FLAG) != 0U && (ent_flags & INVISIBLE) != 0) {
        return false;
    }
    if ((trace_flags & IGNORE_PASSENTS) != 0U &&
        (ent_flags & PASSABLE) != 0 &&
        (asset_flags & K22_TRACE_ASSET_WMB) == 0U) {
        return false;
    }
    if ((trace_flags & IGNORE_MAPS) != 0U && (asset_flags & K22_TRACE_ASSET_WMB) != 0U) {
        return false;
    }
    if ((trace_flags & IGNORE_MODELS) != 0U && (asset_flags & K22_TRACE_ASSET_MODEL) != 0U) {
        return false;
    }
    if ((trace_flags & IGNORE_WORLD) != 0U && (asset_flags & K22_TRACE_ASSET_TERRAIN) != 0U) {
        return false;
    }
    if ((trace_flags & IGNORE_SPRITES) != 0U && (asset_flags & K22_TRACE_ASSET_SPRITE) != 0U) {
        return false;
    }

    if (context->swept_mins[0] > entity->world_bmax.x ||
        context->swept_mins[1] > entity->world_bmax.y ||
        context->swept_mins[2] > entity->world_bmax.z) {
        return false;
    }
    if (entity->world_bmin.x > context->swept_maxs[0] ||
        entity->world_bmin.y > context->swept_maxs[1] ||
        entity->world_bmin.z > context->swept_maxs[2]) {
        return false;
    }
    return true;
}

void K22_FASTCALL CBspCollisionTree_TraverseSectorTreeEntityCollisions(
    K22BspSectorNode *sector,
    K22BspTraceBoxContext *context)
{
    u32 trace_flags = g_bsp_state_52;
    K22BspSectorNode *curr_sector = sector;

    for (;;) {
        K22BspSectorLink *link_node = (K22BspSectorLink *)(void *)curr_sector->entities_head.prev_ptr;

        while (link_node != &curr_sector->entities_head) {
            K22BspSectorLink *next_link = (K22BspSectorLink *)(void *)link_node->prev_ptr;
            u8 *link_bytes = (u8 *)(void *)link_node;
            K22BspColliderEntity *entity =
                (K22BspColliderEntity *)(void *)(link_bytes - offsetof(K22BspColliderEntity, bsp_link));

            if (entity != NULL && entity->asset != NULL && entity->asset->flags != 0U &&
                ((trace_flags & IGNORE_ME) == 0U || entity != context->ignore_entity)) {
                if (entity_overlaps_trigger_box(entity, context)) {
                    CCScriptVM_TriggerEntityEventWithContext(
                        entity->base.event,
                        (s32)(uintptr_t)entity,
                        (s32)(uintptr_t)context->ignore_entity,
                        K22_EVENT_TRIGGER_FLAG);
                    trace_flags = g_bsp_state_52;
                }

                if (should_test_sector_entity(entity, context, trace_flags)) {
                    K22BspTraceResult entity_hit;
                    K22BspTraceResult result_buf;

                    entity_hit = *CBspCollisionTree_TraceBoxAgainstSingleEntity(
                        &result_buf,
                        entity,
                        context->start_pos,
                        context->end_pos,
                        context->box_mins,
                        context->box_maxs);

                    if ((entity_hit.hit_flags & K22_TRACE_HIT_SOLID_MASK) == 0U &&
                        !(entity_hit.fraction < context->result.fraction)) {
                        if ((entity_hit.hit_flags & K22_TRACE_HIT_PASSABLE) != 0U &&
                            (context->result.hit_flags & K22_TRACE_HIT_ALL_SOLID) == 0U &&
                            (g_bsp_state_52 & IGNORE_PASSABLE) == 0U) {
                            entity_hit.hit_entity = entity;
                            entity_hit.fraction = 0.0f;
                            context->result = entity_hit;
                        }
                    } else {
                        entity_hit.hit_entity = entity;
                        if (!(entity_hit.fraction < context->result.fraction)) {
                            entity_hit.fraction = context->result.fraction;
                        }
                        if ((entity_hit.hit_flags & K22_TRACE_HIT_START_SOLID) != 0U) {
                            entity_hit.fraction = 0.0f;
                        }
                        entity_hit.hit_flags |= context->result.hit_flags & K22_TRACE_HIT_PROPAGATE_MASK;
                        context->result = entity_hit;
                    }
                    trace_flags = g_bsp_state_52;
                }
            }
            link_node = next_link;
        }

        if ((context->result.hit_flags & K22_TRACE_HIT_START_SOLID) != 0U ||
            curr_sector->axis == K22_BSP_NODE_LEAF_AXIS) {
            return;
        }

        if (curr_sector->dist < context->swept_maxs[curr_sector->axis]) {
            CBspCollisionTree_TraverseSectorTreeEntityCollisions(curr_sector->children[0], context);
            trace_flags = g_bsp_state_52;
        }
        if (curr_sector->dist <= context->swept_mins[curr_sector->axis]) {
            return;
        }
        {
            K22BspSectorNode *back_sector = curr_sector->children[1];
            curr_sector = back_sector;
        }
    }
}

void K22_FASTCALL CBspCollisionTree_QueryPointCollisionResult(
    K22BspColliderEntity *ignore_entity,
    const K22Vec3f *point,
    K22BspTraceResult *out_result)
{
    K22BspTraceBoxContext context;

    memset(&context, 0, sizeof(context));
    context.swept_mins[0] = point->x;
    context.swept_mins[1] = point->y;
    context.swept_mins[2] = point->z;
    context.swept_maxs[0] = point->x;
    context.swept_maxs[1] = point->y;
    context.swept_maxs[2] = point->z;
    context.start_pos = point;
    context.end_pos = point;
    context.trace_flags = K22_TRACE_QUERY_POINT;
    context.reserved_98 = 0U;
    context.content_result = 0;
    context.ignore_entity = ignore_entity;

    CBspCollisionTree_TraceVerticalSectorTreeEntities(
        (K22BspSectorNode *)(void *)&g_bsp_collision_tree,
        &context);

    if (context.content_result == K22_BSP_CONTENTS_SOLID_VAL) {
        context.result.hit_flags = K22_TRACE_HIT_ALL_SOLID;
    } else if (context.content_result == K22_BSP_CONTENTS_PASSABLE_VAL) {
        context.result.hit_flags = K22_TRACE_RESULT_PASSABLE_FLAG;
    } else {
        context.result.hit_flags = 0U;
    }

    *out_result = context.result;
}

void CBspCollisionTree_AllocateBoxCollisionNodes(s32 plane_count)
{
    WmbLoaderK22WmbBspNode *root_node = (WmbLoaderK22WmbBspNode *)(void *)&g_bsp_state_47;
    CBspCollisionTree *box_tree = (CBspCollisionTree *)(void *)&g_bsp_state_87;
    K22BspClipNode *nodes;
    s32 node_idx;

    memset(root_node, 0, sizeof(*root_node));
    memset(box_tree, 0, sizeof(*box_tree));

    nodes = (K22BspClipNode *)CRenderEngine_AllocLevelMemory((u32)plane_count * (u32)sizeof(K22BspClipNode));
    box_tree->nodes = nodes;
    box_tree->planes = CRenderEngine_AllocLevelMemory((u32)plane_count * (u32)sizeof(K22BspClipPlane));
    *(s32 *)(void *)&box_tree->pad_0x0008[0] = 0;
    box_tree->num_nodes_minus_one = plane_count - 1;

    for (node_idx = 0; node_idx < plane_count; node_idx += 1) {
        s32 side_empty = node_idx & 1;
        s32 side_solid = side_empty ^ 1;

        nodes[node_idx].plane_index = node_idx;
        nodes[node_idx].node_ptr = root_node;
        nodes[node_idx].children[side_empty] = K22_BSP_CONTENTS_EMPTY;
        if (node_idx == box_tree->num_nodes_minus_one) {
            nodes[node_idx].children[side_solid] = K22_BSP_CONTENTS_SOLID_VAL;
        } else {
            nodes[node_idx].children[side_solid] = node_idx + 1;
        }
    }
}

void CBspCollisionTree_InitializeBoundingBoxCollisionTree(void)
{
    K22BspClipPlane *planes;

    CBspCollisionTree_AllocateBoxCollisionNodes(K22_BOX_BSP_PLANE_COUNT);
    planes = (K22BspClipPlane *)(uintptr_t)g_bsp_state_88;

    planes[0].normal.x = 1.0f;
    planes[0].type = 0U;
    planes[1].normal.x = 1.0f;
    planes[1].type = 0U;

    planes[2].normal.y = 1.0f;
    planes[2].type = 1U;
    planes[3].normal.y = 1.0f;
    planes[3].type = 1U;

    planes[4].normal.z = 1.0f;
    planes[4].type = 2U;
    planes[5].normal.z = 1.0f;
    planes[5].type = 2U;
}

void CBspCollisionTree_UnpackPalettedTexturePixels(const K22WmbLumpRef *lump)
{
    K22WmbLevelData *bsp = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    const u8 *file_base = (const u8 *)(uintptr_t)g_bsp_state_104;
    const u8 *src_bytes;
    const u16 *src_pixels16;
    const u8 *lut8;
    const u16 *lut16;
    u16 *dst_pixels16;
    s32 byte_count;
    s32 pixel_count;
    s32 idx;

    bsp->lightmap_atlas_pixels = NULL;
    bsp->lightdata_v3 = NULL;
    byte_count = lump->size;
    if (byte_count == 0) {
        return;
    }

    src_bytes = &file_base[lump->offset];
    if ((u8)g_bsp_state_101 != 0U || (s32)g_bsp_state_103 < 3) {
        bsp->lightdata_v3 = (u8 *)CRenderEngine_AllocLevelMemory((u32)byte_count);
        memcpy(bsp->lightdata_v3, src_bytes, (size_t)byte_count);
        return;
    }

    pixel_count = byte_count / 2;
    bsp->lightdata_v3 = (u8 *)CRenderEngine_AllocLevelMemory((u32)pixel_count);
    src_pixels16 = (const u16 *)(const void *)src_bytes;
    if ((s32)g_bsp_state_103 < 4) {
        lut8 = (const u8 *)(const void *)&g_bsp_state_96;
    } else {
        lut8 = (const u8 *)(const void *)&g_bsp_state_91;
    }
    for (idx = 0; idx < pixel_count; idx += 1) {
        bsp->lightdata_v3[idx] = lut8[src_pixels16[idx]];
    }

    bsp->lightmap_atlas_pixels = (u8 *)CRenderEngine_AllocLevelMemory((u32)lump->size);
    dst_pixels16 = (u16 *)(void *)bsp->lightmap_atlas_pixels;
    if ((s32)g_bsp_state_103 < 4) {
        lut16 = (const u16 *)(const void *)&g_bsp_state_92;
    } else {
        lut16 = (const u16 *)(const void *)&g_bsp_state_93;
    }
    for (idx = 0; idx < pixel_count; idx += 1) {
        dst_pixels16[idx] = lut16[src_pixels16[idx]];
    }
}

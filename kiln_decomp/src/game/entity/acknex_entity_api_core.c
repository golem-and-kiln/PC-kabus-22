/* Core Acknex entity APIs: mesh/LOD selection, bounding boxes, spatial scanning, hull queries, and action registration. */

#include "entity/acknex_entity_api_core.h"
#include <math.h>
#include <string.h>

static s32 is_angle_in_wrapped_window(f32 angle_deg, f32 min_deg, f32 max_deg)
{
    if (angle_deg >= min_deg && angle_deg <= max_deg) {
        return 1;
    }
    if (angle_deg >= min_deg + K22_SCAN_WRAP_CIRCLE_DEG &&
        angle_deg <= max_deg + K22_SCAN_WRAP_CIRCLE_DEG) {
        return 1;
    }
    if (angle_deg >= min_deg - K22_SCAN_WRAP_CIRCLE_DEG &&
        angle_deg <= max_deg - K22_SCAN_WRAP_CIRCLE_DEG) {
        return 1;
    }
    return 0;
}

/* Returns nonzero when the entity is configured for client network updates and has a client ID. */
s32 Acknex_IsClientNetworkSendReady(const void *entity_ptr)
{
    const AcknexTypesENTITY *entity = (const AcknexTypesENTITY *)entity_ptr;

    if ((entity->eflags & K22_EFLAG_CLIENT_SEND_READY) == 0 || entity->client_id == 0) {
        return 0;
    }
    return 1;
}

/* Returns the number of 20-byte contact records currently stored in the vector. */
u32 K22_THISCALL Acknex_GetContactVectorElementCount(const K22EntContactVector *vec)
{
    if (vec->first == NULL) {
        return 0U;
    }
    return (u32)(vec->last - vec->first);
}

/* Selects a model or terrain asset's mesh and metrics pointers as the active rendering frame state. */
u32 K22_THISCALL Acknex_SelectActiveEntityMeshFrame(const K22EntAssetHeader *asset)
{
    const u8 *model_bytes;

    if (asset == NULL || (asset->flags & K22_ASSET_MESH_OR_TERRAIN_MASK) == 0U) {
        return 0U;
    }

    model_bytes = (const u8 *)asset->model_data;
    g_ren_state_482 = (u32)(uintptr_t)asset;
    g_ren_state_332 = (u32)(uintptr_t)model_bytes;
    g_ren_state_299 = (u32)(uintptr_t)&model_bytes[asset->model_data[0]];
    return 1U;
}

/* Copies a file path to dst_path and strips any trailing filename extension. */
void Acknex_CopyPathAndStripExtension(const char *src_path, char *dst_path)
{
    char *dot_pos;

    if (dst_path != src_path) {
        strcpy(dst_path, src_path);
    }

    dot_pos = strrchr(dst_path, '.');
    if (dot_pos != NULL && (intptr_t)dot_pos != -1) {
        *dot_pos = '\0';
    }
}

/* Copies a range of 20-byte contact records backward into dst_end. */
void Acknex_CopyBackward20ByteElements(
    const K22EntContactRecord *first,
    const K22EntContactRecord *last,
    K22EntContactRecord *dst_end)
{
    while (last != first) {
        last -= 1;
        dst_end -= 1;
        *dst_end = *last;
    }
}

/* Resolves the active entity's LOD mesh pointer based on its current LOD index and asset table. */
void *Acknex_ResolveActiveEntityLODMesh(void)
{
    const K22EntRuntimeRecord *entity = (const K22EntRuntimeRecord *)(uintptr_t)g_bsp_state_43;
    const K22EntAssetHeader *mesh;

    if (g_ren_state_330 == 0U) {
        g_ren_state_482 = entity->default_mesh;
        return (void *)(uintptr_t)g_ren_state_482;
    }

    if (entity->lod_index < 3U) {
        mesh = entity->asset->lod_meshes[entity->lod_index];
        g_ren_state_482 = (u32)(uintptr_t)mesh;
        if (mesh == NULL || (mesh->flags & K22_ASSET_MODEL_FLAG) != 0U) {
            return (void *)(uintptr_t)g_ren_state_482;
        }
    }

    g_ren_state_482 = 0U;
    return NULL;
}

/* Clamps near-black palette entries to a minimum brightness and reserves black/white endpoints. */
void Acknex_SanitizePaletteBlackEntries(u32 palette_handle)
{
    u8 *pal = (u8 *)(uintptr_t)palette_handle;
    u8 *global_pal = (u8 *)(uintptr_t)g_bsp_state_100;
    s32 entry_idx;

    pal[0] = 0U;
    pal[1] = 0U;
    pal[2] = 0U;

    for (entry_idx = 1; entry_idx <= K22_PALETTE_ENTRY_COUNT; entry_idx += 1) {
        u8 *rgb = &pal[entry_idx * 3];
        if (rgb[0] < K22_PALETTE_BLACK_MIN_CHANNEL &&
            rgb[1] < K22_PALETTE_BLACK_MIN_CHANNEL &&
            rgb[2] < K22_PALETTE_BLACK_MIN_CHANNEL) {
            rgb[0] = (u8)K22_PALETTE_BLACK_MIN_CHANNEL;
            rgb[1] = (u8)K22_PALETTE_BLACK_MIN_CHANNEL;
            rgb[2] = (u8)K22_PALETTE_BLACK_MIN_CHANNEL;
        }
    }

    global_pal[K22_PALETTE_WHITE_OFFSET + 2U] = 0xFFU;
    global_pal[K22_PALETTE_WHITE_OFFSET + 1U] = 0xFFU;
    global_pal[K22_PALETTE_WHITE_OFFSET] = 0xFFU;
}

/* Computes an entity's world-space bounding box extents, clamping non-positive axes to 1.0. */
void Acknex_GetEntityBoundingBoxDimensions(const AcknexTypesENTITY *entity, K22Vec3f *out_dims)
{
    f32 extent_x = ((f32)entity->bmax.x / ACKNEX_FIXED_SCALE_F) -
                   ((f32)entity->bmin.x / ACKNEX_FIXED_SCALE_F);
    f32 extent_y = ((f32)entity->bmax.y / ACKNEX_FIXED_SCALE_F) -
                   ((f32)entity->bmin.y / ACKNEX_FIXED_SCALE_F);
    f32 extent_z = ((f32)entity->bmax.z / ACKNEX_FIXED_SCALE_F) -
                   ((f32)entity->bmin.z / ACKNEX_FIXED_SCALE_F);

    out_dims->x = (extent_x > 0.0f) ? extent_x : K22_BBOX_MIN_EXTENT;
    out_dims->y = (extent_y > 0.0f) ? extent_y : K22_BBOX_MIN_EXTENT;
    out_dims->z = (extent_z > 0.0f) ? extent_z : K22_BBOX_MIN_EXTENT;
}

/* Evaluates BSP point contents at the root node of the active level collision tree. */
s32 Acknex_Thunk_TestPointContents(const K22Vec3f *point)
{
    K22EntLevelCollisionState *bsp = (K22EntLevelCollisionState *)(uintptr_t)g_bsp_state_14;

    return CBspCollisionTree_TestPointContents(&bsp->tree, 0, point);
}

/* Restores all registered persistent script variables from the active save buffer. */
s32 Acknex_DeserializePersistentVariables(void)
{
    void **persist_ptrs = (void **)(void *)&g_core_state_101;
    const u32 *persist_sizes = (const u32 *)(const void *)&g_core_state_102;
    s32 count = (s32)g_core_state_104;
    s32 slot_idx;

    for (slot_idx = 0; slot_idx < count; slot_idx += 1) {
        Acknex_ReadFromSaveBuffer(persist_ptrs[slot_idx], persist_sizes[slot_idx]);
    }
    return 0;
}

/* Frees all allocated search path and resource path strings and clears both tables. */
void Acknex_FreeSearchPaths(void)
{
    void **search_paths = (void **)(void *)&g_core_state_99;
    void **resource_paths = (void **)(void *)&g_core_state_100;
    s32 slot_idx;

    for (slot_idx = 0; slot_idx < K22_SEARCH_PATH_SLOT_COUNT; slot_idx += 1) {
        if (search_paths[slot_idx] != NULL) {
            Acknex_StrForNumImpl(search_paths[slot_idx]);
            search_paths[slot_idx] = NULL;
        }
        if (resource_paths[slot_idx] != NULL) {
            Acknex_StrForNumImpl(resource_paths[slot_idx]);
            resource_paths[slot_idx] = NULL;
        }
    }

    memset(search_paths, 0, K22_SEARCH_PATH_TABLE_BYTES);
    memset(resource_paths, 0, K22_SEARCH_PATH_TABLE_BYTES);
}

/* Rotates a relative movement vector by angles_deg and adds it to abs_vec. */
void Acknex_ApplyOrientedMoveDisplacement(
    K22Vec3f *rel_vec,
    const K22Vec3f *angles_deg,
    K22Vec3f *abs_vec)
{
    K22Mat3x3 rot_mat;

    if (rel_vec->x == 0.0f && rel_vec->y == 0.0f && rel_vec->z == 0.0f) {
        return;
    }

    Acknex_BuildRotationMatrix3x3FromEulerDeg(angles_deg, &rot_mat);
    CBspCollisionTree_TransformVectorByMatrix3x3(rel_vec, &rot_mat, rel_vec);
    abs_vec->x += rel_vec->x;
    abs_vec->y += rel_vec->y;
    abs_vec->z += rel_vec->z;
}

/* Resolves current and next keyframe records and blends bone animation transforms. */
var Acknex_BlendEntityAnimationFrames(
    K22EntRuntimeRecord *entity,
    var frame_var,
    var next_frame_var,
    var blend_percent,
    s32 additive_flag)
{
    const void *cur_frame = Acknex_BusyWaitVarTicks(entity->asset, frame_var);
    const void *next_frame = NULL;
    f32 frame_frac = (f32)(frame_var & K22_FRAME_FRAC_MASK) / ACKNEX_FIXED_SCALE_F;
    f32 blend_weight = (blend_percent > 0)
        ? (((f32)blend_percent / ACKNEX_FIXED_SCALE_F) * K22_BLEND_PERCENT_SCALE)
        : 0.0f;

    if (frame_frac > K22_BLEND_FRAC_THRESHOLD) {
        var target_var = (next_frame_var != 0) ? next_frame_var : (frame_var + ACK_FIXED_SCALE);
        next_frame = Acknex_BusyWaitVarTicks(entity->asset, target_var);
    }

    Acknex_InterpolateModelFrameVertices(
        entity,
        cur_frame,
        next_frame,
        frame_frac,
        blend_weight,
        additive_flag);

    return -frame_var;
}

/* Tests an entity's trigger-range collision hull against nearby BSP entities. */
void Acknex_CheckEntityBspCollisionHull(AcknexTypesENTITY *entity)
{
    K22Vec3f pos;
    K22Vec3f bmin_f;
    K22Vec3f bmax_f;
    K22EntBspHullQuery query;
    f32 hull_radius;

    if (entity == NULL || entity->trigger_range <= 0 ||
        (g_bsp_state_52 & K22_TRACE_CHECK_HULL_BIT) == 0U) {
        return;
    }

    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->x, &pos);
    hull_radius = (f32)entity->trigger_range / ACKNEX_FIXED_SCALE_F;

    memset(&query, 0, sizeof(query));
    query.query_type = K22_HULL_QUERY_TYPE_ENT;
    query.start_pos = &pos;
    query.end_pos = &pos;
    query.ignore_entity = entity;
    query.box_min.x = pos.x - hull_radius;
    query.box_min.y = pos.y - hull_radius;
    query.box_min.z = pos.z - hull_radius;
    query.box_max.x = pos.x + hull_radius;
    query.box_max.y = pos.y + hull_radius;
    query.box_max.z = pos.z + hull_radius;

    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->bmin, &bmin_f);
    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->bmax, &bmax_f);
    CWorldEntityMgr_ComputeSweptBoxBounds(&pos, &bmin_f, &bmax_f, &pos, &query.sweep_min, &query.sweep_max);
    CBspCollisionTree_TraverseSectorTreeEntityCollisions(&g_bsp_collision_tree, &query);
}

/* Queries or updates entity mesh vertex positions, vertex counts, frame counts, or skin counts. */
var Acknex_EntDispatch_EntFrames(var *vec_inout, AcknexTypesENTITY *entity, var vert_idx_var, s32 op_mode)
{
    const K22EntRuntimeRecord *runtime_ent = (const K22EntRuntimeRecord *)entity;
    const K22EntMeshMetrics *metrics;
    const K22EntMeshData *mesh_data;
    K22Vec3f vert_pos;
    s32 vert_index;
    s32 max_vert_index;

    if (vec_inout == NULL || entity == NULL || runtime_ent->asset == NULL) {
        return 0;
    }

    if (Acknex_SelectActiveEntityMeshFrame(runtime_ent->asset) == 0U) {
        if (op_mode == K22_ENT_FRAMES_OP_FRAME_COUNT || op_mode == K22_ENT_FRAMES_OP_SKIN_COUNT) {
            const K22EntAssetHeader *active_asset = (const K22EntAssetHeader *)(uintptr_t)g_ren_state_482;
            if ((active_asset->flags & K22_ASSET_SPRITE_FLAG) != 0U) {
                return active_asset->num_frames << ACK_FIXED_SHIFT;
            }
            return ACK_VAR_FROM_INT(1);
        }
        return 0;
    }

    metrics = (const K22EntMeshMetrics *)(uintptr_t)g_ren_state_299;
    mesh_data = (const K22EntMeshData *)(uintptr_t)g_ren_state_332;

    if (op_mode == K22_ENT_FRAMES_OP_VERT_COUNT) {
        return metrics->num_verts << ACK_FIXED_SHIFT;
    }
    if (op_mode == K22_ENT_FRAMES_OP_FRAME_COUNT) {
        const K22EntAssetHeader *active_asset = (const K22EntAssetHeader *)(uintptr_t)g_ren_state_482;
        return active_asset->num_frames << ACK_FIXED_SHIFT;
    }
    if (op_mode == K22_ENT_FRAMES_OP_SKIN_COUNT) {
        return mesh_data->num_skins << ACK_FIXED_SHIFT;
    }

    vert_index = (vert_idx_var >> ACK_FIXED_SHIFT) - 1;
    if (vert_index < 0) {
        vert_index = 0;
    } else {
        max_vert_index = metrics->num_verts - 1;
        if (vert_index > max_vert_index) {
            vert_index = max_vert_index;
        }
    }

    if (op_mode == K22_ENT_FRAMES_OP_VERT_GET) {
        Acknex_GetEntityVertexPosition(&vert_pos, entity, vert_index);
        CMath_GenerateRandomVector(&vert_pos, vec_inout);
        return vert_idx_var;
    }

    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)vec_inout, &vert_pos);
    Acknex_SetEntityVertexPositionAndUpdateBounds(&vert_pos, entity, vert_index);
    return vert_idx_var;
}

/* Scans entities, path regions, nodes, stored positions, or static lights within a cone and range. */
var Acknex_ScanEntityOrScanPath(
    const AcknexTypesVECTOR *pos,
    const AcknexTypesANGLE *ang,
    const AcknexTypesVECTOR *cone,
    s32 scan_mode)
{
    K22EntLevelCollisionState *bsp = (K22EntLevelCollisionState *)(uintptr_t)g_bsp_state_14;
    K22EntScanNodeSlot *node_slots = (K22EntScanNodeSlot *)(uintptr_t)g_ent_state_74;
    const K22EntScanPathRegion *path_region = (bsp != NULL) ? bsp->path_regions : NULL;
    AcknexTypesENTITY *entity = (AcknexTypesENTITY *)(uintptr_t)g_pEntityListHead;
    AcknexTypesENTITY *next_entity = NULL;
    u32 scan_kind = (u32)scan_mode & K22_SCAN_KIND_MASK;
    f32 origin_x = (f32)pos->x / ACKNEX_FIXED_SCALE_F;
    f32 origin_y = (f32)pos->y / ACKNEX_FIXED_SCALE_F;
    f32 origin_z = (f32)pos->z / ACKNEX_FIXED_SCALE_F;
    f32 cone_h = (f32)cone->x / ACKNEX_FIXED_SCALE_F;
    f32 cone_v = (f32)cone->y / ACKNEX_FIXED_SCALE_F;
    f32 range_f = (f32)cone->z / ACKNEX_FIXED_SCALE_F;
    f32 manhattan_limit = range_f * K22_SCAN_MANHATTAN_FACTOR;
    K22Vec3f cone_dir = {0.0f, 0.0f, 0.0f};
    f32 cos_half_cone = 0.0f;
    f32 pan_min = 0.0f;
    f32 pan_max = 0.0f;
    f32 tilt_min = 0.0f;
    f32 tilt_max = 0.0f;
    f32 best_dist = K22_SCAN_MAX_DIST_INIT;
    s32 index = 0;

    if (cone->y == 0) {
        CMath_AnglesToDirectionVector(
            &cone_dir,
            (f32)ang->pan / ACKNEX_FIXED_SCALE_F,
            (f32)ang->tilt / ACKNEX_FIXED_SCALE_F);
        cos_half_cone = (f32)sin((f64)cone_h * K22_SCAN_DEG_TO_HALF_RAD);
    } else {
        s16 pan_bams = (s16)(s32)((f64)((f32)ang->pan / ACKNEX_FIXED_SCALE_F) * K22_SCAN_DEG_TO_BAMS16);
        s16 tilt_bams = (s16)(s32)((f64)((f32)ang->tilt / ACKNEX_FIXED_SCALE_F) * K22_SCAN_DEG_TO_BAMS16);
        pan_min = (f32)pan_bams * K22_SCAN_BAMS16_TO_DEG - cone_h * K22_SCAN_HALF_SCALE;
        tilt_min = (f32)tilt_bams * K22_SCAN_BAMS16_TO_DEG - cone_v * K22_SCAN_HALF_SCALE;
        pan_max = pan_min + cone_h;
        tilt_max = tilt_min + cone_v;
    }

    if (scan_kind == K22_SCAN_KIND_ENTS) {
        g_bsp_state_5 = 0U;
    }

    for (index = 0; ; index += 1, entity = next_entity) {
        K22Vec3f delta;
        f32 dist;

        if (scan_kind == K22_SCAN_KIND_ENTS) {
            if (entity == NULL) {
                break;
            }
            next_entity = (AcknexTypesENTITY *)entity->link.next;
            if (((u32)scan_mode & K22_SCAN_MODE_LIMIT_BIT) != 0U &&
                (entity->emask & ENABLE_SCAN) == 0) {
                continue;
            }
            if (((u32)scan_mode & IGNORE_ME) != 0U &&
                entity == (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_4) {
                continue;
            }
            if (((u32)scan_mode & IGNORE_YOU) != 0U &&
                entity == (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_5) {
                continue;
            }
            delta.x = (f32)entity->x / ACKNEX_FIXED_SCALE_F;
            delta.y = (f32)entity->y / ACKNEX_FIXED_SCALE_F;
            delta.z = (f32)entity->z / ACKNEX_FIXED_SCALE_F;
        } else if (scan_kind == K22_SCAN_KIND_NODES) {
            const AcknexTypesVECTOR *node_pos;
            if (index >= (s32)g_ent_state_75) {
                break;
            }
            node_pos = node_slots[index].pos;
            delta.x = (f32)node_pos->x / ACKNEX_FIXED_SCALE_F;
            delta.y = (f32)node_pos->y / ACKNEX_FIXED_SCALE_F;
            delta.z = (f32)node_pos->z / ACKNEX_FIXED_SCALE_F;
        } else if (scan_kind == K22_SCAN_KIND_POS) {
            if (index >= bsp->pos_count) {
                break;
            }
            delta = bsp->pos_entries[index].pos;
        } else if (scan_kind == K22_SCAN_KIND_LIGHTS) {
            if (index >= bsp->light_count) {
                break;
            }
            delta = bsp->light_entries[index].pos;
        } else if (scan_kind == K22_SCAN_KIND_PATHS) {
            if (index >= bsp->path_count) {
                break;
            }
            if (index != 0) {
                const u8 *payload = (const u8 *)&path_region->origin;
                s32 skip_bytes = path_region->count_a * K22_BSP_REGION_ELEM_A_STRIDE +
                                 path_region->count_b * K22_BSP_REGION_ELEM_B_STRIDE;
                path_region = (const K22EntScanPathRegion *)(payload + skip_bytes);
            }
            delta.x = (f32)path_region->origin.x / ACKNEX_FIXED_SCALE_F;
            delta.y = (f32)path_region->origin.y / ACKNEX_FIXED_SCALE_F;
            delta.z = (f32)path_region->origin.z / ACKNEX_FIXED_SCALE_F;
        } else {
            delta.x = 0.0f;
            delta.y = 0.0f;
            delta.z = 0.0f;
        }

        delta.x -= origin_x;
        delta.y -= origin_y;
        delta.z -= origin_z;

        if ((f32)fabs((f64)delta.x) + (f32)fabs((f64)delta.z) + (f32)fabs((f64)delta.y) > manhattan_limit) {
            continue;
        }

        dist = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
        if (dist > range_f) {
            continue;
        }
        if (scan_kind == K22_SCAN_KIND_LIGHTS && dist > bsp->light_entries[index].max_range) {
            continue;
        }

        if (cone->y == 0) {
            f32 dot_val = (cone_dir.x * delta.x + cone_dir.y * delta.y + cone_dir.z * delta.z) / dist;
            if (dot_val < cos_half_cone) {
                continue;
            }
        } else {
            if ((f64)cone_h < K22_SCAN_FULL_PAN_LIMIT) {
                f32 angle_pan = Acknex_VecToPanAngle(&delta);
                if (!is_angle_in_wrapped_window(angle_pan, pan_min, pan_max)) {
                    continue;
                }
            }
            if ((f64)cone_v < K22_SCAN_FULL_TILT_LIMIT) {
                f32 angle_tilt = Acknex_VecToTiltAngle(&delta, dist);
                if (!is_angle_in_wrapped_window(angle_tilt, tilt_min, tilt_max)) {
                    continue;
                }
            }
        }

        if (scan_kind == K22_SCAN_KIND_ENTS) {
            AcknexTypesENTITY *my_ent = (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_4;
            if (my_ent != NULL && (my_ent->emask & ENABLE_DETECT) != 0) {
                *g_ack_result = (var)(dist * ACKNEX_FIXED_SCALE_F);
                CCScriptVM_TriggerEntityEventWithContext(
                    my_ent->event,
                    (s32)(uintptr_t)my_ent,
                    (s32)(uintptr_t)entity,
                    K22_SCAN_EVENT_DETECT);
            }
            *g_ack_result = (var)(dist * ACKNEX_FIXED_SCALE_F);
            CCScriptVM_TriggerEntityEventWithContext(
                entity->event,
                (s32)(uintptr_t)entity,
                (s32)(uintptr_t)my_ent,
                K22_SCAN_EVENT_SCAN);
        } else if (scan_kind == K22_SCAN_KIND_NODES) {
            node_slots[index].dist = (var)(dist * ACKNEX_FIXED_SCALE_F);
            continue;
        }

        if (dist < best_dist) {
            best_dist = dist;
            if (scan_kind == K22_SCAN_KIND_ENTS) {
                g_bsp_state_5 = (u32)(uintptr_t)entity;
            } else if (scan_kind == K22_SCAN_KIND_POS) {
                const K22EntScanPosEntry *pos_entry = &bsp->pos_entries[index];
                if (((u32)scan_mode & K22_SCAN_MODE_LIMIT_BIT) != 0U) {
                    CMath_GenerateRandomVector(&pos_entry->pos, (var *)(uintptr_t)pos);
                    CMath_GenerateRandomVector(&pos_entry->ang, (var *)(uintptr_t)ang);
                }
                CMath_GenerateRandomVector(&pos_entry->pos, g_ack_target);
                CMath_GenerateRandomVector(&pos_entry->ang, g_ack_bounce);
            } else if (scan_kind == K22_SCAN_KIND_LIGHTS) {
                const K22EntScanLightEntry *light_entry = &bsp->light_entries[index];
                CMath_GenerateRandomVector(&light_entry->pos, g_ack_target);
                g_ack_tex_color[0] = (var)((f32)((f64)light_entry->red * K22_SCAN_COLOR_BYTE_SCALE) *
                                           ACKNEX_FIXED_SCALE_F);
                g_ack_tex_color[1] = (var)((f32)((f64)light_entry->green * K22_SCAN_COLOR_BYTE_SCALE) *
                                           ACKNEX_FIXED_SCALE_F);
                g_ack_tex_color[2] = (var)((f32)((f64)light_entry->blue * K22_SCAN_COLOR_BYTE_SCALE) *
                                           ACKNEX_FIXED_SCALE_F);
            } else if (scan_kind == K22_SCAN_KIND_PATHS) {
                g_ack_target[0] = path_region->origin.x;
                g_ack_target[1] = path_region->origin.y;
                g_ack_target[2] = path_region->origin.z;
                if (g_bsp_state_4 != 0U) {
                    K22EntRuntimeRecord *my_rec = (K22EntRuntimeRecord *)(uintptr_t)g_bsp_state_4;
                    my_rec->state_flags = (u32)((const u8 *)path_region - (const u8 *)bsp->path_regions) + 1U;
                }
            }
        }
    }

    if ((f64)best_dist > K22_SCAN_MAX_DIST_CUTOFF) {
        *g_ack_result = 0;
        return 0;
    }

    *g_ack_result = (var)(best_dist * ACKNEX_FIXED_SCALE_F);
    return *g_ack_result;
}

/* Broadcasts an entity animation frame update packet to connected clients when enabled. */
void Acknex_BroadcastEntityFrameUpdate(const AcknexTypesENTITY *entity, var frame_var, var next_frame_var)
{
    if (((u32)g_render_freeze_flag & (u32)CONNECT_SERVER) == 0U) {
        return;
    }
    if (((u32)entity->link.index & K22_ENT_HANDLE_LOCAL_MASK) != K22_ENT_HANDLE_LOCAL_TAG) {
        return;
    }
    if ((entity->smask & NOSEND_FRAME) != 0) {
        return;
    }

    CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_ENT_NET_PKT_FRAME);
    CWorldEntityMgr_TriggerEntityBatchUpdate(entity);
    CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, frame_var);
    CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, next_frame_var >> ACK_FIXED_SHIFT);
}

/* Allocates and registers a layer entity/action descriptor block by symbol name. */
K22EntActionBlock *Acknex_DefineEntityAction(const char *action_name)
{
    K22EntActionBlock *block;
    K22EntActionScriptObj *action_obj;

    if (action_name[0] != '\0') {
        if (Acknex_RegisterBitmapSymbol(action_name) < 0) {
            return NULL;
        }
    }

    block = (K22EntActionBlock *)Acknex_AllocZeroMemory(K22_ENT_ACTION_ALLOC_BYTES);
    block->entity_ptr = &block->entity.base;

    if (action_name[0] != '\0' && g_ren_state_48 != 0U) {
        K22EntActionSymbolEntry *sym_entry = (K22EntActionSymbolEntry *)(uintptr_t)g_ren_state_48;
        sym_entry->flags |= 1U;
    }

    action_obj = (K22EntActionScriptObj *)(uintptr_t)g_core_state_144;
    action_obj->action_type = 1U;
    action_obj->entry_ptr = &block->entity_ptr;
    action_obj->extra_flag = 1U;

    g_core_state_95 += 1U;
    block->handle_id = g_core_state_95 | K22_ENT_HANDLE_LAYER_TAG;
    block->name = action_name;
    block->entity_flag = 1U;
    block->flags = K22_ENT_ACTION_FLAGS_DEFAULT;

    CCScriptVM_InitEntityDefaults(&block->entity.base);
    block->entity.base.link.index = (s32)block->handle_id;
    block->entity.base.type = (char *)(uintptr_t)action_name;
    return block;
}

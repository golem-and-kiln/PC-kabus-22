/* Extended entity state: handle resolution, BSP spatial linking, texture registry, frustum & asset state sync. */

#include "entity/entity_state_ext.h"
#include <string.h>

#ifdef _WIN32
#define ent_ext_stricmp _stricmp
#else
#include <strings.h>
#define ent_ext_stricmp strcasecmp
#endif

static void write_f32_ext_bits(u32 *target_slot, f32 value)
{
    memcpy(target_slot, &value, sizeof(value));
}

void CWorldEntityMgr_ResetWorldRenderState(void)
{
    K22FrustumPlane *planes = (K22FrustumPlane *)(void *)&g_ren_state_405;
    u32 *view_state = (u32 *)(void *)&g_view_viewport_left;
    u32 idx;

    for (idx = 0U; idx < K22_VIEW_CLEAR_STATE_DWORDS; ++idx) {
        view_state[idx] = 0U;
    }
    CMath_BuildTrigLookupTable();

    planes[0].near_flag = 1U;
    planes[1].far_flag = 1U;
    planes[3].near_flag = 0U;
    planes[2].near_flag = 0U;
    planes[1].near_flag = 0U;
    planes[3].far_flag = 0U;
    planes[2].far_flag = 0U;
    planes[0].far_flag = 0U;
}

AcknexTypesENTITY *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle)
{
    u32 handle_bits = (u32)entity_handle;
    u32 tag;
    u32 index;

    if (entity_handle == -1) {
        return NULL;
    }

    tag = handle_bits & K22_ENTITY_HANDLE_TAG_MASK;
    if ((s32)tag > (s32)K22_HANDLE_TAG_PARTICLE_OR_NODE) {
        return NULL;
    }

    index = handle_bits & K22_ENTITY_ID_INDEX_MASK;
    if (tag == K22_HANDLE_TAG_PARTICLE_OR_NODE) {
        u8 *pool_base = (u8 *)(uintptr_t)g_ent_state_83;
        return (AcknexTypesENTITY *)(pool_base + index * g_ent_state_85);
    }
    if (tag == K22_HANDLE_TAG_LOCAL_ENTITY) {
        AcknexTypesENTITY **local_table = (AcknexTypesENTITY **)(uintptr_t)g_ent_state_86;
        return local_table[index];
    }
    if (tag == K22_HANDLE_TAG_LAYER_ENTITY) {
        return CWorldEntityMgr_FindNodeDataById(handle_bits);
    }

    return NULL;
}

void CWorldEntityMgr_ClearDynamicTextures(void)
{
    K22TextureCacheEntry *entries = (K22TextureCacheEntry *)(uintptr_t)g_ent_state_104;

    g_ent_state_109 = g_ent_state_108;
    g_ent_state_73 = 0U;
    memset(&entries[g_ent_state_108], 0,
           (size_t)(K22_TEX_CACHE_CAPACITY - g_ent_state_108) * sizeof(K22TextureCacheEntry));
    g_ent_state_113 = 1U;
    CWorldEntityMgr_ClearSpatialGrid();
    g_ren_state_24 = 0U;
    g_ren_state_25 = 0U;
}

K22TextureCacheEntry *CWorldEntityMgr_FindOrRegisterTexture(const char *path)
{
    K22TextureCacheEntry *entries = (K22TextureCacheEntry *)(uintptr_t)g_ent_state_104;
    const char *short_name = CWorldEntityMgr_ExtractFileNameFromPath(path);
    s32 count = (s32)g_ent_state_109;
    s32 idx;
    K22TextureCacheEntry *entry;

    for (idx = 0; idx < count; ++idx) {
        if (ent_ext_stricmp(entries[idx].name, short_name) == 0) {
            return &entries[idx];
        }
    }

    entry = &entries[count];
    strcpy(entry->name, short_name);
    crt_proc_005b86da(entry->name);
    g_ent_state_109 += 1U;

    if (g_ent_state_113 == 0U) {
        g_ent_state_108 += 1U;
        entry->flags = K22_TEX_ENTRY_FLAG_PERSISTENT;
    } else {
        entry->flags = K22_TEX_ENTRY_FLAG_DYNAMIC;
    }

    entry->self_a = entry;
    entry->self_b = entry;
    entry->self_c = entry;
    return entry;
}

void CWorldEntityMgr_SetActiveView(K22View *view)
{
    s32 ambient_int;

    CWorldEntityMgr_SetViewParameters(view);
    g_active_view = view;
    g_ent_state_15 = (u32)(uintptr_t)view;
    g_ren_state_88 = (u32)(uintptr_t)view->base.genius;
    write_f32_ext_bits(&g_ren_state_551, (f32)view->base.fog / ACKNEX_FIXED_SCALE_F);

    if (((u32)view->base.flags & K22_VIEW_ALPHA_BLEND_MASK) == 0U) {
        g_ren_state_550 = 0xFFU;
    } else {
        g_ren_state_550 = (u32)(s32)(((f64)view->base.alpha / (f64)ACKNEX_FIXED_SCALE_F) * K22_ALPHA_SCALE_255);
    }

    ambient_int = view->base.ambient >> ACK_FIXED_SHIFT;
    if (ambient_int < 0) {
        ambient_int = 0;
    } else if (ambient_int > K22_VIEW_AMBIENT_MAX) {
        ambient_int = K22_VIEW_AMBIENT_MAX;
    }
    g_ren_state_549 = (u32)ambient_int;
}

void CWorldEntityMgr_MedianOfThree64(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *mid, EntityStateOpsK22Record64 *last, K22Record64Pred pred)
{
    EntityStateOpsK22Record64 swap_buf;

    if (pred(mid, first) != 0U) {
        CWorldEntityMgr_CopyElement64(&swap_buf, mid);
        *mid = *first;
        *first = swap_buf;
    }
    if (pred(last, mid) != 0U) {
        CWorldEntityMgr_CopyElement64(&swap_buf, last);
        *last = *mid;
        *mid = swap_buf;
    }
    if (pred(mid, first) != 0U) {
        CWorldEntityMgr_CopyElement64(&swap_buf, mid);
        *mid = *first;
        *first = swap_buf;
    }
}

void CWorldEntityMgr_ComputeMeshVertexNormals(K22D3dxMeshCom *mesh, K22MeshVertex52 *verts)
{
    void *locked_indices = NULL;
    const u16 *indices;
    u32 num_faces;
    u32 num_indices;
    u32 num_verts;
    u32 idx;

    mesh->lpVtbl->LockIndexBuffer(mesh, 0U, &locked_indices);
    indices = (const u16 *)locked_indices;
    num_faces = mesh->lpVtbl->GetNumFaces(mesh);
    num_indices = num_faces * 3U;
    num_verts = mesh->lpVtbl->GetNumVertices(mesh);

    for (idx = 0U; idx < num_verts; ++idx) {
        verts[idx].tangent.x = 0.0f;
        verts[idx].tangent.y = 0.0f;
        verts[idx].tangent.z = 0.0f;
    }

    for (idx = 0U; idx < num_indices; idx += 3U) {
        K22MeshVertex52 *vert_a = &verts[indices[idx]];
        K22MeshVertex52 *vert_b = &verts[indices[idx + 1U]];
        K22MeshVertex52 *vert_c = &verts[indices[idx + 2U]];

        CRenderEngine_AccumulateVertexTangentFromTriangleUV(vert_a, vert_b, vert_c);
        CRenderEngine_AccumulateVertexTangentFromTriangleUV(vert_b, vert_a, vert_c);
        CRenderEngine_AccumulateVertexTangentFromTriangleUV(vert_c, vert_a, vert_b);
    }

    for (idx = 0U; idx < num_verts; ++idx) {
        mw_proc_0047c654(&verts[idx].tangent, &verts[idx].tangent);
    }

    mesh->lpVtbl->UnlockIndexBuffer(mesh);
}

void CWorldEntityMgr_AttachEntityToParent(K22VmEntityFull *entity, K22VmEntityFull *parent)
{
    K22Mat3x3 parent_rot;

    if (parent == NULL) {
        return;
    }

    entity->parent_entity = &parent->base;
    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)(const void *)&entity->base.x, &entity->world_pos_f);
    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)(const void *)&entity->base.pan, &entity->world_angles_f);
    Acknex_BuildRotationMatrix3x3FromEulerDeg(&parent->world_angles_f, &parent_rot);
    CBspCollisionTree_TransformVectorByMatrix3x3(&entity->world_pos_f, &parent_rot, &entity->world_pos_f);

    entity->world_pos_f.x += parent->world_pos_f.x;
    entity->world_pos_f.y += parent->world_pos_f.y;
    entity->world_pos_f.z += parent->world_pos_f.z;
    entity->world_angles_f.x += parent->world_angles_f.x;
    entity->world_angles_f.y += parent->world_angles_f.y;
    entity->world_angles_f.z += parent->world_angles_f.z;

    CMath_GenerateRandomVector(&entity->world_pos_f, &entity->base.x);
    CMath_GenerateRandomVector(&entity->world_angles_f, &entity->base.pan);
}

var CWorldEntityMgr_CheckPointContents(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *pos)
{
    void *hull_tree;
    K22Vec3f pos_f;
    s32 contents;

    *g_ack_in_solid = 0;
    *g_ack_in_passable = 0;

    if (entity == NULL) {
        hull_tree = (void *)(uintptr_t)g_bsp_state_14;
    } else {
        const K22EntAssetDesc *asset = ((const K22VmEntityFull *)entity)->asset;

        if (asset == NULL || (asset->flags & K22_ASSET_TYPE_WMB_FLAG) == 0U) {
            *g_ack_result = 0;
            return 0;
        }
        hull_tree = asset->data;
    }

    if (hull_tree == NULL || pos == NULL) {
        *g_ack_result = 0;
        return 0;
    }

    Acknex_DrawDispatch_DrawLine(pos, &pos_f);
    contents = CBspCollisionTree_TestPointContents((u8 *)hull_tree + 0x7C, 0, &pos_f);
    if (contents == K22_BSP_CONTENT_PASSABLE) {
        *g_ack_in_passable = ACK_VAR_FROM_INT(1);
        *g_ack_result = K22_POINT_CONTENT_PASSABLE;
        return K22_POINT_CONTENT_PASSABLE;
    }
    if (contents == K22_BSP_CONTENT_SOLID) {
        *g_ack_in_solid = ACK_VAR_FROM_INT(1);
        *g_ack_result = K22_POINT_CONTENT_SOLID;
        return K22_POINT_CONTENT_SOLID;
    }

    *g_ack_result = K22_POINT_CONTENT_DEFAULT;
    return K22_POINT_CONTENT_DEFAULT;
}

void CWorldEntityMgr_HeapSiftDown(EntityStateOpsK22Record64 *heap, s32 hole_idx, s32 bottom_idx, EntityStateOpsK22Record64 item, K22Record64Pred pred)
{
    s32 top_idx = hole_idx;
    s32 child_idx = hole_idx * 2 + 2;

    while (child_idx < bottom_idx) {
        s32 next_child;

        if (pred(&heap[child_idx], &heap[child_idx - 1]) != 0U) {
            child_idx -= 1;
        }
        heap[hole_idx] = heap[child_idx];
        hole_idx = child_idx;
        next_child = child_idx * 2 + 2;
        child_idx = next_child;
    }

    if (child_idx == bottom_idx) {
        heap[hole_idx] = heap[bottom_idx - 1];
        hole_idx = bottom_idx - 1;
    }

    CWorldEntityMgr_HeapSiftUp(heap, hole_idx, top_idx, item, pred);
}

void CWorldEntityMgr_LinkEntity(AcknexTypesENTITY *entity)
{
    K22VmEntityFull *vm_entity = (K22VmEntityFull *)entity;
    K22AreaNode *area_node;
    EntityStateOpsK22BspLinkNode *head;

    if (entity == (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_13) {
        return;
    }

    if (vm_entity->bsp_link.next != NULL) {
        CWorldEntityMgr_UnlinkEntityNode(entity);
    }

    if (((u32)entity->link.index & K22_ENTITY_HANDLE_TAG_MASK) == K22_ENTITY_LEVEL_TAG) {
        return;
    }

    vm_entity->world_bmin_f[0] = (f32)(entity->bmin.x + entity->x) / ACKNEX_FIXED_SCALE_F - 1.0f;
    vm_entity->world_bmax_f[0] = (f32)(entity->bmax.x + entity->x) / ACKNEX_FIXED_SCALE_F + 1.0f;
    vm_entity->world_bmin_f[1] = (f32)(entity->bmin.y + entity->y) / ACKNEX_FIXED_SCALE_F - 1.0f;
    vm_entity->world_bmax_f[1] = (f32)(entity->bmax.y + entity->y) / ACKNEX_FIXED_SCALE_F + 1.0f;
    vm_entity->world_bmin_f[2] = (f32)(entity->bmin.z + entity->z) / ACKNEX_FIXED_SCALE_F - 1.0f;
    vm_entity->world_bmax_f[2] = (f32)(entity->bmax.z + entity->z) / ACKNEX_FIXED_SCALE_F + 1.0f;

    area_node = (K22AreaNode *)(void *)&g_bsp_collision_tree;
    while (area_node->axis != -1) {
        s32 axis = area_node->axis;
        K22AreaNode *next_node;

        if (vm_entity->world_bmin_f[axis] > area_node->dist) {
            next_node = area_node->children[0];
        } else {
            if (vm_entity->world_bmax_f[axis] >= area_node->dist) {
                break;
            }
            next_node = area_node->children[1];
        }
        area_node = next_node;
    }

    head = &area_node->entities_head;
    vm_entity->bsp_link.prev_ptr = &head->next;
    vm_entity->bsp_link.next = head->next;
    head->next->prev_ptr = &vm_entity->bsp_link.next;
    head->next = &vm_entity->bsp_link;
}

K22ColliderCopyState *CWorldEntityMgr_InitFields(K22ColliderCopyState *dst, const K22ColliderCopyState *src)
{
    size_t idx;

    CWorldEntityMgr_CopyElement64(&dst->head, &src->head);
    dst->hit_found = src->hit_found;
    memcpy(dst->words_44, src->words_44, sizeof(dst->words_44));
    dst->start_in_solid = src->start_in_solid;
    dst->passable_hit_seen = src->passable_hit_seen;
    for (idx = 0U; idx < ARRAY_COUNT(dst->words_64); ++idx) {
        dst->words_64[idx] = src->words_64[idx];
    }
    for (idx = 0U; idx < ARRAY_COUNT(dst->bytes_a4); ++idx) {
        dst->bytes_a4[idx] = src->bytes_a4[idx];
    }
    for (idx = 0U; idx < ARRAY_COUNT(dst->words_b4); ++idx) {
        dst->words_b4[idx] = src->words_b4[idx];
    }
    memcpy(dst->words_f0, src->words_f0, sizeof(dst->words_f0));
    dst->trailing_state_a = src->trailing_state_a;
    dst->trailing_state_b = src->trailing_state_b;
    return dst;
}

void CWorldEntityMgr_ResetPhysicsState(void)
{
    g_ent_state_99 = 0U;
    g_ent_state_100 = 0U;
    CWorldEntityMgr_ResetParticlePoolAndCount();
}

void CWorldEntityMgr_FlushBroadcastSendBuffer(u32 flags)
{
    if (g_ent_state_76 != 0U && g_ent_state_63 != 0U) {
        CDPlayNetMgr_SendEntityNetPacket(
            g_ent_state_28,
            (void *)(uintptr_t)g_ent_state_61,
            g_ent_state_63,
            (u8)flags);
        g_ent_state_65 = 0U;
        g_ent_state_64 = 0U;
        g_ent_state_63 = 0U;
        g_ent_state_66 = 0U;
    }
}

void CWorldEntityMgr_UpdateEntityAmbientJitter(void)
{
    K22VmEntityFull *entity = (K22VmEntityFull *)(uintptr_t)g_bsp_state_43;

    if ((entity->internal_flags & 1U) != 0U) {
        f32 phase_time = (f32)((f64)entity->anim_time_offset_f + g_sim_clock_seconds);
        f32 cycle_period = (f32)((f64)entity->prev_asset->num_frames * K22_ANIM_JITTER_FRAME_PERIOD);
        s32 cycle_count = (s32)(phase_time / cycle_period);
        f32 cycle_rem = phase_time - (f32)cycle_count * cycle_period;
        var frame_var = (var)(cycle_rem * K22_ANIM_JITTER_VAR_PER_SEC + ACKNEX_FIXED_SCALE_F);

        entity->base.frame = frame_var;
        CCScriptVM_SetEntityFrameIndex(&entity->base, frame_var, 0);
    }
}

void CWorldEntityMgr_MedianOfMedians64(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *mid, EntityStateOpsK22Record64 *last, K22Record64Pred pred)
{
    ptrdiff_t count = last - first;

    if (count > K22_MEDIAN_MIN_RANGE) {
        ptrdiff_t step = (count + 1) / 8;

        CWorldEntityMgr_MedianOfThree64(first, first + step, first + step * 2, pred);
        CWorldEntityMgr_MedianOfThree64(mid - step, mid, mid + step, pred);
        CWorldEntityMgr_MedianOfThree64(last - step * 2, last - step, last, pred);
        CWorldEntityMgr_MedianOfThree64(first + step, mid, last - step, pred);
    } else {
        CWorldEntityMgr_MedianOfThree64(first, mid, last, pred);
    }
}

void CWorldEntityMgr_SyncEntityAssetAndStateChanges(K22VmEntityFull *entity, s32 mode)
{
    u8 *flags_a = (u8 *)(void *)&g_ent_state_38;
    u8 *flags_b = (u8 *)(void *)&g_ent_state_39;
    u8 *flags_c = (u8 *)(void *)&g_ent_state_67;
    u8 *flags_mat = (u8 *)(void *)&g_ent_state_42;
    K22EntityStateSnapshot *head_snap;
    K22EntityTailSnapshot *tail_snap;
    u32 saved_entity;

    *flags_mat = 0U;
    *flags_a = 0U;
    *flags_b = 0U;
    *flags_c = 0U;

    if (((u32)entity->base.link.index & K22_ENTITY_HANDLE_TAG_MASK) == K22_ENTITY_LEVEL_TAG) {
        return;
    }

    if (mode == K22_SYNC_MODE_CLIENT) {
        head_snap = &entity->snapshot_c;
        tail_snap = &entity->tail_c;
    } else if (mode == K22_SYNC_MODE_SERVER) {
        head_snap = &entity->snapshot_b;
        tail_snap = &entity->tail_b;
    } else {
        head_snap = &entity->snapshot_a;
        tail_snap = &entity->tail_a;
    }

    if (entity->base.type != head_snap->type) {
        *flags_c = K22_DELTA_C_MODEL;
        if (mode != K22_SYNC_MODE_CLIENT) {
            K22EntAssetDesc *loaded_asset = CWorldEntityMgr_LoadModelAssetWithLODs(entity->base.type, 0);
            CWorldEntityMgr_SetEntityModelAsset(entity, loaded_asset);
        }
    }

    if (entity->base.attachname != tail_snap->attachname) {
        *flags_c |= K22_DELTA_C_ATTACH;
        if (mode != K22_SYNC_MODE_CLIENT) {
            K22EntAssetDesc *loaded_attach = CWorldEntityMgr_LoadModelAssetWithLODs(entity->base.attachname, 0);
            entity->attach_asset = loaded_attach;
            entity->base.attachname = (char *)loaded_attach;
        }
    }

    if (entity->base.material == NULL) {
        entity->base.material = (AcknexTypesMATERIAL *)(uintptr_t)CWorldEntityMgr_GetEntityRenderTechnique(entity);
    }

    saved_entity = g_bsp_state_4;
    if (entity->base.material != tail_snap->material) {
        *flags_mat |= 1U;
        if (entity->base.material->event != NULL &&
            ((u32)entity->base.flags & K22_ENTITY_SKIP_EVENT_FLAGS) == 0U) {
            g_ren_state_31 = (u32)(uintptr_t)entity->base.material;
            g_bsp_state_4 = (u32)(uintptr_t)entity;
            CCScriptVM_ExecuteFunction((u32)(uintptr_t)entity->base.material->event);
        }
    }

    if (entity->base.x != head_snap->pos.x) {
        *flags_b |= K22_DELTA_B_POS;
    }
    if (entity->base.scale_x != head_snap->scale.x) {
        *flags_c |= K22_DELTA_C_SCALE;
    }
    if (entity->base.y != head_snap->pos.y) {
        *flags_b |= K22_DELTA_B_POS;
    }
    if (entity->base.scale_y != head_snap->scale.y) {
        *flags_c |= K22_DELTA_C_SCALE;
    }
    if (entity->base.z != head_snap->pos.z) {
        *flags_b |= K22_DELTA_B_POS;
    }
    if (entity->base.scale_z != head_snap->scale.z) {
        *flags_c |= K22_DELTA_C_SCALE;
    }

    g_bsp_state_4 = saved_entity;

    if (mode != K22_SYNC_MODE_CREATE) {
        if (entity->base.pan != head_snap->angle.pan) {
            *flags_b |= K22_DELTA_B_PAN;
        }
        if (entity->base.tilt != head_snap->angle.tilt) {
            *flags_b |= K22_DELTA_B_TILT;
        }
        if (entity->base.roll != head_snap->angle.roll) {
            *flags_b |= K22_DELTA_B_ROLL;
        }
        if ((((u32)head_snap->flags ^ (u32)entity->base.flags) & K22_ENTITY_FLAGS_MASK_LOW24) != 0U) {
            *flags_b |= K22_DELTA_B_FLAGS;
        }
        if (((u8)tail_snap->flags2 ^ (u8)entity->base.flags2) != 0U) {
            *flags_a |= K22_DELTA_A_FLAGS2;
        }
        if (entity->base.ambient != head_snap->ambient) {
            *flags_c |= K22_DELTA_C_AMBIENT;
        }
        if (entity->base.albedo != head_snap->albedo) {
            *flags_c |= K22_DELTA_C_ALBEDO;
        }
        if (entity->base.alpha != head_snap->alpha) {
            *flags_a |= K22_DELTA_A_ALPHA;
        }
        if (entity->base.lightrange != head_snap->lightrange) {
            *flags_a |= K22_DELTA_A_LIGHT_RANGE;
            if (head_snap->lightrange < 1) {
                *flags_a |= K22_DELTA_A_LIGHT_COLOR;
            }
        }
        if (entity->base.blue != head_snap->blue ||
            entity->base.green != head_snap->green ||
            entity->base.red != head_snap->red) {
            *flags_a |= K22_DELTA_A_LIGHT_COLOR;
        }
        if (entity->base.frame != head_snap->frame ||
            entity->base.nextframe != head_snap->nextframe) {
            *flags_b |= K22_DELTA_B_FRAME;
        }
        if (entity->base.skin != head_snap->skin) {
            *flags_c |= K22_DELTA_C_SKIN;
        }
        if (entity->base.intern1[0] != tail_snap->intern1[0] ||
            entity->base.intern1[1] != tail_snap->intern1[1]) {
            *flags_a |= K22_DELTA_A_UV_ANIM;
        }
    }

    if (mode == K22_SYNC_MODE_FULL || mode == K22_SYNC_MODE_CREATE) {
        bool need_relink = false;

        if ((*flags_c & K22_DELTA_C_REBUILD_MASK) != 0U &&
            ((u32)entity->base.eflags & K22_ENTITY_EFLAG_MASK_HULL) < 3U) {
            CWorldEntityMgr_InitEntityCollisionHullMinMax(entity);
        }

        if (((*flags_b & K22_DELTA_B_POS) != 0U &&
             ((u32)entity->base.eflags & K22_ENTITY_EFLAG_NO_RELINK) == 0U) ||
            (*flags_c & K22_DELTA_C_REBUILD_MASK) != 0U) {
            need_relink = true;
        } else {
            const var *pos_arr = &entity->base.x;
            const var *bmin_arr = &entity->base.bmin.x;
            const var *bmax_arr = &entity->base.bmax.x;
            s32 axis;

            for (axis = 0; axis < 3; ++axis) {
                f32 expected_min = (f32)(bmin_arr[axis] + pos_arr[axis]) / ACKNEX_FIXED_SCALE_F - 1.0f;
                f32 expected_max = (f32)(bmax_arr[axis] + pos_arr[axis]) / ACKNEX_FIXED_SCALE_F + 1.0f;

                if (entity->world_bmin_f[axis] != expected_min ||
                    entity->world_bmax_f[axis] != expected_max) {
                    need_relink = true;
                    break;
                }
            }
        }

        if (need_relink) {
            CWorldEntityMgr_LinkEntity(&entity->base);
        }

        if ((*flags_b & K22_DELTA_B_ROT_MASK) != 0U) {
            entity->base.eflags |= (s32)K22_ENTITY_EFLAG_ROTATED;
        }
        entity->base.eflags &= ~(s32)K22_ENTITY_EFLAG_NO_RELINK;
    }

    if (entity->collider_id != 0U && entity->physics_disabled == 0) {
        bool rebuild_collider = ((*flags_c & K22_DELTA_C_SCALE) != 0U) ||
                                (mode != K22_SYNC_MODE_CREATE && (*flags_c & K22_DELTA_C_MODEL) != 0U);
        u8 pos_changed = (u8)(*flags_b & K22_DELTA_B_POS);
        u8 rot_changed = ((*flags_b & K22_DELTA_B_ROT_MASK) != 0U) ? 1U : 0U;

        if (rebuild_collider) {
            void *collider = CPhysicsOde_FindColliderByEntityId(entity->collider_id);
            CPhysicsOde_RecreateEntityColliderProxies(collider, 0U);
        } else if (pos_changed != 0U || rot_changed != 0U) {
            void *collider = CPhysicsOde_FindColliderByEntityId(entity->collider_id);
            CPhysicsOde_SyncEntityCollisionGeomTransforms(collider, pos_changed, rot_changed);
        }
    }

    if ((mode == K22_SYNC_MODE_FULL || mode == K22_SYNC_MODE_SERVER) &&
        (*flags_c != 0U || *flags_b != 0U || *flags_a != 0U || *flags_mat != 0U)) {
        memcpy(head_snap, &entity->base.type, sizeof(*head_snap));
        tail_snap->material = entity->base.material;
        tail_snap->intern1[0] = entity->base.intern1[0];
        tail_snap->intern1[1] = entity->base.intern1[1];
        tail_snap->intern1[2] = entity->base.intern1[2];
        tail_snap->flags2 = entity->base.flags2;
        tail_snap->attachname = entity->base.attachname;
    }
}

void CWorldEntityMgr_CheckFlushBroadcastBuffer(u32 flags)
{
    if ((s32)g_ent_state_63 > 0) {
        s32 bps_limit = *(const var *)(uintptr_t)g_ent_state_23 >> ACK_FIXED_SHIFT;

        if (flags != g_ent_state_2 || bps_limit <= (s32)g_ent_state_63) {
            CWorldEntityMgr_FlushBroadcastSendBuffer(g_ent_state_2);
        }
    }
    g_ent_state_2 = flags;
}

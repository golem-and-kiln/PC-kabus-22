/* Entity state helpers: snapshots, delta application, 64-byte STL partition/vector ops, and lightmap atlasing. */

#include "entity/entity_state_helpers.h"
#include <stdlib.h>
#include <string.h>

static s32 scale_alpha_to_byte(var alpha)
{
    s64 product = (s64)alpha * K22_ALPHA_TO_BYTE_MUL;
    u32 low_bits = (u32)product;
    u32 high_bits = (u32)((u64)product >> 32);
    s32 rounded = (s32)((low_bits >> ACK_FIXED_SHIFT) | (high_bits << 22)) +
                  (s32)((low_bits & K22_ALPHA_ROUND_BIT_MASK) != 0U ? 1U : 0U);

    return rounded >> ACK_FIXED_SHIFT;
}

static void swap_record64(EntityStateOpsK22Record64 *lhs, EntityStateOpsK22Record64 *rhs)
{
    EntityStateOpsK22Record64 swap_copy = *lhs;

    *lhs = *rhs;
    *rhs = swap_copy;
}

void CWorldEntityMgr_SnapshotEntityState(K22VmEntityFull *entity)
{
    entity->prev_asset = entity->asset;
    CCScriptVM_UpdateEntitySpatialTransform(&entity->base);
    entity->packed_ambient = (s16)(entity->base.ambient >> ACK_FIXED_SHIFT);
    entity->packed_albedo = (u8)(entity->base.albedo >> ACK_FIXED_SHIFT);
    entity->packed_alpha = (u8)scale_alpha_to_byte(entity->base.alpha);
    CWorldEntityMgr_UpdateEntityVisualBoundingBox(entity);
    entity->dirty_light_flag = 0U;
    entity->internal_flags ^= (entity->internal_flags ^ (u32)entity->base.flags) & K22_ENTITY_FLAGS_MASK_LOW24;
    memcpy(&entity->snapshot_a, &entity->base.type, K22_ENTITY_SNAPSHOT_HEAD_BYTES);
}

void CWorldEntityMgr_BroadcastSessionJoined(void)
{
    u8 *ring_buf = (u8 *)(uintptr_t)g_ent_state_61;
    const char *player_name = (const char *)(const void *)&g_ent_state_32;
    const char *session_name = (const char *)(const void *)&g_ent_state_30;

    if (g_ent_state_76 != 0U) {
        return;
    }

    g_ent_state_76 = 1U;
    if ((s32)g_ent_state_63 > 0) {
        s32 bps_limit = *(const var *)(uintptr_t)g_ent_state_23 >> ACK_FIXED_SHIFT;

        if (g_ent_state_2 != K22_NET_SEND_RELIABLE_JOIN || bps_limit <= (s32)g_ent_state_63) {
            CWorldEntityMgr_FlushBroadcastSendBuffer(g_ent_state_2);
        }
    }

    g_ent_state_2 = K22_NET_SEND_RELIABLE_JOIN;
    if ((s32)g_ent_state_62 < (s32)(g_ent_state_63 + 1U)) {
        u32 pad_bytes = (g_ent_state_63 - g_ent_state_62) + 1U;

        memset(ring_buf + g_ent_state_63, K22_NET_RING_PAD_BYTE, (size_t)pad_bytes);
        g_ent_state_63 = 0U;
    }

    ring_buf[g_ent_state_63] = K22_NET_MSG_SESSION_JOINED;
    g_ent_state_63 += 1U;

    CWorldEntityMgr_WriteNetBufferBytes(&g_ent_state_61, player_name, (u32)strlen(player_name) + 1U);
    Acknex_DiagImpl("\nSession %s joined as %s", session_name, player_name);
    CWorldEntityMgr_FlushBroadcastSendBuffer(K22_NET_SEND_RELIABLE_JOIN);
}

K22Pair64 *CWorldEntityMgr_RasterizeSoftwareSpanOrLightmapBlock(
    K22Pair64 *out_pair,
    EntityStateOpsK22Record64 *first,
    EntityStateOpsK22Record64 *last,
    K22Record64Pred pred)
{
    EntityStateOpsK22Record64 *pfirst = first + (last - first) / 2;
    EntityStateOpsK22Record64 *plast;
    EntityStateOpsK22Record64 *gfirst;
    EntityStateOpsK22Record64 *glast;

    CWorldEntityMgr_MedianOfMedians64(first, pfirst, last - 1, pred);
    plast = pfirst + 1;

    while (first < pfirst && pred(pfirst - 1, pfirst) == 0U && pred(pfirst, pfirst - 1) == 0U) {
        pfirst -= 1;
    }
    while (plast < last && pred(plast, pfirst) == 0U && pred(pfirst, plast) == 0U) {
        plast += 1;
    }

    gfirst = plast;
    glast = pfirst;

    for (;;) {
        for (; gfirst < last; gfirst += 1) {
            if (pred(pfirst, gfirst) != 0U) {
                continue;
            }
            if (pred(gfirst, pfirst) != 0U) {
                break;
            }
            swap_record64(plast, gfirst);
            plast += 1;
        }

        for (; first < glast; glast -= 1) {
            EntityStateOpsK22Record64 *probe = glast - 1;

            if (pred(probe, pfirst) != 0U) {
                continue;
            }
            if (pred(pfirst, probe) != 0U) {
                break;
            }
            pfirst -= 1;
            swap_record64(pfirst, probe);
        }

        if (glast == first && gfirst == last) {
            out_pair->first = pfirst;
            out_pair->second = plast;
            return out_pair;
        }

        if (glast == first) {
            if (plast != gfirst) {
                swap_record64(pfirst, plast);
            }
            swap_record64(pfirst, gfirst);
            plast += 1;
            pfirst += 1;
            gfirst += 1;
        } else if (gfirst == last) {
            glast -= 1;
            pfirst -= 1;
            if (glast != pfirst) {
                swap_record64(glast, pfirst);
            }
            plast -= 1;
            swap_record64(pfirst, plast);
        } else {
            glast -= 1;
            swap_record64(gfirst, glast);
            gfirst += 1;
        }
    }
}

void CWorldEntityMgr_ReleaseAttachedResource(K22AttachedResourceNode *node)
{
    if (node->sound_handle != NULL) {
        CAudioMgr_ReleaseLoadedSoundSampleIfValid(node->sound_handle);
        CAudioMgr_ValidateAndResolveSoundHandle(node->sound_handle);
        node->sound_handle = NULL;
    }
}

void CWorldEntityMgr_ApplyReceivedEntityStateDelta(K22VmEntityFull *entity)
{
    u8 flags_a = *(const u8 *)(const void *)&g_ent_state_38;
    u8 flags_b = *(const u8 *)(const void *)&g_ent_state_39;
    u8 flags_c = *(const u8 *)(const void *)&g_ent_state_67;

    if (flags_c != 0U) {
        if ((flags_c & K22_DELTA_C_MODEL) != 0U) {
            CWorldEntityMgr_UpdateEntityNetworkModel(entity, entity->base.type);
        }
        if ((flags_c & K22_DELTA_C_SCALE) != 0U) {
            Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)(const void *)&entity->base.scale_x, &entity->world_scale_f);
            entity->internal_flags |= K22_INTFLAG_ANGLE_DIRTY;
            CWorldEntityMgr_UpdateEntityVisualBoundingBox(entity);
            CWorldEntityMgr_UpdateWorldBspTree(&entity->prev_asset);
        }
        if ((flags_c & K22_DELTA_C_AMBIENT) != 0U) {
            entity->packed_ambient = (s16)(entity->base.ambient >> ACK_FIXED_SHIFT);
        }
        if ((flags_c & K22_DELTA_C_ALBEDO) != 0U) {
            entity->packed_albedo = (u8)(entity->base.albedo >> ACK_FIXED_SHIFT);
        }
    }

    if (flags_b != 0U) {
        if ((flags_b & K22_DELTA_B_POS) != 0U) {
            Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)(const void *)&entity->base.x, &entity->world_pos_f);
            CWorldEntityMgr_UpdateWorldBspTree(&entity->prev_asset);
            entity->internal_flags |= K22_INTFLAG_POS_DIRTY;
            entity->interp_prev_time = entity->interp_curr_time;
            entity->interp_curr_time = (f32)g_sim_clock_seconds;
            entity->interp_prev_pos = entity->interp_curr_pos;
            entity->interp_curr_pos = entity->world_pos_f;
        }
        if ((flags_b & K22_DELTA_B_PAN) != 0U) {
            entity->internal_flags |= K22_INTFLAG_ANGLE_DIRTY;
            entity->world_angles_f.x = (f32)entity->base.pan / ACKNEX_FIXED_SCALE_F;
        }
        if ((flags_b & K22_DELTA_B_TILT) != 0U) {
            entity->internal_flags |= K22_INTFLAG_ANGLE_DIRTY;
            entity->world_angles_f.y = (f32)entity->base.tilt / ACKNEX_FIXED_SCALE_F;
        }
        if ((flags_b & K22_DELTA_B_ROLL) != 0U) {
            entity->internal_flags |= K22_INTFLAG_ANGLE_DIRTY;
            entity->world_angles_f.z = (f32)entity->base.roll / ACKNEX_FIXED_SCALE_F;
        }
        if ((flags_b & K22_DELTA_B_FRAME) != 0U) {
            CCScriptVM_SetEntityFrameIndex(&entity->base, entity->base.frame, entity->base.nextframe);
        }
        if ((flags_b & K22_DELTA_B_FLAGS) != 0U) {
            u32 updated_flags = entity->internal_flags ^
                                ((entity->internal_flags ^ (u32)entity->base.flags) & K22_ENTITY_FLAGS_MASK_LOW24);

            entity->internal_flags = updated_flags;
            if (((u32)entity->base.flags & SHADOW) != 0U) {
                entity->internal_flags = updated_flags | K22_INTFLAG_POS_DIRTY;
            }
        }
    }

    if (flags_a != 0U) {
        if ((flags_a & K22_DELTA_A_LIGHT_RANGE) != 0U) {
            CCScriptVM_UpdateEntityDynamicLight(&entity->base);
        }
        if ((flags_a & K22_DELTA_A_LIGHT_COLOR) != 0U) {
            entity->light_blue = (u8)(entity->base.blue >> ACK_FIXED_SHIFT);
            entity->light_green = (u8)(entity->base.green >> ACK_FIXED_SHIFT);
            entity->light_red = (u8)(entity->base.red >> ACK_FIXED_SHIFT);
            if (entity->base.lightrange > 0) {
                CWorldEntityMgr_FindOrAllocEntityMaterialSlot(&entity->base);
            }
        }
        if ((flags_a & K22_DELTA_A_ALPHA) != 0U) {
            s32 alpha_byte = scale_alpha_to_byte(entity->base.alpha);

            if (alpha_byte < 0) {
                alpha_byte = 0;
            } else if (alpha_byte > K22_ALPHA_BYTE_MAX) {
                alpha_byte = K22_ALPHA_BYTE_MAX;
            }
            entity->packed_alpha = (u8)alpha_byte;
        }
    }
}

void CWorldEntityMgr_InsertStruct64VectorRange(EntityStateOpsK22Vector64 *vec, EntityStateOpsK22Record64 *pos, u32 count, const EntityStateOpsK22Record64 *item)
{
    EntityStateOpsK22Record64 copied_item;
    u32 size;
    u32 capacity;

    CWorldEntityMgr_CopyElement64(&copied_item, item);
    if (count == 0U) {
        return;
    }

    capacity = (vec->first == NULL) ? 0U : (u32)(vec->end - vec->first);
    size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);

    if (K22_VEC64_MAX_ELEMENTS - size < count) {
        CPhysicsOde_ThrowVertex44VectorTooLongError();
    }

    if (capacity < size + count) {
        u32 new_capacity = (K22_VEC64_MAX_ELEMENTS - (capacity >> 1) < capacity) ? 0U : (capacity + (capacity >> 1));
        EntityStateOpsK22Record64 *new_buf;
        EntityStateOpsK22Record64 *mid_dst;

        if (new_capacity < size + count) {
            new_capacity = size + count;
        }

        new_buf = (EntityStateOpsK22Record64 *)crt_operator_new(new_capacity * (u32)sizeof(EntityStateOpsK22Record64));
        mid_dst = CWorldEntityMgr_CopyRange64(vec->first, pos, new_buf);
        CWorldEntityMgr_CopyElements64(mid_dst, count, &copied_item);
        CWorldEntityMgr_CopyRange64(pos, vec->last, mid_dst + count);

        if (vec->first != NULL) {
            free(vec->first);
        }

        vec->end = new_buf + new_capacity;
        vec->last = new_buf + size + count;
        vec->first = new_buf;
        return;
    }

    if ((u32)(vec->last - pos) < count) {
        u32 tail_count = (u32)(vec->last - pos);

        CWorldEntityMgr_CopyRange64(pos, vec->last, pos + count);
        CWorldEntityMgr_Thunk_CopyElements64(vec->last, count - tail_count, &copied_item);
        vec->last += count;
        CPhysicsOde_FillBlock64Range(pos, vec->last - count, &copied_item);
        return;
    }

    {
        EntityStateOpsK22Record64 *old_last = vec->last;
        EntityStateOpsK22Record64 *pivot = old_last - count;

        vec->last = CWorldEntityMgr_CopyRange64(pivot, old_last, old_last);
        CPhysicsOde_CopyBackwardBlock64Range(pos, pivot, old_last);
        CPhysicsOde_FillBlock64Range(pos, pos + count, &copied_item);
    }
}

void CWorldEntityMgr_ResizeVector64(EntityStateOpsK22Vector64 *vec, u32 new_size, EntityStateOpsK22Record64 fill_item)
{
    u32 current_size = (vec->first == NULL) ? 0U : (u32)(vec->last - vec->first);

    if (current_size < new_size) {
        CWorldEntityMgr_InsertStruct64VectorRange(vec, vec->last, new_size - current_size, &fill_item);
        return;
    }

    if (vec->first != NULL && new_size < current_size) {
        EntityStateOpsK22Record64 *erase_iter = NULL;
        CWorldEntityMgr_EraseRange64(vec, &erase_iter, vec->first + new_size, vec->last);
    }
}

void CWorldEntityMgr_ResetAllEntityPhysics(void)
{
    void **entries = (void **)(uintptr_t)g_ent_state_72;
    s32 count = (s32)g_ent_state_73;
    s32 idx;

    for (idx = 0; idx < count; ++idx) {
        CWorldEntityMgr_CreateTextureMipmaps(entries[idx]);
    }
}

void CWorldEntityMgr_InitSpatialIndex(void)
{
    g_ent_state_113 = 0U;
    g_ent_state_108 = 0U;
    g_ent_state_109 = 0U;
    g_ent_state_104 = (u32)(uintptr_t)Acknex_AllocZeroMemory(K22_SPATIAL_TABLE_ALLOC_BYTES);
    g_ent_state_105 = (u32)(uintptr_t)Acknex_EngineAllocAligned(K22_SPATIAL_POOL_ALLOC_BYTES);
}

void CWorldEntityMgr_ExecuteEntityRenderEvents(void)
{
    AcknexTypesMATERIAL *mtl;

    if (*g_ack_debug_mode >= 1) {
        return;
    }

    for (mtl = (AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_52; mtl != NULL; mtl = (AcknexTypesMATERIAL *)mtl->link.next) {
        g_ren_state_31 = (u32)(uintptr_t)mtl;
        if (mtl->event != NULL && ((u32)mtl->flags & ENABLE_VIEW) != 0U) {
            CCScriptVM_ExecuteFunction((u32)(uintptr_t)mtl->event);
        }
    }
}

void CWorldEntityMgr_InitSurfaceLightmaps(void)
{
    K22WmbLevelData *level = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    s32 surf_idx;

    if (level->lightdata_v3 == NULL) {
        return;
    }

    for (surf_idx = 0; surf_idx < level->num_surfaces; ++surf_idx) {
        WmbLoaderK22WmbSurface *surf = &level->surfaces[surf_idx];

        if ((surf->flags & K22_LMAP_SURF_SKIP_MASK) == 0U) {
            surf->lightmap_y = 0U;
            surf->lightmap_x = 0U;
            if (surf->samples != NULL) {
                s32 width = (surf->extents[0] >> K22_LMAP_ATLAS_TILE_SHIFT) + 1;
                s32 height = (surf->extents[1] >> K22_LMAP_ATLAS_TILE_SHIFT) + 1;

                CRenderEngine_AllocManagedTextureAndTrackBytes(
                    &surf->lightmap_d3dtex, NULL, width, height, 0, 0, K22_LMAP_ATLAS_TEX_FLAGS);
                if (surf->lightmap_d3dtex == NULL) {
                    Acknex_ErrorDispatch_Error(K22_ERR_LIGHTMAP_ALLOC, "lightmap", 0);
                }
            }
        }
    }
}

K22D3dxMeshCom *CWorldEntityMgr_BuildMeshVertexBuffer(void)
{
    K22MeshBufferInfo *buf_info = (K22MeshBufferInfo *)(uintptr_t)g_ren_state_332;
    const K22MeshGeomHeader *geom_hdr = (const K22MeshGeomHeader *)(uintptr_t)g_ren_state_299;
    const K22MeshRenderFlags *render_flags = (const K22MeshRenderFlags *)(uintptr_t)g_ren_state_482;
    K22D3dxMeshCom *mesh = NULL;
    void *locked_indices = NULL;

    if (buf_info->index_buffer_node != NULL) {
        return buf_info->index_buffer_node->mesh;
    }

    g_ren_state_68 = (u32)mw_proc_0048cee1(
        geom_hdr->num_faces,
        buf_info->num_vertices,
        K22_MESH_CREATE_OPTIONS,
        K22_MESH_CREATE_FVF,
        (void *)(uintptr_t)g_ren_state_34,
        &mesh);

    buf_info->index_buffer_node = CWorldEntityMgr_CreateMeshBufferLinkNode(mesh, render_flags->flags & 2U);
    mesh->lpVtbl->LockIndexBuffer(mesh, 0U, &locked_indices);
    memcpy(locked_indices, buf_info->index_data, (size_t)(geom_hdr->num_faces * K22_MESH_INDEX_BYTES_PER_TRI));
    mesh->lpVtbl->UnlockIndexBuffer(mesh);
    return mesh;
}

void CWorldEntityMgr_BuildLightmapAtlases(void)
{
    K22WmbLevelData *level = (K22WmbLevelData *)(uintptr_t)g_bsp_state_102;
    u8 **atlas_pixels = (u8 **)(void *)&g_ent_state_110;
    void **atlas_textures = (void **)(void *)&g_ent_state_111;
    s32 surf_idx;

    if (level->lightdata_v3 == NULL) {
        return;
    }

    for (surf_idx = 0; surf_idx < level->num_surfaces; ++surf_idx) {
        WmbLoaderK22WmbSurface *surf = &level->surfaces[surf_idx];

        if (surf->lightmap_pixels != NULL && (surf->flags & K22_LMAP_SURF_SKIP_MASK) == 0U) {
            s32 rect_w = (surf->extents[0] >> K22_LMAP_ATLAS_TILE_SHIFT) + 1;
            s32 rect_h = (surf->extents[1] >> K22_LMAP_ATLAS_TILE_SHIFT) + 1;
            s32 page_idx;
            u8 *dst_row;
            const u8 *src_row;
            s32 row;

            surf->lightmap_x = 0U;
            surf->lightmap_y = 0U;
            page_idx = CWorldEntityMgr_AllocateLightmapRect(rect_w, rect_h, &surf->lightmap_x, &surf->lightmap_y);
            if ((s32)g_ent_state_107 < page_idx) {
                g_ent_state_107 = (u32)page_idx;
                atlas_pixels[page_idx] = (u8 *)CRenderEngine_AllocLevelMemory(K22_LMAP_ATLAS_ALLOC_BYTES);
                CRenderEngine_AllocManagedTextureAndTrackBytes(&atlas_textures[page_idx], NULL, 0, 0, 0, 0, 0U);
            }

            surf->lightmap_d3dtex = atlas_textures[page_idx];
            dst_row = atlas_pixels[page_idx] + (surf->lightmap_y * K22_LMAP_ATLAS_STRIDE_PIXELS + surf->lightmap_x) * 2U;
            src_row = surf->lightmap_pixels;

            for (row = 0; row < rect_h; ++row) {
                memcpy(dst_row, src_row, (size_t)rect_w * 2U);
                dst_row += K22_LMAP_ATLAS_STRIDE_BYTES;
                src_row += (size_t)rect_w * 2U;
            }

            surf->lightmap_x <<= K22_LMAP_ATLAS_TILE_SHIFT;
            surf->lightmap_y <<= K22_LMAP_ATLAS_TILE_SHIFT;
        }
    }
}

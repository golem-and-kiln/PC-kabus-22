/* World entity pool allocation, level entity/WMB loading, light slots, and resource cleanup. */

#include "entity/entity_lifecycle_core.h"
#include <string.h>

static f32 u32_bits_to_f32(u32 bits)
{
    f32 result = 0.0f;
    memcpy(&result, &bits, sizeof(result));
    return result;
}

static K22WmbTexHeader *find_shared_wmb_texture(const K22WmbFileTexEntry *src_tex)
{
    const var *tex_share = (const var *)(uintptr_t)g_ack_tex_share;
    const u8 *flag_tex_reload = (const u8 *)&g_ent_state_103;
    K22WmbTexHeader **shared_list = (K22WmbTexHeader **)(uintptr_t)g_ent_state_72;
    s32 shared_count = (s32)g_ent_state_73;
    s32 slot_idx;

    if (*tex_share == 0 || *flag_tex_reload != 0U) {
        return NULL;
    }

    for (slot_idx = 0; slot_idx < shared_count; slot_idx += 1) {
        K22WmbTexHeader *candidate = shared_list[slot_idx];

        if (strcmp(candidate->name, src_tex->name) == 0 &&
            candidate->width == src_tex->width &&
            candidate->height == src_tex->height) {
            if (slot_idx < (s32)g_ent_state_73) {
                return candidate;
            }
            break;
        }
    }
    return NULL;
}

static void populate_wmb_entity_from_v3(K22WmbEntityRecord *dst_ent, const K22WmbFileEntityV3 *src_ent)
{
    const u32 *src_words = (const u32 *)src_ent;
    u32 *dst_words = (u32 *)dst_ent;
    f32 default_scale_x = u32_bits_to_f32(g_ent_state_5);
    f32 default_scale_y = u32_bits_to_f32(g_ent_state_6);
    f32 default_scale_z = u32_bits_to_f32(g_ent_state_7);
    s32 word_idx;

    memcpy(dst_ent->name, src_ent->name, sizeof(dst_ent->name));
    if (src_ent->legacy_file_nul == '\0') {
        memcpy(dst_ent->filename, src_ent->legacy_file_head, sizeof(src_ent->legacy_file_head) + 1U);
        memcpy(dst_ent->action, src_ent->legacy_action, sizeof(dst_ent->action));
    } else {
        CAssetLoader_CopyStringBounded(
            dst_ent->filename,
            src_ent->legacy_file_head,
            K22_WMB_COPY_FILENAME_MAX_LEN);
    }

    for (word_idx = 0; word_idx < 10; word_idx += 1) {
        dst_words[word_idx] = src_words[word_idx];
    }

    if (dst_ent->scale.x < 0.0f || dst_ent->scale.x > K22_WMB_ENT_MAX_SCALE_F ||
        dst_ent->scale.y < 0.0f || dst_ent->scale.y > K22_WMB_ENT_MAX_SCALE_F ||
        dst_ent->scale.z < 0.0f || dst_ent->scale.z > K22_WMB_ENT_MAX_SCALE_F) {
        dst_ent->scale.x = default_scale_x;
        dst_ent->scale.y = default_scale_y;
        dst_ent->scale.z = default_scale_z;
    }

    dst_ent->ambient = src_ent->ambient;
    dst_ent->albedo = K22_WMB_ENT_DEFAULT_ALBEDO_F;
    dst_ent->flags = src_ent->flags;
    for (word_idx = 0; word_idx < 8; word_idx += 1) {
        dst_ent->skills[word_idx] = src_ent->legacy_skills[word_idx];
    }
}

static void populate_wmb_sound_record(K22WmbSound *dst_snd, const K22WmbFileSound *src_snd)
{
    const var *warn_level = (const var *)(uintptr_t)g_ack_warn_level;

    dst_snd->x = src_snd->pos[0];
    dst_snd->y = src_snd->pos[1];
    dst_snd->z = src_snd->pos[2];
    dst_snd->range = src_snd->range;
    if ((f64)src_snd->range < 1.0) {
        dst_snd->inv_range_pct = K22_WMB_SND_MAX_FALLOFF_F;
    } else {
        dst_snd->inv_range_pct = (f32)(100.0 / (f64)src_snd->range);
    }
    dst_snd->volume = src_snd->volume;
    dst_snd->unused_14 = src_snd->unused_18;
    dst_snd->flags_f = (f32)src_snd->flags_int;
    dst_snd->flags_raw = src_snd->flags_raw;
    dst_snd->sound = (void *)(uintptr_t)Acknex_SndCreateImpl(src_snd->filename);

    if ((g_ren_state_86 & K22_ENGINE_FLAG_NO_SND_WARN) == 0U &&
        *warn_level > 0 &&
        dst_snd->sound == NULL) {
        Acknex_ErrorDispatch_Error(K22_ERR_SOUND_LOAD_FAIL, src_snd->filename, 0);
    }
}

static K22WmbPath *populate_wmb_path_record(
    K22WmbPath *dst_path,
    const K22WmbFilePath *src_path,
    K22PathNodeRef **node_ref_cursor)
{
    const u8 *flag_tex_reload = (const u8 *)&g_ent_state_103;
    u8 *dst_bytes = (u8 *)dst_path;
    K22WmbPathPoint *points = (K22WmbPathPoint *)(dst_bytes + sizeof(K22WmbPath));
    const f32 *src_floats = src_path->values;
    s32 is_legacy_path = 0;
    s32 num_points;
    s32 num_edges;
    s32 point_idx;
    s32 edge_idx;
    var *out_vars;

    memcpy(dst_path->name, src_path->name, sizeof(dst_path->name));
    dst_path->points = points;
    dst_path->num_edges = src_path->raw_count;

    if (src_path->point_count_f <= 0.0f) {
        is_legacy_path = 1;
        num_points = src_path->raw_count;
        num_edges = src_path->raw_count;
    } else {
        num_points = (s32)src_path->point_count_f;
        num_edges = (src_path->raw_count - num_points * 3) / 2;
    }

    dst_path->num_points = num_points;
    dst_path->num_edges = num_edges;
    dst_path->nodes = (K22WmbPathNode *)(points + num_points);
    dst_path->edges = (K22WmbPathEdge *)(dst_path->nodes + num_points);

    out_vars = (var *)points;
    for (point_idx = 0; point_idx < num_points; point_idx += 1) {
        if (*flag_tex_reload != 0U) {
            K22PathNodeRef *ref = *node_ref_cursor;
            ref->path = dst_path;
            ref->point_index = point_idx + 1;
            ref->point_ptr = (K22WmbPathPoint *)out_vars;
            *node_ref_cursor = ref + 1;
        }
        out_vars[0] = (var)(src_floats[0] * ACKNEX_FIXED_SCALE_F);
        out_vars[1] = (var)(src_floats[1] * ACKNEX_FIXED_SCALE_F);
        out_vars[2] = (var)(src_floats[2] * ACKNEX_FIXED_SCALE_F);
        out_vars += 3;
        src_floats += 3;
    }

    if (is_legacy_path == 0) {
        for (point_idx = 0; point_idx < num_points; point_idx += 1) {
            s32 comp_idx;
            for (comp_idx = 0; comp_idx < 6; comp_idx += 1) {
                *out_vars = (var)(*src_floats * ACKNEX_FIXED_SCALE_F);
                out_vars += 1;
                src_floats += 1;
            }
        }
        for (edge_idx = 0; edge_idx < num_edges; edge_idx += 1) {
            s32 comp_idx;
            for (comp_idx = 0; comp_idx < 2; comp_idx += 1) {
                *out_vars = (var)(*src_floats);
                out_vars += 1;
                src_floats += 1;
            }
            for (comp_idx = 0; comp_idx < 4; comp_idx += 1) {
                *out_vars = (var)(*src_floats * ACKNEX_FIXED_SCALE_F);
                out_vars += 1;
                src_floats += 1;
            }
        }
    } else {
        K22WmbPathEdge *edges = dst_path->edges;
        const u32 *point_dwords = (const u32 *)dst_path->points;

        for (edge_idx = 0; edge_idx < num_edges; edge_idx += 1) {
            s32 next_node = edge_idx + 2;
            const AcknexTypesVECTOR *vec_a;
            const AcknexTypesVECTOR *vec_b;

            edges[edge_idx].from_node = edge_idx + 1;
            if (edge_idx >= num_edges - 1) {
                next_node = 1;
            }
            edges[edge_idx].to_node = next_node;
            vec_a = (const AcknexTypesVECTOR *)(const void *)(point_dwords + edge_idx);
            vec_b = (const AcknexTypesVECTOR *)(const void *)(point_dwords + next_node);
            edges[edge_idx].length = AcknexApi_VecDist(vec_a, vec_b);
            edges[edge_idx].weight = 0;
            edges[edge_idx].scale = K22_WMB_PATH_DEFAULT_SCALE;
            edges[edge_idx].skill = 0;
        }
    }

    dst_bytes += sizeof(K22WmbPath) +
        (size_t)num_points * sizeof(K22WmbPathPoint) +
        (size_t)num_points * sizeof(K22WmbPathNode) +
        (size_t)num_edges * sizeof(K22WmbPathEdge);
    return (K22WmbPath *)dst_bytes;
}

/* Pops the head free node from an object pool, links it into the active list, and returns it. */
AcknexTypesENTITY *CWorldEntityMgr_AllocatePoolNode(void *pool_mgr)
{
    K22ObjectPoolMgr *mgr = (K22ObjectPoolMgr *)pool_mgr;
    K22PoolNode *node = mgr->free_list_head;

    if (node == NULL) {
        return NULL;
    }
    mgr->active_count += 1;
    mgr->free_list_head = node->next;
    node->next = mgr->active_list_head;
    mgr->active_list_head = node;
    return (AcknexTypesENTITY *)node;
}

/* Allocates a specific pool slot by masked entity ID, unlinking it from the free list. */
AcknexTypesENTITY *CWorldEntityMgr_AllocateEntityById(void *pool_mgr, u32 entity_id)
{
    K22ObjectPoolMgr *mgr = (K22ObjectPoolMgr *)pool_mgr;
    size_t slot_offset = (size_t)(entity_id & K22_HANDLE_INDEX_MASK) * (size_t)mgr->stride;
    K22PoolNode *target = (K22PoolNode *)(mgr->pool_base + slot_offset);
    K22PoolNode *curr = mgr->free_list_head;
    K22PoolNode *prev;

    if (target == curr) {
        if (curr == NULL) {
            return NULL;
        }
        mgr->active_count += 1;
        mgr->free_list_head = curr->next;
        curr->next = mgr->active_list_head;
        mgr->active_list_head = curr;
        return (AcknexTypesENTITY *)curr;
    }

    mgr->active_count += 1;
    prev = curr;
    while (prev != NULL && prev->next != target) {
        K22PoolNode *next_free = prev->next;
        prev = next_free;
    }
    if (prev != NULL) {
        prev->next = target->next;
    }
    target->next = mgr->active_list_head;
    mgr->active_list_head = target;
    return (AcknexTypesENTITY *)target;
}

/* Returns all active pool nodes tagged 0x63000000 back to the free list and clears handle slots. */
void CWorldEntityMgr_PurgeMarkedEntities(CRenderEngine *engine)
{
    K22ObjectPoolMgr *mgr = (K22ObjectPoolMgr *)engine;
    K22PoolNode *curr = mgr->active_list_head;
    K22PoolNode *prev = NULL;

    while (curr != NULL) {
        u32 handle = (u32)curr->index;
        K22PoolNode *next_node = curr->next;

        if ((handle & K22_HANDLE_PREFIX_MASK) == K22_LEVEL_ENTITY_TYPE_TAG) {
            if (mgr->handle_table != NULL) {
                u32 slot_idx = handle & K22_HANDLE_INDEX_MASK;

                if (mgr->handle_table[slot_idx] == curr) {
                    mgr->handle_table[slot_idx] = NULL;
                }
            }
            mgr->active_count -= 1;
            if (prev == NULL) {
                mgr->active_list_head = next_node;
            } else {
                prev->next = next_node;
            }
            curr->next = mgr->free_list_head;
            mgr->free_list_head = curr;
        } else {
            prev = curr;
        }
        curr = next_node;
    }
}

/* Toggles an undirected edge (vert_a, vert_b) in the stencil shadow silhouette edge list. */
void CWorldEntityMgr_AddOrRemoveSilhouetteEdge(
    EntityLifecycleCoreK22SilhouetteEdge *edges,
    u32 *edge_count,
    s16 vert_a,
    s16 vert_b)
{
    u32 count = *edge_count;
    u32 idx;

    for (idx = 0U; idx < count; idx += 1U) {
        s16 edge_v0 = edges[idx].v0;
        s16 edge_v1 = edges[idx].v1;

        if ((edge_v0 == vert_a && edge_v1 == vert_b) || (edge_v0 == vert_b && edge_v1 == vert_a)) {
            if (count > 1U) {
                edges[idx] = edges[count - 1U];
            }
            *edge_count = count - 1U;
            return;
        }
    }

    edges[count].v0 = vert_a;
    edges[count].v1 = vert_b;
    *edge_count = count + 1U;
}

/* Finds an entity's dynamic light slot or allocates/evicts the oldest non-sun slot. */
K22LightSlot *CWorldEntityMgr_FindOrAllocEntityMaterialSlot(AcknexTypesENTITY *entity)
{
    K22LightSlot *slots = (K22LightSlot *)(uintptr_t)g_ren_state_89;
    AcknexTypesENTITY *sun_entity = (AcknexTypesENTITY *)(uintptr_t)g_ren_state_2;
    const var *d3d_transform = (const var *)(uintptr_t)g_ack_d3d_transform;
    s32 max_lights = (s32)g_ren_state_21;
    s32 chosen_idx = 0;
    s32 idx;
    K22LightSlot *slot;

    if (slots == NULL) {
        return NULL;
    }

    for (idx = 0; idx < max_lights; idx += 1) {
        if (slots[idx].entity == entity) {
            return &slots[idx];
        }
    }

    for (idx = 0; idx < max_lights; idx += 1) {
        if (slots[idx].entity == NULL) {
            chosen_idx = idx;
            break;
        }
    }

    if (idx == max_lights) {
        const K22EntityState *ent_state = (const K22EntityState *)entity;
        f32 oldest_time = (f32)g_sim_clock_seconds;
        s32 search_idx;

        if (entity != sun_entity && (ent_state->internal_flags & K22_ENTITY_DYNLIGHT_ACTIVE) != 0U) {
            return NULL;
        }

        chosen_idx = K22_LIGHT_DEFAULT_EVICT_IDX;
        for (search_idx = 0; search_idx < max_lights; search_idx += 1) {
            if (slots[search_idx].light_type != K22_LIGHT_TYPE_SUN &&
                slots[search_idx].timestamp < oldest_time) {
                oldest_time = slots[search_idx].timestamp;
                chosen_idx = search_idx;
            }
        }
    }

    slot = &slots[chosen_idx];
    memset(slot, 0, sizeof(*slot));
    slot->timestamp = (f32)g_sim_clock_seconds;
    slot->entity = entity;
    if (entity != sun_entity && ((u32)entity->flags & K22_ENTITY_FLAG_CAST) != 0U) {
        slot->flags |= K22_LIGHT_SLOT_CAST_FLAG;
    }

    if (*d3d_transform != 0) {
        K22EntityD3dDevice9 *d3d_device = (K22EntityD3dDevice9 *)(uintptr_t)g_ren_state_34;

        d3d_device->lpVtbl->LightEnable(d3d_device, (u32)idx, FALSE);
        slot->diffuse_a = 1.0f;
        slot->diffuse_r = 0.5f;
        slot->diffuse_g = 0.5f;
        slot->diffuse_b = 0.5f;
        slot->specular_a = 1.0f;
        slot->specular_r = 0.0f;
        slot->specular_g = 0.0f;
        slot->specular_b = 0.0f;
    }
    return slot;
}

/* Clears the particle pool active list and resets the engine particle counter. */
void CWorldEntityMgr_ResetParticlePoolAndCount(void)
{
    CParticlePoolMgr_ResetParticlePoolSlots(&g_particle_pool_mgr);
    *g_ack_num_particles = 0;
}

/* Allocates and registers a mesh buffer link node in the engine resource list. */
K22MeshBufferNode *CWorldEntityMgr_CreateMeshBufferLinkNode(void *resource, s32 is_secondary)
{
    K22MeshBufferNode *node = (K22MeshBufferNode *)Acknex_AllocZeroMemory((u32)sizeof(K22MeshBufferNode));
    u32 type_tag = (is_secondary != 0) ? K22_MESH_NODE_TAG_SECONDARY : K22_MESH_NODE_TAG_PRIMARY;

    Acknex_InsertTextureDescriptor(node, (void **)&g_ren_state_71, type_tag);
    node->resource = resource;
    return node;
}

/* Loads WMB level textures and mip chain data from the textures lump, sharing duplicates when enabled. */
void CWorldEntityMgr_LoadWmbTexturesAndLightmaps(const K22WmbLumpRef *lump)
{
    K22WmbWorldHeader *bsp = (K22WmbWorldHeader *)(uintptr_t)g_bsp_state_102;
    u8 *file_base = (u8 *)(uintptr_t)g_bsp_state_104;
    u8 *lump_base;
    const s32 *tex_offsets;
    s32 num_textures;
    s32 tex_idx;

    if (lump->size == 0) {
        bsp->textures = NULL;
        return;
    }

    lump_base = file_base + lump->offset;
    tex_offsets = (const s32 *)lump_base;
    num_textures = tex_offsets[0];
    bsp->num_textures = num_textures;
    bsp->textures = (K22WmbTexHeader **)CRenderEngine_AllocLevelMemory((u32)(num_textures << 2));

    for (tex_idx = 0; tex_idx < num_textures; tex_idx += 1) {
        s32 rel_offset = tex_offsets[1 + tex_idx];
        K22WmbFileTexEntry *src_tex;
        K22WmbTexHeader *shared_tex;
        K22WmbTexHeader *dst_tex;
        u32 pixel_count;
        u32 bytespp;
        u32 mip_total_pixels;
        u32 data_bytes;
        u32 mip0_bytes;
        const var *automaterial;
        K22WmbTexHeader **shared_list;
        s32 mip_idx;

        if (rel_offset == -1) {
            continue;
        }

        src_tex = (K22WmbFileTexEntry *)(lump_base + rel_offset);
        pixel_count = (u32)src_tex->width * (u32)src_tex->height;
        bytespp = (u32)(src_tex->mip_offsets[1] - src_tex->mip_offsets[0]) / pixel_count;
        mip_total_pixels = (pixel_count >> 6) * K22_WMB_TEX_MIP_SCALE_NUM;
        crt_proc_005b86da(src_tex->name);

        shared_tex = find_shared_wmb_texture(src_tex);
        if (shared_tex != NULL) {
            bsp->textures[tex_idx] = shared_tex;
            continue;
        }

        data_bytes = mip_total_pixels * bytespp;
        dst_tex = (K22WmbTexHeader *)CRenderEngine_AllocLevelMemory(data_bytes + K22_WMB_TEX_MIP_HEADER_BYTES);
        shared_list = (K22WmbTexHeader **)(uintptr_t)g_ent_state_72;
        shared_list[g_ent_state_73] = dst_tex;
        g_ent_state_73 += 1U;
        bsp->textures[tex_idx] = dst_tex;

        memset(dst_tex, 0, K22_WMB_TEX_MIP_HEADER_BYTES);
        memcpy(dst_tex->name, src_tex->name, K22_WMB_TEX_NAME_LEN);

        automaterial = (const var *)(uintptr_t)g_ack_d3d_automaterial;
        if (*automaterial != 0) {
            char mat_name[K22_WMB_TEX_NAME_LEN + 1];
            char *dot_pos;

            memcpy(mat_name, src_tex->name, K22_WMB_TEX_NAME_LEN);
            mat_name[K22_WMB_TEX_NAME_LEN] = '\0';
            dot_pos = strrchr(mat_name, '.');
            if (dot_pos != NULL) {
                *dot_pos = '_';
            }
            dst_tex->material = Acknex_FindMaterialByName(mat_name);
        }

        dst_tex->width = src_tex->width;
        dst_tex->height = src_tex->height;
        dst_tex->bytespp = (s32)bytespp;
        dst_tex->mip_offsets[0] = (s32)K22_WMB_TEX_MIP_HEADER_BYTES;

        mip0_bytes = bytespp * pixel_count;
        for (mip_idx = 0; mip_idx < 3; mip_idx += 1) {
            dst_tex->mip_d3dtex[mip_idx] = NULL;
            dst_tex->mip_offsets[mip_idx + 1] =
                dst_tex->mip_offsets[mip_idx] + (s32)(mip0_bytes >> (u8)(mip_idx * 2));
        }

        memcpy(
            (u8 *)dst_tex + K22_WMB_TEX_MIP_HEADER_BYTES,
            (const u8 *)src_tex + sizeof(K22WmbFileTexEntry),
            data_bytes);
    }
}

/* Parses WMB level objects (positions, lights, entities, sounds, sun/fog info, and paths). */
void CWorldEntityMgr_LoadWmbObjectListEntitiesLightsPaths(const K22WmbLumpRef *lump)
{
    K22WmbWorldHeader *bsp = (K22WmbWorldHeader *)(uintptr_t)g_bsp_state_102;
    const u8 *file_base = (const u8 *)(uintptr_t)g_bsp_state_104;
    const u8 *lump_base = file_base + lump->offset;
    const s32 *obj_offsets = (const s32 *)lump_base;
    s32 obj_count = obj_offsets[0];
    const u8 *flag_tex_reload = (const u8 *)&g_ent_state_103;
    u8 *has_lightmaps = (u8 *)&g_bsp_state_101;
    s32 path_node_units = 0;
    s32 obj_idx;
    K22WmbPosition *dst_pos;
    K22WmbLight *dst_light;
    K22WmbEntityRecord *dst_ent;
    K22WmbSound *dst_snd;
    K22WmbPath *dst_path;
    K22PathNodeRef *node_ref_cursor;

    bsp->num_positions = 0;
    bsp->num_entities = 0;
    bsp->num_lights = 0;
    bsp->num_sounds = 0;
    bsp->num_paths = 0;
    if (*flag_tex_reload != 0U) {
        g_ent_state_75 = 0U;
    }
    *has_lightmaps = 0U;

    for (obj_idx = 0; obj_idx < obj_count; obj_idx += 1) {
        const u8 *obj = lump_base + obj_offsets[1 + obj_idx];
        const u32 *obj_words = (const u32 *)obj;

        switch (obj_words[0]) {
        case K22_WMB_OBJ_POSITION:
            bsp->num_positions += 1;
            break;
        case K22_WMB_OBJ_LIGHT:
            bsp->num_lights += 1;
            break;
        case K22_WMB_OBJ_ENTITY_LEGACY:
        case K22_WMB_OBJ_ENTITY_V6:
            bsp->num_entities += 1;
            break;
        case K22_WMB_OBJ_SOUND:
            bsp->num_sounds += 1;
            break;
        case K22_WMB_OBJ_PATH: {
            const K22WmbFilePath *path_obj = (const K22WmbFilePath *)obj;

            bsp->num_paths += 1;
            if ((f64)path_obj->point_count_f == 0.0) {
                path_node_units += path_obj->raw_count * 5;
                g_ent_state_75 += (u32)path_obj->raw_count;
            } else {
                path_node_units += path_obj->raw_count;
                g_ent_state_75 += (u32)(s32)path_obj->point_count_f;
            }
            break;
        }
        default:
            break;
        }
    }

    dst_pos = NULL;
    if (bsp->num_positions > 0) {
        dst_pos = (K22WmbPosition *)CRenderEngine_AllocLevelMemory(
            (u32)bsp->num_positions * (u32)sizeof(K22WmbPosition));
    }
    bsp->positions = dst_pos;

    dst_light = NULL;
    if (bsp->num_lights > 0) {
        dst_light = (K22WmbLight *)CRenderEngine_AllocLevelMemory(
            (u32)bsp->num_lights * (u32)sizeof(K22WmbLight));
    }
    bsp->lights = dst_light;

    dst_ent = NULL;
    if (bsp->num_entities > 0) {
        dst_ent = (K22WmbEntityRecord *)CRenderEngine_AllocLevelMemory(
            (u32)bsp->num_entities * (u32)sizeof(K22WmbEntityRecord));
    }
    bsp->entities = dst_ent;

    dst_snd = NULL;
    if (bsp->num_sounds > 0) {
        dst_snd = (K22WmbSound *)CRenderEngine_AllocLevelMemory(
            (u32)bsp->num_sounds * (u32)sizeof(K22WmbSound));
    }
    bsp->sounds = dst_snd;

    dst_path = NULL;
    if (bsp->num_paths > 0) {
        u32 path_bytes = (u32)bsp->num_paths * (u32)sizeof(K22WmbPath) + (u32)path_node_units * 12U;
        dst_path = (K22WmbPath *)CRenderEngine_AllocLevelMemory(path_bytes);
        if (*flag_tex_reload != 0U) {
            g_ent_state_74 = (u32)(uintptr_t)CRenderEngine_AllocLevelMemory(g_ent_state_75 << 4);
        }
    }
    bsp->paths = dst_path;
    node_ref_cursor = (K22PathNodeRef *)(uintptr_t)g_ent_state_74;

    for (obj_idx = 0; obj_idx < obj_count; obj_idx += 1) {
        const u8 *obj = file_base + obj_offsets[1 + obj_idx] + lump->offset;
        const u32 *obj_words = (const u32 *)obj;

        switch (obj_words[0]) {
        case K22_WMB_OBJ_POSITION:
            memcpy(dst_pos, obj, sizeof(K22WmbPosition));
            dst_pos += 1;
            break;
        case K22_WMB_OBJ_LIGHT:
            memcpy(dst_light, obj, sizeof(K22WmbLight));
            dst_light += 1;
            break;
        case K22_WMB_OBJ_ENTITY_LEGACY:
            populate_wmb_entity_from_v3(dst_ent, (const K22WmbFileEntityV3 *)obj);
            dst_ent += 1;
            break;
        case K22_WMB_OBJ_SOUND:
            populate_wmb_sound_record(dst_snd, (const K22WmbFileSound *)obj);
            if (dst_snd->sound != NULL) {
                dst_snd += 1;
            }
            break;
        case K22_WMB_OBJ_SUN_INFO: {
            const K22WmbFileSunInfo *sun_obj = (const K22WmbFileSunInfo *)obj;

            if ((s32)g_bsp_state_103 >= K22_WMB_SUN_VERSION_MIN &&
                (sun_obj->sun_flags & K22_WMB_SUN_HAS_LMAP_FLAG) != 0U) {
                *has_lightmaps = 1U;
            }
            bsp->lightmap_bytespp = (s32)sun_obj->lightmap_bytespp;
            if (*flag_tex_reload != 0U) {
                g_ack_sun_angle[0] = (var)(sun_obj->sun_azimuth * ACKNEX_FIXED_SCALE_F);
                g_ack_sun_angle[1] = (var)(sun_obj->sun_elevation * ACKNEX_FIXED_SCALE_F);
            }
            break;
        }
        case K22_WMB_OBJ_PATH:
            dst_path = populate_wmb_path_record(dst_path, (const K22WmbFilePath *)obj, &node_ref_cursor);
            break;
        case K22_WMB_OBJ_ENTITY_V6:
            memcpy(dst_ent, obj, sizeof(K22WmbEntityRecord));
            dst_ent += 1;
            break;
        default:
            break;
        }
    }
}

/* Resets pools and level subsystems, loads the WMB level, spawns world entities, and starts physics. */
void CWorldEntityMgr_LoadLevelAndRestartSubsystems(const char *level_name)
{
    const var *max_entities_var = (const var *)(uintptr_t)g_phys_state_6;
    const var *polycollision_var = (const var *)(uintptr_t)g_ack_enable_polycollision;
    const var *map_subents_var = (const var *)(uintptr_t)g_ack_map_subents;
    const var *shadow_stencil_var = (const var *)(uintptr_t)g_ack_shadow_stencil;
    K22AssetDesc *level_asset;
    K22EntityState *level_ent;
    K22WmbWorldHeader *bsp;
    K22WmbEntityRecord *wmb_entities;
    K22View *view;
    s32 pos_idx;
    s32 ent_idx;

    u32 *clear_dwords = &g_ent_state_43;
    s32 clear_idx;

    Acknex_TimerImpl(K22_TIMER_CMD_RESET);
    if (g_ent_state_55 == 0U) {
        CRenderEngine_AllocLevelMemory(0U);
        g_ent_state_55 = (u32)CRenderEngine_GetDynamicBufferSize();
    }

    g_ent_state_44 = 0U;
    g_ent_state_45 = 0U;
    g_ent_state_46 = 0U;
    g_ent_state_47 = 0U;
    for (clear_idx = 0; clear_idx < K22_WMB_LEVEL_CLEAR_DWORDS; clear_idx += 1) {
        clear_dwords[clear_idx] = 0U;
    }

    CWorldEntityMgr_ClearDynamicTextures();
    CRenderEngine_ResetDynamicBufferPosition((s32)g_ent_state_55);
    CWorldEntityMgr_ResetEntityLookupTable();
    CParticlePoolMgr_AllocAndInitParticlePool();
    CRenderEngine_ResetRenderCounters();

    g_ent_state_84 = (u32)(*max_entities_var >> ACK_FIXED_SHIFT);
    g_ent_state_85 = (u32)sizeof(K22EntityState);
    g_ent_state_83 = (u32)(uintptr_t)CRenderEngine_AllocLevelMemory(
        g_ent_state_84 * (u32)sizeof(K22EntityState));
    g_ent_state_86 = (u32)(uintptr_t)CRenderEngine_AllocLevelMemory(g_ent_state_84 << 2);
    CParticlePoolMgr_ResetParticlePoolSlots((CParticlePoolMgr *)&g_render_engine);
    CWorldEntityMgr_AllocNetSyncBuffers((s32)g_ent_state_84);
    g_bsp_state_13 = (u32)(uintptr_t)CRenderEngine_AllocLevelMemory((u32)sizeof(K22EntityState));

    Acknex_TimerImpl(K22_TIMER_CMD_RESET);
    level_asset = CWorldEntityMgr_LoadModelAssetWithLODs(level_name, K22_LOAD_MODE_LEVEL_WMB);
    g_level_render_ready = (s32)(uintptr_t)level_asset;
    if (level_asset == NULL) {
        Acknex_ErrorDispatch_Error(K22_ERR_LEVEL_LOAD_FAIL, level_name, 0);
        level_asset = (K22AssetDesc *)(uintptr_t)g_level_render_ready;
    }

    level_ent = (K22EntityState *)(uintptr_t)g_bsp_state_13;
    level_ent->asset = level_asset;
    level_ent->render_slot[0] = (u32)(uintptr_t)level_asset;
    level_ent->base.type = (char *)level_asset;
    g_bsp_state_14 = (u32)(uintptr_t)level_asset->data;

    CBspCollisionTree_InitLevelCollisionTree();
    g_world_net_state_10 = 0U;
    g_world_net_state_0c = 0U;
    g_ent_state_51 = 0U;
    g_world_net_state_14 = 0U;
    g_ent_state_36 = 0U;
    g_ent_state_35 = 0U;
    g_ent_state_34 = 0U;
    g_ent_state_37 = 0U;

    bsp = (K22WmbWorldHeader *)(uintptr_t)g_bsp_state_14;
    g_view_eye_pos.x = u32_bits_to_f32(g_bsp_state_17);
    g_view_eye_pos.y = u32_bits_to_f32(g_bsp_state_18);
    g_view_eye_pos.z = u32_bits_to_f32(g_bsp_state_19);
    g_view_eye_dir = g_view_eye_pos;

    for (pos_idx = 0; pos_idx < bsp->num_positions; pos_idx += 1) {
        const K22WmbPosition *pos = &bsp->positions[pos_idx];

        if (pos->type == K22_WMB_OBJ_POSITION) {
            g_view_eye_pos.x = pos->x;
            g_view_eye_pos.y = pos->y;
            g_view_eye_pos.z = pos->z + K22_WMB_EYE_Z_OFFSET_F;
            g_view_eye_dir.x = pos->pan;
            g_view_eye_dir.y = pos->tilt;
            g_view_eye_dir.z = pos->roll;
            break;
        }
    }

    for (view = g_view_list_head; view != NULL; view = (K22View *)view->base.link.next) {
        if ((view->base.flags & VISIBLE) != 0) {
            view->base.x = (var)(g_view_eye_pos.x * ACKNEX_FIXED_SCALE_F);
            view->base.y = (var)(g_view_eye_pos.y * ACKNEX_FIXED_SCALE_F);
            view->base.z = (var)(g_view_eye_pos.z * ACKNEX_FIXED_SCALE_F);
            view->base.pan = (var)(g_view_eye_dir.x * ACKNEX_FIXED_SCALE_F);
            view->base.tilt = (var)(g_view_eye_dir.y * ACKNEX_FIXED_SCALE_F);
            view->base.roll = (var)(g_view_eye_dir.z * ACKNEX_FIXED_SCALE_F);
        }
    }

    CWorldEntityMgr_ResetPhysicsState();
    CAssetLoader_CopyStringBounded(
        (char *)&g_ent_state_31,
        level_name,
        K22_WMB_COPY_LEVELNAME_MAX_LEN);
    Acknex_TimerImpl(K22_TIMER_CMD_RESET);

    if (*polycollision_var != 0) {
        CPhysicsOde_ShutdownPhysicsWorld();
        CPhysicsOde_InitializePhysicsWorld();
        Acknex_DiagImpl("\nPhysics restarted");
    }

    Acknex_TimerImpl(K22_TIMER_CMD_RESET);
    wmb_entities = (K22WmbEntityRecord *)bsp->entities;
    for (ent_idx = 0; ent_idx < bsp->num_entities; ent_idx += 1) {
        AcknexTypesENTITY *created = CWorldEntityMgr_CreateWorldOrSkyEntity(&wmb_entities[ent_idx], NULL, (u32)ent_idx);

        if (*map_subents_var != 0 && created != NULL) {
            K22EntityState *created_ext = (K22EntityState *)created;

            if (created_ext->asset != NULL &&
                (created_ext->asset->flags & K22_ASSET_FLAG_WMB) != 0U) {
                K22WmbWorldHeader *sub_bsp = (K22WmbWorldHeader *)created_ext->asset->data;
                K22WmbEntityRecord *sub_ents = (K22WmbEntityRecord *)sub_bsp->entities;
                s32 sub_idx;

                for (sub_idx = 0; sub_idx < sub_bsp->num_entities; sub_idx += 1) {
                    CWorldEntityMgr_CreateWorldOrSkyEntity(&sub_ents[sub_idx], created, 0xFFFFFFFFU);
                }
            }
        }
    }

    for (ent_idx = 0; ent_idx < bsp->num_entities; ent_idx += 1) {
        s32 parent_idx = wmb_entities[ent_idx].parent_idx;

        if (parent_idx > 0) {
            K22EntityState *ent_ext = (K22EntityState *)wmb_entities[ent_idx].entity;

            if (ent_ext->parent == NULL) {
                ent_ext->parent = wmb_entities[parent_idx].entity;
            }
        }
    }

    CBspCollisionTree_InitializeBoundingBoxCollisionTree();
    if (*shadow_stencil_var != 0) {
        CWorldEntityMgr_CreateQuadVertexBuffer((void *)(uintptr_t)g_ren_state_34);
    }

    Acknex_TimerImpl(K22_TIMER_CMD_RESET);
    if (g_bsp_state_2 != 0U) {
        CWorldEntityMgr_UploadLightmapTextures();
        CWorldEntityMgr_ResetAllEntityPhysics();
    }

    g_audio_devices_active = 1;
    g_ent_state_57 = 0U;
    g_ent_state_77 = 0U;
    Acknex_DiagImpl("...ok");
    Acknex_TimerImpl(K22_TIMER_CMD_RESET);
}

/* Unlinks a media/sound stream node from the active list, frees its sound handle, and frees the node. */
void CWorldEntityMgr_RemoveEntity(K22MediaStreamNode *node)
{
    K22MediaStreamNode *head = (K22MediaStreamNode *)(uintptr_t)g_ent_state_25;
    K22MediaStreamNode *curr;

    if (node == NULL || head == NULL) {
        return;
    }

    if (node == head) {
        g_ent_state_25 = (u32)(uintptr_t)head->next;
        if (node->sound_sample != NULL) {
            CAudioMgr_ReleaseLoadedSoundSampleIfValid(node->sound_sample);
            CAudioMgr_ValidateAndResolveSoundHandle(node->sound_sample);
            node->sound_sample = NULL;
        }
        Acknex_StrForNumImpl(node);
        return;
    }

    curr = head;
    while (curr->next != NULL) {
        K22MediaStreamNode *next_node = curr->next;

        if (next_node == node) {
            curr->next = node->next;
            CWorldEntityMgr_ReleaseAttachedResource(node);
            Acknex_StrForNumImpl(node);
            return;
        }
        curr = next_node;
    }
}

/* Creates a dynamic or local entity from a model asset, initializes physics/action, and links it to BSP. */
AcknexTypesENTITY *CWorldEntityMgr_CreateEntityInstance(
    const char *model_name,
    const AcknexTypesVECTOR *pos,
    void *action_fn,
    s32 client_id,
    s32 is_local,
    s32 eflags)
{
    AcknexTypesENTITY *entity;

    if (pos == NULL || g_level_render_ready == 0) {
        return NULL;
    }

    entity = CWorldEntityMgr_CreateEntityFromModel((void *)(uintptr_t)model_name, is_local);
    if (entity == NULL) {
        return NULL;
    }

    entity->emask |= DYNAMIC;
    entity->client_id = client_id;
    entity->eflags = eflags;
    entity->x = pos->x;
    entity->y = pos->y;
    entity->z = pos->z;
    CWorldEntityMgr_SyncEntityAssetAndStateChanges(entity, K22_ENTITY_SYNC_FULL_MODE);

    if (CCScriptVM_IsEntityRenderable(entity) != 0U) {
        CPhysicsOde_RegisterEntityCollider(entity);
    }

    if (action_fn != NULL) {
        CCScriptVM_TriggerEntityEventWithContext(
            action_fn,
            (s32)(uintptr_t)entity,
            (s32)g_bsp_state_4,
            0);
        CWorldEntityMgr_SyncEntityAssetAndStateChanges(entity, K22_ENTITY_SYNC_FULL_MODE);
    }

    CWorldEntityMgr_LinkEntityToBsp(entity);
    return entity;
}

/* Restores a deserialized entity's name, syncs visual state while preserving bounds/eflags, and links it. */
void CWorldEntityMgr_InitLoadedEntity(AcknexTypesENTITY *entity)
{
    K22EntityState *ext = (K22EntityState *)entity;
    s32 orig_eflags = entity->eflags;
    AcknexTypesVECTOR prev_bmin;
    AcknexTypesVECTOR prev_bmax;

    if ((orig_eflags & K22_EFLAG_WORLD_ENTITY) != 0 && entity->client_id >= 0) {
        const K22WmbWorldHeader *bsp = (const K22WmbWorldHeader *)(uintptr_t)g_bsp_state_14;
        K22WmbEntityRecord *wmb_ents = (K22WmbEntityRecord *)bsp->entities;

        entity->link.name = wmb_ents[entity->client_id].name;
    }

    prev_bmin = entity->bmin;
    prev_bmax = entity->bmax;
    entity->eflags = orig_eflags | K22_EFLAG_INIT_LOAD_MASK;
    CWorldEntityMgr_SyncEntityAssetAndStateChanges(entity, K22_ENTITY_SYNC_FULL_MODE);
    CWorldEntityMgr_LinkEntityToBsp(entity);

    entity->eflags ^= (entity->eflags ^ orig_eflags) & K22_EFLAG_LOADED_RESTORE_MASK;
    entity->bmin = prev_bmin;
    entity->bmax = prev_bmax;

    if ((ext->asset->flags & K22_ASSET_INIT_COLLIDER_MASK) != 0U) {
        CPhysicsOde_RegisterEntityCollider(entity);
    }
    CWorldEntityMgr_LinkEntity(entity);
}

/* Spawns a WMB world or sky entity from a level entity record, binds skills/path/action, and adds physics. */
AcknexTypesENTITY *CWorldEntityMgr_CreateWorldOrSkyEntity(
    K22WmbEntityRecord *wmb_ent,
    AcknexTypesENTITY *parent_ent,
    u32 client_id)
{
    AcknexTypesENTITY *entity;
    K22EntityState *ext;
    u32 *bsp_link_flags;
    const var *local_fn_var;
    s32 skill_idx;

    if (wmb_ent == NULL) {
        return NULL;
    }

    entity = CWorldEntityMgr_CreateEntityFromModel(wmb_ent->filename, 1);
    if (entity == NULL) {
        return NULL;
    }

    if ((g_ren_state_86 & K22_ENGINE_FLAG_SKY_CUBE) != 0U) {
        g_ren_state_24 = (u32)(uintptr_t)entity;
        entity->flags2 |= (s32)K22_SKY_CUBE_FLAGS2;
        return entity;
    }

    if ((g_ren_state_86 & K22_ENGINE_FLAG_SKY_DOME) != 0U) {
        const var *sky_speed = (const var *)(uintptr_t)g_ack_sky_speed;

        g_ren_state_25 = (u32)(uintptr_t)entity;
        entity->flags2 |= (s32)K22_SKY_DOME_FLAGS2;
        entity->intern1[0] = sky_speed[0];
        entity->intern1[1] = sky_speed[1];
        return entity;
    }

    ext = (K22EntityState *)entity;
    wmb_ent->entity = entity;
    entity->link.name = wmb_ent->name;
    entity->eflags |= K22_EFLAG_WORLD_ENTITY;
    entity->client_id = (s32)client_id;

    CMath_GenerateRandomVector(&wmb_ent->pos, (AcknexTypesVECTOR *)&entity->x);
    CMath_GenerateRandomVector(&wmb_ent->scale, (AcknexTypesVECTOR *)&entity->scale_x);
    CMath_GenerateRandomVector(&wmb_ent->ang, (AcknexTypesVECTOR *)&entity->pan);

    entity->z = (var)((f32)entity->z - (f32)entity->scale_z * ext->asset->min_z);
    CWorldEntityMgr_AttachEntityToParent(entity, parent_ent);

    entity->ambient = (var)(wmb_ent->ambient * ACKNEX_FIXED_SCALE_F);
    entity->albedo = (var)(wmb_ent->albedo * ACKNEX_FIXED_SCALE_F);
    entity->flags |= wmb_ent->flags;
    entity->pan %= K22_ENTITY_PAN_MODULUS;

    if ((ext->asset->flags & K22_ASSET_SPRITE_ORIENT_FLAG) != 0U &&
        (entity->pan != 0 || entity->tilt != 0 || entity->roll != 0)) {
        entity->flags |= ORIENTED;
    }
    if ((ext->asset->flags & K22_ASSET_POLY_COLLISION_MASK) != 0U) {
        entity->flags |= POLYGON;
    }
    if ((entity->flags & TRANSLUCENT) != 0) {
        entity->albedo = 0;
    }

    CWorldEntityMgr_SyncEntityAssetAndStateChanges(entity, K22_ENTITY_SYNC_FULL_MODE);
    bsp_link_flags = (u32 *)CWorldEntityMgr_LinkEntityToBsp(entity);

    if ((g_render_freeze_flag & K22_RENDER_FREEZE_SNAPSHOT_FLAG) != 0) {
        memcpy(ext->snapshot_c_body, &entity->type, sizeof(ext->snapshot_c_body));
        ext->snapshot_c_material = entity->material;
        ext->snapshot_c_intern1[0] = entity->intern1[0];
        ext->snapshot_c_intern1[1] = entity->intern1[1];
        ext->snapshot_c_intern1[2] = entity->intern1[2];
        ext->snapshot_c_flags2 = entity->flags2;
        ext->snapshot_c_attachname = entity->attachname;
    }

    for (skill_idx = 0; skill_idx < K22_ENTITY_SKILL_INIT_COUNT; skill_idx += 1) {
        entity->skill[skill_idx] = (var)(wmb_ent->skills[skill_idx] * ACKNEX_FIXED_SCALE_F);
    }

    if (wmb_ent->path_idx > 0) {
        const K22WmbWorldHeader *bsp = (const K22WmbWorldHeader *)(uintptr_t)g_bsp_state_14;
        const K22WmbPath *path_base = bsp->paths;
        const K22WmbPath *path_cursor = path_base;
        s32 step_count;

        if (wmb_ent->path_idx > bsp->num_paths) {
            wmb_ent->path_idx = bsp->num_paths;
        }
        for (step_count = wmb_ent->path_idx - 1; step_count > 0; step_count -= 1) {
            const u8 *cursor_bytes = (const u8 *)path_cursor;
            cursor_bytes += sizeof(K22WmbPath) +
                (size_t)path_cursor->num_points * sizeof(K22WmbPathPoint) +
                (size_t)path_cursor->num_points * sizeof(K22WmbPathNode) +
                (size_t)path_cursor->num_edges * sizeof(K22WmbPathEdge);
            path_cursor = (const K22WmbPath *)cursor_bytes;
        }
        ext->path_offset = (s32)((const u8 *)path_cursor - (const u8 *)path_base) + 1;
    }

    local_fn_var = (const var *)(uintptr_t)g_ack_dplay_localfunction;
    if ((g_ren_state_86 & K22_ENGINE_FLAG_ACTION_LOCAL) == 0U || wmb_ent->action[0] == '\0') {
        bsp_link_flags[0xF8 / 4] |= K22_ENTITY_INTERNAL_STATIC_FLAG;
    } else {
        entity->emask |= DYNAMIC;
        if (g_render_freeze_flag != K22_RENDER_FREEZE_SERVER_MODE || *local_fn_var != 0) {
            char action_name[K22_WMB_COPY_ACTION_MAX_LEN];
            void *script_fn;

            CAssetLoader_CopyStringBounded(
                action_name,
                wmb_ent->action,
                K22_WMB_COPY_ACTION_MAX_LEN);
            script_fn = CScriptCompiler_FindScriptFunctionByName(action_name);
            if (script_fn == NULL) {
                Acknex_ErrorDispatch_Error(K22_ERR_ACTION_NOT_FOUND, action_name, 0);
            }
            CCScriptVM_WaitTicksWithContext(script_fn, entity, NULL);
        }
    }

    if (ext->asset != NULL &&
        (void *)ext->asset != (void *)&g_ent_state_40 &&
        (entity->flags2 & SKY) == 0 &&
        (entity->eflags & K22_EFLAG_NO_RENDER) == 0) {
        CPhysicsOde_RegisterEntityCollider(entity);
    }

    return entity;
}

/* Removes all active media/sound stream nodes until the list is empty. */
void CWorldEntityMgr_Thunk_RemoveEntity(void)
{
    while (g_ent_state_25 != 0U) {
        CWorldEntityMgr_RemoveEntity((K22MediaStreamNode *)(uintptr_t)g_ent_state_25);
    }
}

/* Destroys all active world entities, clears dynamic lights, frees level sounds, and releases media. */
void CWorldEntityMgr_UnloadAllEntities(void)
{
    AcknexTypesENTITY *entity = g_pEntityListHead;

    if (g_audio_devices_active != 0) {
        const K22WmbWorldHeader *bsp;
        s32 sound_idx;

        while (entity != NULL) {
            CCScriptVM_DestroyEntity(entity, 1);
            entity = (AcknexTypesENTITY *)entity->link.next;
        }
        CRenderEngine_ClearAllDynamicLights();
        bsp = (const K22WmbWorldHeader *)(uintptr_t)g_bsp_state_14;
        for (sound_idx = 0; sound_idx < bsp->num_sounds; sound_idx += 1) {
            CWorldEntityMgr_RemoveEntity((K22MediaStreamNode *)bsp->sounds[sound_idx].sound);
        }
        CWorldEntityMgr_ReleaseLevelMediaInterface();
    }
    g_audio_devices_active = 0;
}

/* Allocates stencil shadow scratch memory and creates the fullscreen quad D3D9 vertex buffer. */
void CWorldEntityMgr_CreateQuadVertexBuffer(void *d3d_device_ptr)
{
    K22EntityD3dDevice9 *d3d_device = (K22EntityD3dDevice9 *)d3d_device_ptr;

    if (g_bsp_state_2 != 0U &&
        (g_bsp_state_3 & K22_BSP_STENCIL_SHADOW_FLAG) != 0U &&
        g_ren_state_618 == 0U) {
        g_ren_state_618 = (u32)(uintptr_t)Acknex_EngineAllocAligned(K22_QUAD_VB_ALLOC_BYTES);
        d3d_device->lpVtbl->CreateVertexBuffer(
            d3d_device,
            K22_QUAD_VB_BYTE_SIZE,
            K22_D3DUSAGE_WRITEONLY,
            K22_QUAD_VB_FVF,
            K22_D3DPOOL_MANAGED,
            (void **)&g_ent_state_102,
            NULL);
    }
}

/* Uploads all allocated 256x256 16-bit lightmap atlas pages to D3D9 managed textures. */
void CWorldEntityMgr_UploadLightmapTextures(void)
{
    s32 page_count = (s32)g_ent_state_107;
    void **tex_slots = (void **)&g_ent_state_111;
    const u8 **page_pixels = (const u8 **)&g_ent_state_110;
    u8 *uploaded_flag = (u8 *)&g_ent_state_106;
    s32 page_idx;

    for (page_idx = 0; page_idx <= page_count; page_idx += 1) {
        CRenderEngine_AllocManagedTextureAndTrackBytes(
            &tex_slots[page_idx],
            page_pixels[page_idx],
            K22_WMB_LMAP_ATLAS_DIM,
            K22_WMB_LMAP_ATLAS_DIM,
            16,
            0,
            K22_WMB_LMAP_UPLOAD_FLAGS);
    }
    *uploaded_flag = 1U;
}

/* Entity handle registry, spatial grid reset, BSP list unlinking, and fixed-stride record helpers. */

#include "entity/entity_state_core.h"
#include <string.h>

void CWorldEntityMgr_RegisterObjectHandle(void *handle_table, void *object, u32 handle_id)
{
    u32 *obj_header = (u32 *)object;
    void **table = (void **)handle_table;

    *obj_header = handle_id;
    table[handle_id & K22_OBJ_HANDLE_INDEX_MASK] = object;
}

void CWorldEntityMgr_ResetEntityLookupTable(void)
{
    u8 *lookup_table = (u8 *)(void *)&g_bsp_state_42;

    memset(lookup_table, K22_ENTITY_LOOKUP_FILL_BYTE, K22_ENTITY_LOOKUP_TABLE_BYTES);
}

void CWorldEntityMgr_MultiplyVec3ComponentWise(const K22Vec3f *vec_a, const K22Vec3f *vec_b, K22Vec3f *out_vec)
{
    out_vec->x = vec_a->x * vec_b->x;
    out_vec->y = vec_a->y * vec_b->y;
    out_vec->z = vec_a->z * vec_b->z;
}

void K22_THISCALL CWorldEntityMgr_UpdateMeshGeometryBinding(K22MeshBindingObj *self, u32 unused_arg)
{
    K22SpatialEntity *owner;

    (void)unused_arg;
    self->vptr->prepare_binding(self);
    owner = self->vptr->get_owner_entity(self);
    self->level_data = owner->asset->data;
    self->binding_state = 0U;
}

void *CWorldEntityMgr_ValidateElementAddress(void *pool, const void *addr)
{
    const K22PoolHeader *header = (const K22PoolHeader *)pool;
    s32 stride = header->stride;
    s32 index = (s32)((const u8 *)addr - header->base) / stride;

    if (index < 0 || index >= header->capacity) {
        return NULL;
    }
    return header->base + (index * stride);
}

void CWorldEntityMgr_ExtractFileNameFromPath(const char *path)
{
    const char *cursor = path;
    char cur_char = *cursor;

    g_ent_state_114 = (u32)(uintptr_t)cursor;
    while (cur_char != '\0') {
        if (cur_char == '/' || cur_char == '\\') {
            g_ent_state_114 = (u32)(uintptr_t)(cursor + 1);
        }
        ++cursor;
        cur_char = *cursor;
    }
}

void CWorldEntityMgr_ClearSpatialGrid(void)
{
    u8 *grid_cells = (u8 *)(void *)&g_ent_state_112;
    u8 *grid_buckets = (u8 *)(void *)&g_ent_state_111;
    u8 *grid_dirty_flag = (u8 *)(void *)&g_ent_state_106;

    memset(grid_cells, 0, K22_SPATIAL_GRID_CELLS_BYTES);
    memset(grid_buckets, 0, K22_SPATIAL_GRID_BUCKETS_BYTES);
    g_ent_state_107 = K22_SPATIAL_GRID_INVALID_INDEX;
    *grid_dirty_flag = 0U;
}

void CWorldEntityMgr_CopyVertexRecords44(void *dst, u32 count, const void *src)
{
    K22Record44 *dst_rec = (K22Record44 *)dst;
    const K22Record44 *src_rec = (const K22Record44 *)src;
    u32 remaining = count;

    while (remaining != 0U) {
        if (dst_rec != NULL) {
            memcpy(dst_rec, src_rec, sizeof(K22Record44));
        }
        ++dst_rec;
        --remaining;
    }
}

AcknexTypesENTITY *CWorldEntityMgr_FindEntityById(s32 entity_id)
{
    u32 target_id;
    AcknexTypesENTITY *entity;

    if (entity_id < 1) {
        return NULL;
    }
    target_id = (u32)entity_id & K22_OBJ_HANDLE_INDEX_MASK;
    for (entity = (AcknexTypesENTITY *)(uintptr_t)g_ent_state_8;
         entity != NULL;
         entity = (AcknexTypesENTITY *)entity->link.next) {
        if (((u32)entity->link.index & K22_OBJ_HANDLE_INDEX_MASK) == target_id) {
            return entity;
        }
    }
    return NULL;
}

AcknexTypesENTITY *CWorldEntityMgr_FindNodeDataById(s32 node_id)
{
    u32 target_id;
    K22EntityNode *node;

    if (node_id < 1) {
        return NULL;
    }
    target_id = (u32)node_id & K22_OBJ_HANDLE_INDEX_MASK;
    for (node = (K22EntityNode *)(uintptr_t)g_ent_state_21;
         node != NULL;
         node = node->next) {
        if ((node->handle_id & K22_OBJ_HANDLE_INDEX_MASK) == target_id) {
            return &node->entity.base;
        }
    }
    return NULL;
}

void *CWorldEntityMgr_FindActiveEntryById(s32 target_id)
{
    K22ActiveEntry44 *entries = (K22ActiveEntry44 *)(uintptr_t)g_ent_state_58;
    s32 entry_count = (s32)g_ent_state_59;
    s32 idx;

    for (idx = 0; idx < entry_count; ++idx) {
        if ((entries[idx].flags & K22_ACTIVE_ENTRY_FLAG_VALID) != 0U &&
            entries[idx].entry_id == target_id) {
            return &entries[idx];
        }
    }
    return NULL;
}

void CWorldEntityMgr_CopyMatrix3x3(const K22Mat3x3 *src, K22Mat3x3 *dst)
{
    *dst = *src;
}

void CWorldEntityMgr_Vec3Subtract(K22Vec3f *out_vec, const K22Vec3f *vec_a, const K22Vec3f *vec_b)
{
    f32 delta_x = vec_a->x - vec_b->x;
    f32 delta_y = vec_a->y - vec_b->y;
    f32 delta_z = vec_a->z - vec_b->z;

    out_vec->x = delta_x;
    out_vec->y = delta_y;
    out_vec->z = delta_z;
}

u32 CWorldEntityMgr_ValidateRingBufferBounds(K22RingBuffer *ring, s32 byte_count)
{
    s32 read_pos = ring->read_pos;
    s32 write_pos = ring->write_pos;

    if (write_pos <= read_pos) {
        if (read_pos < write_pos + byte_count) {
            ring->status_flags |= K22_RINGBUF_FLAG_OVERFLOW;
            return 1U;
        }
        if (write_pos < read_pos) {
            return 0U;
        }
    }
    if (write_pos + byte_count <= ring->capacity + read_pos) {
        return 0U;
    }
    ring->status_flags |= K22_RINGBUF_FLAG_OVERFLOW;
    return 1U;
}

void CWorldEntityMgr_UnlinkEntityNode(AcknexTypesENTITY *entity)
{
    K22SpatialEntity *spatial_ent = (K22SpatialEntity *)entity;

    if (spatial_ent->bsp_link.next != NULL) {
        *spatial_ent->bsp_link.prev_ptr = spatial_ent->bsp_link.next;
        spatial_ent->bsp_link.next->prev_ptr = spatial_ent->bsp_link.prev_ptr;
        spatial_ent->bsp_link.prev_ptr = NULL;
        spatial_ent->bsp_link.next = NULL;
    }
}

void CWorldEntityMgr_CopyElements24(void *dst, u32 count, const void *src)
{
    K22Record24 *dst_rec = (K22Record24 *)dst;
    const K22Record24 *src_rec = (const K22Record24 *)src;
    u32 remaining = count;

    while (remaining != 0U) {
        if (dst_rec != NULL) {
            *dst_rec = *src_rec;
        }
        ++dst_rec;
        --remaining;
    }
}

void K22_THISCALL CWorldEntityMgr_EraseRange44(
    K22Vector44 *vec,
    K22Record44 **out_iter,
    K22Record44 *first,
    K22Record44 *last)
{
    if (first != last) {
        K22Record44 *src = last;
        K22Record44 *dst = first;
        K22Record44 *end = vec->last;

        while (src != end) {
            *dst++ = *src++;
        }
        vec->last = dst;
    }
    *out_iter = first;
}

void K22_THISCALL CWorldEntityMgr_EraseRange64(
    K22Vector64 *vec,
    K22Record64 **out_iter,
    K22Record64 *first,
    K22Record64 *last)
{
    if (first != last) {
        K22Record64 *src = last;
        K22Record64 *dst = first;
        K22Record64 *end = vec->last;

        while (src != end) {
            *dst++ = *src++;
        }
        vec->last = dst;
    }
    *out_iter = first;
}

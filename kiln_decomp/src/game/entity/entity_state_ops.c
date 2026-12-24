/* Entity state helpers: broadcast circular buffer, D3D light slot release, frustum culling, and 64-byte record algorithms. */

#include "entity/entity_state_ops.h"
#include <string.h>

static void write_f32_state_bits(u32 *target_slot, f32 value)
{
    memcpy(target_slot, &value, sizeof(value));
}

static f32 read_f32_state_bits(u32 state_bits)
{
    f32 value = 0.0f;

    memcpy(&value, &state_bits, sizeof(value));
    return value;
}

static void copy_record64_fields(EntityStateOpsK22Record64 *dst, const EntityStateOpsK22Record64 *src)
{
    dst->dw_00 = src->dw_00;
    dst->dw_04 = src->dw_04;
    dst->dw_08 = src->dw_08;
    dst->is_passable_check = src->is_passable_check;
    dst->dw_10 = src->dw_10;
    dst->dw_14 = src->dw_14;
    dst->dw_18 = src->dw_18;
    dst->dw_1c = src->dw_1c;
    dst->dw_20 = src->dw_20;
    dst->dw_24 = src->dw_24;
    dst->dw_28 = src->dw_28;
    dst->dw_2c = src->dw_2c;
    dst->dw_30 = src->dw_30;
    dst->dw_34 = src->dw_34;
    dst->dw_38 = src->dw_38;
    dst->dw_3c = src->dw_3c;
}

void CWorldEntityMgr_AppendBroadcastBuffer(const u8 *data, s32 length)
{
    u8 *ring_buf = (u8 *)(uintptr_t)g_ent_state_61;
    s32 remaining = length;

    while (remaining > 0) {
        ring_buf[g_ent_state_63] = *data;
        g_ent_state_63 += 1U;
        if (g_ent_state_63 == g_ent_state_64) {
            g_ent_state_66 |= K22_BROADCAST_WRAP_FLAG;
        }
        if ((s32)g_ent_state_62 <= (s32)g_ent_state_63) {
            g_ent_state_63 = 0U;
        }
        data += 1;
        remaining -= 1;
    }
}

u32 CWorldEntityMgr_GetEntityRenderTechnique(const K22VmEntityFull *entity)
{
    const K22EntAssetDesc *asset = entity->asset;
    u32 technique;
    u32 asset_flags;

    if (asset == NULL) {
        return 0U;
    }

    technique = (u32)((const AcknexTypesENTITY *)asset)->lightrange;
    if (technique != 0U) {
        return technique;
    }

    if (((u32)entity->base.flags & K22_TECHNIQUE_FLAG_DECAL_OR_METAL) != 0U) {
        return g_ent_state_19;
    }
    if (((u32)entity->base.flags & K22_TECHNIQUE_FLAG_UNLIT) != 0U) {
        return g_ren_state_33;
    }

    asset_flags = (u32)((const AcknexTypesENTITY *)asset)->tilt;
    if ((asset_flags & K22_TECHNIQUE_TILT_BIT7_MASK) != 0U) {
        return g_ent_state_17;
    }
    if ((asset_flags & K22_TECHNIQUE_TILT_BIT6_MASK) != 0U) {
        return g_ent_state_18;
    }
    if ((asset_flags & K22_TECHNIQUE_TILT_BIT5_MASK) != 0U) {
        return g_ent_state_16;
    }

    return 0U;
}

void CWorldEntityMgr_ReleaseEntityRenderSlot(AcknexTypesENTITY *entity)
{
    K22DynamicLightSlot *slots = (K22DynamicLightSlot *)(uintptr_t)g_ren_state_89;
    s32 slot_count = (s32)g_ren_state_21;
    s32 slot_idx;

    if (slots == NULL || slot_count <= 0) {
        return;
    }

    for (slot_idx = 0; slot_idx < slot_count; ++slot_idx) {
        if (slots[slot_idx].owner_entity == entity) {
            if (*g_ack_d3d_transform != 0) {
                K22D3dLightDevice *device = (K22D3dLightDevice *)(uintptr_t)g_ren_state_34;
                device->lpVtbl->LightEnable(device, (u32)slot_idx, 0);
            }
            memset(&slots[slot_idx], 0, (size_t)K22_D3D_LIGHT_SLOT_DWORDS * sizeof(u32));
        }
    }
}

void CWorldEntityMgr_CalcEntityCameraVector(void)
{
    const K22VmEntityFull *entity = (const K22VmEntityFull *)(uintptr_t)g_bsp_state_43;
    f32 pos_x = entity->world_pos_f.x;
    f32 pos_y = entity->world_pos_f.y;
    f32 pos_z = entity->world_pos_f.z;

    write_f32_state_bits(&g_ren_state_469, pos_x);
    write_f32_state_bits(&g_ren_state_470, pos_y);
    write_f32_state_bits(&g_ren_state_471, pos_z);
    write_f32_state_bits(&g_ren_state_475, read_f32_state_bits(g_ren_state_458) - pos_x);
    write_f32_state_bits(&g_ren_state_476, read_f32_state_bits(g_ren_state_459) - pos_y);
    write_f32_state_bits(&g_ren_state_477, read_f32_state_bits(g_ren_state_460) - pos_z);
}

EntityStateOpsK22Record64 *CWorldEntityMgr_CopyElement64(EntityStateOpsK22Record64 *dst, const EntityStateOpsK22Record64 *src)
{
    copy_record64_fields(dst, src);
    return dst;
}

void CWorldEntityMgr_HeapSiftUp(EntityStateOpsK22Record64 *heap, s32 hole_idx, s32 top_idx, EntityStateOpsK22Record64 item, K22Record64Pred pred)
{
    s32 parent_idx = (hole_idx - 1) / 2;

    while (top_idx < hole_idx && pred(&heap[parent_idx], &item) != 0U) {
        heap[hole_idx] = heap[parent_idx];
        hole_idx = parent_idx;
        parent_idx = (hole_idx - 1) / 2;
    }

    heap[hole_idx] = item;
}

void CWorldEntityMgr_CopyElements64(EntityStateOpsK22Record64 *dst, u32 count, const EntityStateOpsK22Record64 *src)
{
    u32 remaining = count;

    while (remaining != 0U) {
        if (dst != NULL) {
            copy_record64_fields(dst, src);
        }
        dst += 1;
        remaining -= 1U;
    }
}

EntityStateOpsK22Record64 *CWorldEntityMgr_CopyRange64(const EntityStateOpsK22Record64 *first, const EntityStateOpsK22Record64 *last, EntityStateOpsK22Record64 *dst)
{
    while (first != last) {
        if (dst != NULL) {
            copy_record64_fields(dst, first);
        }
        first += 1;
        dst += 1;
    }
    return dst;
}

void CWorldEntityMgr_SetViewParameters(K22View *view)
{
    g_view_eye_dir.x = (f32)view->base.pan / ACKNEX_FIXED_SCALE_F;
    g_view_eye_dir.y = (f32)view->base.tilt / ACKNEX_FIXED_SCALE_F;
    g_view_eye_dir.z = (f32)view->base.roll / ACKNEX_FIXED_SCALE_F;
    g_view_eye_pos.x = (f32)view->base.x / ACKNEX_FIXED_SCALE_F;
    g_view_eye_pos.y = (f32)view->base.y / ACKNEX_FIXED_SCALE_F;
    g_view_eye_pos.z = (f32)view->base.z / ACKNEX_FIXED_SCALE_F;

    write_f32_state_bits(&g_ren_state_555, (f32)((f64)view->base.offset_x / (f64)ACKNEX_FIXED_SCALE_F + K22_VIEW_PIXEL_OFFSET_HALF));
    write_f32_state_bits(&g_ren_state_556, (f32)((f64)view->base.offset_y / (f64)ACKNEX_FIXED_SCALE_F + K22_VIEW_PIXEL_OFFSET_HALF));
    write_f32_state_bits(&g_ren_state_554, (f32)view->base.arc / ACKNEX_FIXED_SCALE_F);
    write_f32_state_bits(&g_ren_state_552, (f32)view->base.aspect / ACKNEX_FIXED_SCALE_F);

    if (*g_ack_pos_resolution < 1) {
        g_view_eye_pos.x += K22_VIEW_SUBPIXEL_BIAS_F;
        g_view_eye_pos.y += K22_VIEW_SUBPIXEL_BIAS_F;
        g_view_eye_pos.z += K22_VIEW_SUBPIXEL_BIAS_F;
    }
}

u32 CWorldEntityMgr_CullEntityFrustum(void)
{
    const K22VmEntityFull *entity = (const K22VmEntityFull *)(uintptr_t)g_bsp_state_43;
    const K22FrustumPlane *planes = (const K22FrustumPlane *)(const void *)&g_ren_state_405;
    const s32 *const *corner_tables = (const s32 *const *)(const void *)&g_ren_state_465;
    f32 bounds[6];
    u32 clip_mask = 0U;
    s32 plane_idx;

    bounds[0] = entity->cull_bmin_f.x + entity->world_pos_f.x;
    bounds[1] = entity->cull_bmin_f.y + entity->world_pos_f.y;
    bounds[2] = entity->cull_bmin_f.z + entity->world_pos_f.z;
    bounds[3] = entity->cull_bmax_f.x + entity->world_pos_f.x;
    bounds[4] = entity->cull_bmax_f.y + entity->world_pos_f.y;
    bounds[5] = entity->cull_bmax_f.z + entity->world_pos_f.z;

    for (plane_idx = 0; plane_idx < K22_FRUSTUM_PLANE_COUNT; ++plane_idx) {
        const s32 *corners = corner_tables[plane_idx];
        const K22FrustumPlane *plane = &planes[plane_idx];
        f32 dist_p = (bounds[corners[0]] * plane->normal.x +
                      bounds[corners[1]] * plane->normal.y +
                      bounds[corners[2]] * plane->normal.z) - plane->dist;
        f32 dist_n;

        if (dist_p <= 0.0f) {
            return K22_FRUSTUM_OUTSIDE_ALL;
        }

        dist_n = (bounds[corners[3]] * plane->normal.x +
                  bounds[corners[4]] * plane->normal.y +
                  bounds[corners[5]] * plane->normal.z) - plane->dist;
        if (dist_n <= 0.0f) {
            clip_mask |= 1U << ((u32)plane_idx & K22_BIT_SHIFT_MASK);
        }
    }

    return clip_mask;
}

void CWorldEntityMgr_RotateRange64(EntityStateOpsK22Record64 *first, EntityStateOpsK22Record64 *mid, EntityStateOpsK22Record64 *last)
{
    ptrdiff_t total = last - first;
    ptrdiff_t shift = mid - first;
    ptrdiff_t cycle_count = total;
    ptrdiff_t remainder = shift;
    EntityStateOpsK22Record64 *start_elem;

    while (remainder != 0) {
        ptrdiff_t next_rem = cycle_count % remainder;
        cycle_count = remainder;
        remainder = next_rem;
    }

    if (cycle_count >= total || cycle_count <= 0) {
        return;
    }

    start_elem = first + cycle_count;
    while (cycle_count != 0) {
        EntityStateOpsK22Record64 held_record = *start_elem;
        EntityStateOpsK22Record64 *hole = start_elem;
        EntityStateOpsK22Record64 *next = (start_elem + shift == last) ? first : (start_elem + shift);

        while (next != hole) {
            ptrdiff_t tail_dist;

            *hole = *next;
            hole = next;
            tail_dist = last - hole;
            next = (shift < tail_dist) ? (hole + shift) : (first + (shift - tail_dist));
            if (next == start_elem) {
                break;
            }
        }

        *hole = held_record;
        start_elem -= 1;
        cycle_count -= 1;
    }
}

void CWorldEntityMgr_ForwardToPhysicsMgr(K22Vec3f *vec)
{
    const K22Mat3x3 *matrix = (const K22Mat3x3 *)(const void *)&g_ren_state_404;

    CMath_TransformVectorByMatrix3x3(vec, matrix, vec);
}

void CWorldEntityMgr_MarkEntryDirtyById(u32 entry_id)
{
    EntityStateOpsK22ActiveEntry44 *entry = CWorldEntityMgr_FindActiveEntryById(entry_id);

    if (entry != NULL) {
        entry->flags |= K22_ACTIVE_ENTRY_DIRTY_FLAG;
    }
}

void *CWorldEntityMgr_AppendVertexData24(void *dst, u32 count, const void *src)
{
    u8 *dst_bytes = (u8 *)dst;

    CWorldEntityMgr_CopyElements24(dst, count, src);
    return dst_bytes + count * 0x18U;
}

void *CWorldEntityMgr_AppendVertexData44(void *dst, u32 count, const void *src)
{
    u8 *dst_bytes = (u8 *)dst;

    CWorldEntityMgr_CopyVertexRecords44(dst, count, src);
    return dst_bytes + count * 0x2CU;
}

EntityStateOpsK22Record64 *CWorldEntityMgr_Thunk_CopyElements64(EntityStateOpsK22Record64 *dst, u32 count, const EntityStateOpsK22Record64 *src)
{
    CWorldEntityMgr_CopyElements64(dst, count, src);
    return dst + count;
}

void CWorldEntityMgr_TriggerEntityBatchUpdate(const AcknexTypesENTITY *entity)
{
    u32 raw_index = (u32)entity->link.index & K22_ENTITY_ID_INDEX_MASK;

    if (((u32)entity->eflags & K22_EFLAG_LOCAL_ID) == 0U) {
        CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, (s32)raw_index);
    } else {
        CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, -1 - (s32)raw_index);
    }
}

void CWorldEntityMgr_ReleaseLevelMediaInterface(void)
{
    if (g_ren_state_618 != 0U) {
        Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_618);
        g_ren_state_618 = 0U;
        if (g_ent_state_102 != 0U) {
            K22ComUnknown *media_iface = (K22ComUnknown *)(uintptr_t)g_ent_state_102;
            media_iface->lpVtbl->Release(media_iface);
            g_ent_state_102 = 0U;
        }
    }
}

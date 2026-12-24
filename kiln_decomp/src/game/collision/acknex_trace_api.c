/* Sphere-tree child node linking, networked entity removal, and script trace entry point. */

#include "collision/acknex_trace_api.h"
#include <math.h>

void K22_THISCALL AcknexApi_SphereTreeAddChildNode(K22SphereTreeNode *parent, K22SphereTreeNode *child)
{
    K22SphereTreeNode *first_child = parent->children;
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;
    f32 dist_sq;

    parent->children = child;
    child->next_sibling = first_child;
    child->prev_sibling = NULL;
    child->parent = parent;
    if (first_child != NULL) {
        first_child->prev_sibling = child;
    }
    parent->child_count += 1;

    delta_x = parent->center.x - child->center.x;
    delta_y = parent->center.y - child->center.y;
    delta_z = parent->center.z - child->center.z;
    dist_sq = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;
    (void)sqrt((f64)dist_sq);
}

void AcknexApi_Remove(AcknexTypesENTITY *entity)
{
    u32 handle_tag;

    if (entity == NULL) {
        return;
    }

    handle_tag = (u32)entity->link.index & K22_TRACE_ENT_HANDLE_TAG_MASK;
    if ((g_render_freeze_flag & CONNECT_SERVER) != 0 && handle_tag == K22_TRACE_ENT_HANDLE_LOCAL_TAG) {
        CWorldEntityMgr_CheckFlushClientBuffer(0U, SEND_UNRELIABLE);
        CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_TRACE_NET_PKT_REMOVE);
        CWorldEntityMgr_WriteNetBufferInt16(
            &g_world_entity_mgr,
            (s32)((u32)entity->link.index & K22_TRACE_ENT_HANDLE_IDX_MASK));
    } else if (g_render_freeze_flag == CONNECT_CLIENT && handle_tag == K22_TRACE_ENT_HANDLE_LOCAL_TAG) {
        CWorldEntityMgr_CheckFlushBroadcastBuffer(SEND_UNRELIABLE);
        CWorldEntityMgr_WriteNetBufferByte((CWorldEntityMgr *)(void *)&g_ent_state_61, K22_TRACE_NET_PKT_REMOVE);
        CWorldEntityMgr_WriteNetBufferInt16(
            (CWorldEntityMgr *)(void *)&g_ent_state_61,
            (s32)((u32)entity->link.index & K22_TRACE_ENT_HANDLE_IDX_MASK));
    }

    CCScriptVM_DestroyEntity(entity, 0);
}

var AcknexApi_Trace(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos)
{
    g_bsp_state_52 = (u32)(*g_ack_trace_mode >> ACK_FIXED_SHIFT);
    return Acknex_TraceImpl(from_pos, to_pos);
}

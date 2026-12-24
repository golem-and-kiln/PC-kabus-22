#ifndef K22_COLLISION_ACKNEX_TRACE_API_H
#define K22_COLLISION_ACKNEX_TRACE_API_H

/* =========================================================================
 * Acknex Trace API, Entity Removal Dispatch & Sphere Tree Child Linking
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#define K22_FASTCALL __fastcall
#else
#define K22_THISCALL
#define K22_FASTCALL
#endif

#define K22_TRACE_ENT_HANDLE_TAG_MASK   0xFFF00000U
#define K22_TRACE_ENT_HANDLE_IDX_MASK   0x000FFFFFU
#define K22_TRACE_ENT_HANDLE_LOCAL_TAG  0x05000000U
#define K22_TRACE_NET_PKT_REMOVE        4

#pragma pack(push, 4)

typedef struct K22SphereTreeNode {
    K22Vec3f                  center;
    f32                       radius;
    f32                       radius_sq;
    struct K22SphereTreeNode *pool_next;
    struct K22SphereTreeNode *pool_prev;
    struct K22SphereTreeNode *parent;
    struct K22SphereTreeNode *children;
    struct K22SphereTreeNode *next_sibling;
    struct K22SphereTreeNode *prev_sibling;
    void                     *user_data;
    void                     *fifo_slot;
    u32                       flags;
    s32                       child_count;
    f32                       binding_dist;
    void                     *tree;
    void                     *link_slot;
} K22SphereTreeNode;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, parent) == 0x1C, "K22SphereTreeNode.parent mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, children) == 0x20, "K22SphereTreeNode.children mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, next_sibling) == 0x24, "K22SphereTreeNode.next_sibling mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, prev_sibling) == 0x28, "K22SphereTreeNode.prev_sibling mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, child_count) == 0x38, "K22SphereTreeNode.child_count mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SphereTreeNode) == 0x48, "K22SphereTreeNode must be 0x48 bytes");

/* Cross-module globals & prototypes present in config/symbol_addrs.txt */
extern s32 g_render_freeze_flag;

void CWorldEntityMgr_CheckFlushClientBuffer(u32 dpnid, u32 send_flags);
void CWorldEntityMgr_CheckFlushBroadcastBuffer(u32 flags);
void CWorldEntityMgr_WriteNetBufferByte(CWorldEntityMgr *mgr, s32 value);
void CWorldEntityMgr_WriteNetBufferInt16(CWorldEntityMgr *mgr, s32 value);
void CCScriptVM_DestroyEntity(AcknexTypesENTITY *entity, s32 skip_unlink);
var  Acknex_TraceImpl(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos);

/* Module functions (3) */
void K22_THISCALL AcknexApi_SphereTreeAddChildNode(K22SphereTreeNode *parent, K22SphereTreeNode *child);
void              AcknexApi_Remove(AcknexTypesENTITY *entity);
var               AcknexApi_Trace(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos);

#endif /* K22_COLLISION_ACKNEX_TRACE_API_H */

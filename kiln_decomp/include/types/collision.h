#ifndef K22_TYPES_COLLISION_H
#define K22_TYPES_COLLISION_H

/* =========================================================================
 * BSP Spatial Tree, Trace Query & Physics/Asset Singleton Types
 * ========================================================================= */

#include "types/math.h"
#include "types/win32_d3d.h"

#pragma pack(push, 1)

/* CBspCollisionTree Singleton (VA 0x006D06F8) */
typedef struct CBspCollisionTree {
    void *nodes;
    void *planes;
    u8    pad_0x0008[0x4];
    s32   num_nodes_minus_one;
    u8    pad_0x0010[0x18];
    s32   hull_index;
} CBspCollisionTree;

/* CPhysicsAndAssetMgr Singleton (VA 0x0072954C) */
typedef struct CPhysicsAndAssetMgr {
    u8        pad_0x0000[0x31C];
    void     *trace_hit_points_first;
    void     *trace_hit_points_last;
    void     *trace_hit_points_end;
    u8        pad_0x0328[0x4C];
    void     *colliders_first;
    void     *colliders_last;
    void     *colliders_end;
    u8        pad_0x0380[0x20];
    u32       sweep_collider_state;
    u8        pad_0x03A4[0xC];
    u32       trace_mesh_cache;
    u8        pad_0x03B4[0x58];
    void     *rigid_bodies_first;
    void     *rigid_bodies_last;
    void     *rigid_bodies_end;
    u8        pad_0x0418[0x4];
    void     *contact_clusters_first;
    void     *contact_clusters_last;
    void     *contact_clusters_end;
} CPhysicsAndAssetMgr;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(CBspCollisionTree, num_nodes_minus_one) == 0xC, "CBspCollisionTree.num_nodes_minus_one mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CBspCollisionTree, hull_index) == 0x28, "CBspCollisionTree.hull_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CPhysicsAndAssetMgr, trace_hit_points_first) == 0x31C, "CPhysicsAndAssetMgr.trace_hit_points_first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CPhysicsAndAssetMgr, colliders_first) == 0x374, "CPhysicsAndAssetMgr.colliders_first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CPhysicsAndAssetMgr, sweep_collider_state) == 0x3A0, "CPhysicsAndAssetMgr.sweep_collider_state mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CPhysicsAndAssetMgr, trace_mesh_cache) == 0x3B0, "CPhysicsAndAssetMgr.trace_mesh_cache mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CPhysicsAndAssetMgr, rigid_bodies_first) == 0x40C, "CPhysicsAndAssetMgr.rigid_bodies_first mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CPhysicsAndAssetMgr, contact_clusters_first) == 0x41C, "CPhysicsAndAssetMgr.contact_clusters_first mismatch");

#endif /* K22_TYPES_COLLISION_H */

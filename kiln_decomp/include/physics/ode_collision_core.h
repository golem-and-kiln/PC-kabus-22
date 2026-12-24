#ifndef K22_PHYSICS_ODE_COLLISION_CORE_H
#define K22_PHYSICS_ODE_COLLISION_CORE_H

/* =========================================================================
 * ODE Collision Broadphase Sphere-Tree Pool, Collider Lookup & Geom Core
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#define K22_COM_CALL __stdcall
#else
#define K22_THISCALL
#define K22_COM_CALL
#endif

#define K22_COLLIDER_SERIALIZE_FIXED_BYTES    21
#define K22_SPHERE_NODE_FLAG_INTERNAL         0x01U
#define K22_SPHERE_NODE_FLAG_PRIMARY          0x02U
#define K22_SPHERE_NODE_FLAG_LEAF_LINK        0x04U
#define K22_SPHERE_NODE_FLAG_ROOT_LOCK        0x08U
#define K22_SPHERE_NODE_FLAG_IN_UPDATE_FIFO   0x10U
#define K22_SPHERE_NODE_FLAG_IN_LINK_FIFO     0x20U
#define K22_SPHERE_NODE_PRIMARY_ROOT_FLAGS    (K22_SPHERE_NODE_FLAG_INTERNAL | K22_SPHERE_NODE_FLAG_PRIMARY | K22_SPHERE_NODE_FLAG_ROOT_LOCK)
#define K22_SPHERE_NODE_SECONDARY_ROOT_FLAGS  (K22_SPHERE_NODE_FLAG_INTERNAL | K22_SPHERE_NODE_FLAG_LEAF_LINK | K22_SPHERE_NODE_FLAG_ROOT_LOCK)

#pragma pack(push, 4)

typedef struct OdeCollisionCoreK22SphereTreeNode K22SphereTreeNode;
typedef struct K22SphereTreePool K22SphereTreePool;
typedef struct K22SphereTreeFifo K22SphereTreeFifo;
typedef struct K22SphereTreeBroadphase K22SphereTreeBroadphase;
typedef struct K22SphereTreeBroadphaseVtbl K22SphereTreeBroadphaseVtbl;
typedef struct K22OdeCollisionGeom K22OdeCollisionGeom;
typedef struct K22OdeCollisionGeomVtbl K22OdeCollisionGeomVtbl;
typedef struct K22OdeCollisionBody K22OdeCollisionBody;
typedef struct K22OdeCollisionBodyVtbl K22OdeCollisionBodyVtbl;
typedef struct K22OdeCollider K22OdeCollider;

struct OdeCollisionCoreK22SphereTreeNode {
    K22Vec3f           center;
    f32                radius;
    f32                radius_sq;
    K22SphereTreeNode *pool_next;
    K22SphereTreeNode *pool_prev;
    K22SphereTreeNode *parent;
    K22SphereTreeNode *children;
    K22SphereTreeNode *next_sibling;
    K22SphereTreeNode *prev_sibling;
    K22SphereTreeNode **fifo_slot;
    K22SphereTreeNode **link_slot;
    u32                flags;
    s32                child_count;
    f32                binding_dist;
    void              *user_data;
    void              *tree;
};

struct K22SphereTreePool {
    s32                capacity;
    K22SphereTreeNode *cursor_node;
    K22SphereTreeNode *nodes;
    K22SphereTreeNode *used_head;
    K22SphereTreeNode *free_head;
    s32                used_count;
    s32                free_count;
};

struct K22SphereTreeFifo {
    s32                 count;
    s32                 write_idx;
    s32                 read_idx;
    s32                 capacity;
    K22SphereTreeNode **entries;
};

struct K22SphereTreeBroadphaseVtbl {
    void (K22_THISCALL *on_query_hit)(
        K22SphereTreeBroadphase *self,
        const K22Vec3f *query_center,
        f32 query_radius,
        K22SphereTreeNode *hit_node,
        s32 check_bounds);
};

struct K22SphereTreeBroadphase {
    const K22SphereTreeBroadphaseVtbl *lpVtbl;
    K22SphereTreeNode                 *root_primary;
    K22SphereTreeNode                 *root_secondary;
    void                              *query_callback_ctx;
    K22SphereTreePool                  pool;
    K22SphereTreeFifo                 *fifo_a;
    K22SphereTreeFifo                 *fifo_b;
    u32                                config_a;
    u32                                config_b;
    u32                                config_c;
};

struct K22OdeCollisionGeomVtbl {
    void     *(K22_THISCALL *scalar_dtor)(K22OdeCollisionGeom *self, u32 delete_flags);
    void     *reserved_04[3];
    void      (K22_THISCALL *sync_ode_transform)(K22OdeCollisionGeom *self, u32 sync_pos, u32 sync_rot);
    void     *reserved_14[2];
    K22Vec3f *(K22_THISCALL *get_position)(K22OdeCollisionGeom *self, K22Vec3f *out_pos);
    void     *reserved_20[3];
    void     *(K22_THISCALL *get_ode_geom)(K22OdeCollisionGeom *self);
    void     *reserved_30[2];
    f32       (K22_THISCALL *get_bounding_radius)(K22OdeCollisionGeom *self);
    void     *reserved_3c[3];
    void     *(K22_THISCALL *get_ode_space)(K22OdeCollisionGeom *self);
    void     *reserved_4c[6];
    u8        (K22_THISCALL *is_terrain_grid)(K22OdeCollisionGeom *self);
    u8        (K22_THISCALL *has_flag_68)(K22OdeCollisionGeom *self);
    void     *reserved_6c[4];
    s32       (K22_THISCALL *get_vertex_count)(K22OdeCollisionGeom *self);
    s32       (K22_THISCALL *get_tri_count)(K22OdeCollisionGeom *self);
};

struct K22OdeCollisionGeom {
    const K22OdeCollisionGeomVtbl *lpVtbl;
    void                          *ode_geom;
    void                          *aux_geom;
    K22OdeCollider                *collider;
    u8                             pad_0x10[0x2C];
    void                          *vertices;
    void                          *indices;
    u8                             pad_0x44[0x1C];
    void                          *ode_space_or_geom;
    u8                             pad_0x64[0x10];
    void                         **cell_geoms_begin;
    void                         **cell_geoms_end;
};

struct K22OdeCollisionBodyVtbl {
    void *(K22_THISCALL *scalar_dtor)(K22OdeCollisionBody *self, u8 delete_flags);
    void *reserved_04[24];
    void  (K22_THISCALL *set_linear_vel)(K22OdeCollisionBody *self, const K22Vec3f *vel);
    void  (K22_THISCALL *set_angular_vel)(K22OdeCollisionBody *self, const K22Vec3f *ang_vel);
    void *reserved_6c[6];
    void *(K22_THISCALL *get_ode_body_84)(const K22OdeCollisionBody *self);
    void *(K22_THISCALL *get_ode_body_88)(const K22OdeCollisionBody *self);
};

struct K22OdeCollisionBody {
    const K22OdeCollisionBodyVtbl *lpVtbl;
    u32                            object_id;
    u32                            reserved_08;
    u32                            collision_group;
    f32                            linear_damping;
    f32                            angular_damping;
    f32                            max_linear_speed;
    f32                            max_angular_speed;
    f32                            restitution;
    u8                             is_active;
    u8                             pad_0x25[3];
    f32                            friction;
    u32                            flags_2c;
    u32                            entity_id;
    void                          *ode_body;
    u32                            reserved_38;
    u32                           *inertia_begin;
    u32                           *inertia_end;
    u32                           *inertia_cap;
};

struct K22OdeCollider {
    s32                  entity_handle;
    K22OdeCollisionGeom *primary_geom;
    K22OdeCollisionGeom *secondary_geom;
    u8                   use_primary;
    u8                   pad_0x0d[3];
    u32                  entity_id;
    u32                  reserved_14;
    u32                  shape_param;
    u32                  shape_type;
    K22SphereTreeNode   *broadphase_node;
    AcknexTypesENTITY              *entity;
};

typedef struct OdeCollisionCoreK22CollidableEntity {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x10];
    u32    phys_body_id;
    u32    collider_id;
} OdeCollisionCoreK22CollidableEntity;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22SphereTreeNode) == 0x48, "K22SphereTreeNode must be 0x48 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, pool_next) == 0x14, "K22SphereTreeNode.pool_next mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, fifo_slot) == 0x2C, "K22SphereTreeNode.fifo_slot mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, link_slot) == 0x30, "K22SphereTreeNode.link_slot mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, flags) == 0x34, "K22SphereTreeNode.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, binding_dist) == 0x3C, "K22SphereTreeNode.binding_dist mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeNode, tree) == 0x44, "K22SphereTreeNode.tree mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SphereTreePool) == 0x1C, "K22SphereTreePool must be 0x1C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22SphereTreeFifo) == 0x14, "K22SphereTreeFifo must be 0x14 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22SphereTreeBroadphase) == 0x40, "K22SphereTreeBroadphase must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeBroadphase, fifo_a) == 0x2C, "K22SphereTreeBroadphase.fifo_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SphereTreeBroadphase, fifo_b) == 0x30, "K22SphereTreeBroadphase.fifo_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeCollisionGeom, vertices) == 0x3C, "K22OdeCollisionGeom.vertices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeCollisionGeom, indices) == 0x40, "K22OdeCollisionGeom.indices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeCollisionGeom, ode_space_or_geom) == 0x60, "K22OdeCollisionGeom.ode_space_or_geom mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeCollisionGeom, cell_geoms_begin) == 0x74, "K22OdeCollisionGeom.cell_geoms_begin mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22OdeCollisionBody) == 0x48, "K22OdeCollisionBody must be 0x48 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeCollisionBody, entity_id) == 0x30, "K22OdeCollisionBody.entity_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeCollisionBody, ode_body) == 0x34, "K22OdeCollisionBody.ode_body mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeCollisionBody, inertia_begin) == 0x3C, "K22OdeCollisionBody.inertia_begin mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22OdeCollider) == 0x28, "K22OdeCollider must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(OdeCollisionCoreK22CollidableEntity, collider_id) == 0x26C, "K22CollidableEntity.collider_id mismatch");

/* Quarantined ODE / CRT prototypes verified in symbol_addrs.txt */
void              mw_proc_005846d0(void *ode_body);
void              mw_proc_00584ae0(const void *ode_body, f32 px, f32 py, f32 pz, K22Vec3f *out_pos);
void              mw_proc_00585060(void *ode_geom, f32 x, f32 y, f32 z);
void              mw_proc_005850a0(void *ode_geom, const void *rot_mat);
const K22Vec3f   *mw_proc_005850d0(const void *ode_geom);
const void       *mw_proc_005850e0(const void *ode_geom);
void             *mw_proc_0058b250(void);
void              mw_proc_0058b2a0(
    void *trimesh_data,
    const void *vertices,
    s32 vertex_count,
    const void *indices,
    s32 index_count);
void             *mw_proc_0058b510(
    void *ode_space,
    void *trimesh_data,
    void *callback,
    void *array_callback,
    void *ray_callback);
void             *crt_operator_new(u32 size_bytes);
void K22_COM_CALL crt_CxxThrowException_8(void *exception_obj, void *throw_info);

/* Module functions (physics/ode_collision_core, 18 functions) */
s32               CPhysicsOde_GetColliderHeaderConstant21(void);
void              CPhysicsOde_CatchReserveColliderVector(void *allocated_buf);
void K22_THISCALL CPhysicsOde_UnwindSphereTreeNodeBuffer(K22SphereTreePool *self);
void K22_THISCALL CPhysicsOde_FreeSphereTreeNodeBuffer(K22SphereTreePool *self, s32 node_count);
s32               CPhysicsOde_GetActiveColliderCount(void);
void *K22_THISCALL CPhysicsOde_GetCollisionShapeTransformValue(K22OdeCollisionGeom *self);
void K22_THISCALL CPhysicsOde_DestroySphereTreeBroadphase(K22SphereTreeBroadphase *self);
K22OdeCollider   *CPhysicsOde_FindColliderByEntityId(u32 entity_id);
void K22_THISCALL CPhysicsOde_AllocSphereTreeLeafNode(K22SphereTreePool *self);
void K22_THISCALL CPhysicsOde_DestroyCollisionMeshShape(K22OdeCollisionBody *self);
void K22_THISCALL CPhysicsOde_TransformPhysicsGeomPoint(
    K22OdeCollisionBody *self,
    K22Vec3f *out_point,
    const K22Vec3f *local_point);
void K22_THISCALL CPhysicsOde_SyncProxyColliderTransform(K22OdeCollider *self);
void K22_THISCALL CPhysicsOde_InitializeSphereTreeNode(
    K22SphereTreeNode *self,
    void *tree,
    const K22Vec3f *center,
    f32 radius,
    void *user_data);
void K22_THISCALL CPhysicsOde_ComputeSphereExpansionMetric(
    K22SphereTreeNode *self,
    const K22SphereTreeNode *parent_node);
void K22_THISCALL CPhysicsOde_PhysicsCreateTriangleMeshShape(
    K22OdeCollisionGeom *self,
    void **out_geom);
void K22_THISCALL CPhysicsOde_SerializeEntityColliderToStream(
    const K22OdeCollider *self,
    u8 **stream_cursor);
void K22_THISCALL CPhysicsOde_FreeSphereTreeNode(
    K22SphereTreePool *self,
    K22SphereTreeNode *node);
K22OdeCollider   *CPhysicsOde_UnregisterEntityCollider(const OdeCollisionCoreK22CollidableEntity *entity);

#endif /* K22_PHYSICS_ODE_COLLISION_CORE_H */

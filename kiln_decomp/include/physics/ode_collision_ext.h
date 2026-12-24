#ifndef K22_PHYSICS_ODE_COLLISION_EXT_H
#define K22_PHYSICS_ODE_COLLISION_EXT_H

/* =========================================================================
 * ODE Broadphase Sphere-Tree Maintenance, Collider Management & Pair Narrowphase
 * ========================================================================= */

#include "physics/ode_collision_ops.h"

#define K22_VEC_MAX_DWORDS                   0x3FFFFFFFU
#define K22_STD_STRING_SSO_CAP               16U
#define K22_STD_STRING_SSO_INIT              15U

#define K22_COLLIDER_ASSET_SHAPE_MASK        0xF0U
#define K22_COLLIDER_ASSET_SHAPE_BOX         0x10U
#define K22_COLLIDER_ASSET_SHAPE_AABB        0x20U
#define K22_COLLIDER_ASSET_SHAPE_SPHERE      0x40U
#define K22_COLLIDER_ASSET_SHAPE_COMPOUND    0x80U
#define K22_COLLIDER_ASSET_USE_SPHERE_BIT    0x80U
#define K22_COLLIDER_ASSET_FLAG_SHIFT        5U
#define K22_COLLIDER_ASSET_FLAG_MASK         4U
#define K22_COLLIDER_PROXY_BOX_SIZE          0x6CU
#define K22_COLLIDER_PROXY_AABB_SIZE         0x58U
#define K22_COLLIDER_PROXY_SPHERE_SIZE       0x58U
#define K22_COLLIDER_PROXY_COMPOUND_SIZE     0x84U
#define K22_COLLIDER_RECORD_SIZE             0x28U
#define K22_COLLIDER_SHAPE_AABB              3U
#define K22_COLLIDER_SHAPE_SPHERE            4U
#define K22_COLLIDER_DTOR_FREE_FLAG          1U
#define K22_SPHERE_TREE_BEST_DIST_INIT       1.0e9f
#define K22_SPHERE_TREE_CLEAR_LINK_FIFO_MASK 0xFFFFFFDFU
#define K22_COLLISION_GROUP_DEFAULT          1U
#define K22_CONTACT_MODE_DEFAULT             0x3004U
#define K22_CONTACT_MODE_NO_FRICTION         0x3000U
#define K22_CONTACT_ENTRY_BYTES              0x68U
#define K22_CONTACT_RECORD_BYTES             0x2CU
#define K22_PHYS_EVENT_ENTITY_CODE           0x0800U
#define K22_PHYS_EVENT_IMPACT_CODE           0x1400U
#define K22_PHYS_EVENT_FRICTION_CODE         0x1800U

#pragma pack(push, 4)

typedef struct K22ExtUint32Vector {
    u32  allocator_pad;
    u32 *first;
    u32 *last;
    u32 *end;
} K22ExtUint32Vector;

typedef struct K22ExtStdString {
    u32 allocator_pad;
    union {
        char  inline_buf[K22_STD_STRING_SSO_CAP];
        char *heap_ptr;
    } storage;
    u32 size;
    u32 res;
} K22ExtStdString;

typedef struct K22ExtStdLogicError {
    const void *const *vtable;
    const char        *what_ptr;
    u8                 do_free;
    u8                 pad_0x09[3];
    K22ExtStdString    message;
} K22ExtStdLogicError;

typedef struct K22ExtAssetDesc {
    u8  pad_0x00[0x20];
    u32 flags;
} K22ExtAssetDesc;

typedef struct K22ExtEntityView {
    AcknexTypesENTITY           base;
    u8               pad_0x258[0x10];
    u32              phys_body_id;
    u32              collider_id;
    u8               pad_0x270[0x218];
    K22ExtAssetDesc *asset;
} K22ExtEntityView;

typedef struct K22ExtGeomProxy K22ExtGeomProxy;

typedef struct K22ExtGeomProxyVtbl {
    void     *(K22_THISCALL *scalar_dtor)(K22ExtGeomProxy *self, u32 delete_flags);
    void      (K22_THISCALL *ensure_shape_type)(K22ExtGeomProxy *self, u32 shape_type);
    void      (K22_THISCALL *set_frame_index)(K22ExtGeomProxy *self, u32 frame_index);
    void     *reserved_0c[4];
    K22Vec3f *(K22_THISCALL *get_position)(K22ExtGeomProxy *self, K22Vec3f *out_pos);
    void     *reserved_20[6];
    f32       (K22_THISCALL *get_bounding_radius)(K22ExtGeomProxy *self);
    void     *reserved_3c[2];
    void      (K22_THISCALL *attach_to_space)(K22ExtGeomProxy *self, void *space_or_body);
    void     *(K22_THISCALL *get_ode_space)(K22ExtGeomProxy *self);
    void     *reserved_4c[4];
    u32       (K22_THISCALL *get_shape_type)(K22ExtGeomProxy *self);
    s32       (K22_THISCALL *collide_proxy)(
        K22ExtGeomProxy *self,
        K22ExtGeomProxy *other,
        void *contacts_vec);
} K22ExtGeomProxyVtbl;

struct K22ExtGeomProxy {
    const K22ExtGeomProxyVtbl *lpVtbl;
};

typedef struct K22ExtPhysicsBody K22ExtPhysicsBody;

typedef struct K22ExtPhysicsBodyVtbl {
    void     *reserved_00[8];
    f32       (K22_THISCALL *get_mass_or_density)(K22ExtPhysicsBody *self);
    void     *reserved_24;
    f32       (K22_THISCALL *get_friction)(K22ExtPhysicsBody *self);
    void     *reserved_2c[7];
    f32       (K22_THISCALL *get_restitution)(K22ExtPhysicsBody *self);
    f32       (K22_THISCALL *get_min_impact_speed)(K22ExtPhysicsBody *self);
    void     *reserved_50;
    u32       (K22_THISCALL *get_collision_group)(K22ExtPhysicsBody *self);
    K22Vec3f *(K22_THISCALL *get_linear_vel)(K22ExtPhysicsBody *self, K22Vec3f *out_vel);
    void     *reserved_5c[9];
    void      (K22_THISCALL *transform_point_to_world)(
        K22ExtPhysicsBody *self,
        K22Vec3f *out_world,
        const K22Vec3f *local_pos);
} K22ExtPhysicsBodyVtbl;

struct K22ExtPhysicsBody {
    const K22ExtPhysicsBodyVtbl *lpVtbl;
};

typedef struct K22ExtOdeBodyData K22ExtOdeBodyData;

typedef struct K22ExtOdeBodyDataVtbl {
    void *reserved_00[8];
    f32   (K22_THISCALL *get_mass_or_density)(K22ExtOdeBodyData *self);
} K22ExtOdeBodyDataVtbl;

struct K22ExtOdeBodyData {
    const K22ExtOdeBodyDataVtbl *lpVtbl;
};

typedef struct K22ExtContactRecord44 {
    K22Vec3f pos;
    u32      pad_0x0c;
    K22Vec3f normal;
    u32      pad_0x1c;
    f32      depth;
    void    *geom_a;
    void    *geom_b;
} K22ExtContactRecord44;

typedef struct K22ExtContactEntry104 {
    u32                   surface_mode;
    f32                   mu;
    f32                   mu2;
    f32                   bounce;
    f32                   bounce_vel;
    u32                   pad_0x14[6];
    K22ExtContactRecord44 contact;
    u32                   pad_0x58[4];
} K22ExtContactEntry104;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ExtUint32Vector) == 0x10, "K22ExtUint32Vector must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ExtStdString) == 0x1C, "K22ExtStdString must be 28 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ExtStdLogicError) == 0x28, "K22ExtStdLogicError must be 40 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtAssetDesc, flags) == 0x20, "K22ExtAssetDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtEntityView, collider_id) == 0x26C, "K22ExtEntityView.collider_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtEntityView, asset) == 0x488, "K22ExtEntityView.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtGeomProxyVtbl, ensure_shape_type) == 0x04, "K22ExtGeomProxyVtbl.ensure_shape_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtGeomProxyVtbl, set_frame_index) == 0x08, "K22ExtGeomProxyVtbl.set_frame_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtGeomProxyVtbl, get_ode_space) == 0x48, "K22ExtGeomProxyVtbl.get_ode_space mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtGeomProxyVtbl, get_shape_type) == 0x5C, "K22ExtGeomProxyVtbl.get_shape_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtGeomProxyVtbl, collide_proxy) == 0x60, "K22ExtGeomProxyVtbl.collide_proxy mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtPhysicsBodyVtbl, get_mass_or_density) == 0x20, "K22ExtPhysicsBodyVtbl.get_mass_or_density mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtPhysicsBodyVtbl, get_friction) == 0x28, "K22ExtPhysicsBodyVtbl.get_friction mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtPhysicsBodyVtbl, get_restitution) == 0x48, "K22ExtPhysicsBodyVtbl.get_restitution mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtPhysicsBodyVtbl, get_min_impact_speed) == 0x4C, "K22ExtPhysicsBodyVtbl.get_min_impact_speed mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtPhysicsBodyVtbl, get_collision_group) == 0x54, "K22ExtPhysicsBodyVtbl.get_collision_group mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtPhysicsBodyVtbl, get_linear_vel) == 0x58, "K22ExtPhysicsBodyVtbl.get_linear_vel mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtPhysicsBodyVtbl, transform_point_to_world) == 0x80, "K22ExtPhysicsBodyVtbl.transform_point_to_world mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ExtContactRecord44) == 0x2C, "K22ExtContactRecord44 must be 44 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ExtContactEntry104) == 0x68, "K22ExtContactEntry104 must be 104 bytes");

/* Quarantined ODE prototype verified in config/symbol_addrs.txt */
void *mw_proc_00585050(void *ode_geom);

/* Cross-module engine / CRT prototypes verified in config/symbol_addrs.txt */
void              *Acknex_ExecImpl(void *ode_geom);
u32               *CPhysicsOde_FillDwordRange(u32 *dst, u32 count, const u32 *value_ptr);
void               CPhysicsOde_FillDwordVectorRange(u32 *first, u32 *last, const u32 *value_ptr);
u32               *CCollisionBsp_UninitializedCopyDwordVectorRange(const u32 *first, const u32 *last, u32 *dst);
void               CRT_CopyDwordRangeBackward(const u32 *first, const u32 *last, u32 *dst_end);
u32               *CRT_CopyDwordRangeTail(const u32 *first, const u32 *last, u32 *dst);
K22ExtStdString   *CRT_StringAssignCharBuffer(K22ExtStdString *str, const char *src, u32 count);
K22ExtStdLogicError *CRT_ConstructExceptionWithString(K22ExtStdLogicError *self, const K22ExtStdString *msg);
K22ExtStdLogicError *CRT_ScalarDeletingDtor_StdString(K22ExtStdLogicError *exc, u8 flags);
void               CRT_FreeStdStringStorage(K22ExtStdLogicError *exc);
void *K22_THISCALL Acknex_ConstructBoxCollisionProxy(void *self, K22OdeCollider *collider);
void *K22_THISCALL CCollisionBsp_ConstructSphereCollisionProxy(void *self, K22OdeCollider *collider);
void *K22_THISCALL Acknex_InitCollisionAABBProxy(void *self, K22OdeCollider *collider);
void *K22_THISCALL Acknex_InitCompoundCollisionShapeProxy(void *self, K22OdeCollider *collider);
AcknexTypesENTITY            *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
void               CCScriptVM_TriggerEntityEventWithContext(
    EVENT event_fn,
    AcknexTypesENTITY *ent_me,
    AcknexTypesENTITY *ent_you,
    u32 event_code);
void              *CPhysicsOde_GetGlobalPhysicsWorldHandle(void);
K22OdeCollider    *K22_THISCALL CPhysicsOde_LookupRigidBodyByContextId(void *body);
void *K22_THISCALL CPhysicsOde_GetScriptTargetByVtbl2C(K22OdeCollisionGeom *geom);
void               CPhysicsOde_RegisterAndClusterPhysicsContact(const K22ExtContactEntry104 *contact);
void K22_THISCALL  CPhysicsOde_SetEntityCollisionShapeType(K22OdeCollider *self, u32 shape_type);

/* Module functions (physics/ode_collision_ext, 18 functions) */
void K22_THISCALL CPhysicsOde_BuildSphereTreeRoot(
    K22SphereTreeBroadphase *self,
    const K22Vec3f *query_center,
    f32 query_radius,
    void *callback_ctx);
K22SphereTreeNode *K22_THISCALL CPhysicsOde_AllocSphereTreeInternalNode(
    K22SphereTreeBroadphase *self,
    const K22Vec3f *center,
    f32 radius,
    void *user_data,
    u8 flags);
void K22_THISCALL CPhysicsOde_UpdateSphereTreeNodePosition(
    K22SphereTreeNode *node,
    const K22Vec3f *new_pos);
void K22_THISCALL CPhysicsOde_UpdateSphereTreeNodePositionAndRadius(
    K22SphereTreeNode *node,
    const K22Vec3f *new_pos,
    f32 new_radius);
void K22_THISCALL CPhysicsOde_ProcessPendingSphereTreeUpdates(K22SphereTreeBroadphase *self);
void K22_THISCALL CPhysicsOde_ReinsertColliderIntoSphereTree(K22OdeCollider *self);
void K22_THISCALL CPhysicsOde_CreateEntityCollisionShapeProxies(
    K22OdeCollider *self,
    K22ExtEntityView *entity,
    u32 frame_index);
void K22_THISCALL CPhysicsOde_InsertOrRelinkSphereTreeNode(
    K22SphereTreeBroadphase *self,
    K22SphereTreeNode *node,
    K22SphereTreeNode *root,
    f32 max_radius);
void              CPhysicsOde_ThrowColliderVectorLengthError(void);
void K22_THISCALL CPhysicsOde_DeserializeEntityColliderFromStream(
    K22OdeCollider *self,
    const u8 **stream_cursor);
void K22_THISCALL CPhysicsOde_RecreateEntityColliderProxies(
    K22OdeCollider *self,
    u32 frame_index);
void K22_THISCALL CPhysicsOde_ReserveColliderVector(
    K22ExtUint32Vector *self,
    u32 new_cap);
void K22_THISCALL CPhysicsOde_InsertColliderPtrVectorRange(
    K22ExtUint32Vector *self,
    u32 *pos,
    u32 count,
    const u32 *fill_val);
void K22_THISCALL CPhysicsOde_PushBackColliderVector(
    K22ExtUint32Vector *self,
    const u32 *item);
void K22_THISCALL CPhysicsOde_ResizeColliderVector(
    K22ExtUint32Vector *self,
    u32 new_size,
    u32 fill_val);
void              CPhysicsOde_RegisterEntityCollider(K22ExtEntityView *entity);
void              CPhysicsOde_CollideRigidBodyWithStaticEntity(
    K22ExtPhysicsBody *body,
    K22OdeCollider *collider);
void              CPhysicsOde_CollideRigidBodyPair(
    K22ExtPhysicsBody *body_a,
    K22ExtPhysicsBody *body_b);

#endif /* K22_PHYSICS_ODE_COLLISION_EXT_H */

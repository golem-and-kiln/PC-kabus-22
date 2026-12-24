#ifndef K22_COLLISION_BSP_COLLIDERS_EXT_H
#define K22_COLLISION_BSP_COLLIDERS_EXT_H

/* =========================================================================
 * BSP Leaf Colliders, Terrain Grid Collider & World Collision Mesh Builders
 * ========================================================================= */

#include "collision/trace_sweep_core.h"
#include "core/acknex_runtime_extra.h"

#define K22_BSP_VECTOR_MAX_COUNT_64        0x03FFFFFFU
#define K22_BSP_COLLIDER_ELEMENT_SIZE      0x40U
#define K22_BSP_SURFACE_PASSABLE_BIT       (1U << 6)
#define K22_BSP_COLLIDER_PASSABLE_MODE     1U
#define K22_BSP_COLLIDER_SOLID_MODE        0U

#define K22_TERRAIN_SPHERE_VOL_FACTOR      4.1887903f
#define K22_TERRAIN_BOX_OCTANT_SCALE       0.25f
#define K22_TERRAIN_OCTANT_COUNT           8
#define K22_TERRAIN_SHAPE_SPHERE           1
#define K22_TERRAIN_GEOM_KIND_MESH         0x10

#define K22_ODE_CONTACT_STRIDE             0x2CU
#define K22_ODE_CONTACT_MAX_CAP            0xFFFFU
#define K22_BSP_LEAF_INDEX_ONE             1
#define K22_BSP_CONTACT_POOL_CAP           100U
#define K22_BSP_CONTACT_MODE_DEFAULT       0x3004U
#define K22_BSP_CONTACT_MODE_NO_FRICTION   0x3000U
#define K22_BSP_EMASK_ENABLE_FRICTION_BIT  (1U << 6)

#pragma pack(push, 4)

typedef struct K22BspIndexVector {
    u32  reserved_00;
    u32 *first;
    u32 *last;
    u32 *end;
} K22BspIndexVector;

typedef struct BspCollidersExtK22BspLeafCollider {
    K22BspIndexVector solid_indices;
    K22BspIndexVector passable_indices;
    void             *geom_solid;
    void             *geom_passable;
    K22Aabb           bounds;
} BspCollidersExtK22BspLeafCollider;

typedef struct BspCollidersExtK22BspLeafColliderVector {
    u32                 reserved_00;
    BspCollidersExtK22BspLeafCollider *first;
    BspCollidersExtK22BspLeafCollider *last;
    BspCollidersExtK22BspLeafCollider *end;
} BspCollidersExtK22BspLeafColliderVector;

typedef struct K22BspMeshBuilder {
    u8             pad_0x0000[0x5C];
    K22WmbLevelData *level_data;
} K22BspMeshBuilder;

typedef struct K22TerrainCellVector {
    u32    reserved_00;
    void **first;
    void **last;
    void **end;
} K22TerrainCellVector;

typedef struct K22TerrainGeomIndexVector {
    u32  reserved_00;
    u32 *first;
    u32 *last;
    u32 *end;
} K22TerrainGeomIndexVector;

typedef struct K22TerrainVertex16 {
    K22Vec3f pos;
    u32      pad_0x000C;
} K22TerrainVertex16;

typedef struct K22TerrainMeshDesc {
    u8  pad_0x0000[0x28];
    s32 vertex_cols;
    s32 vertex_rows;
} K22TerrainMeshDesc;

typedef struct BspCollidersExtK22TerrainCollider K22TerrainCollider;
typedef struct K22TerrainColliderVtbl {
    void     *(K22_THISCALL *scalar_deleting_dtor)(K22TerrainCollider *self, u8 flags);
    void     *slot_0x04;
    void     *slot_0x08;
    void      (K22_THISCALL *destroy_cell_geoms)(K22TerrainCollider *self);
    void     *slot_0x10;
    void     *slot_0x14;
    void     *slot_0x18;
    K22Vec3f *(K22_THISCALL *get_center)(K22TerrainCollider *self, K22Vec3f *out_center);
    void     *slot_0x20[7];
    K22Aabb  *(K22_THISCALL *get_local_aabb)(K22TerrainCollider *self);
    void     *slot_0x40[2];
    void     *(K22_THISCALL *get_space)(K22TerrainCollider *self);
    void     *slot_0x4C[2];
    K22Vec3f *(K22_THISCALL *get_pivot_offset)(K22TerrainCollider *self);
    void     *slot_0x58[6];
    K22SpatialEntity *(K22_THISCALL *get_entity)(K22TerrainCollider *self);
    void      (K22_THISCALL *write_cell_vertex)(K22TerrainCollider *self, s32 vertex_index, K22Vec3f *out_pos);
    void     *slot_0x78;
    s32       (K22_THISCALL *get_vertex_count)(K22TerrainCollider *self);
    s32       (K22_THISCALL *get_index_count)(K22TerrainCollider *self);
    void     *slot_0x84[4];
    K22Vec3f *(K22_THISCALL *get_scale)(K22TerrainCollider *self, K22Vec3f *out_scale);
    K22Vec3f *(K22_THISCALL *get_raw_vertex)(K22TerrainCollider *self, s32 vertex_index, K22Vec3f *out_pos);
} K22TerrainColliderVtbl;

struct BspCollidersExtK22TerrainCollider {
    const K22TerrainColliderVtbl *lpVtbl;
    u8                            pad_0x0004[0x38];
    K22TerrainVertex16           *raw_vertices;
    K22Vec3f                     *cell_scratch_verts;
    u8                            pad_0x0044[0x14];
    s32                           grid_rows;
    s32                           grid_cols;
    s32                           terrain_cols;
    s32                           terrain_rows;
    f32                           cell_step_x;
    f32                           cell_step_y;
    K22TerrainCellVector          cell_geoms;
    void                         *box_geom;
};

typedef struct K22OdeContactRecord44 {
    K22Vec3f pos;
    u32      pad_0x0c;
    K22Vec3f normal;
    u32      pad_0x1c;
    f32      depth;
    void    *geom_a;
    void    *geom_b;
} K22OdeContactRecord44;

typedef struct K22BspLeafContactEntry104 {
    u32                   surface_mode;
    f32                   mu;
    f32                   mu2;
    f32                   bounce;
    f32                   bounce_vel;
    u32                   pad_0x14[6];
    K22OdeContactRecord44 contact;
    u32                   pad_0x58[4];
} K22BspLeafContactEntry104;

typedef struct K22BspContactBody K22BspContactBody;
typedef struct K22BspContactBodyVtbl {
    void     *reserved_00[10];
    f32       (K22_THISCALL *get_friction)(K22BspContactBody *self);
    void     *reserved_2c[7];
    f32       (K22_THISCALL *get_bounce)(K22BspContactBody *self);
    f32       (K22_THISCALL *get_min_impact_speed)(K22BspContactBody *self);
    void     *reserved_50[2];
    K22Vec3f *(K22_THISCALL *get_linear_velocity)(K22BspContactBody *self, K22Vec3f *out_vel);
} K22BspContactBodyVtbl;
struct K22BspContactBody {
    const K22BspContactBodyVtbl *lpVtbl;
};

typedef struct K22BspContactPhysNode {
    s32               entity_handle;
    void             *primary_geom;
    void             *secondary_geom;
    u8                geom_mode;
    u8                pad_0x0d[3];
    u8                pad_0x10[0x14];
    K22SpatialEntity *resolved_entity;
} K22BspContactPhysNode;

typedef struct K22BspContactGeomVtbl {
    void *reserved_00[11];
    void *(K22_THISCALL *get_ode_geom)(void *self);
} K22BspContactGeomVtbl;

typedef struct K22BspContactGeomObj {
    const K22BspContactGeomVtbl *lpVtbl;
} K22BspContactGeomObj;

typedef struct K22BspLeafTrimeshEntry {
    u8    pad_0x00[0x20];
    void *trimesh_geom;
} K22BspLeafTrimeshEntry;

typedef struct K22BspContactBufferVec44 {
    u32                    reserved_00;
    K22OdeContactRecord44 *first;
    K22OdeContactRecord44 *last;
    K22OdeContactRecord44 *end;
} K22BspContactBufferVec44;

typedef struct K22OdeContactVector {
    u32                    reserved_00;
    K22OdeContactRecord44 *first;
    K22OdeContactRecord44 *last;
    K22OdeContactRecord44 *end;
} K22OdeContactVector;

typedef struct K22OctantSphereRecord {
    K22Vec3f center;
    f32      radius;
    f32      volume;
} K22OctantSphereRecord;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22BspIndexVector) == 0x10, "K22BspIndexVector must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(BspCollidersExtK22BspLeafCollider) == 0x40, "K22BspLeafCollider must be 64 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(BspCollidersExtK22BspLeafColliderVector) == 0x10, "K22BspLeafColliderVector must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22OdeContactRecord44) == 0x2C, "K22OdeContactRecord44 must be 44 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspLeafContactEntry104) == 0x68, "K22BspLeafContactEntry104 must be 104 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspContactBodyVtbl, get_linear_velocity) == 0x58, "K22BspContactBodyVtbl.get_linear_velocity");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspContactPhysNode, resolved_entity) == 0x24, "K22BspContactPhysNode.resolved_entity");
K22_ASSERT_X86_LAYOUT(sizeof(K22OctantSphereRecord) == 0x14, "K22OctantSphereRecord must be 20 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22TerrainCollider, grid_rows) == 0x58, "K22TerrainCollider.grid_rows");
K22_ASSERT_X86_LAYOUT(offsetof(K22TerrainCollider, cell_geoms) == 0x70, "K22TerrainCollider.cell_geoms");

/* Cross-module function prototypes */
extern void        *crt_operator_new(size_t size);
extern void         Acknex_Matrix3x3TransformVector(K22Vec3f *out_vec, const K22Mat3x3 *mat, const K22Vec3f *in_vec);
extern f32  K22_THISCALL AcknexApi_Vector3Length(const K22Vec3f *vec);
extern s32          CPhysicsOde_StaticInit_PhysicsContacts_Atexit(void *geom_or_node, K22SweptTraceWork *work);
extern void         CPhysicsOde_RecordCollisionHitResult(
    void             *target_node_or_leaf,
    K22SpatialEntity *hit_entity,
    WmbLoaderK22WmbSurface    *hit_surface,
    u8                is_passable);
extern void K22_THISCALL CPhysicsOde_PushBackColliderVector(void *vec, K22TraceTargetNode **item_ptr);
extern void K22_THISCALL CCollisionBsp_ResizeIndexVector(K22BspIndexVector *vec, u32 new_count, u8 fill_value);
extern void K22_THISCALL CCollisionBsp_AddMeshTriangleIndices(
    K22BspMeshBuilder *builder,
    K22BspIndexVector *out_indices,
    u32                i0,
    u32                i1,
    u32                i2);
extern void *K22_THISCALL CCollisionBsp_QueryActiveColliderGeometry(K22TraceTargetCollider *collider);
extern void *K22_THISCALL CCollisionBsp_SyncProxyGeomTransform(K22TraceTargetCollider *collider);
extern void  K22_THISCALL CCollisionBsp_SetAabbFromCenterAndRadius(K22Aabb *bounds, const K22Vec3f *center, f32 radius);
extern void  K22_THISCALL CCollisionBsp_ResetAABBInverted(K22Aabb *bounds);
extern void  K22_THISCALL CCollisionBsp_DestructColliderProxyBase(void *proxy_obj);
extern void  K22_THISCALL Acknex_Vector20PushBack(K22ContactVector20 *vec, const K22ContactRecord20 *item);
extern void  K22_THISCALL CCollisionBsp_ResizeTerrainCellVector(K22TerrainCellVector *vec, u32 new_count, void *fill_val);
extern void  K22_THISCALL CCollisionBsp_DestroyTerrainCellGeoms(K22TerrainCollider *self);
extern u8    K22_THISCALL CCollisionBsp_CollectOverlappingTerrainGridCells(
    K22TerrainCollider        *self,
    const K22Aabb             *query_bounds,
    K22TerrainGeomIndexVector *out_cells);
extern void         CCollisionBsp_TestPointColliderContactAndTriggerEvent(
    K22SweptTraceWork      *work,
    K22TraceTargetCollider *collider,
    K22TraceTargetNode     *target_node,
    u8                     *out_contact_flag);
extern u8           CCollisionBsp_TestEntityBoundingSphereOverlap(
    K22SweptTraceWork      *work,
    K22SpatialEntity       *entity,
    K22TraceTargetCollider *collider);
extern void         CCollisionBsp_ExecuteEntityMeshSweptTest(
    K22SweptTraceWork      *work,
    K22TraceTargetCollider *collider,
    K22TraceTargetNode     *target_node);
extern void         CCollisionBsp_CollideSweptTraceAgainstTerrain(
    K22SweptTraceWork      *work,
    K22TraceTargetCollider *collider,
    K22TraceTargetNode     *target_node);
extern void         CCollisionBsp_ExtractBspFacesIntoTriMeshArrays(
    WmbLoaderK22WmbSurface     **surfaces,
    s32                 surface_count,
    BspCollidersExtK22BspLeafCollider *out_collider,
    s32                 leaf_index);
extern void         CCollisionBsp_BuildBspOpcodeCollisionTriMesh(BspCollidersExtK22BspLeafCollider *leaf_collider, u8 passable_flag);
extern void  K22_THISCALL CCollisionBsp_DestroyBspLeafCollider(BspCollidersExtK22BspLeafCollider *leaf_collider);
extern void         CCollisionBsp_ThrowBspColliderVectorLengthError(void);
extern K22BspIndexVector *K22_THISCALL CCollisionBsp_AssignBspIndexVector(
    K22BspIndexVector       *dst,
    const K22BspIndexVector *src);
extern BspCollidersExtK22BspLeafCollider *K22_THISCALL CCollisionBsp_CopyBspColliderVector(BspCollidersExtK22BspLeafCollider *dst, const BspCollidersExtK22BspLeafCollider *src);
extern BspCollidersExtK22BspLeafCollider *K22_THISCALL CCollisionBsp_ZeroBspColliderState(BspCollidersExtK22BspLeafCollider *self);
extern BspCollidersExtK22BspLeafCollider *CCollisionBsp_ConstructBspLeafColliderRange(
    const BspCollidersExtK22BspLeafCollider *first,
    const BspCollidersExtK22BspLeafCollider *last,
    BspCollidersExtK22BspLeafCollider       *dst);
extern void  K22_STDCALL  CCollisionBsp_DestroyBspCollider64Range(BspCollidersExtK22BspLeafCollider *first, BspCollidersExtK22BspLeafCollider *last);
extern void               CCollisionBsp_FillConstructBspLeafColliderRange(
    BspCollidersExtK22BspLeafCollider       *dst,
    u32                       count,
    const BspCollidersExtK22BspLeafCollider *fill_val);
extern s32          mw_proc_00584db0(void *geom_a, void *geom_b, s32 flags, K22OdeContactRecord44 *contacts, s32 skip);
extern void        *mw_proc_0058b250(void);
extern void         mw_proc_0058b2a0(void *trimesh_data, void *verts, s32 vertex_count, const void *indices, s32 index_count);
extern void        *mw_proc_0058b510(void *space, void *trimesh_data, void *callback, void *array_callback, void *ray_callback);
extern void        *mw_proc_0058e270(void *space, f32 lx, f32 ly, f32 lz);
extern s32          crt_atexit(void (*func)(void));
extern void  K22_THISCALL CPhysicsOde_ConstructVertex44VectorWithPrototype(
    K22BspContactBufferVec44    *vec,
    u32                          count,
    const K22OdeContactRecord44 *prototype);
extern void         CPhysicsOde_RegisterAndClusterPhysicsContact(const K22BspLeafContactEntry104 *contact);

/* Module functions (16) */
void K22_THISCALL CCollisionBsp_BuildCollisionTrimeshFromBspFaces(
    K22BspMeshBuilder *self,
    WmbLoaderK22WmbSurface    **surfaces,
    s32                surface_count,
    K22BspIndexVector *out_indices,
    u8                 passable_flag);
void K22_THISCALL CCollisionBsp_GenerateColliderOctantBoundingSpheres(
    K22TraceTargetCollider *self,
    K22ContactVector20     *out_spheres);
void K22_THISCALL CCollisionBsp_BuildTerrainColliderOpcodeMeshAndGrid(
    K22TerrainCollider *self,
    void               *unused_arg);
s32  K22_THISCALL CCollisionBsp_CollideEntityAgainstTerrainGrid(
    K22TerrainCollider     *self,
    K22TraceTargetCollider *other_collider,
    K22OdeContactVector    *out_contacts);
void K22_THISCALL CCollisionBsp_ReleaseTerrainCollider(K22TerrainCollider *self);
void *K22_THISCALL CCollisionBsp_ScalarDeletingDtor_TerrainCollider(K22TerrainCollider *self, u8 flags);
void              CCollisionBsp_TestSweptColliderAgainstEntity(
    K22SweptTraceWork  *work,
    f32                 ray_length,
    K22TraceTargetNode *target_node);
BspCollidersExtK22BspLeafCollider *CCollisionBsp_CopyBspLeafColliderRangeForward(
    const BspCollidersExtK22BspLeafCollider *first,
    const BspCollidersExtK22BspLeafCollider *last,
    BspCollidersExtK22BspLeafCollider       *dst);
BspCollidersExtK22BspLeafCollider *CCollisionBsp_CopyBspLeafColliderRangeBackward(
    const BspCollidersExtK22BspLeafCollider *first,
    const BspCollidersExtK22BspLeafCollider *last,
    BspCollidersExtK22BspLeafCollider       *dst_end);
void              CCollisionBsp_StaticInit_BspColliders_Atexit(
    void *leaf_entry,
    void *rigid_body,
    u32   ode_world,
    u32   ode_contact_group);
void              CCollisionBsp_FillBspLeafColliderRange(
    BspCollidersExtK22BspLeafCollider       *first,
    BspCollidersExtK22BspLeafCollider       *last,
    const BspCollidersExtK22BspLeafCollider *fill_val);
BspCollidersExtK22BspLeafCollider **K22_THISCALL CCollisionBsp_EraseBspLeafColliderRange(
    BspCollidersExtK22BspLeafColliderVector *self,
    BspCollidersExtK22BspLeafCollider      **out_iter,
    BspCollidersExtK22BspLeafCollider       *first,
    BspCollidersExtK22BspLeafCollider       *last);
BspCollidersExtK22BspLeafCollider *K22_STDCALL CCollisionBsp_AppendNBspCollider64VectorRange(
    BspCollidersExtK22BspLeafCollider       *dst,
    u32                       count,
    const BspCollidersExtK22BspLeafCollider *fill_val);
void K22_THISCALL CCollisionBsp_InsertBspCollider64VectorRange(
    BspCollidersExtK22BspLeafColliderVector *self,
    BspCollidersExtK22BspLeafCollider       *pos,
    u32                       count,
    const BspCollidersExtK22BspLeafCollider *fill_val);
void K22_THISCALL CCollisionBsp_ResizeBspLeafColliderVector(
    BspCollidersExtK22BspLeafColliderVector *self,
    u32                       new_size,
    BspCollidersExtK22BspLeafCollider        default_val);
u8                CCollisionBsp_BuildBspWorldCollisionMeshes(K22SpatialAssetDesc *level_asset);

#endif /* K22_COLLISION_BSP_COLLIDERS_EXT_H */

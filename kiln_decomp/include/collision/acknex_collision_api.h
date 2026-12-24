#ifndef K22_COLLISION_ACKNEX_COLLISION_API_H
#define K22_COLLISION_ACKNEX_COLLISION_API_H

/* =========================================================================
 * Acknex Collision APIs: Trace/Move Dispatch, Shape Proxies & Symbol Removal
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#define K22_FASTCALL __fastcall
#else
#define K22_THISCALL
#define K22_FASTCALL
#endif

#define K22_COLL_AABB_INIT_MAX           99999.0f
#define K22_COLL_AABB_INIT_MIN           (-99999.0f)
#define K22_COLL_DEFAULT_EXTENT          1.0f
#define K22_COLL_BOX_RADIUS_SCALE        0.5f
#define K22_COLL_CYL_LEN_SQ_WEIGHT       0.25f
#define K22_COLL_CYL_RAD_SQ_WEIGHT       0.5f
#define K22_COLL_IEEE_ONE_BITS           0x3F800000U
#define K22_COLL_IEEE_NEG_ONE_BITS       0xC0800000U

#define K22_COLL_SHAPE_BOX               0
#define K22_COLL_SHAPE_SPHERE            1
#define K22_COLL_SHAPE_CYLINDER          2
#define K22_COLL_SHAPE_MESH_A            3
#define K22_COLL_SHAPE_MESH_B            4

#define K22_COLL_CMOVE_MAX_ITERS         4
#define K22_COLL_CMOVE_MIN_DIST          0.01f
#define K22_COLL_CMOVE_SENTINEL_Z        (-99.0f)
#define K22_COLL_CMOVE_ERR_FAIL          (-1024)
#define K22_COLL_EFLAG_MOVED             0x00000400
#define K22_COLL_CONTENTS_SOLID          (-128)
#define K22_COLL_CONTENTS_PASSABLE       (-126)

#define K22_COLL_TRACE_SENTINEL_DIST     (-2212.0f)
#define K22_COLL_TRACE_SENTINEL_X        22.0f
#define K22_COLL_TRACE_SENTINEL_Y        12.0f
#define K22_COLL_TRACE_SENTINEL_Z        22.0f

#define K22_COLL_TEX_SURFACE_INFO_BIT    0x00010000U
#define K22_COLL_TEX_COLOR_MAX_VAR       0x0003FC00
#define K22_COLL_TEX_FLAG1_BIT           0x00010000U
#define K22_COLL_TEX_FLAG2_BIT           0x00020000U
#define K22_COLL_TEX_FLAG3_BIT           0x00040000U
#define K22_COLL_TEX_FLAG4_BIT           0x00080000U
#define K22_COLL_TEX_FLAG5_BIT           0x00100000U
#define K22_COLL_TEX_FLAG6_BIT           0x00200000U
#define K22_COLL_TEX_FLAG7_BIT           0x00400000U
#define K22_COLL_TEX_FLAG8_BIT           0x00800000U

#pragma pack(push, 4)

typedef struct K22CollisionSymbolEntry {
    struct K22CollisionSymbolEntry *next;
    char                           *name;
    u32                             reserved_08;
    s32                             sym_type;
    void                           *obj_ptr;
} K22CollisionSymbolEntry;

typedef struct K22CollidableEntity {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x14];
    u32    collider_id;
    u8     pad_0x270[0x218];
    void  *asset;
} K22CollidableEntity;

typedef struct K22CollisionShapeProxy K22CollisionShapeProxy;
typedef struct K22CollisionShapeProxyVtbl {
    void         (K22_THISCALL *scalar_dtor)(K22CollisionShapeProxy *self, u32 delete_flags);
    void         *slots_04[10];
    u32          (K22_THISCALL *owns_primary_geom)(K22CollisionShapeProxy *self);
    void         *slots_30[2];
    f32          (K22_THISCALL *get_bounding_radius)(K22CollisionShapeProxy *self);
    const K22Aabb *(K22_THISCALL *get_bounds)(K22CollisionShapeProxy *self);
    void         *slot_40;
    void         (K22_THISCALL *set_dirty_flag)(K22CollisionShapeProxy *self, s32 flag);
    void         *(K22_THISCALL *get_ode_space)(K22CollisionShapeProxy *self);
    void         *slots_4c[2];
    const K22Vec3f *(K22_THISCALL *get_center)(K22CollisionShapeProxy *self);
    void         *slots_58[13];
    void         (K22_THISCALL *bind_trimesh_geom)(K22CollisionShapeProxy *self, void **out_geom);
    void         *slots_90[4];
    void         (K22_THISCALL *rebuild_geom)(K22CollisionShapeProxy *self, s32 shape_type);
    void         (K22_THISCALL *create_trimesh_data)(K22CollisionShapeProxy *self, void **out_data);
} K22CollisionShapeProxyVtbl;

struct K22CollisionShapeProxy {
    const K22CollisionShapeProxyVtbl *vptr;
    void                             *ode_geom_a;
    void                             *ode_geom_b;
    void                             *collider;
    f32                               bounding_radius;
    K22Aabb                           bounds;
    K22Vec3f                          center;
    void                             *ode_space;
    void                             *mesh_data_a;
    u32                               alloc_40;
    void                             *mesh_data_b;
    u32                               alloc_48;
    s32                               shape_type;
    u8                                dirty_flag;
    u8                                pad_0x51[3];
    u32                               reserved_54;
};

typedef struct K22CollisionBoxProxy {
    K22CollisionShapeProxy base;
    u32                    box_extra[4];
    u32                    reserved_68;
} K22CollisionBoxProxy;

typedef struct K22CollisionTerrainProxy {
    K22CollisionShapeProxy base;
    u32                    terrain_pad[7];
    u32                    terrain_extra[4];
} K22CollisionTerrainProxy;

typedef struct K22EntityColliderPair {
    AcknexTypesENTITY                 *entity;
    K22CollisionShapeProxy *primary_proxy;
    K22CollisionShapeProxy *secondary_proxy;
} K22EntityColliderPair;

typedef struct K22CTraceQuery {
    AcknexTypesENTITY     *hit_entity;
    f32         hit_param_04;
    f32         hit_param_08;
    u8          hit_flag_0c;
    u8          pad_0x0d[3];
    f32         hit_distance;
    u8          pad_0x14[0x0C];
    K22Vec3f    target_pos;
    K22Vec3f    normal;
    u8          pad_0x38[0x08];
    u8          trace_hit_flag;
    u8          pad_0x41[3];
    s32         tex_light;
    s32         tex_fog;
    u32         tex_flags;
    s32         tex_color[3];
    const char *tex_name;
    u8          in_passable;
    u8          on_passable;
    u8          pad_0x62[2];
    u32         surface_flags;
    AcknexTypesENTITY     *you_entity;
    K22Vec3f    start_pos;
    K22Vec3f    end_pos;
    u32         trace_mode;
    AcknexTypesENTITY     *me_entity;
    f32         orig_move_x;
    f32         orig_move_y;
    u32         pad_0x94;
    f32         orig_move_z;
    u8          pad_0x9c[0x13];
    u8          move_step_enabled;
    u8          use_cached_pvs;
    u8          pad_0xb1[3];
    f32         step_length;
    u8          pad_0xb8[0x78];
    u8          extra_pass_disabled;
    u8          pad_0x131[0x0B];
} K22CTraceQuery;

typedef struct K22CMoveCollisionInfo {
    AcknexTypesENTITY  *hit_entity;
    u8       pad_0x04[0x28];
    K22Vec3f normal;
    u8       pad_0x38[0x08];
    u8       has_hit;
    u8       pad_0x41[3];
} K22CMoveCollisionInfo;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionSymbolEntry, obj_ptr) == 0x10, "K22CollisionSymbolEntry.obj_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollidableEntity, collider_id) == 0x26C, "K22CollidableEntity.collider_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollidableEntity, asset) == 0x488, "K22CollidableEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionShapeProxyVtbl, owns_primary_geom) == 0x2C, "K22CollisionShapeProxyVtbl.owns_primary_geom mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionShapeProxyVtbl, get_bounds) == 0x3C, "K22CollisionShapeProxyVtbl.get_bounds mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionShapeProxyVtbl, get_ode_space) == 0x48, "K22CollisionShapeProxyVtbl.get_ode_space mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionShapeProxyVtbl, get_center) == 0x54, "K22CollisionShapeProxyVtbl.get_center mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionShapeProxyVtbl, bind_trimesh_geom) == 0x8C, "K22CollisionShapeProxyVtbl.bind_trimesh_geom mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionShapeProxyVtbl, create_trimesh_data) == 0xA4, "K22CollisionShapeProxyVtbl.create_trimesh_data mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22CollisionShapeProxy) == 0x58, "K22CollisionShapeProxy must be 0x58 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22CollisionBoxProxy) == 0x6C, "K22CollisionBoxProxy must be 0x6C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22CollisionTerrainProxy, terrain_extra) == 0x74, "K22CollisionTerrainProxy.terrain_extra mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22CollisionTerrainProxy) == 0x84, "K22CollisionTerrainProxy must be 0x84 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, target_pos) == 0x20, "K22CTraceQuery.target_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, normal) == 0x2C, "K22CTraceQuery.normal mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, trace_hit_flag) == 0x40, "K22CTraceQuery.trace_hit_flag mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, tex_name) == 0x5C, "K22CTraceQuery.tex_name mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, start_pos) == 0x6C, "K22CTraceQuery.start_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, me_entity) == 0x88, "K22CTraceQuery.me_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, move_step_enabled) == 0xAF, "K22CTraceQuery.move_step_enabled mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, step_length) == 0xB4, "K22CTraceQuery.step_length mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CTraceQuery, extra_pass_disabled) == 0x130, "K22CTraceQuery.extra_pass_disabled mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22CTraceQuery) == 0x13C, "K22CTraceQuery must be 0x13C bytes");

/* Cross-module globals & prototypes present in config/symbol_addrs.txt */
extern s32 g_level_render_ready;

f32                      Acknex_VarToFloat(var fixed_val);
K22Vec3f                *Acknex_VarVectorToFloatVector(K22Vec3f *out_vec, const AcknexTypesVECTOR *in_vec);
void                     Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
u32                      CCollisionBsp_ExecuteTraceOrSonarQuery(const K22Vec3f *start_pos, const K22Vec3f *end_pos);
void                     Acknex_SetStringValue(AcknexTypesSTRING *str_obj, const char *text);
K22CollisionSymbolEntry **Acknex_GetSymbolHashBucket(const char *name);
void                     CMath_ComputeAABBExtents(const K22Aabb *bounds, K22Vec3f *out_extents);
f32                      AcknexApi_Vector3Length(const K22Vec3f *vec);
f32                      CMath_NormalizeVector3(K22Vec3f *vec);
bool                     CMath_IsVectorNearlyZero(const K22Vec3f *vec);
void                     CMath_EulerAnglesToMatrix3x3(K22Mat3x3 *out_mat, f32 pan_deg, f32 tilt_deg, f32 roll_deg);
void                     Acknex_Matrix3x3TransformVector(K22Vec3f *out_vec, const K22Mat3x3 *mat, const K22Vec3f *in_vec);
void                     CMath_GenerateRandomVarVec3(const K22Vec3f *src_vec, var *dst_var_vec);
void                     CWorldEntityMgr_LinkEntity(AcknexTypesENTITY *entity);
s32                      Acknex_Thunk_TestPointContents(const K22Vec3f *point);
K22EntityColliderPair   *CPhysicsOde_FindColliderByEntityId(u32 collider_id);
void                     CPhysicsOde_SyncEntityCollisionGeomTransforms(void *collider, u8 pos_changed, u8 rot_changed);
u32                      CCollisionBsp_IsEntityPassable(const AcknexTypesENTITY *entity);
void K22_THISCALL        CCollisionBsp_ReleaseColliderResources(K22CollisionShapeProxy *self);
void K22_THISCALL        CCollisionBsp_DestructColliderProxyBase(K22CollisionShapeProxy *self);
void K22_THISCALL        CCollisionBsp_InitCTraceQueryFlagsAndBounds(K22CTraceQuery *query);
f32                      CCollisionBsp_ExecuteNewCTraceCollisionQuery(K22CTraceQuery *query);
void                     CCollisionBsp_ExecuteSingleCMoveSweepStep(
    K22CTraceQuery *query,
    const K22Vec3f *start_pos,
    f32 step_dist,
    K22Vec3f *move_dir,
    AcknexTypesENTITY *you_entity,
    u8 export_vars,
    u8 apply_move);
void                     Acknex_DispatchEntityCollisionEvents(
    const K22CMoveCollisionInfo *hit_info,
    AcknexTypesENTITY *entity,
    const K22Vec3f *hit_pos);
void                     Acknex_CalculateSlideDeflectionVector(
    const K22Vec3f *v_in,
    const K22Vec3f *normal,
    const K22Vec3f *v_target,
    f32 min_z,
    K22Vec3f *out_dir,
    f32 *out_len);
void                     mw_proc_00585030(void *ode_geom);
void                    *mw_proc_0058e160(void *ode_space, f32 radius);
void                    *mw_proc_0058e270(void *ode_space, f32 lx, f32 ly, f32 lz);
void                    *mw_proc_0058e2c0(void *ode_space, f32 radius, f32 length);

/* Module functions (14) */
void K22_THISCALL              Acknex_ResetBaseCollisionObjectVTable(K22CollisionShapeProxy *self);
f32                            Acknex_UpdateTraceCollisionMargin(f32 value);
K22CollisionShapeProxy *K22_THISCALL Acknex_InitCollisionAABBProxy(K22CollisionShapeProxy *self, void *collider);
var                            Acknex_TraceImpl(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos);
var                            Acknex_CSetminmaxImpl(AcknexTypesENTITY *entity);
void K22_THISCALL              Acknex_ExportTraceHitResultToScriptVars(const K22CTraceQuery *query);
void K22_THISCALL              Acknex_CreateOdeCollisionGeomByShapeType(K22CollisionShapeProxy *self, s32 shape_type);
K22CollisionBoxProxy *K22_THISCALL Acknex_ConstructBoxCollisionProxy(K22CollisionBoxProxy *self, void *collider);
K22CollisionTerrainProxy *K22_THISCALL Acknex_InitCompoundCollisionShapeProxy(K22CollisionTerrainProxy *self, void *collider);
void K22_THISCALL              Acknex_CollisionShapeProxyDestructor(K22CollisionShapeProxy *self);
var                            Acknex_CMoveImpl(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *rel_dist, const AcknexTypesVECTOR *abs_dist);
void                           Acknex_ResolveIterativeCMoveSlideAndBounce(
    const K22Vec3f *move_delta,
    K22Vec3f *pos_inout,
    AcknexTypesENTITY *entity,
    u32 trace_flags);
s32                            Acknex_RemoveSymbol(const char *name, s32 free_obj);
var                            Acknex_CTraceImpl(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos, var trace_mode);

#endif /* K22_COLLISION_ACKNEX_COLLISION_API_H */

#ifndef K22_PHYSICS_WATER_SIM_CORE_H
#define K22_PHYSICS_WATER_SIM_CORE_H

/* =========================================================================
 * 2D Water Ripple Heightfield Simulation Core, Impulse Vector & Mesh Sync
 * ========================================================================= */

#include "engine_globals.h"

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif
#endif

#define K22_WATER_SCALAR_DTOR_FREE_BIT   1U
#define K22_WATER_ASSET_DYNAMIC_DIRTY    0x00000400U
#define K22_WATER_KERNEL_RADIUS          6
#define K22_WATER_KERNEL_SIZE            7
#define K22_WATER_PAD_MARGIN             12
#define K22_WATER_WAVE_EPSILON           0.001f
#define K22_WATER_FLT_MAX                3.402823466e+38f
#define K22_WATER_DEFAULT_RESTITUTION    0.5f
#define K22_WATER_DEFAULT_DAMPING        2.8f
#define K22_WATER_DEFAULT_WAVE_SPEED_SQ  0.02f
#define K22_WATER_MESH_VERTEX_STRIDE_F32 8
#define K22_WATER_FRAME_HEADER_BYTES     0x38
#define K22_WATER_VERT_Z_OFFSET_BYTES    0x08

#pragma pack(push, 4)

typedef struct K22WaterImpulse {
    s32 grid_x;
    s32 grid_y;
    f32 strength;
} K22WaterImpulse;

typedef struct K22WaterImpulseVec {
    u32              allocator_pad;
    K22WaterImpulse *begin;
    K22WaterImpulse *end;
    K22WaterImpulse *cap_end;
} K22WaterImpulseVec;

typedef struct K22WaterModelData {
    u32 pad_0x00;
    s32 first_frame_offset;
    u32 pad_0x08;
    s32 frame_stride;
    u8  pad_0x10[0x18];
    s32 grid_width;
    s32 grid_height;
} K22WaterModelData;

typedef struct K22WaterAssetHeader {
    u8                 pad_0x00[0x20];
    u32                flags;
    u8                 pad_0x24[0x0C];
    K22WaterModelData *model_data;
} K22WaterAssetHeader;

typedef struct K22WaterEntityView {
    AcknexTypesENTITY               base;
    u8                   pad_0x258[0x10];
    u32                  phys_body_id;
    u8                   pad_0x26C[0x21C];
    K22WaterAssetHeader *asset;
} K22WaterEntityView;

typedef struct K22WaterMeshProxy K22WaterMeshProxy;

typedef struct K22WaterMeshProxyVtbl {
    void               *reserved_00[9];
    void                (K22_THISCALL *world_to_local)(K22WaterMeshProxy *self, K22Vec3f *out_local, const K22Vec3f *world_pos);
    void               *reserved_28[5];
    const K22Aabb      *(K22_THISCALL *get_bounds)(K22WaterMeshProxy *self);
    void               *reserved_40[5];
    const K22Vec3f     *(K22_THISCALL *get_origin)(K22WaterMeshProxy *self);
    void               *reserved_58[3];
    u8                  (K22_THISCALL *supports_water)(K22WaterMeshProxy *self);
    void               *reserved_68;
    K22WaterEntityView *(K22_THISCALL *get_entity_alt)(K22WaterMeshProxy *self);
    K22WaterEntityView *(K22_THISCALL *get_entity)(K22WaterMeshProxy *self);
    void               *reserved_74[2];
    s32                 (K22_THISCALL *get_vertex_count)(K22WaterMeshProxy *self);
} K22WaterMeshProxyVtbl;

struct K22WaterMeshProxy {
    const K22WaterMeshProxyVtbl *lpVtbl;
    u8                           pad_0x04[0x50];
    s32                          frame_index;
    u8                           pad_0x58[0x10];
    f32                          cell_size;
};

typedef struct K22OdeColliderRecord {
    s32                 entity_handle;
    K22WaterMeshProxy  *primary_proxy;
    K22WaterMeshProxy  *secondary_proxy;
    u8                  use_primary;
    u8                  pad_0x0d[3];
    u32                 entity_id;
    u8                  pad_0x14[0x10];
    K22WaterEntityView *entity;
} K22OdeColliderRecord;

typedef struct K22WaterSim K22WaterSim;

typedef struct K22WaterSimVtbl {
    void *(K22_THISCALL *scalar_dtor)(K22WaterSim *self, u8 flags);
    void *reserved_04;
    void  (K22_THISCALL *update_surface_contact)(K22WaterSim *self, const K22Vec3f *impulse, const K22Vec3f *world_pos);
    void  (K22_THISCALL *apply_impulse)(K22WaterSim *self, const K22Vec3f *impulse, const K22Vec3f *local_pos);
    void *reserved_10[25];
    void  (K22_THISCALL *set_active)(K22WaterSim *self, u8 active);
    void *reserved_78[5];
    s32   (K22_THISCALL *calc_serialize_size)(const K22WaterSim *self);
    void  (K22_THISCALL *serialize_state)(const K22WaterSim *self, u8 **stream_cursor);
    void  (K22_THISCALL *deserialize_state)(K22WaterSim *self, const u8 **stream_cursor);
    u32   (K22_THISCALL *get_body_id)(const K22WaterSim *self);
} K22WaterSimVtbl;

struct K22WaterSim {
    const K22WaterSimVtbl *lpVtbl;
    u32                    sim_id;
    u32                    base_reserved_08;
    s32                    body_type;
    u32                    base_reserved_10;
    u32                    base_reserved_14;
    f32                    bound_a;
    f32                    bound_b;
    u32                    base_reserved_20;
    u32                    base_reserved_24;
    f32                    restitution;
    f32                    friction;
    u32                    entity_id;
    s32                    width;
    s32                    height;
    f32                    damping;
    f32                    wave_speed_sq;
    u8                     is_active;
    u8                     pad_0x45[3];
    K22WaterImpulseVec     impulse_vec;
    K22WaterImpulseVec     damping_vec;
    s32                    idle_frames;
    f32                   *curr_height;
    f32                   *prev_height;
    f32                   *wave_deriv;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22WaterImpulse) == 0x0C, "K22WaterImpulse must be 12 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WaterImpulseVec) == 0x10, "K22WaterImpulseVec must be 16 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterModelData, frame_stride) == 0x0C, "K22WaterModelData.frame_stride mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterModelData, grid_width) == 0x28, "K22WaterModelData.grid_width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterModelData, grid_height) == 0x2C, "K22WaterModelData.grid_height mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterAssetHeader, flags) == 0x20, "K22WaterAssetHeader.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterAssetHeader, model_data) == 0x30, "K22WaterAssetHeader.model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterEntityView, phys_body_id) == 0x268, "K22WaterEntityView.phys_body_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterEntityView, asset) == 0x488, "K22WaterEntityView.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterMeshProxyVtbl, world_to_local) == 0x24, "K22WaterMeshProxyVtbl.world_to_local mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterMeshProxyVtbl, get_bounds) == 0x3C, "K22WaterMeshProxyVtbl.get_bounds mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterMeshProxyVtbl, get_origin) == 0x54, "K22WaterMeshProxyVtbl.get_origin mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterMeshProxyVtbl, supports_water) == 0x64, "K22WaterMeshProxyVtbl.supports_water mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterMeshProxyVtbl, get_entity) == 0x70, "K22WaterMeshProxyVtbl.get_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterMeshProxyVtbl, get_vertex_count) == 0x7C, "K22WaterMeshProxyVtbl.get_vertex_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterMeshProxy, frame_index) == 0x54, "K22WaterMeshProxy.frame_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterMeshProxy, cell_size) == 0x68, "K22WaterMeshProxy.cell_size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeColliderRecord, entity) == 0x24, "K22OdeColliderRecord.entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterSimVtbl, apply_impulse) == 0x0C, "K22WaterSimVtbl.apply_impulse mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterSimVtbl, set_active) == 0x74, "K22WaterSimVtbl.set_active mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterSimVtbl, serialize_state) == 0x90, "K22WaterSimVtbl.serialize_state mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaterSimVtbl, get_body_id) == 0x98, "K22WaterSimVtbl.get_body_id mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22WaterSim) == 0x78, "K22WaterSim must be 0x78 bytes");

/* Cross-module engine/CRT functions present in symbol_addrs.txt */
void  crt_CxxThrowException_8(void *exception_object, const void *throw_info);
void *CPhysicsOde_FindColliderByEntityId(u32 collider_id);

/* Cross-module CWaterSim virtual slots defined in physics/water_sim_ops.c */
void  K22_THISCALL CWaterSim_ApplyImpulseToWaterRippleGrid(K22WaterSim *self, const K22Vec3f *impulse, const K22Vec3f *local_pos);
s32   K22_THISCALL CWaterSim_CalcWaterRippleSerializeSize(const K22WaterSim *self);
void  K22_THISCALL CWaterSim_SerializeWaterRippleState(const K22WaterSim *self, u8 **stream_cursor);
void  K22_THISCALL CWaterSim_DeserializeWaterRippleState(K22WaterSim *self, const u8 **stream_cursor);

/* Module functions (physics/water_sim_core) */
void             CWaterSim_CatchInsertWaterPin12Vector(void *allocated_buf);
void             CWaterSim_CatchReserveWaterImpulseVector(void *allocated_buf);
void             K22_THISCALL CWaterSim_DestroyWaterSimulation(K22WaterSim *self);
s32              K22_THISCALL CWaterSim_GetWaterPin12VectorSize(const K22WaterImpulseVec *vec);
void             K22_THISCALL CWaterSim_GetWaterGridResolution(K22WaterMeshProxy *proxy, s32 *out_width, s32 *out_height);
void             CWaterSim_FillWaterPin12VectorRange(K22WaterImpulse *first, K22WaterImpulse *last, const K22WaterImpulse *value);
K22WaterImpulse *CWaterSim_CopyWaterPin12VectorRange(const K22WaterImpulse *first, const K22WaterImpulse *last, K22WaterImpulse *dst);
K22WaterImpulse *CWaterSim_CopyBackwardWaterPin12VectorRange(const K22WaterImpulse *first, const K22WaterImpulse *last, K22WaterImpulse *dst_end);
void             CWaterSim_FillNWaterPin12VectorRange(K22WaterImpulse *dst, u32 count, const K22WaterImpulse *value);
K22WaterImpulse *CWaterSim_UninitializedCopyWaterPin12VectorRange(const K22WaterImpulse *first, const K22WaterImpulse *last, K22WaterImpulse *dst);
void             K22_THISCALL CWaterSim_ClearWaterRippleGrids(K22WaterSim *self);
void             K22_THISCALL CWaterSim_UpdateWaterMeshVerticesFromRippleGrid(K22WaterMeshProxy *proxy, const f32 *heights);
K22WaterSim     *K22_THISCALL CWaterSim_ConstructWaterRippleSimulator(K22WaterSim *self, u32 entity_id);
void             K22_THISCALL CWaterSim_ClampWorldPosToWaterRippleGrid(K22WaterMeshProxy *proxy, const K22Vec3f *world_pos, s32 *out_x, s32 *out_y);
u8               K22_THISCALL CWaterSim_EvaluateWaterRippleWaveNeighborhood(K22WaterSim *self);
void            *K22_THISCALL CWaterSim_ScalarDeletingDtor_WaterSimulation(K22WaterSim *self, u8 flags);
K22WaterImpulse *K22_THISCALL CWaterSim_AppendNWaterPin12VectorRange(K22WaterImpulseVec *vec, K22WaterImpulse *dst, u32 count, const K22WaterImpulse *value);
void             K22_THISCALL CWaterSim_UpdateWaterSurfaceContactPoint(K22WaterSim *self, const K22Vec3f *impulse, const K22Vec3f *world_pos);

#endif /* K22_PHYSICS_WATER_SIM_CORE_H */

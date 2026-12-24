#ifndef K22_PHYSICS_WATER_SIM_OPS_H
#define K22_PHYSICS_WATER_SIM_OPS_H

/* =========================================================================
 * 2D Water Ripple Heightfield Stepping, Impulses, Vector Ops & Serialization
 * ========================================================================= */

#include "physics/water_sim_core.h"
#include "math/crt_string.h"

#define K22_WATER_SERIALIZE_FIXED_BYTES 0x1D
#define K22_WATER_IMPULSE_VEC_MAX       0x15555555U
#define K22_WATER_MAX_IDLE_FRAMES       2
#define K22_WATER_NEIGHBOR_FALLOFF      0.75f
#define K22_WATER_IMPULSE_MIN           (-1.0f)
#define K22_WATER_IMPULSE_MAX           1.0f
#define K22_WATER_DAMPING_MIN           0.0f
#define K22_WATER_DAMPING_MAX           1.0f
#define K22_WATER_HALF_STEP_SCALE       0.5f

/* Cross-module engine/CRT prototypes verified in symbol_addrs.txt */
s32     CPhysicsOde_GetRigidBodyHeaderConstant45(void);
void    K22_THISCALL CPhysicsOde_SerializePhysicsColliderState(const void *self, u8 **stream_cursor);
void    K22_THISCALL CPhysicsOde_DeserializeOdeBodyHeader(void *self, const u8 **stream_cursor);
void   *K22_THISCALL CPhysicsOde_LookupRigidBodyByContextId(void *self);
AcknexTypesENTITY *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);

/* Module functions (physics/water_sim_ops) */
s32  K22_THISCALL CWaterSim_CalcWaterRippleSerializeSize(const K22WaterSim *self);
void K22_THISCALL CWaterSim_SerializeWaterRippleState(const K22WaterSim *self, u8 **stream_cursor);
u8   K22_THISCALL CWaterSim_InitWaterRippleGridBuffers(K22WaterSim *self);
void              CWaterSim_ThrowWaterVectorLengthError(void);
void K22_THISCALL CWaterSim_ReserveWaterImpulseVector(K22WaterImpulseVec *vec, u32 new_cap);
void K22_THISCALL CWaterSim_InsertWaterPin12VectorRange(
    K22WaterImpulseVec *vec,
    K22WaterImpulse *pos,
    u32 count,
    const K22WaterImpulse *value);
void K22_THISCALL CWaterSim_InsertWaterImpulseElement(
    K22WaterImpulseVec *vec,
    K22WaterImpulse **out_iter,
    K22WaterImpulse *pos,
    const K22WaterImpulse *value);
void K22_THISCALL CWaterSim_ResizeWaterImpulseVector(
    K22WaterImpulseVec *vec,
    u32 new_size,
    K22WaterImpulse fill_val);
void K22_THISCALL CWaterSim_PushBackWaterImpulse(K22WaterImpulseVec *vec, const K22WaterImpulse *value);
void K22_THISCALL CWaterSim_Step2DWaterRippleHeightfield(K22WaterSim *self, f32 dt);
void K22_THISCALL CWaterSim_AddWaterRippleContactImpulse(
    K22WaterSim *self,
    f32 damping_value,
    const K22Vec3f *world_pos);
void K22_THISCALL CWaterSim_DeserializeWaterRippleState(K22WaterSim *self, const u8 **stream_cursor);
void K22_THISCALL CWaterSim_ApplyImpulseToWaterRippleGrid(
    K22WaterSim *self,
    const K22Vec3f *impulse,
    const K22Vec3f *local_pos);

#endif /* K22_PHYSICS_WATER_SIM_OPS_H */

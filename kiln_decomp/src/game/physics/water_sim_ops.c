/* High-level 2D water ripple heightfield stepping, impulse injection, vector growth, and state serialization. */

#include "physics/water_sim_ops.h"
#include <stdlib.h>
#include <string.h>

static const void *const s_water_length_error_vtable[2] = {
    (const void *)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static const void *const s_water_length_error_throw_info[4] = {
    NULL,
    (const void *)CRT_FreeStdStringStorage,
    NULL,
    NULL
};

static void write_stream_bytes(u8 **stream_cursor, const void *src, size_t size_bytes)
{
    memcpy(*stream_cursor, src, size_bytes);
    *stream_cursor += size_bytes;
}

static void read_stream_bytes(const u8 **stream_cursor, void *dst, size_t size_bytes)
{
    memcpy(dst, *stream_cursor, size_bytes);
    *stream_cursor += size_bytes;
}

static s32 clamp_grid_index(s32 index, s32 limit)
{
    s32 upper = limit - 1;

    if (index < 0) {
        return 0;
    }
    if (index > upper) {
        return upper;
    }
    return index;
}

/* Computes the serialized byte count of a water ripple simulation object. */
s32 K22_THISCALL CWaterSim_CalcWaterRippleSerializeSize(const K22WaterSim *self)
{
    s32 header_bytes = CPhysicsOde_GetRigidBodyHeaderConstant45();
    s32 impulse_count = CWaterSim_GetWaterPin12VectorSize(&self->impulse_vec);
    s32 damping_count = CWaterSim_GetWaterPin12VectorSize(&self->damping_vec);
    s32 total_bytes = header_bytes + K22_WATER_SERIALIZE_FIXED_BYTES +
                      impulse_count * (s32)sizeof(K22WaterImpulse);

    return total_bytes + damping_count * (s32)sizeof(K22WaterImpulse);
}

/* Serializes water ripple grid parameters, impulse vector, and damping vector to stream_cursor. */
void K22_THISCALL CWaterSim_SerializeWaterRippleState(
    const K22WaterSim *self,
    u8 **stream_cursor)
{
    s32 impulse_count;
    s32 damping_count;
    s32 index;

    CPhysicsOde_SerializePhysicsColliderState(self, stream_cursor);
    write_stream_bytes(stream_cursor, &self->width, sizeof(self->width));
    write_stream_bytes(stream_cursor, &self->height, sizeof(self->height));
    write_stream_bytes(stream_cursor, &self->damping, sizeof(self->damping));
    write_stream_bytes(stream_cursor, &self->wave_speed_sq, sizeof(self->wave_speed_sq));
    write_stream_bytes(stream_cursor, &self->entity_id, sizeof(self->entity_id));
    write_stream_bytes(stream_cursor, &self->is_active, sizeof(self->is_active));

    impulse_count = CWaterSim_GetWaterPin12VectorSize(&self->impulse_vec);
    write_stream_bytes(stream_cursor, &impulse_count, sizeof(impulse_count));
    for (index = 0; index < impulse_count; index += 1) {
        write_stream_bytes(
            stream_cursor,
            &self->impulse_vec.begin[index],
            sizeof(K22WaterImpulse)
        );
    }

    damping_count = CWaterSim_GetWaterPin12VectorSize(&self->damping_vec);
    write_stream_bytes(stream_cursor, &damping_count, sizeof(damping_count));
    for (index = 0; index < damping_count; index += 1) {
        write_stream_bytes(
            stream_cursor,
            &self->damping_vec.begin[index],
            sizeof(K22WaterImpulse)
        );
    }
}

/* Allocates heightfield buffers for a water-capable entity collider and activates the simulation. */
u8 K22_THISCALL CWaterSim_InitWaterRippleGridBuffers(K22WaterSim *self)
{
    K22OdeColliderRecord *collider =
        (K22OdeColliderRecord *)CPhysicsOde_LookupRigidBodyByContextId(self);
    u32 grid_bytes;

    if (collider == NULL || collider->primary_proxy->lpVtbl->supports_water(collider->primary_proxy) == 0U) {
        return 0U;
    }

    CWaterSim_GetWaterGridResolution(collider->primary_proxy, &self->width, &self->height);
    if (self->width * self->height == 0) {
        return 0U;
    }

    grid_bytes = (u32)(self->width * self->height) * (u32)sizeof(f32);
    self->curr_height = (f32 *)crt_operator_new(grid_bytes);
    self->prev_height = (f32 *)crt_operator_new(grid_bytes);
    self->wave_deriv = (f32 *)crt_operator_new(grid_bytes);
    self->lpVtbl->set_active(self, 1U);

    if (collider->entity == NULL) {
        collider->entity =
            (K22WaterEntityView *)CWorldEntityMgr_ResolveEntityHandle(collider->entity_handle);
    }
    collider->entity->phys_body_id = self->lpVtbl->get_body_id(self);
    CWaterSim_ClearWaterRippleGrids(self);
    return 1U;
}

/* Throws an MSVC std::length_error exception for water impulse vector overflow. */
void CWaterSim_ThrowWaterVectorLengthError(void)
{
    K22StdString msg_str;
    K22StdLogicError exc;

    msg_str.res = K22_STD_STRING_SSO_INIT;
    msg_str.size = 0U;
    msg_str.storage.inline_buf[0] = '\0';
    CRT_StringAssignCharBuffer(&msg_str, "vector<T> too long", 18U);
    CRT_ConstructExceptionWithString(&exc, &msg_str);
    exc.vtable = s_water_length_error_vtable;
    crt_CxxThrowException_8(&exc, s_water_length_error_throw_info);
}

/* Ensures the water impulse vector has capacity for at least new_cap elements. */
void K22_THISCALL CWaterSim_ReserveWaterImpulseVector(K22WaterImpulseVec *vec, u32 new_cap)
{
    u32 current_cap = 0U;

    if (new_cap > K22_WATER_IMPULSE_VEC_MAX) {
        CWaterSim_ThrowWaterVectorLengthError();
    }
    if (vec->begin != NULL) {
        current_cap = (u32)(vec->cap_end - vec->begin);
    }
    if (current_cap < new_cap) {
        K22WaterImpulse *new_buf =
            (K22WaterImpulse *)crt_operator_new(new_cap * (u32)sizeof(K22WaterImpulse));
        s32 old_size = CWaterSim_GetWaterPin12VectorSize(vec);

        CWaterSim_UninitializedCopyWaterPin12VectorRange(vec->begin, vec->end, new_buf);
        if (vec->begin != NULL) {
            free(vec->begin);
        }
        vec->cap_end = new_buf + new_cap;
        vec->end = new_buf + old_size;
        vec->begin = new_buf;
    }
}

/* Inserts count copies of value before pos inside a 12-byte water impulse vector. */
void K22_THISCALL CWaterSim_InsertWaterPin12VectorRange(
    K22WaterImpulseVec *vec,
    K22WaterImpulse *pos,
    u32 count,
    const K22WaterImpulse *value)
{
    K22WaterImpulse item = *value;
    u32 current_cap = 0U;
    u32 current_size;

    if (count == 0U) {
        return;
    }

    if (vec->begin != NULL) {
        current_cap = (u32)(vec->cap_end - vec->begin);
    }
    current_size = (u32)CWaterSim_GetWaterPin12VectorSize(vec);
    if ((K22_WATER_IMPULSE_VEC_MAX - current_size) < count) {
        CWaterSim_ThrowWaterVectorLengthError();
    }

    if (current_cap < (current_size + count)) {
        u32 grown_cap = 0U;
        K22WaterImpulse *new_buf;
        K22WaterImpulse *mid_ptr;

        if (current_cap <= (K22_WATER_IMPULSE_VEC_MAX - (current_cap >> 1U))) {
            grown_cap = current_cap + (current_cap >> 1U);
        }
        if (grown_cap < (current_size + count)) {
            grown_cap = (u32)CWaterSim_GetWaterPin12VectorSize(vec) + count;
        }
        new_buf = (K22WaterImpulse *)crt_operator_new(grown_cap * (u32)sizeof(K22WaterImpulse));
        mid_ptr = CWaterSim_UninitializedCopyWaterPin12VectorRange(vec->begin, pos, new_buf);
        CWaterSim_FillNWaterPin12VectorRange(mid_ptr, count, &item);
        CWaterSim_UninitializedCopyWaterPin12VectorRange(pos, vec->end, mid_ptr + count);
        if (vec->begin != NULL) {
            free(vec->begin);
        }
        vec->cap_end = new_buf + grown_cap;
        vec->end = new_buf + current_size + count;
        vec->begin = new_buf;
        return;
    }

    if ((u32)(vec->end - pos) < count) {
        u32 tail_count = (u32)(vec->end - pos);

        CWaterSim_UninitializedCopyWaterPin12VectorRange(pos, vec->end, pos + count);
        CWaterSim_AppendNWaterPin12VectorRange(vec, vec->end, count - tail_count, &item);
        vec->end += count;
        CWaterSim_FillWaterPin12VectorRange(pos, vec->end - count, &item);
        return;
    }

    {
        K22WaterImpulse *old_end = vec->end;
        K22WaterImpulse *split_ptr = old_end - count;

        vec->end = CWaterSim_UninitializedCopyWaterPin12VectorRange(split_ptr, old_end, old_end);
        CWaterSim_CopyBackwardWaterPin12VectorRange(pos, split_ptr, old_end);
        CWaterSim_FillWaterPin12VectorRange(pos, pos + count, &item);
    }
}

/* Inserts one impulse element before pos and writes the resulting element iterator to out_iter. */
void K22_THISCALL CWaterSim_InsertWaterImpulseElement(
    K22WaterImpulseVec *vec,
    K22WaterImpulse **out_iter,
    K22WaterImpulse *pos,
    const K22WaterImpulse *value)
{
    ptrdiff_t offset = 0;

    if (CWaterSim_GetWaterPin12VectorSize(vec) != 0) {
        offset = pos - vec->begin;
    }
    CWaterSim_InsertWaterPin12VectorRange(vec, pos, 1U, value);
    *out_iter = vec->begin + offset;
}

/* Resizes the water impulse vector to new_size, filling new slots with fill_val or truncating. */
void K22_THISCALL CWaterSim_ResizeWaterImpulseVector(
    K22WaterImpulseVec *vec,
    u32 new_size,
    K22WaterImpulse fill_val)
{
    u32 current_size = (u32)CWaterSim_GetWaterPin12VectorSize(vec);

    if (current_size < new_size) {
        CWaterSim_InsertWaterPin12VectorRange(vec, vec->end, new_size - current_size, &fill_val);
        return;
    }
    if (vec->begin != NULL && new_size < current_size) {
        K22WaterImpulse *new_end = vec->begin + new_size;

        if (new_end != vec->end) {
            vec->end = CWaterSim_CopyWaterPin12VectorRange(vec->end, vec->end, new_end);
        }
    }
}

/* Appends an impulse element to the end of a water impulse vector. */
void K22_THISCALL CWaterSim_PushBackWaterImpulse(
    K22WaterImpulseVec *vec,
    const K22WaterImpulse *value)
{
    u32 current_size = (u32)CWaterSim_GetWaterPin12VectorSize(vec);
    u32 current_cap = 0U;

    if (vec->begin != NULL) {
        current_cap = (u32)(vec->cap_end - vec->begin);
    }
    if (vec->begin == NULL || current_cap <= current_size) {
        K22WaterImpulse *inserted = NULL;

        CWaterSim_InsertWaterImpulseElement(vec, &inserted, vec->end, value);
        return;
    }

    CWaterSim_FillNWaterPin12VectorRange(vec->end, 1U, value);
    vec->end += 1;
}

/* Advances the 2D water ripple heightfield by one simulation step and updates mesh vertices. */
void K22_THISCALL CWaterSim_Step2DWaterRippleHeightfield(K22WaterSim *self, f32 delta_time)
{
    f32 half_dt = delta_time * K22_WATER_HALF_STEP_SCALE;
    const K22OdeColliderRecord *collider =
        (const K22OdeColliderRecord *)CPhysicsOde_LookupRigidBodyByContextId(self);
    K22WaterMeshProxy *mesh_proxy = collider->primary_proxy;
    f32 damping_dt;
    f32 inv_denom;
    f32 two_minus_damp;
    f32 wave_coeff;
    s32 cell_count;
    s32 index;
    s32 impulse_count;
    s32 damping_count;
    K22WaterImpulse zero_impulse;

    if (CWaterSim_EvaluateWaterRippleWaveNeighborhood(self) == 0U) {
        s32 idle_count = self->idle_frames + 1;

        if (idle_count > K22_WATER_MAX_IDLE_FRAMES) {
            idle_count = K22_WATER_MAX_IDLE_FRAMES;
        }
        self->idle_frames = idle_count;
        if (idle_count >= K22_WATER_MAX_IDLE_FRAMES) {
            self->lpVtbl->set_active(self, 0U);
            CWaterSim_ClearWaterRippleGrids(self);
            CWaterSim_UpdateWaterMeshVerticesFromRippleGrid(mesh_proxy, self->curr_height);
            return;
        }
    }

    damping_dt = half_dt * self->damping;
    inv_denom = (f32)(1.0 / ((f64)damping_dt + 1.0));
    two_minus_damp = (f32)(2.0 - (f64)damping_dt);
    wave_coeff = half_dt * self->wave_speed_sq * half_dt;
    cell_count = self->width * self->height;

    for (index = 0; index < cell_count; index += 1) {
        f32 prev_val = self->curr_height[index];

        self->curr_height[index] =
            ((prev_val * two_minus_damp - self->prev_height[index]) -
             wave_coeff * self->wave_deriv[index]) * inv_denom;
        self->prev_height[index] = prev_val;
    }

    impulse_count = CWaterSim_GetWaterPin12VectorSize(&self->impulse_vec);
    for (index = 0; index < impulse_count; index += 1) {
        const K22WaterImpulse *item = &self->impulse_vec.begin[index];
        s32 cell_idx = item->grid_y * self->width + item->grid_x;

        self->curr_height[cell_idx] += item->strength;
    }

    zero_impulse.grid_x = 0;
    zero_impulse.grid_y = 0;
    zero_impulse.strength = 0.0f;
    CWaterSim_ResizeWaterImpulseVector(&self->impulse_vec, 0U, zero_impulse);

    damping_count = CWaterSim_GetWaterPin12VectorSize(&self->damping_vec);
    for (index = 0; index < damping_count; index += 1) {
        const K22WaterImpulse *item = &self->damping_vec.begin[index];
        s32 cell_idx = item->grid_y * self->width + item->grid_x;

        self->curr_height[cell_idx] = (1.0f - item->strength) * self->curr_height[cell_idx];
    }

    CWaterSim_UpdateWaterMeshVerticesFromRippleGrid(mesh_proxy, self->curr_height);
}

/* Adds or clears a localized damping constraint entry at world_pos on the water ripple grid. */
void K22_THISCALL CWaterSim_AddWaterRippleContactImpulse(
    K22WaterSim *self,
    f32 damping_value,
    const K22Vec3f *world_pos)
{
    const K22OdeColliderRecord *collider =
        (const K22OdeColliderRecord *)CPhysicsOde_FindColliderByEntityId(self->entity_id);
    K22WaterMeshProxy *proxy;
    K22Vec3f local_pos;
    K22WaterImpulse entry;
    f32 clamped_strength;

    if (collider->use_primary == 0U) {
        proxy = collider->secondary_proxy;
    } else {
        proxy = collider->primary_proxy;
    }
    proxy->lpVtbl->world_to_local(proxy, &local_pos, world_pos);

    if (damping_value < K22_WATER_DAMPING_MIN) {
        K22WaterImpulse zero_impulse;

        zero_impulse.grid_x = 0;
        zero_impulse.grid_y = 0;
        zero_impulse.strength = 0.0f;
        CWaterSim_ResizeWaterImpulseVector(&self->damping_vec, 0U, zero_impulse);
        return;
    }

    if (damping_value > K22_WATER_DAMPING_MAX) {
        clamped_strength = K22_WATER_DAMPING_MAX;
    } else {
        clamped_strength = damping_value;
    }

    collider = (const K22OdeColliderRecord *)CPhysicsOde_FindColliderByEntityId(self->entity_id);
    CWaterSim_ClampWorldPosToWaterRippleGrid(
        collider->primary_proxy,
        world_pos,
        &entry.grid_x,
        &entry.grid_y
    );
    entry.strength = clamped_strength;
    CWaterSim_PushBackWaterImpulse(&self->damping_vec, &entry);
}

/* Deserializes water ripple parameters, impulse/damping vectors, and reinitializes grid buffers. */
void K22_THISCALL CWaterSim_DeserializeWaterRippleState(
    K22WaterSim *self,
    const u8 **stream_cursor)
{
    s32 impulse_count = 0;
    s32 damping_count = 0;
    s32 index;
    K22WaterImpulse item;

    CPhysicsOde_DeserializeOdeBodyHeader(self, stream_cursor);
    read_stream_bytes(stream_cursor, &self->width, sizeof(self->width));
    read_stream_bytes(stream_cursor, &self->height, sizeof(self->height));
    read_stream_bytes(stream_cursor, &self->damping, sizeof(self->damping));
    read_stream_bytes(stream_cursor, &self->wave_speed_sq, sizeof(self->wave_speed_sq));
    read_stream_bytes(stream_cursor, &self->entity_id, sizeof(self->entity_id));
    read_stream_bytes(stream_cursor, &self->is_active, sizeof(self->is_active));

    read_stream_bytes(stream_cursor, &impulse_count, sizeof(impulse_count));
    CWaterSim_ReserveWaterImpulseVector(&self->impulse_vec, (u32)impulse_count);
    for (index = 0; index < impulse_count; index += 1) {
        read_stream_bytes(stream_cursor, &item, sizeof(item));
        CWaterSim_PushBackWaterImpulse(&self->impulse_vec, &item);
    }

    read_stream_bytes(stream_cursor, &damping_count, sizeof(damping_count));
    CWaterSim_ReserveWaterImpulseVector(&self->damping_vec, (u32)damping_count);
    for (index = 0; index < damping_count; index += 1) {
        read_stream_bytes(stream_cursor, &item, sizeof(item));
        CWaterSim_PushBackWaterImpulse(&self->damping_vec, &item);
    }

    CWaterSim_InitWaterRippleGridBuffers(self);
}

/* Activates the water simulation and queues a 5-point cross impulse at local_pos. */
void K22_THISCALL CWaterSim_ApplyImpulseToWaterRippleGrid(
    K22WaterSim *self,
    const K22Vec3f *impulse,
    const K22Vec3f *local_pos)
{
    f32 strength = impulse->z;
    f32 neighbor_strength;
    const K22OdeColliderRecord *collider;
    s32 center_x = 0;
    s32 center_y = 0;
    K22WaterImpulse entry;

    self->lpVtbl->set_active(self, 1U);

    if (strength < K22_WATER_IMPULSE_MIN) {
        strength = K22_WATER_IMPULSE_MIN;
    } else if (strength > K22_WATER_IMPULSE_MAX) {
        strength = K22_WATER_IMPULSE_MAX;
    }

    collider = (const K22OdeColliderRecord *)CPhysicsOde_LookupRigidBodyByContextId(self);
    CWaterSim_ClampWorldPosToWaterRippleGrid(
        collider->primary_proxy,
        local_pos,
        &center_x,
        &center_y
    );

    entry.grid_x = center_x;
    entry.grid_y = center_y;
    entry.strength = strength;
    CWaterSim_PushBackWaterImpulse(&self->impulse_vec, &entry);

    neighbor_strength = strength * K22_WATER_NEIGHBOR_FALLOFF;

    entry.grid_x = center_x;
    entry.grid_y = clamp_grid_index(center_y - 1, self->height);
    entry.strength = neighbor_strength;
    CWaterSim_PushBackWaterImpulse(&self->impulse_vec, &entry);

    entry.grid_x = clamp_grid_index(center_x - 1, self->width);
    entry.grid_y = center_y;
    entry.strength = neighbor_strength;
    CWaterSim_PushBackWaterImpulse(&self->impulse_vec, &entry);

    entry.grid_x = clamp_grid_index(center_x + 1, self->width);
    entry.grid_y = center_y;
    entry.strength = neighbor_strength;
    CWaterSim_PushBackWaterImpulse(&self->impulse_vec, &entry);

    entry.grid_x = center_x;
    entry.grid_y = clamp_grid_index(center_y + 1, self->height);
    entry.strength = neighbor_strength;
    CWaterSim_PushBackWaterImpulse(&self->impulse_vec, &entry);
}

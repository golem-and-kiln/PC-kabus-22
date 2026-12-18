/* Core 2D water ripple simulation lifecycle, impulse vector primitives, wave stencil evaluation, and mesh vertex sync. */

#include "physics/water_sim_core.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const f32 s_wave_kernel[K22_WATER_KERNEL_SIZE][K22_WATER_KERNEL_SIZE] = {
    {  1.0f,       0.678277f,  0.156421f, -0.065327f, -0.064448f, -0.031433f, -0.014957f },
    {  0.678277f,  0.444565f,  0.072258f, -0.073775f, -0.059965f, -0.029073f, -0.014159f },
    {  0.156421f,  0.072258f, -0.049939f, -0.075938f, -0.047263f, -0.023277f, -0.012145f },
    { -0.065327f, -0.073775f, -0.075938f, -0.055537f, -0.031433f, -0.016790f, -0.009704f },
    { -0.064448f, -0.059965f, -0.047263f, -0.031433f, -0.019007f, -0.011578f, -0.007456f },
    { -0.031433f, -0.029073f, -0.023277f, -0.016790f, -0.011578f, -0.007999f, -0.005641f },
    { -0.014957f, -0.014159f, -0.012145f, -0.009704f, -0.007456f, -0.005641f, -0.004262f }
};

static void K22_THISCALL water_sim_set_active(K22WaterSim *self, u8 active)
{
    self->is_active = active;
    if (active != 0U) {
        self->idle_frames = 0;
    }
}

static u32 K22_THISCALL water_sim_get_body_id(const K22WaterSim *self)
{
    return self->sim_id;
}

static const K22WaterSimVtbl s_rigid_body_base_vtable = { 0 };

static const K22WaterSimVtbl s_water_sim_vtable = {
    CWaterSim_ScalarDeletingDtor_WaterSimulation,
    NULL,
    CWaterSim_UpdateWaterSurfaceContactPoint,
    CWaterSim_ApplyImpulseToWaterRippleGrid,
    { NULL },
    water_sim_set_active,
    { NULL },
    CWaterSim_CalcWaterRippleSerializeSize,
    CWaterSim_SerializeWaterRippleState,
    CWaterSim_DeserializeWaterRippleState,
    water_sim_get_body_id
};

static s32 clamp_grid_coord(s32 coord, s32 max_exclusive)
{
    s32 upper = max_exclusive - 1;

    if (coord < 0) {
        return 0;
    }
    if (coord > upper) {
        return upper;
    }
    return coord;
}

/* Exception cleanup handler for InsertWaterPin12VectorRange: frees buffer and rethrows. */
void CWaterSim_CatchInsertWaterPin12Vector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Exception cleanup handler for ReserveWaterImpulseVector: frees buffer and rethrows. */
void CWaterSim_CatchReserveWaterImpulseVector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Releases heightfield grid buffers and impulse/damping vectors owned by a water simulation. */
void K22_THISCALL CWaterSim_DestroyWaterSimulation(K22WaterSim *self)
{
    self->lpVtbl = &s_water_sim_vtable;
    free(self->curr_height);
    free(self->prev_height);
    free(self->wave_deriv);
    if (self->damping_vec.begin != NULL) {
        free(self->damping_vec.begin);
    }
    self->damping_vec.begin = NULL;
    self->damping_vec.end = NULL;
    self->damping_vec.cap_end = NULL;
    if (self->impulse_vec.begin != NULL) {
        free(self->impulse_vec.begin);
    }
    self->impulse_vec.begin = NULL;
    self->impulse_vec.end = NULL;
    self->impulse_vec.cap_end = NULL;
    self->lpVtbl = &s_rigid_body_base_vtable;
}

/* Returns the element count of a 12-byte water impulse vector. */
s32 K22_THISCALL CWaterSim_GetWaterPin12VectorSize(const K22WaterImpulseVec *vec)
{
    if (vec->begin == NULL) {
        return 0;
    }
    return (s32)(vec->end - vec->begin);
}

/* Queries the water mesh grid dimensions from the entity model header. */
void K22_THISCALL CWaterSim_GetWaterGridResolution(
    K22WaterMeshProxy *proxy,
    s32 *out_width,
    s32 *out_height)
{
    K22WaterEntityView *entity = proxy->lpVtbl->get_entity(proxy);
    const K22WaterModelData *model_data = entity->asset->model_data;

    *out_width = model_data->grid_width;
    *out_height = model_data->grid_height;
}

/* Fills [first, last) with copies of the 12-byte impulse element. */
void CWaterSim_FillWaterPin12VectorRange(
    K22WaterImpulse *first,
    K22WaterImpulse *last,
    const K22WaterImpulse *value)
{
    while (first != last) {
        *first = *value;
        first += 1;
    }
}

/* Copies [first, last) forward to dst and returns the updated destination end pointer. */
K22WaterImpulse *CWaterSim_CopyWaterPin12VectorRange(
    const K22WaterImpulse *first,
    const K22WaterImpulse *last,
    K22WaterImpulse *dst)
{
    while (first != last) {
        *dst = *first;
        first += 1;
        dst += 1;
    }
    return dst;
}

/* Copies [first, last) backward so it ends at dst_end and returns the new start pointer. */
K22WaterImpulse *CWaterSim_CopyBackwardWaterPin12VectorRange(
    const K22WaterImpulse *first,
    const K22WaterImpulse *last,
    K22WaterImpulse *dst_end)
{
    while (first != last) {
        last -= 1;
        dst_end -= 1;
        *dst_end = *last;
    }
    return dst_end;
}

/* Writes count copies of value starting at dst when dst is non-NULL. */
void CWaterSim_FillNWaterPin12VectorRange(
    K22WaterImpulse *dst,
    u32 count,
    const K22WaterImpulse *value)
{
    while (count != 0U) {
        if (dst != NULL) {
            *dst = *value;
        }
        dst += 1;
        count -= 1U;
    }
}

/* Copies [first, last) into uninitialized storage starting at dst when dst is non-NULL. */
K22WaterImpulse *CWaterSim_UninitializedCopyWaterPin12VectorRange(
    const K22WaterImpulse *first,
    const K22WaterImpulse *last,
    K22WaterImpulse *dst)
{
    while (first != last) {
        if (dst != NULL) {
            *dst = *first;
        }
        first += 1;
        dst += 1;
    }
    return dst;
}

/* Zeroes the current, previous, and wave-derivative heightfield buffers. */
void K22_THISCALL CWaterSim_ClearWaterRippleGrids(K22WaterSim *self)
{
    size_t byte_count = (size_t)self->width * (size_t)self->height * sizeof(f32);

    memset(self->curr_height, 0, byte_count);
    memset(self->prev_height, 0, byte_count);
    memset(self->wave_deriv, 0, byte_count);
}

/* Writes simulated ripple heights into the water entity's mesh vertex Z coordinates and marks it dirty. */
void K22_THISCALL CWaterSim_UpdateWaterMeshVerticesFromRippleGrid(
    K22WaterMeshProxy *proxy,
    const f32 *heights)
{
    K22WaterEntityView *entity = proxy->lpVtbl->get_entity(proxy);
    const K22WaterModelData *model_data = entity->asset->model_data;
    s32 frame_byte_offset =
        model_data->frame_stride * proxy->frame_index + model_data->first_frame_offset;
    u8 *frame_base = (u8 *)model_data + frame_byte_offset;
    f32 *vertex_z_ptr = (f32 *)(frame_base + K22_WATER_FRAME_HEADER_BYTES + K22_WATER_VERT_Z_OFFSET_BYTES);
    s32 index;

    for (index = 0; index < proxy->lpVtbl->get_vertex_count(proxy); index += 1) {
        *vertex_z_ptr = heights[index] * proxy->cell_size;
        vertex_z_ptr += K22_WATER_MESH_VERTEX_STRIDE_F32;
    }

    entity = proxy->lpVtbl->get_entity_alt(proxy);
    entity->asset->flags |= K22_WATER_ASSET_DYNAMIC_DIRTY;
}

/* Constructs a water ripple simulator object bound to entity_id with default wave parameters. */
K22WaterSim *K22_THISCALL CWaterSim_ConstructWaterRippleSimulator(K22WaterSim *self, u32 entity_id)
{
    self->lpVtbl = &s_rigid_body_base_vtable;
    self->sim_id = g_phys_state_1;
    g_phys_state_1 += 1U;
    self->bound_a = K22_WATER_FLT_MAX;
    self->bound_b = K22_WATER_FLT_MAX;
    self->body_type = 1;
    self->restitution = K22_WATER_DEFAULT_RESTITUTION;
    self->friction = 0.0f;
    self->lpVtbl = &s_water_sim_vtable;
    self->damping = K22_WATER_DEFAULT_DAMPING;
    self->wave_speed_sq = K22_WATER_DEFAULT_WAVE_SPEED_SQ;
    self->impulse_vec.begin = NULL;
    self->impulse_vec.end = NULL;
    self->impulse_vec.cap_end = NULL;
    self->damping_vec.begin = NULL;
    self->damping_vec.end = NULL;
    self->damping_vec.cap_end = NULL;
    self->curr_height = NULL;
    self->prev_height = NULL;
    self->wave_deriv = NULL;
    self->entity_id = entity_id;
    return self;
}

/* Maps a local-space position onto clamped 2D water ripple grid coordinates. */
void K22_THISCALL CWaterSim_ClampWorldPosToWaterRippleGrid(
    K22WaterMeshProxy *proxy,
    const K22Vec3f *world_pos,
    s32 *out_x,
    s32 *out_y)
{
    const K22Aabb *bounds_a = proxy->lpVtbl->get_bounds(proxy);
    const K22Aabb *bounds_b = proxy->lpVtbl->get_bounds(proxy);
    const K22Vec3f *origin = proxy->lpVtbl->get_origin(proxy);
    f32 local_x = (world_pos->x - origin->x) - bounds_b->min.x;
    f32 local_y = -((world_pos->y - origin->y) - bounds_a->max.y);
    f32 half_cell = proxy->cell_size * 0.5f;
    K22WaterEntityView *entity;
    const K22WaterModelData *model_data;

    local_x += half_cell;
    local_y += half_cell;
    *out_x = (s32)(local_x / proxy->cell_size);
    *out_y = (s32)(local_y / proxy->cell_size);

    entity = proxy->lpVtbl->get_entity(proxy);
    model_data = entity->asset->model_data;
    *out_x = clamp_grid_coord(*out_x, model_data->grid_width);
    *out_y = clamp_grid_coord(*out_y, model_data->grid_height);
}

/* Evaluates the 7x7 symmetric wave convolution stencil across the heightfield and reports activity. */
u8 K22_THISCALL CWaterSim_EvaluateWaterRippleWaveNeighborhood(K22WaterSim *self)
{
    u8 has_wave = 0U;
    s32 width = self->width;
    s32 height = self->height;
    s32 padded_w = width + K22_WATER_PAD_MARGIN;
    s32 padded_h = height + K22_WATER_PAD_MARGIN;
    f32 *padded;
    s32 row;
    s32 col;
    s32 cell_index;

    if (CWaterSim_GetWaterPin12VectorSize(&self->impulse_vec) != 0) {
        has_wave = 1U;
    }

    padded = (f32 *)calloc((size_t)padded_w * (size_t)padded_h, sizeof(f32));
    if (padded == NULL) {
        return has_wave;
    }

    for (row = 0; row < height; row += 1) {
        memcpy(
            padded + (row + K22_WATER_KERNEL_RADIUS) * padded_w + K22_WATER_KERNEL_RADIUS,
            self->curr_height + row * width,
            (size_t)width * sizeof(f32)
        );
    }

    cell_index = 0;
    for (row = 0; row < height; row += 1) {
        s32 center_y = row + K22_WATER_KERNEL_RADIUS;

        for (col = 0; col < width; col += 1) {
            s32 center_x = col + K22_WATER_KERNEL_RADIUS;
            f32 wave_sum = padded[center_y * padded_w + center_x];
            s32 dist;
            s32 step_y;

            for (dist = 1; dist <= K22_WATER_KERNEL_RADIUS; dist += 1) {
                f32 axis_sum =
                    padded[center_y * padded_w + (center_x - dist)] +
                    padded[center_y * padded_w + (center_x + dist)] +
                    padded[(center_y - dist) * padded_w + center_x] +
                    padded[(center_y + dist) * padded_w + center_x];
                f32 diag_sum =
                    padded[(center_y - dist) * padded_w + (center_x - dist)] +
                    padded[(center_y - dist) * padded_w + (center_x + dist)] +
                    padded[(center_y + dist) * padded_w + (center_x - dist)] +
                    padded[(center_y + dist) * padded_w + (center_x + dist)];

                wave_sum += axis_sum * s_wave_kernel[0][dist];
                wave_sum += diag_sum * s_wave_kernel[dist][dist];
            }

            for (step_y = 1; step_y < K22_WATER_KERNEL_RADIUS; step_y += 1) {
                s32 step_x;

                for (step_x = step_y + 1; step_x <= K22_WATER_KERNEL_RADIUS; step_x += 1) {
                    f32 octant_sum =
                        padded[(center_y + step_y) * padded_w + (center_x + step_x)] +
                        padded[(center_y + step_y) * padded_w + (center_x - step_x)] +
                        padded[(center_y - step_y) * padded_w + (center_x + step_x)] +
                        padded[(center_y - step_y) * padded_w + (center_x - step_x)] +
                        padded[(center_y + step_x) * padded_w + (center_x + step_y)] +
                        padded[(center_y + step_x) * padded_w + (center_x - step_y)] +
                        padded[(center_y - step_x) * padded_w + (center_x + step_y)] +
                        padded[(center_y - step_x) * padded_w + (center_x - step_y)];

                    wave_sum += octant_sum * s_wave_kernel[step_y][step_x];
                }
            }

            if (has_wave == 0U) {
                f32 delta = self->wave_deriv[cell_index] - wave_sum;

                if (fabs((f64)delta) > (f64)K22_WATER_WAVE_EPSILON) {
                    has_wave = 1U;
                }
            }

            self->wave_deriv[cell_index] = wave_sum;
            cell_index += 1;
        }
    }

    free(padded);
    return has_wave;
}

/* Scalar deleting destructor for CWaterSim instances. */
void *K22_THISCALL CWaterSim_ScalarDeletingDtor_WaterSimulation(K22WaterSim *self, u8 flags)
{
    CWaterSim_DestroyWaterSimulation(self);
    if ((flags & K22_WATER_SCALAR_DTOR_FREE_BIT) != 0U) {
        free(self);
    }
    return self;
}

/* Appends count copies of value starting at dst and returns the updated end pointer. */
K22WaterImpulse *K22_THISCALL CWaterSim_AppendNWaterPin12VectorRange(
    K22WaterImpulseVec *vec,
    K22WaterImpulse *dst,
    u32 count,
    const K22WaterImpulse *value)
{
    (void)vec;
    CWaterSim_FillNWaterPin12VectorRange(dst, count, value);
    return dst + count;
}

/* Transforms a world-space contact position into water-local space and dispatches an impulse. */
void K22_THISCALL CWaterSim_UpdateWaterSurfaceContactPoint(
    K22WaterSim *self,
    const K22Vec3f *impulse,
    const K22Vec3f *world_pos)
{
    const K22OdeColliderRecord *collider =
        (const K22OdeColliderRecord *)CPhysicsOde_FindColliderByEntityId(self->entity_id);
    K22WaterMeshProxy *proxy;
    K22Vec3f local_pos;

    if (collider->use_primary == 0U) {
        proxy = collider->secondary_proxy;
    } else {
        proxy = collider->primary_proxy;
    }
    proxy->lpVtbl->world_to_local(proxy, &local_pos, world_pos);
    self->lpVtbl->apply_impulse(self, impulse, &local_pos);
}

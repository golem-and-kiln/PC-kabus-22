/* 3D vector arithmetic, AABB extent calculation, coordinate projection, and reflection helpers. */

#include "math/vector_aabb.h"
#include <math.h>
#include <string.h>

static f32 read_state_bits_f32(u32 state_bits)
{
    f32 result = 0.0f;

    memcpy(&result, &state_bits, sizeof(result));
    return result;
}

void CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale)
{
    dst->x = scale * src->x;
    dst->y = scale * src->y;
    dst->z = scale * src->z;
}

void CMath_Vec3Negate(const K22Vec3f *src, K22Vec3f *dst)
{
    f32 neg_x = -src->x;
    f32 neg_y = -src->y;
    f32 neg_z = -src->z;

    dst->x = neg_x;
    dst->y = neg_y;
    dst->z = neg_z;
}

void CMath_ComputeAABBExtents(const K22Aabb *bounds, K22Vec3f *out_extents)
{
    f32 extent_x = bounds->max.x - bounds->min.x;
    f32 extent_y = bounds->max.y - bounds->min.y;
    f32 extent_z = bounds->max.z - bounds->min.z;

    out_extents->x = extent_x;
    out_extents->y = extent_y;
    out_extents->z = extent_z;
}

void CMath_Vec3Scale(K22Vec3f *dst, const K22Vec3f *src, f32 scale)
{
    f32 scaled_x = scale * src->x;
    f32 scaled_y = scale * src->y;
    f32 scaled_z = scale * src->z;

    dst->x = scaled_x;
    dst->y = scaled_y;
    dst->z = scaled_z;
}

void CMath_Vec3Add(K22Vec3f *dst, const K22Vec3f *vec_a, const K22Vec3f *vec_b)
{
    f32 sum_x = vec_a->x + vec_b->x;
    f32 sum_y = vec_a->y + vec_b->y;
    f32 sum_z = vec_a->z + vec_b->z;

    dst->x = sum_x;
    dst->y = sum_y;
    dst->z = sum_z;
}

bool CMath_IsVectorNearlyZero(const K22Vec3f *vec)
{
    if (fabsf(vec->x) <= MATH_VEC_NEAR_ZERO_EPSILON &&
        fabsf(vec->y) <= MATH_VEC_NEAR_ZERO_EPSILON &&
        fabsf(vec->z) <= MATH_VEC_NEAR_ZERO_EPSILON) {
        return true;
    }
    return false;
}

void CMath_ScaleVectorToLength(K22Vec3f *vec, f32 target_len)
{
    f32 length = sqrtf(vec->x * vec->x + vec->y * vec->y + vec->z * vec->z);

    if (length != 0.0f) {
        f32 scale_factor = target_len / length;
        vec->x *= scale_factor;
        vec->y *= scale_factor;
        vec->z *= scale_factor;
    }
}

bool CMath_Vector3IsEqualWithinEpsilon(const K22Vec3f *vec_a, const K22Vec3f *vec_b, const f32 *epsilon)
{
    f32 limit = *epsilon;

    if (fabsf(vec_b->x - vec_a->x) <= limit &&
        fabsf(vec_b->y - vec_a->y) <= limit &&
        fabsf(vec_b->z - vec_a->z) <= limit) {
        return true;
    }
    return false;
}

K22Vec3f *CMath_Vector3ProjectWithOffset(K22Vec3f *out_vec, const K22Vec3f *in_vec, const K22Vec3f *offset, const K22Mat4x4 *mat)
{
    K22Vec3f transformed;
    K22Mat4x4 offset_mat;
    K22Vec3f *transformed_ptr;

    offset_mat.m[0][0] = 1.0f;
    offset_mat.m[0][1] = 0.0f;
    offset_mat.m[0][2] = 0.0f;
    offset_mat.m[0][3] = offset->x;

    offset_mat.m[1][0] = 0.0f;
    offset_mat.m[1][1] = 1.0f;
    offset_mat.m[1][2] = 0.0f;
    offset_mat.m[1][3] = offset->y;

    offset_mat.m[2][0] = 0.0f;
    offset_mat.m[2][1] = 0.0f;
    offset_mat.m[2][2] = 1.0f;
    offset_mat.m[2][3] = offset->z;

    offset_mat.m[3][0] = 0.0f;
    offset_mat.m[3][1] = 0.0f;
    offset_mat.m[3][2] = 0.0f;
    offset_mat.m[3][3] = 1.0f;

    transformed_ptr = CMath_Vector3TransformCoord(&transformed, mat, in_vec);
    CMath_Vector3TransformCoord(out_vec, &offset_mat, transformed_ptr);
    return out_vec;
}

void CMath_ComputeReflectionVector(K22Vec3f *incident_dir, const K22Vec3f *surface_normal)
{
    K22Vec3f fallback_dir;
    K22Vec3f bounce_vec;
    f32 dot_scaled;

    if (incident_dir == NULL) {
        fallback_dir.x = read_state_bits_f32(g_bsp_state_17) - surface_normal->x;
        fallback_dir.y = read_state_bits_f32(g_bsp_state_18) - surface_normal->y;
        fallback_dir.z = read_state_bits_f32(g_bsp_state_19) - surface_normal->z;
        CMath_VecNormalize(&fallback_dir);
        incident_dir = &fallback_dir;
    }

    CMath_GenerateRandomVector(incident_dir, g_ack_normal);
    dot_scaled = (incident_dir->x * surface_normal->x +
                  incident_dir->y * surface_normal->y +
                  incident_dir->z * surface_normal->z) * MATH_REFLECTION_SCALE;
    CMath_VecScale(incident_dir, &bounce_vec, dot_scaled);

    bounce_vec.x += surface_normal->x;
    bounce_vec.y += surface_normal->y;
    bounce_vec.z += surface_normal->z;
    CMath_GenerateRandomVector(&bounce_vec, g_ack_bounce);
}

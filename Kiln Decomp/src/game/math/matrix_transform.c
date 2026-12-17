/* 3x3/3x4/4x4 matrix transforms, Euler-angle conversions, vector normalization, and octant quantization. */

#include "math/matrix_transform.h"
#include <math.h>
#include <string.h>

static f32 read_render_matrix_f32(u32 state_bits)
{
    f32 result = 0.0f;

    memcpy(&result, &state_bits, sizeof(result));
    return result;
}

void CMath_VecCrossProduct(const K22Vec3f *vec_a, const K22Vec3f *vec_b, K22Vec3f *out_cross)
{
    f32 cross_x = vec_b->z * vec_a->y - vec_a->z * vec_b->y;
    f32 cross_y = vec_a->z * vec_b->x - vec_a->x * vec_b->z;
    f32 cross_z = vec_a->x * vec_b->y - vec_b->x * vec_a->y;

    out_cross->x = cross_x;
    out_cross->y = cross_y;
    out_cross->z = cross_z;
}

void CMath_Convert3x3RotationTo4x3Matrix(const K22Mat3x3 *src_mat, K22Mat4x3 *dst_mat)
{
    s32 row;

    for (row = 0; row < 3; ++row) {
        dst_mat->m[row][0] = src_mat->m[row][0];
        dst_mat->m[row][1] = src_mat->m[row][1];
        dst_mat->m[row][2] = src_mat->m[row][2];
        dst_mat->m[row][3] = 0.0f;
    }
}

f32 CMath_CrossProduct2D(const K22Vec2f *origin, const K22Vec2f *point_b, const K22Vec2f *point_c)
{
    f32 cross_z = (point_b->x - origin->x) * (point_c->y - origin->y) -
                  (point_c->x - origin->x) * (point_b->y - origin->y);

    if (fabsf(cross_z - 0.0f) > MATH_MAT_EPSILON) {
        return cross_z;
    }
    return 0.0f;
}

K22TaggedMat3x3 *CMath_Matrix3x3Transpose(const K22TaggedMat3x3 *src_mat, K22TaggedMat3x3 *dst_mat)
{
    f32 elem_00 = src_mat->mat.m[0][0];
    f32 elem_01 = src_mat->mat.m[0][1];
    f32 elem_02 = src_mat->mat.m[0][2];
    f32 elem_10 = src_mat->mat.m[1][0];
    f32 elem_11 = src_mat->mat.m[1][1];
    f32 elem_12 = src_mat->mat.m[1][2];
    f32 elem_20 = src_mat->mat.m[2][0];
    f32 elem_21 = src_mat->mat.m[2][1];
    f32 elem_22 = src_mat->mat.m[2][2];

    dst_mat->mat.m[0][0] = elem_00;
    dst_mat->mat.m[0][1] = elem_10;
    dst_mat->mat.m[0][2] = elem_20;
    dst_mat->mat.m[1][0] = elem_01;
    dst_mat->mat.m[1][1] = elem_11;
    dst_mat->mat.m[1][2] = elem_21;
    dst_mat->mat.m[2][0] = elem_02;
    dst_mat->mat.m[2][1] = elem_12;
    dst_mat->mat.m[2][2] = elem_22;
    dst_mat->is_dirty = 0;

    return dst_mat;
}

void CMath_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec)
{
    f32 out_x = in_vec->x * mat->m[0][0] + in_vec->y * mat->m[0][1] + in_vec->z * mat->m[0][2];
    f32 out_y = in_vec->x * mat->m[1][0] + in_vec->y * mat->m[1][1] + in_vec->z * mat->m[1][2];
    f32 out_z = in_vec->x * mat->m[2][0] + in_vec->y * mat->m[2][1] + in_vec->z * mat->m[2][2];

    out_vec->x = out_x;
    out_vec->y = out_y;
    out_vec->z = out_z;
}

void CMath_TransformVectorToViewSpace(const K22Vec3f *world_vec, K22Vec3f *view_vec)
{
    f32 r00 = read_render_matrix_f32(g_ren_state_134);
    f32 r01 = read_render_matrix_f32(g_ren_state_135);
    f32 r02 = read_render_matrix_f32(g_ren_state_136);
    f32 r10 = read_render_matrix_f32(g_ren_state_137);
    f32 r11 = read_render_matrix_f32(g_ren_state_138);
    f32 r12 = read_render_matrix_f32(g_ren_state_139);
    f32 r20 = read_render_matrix_f32(g_ren_state_140);
    f32 r21 = read_render_matrix_f32(g_ren_state_141);
    f32 r22 = read_render_matrix_f32(g_ren_state_142);

    f32 out_z = world_vec->z * r02 + world_vec->y * r01 + world_vec->x * r00;
    f32 out_y = world_vec->z * r22 + world_vec->y * r21 + world_vec->x * r20;
    f32 out_x = world_vec->z * r12 + world_vec->y * r11 + world_vec->x * r10;

    view_vec->z = out_z;
    view_vec->y = out_y;
    view_vec->x = -out_x;
}

void CMath_TransformVectorToWorldSpace(K22Vec3f *view_vec, K22Vec3f *world_vec)
{
    f32 r00 = read_render_matrix_f32(g_ren_state_134);
    f32 r01 = read_render_matrix_f32(g_ren_state_135);
    f32 r02 = read_render_matrix_f32(g_ren_state_136);
    f32 r10 = read_render_matrix_f32(g_ren_state_137);
    f32 r11 = read_render_matrix_f32(g_ren_state_138);
    f32 r12 = read_render_matrix_f32(g_ren_state_139);
    f32 r20 = read_render_matrix_f32(g_ren_state_140);
    f32 r21 = read_render_matrix_f32(g_ren_state_141);
    f32 r22 = read_render_matrix_f32(g_ren_state_142);
    f32 out_x;
    f32 out_y;
    f32 out_z;

    view_vec->x = -view_vec->x;
    out_z = view_vec->z * r02 + view_vec->y * r22 + view_vec->x * r12;
    out_y = view_vec->z * r01 + view_vec->y * r21 + view_vec->x * r11;
    out_x = view_vec->z * r00 + view_vec->y * r20 + view_vec->x * r10;

    world_vec->z = out_z;
    world_vec->y = out_y;
    world_vec->x = out_x;
    view_vec->x = -view_vec->x;
}

K22Vec3f *CMath_Vector3TransformCoord(K22Vec3f *out_vec, const K22Mat4x4 *mat, const K22Vec3f *in_vec)
{
    f32 inv_w = 1.0f / (mat->m[3][0] * in_vec->x +
                        mat->m[3][1] * in_vec->y +
                        mat->m[3][2] * in_vec->z +
                        mat->m[3][3]);
    f32 out_z = (mat->m[2][0] * in_vec->x + mat->m[2][1] * in_vec->y + mat->m[2][2] * in_vec->z + mat->m[2][3]) * inv_w;
    f32 out_y = (mat->m[1][0] * in_vec->x + mat->m[1][1] * in_vec->y + mat->m[1][2] * in_vec->z + mat->m[1][3]) * inv_w;
    f32 out_x = (mat->m[0][0] * in_vec->x + mat->m[0][1] * in_vec->y + mat->m[0][2] * in_vec->z + mat->m[0][3]) * inv_w;

    out_vec->x = out_x;
    out_vec->y = out_y;
    out_vec->z = out_z;
    return out_vec;
}

void CMath_Matrix3x3ToEulerAngles(const K22Mat3x3 *mat, f32 *out_pan, f32 *out_tilt, f32 *out_roll)
{
    f32 horiz_len;

    *out_roll = (f32)((f64)atan2f(mat->m[2][1], mat->m[2][2]) * MATH_MAT_RAD_TO_DEG);
    horiz_len = sqrtf(mat->m[1][0] * mat->m[1][0] + mat->m[0][0] * mat->m[0][0]);
    *out_tilt = (f32)((f64)atan2f(mat->m[2][0], horiz_len) * MATH_MAT_RAD_TO_DEG);
    *out_pan = (f32)((f64)atan2f(mat->m[1][0], mat->m[0][0]) * MATH_MAT_RAD_TO_DEG);
}

void CMath_MultiplyMatrix3x4(const K22Mat4x3 *lhs, const K22Mat4x3 *rhs, K22Mat4x3 *out_mat)
{
    K22Mat4x3 product;
    s32 row;
    s32 col;

    for (row = 0; row < 3; ++row) {
        for (col = 0; col < 3; ++col) {
            product.m[row][col] = lhs->m[row][0] * rhs->m[0][col] +
                                  lhs->m[row][1] * rhs->m[1][col] +
                                  lhs->m[row][2] * rhs->m[2][col];
        }
        product.m[row][3] = lhs->m[row][0] * rhs->m[0][3] +
                            lhs->m[row][1] * rhs->m[1][3] +
                            lhs->m[row][2] * rhs->m[2][3] +
                            lhs->m[row][3];
    }

    *out_mat = product;
}

f32 CMath_NormalizeVector3(K22Vec3f *vec)
{
    f32 length = sqrtf(vec->z * vec->z + vec->y * vec->y + vec->x * vec->x);

    if (length <= MATH_MAT_EPSILON) {
        vec->x = 0.0f;
        vec->y = 0.0f;
        vec->z = 0.0f;
        return 0.0f;
    }

    vec->x /= length;
    vec->y /= length;
    vec->z /= length;

    if (fabsf(vec->x) < MATH_MAT_EPSILON) {
        vec->x = 0.0f;
    }
    if (fabsf(vec->y) < MATH_MAT_EPSILON) {
        vec->y = 0.0f;
    }
    if (fabsf(vec->z) < MATH_MAT_EPSILON) {
        vec->z = 0.0f;
    }
    return length;
}

static void build_euler_rotation_3x3(K22Mat3x3 *out_mat, f32 pan_deg, f32 tilt_deg, f32 roll_deg)
{
    f32 pan_rad = pan_deg * MATH_MAT_DEG_TO_RAD;
    f32 tilt_rad = tilt_deg * MATH_MAT_DEG_TO_RAD;
    f32 roll_rad = roll_deg * MATH_MAT_DEG_TO_RAD;

    f32 sin_pan = sinf(pan_rad);
    f32 cos_pan = cosf(pan_rad);
    f32 sin_roll = sinf(roll_rad);
    f32 cos_roll = cosf(roll_rad);
    f32 sin_tilt = sinf(tilt_rad);
    f32 cos_tilt = cosf(tilt_rad);

    out_mat->m[0][0] = sin_tilt * sin_pan;
    out_mat->m[0][1] = -(sin_roll * cos_pan) - (cos_tilt * cos_roll * sin_pan);
    out_mat->m[0][2] = (cos_roll * cos_pan) - (cos_tilt * sin_roll * sin_pan);
    out_mat->m[1][0] = sin_tilt * cos_pan;
    out_mat->m[1][1] = (sin_roll * sin_pan) - (cos_tilt * cos_roll * cos_pan);
    out_mat->m[1][2] = -(cos_roll * sin_pan) - (cos_tilt * sin_roll * cos_pan);
    out_mat->m[2][0] = cos_tilt;
    out_mat->m[2][1] = sin_tilt * cos_roll;
    out_mat->m[2][2] = sin_tilt * sin_roll;
}

void CMath_EulerAnglesToMatrix3x3(K22Mat3x3 *out_mat, f32 pan_deg, f32 tilt_deg, f32 roll_deg)
{
    build_euler_rotation_3x3(out_mat, pan_deg, tilt_deg, roll_deg);
}

void CMath_EulerAnglesToOdeMatrix3(K22Mat4x3 *out_mat, f32 pan_deg, f32 tilt_deg, f32 roll_deg)
{
    K22Mat3x3 rot;
    s32 row;

    build_euler_rotation_3x3(&rot, pan_deg, tilt_deg, roll_deg);
    for (row = 0; row < 3; ++row) {
        out_mat->m[row][0] = rot.m[row][0];
        out_mat->m[row][1] = rot.m[row][1];
        out_mat->m[row][2] = rot.m[row][2];
    }
}

void K22_STDCALL CMath_QuantizeNormalToDominantAxisOctant(const K22Vec3f *normal, s8 *out_axis_sign, u8 *out_quantized_uv)
{
    s8 dominant_axis = MATH_OCTANT_AXIS_Z;
    f32 abs_x = fabsf(normal->x);
    f32 abs_y = fabsf(normal->y);
    f32 abs_z = fabsf(normal->z);
    f32 dominant_val;
    f32 denom;
    f32 coord_u;
    f32 coord_v;
    u8 nibble_u;
    u8 nibble_v;

    if (abs_x <= abs_y) {
        if (abs_z < abs_y) {
            dominant_axis = MATH_OCTANT_AXIS_Y;
        }
    } else if (abs_z < abs_x) {
        dominant_axis = MATH_OCTANT_AXIS_X;
    }

    if (dominant_axis == MATH_OCTANT_AXIS_X) {
        dominant_val = normal->x;
        denom = abs_x * 2.0f;
        coord_u = normal->y / denom + MATH_OCTANT_UV_CENTER;
        coord_v = normal->z / denom + MATH_OCTANT_UV_CENTER;
    } else if (dominant_axis == MATH_OCTANT_AXIS_Y) {
        dominant_val = normal->y;
        denom = abs_y * 2.0f;
        coord_u = normal->x / denom + MATH_OCTANT_UV_CENTER;
        coord_v = normal->z / denom + MATH_OCTANT_UV_CENTER;
    } else {
        dominant_val = normal->z;
        denom = abs_z * 2.0f;
        coord_u = normal->x / denom + MATH_OCTANT_UV_CENTER;
        coord_v = normal->y / denom + MATH_OCTANT_UV_CENTER;
    }

    nibble_v = (u8)((s8)(coord_v * MATH_OCTANT_NIBBLE_NEG_SCALE));
    nibble_u = (u8)((s8)(coord_u * MATH_OCTANT_NIBBLE_POS_SCALE));
    *out_quantized_uv = (u8)(nibble_u - (u8)(nibble_v << 4U));
    *out_axis_sign = (dominant_val < 0.0f) ? (s8)(-dominant_axis) : dominant_axis;
}

void CMath_VecNormalize(K22Vec3f *vec)
{
    CMath_ScaleVectorToLength(vec, 1.0f);
}

K22TaggedMat3x3 *CMath_Matrix3x3TransposeInPlace(K22TaggedMat3x3 *mat)
{
    K22TaggedMat3x3 transposed;

    CMath_Matrix3x3Transpose(mat, &transposed);
    *mat = transposed;
    return mat;
}

bool CMath_Vector3IsNormalizedFinite(const K22Vec3f *vec)
{
    if (!isfinite((f64)vec->x) || !isfinite((f64)vec->y) || !isfinite((f64)vec->z)) {
        return false;
    }
    if (vec->x < -1.0f || vec->x > 1.0f ||
        vec->y < -1.0f || vec->y > 1.0f ||
        vec->z < -1.0f || vec->z > 1.0f) {
        return false;
    }
    return !CMath_IsVectorNearlyZero(vec);
}

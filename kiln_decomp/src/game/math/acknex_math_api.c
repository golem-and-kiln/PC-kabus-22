/* Acknex fixed-point trigonometry, vector algebra, acceleration, matrix scaling, and pixel packing. */

#include "math/acknex_math_api.h"
#include <math.h>
#include <string.h>

static f32 read_frame_time_step(void)
{
    f32 step;

    memcpy(&step, &g_core_state_84, sizeof(step));
    return step;
}

static f64 acknex_angle_var_to_radians(var angle)
{
    f32 angle_deg = (f32)angle / ACKNEX_FIXED_SCALE_F;
    s16 bams_angle = (s16)(s32)(angle_deg * ACKNEX_DEG_TO_BAMS16);

    return (f64)(f32)((f64)bams_angle * ACKNEX_BAMS16_TO_RAD);
}

static void build_scale_matrix4x4(K22Mat4x4 *out, f32 scale_x, f32 scale_y, f32 scale_z)
{
    s32 row;
    s32 col;

    for (row = 0; row < 4; ++row) {
        for (col = 0; col < 4; ++col) {
            out->m[row][col] = 0.0f;
        }
    }
    out->m[0][0] = scale_x;
    out->m[1][1] = scale_y;
    out->m[2][2] = scale_z;
    out->m[3][3] = 1.0f;
}

static void multiply_matrix4x4(f32 *out, const f32 *lhs, const K22Mat4x4 *rhs)
{
    K22Mat4x4 product;
    s32 row;
    s32 col;

    for (row = 0; row < 4; ++row) {
        for (col = 0; col < 4; ++col) {
            product.m[row][col] =
                (lhs[(row * 4) + 0] * rhs->m[0][col]) +
                (lhs[(row * 4) + 1] * rhs->m[1][col]) +
                (lhs[(row * 4) + 2] * rhs->m[2][col]) +
                (lhs[(row * 4) + 3] * rhs->m[3][col]);
        }
    }
    memcpy(out, &product, sizeof(product));
}

/* Returns the Euclidean length of a 3D floating-point vector. */
f32 AcknexApi_Vector3Length(const K22Vec3f *vec)
{
    f32 len_sq = (vec->x * vec->x) + (vec->y * vec->y) + (vec->z * vec->z);

    return (f32)sqrt((f64)len_sq);
}

/* Computes fixed-point sine of a C-Script angle in degrees. */
var AcknexApi_Sinv(var angle)
{
    f64 radians = acknex_angle_var_to_radians(angle);
    f32 sin_val = (f32)sin(radians);

    return (var)(sin_val * ACKNEX_FIXED_SCALE_F);
}

/* Computes fixed-point cosine of a C-Script angle in degrees. */
var AcknexApi_Cosv(var angle)
{
    f64 radians = acknex_angle_var_to_radians(angle);
    f32 cos_val = (f32)cos(radians);

    return (var)(cos_val * ACKNEX_FIXED_SCALE_F);
}

/* Computes fixed-point tangent of a C-Script angle in degrees. */
var AcknexApi_Tanv(var angle)
{
    f64 radians = acknex_angle_var_to_radians(angle);
    f32 tan_val = (f32)tan(radians);

    return (var)(tan_val * ACKNEX_FIXED_SCALE_F);
}

/* Computes radius * sin(angle) in 22.10 fixed-point format. */
var AcknexApi_Fsin(var angle, var radius)
{
    f64 radians = acknex_angle_var_to_radians(angle);
    f32 sin_val = (f32)sin(radians);
    f32 radius_f = (f32)radius / ACKNEX_FIXED_SCALE_F;

    return (var)((sin_val * radius_f) * ACKNEX_FIXED_SCALE_F);
}

/* Computes radius * cos(angle) in 22.10 fixed-point format. */
var AcknexApi_Fcos(var angle, var radius)
{
    f64 radians = acknex_angle_var_to_radians(angle);
    f32 cos_val = (f32)cos(radians);
    f32 radius_f = (f32)radius / ACKNEX_FIXED_SCALE_F;

    return (var)((cos_val * radius_f) * ACKNEX_FIXED_SCALE_F);
}

/* Computes radius * tan(angle) in 22.10 fixed-point format. */
var AcknexApi_Ftan(var angle, var radius)
{
    f64 radians = acknex_angle_var_to_radians(angle);
    f32 tan_val = (f32)tan(radians);
    f32 radius_f = (f32)radius / ACKNEX_FIXED_SCALE_F;

    return (var)((tan_val * radius_f) * ACKNEX_FIXED_SCALE_F);
}

/* Post-multiplies a 4x4 matrix by an Acknex (scale_x, scale_z, scale_y) scaling matrix. */
f32 *AcknexApi_MatScale(f32 *mat, var scale_x, var scale_y, var scale_z)
{
    K22Mat4x4 scale_mat;

    build_scale_matrix4x4(
        &scale_mat,
        (f32)scale_x / ACKNEX_FIXED_SCALE_F,
        (f32)scale_z / ACKNEX_FIXED_SCALE_F,
        (f32)scale_y / ACKNEX_FIXED_SCALE_F);
    multiply_matrix4x4(mat, mat, &scale_mat);
    return mat;
}

/* Computes the Euclidean length of a fixed-point VECTOR. */
var AcknexApi_VecLength(const AcknexTypesVECTOR *vec)
{
    f64 x = (f64)((f32)vec->x / ACKNEX_FIXED_SCALE_F);
    f64 y = (f64)((f32)vec->y / ACKNEX_FIXED_SCALE_F);
    f64 z = (f64)((f32)vec->z / ACKNEX_FIXED_SCALE_F);
    f32 length = (f32)sqrt((z * z) + (y * y) + (x * x));

    return (var)(length * ACKNEX_FIXED_SCALE_F);
}

/* Computes the Euclidean distance between two fixed-point VECTORs. */
var AcknexApi_VecDist(const AcknexTypesVECTOR *vec_a, const AcknexTypesVECTOR *vec_b)
{
    f32 diff_x = (f32)(vec_a->x - vec_b->x) / ACKNEX_FIXED_SCALE_F;
    f32 diff_y = (f32)(vec_a->y - vec_b->y) / ACKNEX_FIXED_SCALE_F;
    f32 diff_z = (f32)(vec_a->z - vec_b->z) / ACKNEX_FIXED_SCALE_F;
    f32 dist = (f32)sqrt((f64)((diff_z * diff_z) + (diff_y * diff_y) + (diff_x * diff_x)));

    return (var)(dist * ACKNEX_FIXED_SCALE_F);
}

/* Rescales a fixed-point VECTOR in place to the given length; returns NULL if near zero. */
AcknexTypesVECTOR *AcknexApi_VecNormalize(AcknexTypesVECTOR *vec, var length)
{
    f64 x = (f64)((f32)vec->x / ACKNEX_FIXED_SCALE_F);
    f64 y = (f64)((f32)vec->y / ACKNEX_FIXED_SCALE_F);
    f64 z = (f64)((f32)vec->z / ACKNEX_FIXED_SCALE_F);
    f64 mag = sqrt((z * z) + (y * y) + (x * x));
    f64 scale;

    if (mag < ACKNEX_VEC_NORMALIZE_EPS) {
        return NULL;
    }

    scale = (f64)((f32)length / ACKNEX_FIXED_SCALE_F) / mag;
    vec->x = (var)((f32)(scale * x) * ACKNEX_FIXED_SCALE_F);
    vec->y = (var)((f32)(scale * y) * ACKNEX_FIXED_SCALE_F);
    vec->z = (var)((f32)(scale * z) * ACKNEX_FIXED_SCALE_F);
    return vec;
}

/* Integrates scalar velocity and displacement under constant acceleration and optional damping. */
var AcknexApi_Accelerate(var *speed, var accel, var friction)
{
    f32 step_dt = read_frame_time_step();
    f32 vel = (f32)(*speed) / ACKNEX_FIXED_SCALE_F;
    f32 acc = (f32)accel / ACKNEX_FIXED_SCALE_F;
    f32 dist;
    f32 new_vel;

    if (friction > 0) {
        f32 fric = (f32)friction / ACKNEX_FIXED_SCALE_F;
        f32 decay = (f32)exp((f64)(-(step_dt * fric)));
        f32 integ_factor = (1.0f - decay) / fric;
        f32 terminal_vel = acc / fric;
        f32 delta_vel = vel - terminal_vel;

        dist = (step_dt * terminal_vel) + (delta_vel * integ_factor);
        new_vel = (delta_vel * decay) + terminal_vel;
    } else {
        f32 half_dt_sq = step_dt * step_dt * 0.5f;

        dist = (step_dt * vel) + (half_dt_sq * acc);
        new_vel = (step_dt * acc) + vel;
    }

    *speed = (var)(new_vel * ACKNEX_FIXED_SCALE_F);
    return (var)(dist * ACKNEX_FIXED_SCALE_F);
}

/* Packs a BGR fixed-point color vector and 0..100 alpha into the requested D3D pixel format. */
s32 AcknexApi_PixelForVec(const AcknexTypesVECTOR *color_vec, var alpha, var format)
{
    s32 blue = color_vec->x;
    s32 green = color_vec->y;
    s32 red = color_vec->z;

    switch (format) {
    case ACKNEX_PIXFMT_88:
        return ((s32)((u32)(green & (s32)ACKNEX_PIX_MASK_8BIT_HI) |
                      ((u32)(blue >> 8) & ACKNEX_PIX_MASK_8BIT_LO))) >> 2;

    case ACKNEX_PIXFMT_565:
        return ((s32)((((u32)(green & (s32)ACKNEX_PIX_MASK_6BIT_HI) |
                        ((u32)(blue >> 6) & ACKNEX_PIX_MASK_5BIT_565)) >> 5) |
                      (u32)(red & (s32)ACKNEX_PIX_MASK_5BIT_HI))) >> 2;

    case ACKNEX_PIXFMT_888:
        return (((s32)((u32)(green & (s32)ACKNEX_PIX_MASK_8BIT_HI) |
                       ((u32)(blue >> 8) & ACKNEX_PIX_MASK_8BIT_LO))) >> 2) |
               ((s32)((u32)red & ACKNEX_PIX_MASK_8BIT_HI) << 6);

    case ACKNEX_PIXFMT_1555: {
        s32 alpha_scaled = (alpha * 255) / 100;
        u32 rgb = (((u32)(green & (s32)ACKNEX_PIX_MASK_5BIT_HI) |
                    ((u32)(blue >> 5) & ACKNEX_PIX_MASK_5BIT_LO)) >> 5) |
                  (u32)(red & (s32)ACKNEX_PIX_MASK_5BIT_HI);
        return (s32)((rgb >> 1) | ((u32)alpha_scaled & ACKNEX_PIX_MASK_1BIT_ALPHA)) >> 2;
    }

    case ACKNEX_PIXFMT_4444: {
        s32 alpha_scaled = (alpha * 255) / 100;
        u32 rgb = (((u32)((blue >> 4) & (s32)ACKNEX_PIX_MASK_4BIT_LO) |
                    (u32)(green & (s32)ACKNEX_PIX_MASK_4BIT_HI)) >> 4) |
                  (u32)(red & (s32)ACKNEX_PIX_MASK_4BIT_HI);
        return (s32)((rgb >> 4) | ((u32)alpha_scaled & ACKNEX_PIX_MASK_4BIT_HI)) >> 2;
    }

    case ACKNEX_PIXFMT_8888: {
        s32 alpha_scaled = (alpha * 255) / 100;
        u32 alpha_red = (((u32)alpha_scaled & ACKNEX_PIX_ALPHA_8888_MASK) << 8) |
                        ((u32)red & ACKNEX_PIX_MASK_8BIT_HI);
        s32 green_blue = ((s32)((u32)(green & (s32)ACKNEX_PIX_MASK_8BIT_HI) |
                                ((u32)(blue >> 8) & ACKNEX_PIX_MASK_8BIT_LO))) >> 2;
        return (s32)(alpha_red << 6) | green_blue;
    }

    default:
        return 0;
    }
}

/* Extracts the (x, y, z) imaginary components of a quaternion from a 3x3 rotation matrix. */
void AcknexApi_ConvertMatrix3x3ToQuaternion(const K22Mat3x3 *mat, K22Vec3f *quat_out)
{
    f32 trace = mat->m[1][1] + mat->m[0][0] + mat->m[2][2] + 1.0f;
    f32 scale;

    if (trace > ACKNEX_QUAT_TRACE_EPS) {
        scale = 2.0f * (f32)sqrt((f64)trace);
        quat_out->x = -((mat->m[2][1] - mat->m[1][2]) / scale);
        quat_out->y = -((mat->m[0][2] - mat->m[2][0]) / scale);
        quat_out->z = (mat->m[1][0] - mat->m[0][1]) / scale;
    } else if (mat->m[0][0] > mat->m[1][1] && mat->m[0][0] > mat->m[2][2]) {
        scale = 2.0f * (f32)sqrt((f64)(((mat->m[0][0] + 1.0f) - mat->m[1][1]) - mat->m[2][2]));
        quat_out->x = scale * -0.25f;
        quat_out->y = -((mat->m[1][0] + mat->m[0][1]) / scale);
        quat_out->z = (mat->m[2][0] + mat->m[0][2]) / scale;
    } else if (mat->m[1][1] > mat->m[0][0] && mat->m[1][1] > mat->m[2][2]) {
        scale = 2.0f * (f32)sqrt((f64)(((mat->m[1][1] + 1.0f) - mat->m[0][0]) - mat->m[2][2]));
        quat_out->x = -((mat->m[1][0] + mat->m[0][1]) / scale);
        quat_out->y = scale * -0.25f;
        quat_out->z = (mat->m[2][1] + mat->m[1][2]) / scale;
    } else {
        scale = 2.0f * (f32)sqrt((f64)(((mat->m[2][2] + 1.0f) - mat->m[0][0]) - mat->m[1][1]));
        quat_out->x = -((mat->m[2][0] + mat->m[0][2]) / scale);
        quat_out->y = -((mat->m[2][1] + mat->m[1][2]) / scale);
        quat_out->z = scale * 0.25f;
    }
}

/* Converts a fixed-point pan/tilt ANGLE into a unit fixed-point direction VECTOR. */
AcknexTypesVECTOR *AcknexApi_VecForAngle(AcknexTypesVECTOR *out_vec, const AcknexTypesANGLE *angles)
{
    K22Vec3f dir;
    f32 pan_deg = (f32)angles->pan / ACKNEX_FIXED_SCALE_F;
    f32 tilt_deg = (f32)angles->tilt / ACKNEX_FIXED_SCALE_F;

    CMath_AnglesToDirectionVector(&dir, pan_deg, tilt_deg);
    CMath_GenerateRandomVector(&dir, out_vec);
    return out_vec;
}

/* Converts a fixed-point direction VECTOR into pan/tilt ANGLEs and returns its length. */
var AcknexApi_VecToAngle(AcknexTypesANGLE *out_angles, const AcknexTypesVECTOR *vec)
{
    K22Vec3f vec_f;
    f32 length;
    f32 pan_deg;
    f32 tilt_deg;

    Acknex_DrawDispatch_DrawLine(vec, &vec_f);
    length = (f32)sqrt((f64)((vec_f.z * vec_f.z) + (vec_f.y * vec_f.y) + (vec_f.x * vec_f.x)));
    if ((f64)length < ACKNEX_VEC_NORMALIZE_EPS) {
        return 0;
    }

    pan_deg = Acknex_VecToPanAngle(&vec_f);
    out_angles->pan = (var)(pan_deg * ACKNEX_FIXED_SCALE_F);
    tilt_deg = Acknex_VecToTiltAngle(&vec_f, length);
    out_angles->tilt = (var)(tilt_deg * ACKNEX_FIXED_SCALE_F);
    return (var)(length * ACKNEX_FIXED_SCALE_F);
}

/* Integrates 3D fixed-point velocity and displacement under acceleration and optional damping. */
AcknexTypesVECTOR *AcknexApi_VecAccelerate(
    AcknexTypesVECTOR *out_dist,
    AcknexTypesVECTOR *speed_vec,
    const AcknexTypesVECTOR *accel_vec,
    var friction)
{
    f32 step_dt = read_frame_time_step();
    K22Vec3f vel;
    K22Vec3f acc;
    K22Vec3f dist;

    Acknex_DrawDispatch_DrawLine(speed_vec, &vel);
    Acknex_DrawDispatch_DrawLine(accel_vec, &acc);

    if (friction > 0) {
        f32 fric = (f32)friction / ACKNEX_FIXED_SCALE_F;
        f32 inv_fric = 1.0f / fric;
        f32 decay = (f32)exp((f64)(-(step_dt * fric)));
        f32 integ_factor = (1.0f - decay) / fric;
        K22Vec3f delta_vel;

        acc.x *= inv_fric;
        acc.y *= inv_fric;
        acc.z *= inv_fric;

        delta_vel.x = vel.x - acc.x;
        delta_vel.y = vel.y - acc.y;
        delta_vel.z = vel.z - acc.z;

        dist.x = (step_dt * acc.x) + (delta_vel.x * integ_factor);
        dist.y = (step_dt * acc.y) + (delta_vel.y * integ_factor);
        dist.z = (step_dt * acc.z) + (delta_vel.z * integ_factor);

        vel.x = (delta_vel.x * decay) + acc.x;
        vel.y = (delta_vel.y * decay) + acc.y;
        vel.z = (delta_vel.z * decay) + acc.z;
    } else {
        f32 half_dt_sq = step_dt * step_dt * 0.5f;

        dist.x = (step_dt * vel.x) + (half_dt_sq * acc.x);
        dist.y = (step_dt * vel.y) + (half_dt_sq * acc.y);
        dist.z = (step_dt * vel.z) + (half_dt_sq * acc.z);

        vel.x = (step_dt * acc.x) + vel.x;
        vel.y = (step_dt * acc.y) + vel.y;
        vel.z = (step_dt * acc.z) + vel.z;
    }

    CMath_GenerateRandomVector(&dist, out_dist);
    CMath_GenerateRandomVector(&vel, speed_vec);
    return out_dist;
}

/* Trigonometry wrappers, angle wrapping, fixed-point vector conversion, and turbulence LUT generation. */

#include "math/trig_random.h"
#include <math.h>

s32 CMath_CalcLog2(s32 value)
{
    s32 shift_count = 0;

    value >>= 1;
    while (value != 0) {
        shift_count += 1;
        value >>= 1;
    }
    return shift_count;
}

f32 CMath_MathSin(f32 angle_rad)
{
    return sinf(angle_rad);
}

f32 CMath_MathCos(f32 angle_rad)
{
    return cosf(angle_rad);
}

s32 CMath_WrapModuloPositive(s32 value, s32 modulus)
{
    if (value < 0) {
        s32 bias_steps = (s32)(MATH_WRAP_BIAS_NUMERATOR / (s64)modulus) >> MATH_WRAP_BIAS_SHIFT;
        value += (bias_steps + 1) * modulus;
    }
    return value % modulus;
}

/* Quantizes an angle in degrees to 16-bit signed angular units and converts back to degrees. */
f32 CMath_GetRandomAngleDegUnclamped(f32 angle_deg)
{
    s16 quantized = (s16)(s32)((f64)angle_deg * MATH_ANGLE_UNITS_PER_DEG);
    return (f32)((f64)quantized * MATH_DEG_PER_ANGLE_UNIT);
}

/* Converts a 3D float vector to Acknex 22.10 fixed-point var[3]. */
void CMath_GenerateRandomVector(const K22Vec3f *src_vec, var *dst_var_vec)
{
    dst_var_vec[0] = (var)(src_vec->x * ACKNEX_FIXED_SCALE_F);
    dst_var_vec[1] = (var)(src_vec->y * ACKNEX_FIXED_SCALE_F);
    dst_var_vec[2] = (var)(src_vec->z * ACKNEX_FIXED_SCALE_F);
}

/* Converts a 3D float vector to Acknex 22.10 fixed-point var[3] (cdecl stack-args variant). */
void CMath_GenerateRandomVarVec3(const K22Vec3f *src_vec, var *dst_var_vec)
{
    dst_var_vec[0] = (var)(src_vec->x * ACKNEX_FIXED_SCALE_F);
    dst_var_vec[1] = (var)(src_vec->y * ACKNEX_FIXED_SCALE_F);
    dst_var_vec[2] = (var)(src_vec->z * ACKNEX_FIXED_SCALE_F);
}

/* Packs a [-1, 1] RGB/normal vector and [0, 1] alpha scalar into a 32-bit ARGB dword. */
u32 CMath_GenerateRandomDword(const K22Vec3f *color_vec, f32 alpha)
{
    u32 red_byte = (u32)(s32)(color_vec->x * MATH_COLOR_CHANNEL_SCALE + MATH_COLOR_CHANNEL_BIAS);
    u32 neg_alpha = (u32)(s32)(alpha * MATH_COLOR_ALPHA_NEG_SCALE);
    u32 green_byte = (u32)(s32)(color_vec->y * MATH_COLOR_CHANNEL_SCALE + MATH_COLOR_CHANNEL_BIAS);
    u32 blue_byte = (u32)(s32)(color_vec->z * MATH_COLOR_CHANNEL_SCALE + MATH_COLOR_CHANNEL_BIAS);
    u32 packed = ((red_byte - (neg_alpha << 8U)) << 8U) + green_byte;

    return (packed << 8U) + blue_byte;
}

/* Quantizes an angle in degrees to 16-bit angular units and wraps it into [-180, 180]. */
f32 CMath_GetRandomSignedAngleDeg(f32 angle_deg)
{
    s16 quantized = (s16)(s32)((f64)angle_deg * MATH_ANGLE_UNITS_PER_DEG);
    f64 wrapped = (f64)(f32)((f64)quantized * MATH_DEG_PER_ANGLE_UNIT);

    if (wrapped > MATH_HALF_CIRCLE_DEG) {
        wrapped -= MATH_FULL_CIRCLE_DEG;
    } else if (wrapped < -MATH_HALF_CIRCLE_DEG) {
        wrapped += MATH_FULL_CIRCLE_DEG;
    }
    return (f32)wrapped;
}

void CMath_BuildTrigLookupTable(void)
{
    var turb_range = *g_ack_turb_range;
    f32 scale_factor;
    s32 i;

    if (g_render_trig_lut_turb == turb_range) {
        return;
    }

    g_render_trig_lut_turb = turb_range;
    scale_factor = ((f32)turb_range / ACKNEX_FIXED_SCALE_F) * MATH_TRIG_LUT_SCALE;
    for (i = 0; i < MATH_TRIG_LUT_SIZE; ++i) {
        f64 angle_rad = ((f64)i * MATH_TRIG_LUT_TAU) / MATH_TRIG_LUT_PERIOD;
        f64 wave = (f64)cosf((f32)angle_rad) + 1.0;
        g_render_trig_lut[i] = (u32)(s32)(wave * (f64)scale_factor);
    }
}

void CMath_AnglesToDirectionVector(K22Vec3f *out_dir, f32 pan_deg, f32 tilt_deg)
{
    f32 tilt_rad;
    f32 pan_rad;
    f32 sin_tilt;

    if (out_dir == NULL) {
        return;
    }

    tilt_rad = tilt_deg * MATH_DEG_TO_RAD;
    sin_tilt = sinf(tilt_rad);
    pan_rad = pan_deg * MATH_DEG_TO_RAD;

    out_dir->x = sinf(pan_rad) * sin_tilt;
    out_dir->y = cosf(pan_rad) * sin_tilt;
    out_dir->z = cosf(tilt_rad);
}

/* Quantizes each vector component in-place through Acknex 22.10 fixed-point precision. */
void CMath_GenerateRandomFloatVec3(K22Vec3f *vec)
{
    vec->x = Acknex_VarToFloat((var)(vec->x * ACKNEX_FIXED_SCALE_F));
    vec->y = Acknex_VarToFloat((var)(vec->y * ACKNEX_FIXED_SCALE_F));
    vec->z = Acknex_VarToFloat((var)(vec->z * ACKNEX_FIXED_SCALE_F));
}

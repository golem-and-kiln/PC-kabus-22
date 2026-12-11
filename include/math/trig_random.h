#ifndef K22_MATH_TRIG_RANDOM_H
#define K22_MATH_TRIG_RANDOM_H

/* =========================================================================
 * Kabus 22 Trigonometry, Angle Wrapping, Fixed-Point Vector & LUT Helpers
 * ========================================================================= */

#include "engine_globals.h"

#define MATH_DEG_TO_RAD              0.0174532924f
#define MATH_ANGLE_UNITS_PER_DEG     (65536.0 / 360.0)
#define MATH_DEG_PER_ANGLE_UNIT      (360.0 / 65536.0)
#define MATH_FULL_CIRCLE_DEG         360.0
#define MATH_HALF_CIRCLE_DEG         180.0
#define MATH_WRAP_BIAS_NUMERATOR     ((s64)0x000000F424000000LL)
#define MATH_WRAP_BIAS_SHIFT         10
#define MATH_TRIG_LUT_SIZE           1280
#define MATH_TRIG_LUT_TAU            6.28318
#define MATH_TRIG_LUT_PERIOD         128.0
#define MATH_TRIG_LUT_SCALE          655360.0f
#define MATH_COLOR_CHANNEL_SCALE     127.0f
#define MATH_COLOR_CHANNEL_BIAS      128.0f
#define MATH_COLOR_ALPHA_NEG_SCALE   (-255.0f)

/* Cross-module prototype (core/acknex_scripting_io_core) */
f32  Acknex_VarToFloat(var fixed_val);

s32  CMath_CalcLog2(s32 value);
f32  CMath_MathSin(f32 angle_rad);
f32  CMath_MathCos(f32 angle_rad);
s32  CMath_WrapModuloPositive(s32 value, s32 modulus);
f32  CMath_GetRandomAngleDegUnclamped(f32 angle_deg);
void CMath_GenerateRandomVector(const K22Vec3f *src_vec, var *dst_var_vec);
void CMath_GenerateRandomVarVec3(const K22Vec3f *src_vec, var *dst_var_vec);
u32  CMath_GenerateRandomDword(const K22Vec3f *color_vec, f32 alpha);
f32  CMath_GetRandomSignedAngleDeg(f32 angle_deg);
void CMath_BuildTrigLookupTable(void);
void CMath_AnglesToDirectionVector(K22Vec3f *out_dir, f32 pan_deg, f32 tilt_deg);
void CMath_GenerateRandomFloatVec3(K22Vec3f *vec);

#endif /* K22_MATH_TRIG_RANDOM_H */

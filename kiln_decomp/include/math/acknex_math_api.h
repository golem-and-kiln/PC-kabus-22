#ifndef K22_MATH_ACKNEX_MATH_API_H
#define K22_MATH_ACKNEX_MATH_API_H

/* =========================================================================
 * Kabus 22 Acknex Fixed-Point Trig, Vector, Matrix & Pixel Math API
 * ========================================================================= */

#include "engine_globals.h"

#define ACKNEX_DEG_TO_BAMS16       (65536.0 / 360.0)
#define ACKNEX_BAMS16_TO_RAD       9.587379913330079e-05
#define ACKNEX_VEC_NORMALIZE_EPS   0.001
#define ACKNEX_QUAT_TRACE_EPS      0.0001f

/* Acknex pixel_for_vec format codes (22.10 fixed-point format IDs) */
#define ACKNEX_PIXFMT_88           0x00016000
#define ACKNEX_PIXFMT_565          0x0008D400
#define ACKNEX_PIXFMT_888          0x000DE000
#define ACKNEX_PIXFMT_1555         0x00184C00
#define ACKNEX_PIXFMT_4444         0x00457000
#define ACKNEX_PIXFMT_8888         0x008AE000

/* Fixed-point channel extraction masks for PixelForVec */
#define ACKNEX_PIX_ALPHA_8888_MASK 0xFFFFFC00U
#define ACKNEX_PIX_MASK_8BIT_HI    0x0003FC00U
#define ACKNEX_PIX_MASK_8BIT_LO    0x000003FCU
#define ACKNEX_PIX_MASK_5BIT_HI    0x0003E000U
#define ACKNEX_PIX_MASK_5BIT_LO    0x00001F00U
#define ACKNEX_PIX_MASK_6BIT_HI    0x0003F000U
#define ACKNEX_PIX_MASK_5BIT_565   0x00000F80U
#define ACKNEX_PIX_MASK_4BIT_HI    0x0003C000U
#define ACKNEX_PIX_MASK_4BIT_LO    0x00003C00U
#define ACKNEX_PIX_MASK_1BIT_ALPHA 0x00020000U

/* Cross-module math helpers declared in other subsystems (config/symbol_addrs.txt) */
void CMath_GenerateRandomVector(const K22Vec3f *src_vec, AcknexTypesVECTOR *dst_vec);
void Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
f32  Acknex_VecToPanAngle(const K22Vec3f *vec);
f32  Acknex_VecToTiltAngle(const K22Vec3f *vec, f32 length);
void CMath_AnglesToDirectionVector(K22Vec3f *out_dir, f32 pan_deg, f32 tilt_deg);

f32     AcknexApi_Vector3Length(const K22Vec3f *vec);
var     AcknexApi_Sinv(var angle);
var     AcknexApi_Cosv(var angle);
var     AcknexApi_Tanv(var angle);
var     AcknexApi_Fsin(var angle, var radius);
var     AcknexApi_Fcos(var angle, var radius);
var     AcknexApi_Ftan(var angle, var radius);
f32    *AcknexApi_MatScale(f32 *mat, var scale_x, var scale_y, var scale_z);
var     AcknexApi_VecLength(const AcknexTypesVECTOR *vec);
var     AcknexApi_VecDist(const AcknexTypesVECTOR *vec_a, const AcknexTypesVECTOR *vec_b);
AcknexTypesVECTOR *AcknexApi_VecNormalize(AcknexTypesVECTOR *vec, var length);
var     AcknexApi_Accelerate(var *speed, var accel, var friction);
s32     AcknexApi_PixelForVec(const AcknexTypesVECTOR *color_vec, var alpha, var format);
void    AcknexApi_ConvertMatrix3x3ToQuaternion(const K22Mat3x3 *mat, K22Vec3f *quat_out);
AcknexTypesVECTOR *AcknexApi_VecForAngle(AcknexTypesVECTOR *out_vec, const AcknexTypesANGLE *angles);
var     AcknexApi_VecToAngle(AcknexTypesANGLE *out_angles, const AcknexTypesVECTOR *vec);
AcknexTypesVECTOR *AcknexApi_VecAccelerate(AcknexTypesVECTOR *out_dist, AcknexTypesVECTOR *speed_vec, const AcknexTypesVECTOR *accel_vec, var friction);

#endif /* K22_MATH_ACKNEX_MATH_API_H */

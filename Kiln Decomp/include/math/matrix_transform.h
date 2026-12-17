#ifndef K22_MATH_MATRIX_TRANSFORM_H
#define K22_MATH_MATRIX_TRANSFORM_H

/* =========================================================================
 * Kabus 22 3x3/3x4/4x4 Matrix Transforms, Euler Conversion & Normal Helpers
 * ========================================================================= */

#include "engine_globals.h"

#ifndef K22_STDCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_STDCALL __stdcall
#else
#define K22_STDCALL
#endif
#endif

#define MATH_MAT_DEG_TO_RAD          0.0174532924f
#define MATH_MAT_RAD_TO_DEG          57.2957779187
#define MATH_MAT_EPSILON             0.0001f
#define MATH_OCTANT_AXIS_X           1
#define MATH_OCTANT_AXIS_Y           2
#define MATH_OCTANT_AXIS_Z           3
#define MATH_OCTANT_UV_CENTER        0.5f
#define MATH_OCTANT_NIBBLE_POS_SCALE 15.0f
#define MATH_OCTANT_NIBBLE_NEG_SCALE (-15.0f)

#pragma pack(push, 4)

/* 3x3 rotation matrix paired with a trailing dirty/state byte (+0x24) */
typedef struct K22TaggedMat3x3 {
    K22Mat3x3 mat;
    u8        is_dirty;
    u8        pad_0x0025[3];
} K22TaggedMat3x3;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22TaggedMat3x3, is_dirty) == 0x24, "K22TaggedMat3x3.is_dirty must be at +0x24");
K22_ASSERT_X86_LAYOUT(sizeof(K22TaggedMat3x3) == 0x28, "K22TaggedMat3x3 must be 40 bytes");

/* Cross-module prototypes (math/vector_aabb) */
bool             CMath_IsVectorNearlyZero(const K22Vec3f *vec);
void             CMath_ScaleVectorToLength(K22Vec3f *vec, f32 target_len);

void             CMath_VecCrossProduct(const K22Vec3f *vec_a, const K22Vec3f *vec_b, K22Vec3f *out_cross);
void             CMath_Convert3x3RotationTo4x3Matrix(const K22Mat3x3 *src_mat, K22Mat4x3 *dst_mat);
f32              CMath_CrossProduct2D(const K22Vec2f *origin, const K22Vec2f *point_b, const K22Vec2f *point_c);
K22TaggedMat3x3 *CMath_Matrix3x3Transpose(const K22TaggedMat3x3 *src_mat, K22TaggedMat3x3 *dst_mat);
void             CMath_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
void             CMath_TransformVectorToViewSpace(const K22Vec3f *world_vec, K22Vec3f *view_vec);
void             CMath_TransformVectorToWorldSpace(K22Vec3f *view_vec, K22Vec3f *world_vec);
K22Vec3f        *CMath_Vector3TransformCoord(K22Vec3f *out_vec, const K22Mat4x4 *mat, const K22Vec3f *in_vec);
void             CMath_Matrix3x3ToEulerAngles(const K22Mat3x3 *mat, f32 *out_pan, f32 *out_tilt, f32 *out_roll);
void             CMath_MultiplyMatrix3x4(const K22Mat4x3 *lhs, const K22Mat4x3 *rhs, K22Mat4x3 *out_mat);
f32              CMath_NormalizeVector3(K22Vec3f *vec);
void             CMath_EulerAnglesToMatrix3x3(K22Mat3x3 *out_mat, f32 pan_deg, f32 tilt_deg, f32 roll_deg);
void             CMath_EulerAnglesToOdeMatrix3(K22Mat4x3 *out_mat, f32 pan_deg, f32 tilt_deg, f32 roll_deg);
void K22_STDCALL CMath_QuantizeNormalToDominantAxisOctant(const K22Vec3f *normal, s8 *out_axis_sign, u8 *out_quantized_uv);
void             CMath_VecNormalize(K22Vec3f *vec);
K22TaggedMat3x3 *CMath_Matrix3x3TransposeInPlace(K22TaggedMat3x3 *mat);
bool             CMath_Vector3IsNormalizedFinite(const K22Vec3f *vec);

#endif /* K22_MATH_MATRIX_TRANSFORM_H */

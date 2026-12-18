#ifndef K22_MATH_VECTOR_AABB_H
#define K22_MATH_VECTOR_AABB_H

/* =========================================================================
 * Kabus 22 3D Vector Arithmetic, AABB Extents & Reflection Helpers
 * ========================================================================= */

#include "engine_globals.h"

#define MATH_VEC_NEAR_ZERO_EPSILON   0.0001f
#define MATH_REFLECTION_SCALE        (-2.0f)

/* Cross-module prototypes (math/trig_random, math/matrix_transform) */
void      CMath_GenerateRandomVector(const K22Vec3f *src_vec, var *dst_var_vec);
void      CMath_VecNormalize(K22Vec3f *vec);
K22Vec3f *CMath_Vector3TransformCoord(K22Vec3f *out_vec, const K22Mat4x4 *mat, const K22Vec3f *in_vec);

void      CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale);
void      CMath_Vec3Negate(const K22Vec3f *src, K22Vec3f *dst);
void      CMath_ComputeAABBExtents(const K22Aabb *bounds, K22Vec3f *out_extents);
void      CMath_Vec3Scale(K22Vec3f *dst, const K22Vec3f *src, f32 scale);
void      CMath_Vec3Add(K22Vec3f *dst, const K22Vec3f *vec_a, const K22Vec3f *vec_b);
bool      CMath_IsVectorNearlyZero(const K22Vec3f *vec);
void      CMath_ScaleVectorToLength(K22Vec3f *vec, f32 target_len);
bool      CMath_Vector3IsEqualWithinEpsilon(const K22Vec3f *vec_a, const K22Vec3f *vec_b, const f32 *epsilon);
K22Vec3f *CMath_Vector3ProjectWithOffset(K22Vec3f *out_vec, const K22Vec3f *in_vec, const K22Vec3f *offset, const K22Mat4x4 *mat);
void      CMath_ComputeReflectionVector(K22Vec3f *incident_dir, const K22Vec3f *surface_normal);

#endif /* K22_MATH_VECTOR_AABB_H */

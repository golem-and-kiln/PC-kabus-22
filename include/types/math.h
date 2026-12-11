#ifndef K22_TYPES_MATH_H
#define K22_TYPES_MATH_H

/* =========================================================================
 * Shared Linear Algebra, Geometry & Bounding Volume Types
 * ========================================================================= */

#include "common.h"

#pragma pack(push, 4)

typedef struct K22Vec2f {
    f32 x;
    f32 y;
} K22Vec2f;

typedef struct K22Vec3f {
    f32 x;
    f32 y;
    f32 z;
} K22Vec3f;

typedef struct K22Vec4f {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} K22Vec4f;

typedef struct K22Vec3d {
    f64 x;
    f64 y;
    f64 z;
} K22Vec3d;

typedef struct K22Mat3x3 {
    f32 m[3][3];
} K22Mat3x3;

typedef struct K22Mat4x3 {
    f32 m[3][4];
} K22Mat4x3;

typedef struct K22Mat4x4 {
    f32 m[4][4];
} K22Mat4x4;

typedef struct K22Plane {
    K22Vec3f normal;
    f32      dist;
} K22Plane;

typedef struct K22Aabb {
    K22Vec3f min;
    K22Vec3f max;
} K22Aabb;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22Vec2f) == 0x08, "K22Vec2f must be 8 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Vec3f) == 0x0C, "K22Vec3f must be 12 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Vec4f) == 0x10, "K22Vec4f must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Vec3d) == 0x18, "K22Vec3d must be 24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Plane) == 0x10, "K22Plane must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Aabb) == 0x18, "K22Aabb must be 24 bytes");

#endif /* K22_TYPES_MATH_H */

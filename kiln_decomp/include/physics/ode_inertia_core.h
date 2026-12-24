#ifndef K22_PHYSICS_ODE_INERTIA_CORE_H
#define K22_PHYSICS_ODE_INERTIA_CORE_H

/* =========================================================================
 * ODE Polyhedron Inertia Vector Primitives, Face Buffers & Cache Core
 * ========================================================================= */

#include "engine_globals.h"

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif
#endif

#ifndef K22_INERTIA_COM_CALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_INERTIA_COM_CALL __stdcall
#else
#define K22_INERTIA_COM_CALL
#endif
#endif

#define K22_INERTIA_VERTEX44_WORDS      11U
#define K22_INERTIA_VERTEX44_MAX_LEN    0x05D1745DU
#define K22_INERTIA_POLYFACE56_MAX_LEN  0x04924924U
#define K22_INERTIA_CACHE88_MAX_LEN     0x02E8BA2EU
#define K22_INERTIA_FACE_VERT_COUNT     3

#pragma pack(push, 4)

typedef struct K22InertiaVertex44 {
    u32 words[K22_INERTIA_VERTEX44_WORDS];
} K22InertiaVertex44;

typedef struct K22InertiaVertex44Vec {
    u32                 alloc_pad;
    K22InertiaVertex44 *first;
    K22InertiaVertex44 *last;
    K22InertiaVertex44 *end;
} K22InertiaVertex44Vec;

typedef struct K22PolyVectorBase {
    u32   alloc_pad;
    void *first;
    void *last;
    void *end;
} K22PolyVectorBase;

typedef struct K22PolyVec3dVec {
    u32       alloc_pad;
    K22Vec3d *first;
    K22Vec3d *last;
    K22Vec3d *end;
} K22PolyVec3dVec;

typedef struct K22PolyhedronMeshData K22PolyhedronMeshData;

typedef struct K22PolyFace56 {
    s32                    num_verts;
    u32                    pad_0x04;
    f64                    normal[3];
    f64                    plane_offset;
    s32                    vert_indices[K22_INERTIA_FACE_VERT_COUNT];
    K22PolyhedronMeshData *poly;
} K22PolyFace56;

typedef struct K22PolyFace56Vec {
    u32            alloc_pad;
    K22PolyFace56 *first;
    K22PolyFace56 *last;
    K22PolyFace56 *end;
} K22PolyFace56Vec;

struct K22PolyhedronMeshData {
    s32              num_verts;
    s32              num_faces;
    K22PolyVec3dVec  verts;
    K22PolyFace56Vec faces;
};

typedef struct K22PolyMassIntegrals {
    f64 volume;
    f64 first_moments[3];
    f64 diag_moments[3];
    f64 prod_moments[3];
} K22PolyMassIntegrals;

typedef struct OdeInertiaCoreK22InertiaCacheEntry {
    K22PolyMassIntegrals integrals;
    const void          *asset;
    u32                  pad_0x54;
} OdeInertiaCoreK22InertiaCacheEntry;

typedef struct OdeInertiaCoreK22InertiaCacheVec {
    u32                   alloc_pad;
    OdeInertiaCoreK22InertiaCacheEntry *first;
    OdeInertiaCoreK22InertiaCacheEntry *last;
    OdeInertiaCoreK22InertiaCacheEntry *end;
} OdeInertiaCoreK22InertiaCacheVec;

typedef struct K22InertiaTensor3x3 {
    K22Mat3x3 mat;
    u8        is_diagonal;
    u8        pad_0x25[3];
} K22InertiaTensor3x3;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22InertiaVertex44) == 0x2C, "K22InertiaVertex44 must be 44 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22InertiaVertex44Vec) == 0x10, "K22InertiaVertex44Vec must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyVectorBase) == 0x10, "K22PolyVectorBase must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyVec3dVec) == 0x10, "K22PolyVec3dVec must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyFace56) == 0x38, "K22PolyFace56 must be 56 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyFace56, normal) == 0x08, "K22PolyFace56.normal mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyFace56, plane_offset) == 0x20, "K22PolyFace56.plane_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyFace56, vert_indices) == 0x28, "K22PolyFace56.vert_indices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyFace56, poly) == 0x34, "K22PolyFace56.poly mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyFace56Vec) == 0x10, "K22PolyFace56Vec must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyhedronMeshData) == 0x28, "K22PolyhedronMeshData must be 40 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyhedronMeshData, verts) == 0x08, "K22PolyhedronMeshData.verts mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyhedronMeshData, faces) == 0x18, "K22PolyhedronMeshData.faces mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyMassIntegrals) == 0x50, "K22PolyMassIntegrals must be 80 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(OdeInertiaCoreK22InertiaCacheEntry) == 0x58, "K22InertiaCacheEntry must be 88 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(OdeInertiaCoreK22InertiaCacheEntry, asset) == 0x50, "K22InertiaCacheEntry.asset mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(OdeInertiaCoreK22InertiaCacheVec) == 0x10, "K22InertiaCacheVec must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22InertiaTensor3x3) == 0x28, "K22InertiaTensor3x3 must be 40 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaTensor3x3, is_diagonal) == 0x24, "K22InertiaTensor3x3.is_diagonal mismatch");

/* Module functions (physics/ode_inertia_core, 18) */
void                CPhysicsOde_CatchInsertPolyFace56Vector(void *allocated_buf);
s32  K22_THISCALL   CPhysicsOde_GetVertex44VectorSize(const K22InertiaVertex44Vec *self);
s32  K22_THISCALL   CPhysicsOde_GetPolyhedronPropsVectorSize(const OdeInertiaCoreK22InertiaCacheVec *self);
void K22_THISCALL   CPhysicsOde_ZeroPolyhedronInertiaAccumulator(K22InertiaTensor3x3 *self);
s32  K22_THISCALL   CPhysicsOde_GetPolyFace56VectorSize(const K22PolyFace56Vec *self);
void K22_THISCALL   CPhysicsOde_TidyPolyVector(K22PolyVectorBase *self);
void                CPhysicsOde_FillVertex44Range(
    K22InertiaVertex44 *first,
    K22InertiaVertex44 *last,
    const K22InertiaVertex44 *fill_val);
void                CPhysicsOde_FillPolyhedronPropsVectorRange(
    OdeInertiaCoreK22InertiaCacheEntry *first,
    OdeInertiaCoreK22InertiaCacheEntry *last,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val);
void                CPhysicsOde_FillPolyFace56VectorRange(
    K22PolyFace56 *first,
    K22PolyFace56 *last,
    const K22PolyFace56 *fill_val);
void                CPhysicsOde_CopyBackwardVertex44Range(
    const K22InertiaVertex44 *first,
    const K22InertiaVertex44 *last,
    K22InertiaVertex44 *dst_end);
void                CPhysicsOde_CopyBackwardPolyhedronPropsVectorRange(
    const OdeInertiaCoreK22InertiaCacheEntry *first,
    const OdeInertiaCoreK22InertiaCacheEntry *last,
    OdeInertiaCoreK22InertiaCacheEntry *dst_end);
void                CPhysicsOde_CopyBackwardPolyFace56VectorRange(
    const K22PolyFace56 *first,
    const K22PolyFace56 *last,
    K22PolyFace56 *dst_end);
K22InertiaVertex44 *CPhysicsOde_CopyForwardVertex44Range(
    const K22InertiaVertex44 *first,
    const K22InertiaVertex44 *last,
    K22InertiaVertex44 *dst);
void K22_THISCALL   CPhysicsOde_DestroyPolyhedronMassVectors(K22PolyhedronMeshData *self);
OdeInertiaCoreK22InertiaCacheEntry **K22_THISCALL CPhysicsOde_EraseInertiaCache88Range(
    OdeInertiaCoreK22InertiaCacheVec *self,
    OdeInertiaCoreK22InertiaCacheEntry **out_iter,
    OdeInertiaCoreK22InertiaCacheEntry *first,
    OdeInertiaCoreK22InertiaCacheEntry *last);
K22PolyFace56 **K22_THISCALL CPhysicsOde_ErasePolyhedronFacesRange(
    K22PolyFace56Vec *self,
    K22PolyFace56 **out_iter,
    K22PolyFace56 *first,
    K22PolyFace56 *last);
void                CPhysicsOde_FillInertiaCache88Range(
    OdeInertiaCoreK22InertiaCacheEntry *dst,
    u32 count,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val);
void                CPhysicsOde_FillPolyhedronFacesRange(
    K22PolyFace56 *dst,
    u32 count,
    const K22PolyFace56 *fill_val);

#endif /* K22_PHYSICS_ODE_INERTIA_CORE_H */

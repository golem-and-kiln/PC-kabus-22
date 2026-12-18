#ifndef K22_PHYSICS_ODE_INERTIA_EXT_H
#define K22_PHYSICS_ODE_INERTIA_EXT_H

/* =========================================================================
 * ODE Mesh Polyhedron Inertia Extraction, Caching & Vector Resize Helpers
 * ========================================================================= */

#include "physics/ode_rigidbody_ops.h"

#define K22_POLY_FACE_TRIANGLE_VERTS 3U

#pragma pack(push, 4)

typedef struct K22InertiaCacheEntry {
    f64      mass_integral;
    K22Vec3d com_integral;
    K22Vec3d diag_integral;
    K22Vec3d offdiag_integral;
    u32      mesh_id;
    u32      pad_0x54;
} K22InertiaCacheEntry;

typedef struct K22InertiaCacheVec {
    u32                   allocator_pad;
    K22InertiaCacheEntry *first;
    K22InertiaCacheEntry *last;
    K22InertiaCacheEntry *end;
} K22InertiaCacheVec;

typedef struct K22PolyFace56 {
    u32      num_verts;
    u32      pad_0x04;
    K22Vec3d normal;
    f64      plane_dist;
    u32      vertex_indices[K22_POLY_FACE_TRIANGLE_VERTS];
    void    *polyhedron_owner;
} K22PolyFace56;

typedef struct K22PolyFace56Vec {
    u32            allocator_pad;
    K22PolyFace56 *first;
    K22PolyFace56 *last;
    K22PolyFace56 *end;
} K22PolyFace56Vec;

typedef struct K22Vec3dVec {
    u32       allocator_pad;
    K22Vec3d *first;
    K22Vec3d *last;
    K22Vec3d *end;
} K22Vec3dVec;

typedef struct K22PolyhedronData {
    u32              num_vertices;
    u32              num_faces;
    K22Vec3dVec      vertices;
    K22PolyFace56Vec faces;
} K22PolyhedronData;

typedef struct K22InertiaGeom K22InertiaGeom;

typedef struct K22InertiaGeomVtbl {
    void    *reserved_00[28];
    ENTITY *(K22_THISCALL *get_entity)(K22InertiaGeom *self);
    void    (K22_THISCALL *get_face_indices)(K22InertiaGeom *self, s32 face_idx, u32 *out_indices);
    void    (K22_THISCALL *get_face_plane)(K22InertiaGeom *self, s32 face_idx, K22Vec3f *out_normal, f32 *out_dist);
    u32     (K22_THISCALL *get_vertex_count)(K22InertiaGeom *self);
    u32     (K22_THISCALL *get_face_count)(K22InertiaGeom *self);
    void    (K22_THISCALL *copy_vertices)(K22InertiaGeom *self, K22Vec3dVec *dst_vertices);
} K22InertiaGeomVtbl;

struct K22InertiaGeom {
    const K22InertiaGeomVtbl *lpVtbl;
};

typedef struct K22InertiaCollider {
    s32             entity_handle;
    K22InertiaGeom *primary_geom;
    K22InertiaGeom *secondary_geom;
    u8              use_primary;
    u8              pad_0x0d[3];
} K22InertiaCollider;

typedef struct K22InertiaEntity {
    ENTITY base;
    u8     pad_0x258[0x230];
    void  *asset;
} K22InertiaEntity;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22InertiaCacheEntry) == 0x58, "K22InertiaCacheEntry must be 88 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaCacheEntry, mesh_id) == 0x50, "K22InertiaCacheEntry.mesh_id mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22InertiaCacheVec) == 0x10, "K22InertiaCacheVec must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyFace56) == 0x38, "K22PolyFace56 must be 56 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyFace56, normal) == 0x08, "K22PolyFace56.normal mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyFace56, plane_dist) == 0x20, "K22PolyFace56.plane_dist mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyFace56, vertex_indices) == 0x28, "K22PolyFace56.vertex_indices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyFace56, polyhedron_owner) == 0x34, "K22PolyFace56.polyhedron_owner mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyFace56Vec) == 0x10, "K22PolyFace56Vec must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Vec3dVec) == 0x10, "K22Vec3dVec must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PolyhedronData) == 0x28, "K22PolyhedronData must be 40 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyhedronData, vertices) == 0x08, "K22PolyhedronData.vertices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PolyhedronData, faces) == 0x18, "K22PolyhedronData.faces mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaGeomVtbl, get_entity) == 0x70, "K22InertiaGeomVtbl.get_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaGeomVtbl, get_face_indices) == 0x74, "K22InertiaGeomVtbl.get_face_indices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaGeomVtbl, get_face_plane) == 0x78, "K22InertiaGeomVtbl.get_face_plane mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaGeomVtbl, get_vertex_count) == 0x7C, "K22InertiaGeomVtbl.get_vertex_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaGeomVtbl, get_face_count) == 0x80, "K22InertiaGeomVtbl.get_face_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaGeomVtbl, copy_vertices) == 0x84, "K22InertiaGeomVtbl.copy_vertices mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InertiaEntity, asset) == 0x488, "K22InertiaEntity.asset mismatch");

/* Cross-module prototypes verified in symbol_addrs.txt */
bool      CMath_IsVectorNearlyZero(const K22Vec3f *vec);
void      CPhysicsOde_CopyVec3DoubleVectorForward(
    const K22Vec3d *first,
    const K22Vec3d *last,
    K22Vec3d *dst);
void      CPhysicsOde_FillInertiaCache88Range(
    K22InertiaCacheEntry *dst,
    u32 count,
    const K22InertiaCacheEntry *value_ptr);
K22InertiaCacheEntry **K22_THISCALL CPhysicsOde_EraseInertiaCache88Range(
    K22InertiaCacheVec *self,
    K22InertiaCacheEntry **out_iter,
    K22InertiaCacheEntry *first,
    K22InertiaCacheEntry *last);
K22PolyFace56 **K22_THISCALL CPhysicsOde_ErasePolyhedronFacesRange(
    K22PolyFace56Vec *self,
    K22PolyFace56 **out_iter,
    K22PolyFace56 *first,
    K22PolyFace56 *last);
void K22_THISCALL CPhysicsOde_InsertInertiaCache88Element(
    K22InertiaCacheVec *self,
    K22InertiaCacheEntry **out_iter,
    K22InertiaCacheEntry *pos,
    const K22InertiaCacheEntry *value_ptr);
void K22_THISCALL CPhysicsOde_InsertStruct88VectorRange(
    K22InertiaCacheVec *self,
    K22InertiaCacheEntry *pos,
    u32 count,
    const K22InertiaCacheEntry *value_ptr);
void K22_THISCALL CPhysicsOde_InsertVec3DoubleVectorRange(
    K22Vec3dVec *self,
    K22Vec3d *pos,
    u32 count,
    const K22Vec3d *value_ptr);
void K22_THISCALL CPhysicsOde_InsertPolyFace56VectorRange(
    K22PolyFace56Vec *self,
    K22PolyFace56 *pos,
    u32 count,
    const K22PolyFace56 *value_ptr);
void      CPhysicsOde_ComputePolyhedronVolumeAndInertia(
    const K22PolyhedronData *poly,
    K22InertiaCacheEntry *out_entry);
s32       CPhysicsOde_FindCachedMeshInertiaIndex(K22PhysicsBody *body);
void      CPhysicsOde_ConvertMassIntegralsToComAndInertiaTensor(
    const K22InertiaCacheEntry *entry,
    void *mass_bits,
    const K22Vec3f *com_offset,
    void *out_inertia);

/* Module functions (physics/ode_inertia_ext) */
void K22_THISCALL CPhysicsOde_ResizeInertiaCache88Vector(
    K22InertiaCacheVec *self,
    u32 new_size,
    K22InertiaCacheEntry fill_val);
void K22_THISCALL CPhysicsOde_ResizePolyhedronFacesVector(
    K22PolyFace56Vec *self,
    u32 new_size,
    K22PolyFace56 fill_val);
void K22_THISCALL CPhysicsOde_ResizePolyhedronVerticesVector(
    K22Vec3dVec *self,
    u32 new_size,
    K22Vec3d fill_val);
void              CPhysicsOde_ComputeDefaultPolyhedronMassProps(void);
void K22_THISCALL CPhysicsOde_PushDefaultVertex44(void *vec, u32 count);
void K22_THISCALL CPhysicsOde_PushBackInertiaCache88(
    K22InertiaCacheVec *self,
    const K22InertiaCacheEntry *entry);
void              CPhysicsOde_ExtractMeshPolyhedronData(
    K22PhysicsBody *body,
    K22PolyhedronData *out_poly);
void              CPhysicsOde_ComputeMeshPolyhedronInertia(
    K22PhysicsBody *body,
    K22InertiaCacheEntry *out_entry);
void              CPhysicsOde_GetOrComputeMeshInertia(
    K22PhysicsBody *body,
    void *out_mass,
    const K22Vec3f *com_offset,
    void *out_inertia);

#endif /* K22_PHYSICS_ODE_INERTIA_EXT_H */

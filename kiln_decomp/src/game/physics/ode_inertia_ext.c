/* Mesh polyhedron extraction, volume/inertia computation, inertia cache, and vector resize helpers. */

#include "physics/ode_inertia_ext.h"
#include <stdlib.h>
#include <string.h>

/* Resizes the cached mesh inertia-integral vector up or down using fill_val for new slots. */
void K22_THISCALL CPhysicsOde_ResizeInertiaCache88Vector(
    OdeInertiaExtK22InertiaCacheVec *self,
    u32 new_size,
    OdeInertiaExtK22InertiaCacheEntry fill_val)
{
    u32 cur_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);

    if (cur_size < new_size) {
        CPhysicsOde_InsertStruct88VectorRange(self, self->last, new_size - cur_size, &fill_val);
        return;
    }

    if (self->first != NULL && new_size < cur_size) {
        OdeInertiaExtK22InertiaCacheEntry *out_iter = NULL;
        CPhysicsOde_EraseInertiaCache88Range(self, &out_iter, self->first + new_size, self->last);
    }
}

/* Resizes a polyhedron face vector up or down using fill_val for new slots. */
void K22_THISCALL CPhysicsOde_ResizePolyhedronFacesVector(
    OdeInertiaExtK22PolyFace56Vec *self,
    u32 new_size,
    OdeInertiaExtK22PolyFace56 fill_val)
{
    u32 cur_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);

    if (cur_size < new_size) {
        CPhysicsOde_InsertPolyFace56VectorRange(self, self->last, new_size - cur_size, &fill_val);
        return;
    }

    if (self->first != NULL && new_size < cur_size) {
        OdeInertiaExtK22PolyFace56 *out_iter = NULL;
        CPhysicsOde_ErasePolyhedronFacesRange(self, &out_iter, self->first + new_size, self->last);
    }
}

/* Resizes a double-precision vertex vector up or down using fill_val for new slots. */
void K22_THISCALL CPhysicsOde_ResizePolyhedronVerticesVector(
    OdeInertiaExtK22Vec3dVec *self,
    u32 new_size,
    K22Vec3d fill_val)
{
    u32 cur_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);

    if (cur_size < new_size) {
        CPhysicsOde_InsertVec3DoubleVectorRange(self, self->last, new_size - cur_size, &fill_val);
        return;
    }

    if (self->first != NULL && new_size < cur_size) {
        K22Vec3d *erase_pos = self->first + new_size;
        if (erase_pos != self->last) {
            CPhysicsOde_CopyVec3DoubleVectorForward(self->last, self->last, erase_pos);
            self->last = erase_pos;
        }
    }
}

/* Clears the global cached mesh inertia entries during physics shutdown. */
void CPhysicsOde_ComputeDefaultPolyhedronMassProps(void)
{
    OdeInertiaExtK22InertiaCacheVec *cache = (OdeInertiaExtK22InertiaCacheVec *)(void *)&g_phys_state_66;
    OdeInertiaExtK22InertiaCacheEntry empty_entry;

    memset(&empty_entry, 0, sizeof(empty_entry));
    CPhysicsOde_ResizeInertiaCache88Vector(cache, 0U, empty_entry);
}

/* Resizes a 44-byte vertex vector using a zero-initialized default vertex record. */
void K22_THISCALL CPhysicsOde_PushDefaultVertex44(void *vec, u32 count)
{
    K22Vertex44 zero_vertex;

    memset(&zero_vertex, 0, sizeof(zero_vertex));
    CPhysicsOde_ResizeVertex44Vector(vec, count, zero_vertex);
}

/* Appends an inertia cache entry to the cache vector, growing storage if full. */
void K22_THISCALL CPhysicsOde_PushBackInertiaCache88(
    OdeInertiaExtK22InertiaCacheVec *self,
    const OdeInertiaExtK22InertiaCacheEntry *entry)
{
    u32 cur_size = (self->first == NULL) ? 0U : (u32)(self->last - self->first);

    if (self->first != NULL && cur_size < (u32)(self->end - self->first)) {
        CPhysicsOde_FillInertiaCache88Range(self->last, 1U, entry);
        self->last += 1;
        return;
    }

    {
        OdeInertiaExtK22InertiaCacheEntry *out_iter = NULL;
        CPhysicsOde_InsertInertiaCache88Element(self, &out_iter, self->last, entry);
    }
}

/* Extracts mesh vertices and non-degenerate triangle faces into polyhedron storage. */
void CPhysicsOde_ExtractMeshPolyhedronData(
    K22PhysicsBody *body,
    K22PolyhedronData *out_poly)
{
    const K22InertiaCollider *collider =
        (const K22InertiaCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
    K22InertiaGeom *geom = collider->primary_geom;
    K22Vec3d zero_vertex;
    OdeInertiaExtK22PolyFace56 zero_face;
    s32 mesh_face_idx = 0;
    s32 write_idx = 0;

    out_poly->num_vertices = geom->lpVtbl->get_vertex_count(geom);
    out_poly->num_faces = geom->lpVtbl->get_face_count(geom);

    memset(&zero_vertex, 0, sizeof(zero_vertex));
    CPhysicsOde_ResizePolyhedronVerticesVector(&out_poly->vertices, out_poly->num_vertices, zero_vertex);

    memset(&zero_face, 0, sizeof(zero_face));
    CPhysicsOde_ResizePolyhedronFacesVector(&out_poly->faces, out_poly->num_faces, zero_face);

    geom->lpVtbl->copy_vertices(geom, &out_poly->vertices);

    while (write_idx < (s32)out_poly->num_faces) {
        K22Vec3f face_normal;
        f32 face_dist = 0.0f;

        geom->lpVtbl->get_face_plane(geom, mesh_face_idx, &face_normal, &face_dist);
        if (CMath_IsVectorNearlyZero(&face_normal)) {
            mesh_face_idx += 1;
            write_idx -= 1;
            out_poly->num_faces -= 1U;
        } else {
            u32 tri_indices[K22_POLY_FACE_TRIANGLE_VERTS];
            OdeInertiaExtK22PolyFace56 *dst_face = &out_poly->faces.first[write_idx];

            geom->lpVtbl->get_face_indices(geom, mesh_face_idx, tri_indices);
            mesh_face_idx += 1;
            dst_face->num_verts = K22_POLY_FACE_TRIANGLE_VERTS;
            dst_face->vertex_indices[0] = tri_indices[0];
            dst_face->vertex_indices[1] = tri_indices[1];
            dst_face->vertex_indices[2] = tri_indices[2];
            dst_face->normal.x = (f64)face_normal.x;
            dst_face->normal.y = (f64)face_normal.y;
            dst_face->normal.z = (f64)face_normal.z;
            dst_face->plane_dist = (f64)face_dist;
            dst_face->polyhedron_owner = out_poly;
        }
        write_idx += 1;
    }
}

/* Builds a temporary polyhedron from a body's mesh and integrates its volume and inertia. */
void CPhysicsOde_ComputeMeshPolyhedronInertia(
    K22PhysicsBody *body,
    OdeInertiaExtK22InertiaCacheEntry *out_entry)
{
    K22PolyhedronData poly;

    memset(&poly, 0, sizeof(poly));
    CPhysicsOde_ExtractMeshPolyhedronData(body, &poly);
    CPhysicsOde_ComputePolyhedronVolumeAndInertia(&poly, out_entry);

    if (poly.faces.first != NULL) {
        free(poly.faces.first);
    }
    poly.faces.first = NULL;
    poly.faces.last = NULL;
    poly.faces.end = NULL;

    if (poly.vertices.first != NULL) {
        free(poly.vertices.first);
    }
}

/* Returns cached polyhedron inertia for body's mesh asset or computes and caches it. */
void CPhysicsOde_GetOrComputeMeshInertia(
    K22PhysicsBody *body,
    void *out_mass,
    const K22Vec3f *com_offset,
    void *out_inertia)
{
    s32 cache_idx = CPhysicsOde_FindCachedMeshInertiaIndex(body);

    if (cache_idx >= 0) {
        const OdeInertiaExtK22InertiaCacheEntry *cache_entries =
            (const OdeInertiaExtK22InertiaCacheEntry *)(uintptr_t)g_phys_state_67;
        CPhysicsOde_ConvertMassIntegralsToComAndInertiaTensor(
            &cache_entries[cache_idx],
            out_mass,
            com_offset,
            out_inertia);
        return;
    }

    {
        const K22InertiaCollider *collider =
            (const K22InertiaCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
        K22InertiaGeom *geom = (collider->use_primary == 0U)
            ? collider->secondary_geom
            : collider->primary_geom;
        const K22InertiaEntity *entity = (const K22InertiaEntity *)geom->lpVtbl->get_entity(geom);
        OdeInertiaExtK22InertiaCacheEntry entry;

        memset(&entry, 0, sizeof(entry));
        entry.mesh_id = (u32)(uintptr_t)entity->asset;
        CPhysicsOde_ComputeMeshPolyhedronInertia(body, &entry);
        CPhysicsOde_PushBackInertiaCache88((OdeInertiaExtK22InertiaCacheVec *)(void *)&g_phys_state_66, &entry);
        CPhysicsOde_ConvertMassIntegralsToComAndInertiaTensor(
            &entry,
            out_mass,
            com_offset,
            out_inertia);
    }
}

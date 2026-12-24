/* Core ODE polyhedron inertia vector fill/copy/erase primitives and tensor zero helper. */

#include "physics/ode_inertia_core.h"
#include <stdlib.h>

/* Exception cleanup handler for InsertPolyFace56VectorRange: frees temporary buffer. */
void CPhysicsOde_CatchInsertPolyFace56Vector(void *allocated_buf)
{
    free(allocated_buf);
}

/* Returns the element count of a 44-byte vertex vector. */
s32 K22_THISCALL CPhysicsOde_GetVertex44VectorSize(const K22InertiaVertex44Vec *self)
{
    if (self->first == NULL) {
        return 0;
    }
    return (s32)(self->last - self->first);
}

/* Returns the element count of an 88-byte polyhedron inertia cache vector. */
s32 K22_THISCALL CPhysicsOde_GetPolyhedronPropsVectorSize(const OdeInertiaCoreK22InertiaCacheVec *self)
{
    if (self->first == NULL) {
        return 0;
    }
    return (s32)(self->last - self->first);
}

/* Zeros a 3x3 inertia tensor matrix and clears its diagonal-only flag. */
void K22_THISCALL CPhysicsOde_ZeroPolyhedronInertiaAccumulator(K22InertiaTensor3x3 *self)
{
    self->mat.m[0][0] = 0.0f;
    self->mat.m[0][1] = 0.0f;
    self->mat.m[0][2] = 0.0f;
    self->mat.m[1][0] = 0.0f;
    self->mat.m[1][1] = 0.0f;
    self->mat.m[1][2] = 0.0f;
    self->mat.m[2][0] = 0.0f;
    self->mat.m[2][1] = 0.0f;
    self->mat.m[2][2] = 0.0f;
    self->is_diagonal = 0U;
}

/* Returns the element count of a 56-byte polyhedron face vector. */
s32 K22_THISCALL CPhysicsOde_GetPolyFace56VectorSize(const K22PolyFace56Vec *self)
{
    if (self->first == NULL) {
        return 0;
    }
    return (s32)(self->last - self->first);
}

/* Frees any backing buffer owned by a 16-byte vector header and resets its pointers. */
void K22_THISCALL CPhysicsOde_TidyPolyVector(K22PolyVectorBase *self)
{
    if (self->first != NULL) {
        free(self->first);
    }
    self->first = NULL;
    self->last = NULL;
    self->end = NULL;
}

/* Fills [first, last) with copies of fill_val for 44-byte vertex records. */
void CPhysicsOde_FillVertex44Range(
    K22InertiaVertex44 *first,
    K22InertiaVertex44 *last,
    const K22InertiaVertex44 *fill_val)
{
    while (first != last) {
        *first = *fill_val;
        first += 1;
    }
}

/* Fills [first, last) with copies of fill_val for 88-byte inertia cache entries. */
void CPhysicsOde_FillPolyhedronPropsVectorRange(
    OdeInertiaCoreK22InertiaCacheEntry *first,
    OdeInertiaCoreK22InertiaCacheEntry *last,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val)
{
    while (first != last) {
        *first = *fill_val;
        first += 1;
    }
}

/* Fills [first, last) with copies of fill_val for 56-byte polyhedron face entries. */
void CPhysicsOde_FillPolyFace56VectorRange(
    K22PolyFace56 *first,
    K22PolyFace56 *last,
    const K22PolyFace56 *fill_val)
{
    while (first != last) {
        *first = *fill_val;
        first += 1;
    }
}

/* Copies [first, last) backward to dst_end for 44-byte vertex records. */
void CPhysicsOde_CopyBackwardVertex44Range(
    const K22InertiaVertex44 *first,
    const K22InertiaVertex44 *last,
    K22InertiaVertex44 *dst_end)
{
    while (first != last) {
        last -= 1;
        dst_end -= 1;
        *dst_end = *last;
    }
}

/* Copies [first, last) backward to dst_end for 88-byte inertia cache entries. */
void CPhysicsOde_CopyBackwardPolyhedronPropsVectorRange(
    const OdeInertiaCoreK22InertiaCacheEntry *first,
    const OdeInertiaCoreK22InertiaCacheEntry *last,
    OdeInertiaCoreK22InertiaCacheEntry *dst_end)
{
    while (first != last) {
        last -= 1;
        dst_end -= 1;
        *dst_end = *last;
    }
}

/* Copies [first, last) backward to dst_end for 56-byte polyhedron face entries. */
void CPhysicsOde_CopyBackwardPolyFace56VectorRange(
    const K22PolyFace56 *first,
    const K22PolyFace56 *last,
    K22PolyFace56 *dst_end)
{
    while (first != last) {
        last -= 1;
        dst_end -= 1;
        *dst_end = *last;
    }
}

/* Forward-copies [first, last) into dst for 44-byte vertex records and returns the end pointer. */
K22InertiaVertex44 *CPhysicsOde_CopyForwardVertex44Range(
    const K22InertiaVertex44 *first,
    const K22InertiaVertex44 *last,
    K22InertiaVertex44 *dst)
{
    for (; first != last; first += 1) {
        if (dst != NULL) {
            *dst = *first;
        }
        dst += 1;
    }
    return dst;
}

/* Frees the vertex and face vectors inside a polyhedron mesh descriptor. */
void K22_THISCALL CPhysicsOde_DestroyPolyhedronMassVectors(K22PolyhedronMeshData *self)
{
    if (self->faces.first != NULL) {
        free(self->faces.first);
    }
    self->faces.first = NULL;
    self->faces.last = NULL;
    self->faces.end = NULL;

    if (self->verts.first != NULL) {
        free(self->verts.first);
    }
    self->verts.first = NULL;
    self->verts.last = NULL;
    self->verts.end = NULL;
}

/* Erases [first, last) from an 88-byte inertia cache vector and stores first in *out_iter. */
OdeInertiaCoreK22InertiaCacheEntry **K22_THISCALL CPhysicsOde_EraseInertiaCache88Range(
    OdeInertiaCoreK22InertiaCacheVec *self,
    OdeInertiaCoreK22InertiaCacheEntry **out_iter,
    OdeInertiaCoreK22InertiaCacheEntry *first,
    OdeInertiaCoreK22InertiaCacheEntry *last)
{
    if (first != last) {
        OdeInertiaCoreK22InertiaCacheEntry *src = last;
        OdeInertiaCoreK22InertiaCacheEntry *dst = first;
        OdeInertiaCoreK22InertiaCacheEntry *end = self->last;

        while (src != end) {
            *dst = *src;
            dst += 1;
            src += 1;
        }
        self->last = dst;
    }
    *out_iter = first;
    return out_iter;
}

/* Erases [first, last) from a 56-byte polyhedron face vector and stores first in *out_iter. */
K22PolyFace56 **K22_THISCALL CPhysicsOde_ErasePolyhedronFacesRange(
    K22PolyFace56Vec *self,
    K22PolyFace56 **out_iter,
    K22PolyFace56 *first,
    K22PolyFace56 *last)
{
    if (first != last) {
        K22PolyFace56 *src = last;
        K22PolyFace56 *dst = first;
        K22PolyFace56 *end = self->last;

        while (src != end) {
            *dst = *src;
            dst += 1;
            src += 1;
        }
        self->last = dst;
    }
    *out_iter = first;
    return out_iter;
}

/* Initializes count uninitialized 88-byte inertia cache entries at dst from fill_val. */
void CPhysicsOde_FillInertiaCache88Range(
    OdeInertiaCoreK22InertiaCacheEntry *dst,
    u32 count,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val)
{
    while (count != 0U) {
        if (dst != NULL) {
            dst->integrals = fill_val->integrals;
            dst->asset = fill_val->asset;
        }
        dst += 1;
        count -= 1U;
    }
}

/* Initializes count uninitialized 56-byte polyhedron face entries at dst from fill_val. */
void CPhysicsOde_FillPolyhedronFacesRange(
    K22PolyFace56 *dst,
    u32 count,
    const K22PolyFace56 *fill_val)
{
    while (count != 0U) {
        if (dst != NULL) {
            dst->num_verts = fill_val->num_verts;
            dst->normal[0] = fill_val->normal[0];
            dst->normal[1] = fill_val->normal[1];
            dst->normal[2] = fill_val->normal[2];
            dst->plane_offset = fill_val->plane_offset;
            dst->vert_indices[0] = fill_val->vert_indices[0];
            dst->vert_indices[1] = fill_val->vert_indices[1];
            dst->vert_indices[2] = fill_val->vert_indices[2];
            dst->poly = fill_val->poly;
        }
        dst += 1;
        count -= 1U;
    }
}

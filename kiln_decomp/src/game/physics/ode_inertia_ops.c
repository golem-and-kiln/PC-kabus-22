/* ODE polyhedron Mirtich volume/inertia integration, inertia cache lookup, and vector management. */

#include "physics/ode_inertia_ops.h"
#include <math.h>
#include <stdlib.h>

static const void *const s_inertia_length_error_vtable[2] = {
    (const void *)CRT_ScalarDeletingDtor_StdString,
    NULL
};

static const void *const s_inertia_length_error_throw_info[4] = {
    NULL,
    (const void *)CRT_FreeStdStringStorage,
    NULL,
    NULL
};

static K22PhysicsInertiaState *get_inertia_state(void)
{
    return (K22PhysicsInertiaState *)&g_physics_and_asset_mgr;
}

static f64 get_vec3d_component(const K22Vec3d *vec, s32 axis)
{
    if (axis == 0) {
        return vec->x;
    }
    if (axis == 1) {
        return vec->y;
    }
    return vec->z;
}

static f64 get_face_normal_component(const K22PolyFace56 *face, s32 axis)
{
    return face->normal[axis];
}

static void add_moment_component(f64 *moments, s32 axis, f64 delta)
{
    moments[axis] += delta;
}

/* Forward-copies [first, last) of 88-byte inertia cache entries into dst and returns end pointer. */
OdeInertiaCoreK22InertiaCacheEntry *CPhysicsOde_CopyInertiaCache88Range(
    const OdeInertiaCoreK22InertiaCacheEntry *first,
    const OdeInertiaCoreK22InertiaCacheEntry *last,
    OdeInertiaCoreK22InertiaCacheEntry *dst)
{
    for (; first != last; first += 1) {
        if (dst != NULL) {
            dst->integrals = first->integrals;
            dst->asset = first->asset;
        }
        dst += 1;
    }
    return dst;
}

/* Forward-copies [first, last) of 56-byte polyhedron face records into dst and returns end pointer. */
K22PolyFace56 *CPhysicsOde_CopyPolyhedronFacesRange(
    const K22PolyFace56 *first,
    const K22PolyFace56 *last,
    K22PolyFace56 *dst)
{
    for (; first != last; first += 1) {
        if (dst != NULL) {
            dst->num_verts = first->num_verts;
            dst->normal[0] = first->normal[0];
            dst->normal[1] = first->normal[1];
            dst->normal[2] = first->normal[2];
            dst->plane_offset = first->plane_offset;
            dst->vert_indices[0] = first->vert_indices[0];
            dst->vert_indices[1] = first->vert_indices[1];
            dst->vert_indices[2] = first->vert_indices[2];
            dst->poly = first->poly;
        }
        dst += 1;
    }
    return dst;
}

/* Finds the 2D convex-hull pivot vertex with minimum Y (tie-breaking on largest X). */
s32 K22_THISCALL CPhysicsOde_ConvexHullFindPivotVertex(const K22ConvexHull2DState *self)
{
    s32 count = 0;
    f32 best_x;
    f32 best_y;
    s32 best_idx = 0;
    s32 i;

    if (self->pts_begin != NULL) {
        count = (s32)(self->pts_end - self->pts_begin);
    }
    best_x = self->pts_begin[0]->x;
    best_y = self->pts_begin[0]->y;
    if (count < 2) {
        return 0;
    }

    for (i = 1; i < count; i += 1) {
        const K22Vec2f *point = self->pts_begin[i];
        f32 point_y = point->y;

        if (point_y - K22_INERTIA_PIVOT_EPSILON_F <= best_y) {
            f32 point_x = point->x;
            bool should_replace = false;

            if (point_y + K22_INERTIA_PIVOT_EPSILON_F < best_y) {
                should_replace = true;
            } else {
                f32 diff_y = (f32)fabs((f64)(point_y - best_y));

                if (diff_y <= K22_INERTIA_PIVOT_EPSILON_F &&
                    point_x - K22_INERTIA_PIVOT_EPSILON_F > best_x) {
                    should_replace = true;
                }
            }
            if (should_replace) {
                best_x = point_x;
                best_y = point_y;
                best_idx = i;
            }
        }
    }
    return best_idx;
}

/* Evaluates 2D Green's-theorem projection integrals over a polygon face's projected edges. */
void CPhysicsOde_IntegratePolygonFaceMassMoments(const K22PolyFace56 *face)
{
    K22PhysicsInertiaState *state = get_inertia_state();
    s32 num_verts = face->num_verts;
    s32 i;

    state->pbbb = 0.0;
    state->pabb = 0.0;
    state->paab = 0.0;
    state->paaa = 0.0;
    state->pbb = 0.0;
    state->pab = 0.0;
    state->paa = 0.0;
    state->pb = 0.0;
    state->pa = 0.0;
    state->p1 = 0.0;

    for (i = 0; i < num_verts; i += 1) {
        const K22Vec3d *verts = face->poly->verts.first;
        const K22Vec3d *vert_cur = &verts[face->vert_indices[i]];
        const K22Vec3d *vert_next = &verts[face->vert_indices[(i + 1) % num_verts]];
        f64 a0 = get_vec3d_component(vert_cur, state->axis_a);
        f64 b0 = get_vec3d_component(vert_cur, state->axis_b);
        f64 a1 = get_vec3d_component(vert_next, state->axis_a);
        f64 b1 = get_vec3d_component(vert_next, state->axis_b);
        f64 delta_a = a1 - a0;
        f64 delta_b = b1 - b0;
        f64 a0_2 = a0 * a0;
        f64 a0_3 = a0_2 * a0;
        f64 a0_4 = a0_3 * a0;
        f64 b0_2 = b0 * b0;
        f64 b0_3 = b0_2 * b0;
        f64 b0_4 = b0_3 * b0;
        f64 a1_2 = a1 * a1;
        f64 a1_3 = a1_2 * a1;
        f64 b1_2 = b1 * b1;
        f64 b1_3 = b1_2 * b1;
        f64 sum_a = a1 + a0;
        f64 poly_a = a1 * sum_a + a0_2;
        f64 poly_aa = a1 * poly_a + a0_3;
        f64 poly_aaa = a1 * poly_aa + a0_4;
        f64 poly_b = b1 * (b1 + b0) + b0_2;
        f64 poly_bb = b1 * poly_b + b0_3;
        f64 poly_bbb = b1 * poly_bb + b0_4;
        f64 a1_a0_2 = 2.0 * a1 * a0;
        f64 mix_a_pos = 3.0 * a1_2 + a1_a0_2 + a0_2;
        f64 mix_a_neg = 3.0 * a0_2 + a1_a0_2 + a1_2;
        f64 mix_aab_0 = a0 * mix_a_neg + 4.0 * a0_3;
        f64 mix_aab_1 = a1 * mix_a_pos + 4.0 * a1_3;
        f64 mix_abb_1 = 4.0 * b1_3 + 3.0 * b1_2 * b0 + 2.0 * b1 * b0_2 + b0_3;
        f64 mix_abb_0 = b1_3 + 2.0 * b1_2 * b0 + 3.0 * b1 * b0_2 + 4.0 * b0_3;

        state->p1 += delta_b * sum_a;
        state->pa += delta_b * poly_a;
        state->paa += delta_b * poly_aa;
        state->paaa += delta_b * poly_aaa;
        state->pb += delta_a * poly_b;
        state->pbb += delta_a * poly_bb;
        state->pbbb += delta_a * poly_bbb;
        state->pab += delta_b * (b1 * mix_a_pos + b0 * mix_a_neg);
        state->paab += delta_b * (b1 * mix_aab_1 + b0 * mix_aab_0);
        state->pabb += delta_a * (a1 * mix_abb_1 + a0 * mix_abb_0);
    }

    state->p1 /= 2.0;
    state->pa /= 6.0;
    state->paa /= 12.0;
    state->paaa /= 20.0;
    state->pb /= -6.0;
    state->pbb /= -12.0;
    state->pbbb /= -20.0;
    state->pab /= 24.0;
    state->paab /= 60.0;
    state->pabb /= -60.0;
}

/* Exception cleanup handler for ConstructVertex44VectorWithPrototype: frees vector and rethrows. */
void CPhysicsOde_CatchConstructVertex44Vector(K22PolyVectorBase *vec)
{
    CPhysicsOde_TidyPolyVector(vec);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Appends count copies of fill_val to an uninitialized 56-byte face vector region. */
K22PolyFace56 *K22_THISCALL CPhysicsOde_AppendNPolyFace56VectorRange(
    K22PolyFace56Vec *self,
    K22PolyFace56 *dst,
    u32 count,
    const K22PolyFace56 *fill_val)
{
    (void)self;
    CPhysicsOde_FillPolyhedronFacesRange(dst, count, fill_val);
    return dst + count;
}

/* Appends count copies of fill_val to an uninitialized 88-byte inertia cache vector region. */
OdeInertiaCoreK22InertiaCacheEntry *K22_THISCALL CPhysicsOde_AppendNPolyhedronPropsVectorRange(
    OdeInertiaCoreK22InertiaCacheVec *self,
    OdeInertiaCoreK22InertiaCacheEntry *dst,
    u32 count,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val)
{
    (void)self;
    CPhysicsOde_FillInertiaCache88Range(dst, count, fill_val);
    return dst + count;
}

/* Converts raw polyhedron volume moments into a centered 3x3 inertia tensor scaled by mass. */
void CPhysicsOde_ConvertMassIntegralsToComAndInertiaTensor(
    const K22PolyMassIntegrals *integrals,
    f32 mass,
    const K22Vec3f *com_offset,
    K22InertiaTensor3x3 *out_inertia)
{
    f64 total_mass = (f64)mass;
    f64 density = total_mass / integrals->volume;
    f64 com_x = integrals->first_moments[0] / integrals->volume;
    f64 com_y = integrals->first_moments[1] / integrals->volume;
    f64 com_z = integrals->first_moments[2] / integrals->volume;
    f64 ixx = (integrals->diag_moments[1] + integrals->diag_moments[2]) * density -
              (com_y * com_y + com_z * com_z) * total_mass;
    f64 iyy = (integrals->diag_moments[2] + integrals->diag_moments[0]) * density -
              (com_z * com_z + com_x * com_x) * total_mass;
    f64 izz = (integrals->diag_moments[0] + integrals->diag_moments[1]) * density -
              (com_x * com_x + com_y * com_y) * total_mass;
    f64 ixy = com_x * com_y * total_mass - integrals->prod_moments[0] * density;
    f64 iyz = com_y * com_z * total_mass - integrals->prod_moments[1] * density;
    f64 izx = com_z * com_x * total_mass - integrals->prod_moments[2] * density;

    (void)com_offset;

    if (fabs(ixy) < K22_INERTIA_TENSOR_DIAG_EPS &&
        fabs(izx) < K22_INERTIA_TENSOR_DIAG_EPS &&
        fabs(iyz) < K22_INERTIA_TENSOR_DIAG_EPS) {
        CPhysicsOde_ZeroPolyhedronInertiaAccumulator(out_inertia);
        out_inertia->mat.m[0][0] = (f32)ixx;
        out_inertia->mat.m[1][1] = (f32)iyy;
        out_inertia->mat.m[2][2] = (f32)izz;
        out_inertia->is_diagonal = 1U;
        return;
    }

    out_inertia->mat.m[0][0] = (f32)ixx;
    out_inertia->mat.m[0][1] = (f32)ixy;
    out_inertia->mat.m[0][2] = (f32)izx;
    out_inertia->mat.m[1][0] = (f32)ixy;
    out_inertia->mat.m[1][1] = (f32)iyy;
    out_inertia->mat.m[1][2] = (f32)iyz;
    out_inertia->mat.m[2][0] = (f32)izx;
    out_inertia->mat.m[2][1] = (f32)iyz;
    out_inertia->mat.m[2][2] = (f32)izz;
    out_inertia->is_diagonal = 0U;
}

/* Lifts 2D face projection integrals into 3D face volume-moment contributions. */
void CPhysicsOde_ProjectFaceVolumeIntegrals3D(const K22PolyFace56 *face)
{
    K22PhysicsInertiaState *state = get_inertia_state();
    f64 plane_w;
    f64 inv_nc;
    f64 inv_nc2;
    f64 inv_nc3;
    f64 inv_nc4;
    f64 norm_a;
    f64 norm_b;
    f64 w_p1;
    f64 linear_ab;
    f64 quad_ab;

    CPhysicsOde_IntegratePolygonFaceMassMoments(face);

    plane_w = face->plane_offset;
    inv_nc = 1.0 / get_face_normal_component(face, state->axis_c);
    inv_nc2 = inv_nc * inv_nc;
    inv_nc3 = inv_nc2 * inv_nc;
    inv_nc4 = inv_nc3 * inv_nc;

    norm_a = get_face_normal_component(face, state->axis_a);
    norm_b = get_face_normal_component(face, state->axis_b);

    state->fa = inv_nc * state->pa;
    state->fb = inv_nc * state->pb;
    w_p1 = plane_w * state->p1;
    linear_ab = norm_a * state->pa + norm_b * state->pb;
    state->fc = -inv_nc2 * (linear_ab + w_p1);

    state->faa = inv_nc * state->paa;
    state->fbb = inv_nc * state->pbb;
    quad_ab = norm_a * norm_a * state->paa +
              2.0 * norm_a * norm_b * state->pab +
              norm_b * norm_b * state->pbb;
    state->fcc = inv_nc3 * (quad_ab + plane_w * (2.0 * linear_ab + w_p1));

    state->faaa = inv_nc * state->paaa;
    state->fbbb = inv_nc * state->pbbb;
    state->fccc = -inv_nc4 * (
        norm_a * norm_a * norm_a * state->paaa +
        3.0 * norm_a * norm_a * norm_b * state->paab +
        3.0 * norm_a * norm_b * norm_b * state->pabb +
        norm_b * norm_b * norm_b * state->pbbb +
        plane_w * (3.0 * quad_ab + plane_w * (3.0 * linear_ab + w_p1))
    );

    state->faab = inv_nc * state->paab;
    state->fbbc = -inv_nc2 * (norm_a * state->pabb + norm_b * state->pbbb + plane_w * state->pbb);
    state->fcca = inv_nc3 * (
        norm_a * norm_a * state->paaa +
        2.0 * norm_a * norm_b * state->paab +
        norm_b * norm_b * state->pabb +
        plane_w * (2.0 * (norm_a * state->paa + norm_b * state->pab) + plane_w * state->pa)
    );
}

/* Searches the global polyhedron inertia cache for a matching entity mesh asset pointer. */
s32 CPhysicsOde_FindCachedMeshInertiaIndex(void *body)
{
    OdeInertiaOpsK22InertiaCollider *collider = (OdeInertiaOpsK22InertiaCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
    K22InertiaGeom *geom = (collider->use_primary != 0U) ? collider->primary_geom : collider->secondary_geom;
    const OdeInertiaOpsK22InertiaEntity *entity = geom->lpVtbl->get_entity(geom);
    const OdeInertiaCoreK22InertiaCacheVec *cache = &get_inertia_state()->inertia_cache;
    s32 count = 0;
    s32 i;

    if (cache->first != NULL) {
        count = (s32)(cache->last - cache->first);
    }
    for (i = 0; i < count; i += 1) {
        if (cache->first[i].asset == entity->asset) {
            return i;
        }
    }
    return -1;
}

/* Integrates volume, first moments, and second/product moments over all polyhedron faces. */
void CPhysicsOde_ComputePolyhedronVolumeAndInertia(
    const K22PolyhedronMeshData *poly,
    K22PolyMassIntegrals *out_integrals)
{
    K22PhysicsInertiaState *state = get_inertia_state();
    s32 face_idx;

    out_integrals->volume = 0.0;
    out_integrals->first_moments[0] = 0.0;
    out_integrals->first_moments[1] = 0.0;
    out_integrals->first_moments[2] = 0.0;
    out_integrals->diag_moments[0] = 0.0;
    out_integrals->diag_moments[1] = 0.0;
    out_integrals->diag_moments[2] = 0.0;
    out_integrals->prod_moments[0] = 0.0;
    out_integrals->prod_moments[1] = 0.0;
    out_integrals->prod_moments[2] = 0.0;

    for (face_idx = 0; face_idx < poly->num_faces; face_idx += 1) {
        const K22PolyFace56 *face = &poly->faces.first[face_idx];
        f64 nx_abs = fabs(face->normal[0]);
        f64 ny_abs = fabs(face->normal[1]);
        f64 nz_abs = fabs(face->normal[2]);
        s32 axis_a;
        s32 axis_b;
        s32 axis_c;
        f64 vol_term;

        if (nx_abs > ny_abs && nx_abs > nz_abs) {
            axis_c = 0;
        } else {
            axis_c = (ny_abs > nz_abs) ? 1 : 2;
        }
        axis_a = (axis_c + 1) % K22_INERTIA_AXIS_COUNT;
        axis_b = (axis_a + 1) % K22_INERTIA_AXIS_COUNT;

        state->axis_c = axis_c;
        state->axis_a = axis_a;
        state->axis_b = axis_b;

        CPhysicsOde_ProjectFaceVolumeIntegrals3D(face);

        if (axis_a == 0) {
            vol_term = state->fa;
        } else if (axis_b == 0) {
            vol_term = state->fb;
        } else {
            vol_term = state->fc;
        }
        out_integrals->volume += face->normal[0] * vol_term;

        add_moment_component(out_integrals->first_moments, axis_a, face->normal[axis_a] * state->faa);
        add_moment_component(out_integrals->first_moments, axis_b, face->normal[axis_b] * state->fbb);
        add_moment_component(out_integrals->first_moments, axis_c, face->normal[axis_c] * state->fcc);

        add_moment_component(out_integrals->diag_moments, axis_a, face->normal[axis_a] * state->faaa);
        add_moment_component(out_integrals->diag_moments, axis_b, face->normal[axis_b] * state->fbbb);
        add_moment_component(out_integrals->diag_moments, axis_c, face->normal[axis_c] * state->fccc);

        add_moment_component(out_integrals->prod_moments, axis_a, face->normal[axis_a] * state->faab);
        add_moment_component(out_integrals->prod_moments, axis_b, face->normal[axis_b] * state->fbbc);
        add_moment_component(out_integrals->prod_moments, axis_c, face->normal[axis_c] * state->fcca);
    }

    out_integrals->first_moments[0] /= 2.0;
    out_integrals->first_moments[1] /= 2.0;
    out_integrals->first_moments[2] /= 2.0;
    out_integrals->diag_moments[0] /= 3.0;
    out_integrals->diag_moments[1] /= 3.0;
    out_integrals->diag_moments[2] /= 3.0;
    out_integrals->prod_moments[0] /= 2.0;
    out_integrals->prod_moments[1] /= 2.0;
    out_integrals->prod_moments[2] /= 2.0;
}

/* Throws an MSVC std::length_error exception for 44-byte vertex vector overflow. */
void CPhysicsOde_ThrowVertex44VectorTooLongError(void)
{
    K22StdString msg_str;
    K22StdLogicError exc;

    msg_str.res = K22_STD_STRING_SSO_INIT;
    msg_str.size = 0U;
    msg_str.storage.inline_buf[0] = '\0';
    CRT_StringAssignCharBuffer(&msg_str, "vector<T> too long", K22_INERTIA_LEN_ERR_STR_LEN);
    CRT_ConstructExceptionWithString(&exc, &msg_str);
    exc.vtable = s_inertia_length_error_vtable;
    crt_CxxThrowException_8(&exc, s_inertia_length_error_throw_info);
}

/* Throws an MSVC std::length_error exception for polyhedron face/cache vector overflow. */
void CPhysicsOde_ThrowPolyhedronVectorLengthError(void)
{
    K22StdString msg_str;
    K22StdLogicError exc;

    msg_str.res = K22_STD_STRING_SSO_INIT;
    msg_str.size = 0U;
    msg_str.storage.inline_buf[0] = '\0';
    CRT_StringAssignCharBuffer(&msg_str, "vector<T> too long", K22_INERTIA_LEN_ERR_STR_LEN);
    CRT_ConstructExceptionWithString(&exc, &msg_str);
    exc.vtable = s_inertia_length_error_vtable;
    crt_CxxThrowException_8(&exc, s_inertia_length_error_throw_info);
}

/* Constructs a 44-byte vertex vector pre-populated with count copies of *fill_val. */
void K22_THISCALL CPhysicsOde_ConstructVertex44VectorWithPrototype(
    K22InertiaVertex44Vec *self,
    u32 count,
    const K22InertiaVertex44 *fill_val)
{
    self->first = NULL;
    self->last = NULL;
    self->end = NULL;
    if (count != 0U) {
        u32 alloc_bytes;
        K22InertiaVertex44 *buffer;

        if (count > K22_INERTIA_VERTEX44_MAX_LEN) {
            CPhysicsOde_ThrowVertex44VectorTooLongError();
        }
        alloc_bytes = count * (u32)sizeof(K22InertiaVertex44);
        buffer = (K22InertiaVertex44 *)crt_operator_new(alloc_bytes);
        self->end = buffer + count;
        self->first = buffer;
        self->last = buffer;
        CWorldEntityMgr_CopyVertexRecords44(buffer, count, fill_val);
        self->last = buffer + count;
    }
}

/* Inserts count copies of *fill_val at pos inside a 44-byte vertex vector. */
void K22_THISCALL CPhysicsOde_InsertVertex44VectorRange(
    K22InertiaVertex44Vec *self,
    K22InertiaVertex44 *pos,
    u32 count,
    const K22InertiaVertex44 *fill_val)
{
    K22InertiaVertex44 fill_copy = *fill_val;
    u32 cur_cap = 0U;
    u32 cur_size = 0U;

    if (self->first != NULL) {
        cur_cap = (u32)(self->end - self->first);
    }
    if (count == 0U) {
        return;
    }
    if (self->first != NULL) {
        cur_size = (u32)(self->last - self->first);
    }
    if (K22_INERTIA_VERTEX44_MAX_LEN - cur_size < count) {
        CPhysicsOde_ThrowVertex44VectorTooLongError();
    }

    if (cur_cap < cur_size + count) {
        u32 new_cap;
        K22InertiaVertex44 *new_buf;
        K22InertiaVertex44 *mid_pos;

        if (K22_INERTIA_VERTEX44_MAX_LEN - (cur_cap >> 1) < cur_cap) {
            new_cap = 0U;
        } else {
            new_cap = cur_cap + (cur_cap >> 1);
        }
        if (new_cap < cur_size + count) {
            new_cap = (u32)CPhysicsOde_GetVertex44VectorSize(self) + count;
        }
        new_buf = (K22InertiaVertex44 *)crt_operator_new(
            new_cap * (u32)sizeof(K22InertiaVertex44)
        );
        mid_pos = CPhysicsOde_CopyForwardVertex44Range(self->first, pos, new_buf);
        CWorldEntityMgr_CopyVertexRecords44(mid_pos, count, &fill_copy);
        CPhysicsOde_CopyForwardVertex44Range(pos, self->last, mid_pos + count);
        if (self->first != NULL) {
            free(self->first);
        }
        self->end = new_buf + new_cap;
        self->last = new_buf + cur_size + count;
        self->first = new_buf;
        return;
    }

    if ((u32)(self->last - pos) < count) {
        K22InertiaVertex44 *old_last = self->last;
        u32 tail_count = (u32)(old_last - pos);

        CPhysicsOde_CopyForwardVertex44Range(pos, old_last, pos + count);
        CWorldEntityMgr_AppendVertexData44(old_last, count - tail_count, &fill_copy);
        self->last = old_last + count;
        CPhysicsOde_FillVertex44Range(pos, old_last, &fill_copy);
        return;
    }

    {
        K22InertiaVertex44 *old_last = self->last;
        K22InertiaVertex44 *split_pos = old_last - count;

        self->last = CPhysicsOde_CopyForwardVertex44Range(split_pos, old_last, old_last);
        CPhysicsOde_CopyBackwardVertex44Range(pos, split_pos, old_last);
        CPhysicsOde_FillVertex44Range(pos, pos + count, &fill_copy);
    }
}

/* Inserts count copies of *fill_val at pos inside a 56-byte polyhedron face vector. */
void K22_THISCALL CPhysicsOde_InsertPolyFace56VectorRange(
    K22PolyFace56Vec *self,
    K22PolyFace56 *pos,
    u32 count,
    const K22PolyFace56 *fill_val)
{
    K22PolyFace56 fill_copy = *fill_val;
    u32 cur_cap = 0U;
    u32 cur_size = 0U;

    if (self->first != NULL) {
        cur_cap = (u32)(self->end - self->first);
    }
    if (count == 0U) {
        return;
    }
    if (self->first != NULL) {
        cur_size = (u32)(self->last - self->first);
    }
    if (K22_INERTIA_POLYFACE56_MAX_LEN - cur_size < count) {
        CPhysicsOde_ThrowPolyhedronVectorLengthError();
    }

    if (cur_cap < cur_size + count) {
        u32 new_cap;
        K22PolyFace56 *new_buf;
        K22PolyFace56 *mid_pos;

        if (K22_INERTIA_POLYFACE56_MAX_LEN - (cur_cap >> 1) < cur_cap) {
            new_cap = 0U;
        } else {
            new_cap = cur_cap + (cur_cap >> 1);
        }
        if (new_cap < cur_size + count) {
            new_cap = (u32)CPhysicsOde_GetPolyFace56VectorSize(self) + count;
        }
        new_buf = (K22PolyFace56 *)crt_operator_new(new_cap * (u32)sizeof(K22PolyFace56));
        mid_pos = CPhysicsOde_CopyPolyhedronFacesRange(self->first, pos, new_buf);
        CPhysicsOde_FillPolyhedronFacesRange(mid_pos, count, &fill_copy);
        CPhysicsOde_CopyPolyhedronFacesRange(pos, self->last, mid_pos + count);
        if (self->first != NULL) {
            free(self->first);
        }
        self->end = new_buf + new_cap;
        self->last = new_buf + cur_size + count;
        self->first = new_buf;
        return;
    }

    if ((u32)(self->last - pos) < count) {
        K22PolyFace56 *old_last = self->last;
        u32 tail_count = (u32)(old_last - pos);

        CPhysicsOde_CopyPolyhedronFacesRange(pos, old_last, pos + count);
        CPhysicsOde_AppendNPolyFace56VectorRange(self, old_last, count - tail_count, &fill_copy);
        self->last = old_last + count;
        CPhysicsOde_FillPolyFace56VectorRange(pos, old_last, &fill_copy);
        return;
    }

    {
        K22PolyFace56 *old_last = self->last;
        K22PolyFace56 *split_pos = old_last - count;

        self->last = CPhysicsOde_CopyPolyhedronFacesRange(split_pos, old_last, old_last);
        CPhysicsOde_CopyBackwardPolyFace56VectorRange(pos, split_pos, old_last);
        CPhysicsOde_FillPolyFace56VectorRange(pos, pos + count, &fill_copy);
    }
}

/* Inserts a single 88-byte inertia cache entry at pos and returns its updated iterator. */
void K22_THISCALL CPhysicsOde_InsertInertiaCache88Element(
    OdeInertiaCoreK22InertiaCacheVec *self,
    OdeInertiaCoreK22InertiaCacheEntry **out_iter,
    OdeInertiaCoreK22InertiaCacheEntry *pos,
    const OdeInertiaCoreK22InertiaCacheEntry *fill_val)
{
    ptrdiff_t insert_index = 0;

    if (self->first != NULL && self->last != self->first) {
        insert_index = pos - self->first;
    }
    CPhysicsOde_InsertStruct88VectorRange(self, pos, 1U, fill_val);
    *out_iter = self->first + insert_index;
}

/* Resizes a 44-byte vertex vector to new_size, filling new elements with fill_val. */
void K22_THISCALL CPhysicsOde_ResizeVertex44Vector(
    K22InertiaVertex44Vec *self,
    u32 new_size,
    K22InertiaVertex44 fill_val)
{
    u32 cur_size = 0U;

    if (self->first != NULL) {
        cur_size = (u32)(self->last - self->first);
    }
    if (cur_size < new_size) {
        CPhysicsOde_InsertVertex44VectorRange(self, self->last, new_size - cur_size, &fill_val);
        return;
    }
    if (self->first != NULL && new_size < cur_size) {
        K22InertiaVertex44 *erase_iter = NULL;

        CWorldEntityMgr_EraseRange44(self, &erase_iter, self->first + new_size, self->last);
    }
}

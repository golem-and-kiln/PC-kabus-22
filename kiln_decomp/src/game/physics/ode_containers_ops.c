/* ODE physics body state/force dispatchers, simulation worker thread, convex hull ops, and save-stream serialization. */

#include "physics/ode_containers_ops.h"
#include <stdlib.h>
#include <string.h>

static f32 read_phys_f32(u32 raw_bits)
{
    f32 value = 0.0f;

    memcpy(&value, &raw_bits, sizeof(value));
    return value;
}

static s32 get_serialized_body_count(void)
{
    if (g_phys_state_42 == 0U) {
        return 0;
    }
    return (s32)((s32)(g_phys_state_43 - g_phys_state_42) >> 2);
}

static K22PhysicsBodySerializer **get_serialized_body_begin(void)
{
    return (K22PhysicsBodySerializer **)(uintptr_t)g_phys_state_42;
}

/* Sets an ODE body's gravity/activation state and world force vector. */
void K22_THISCALL CPhysicsOde_PhysicsSetActiveAndPosition(
    K22PhysicsBody *self,
    u8 active_flag,
    f32 force_x,
    f32 force_y,
    f32 force_z)
{
    s32 enable = (active_flag != 0U) ? 1 : 0;

    mw_proc_00583cd0(self->lpVtbl->get_ode_body(self), enable);
    mw_proc_00583d40(self->lpVtbl->get_ode_body(self), force_x, force_y, force_z);
}

/* Copies 24-byte vector elements in [first, last) to dst (skipping writes when dst is NULL). */
void CPhysicsOde_Copy24ByteElements(const K22Vec3d *first, const K22Vec3d *last, K22Vec3d *dst)
{
    for (; first != last; first += 1) {
        if (dst != NULL) {
            *dst = *first;
        }
        dst += 1;
    }
}

/* Destroys the 100-entry contact pool array and its underlying ODE container storage. */
void K22_THISCALL CPhysicsOde_DestroyObjectPool100(K22PhysicsContactPool100 *self)
{
    crt_eh_vector_destructor_iterator(
        self->entries,
        K22_PHYS_POOL100_STRIDE,
        K22_PHYS_POOL100_COUNT,
        (void *)Acknex_NoOpPortalHook);
    mw_proc_0059f0d0(self);
}

/* Reads the ODE 3x4 rotation matrix from a geom into a 3x3 tagged matrix and clears its dirty flag. */
void K22_THISCALL CPhysicsOde_PhysicsGetRotationMatrix(K22PhysicsGeom *self, OdeRigidbodyCoreK22TaggedMat3x3 *out_mat)
{
    const f32 *ode_rot = mw_proc_005850e0(self->lpVtbl->get_ode_geom_alt(self));

    out_mat->mat.m[0][0] = ode_rot[0];
    out_mat->mat.m[0][1] = ode_rot[1];
    out_mat->mat.m[0][2] = ode_rot[2];
    out_mat->mat.m[1][0] = ode_rot[4];
    out_mat->mat.m[1][1] = ode_rot[5];
    out_mat->mat.m[1][2] = ode_rot[6];
    out_mat->mat.m[2][0] = ode_rot[8];
    out_mat->mat.m[2][1] = ode_rot[9];
    out_mat->mat.m[2][2] = ode_rot[10];
    out_mat->is_dirty = 0U;
}

/* Converts an ODE position vector and 3x4 rotation matrix into a double-precision 4x4 matrix. */
void CPhysicsOde_ConvertOdeTransformToMatrix4x4(const K22Vec3f *pos, const f32 *ode_rot, f64 *out_mat)
{
    out_mat[0] = (f64)ode_rot[0];
    out_mat[4] = (f64)ode_rot[1];
    out_mat[8] = (f64)ode_rot[2];
    out_mat[1] = (f64)ode_rot[4];
    out_mat[5] = (f64)ode_rot[5];
    out_mat[9] = (f64)ode_rot[6];
    out_mat[2] = (f64)ode_rot[8];
    out_mat[6] = (f64)ode_rot[9];
    out_mat[10] = (f64)ode_rot[10];
    out_mat[12] = (f64)pos->x;
    out_mat[13] = (f64)pos->y;
    out_mat[14] = (f64)pos->z;
    out_mat[3] = 0.0;
    out_mat[7] = 0.0;
    out_mat[11] = 0.0;
    out_mat[15] = 1.0;
}

/* Worker thread loop that waits for step/exit events and advances the ODE world simulation. */
u32 K22_COM_CALL CPhysicsOde_PhysicsThreadWorkerProc(void *thread_arg)
{
    HANDLE wait_handles[K22_PHYS_WORKER_EVENT_COUNT];

    (void)thread_arg;
    wait_handles[0] = (HANDLE)(uintptr_t)g_phys_state_32;
    wait_handles[1] = (HANDLE)(uintptr_t)g_phys_state_31;

    while (WaitForMultipleObjects(K22_PHYS_WORKER_EVENT_COUNT, wait_handles, FALSE, INFINITE) == WAIT_OBJECT_0) {
        s32 iterations = (s32)(*g_ack_ph_iterations >> K22_ACKNEX_VAR_SHIFT);
        f32 step_dt = read_phys_f32(g_phys_state_34);
        void *ode_world = (void *)(uintptr_t)g_phys_state_27;

        if (iterations < 1) {
            mw_proc_00584250(ode_world, step_dt);
        } else {
            mw_proc_005842f0(ode_world, (u32)iterations);
            mw_proc_00584270(ode_world, step_dt);
        }
        SetEvent((HANDLE)(uintptr_t)g_phys_state_33);
    }

    return 1U;
}

/* Queries vtable slot +0x30 on a collision target and resolves its Acknex script/body pointer. */
void *K22_THISCALL CPhysicsOde_GetScriptTargetByVtbl30(void *target_obj)
{
    K22PhysicsGeom *geom = (K22PhysicsGeom *)target_obj;
    const AcknexTypesSTRING *str_obj = (const AcknexTypesSTRING *)geom->lpVtbl->get_ode_geom_alt(geom);

    return (void *)Acknex_ExecImpl(str_obj);
}

/* Queries vtable slot +0x2C on a physics geom and resolves its Acknex physics body pointer. */
K22PhysicsBody *K22_THISCALL CPhysicsOde_GetScriptTargetByVtbl2C(K22PhysicsGeom *geom)
{
    const AcknexTypesSTRING *str_obj = (const AcknexTypesSTRING *)geom->lpVtbl->get_ode_geom(geom);

    return (K22PhysicsBody *)(void *)Acknex_ExecImpl(str_obj);
}

/* Fills count K22Vec3d elements starting at dst with *value and returns dst + count. */
K22Vec3d *K22_COM_CALL CPhysicsOde_AppendNVec3DoubleVectorRange(K22Vec3d *dst, u32 count, const K22Vec3d *value)
{
    CPhysicsOde_FillNVec3DoubleVectorRange(dst, count, value);
    return dst + count;
}

/* Applies a force vector at a relative position to the ODE body when force is non-zero. */
void K22_THISCALL CPhysicsOde_PhysicsSetBoundingExtents(
    K22PhysicsBody *self,
    const K22Vec3f *force,
    const K22Vec3f *rel_pos)
{
    if (!CMath_IsVectorNearlyZero(force)) {
        void *ode_body = self->lpVtbl->get_ode_body(self);
        mw_proc_005848b0(ode_body, force->x, force->y, force->z, rel_pos->x, rel_pos->y, rel_pos->z);
    }
}

/* Applies a force vector scaled by 1000.0 to the ODE body when non-zero. */
void K22_THISCALL CPhysicsOde_ApplyScaledPhysicsVector(K22PhysicsBody *self, const K22Vec3f *force_vec)
{
    if (!CMath_IsVectorNearlyZero(force_vec)) {
        void *ode_body = self->lpVtbl->get_ode_body(self);
        mw_proc_00583bf0(
            ode_body,
            force_vec->x * K22_PHYS_FORCE_SCALE_MS,
            force_vec->y * K22_PHYS_FORCE_SCALE_MS,
            force_vec->z * K22_PHYS_FORCE_SCALE_MS);
    }
}

/* Applies a relative force vector scaled by 1000.0 to the ODE body when non-zero. */
void K22_THISCALL CPhysicsOde_PhysicsSetScaledPosition(K22PhysicsBody *self, const K22Vec3f *force_vec)
{
    if (!CMath_IsVectorNearlyZero(force_vec)) {
        void *ode_body = self->lpVtbl->get_ode_body(self);
        mw_proc_00584810(
            ode_body,
            force_vec->x * K22_PHYS_FORCE_SCALE_MS,
            force_vec->y * K22_PHYS_FORCE_SCALE_MS,
            force_vec->z * K22_PHYS_FORCE_SCALE_MS);
    }
}

/* Looks up a joint index by ID and removes it from the physics body's joint index vector. */
void K22_THISCALL CPhysicsOde_RemovePhysicsObjectFromVector(K22PhysicsBodyJointContainer *self, u32 joint_id)
{
    s32 joint_index = CPhysicsOde_FindJointIndex(joint_id);
    s32 *cursor = self->joint_ids_first;
    s32 *end = self->joint_ids_last;

    if (cursor == end) {
        return;
    }

    while (cursor != end && *cursor != joint_index) {
        cursor += 1;
    }

    if (cursor != end) {
        size_t tail_count = (size_t)(end - (cursor + 1));
        memmove(cursor, cursor + 1, tail_count * sizeof(s32));
        self->joint_ids_last -= 1;
    }
}

/* Frees both active node vectors and their underlying allocations for a 2D convex hull. */
void K22_THISCALL CPhysicsOde_ConvexHullFreeBuffers(K22ConvexHull2D *self)
{
    K22ConvexHullNode **buf_b;
    K22ConvexHullNode **buf_a;

    CRT_FreeFirstActiveNodeBuffer(
        (struct K22ActiveNode **)(void *)self->nodes_b_first,
        (struct K22ActiveNode **)(void *)self->nodes_b_last,
        0U);
    buf_b = self->nodes_b_first;
    self->nodes_b_first = NULL;
    self->nodes_b_last = NULL;
    self->nodes_b_end = NULL;
    free(buf_b);

    CRT_FreeFirstActiveNodeBuffer(
        (struct K22ActiveNode **)(void *)self->nodes_a_first,
        (struct K22ActiveNode **)(void *)self->nodes_a_last,
        0U);
    buf_a = self->nodes_a_first;
    self->nodes_a_first = NULL;
    self->nodes_a_last = NULL;
    self->nodes_a_end = NULL;
    free(buf_a);
}

/* Computes the normalized span direction and maximum collider extent across convex hull nodes. */
u8 K22_THISCALL CPhysicsOde_ConvexHullComputeMaxExtent(K22ConvexHull2D *self)
{
    K22Vec3f span_dir = { 0.0f, 0.0f, 0.0f };
    s32 node_count;
    s32 i;

    if (CMath_IsVectorNearlyZero(&self->origin)) {
        return 0U;
    }

    i = 1;
    for (;;) {
        node_count = (self->nodes_a_first == NULL) ? 0 : (s32)(self->nodes_a_last - self->nodes_a_first);
        if (i >= node_count || !CMath_IsVectorNearlyZero(&span_dir)) {
            break;
        }
        span_dir.x = self->nodes_a_first[i]->pos.x - self->nodes_a_first[0]->pos.x;
        span_dir.y = self->nodes_a_first[i]->pos.y - self->nodes_a_first[0]->pos.y;
        span_dir.z = self->nodes_a_first[i]->pos.z - self->nodes_a_first[0]->pos.z;
        i += 1;
    }

    CMath_NormalizeVector3(&span_dir);
    self->max_extent = K22_HULL_EXTENT_UNSET;

    for (i = 0;; i += 1) {
        K22ConvexHullColliderInfo *info;

        node_count = (self->nodes_a_first == NULL) ? 0 : (s32)(self->nodes_a_last - self->nodes_a_first);
        if (i >= node_count) {
            break;
        }
        info = self->nodes_a_first[i]->collider_info;
        if (info->max_extent > self->max_extent) {
            self->max_extent = info->max_extent;
        }
    }

    return 1U;
}

/* Compares orientation of point_b vs point_c relative to origin; breaks collinear ties by distance. */
u32 CPhysicsOde_ConvexHullCompareOrientation(
    const K22Vec3f *origin,
    const K22Vec3f *point_b,
    const K22Vec3f *point_c,
    u8 *out_collinear)
{
    K22Vec2f origin_2d = { origin->x, origin->y };
    K22Vec2f point_b_2d = { point_b->x, point_b->y };
    K22Vec2f point_c_2d = { point_c->x, point_c->y };
    f32 cross = CMath_CrossProduct2D(&origin_2d, &point_b_2d, &point_c_2d);

    if (cross == 0.0f) {
        f32 dx_b = point_b->x - origin->x;
        f32 dy_b = point_b->y - origin->y;
        f32 dz_b = point_b->z - origin->z;
        f32 dx_c = point_c->x - origin->x;
        f32 dy_c = point_c->y - origin->y;
        f32 dz_c = point_c->z - origin->z;
        f32 dist_sq_b = dx_b * dx_b + dy_b * dy_b + dz_b * dz_b;
        f32 dist_sq_c = dx_c * dx_c + dy_c * dy_c + dz_c * dz_c;

        *out_collinear = 1U;
        return ((dist_sq_c - K22_HULL_COLLINEAR_DIST_EPS) < dist_sq_b) ? 1U : 0U;
    }

    *out_collinear = 0U;
    return (cross > 0.0f) ? 1U : 0U;
}

/* Computes the total byte size required to serialize all colliders, rigid bodies, and joints. */
s32 CPhysicsOde_CalculateSerializedPhysicsStateSize(void)
{
    s32 total_bytes = CPhysicsOde_GetTotalCollidersSerializedSize() + (s32)sizeof(s32);
    u32 body_count = (u32)get_serialized_body_count();
    u32 i;

    for (i = 0U; g_phys_state_42 != 0U && i < body_count; ++i) {
        K22PhysicsBodySerializer *body = get_serialized_body_begin()[i];
        total_bytes += (s32)sizeof(s32) + body->lpVtbl->get_serialize_size(body);
    }

    total_bytes += CPhysicsOde_GetTotalJointsSerializedSize();
    return total_bytes;
}

/* Serializes all physics colliders, rigid bodies, and joints into the destination save buffer. */
void CPhysicsOde_SerializePhysicsStateToStream(void *dst)
{
    u8 *cursor = (u8 *)dst;
    s32 body_count;
    s32 i;

    CPhysicsOde_SerializeAllEntityCollidersToStream(&cursor);

    body_count = get_serialized_body_count();
    memcpy(cursor, &body_count, sizeof(body_count));
    cursor += sizeof(body_count);

    for (i = 0; i < body_count; ++i) {
        K22PhysicsBodySerializer *body = get_serialized_body_begin()[i];
        s32 body_kind = body->lpVtbl->get_body_kind(body);

        memcpy(cursor, &body_kind, sizeof(body_kind));
        cursor += sizeof(body_kind);
        body->lpVtbl->serialize_to_stream(body, &cursor);
    }

    CPhysicsOde_SerializeAllPhysicsJointsToStream(&cursor);
}

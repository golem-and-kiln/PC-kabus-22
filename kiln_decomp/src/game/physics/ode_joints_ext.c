/* Physics joint attachment, contact clustering, swept collision queries, and broadphase contact generation. */

#include "physics/ode_joints_ext.h"
#include <stdlib.h>
#include <string.h>

static void k22_cleanup_static_contact_scratch_vec(void)
{
    K22PhysicsMgrTraceView *mgr = (K22PhysicsMgrTraceView *)&g_physics_and_asset_mgr;

    if (mgr->contact_scratch_vec.first != NULL) {
        free(mgr->contact_scratch_vec.first);
    }
    mgr->contact_scratch_vec.first = NULL;
    mgr->contact_scratch_vec.last = NULL;
    mgr->contact_scratch_vec.end = NULL;
}

static void k22_ode_space_near_callback(void *user_data, void *geom1, void *geom2)
{
    K22JointBodyObj *body1 = (K22JointBodyObj *)Acknex_ExecImpl(geom1);
    K22JointBodyObj *body2 = (K22JointBodyObj *)Acknex_ExecImpl(geom2);

    (void)user_data;
    if (body1 == NULL || body2 == NULL) {
        return;
    }

    if (body1->lpVtbl->is_active(body1) != 0U || body2->lpVtbl->is_active(body2) != 0U) {
        CPhysicsOde_CollideRigidBodyPair(body1, body2);
    }
}

static void K22_THISCALL k22_sphere_tree_body_query_hit(
    K22JointSphereTreeQueryCb *self,
    const K22Vec3f *query_center,
    f32 query_radius,
    void *hit_node,
    s32 check_bounds)
{
    K22JointSphereTreeNodeView *node = (K22JointSphereTreeNodeView *)hit_node;
    K22JointBodyCollider *collider = node->collider;
    K22JointGeomProxy *active_geom = collider->use_primary ? collider->primary_geom : collider->secondary_geom;

    (void)query_center;
    (void)query_radius;
    (void)check_bounds;

    if (active_geom->lpVtbl->has_flag_68(active_geom) != 0U) {
        return;
    }

    if (collider->entity == NULL) {
        collider->entity = (K22JointEntityView *)CWorldEntityMgr_ResolveEntityHandle(collider->entity_handle);
    }
    if (collider->entity->phys_body_id == 0U) {
        CPhysicsOde_CollideRigidBodyWithStaticEntity(self->body, collider);
    }
}

static const K22JointSphereTreeQueryVtbl s_body_query_vtbl = {
    k22_sphere_tree_body_query_hit
};

/* Attaches up to two rigid bodies to a physics joint, storing their IDs and waking them. */
u8 K22_THISCALL CPhysicsOde_AttachPhysicsJointBodies(
    K22PhysicsJoint *self,
    s32 joint_type,
    void *ode_body_a,
    void *ode_body_b)
{
    K22JointBodyObj *body_a = (K22JointBodyObj *)ode_body_a;
    K22JointBodyObj *body_b = (K22JointBodyObj *)ode_body_b;

    self->joint_type = joint_type;
    if (body_a != NULL) {
        self->body_a_id = (s32)body_a->lpVtbl->get_body_id(body_a);
        CPhysicsOde_AddPhysicsObjectToVector(body_a, self);
        body_a->lpVtbl->on_gravity_changed(body_a, 1U);
    }
    if (body_b != NULL) {
        self->body_b_id = (s32)body_b->lpVtbl->get_body_id(body_b);
        CPhysicsOde_AddPhysicsObjectToVector(body_b, self);
        body_b->lpVtbl->on_gravity_changed(body_b, 1U);
    }
    return 1U;
}

/* Appends a 24-byte contact-range descriptor to a vector, growing capacity if full. */
void K22_THISCALL CPhysicsOde_PushContactPoint24(
    K22ContactPoint24Vector *self,
    const K22ContactPoint24 *item)
{
    K22ContactPoint24 *first = self->first;
    s32 count = (first == NULL) ? 0 : (s32)(self->last - first);

    if (first != NULL && count < (s32)(self->end - first)) {
        K22ContactPoint24 *slot = self->last;
        CWorldEntityMgr_CopyElements24(slot, 1U, item);
        self->last = slot + 1;
        return;
    }

    {
        K22ContactPoint24 *out_iter = NULL;
        CPhysicsOde_VectorInsertElement24(self, &out_iter, self->last, item);
    }
}

/* Allocates a contact record and inserts it into a matching octant-plane contact cluster. */
void CPhysicsOde_RegisterAndClusterPhysicsContact(const K22OdeContactEntry104 *contact)
{
    K22OdeContactEntry104 *entry_copy = (K22OdeContactEntry104 *)crt_operator_new(K22_PHYS_CONTACT_ENTRY_BYTES);
    K22Vec3f normal;
    K22Vec3f point;
    f32 plane_d;
    K22ContactClusterHeader **clusters_begin;
    K22ContactClusterHeader **clusters_iter;
    K22ContactClusterHeader *target_cluster = NULL;
    u8 octant_a = 0U;
    u8 octant_b = 0U;

    if (entry_copy == NULL) {
        return;
    }

    memcpy(entry_copy, contact, sizeof(*entry_copy));
    normal = entry_copy->contact.normal;
    point = entry_copy->contact.pos;
    plane_d = point.x * normal.x + point.y * normal.y + point.z * normal.z;

    clusters_begin = (K22ContactClusterHeader **)(uintptr_t)g_phys_state_45;
    clusters_iter = (K22ContactClusterHeader **)(uintptr_t)g_phys_state_46;
    while (clusters_iter != clusters_begin) {
        K22ContactClusterHeader *existing = *(--clusters_iter);
        CMath_QuantizeNormalToDominantAxisOctant(&normal, &octant_a, &octant_b);
        if (octant_a == existing->octant_a && octant_b == existing->octant_b) {
            target_cluster = existing;
            break;
        }
    }

    if (target_cluster == NULL) {
        K22ContactClusterHeader *new_cluster =
            (K22ContactClusterHeader *)crt_operator_new(K22_PHYS_CONTACT_CLUSTER_BYTES);

        if (new_cluster != NULL) {
            new_cluster->entries_vec.begin = NULL;
            new_cluster->entries_vec.end = NULL;
            new_cluster->entries_vec.cap_end = NULL;
            new_cluster->aux_vec.begin = NULL;
            new_cluster->aux_vec.end = NULL;
            new_cluster->aux_vec.cap_end = NULL;
        }

        {
            u32 *first_u32 = (u32 *)(uintptr_t)g_phys_state_45;
            u32 *last_u32 = (u32 *)(uintptr_t)g_phys_state_46;
            u32 *end_u32 = (u32 *)(uintptr_t)g_phys_state_47;
            u32 cluster_ptr_val = (u32)(uintptr_t)new_cluster;

            if (first_u32 != NULL && (last_u32 - first_u32) < (end_u32 - first_u32)) {
                *last_u32 = cluster_ptr_val;
                g_phys_state_46 = (u32)(uintptr_t)(last_u32 + 1);
            } else {
                CPhysicsOde_InsertContactClusterVectorRange(
                    (K22PtrVector *)&g_physics_and_asset_mgr.contact_clusters_first,
                    last_u32,
                    1U,
                    &cluster_ptr_val);
            }
        }

        target_cluster = ((K22ContactClusterHeader **)(uintptr_t)g_phys_state_46)[-1];
        CMath_QuantizeNormalToDominantAxisOctant(&normal, &octant_a, &octant_b);
        target_cluster->octant_a = octant_a;
        target_cluster->octant_b = octant_b;
        target_cluster->normal = normal;
        target_cluster->plane_d = plane_d;
    }

    CPhysicsOde_AppendPhysicsContactEntry((K22ContactCluster *)target_cluster, &point, entry_copy);
}

/* Reduces clustered contacts via 2D convex hull and creates ODE contact joints. */
void CPhysicsOde_CreateOdeContactJointsFromCollisionPairs(void)
{
    K22ContactClusterHeader **clusters_iter = (K22ContactClusterHeader **)(uintptr_t)g_phys_state_45;
    K22ContactClusterHeader **clusters_end = (K22ContactClusterHeader **)(uintptr_t)g_phys_state_46;
    void *ode_world = (void *)(uintptr_t)g_phys_state_27;
    void *ode_joint_group = (void *)(uintptr_t)g_phys_state_29;

    while (clusters_iter != clusters_end) {
        K22ContactClusterHeader *cluster = *clusters_iter;
        s32 entry_idx = 0;

        CPhysicsOde_ConvexHullCompute2D(cluster);
        for (;;) {
            K22ContactClusterEntry **entries_begin = (K22ContactClusterEntry **)cluster->entries_vec.begin;
            K22ContactClusterEntry **entries_end = (K22ContactClusterEntry **)cluster->entries_vec.end;
            s32 entry_count = (entries_begin == NULL) ? 0 : (s32)(entries_end - entries_begin);

            if (entry_idx >= entry_count) {
                break;
            }

            {
                K22OdeContactEntry104 *entry = (K22OdeContactEntry104 *)entries_begin[entry_idx]->contact_record;
                void *body1 = mw_proc_00585050(entry->contact.geom_a);
                void *body2 = mw_proc_00585050(entry->contact.geom_b);
                void *joint = mw_proc_00583f30(ode_world, ode_joint_group, entry);

                g_phys_state_35 += 1U;
                mw_proc_005840a0(joint, body1, body2);
            }
            entry_idx += 1;
        }

        clusters_end = (K22ContactClusterHeader **)(uintptr_t)g_phys_state_46;
        clusters_iter += 1;
    }

    clusters_iter = (K22ContactClusterHeader **)(uintptr_t)g_phys_state_45;
    while (clusters_iter != clusters_end) {
        K22ContactClusterHeader *cluster = *clusters_iter;
        if (cluster != NULL) {
            CPhysicsOde_ClearPhysicsContactLists((K22ContactCluster *)cluster);
            free(cluster);
        }
        clusters_iter += 1;
    }

    CPhysicsOde_ResizeRigidBodyVector(
        (K22PtrVector *)&g_physics_and_asset_mgr.contact_clusters_first,
        0U,
        0U);
}

/* Executes an ODE point/ray or swept-box collision probe against a geometry and records hits. */
s32 CPhysicsOde_StaticInit_PhysicsContacts_Atexit(
    void *ode_geom,
    K22TraceSweepInput *trace_work)
{
    K22PhysicsMgrTraceView *mgr = (K22PhysicsMgrTraceView *)&g_physics_and_asset_mgr;

    if (trace_work->use_box_sweep != 0U) {
        K22SweepBoxQuery box_query;
        f32 sweep_matrix[12];
        K22OpcodeBoxCollider box_collider;
        K22OdeContactJointPoolView pool;
        s32 hit_count;

        box_query.half_extents.x = trace_work->box_extents.x * K22_PHYS_SWEEP_HALF_EXTENT_SCALE;
        box_query.half_extents.y = trace_work->box_extents.y * K22_PHYS_SWEEP_HALF_EXTENT_SCALE;
        box_query.half_extents.z = trace_work->box_extents.z * K22_PHYS_SWEEP_HALF_EXTENT_SCALE;
        box_query.ray_dir = trace_work->ray_dir;
        box_query.world_handle = g_phys_state_26;
        box_query.ray_end = trace_work->ray_end;
        box_query.ray_start = trace_work->ray_start;

        mw_proc_0059f560(&box_collider);
        CPhysicsOde_InitOdeContactJointPool((K22OdeContactJointPool *)&pool);

        memcpy(&sweep_matrix[0], trace_work->mat_row0, sizeof(trace_work->mat_row0));
        sweep_matrix[3] = 0.0f;
        memcpy(&sweep_matrix[4], trace_work->mat_row1, sizeof(trace_work->mat_row1));
        sweep_matrix[7] = 0.0f;
        memcpy(&sweep_matrix[8], trace_work->mat_row2, sizeof(trace_work->mat_row2));
        sweep_matrix[11] = 0.0f;

        mw_proc_00585f60(ode_geom, &box_collider, &pool, &box_query, sweep_matrix);
        hit_count = pool.hit_count;
        if (hit_count != 0) {
            K22ContactPoint24 hit_range = mgr->trace_meta_template;
            s32 base_idx = (mgr->trace_hits_64.first == NULL)
                ? 0
                : (s32)(mgr->trace_hits_64.last - mgr->trace_hits_64.first);
            s32 idx;

            hit_range.words[0] = (u32)base_idx;
            hit_range.words[1] = (u32)(base_idx + hit_count - 1);
            CPhysicsOde_PushContactPoint24(&mgr->trace_hit_points, &hit_range);

            for (idx = 0; idx < hit_count; ++idx) {
                const K22OdeContactPoolHitSlot *slot = &pool.slots[idx];
                K22TraceHit64 hit_record;

                memset(&hit_record, 0, sizeof(hit_record));
                hit_record.meta_0 = g_phys_state_8;
                hit_record.meta_1 = g_phys_state_9;
                hit_record.meta_2 = g_phys_state_10;
                hit_record.meta_flag = (u8)g_phys_state_11;
                hit_record.distance = (f32)slot->dist;
                memcpy(&hit_record.hit_pos.x, &slot->hit_id, sizeof(u32));
                memcpy(&hit_record.hit_pos.y, &slot->payload[0], sizeof(u32));
                memcpy(&hit_record.hit_pos.z, &slot->payload[1], sizeof(u32));
                memcpy(&hit_record.hit_normal.x, &slot->payload[2], sizeof(u32));
                memcpy(&hit_record.hit_normal.y, &slot->payload[3], sizeof(u32));
                memcpy(&hit_record.hit_normal.z, &slot->payload[4], sizeof(u32));
                CPhysicsOde_PushTraceHitResult64(&mgr->trace_hits_64, &hit_record);
            }

            CPhysicsOde_DestroyObjectPool100(&pool);
            mw_proc_0059f590(&box_collider);
            return hit_count;
        }

        CPhysicsOde_DestroyObjectPool100(&pool);
        mw_proc_0059f590(&box_collider);
        return 0;
    }

    if ((mgr->contact_scratch_init_guard & K22_PHYS_STATIC_INIT_GUARD_BIT) == 0U) {
        K22Vertex44 zero_vertex;

        mgr->contact_scratch_init_guard |= K22_PHYS_STATIC_INIT_GUARD_BIT;
        memset(&zero_vertex, 0, sizeof(zero_vertex));
        CPhysicsOde_ConstructVertex44VectorWithPrototype(
            &mgr->contact_scratch_vec,
            K22_PHYS_ODE_CONTACT_INIT_CAP,
            &zero_vertex);
        crt_atexit(k22_cleanup_static_contact_scratch_vec);
    }

    {
        s32 contact_count;

        for (;;) {
            K22Vertex44 *buf = mgr->contact_scratch_vec.first;
            s32 capacity = (buf == NULL) ? 0 : (s32)(mgr->contact_scratch_vec.last - buf);

            contact_count = mw_proc_00584db0(
                ode_geom,
                trace_work->ode_collide_flags,
                capacity,
                buf,
                (s32)K22_PHYS_ODE_CONTACT_STRIDE);
            if (contact_count < capacity) {
                break;
            }
            if (buf != NULL && (u32)capacity >= K22_PHYS_ODE_CONTACT_MAX_CAP) {
                break;
            }
            {
                K22Vertex44 zero_vertex;
                u32 doubled_cap = ((u32)capacity * 2U) & K22_PHYS_ODE_CONTACT_MAX_CAP;

                memset(&zero_vertex, 0, sizeof(zero_vertex));
                CPhysicsOde_ResizeVertex44Vector(&mgr->contact_scratch_vec, doubled_cap, zero_vertex);
            }
        }

        if (contact_count != 0) {
            K22ContactPoint24 hit_range = mgr->trace_meta_template;
            s32 base_idx = (mgr->trace_hits_64.first == NULL)
                ? 0
                : (s32)(mgr->trace_hits_64.last - mgr->trace_hits_64.first);
            s32 idx;

            hit_range.words[0] = (u32)base_idx;
            hit_range.words[1] = (u32)(base_idx + contact_count - 1);
            CPhysicsOde_PushContactPoint24(&mgr->trace_hit_points, &hit_range);

            for (idx = 0; idx < contact_count; ++idx) {
                const OdeJointsExtK22OdeContactRecord44 *rec =
                    (const OdeJointsExtK22OdeContactRecord44 *)&mgr->contact_scratch_vec.first[idx];
                K22Vec3f delta;
                K22TraceHit64 hit_record;

                delta.x = rec->pos.x - trace_work->ray_start.x;
                delta.y = rec->pos.y - trace_work->ray_start.y;
                delta.z = rec->pos.z - trace_work->ray_start.z;

                memset(&hit_record, 0, sizeof(hit_record));
                hit_record.meta_0 = g_phys_state_8;
                hit_record.meta_1 = g_phys_state_9;
                hit_record.meta_2 = g_phys_state_10;
                hit_record.meta_flag = (u8)g_phys_state_11;
                hit_record.distance = AcknexApi_Vector3Length(&delta);
                hit_record.hit_pos = rec->pos;
                hit_record.hit_normal.x = -rec->normal.x;
                hit_record.hit_normal.y = -rec->normal.y;
                hit_record.hit_normal.z = -rec->normal.z;
                hit_record.depth = rec->depth;
                hit_record.geom_or_tri = (u32)(uintptr_t)rec->geom_a;
                CPhysicsOde_PushTraceHitResult64(&mgr->trace_hits_64, &hit_record);
            }
        }

        return contact_count;
    }
}

/* Runs ODE dynamic-pair and broadphase static-entity collision detection and creates contact joints. */
void CPhysicsOde_DetectPhysicsCollisionsAndBuildContactJoints(void)
{
    K22JointBodyObj **bodies_iter;
    K22JointBodyObj **bodies_end;

    mw_proc_0058b730(
        (void *)(uintptr_t)g_phys_state_28,
        NULL,
        k22_ode_space_near_callback);

    bodies_iter = (K22JointBodyObj **)(uintptr_t)g_phys_state_42;
    bodies_end = (K22JointBodyObj **)(uintptr_t)g_phys_state_43;
    while (bodies_iter != bodies_end) {
        K22JointBodyObj *body = *bodies_iter;

        if (body->lpVtbl->get_body_kind(body) == K22_PHYS_BODY_KIND_RIGID) {
            K22JointBodyCollider *collider = (K22JointBodyCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
            K22JointGeomProxy *geom = collider->use_primary ? collider->primary_geom : collider->secondary_geom;

            if (geom->lpVtbl->has_flag_68(geom) == 0U &&
                body->lpVtbl->get_mass_or_density(body) != 0.0f) {
                K22Vec3f center;
                f32 radius;
                K22JointSphereTreeQueryCb callback;

                if (body->lpVtbl->is_active(body) != 0U) {
                    CCollisionBsp_CollideEntityWithBspPvsLeaves(
                        body,
                        (void *)(uintptr_t)g_phys_state_27,
                        (void *)(uintptr_t)g_phys_state_29);
                }

                collider = (K22JointBodyCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
                geom = collider->use_primary ? collider->primary_geom : collider->secondary_geom;
                geom->lpVtbl->get_position(geom, &center);

                collider = (K22JointBodyCollider *)CPhysicsOde_LookupRigidBodyByContextId(body);
                geom = collider->use_primary ? collider->primary_geom : collider->secondary_geom;
                radius = geom->lpVtbl->get_bounding_radius(geom);

                callback.lpVtbl = &s_body_query_vtbl;
                callback.body = body;
                CPhysicsOde_BuildSphereTreeRoot(
                    CPhysicsOde_GetGlobalPhysicsWorldHandle(),
                    &center,
                    radius,
                    &callback);
                CPhysicsOde_CreateOdeContactJointsFromCollisionPairs();
            }
        }

        bodies_end = (K22JointBodyObj **)(uintptr_t)g_phys_state_43;
        bodies_iter += 1;
    }
}

#include "types/win32_compat.h"
/* Acknex entity operations: collision events, movement, creation, animation, input polling, and builtin symbols. */

#include "entity/acknex_entity_api_ops.h"
#include <math.h>
#include <string.h>

static void dispatch_input_callback(void *callback, var arg_code)
{
    var saved_arg1 = *g_ack__arg1;

    *g_ack__arg1 = arg_code;
    CCScriptVM_DispatchFunctionCall(callback);
    *g_ack__arg1 = saved_arg1;
}

static f32 read_u32_as_f32(u32 bits)
{
    f32 out_val;

    memcpy(&out_val, &bits, sizeof(out_val));
    return out_val;
}

/* Dispatches surface/entity/impact events and wakes physics bodies on entity movement collisions. */
void Acknex_DispatchEntityCollisionEvents(
    const K22EntCollisionInfo *hit_info,
    AcknexTypesENTITY *entity,
    const K22Vec3f *hit_pos)
{
    AcknexTypesENTITY *hit_ent;

    if (hit_info->has_hit == 0U) {
        return;
    }

    CCollisionBsp_SyncTraceHitAndBounceVectorsToScriptGlobals(hit_info->normal, hit_pos);
    hit_ent = hit_info->hit_entity;

    if (hit_ent == NULL) {
        if ((entity->emask & ENABLE_SURFACE) != 0) {
            CCScriptVM_TriggerEntityEventWithContext(
                entity->event,
                (s32)(uintptr_t)entity,
                0,
                K22_ENT_EVENT_SURFACE);
        }
        return;
    }

    if ((entity->emask & ENABLE_ENTITY) != 0) {
        CCScriptVM_TriggerEntityEventWithContext(
            entity->event,
            (s32)(uintptr_t)entity,
            (s32)(uintptr_t)hit_ent,
            K22_ENT_EVENT_ENTITY);
    }

    if ((hit_ent->emask & ENABLE_IMPACT) != 0) {
        K22Vec3f neg_normal;

        neg_normal.x = -hit_info->normal.x;
        neg_normal.y = -hit_info->normal.y;
        neg_normal.z = -hit_info->normal.z;
        CCollisionBsp_SyncTraceHitAndBounceVectorsToScriptGlobals(neg_normal, hit_pos);
        CCScriptVM_TriggerEntityEventWithContext(
            hit_ent->event,
            (s32)(uintptr_t)hit_ent,
            (s32)(uintptr_t)entity,
            K22_ENT_EVENT_IMPACT);
    }

    if (((const K22EntPhysEntity *)hit_ent)->phys_body_id != 0U) {
        K22EntPhysBodyObj *phys_body =
            CPhysicsOde_LookupRigidBodyProxyByEntity(((const K22EntPhysEntity *)hit_ent)->phys_body_id);
        phys_body->lpVtbl->SetEnabled(phys_body, 1U);
    }
}

/* Moves an entity using oriented relative and absolute displacements with BSP collision response. */
var Acknex_EntMoveImpl(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *rel_dist, const AcknexTypesVECTOR *abs_dist)
{
    const K22EntRuntimeRecord *runtime_ent = (const K22EntRuntimeRecord *)entity;
    K22Vec3f abs_vec;
    K22Vec3f pos;
    K22Vec3f start_pos;

    if (entity == NULL || runtime_ent->asset == NULL || g_level_render_ready == 0U) {
        *g_ack_result = K22_ENT_MOVE_ERR_FAILED;
        return K22_ENT_MOVE_ERR_FAILED;
    }

    if (abs_dist == NULL) {
        abs_vec.x = read_u32_as_f32(g_bsp_state_17);
        abs_vec.y = read_u32_as_f32(g_bsp_state_18);
        abs_vec.z = read_u32_as_f32(g_bsp_state_19);
    } else {
        Acknex_DrawDispatch_DrawLine(abs_dist, &abs_vec);
    }

    if (rel_dist != NULL) {
        K22Vec3f rel_vec;
        K22Vec3f ent_ang;

        Acknex_DrawDispatch_DrawLine(rel_dist, &rel_vec);
        Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->pan, &ent_ang);
        Acknex_ApplyOrientedMoveDisplacement(&rel_vec, &ent_ang, &abs_vec);
    }

    Acknex_DrawDispatch_DrawLine((const AcknexTypesVECTOR *)&entity->x, &pos);
    start_pos = pos;

    if ((entity->flags & PASSABLE) != 0) {
        K22EntLevelCollisionState *bsp = (K22EntLevelCollisionState *)(uintptr_t)g_bsp_state_14;
        s32 contents;

        pos.x += abs_vec.x;
        pos.y += abs_vec.y;
        pos.z += abs_vec.z;
        CMath_GenerateRandomVector(&pos, (var *)&entity->x);
        contents = CBspCollisionTree_TestPointContents(&bsp->tree, 0, &pos);
        if (contents == K22_ENT_CONTENTS_PASSABLE) {
            *g_ack_in_passable = ACK_VAR_FROM_INT(1);
            *g_ack_in_solid = 0;
        } else {
            *g_ack_in_passable = 0;
            *g_ack_in_solid = (contents == K22_ENT_CONTENTS_SOLID) ? ACK_VAR_FROM_INT(1) : 0;
        }
        Acknex_CheckEntityBspCollisionHull(entity);
    } else if (abs_vec.x == 0.0f && abs_vec.y == 0.0f && abs_vec.z == 0.0f) {
        Acknex_CheckEntityBspCollisionHull(entity);
    } else {
        K22Vec3f bmin_f;
        K22Vec3f bmax_f;

        CCollisionBsp_ClampMovementBBoxToLevelBounds(entity, &bmin_f, &bmax_f);
        CCollisionBsp_SlideAndCollideMovingEntity(&abs_vec, &pos, &bmin_f, &bmax_f, entity);
        CMath_GenerateRandomVector(&pos, (var *)&entity->x);
    }

    pos.x -= start_pos.x;
    pos.y -= start_pos.y;
    pos.z -= start_pos.z;
    CMath_GenerateRandomVector(&pos, g_ack_my_speed);

    *g_ack_result = (var)(sqrtf(pos.x * pos.x + pos.y * pos.y + pos.z * pos.z) * ACKNEX_FIXED_SCALE_F);
    if (*g_ack_result > 0) {
        CWorldEntityMgr_LinkEntity(entity);
        entity->eflags |= K22_ENT_EFLAG_MOVED;
    }
    return *g_ack_result;
}

/* Advances sprite, vertex, or skeletal entity animation by scene name and percentage. */
var Acknex_EntCycleOrEntFrame(
    AcknexTypesENTITY *entity,
    const char *scene_name,
    var percent_var,
    var blend_percent,
    u32 mode_flags)
{
    K22EntRuntimeRecord *runtime_ent = (K22EntRuntimeRecord *)entity;
    const K22EntAssetHeader *asset;
    const K22EntAnimFrameTable *frame_table;
    const u8 *frame_cursor;
    const K22EntAnimFrameHeader *frame_hdr;
    size_t name_len;
    s32 num_frames;
    s32 start_idx;
    var frame_var;
    var next_frame_var;

    if (entity == NULL || runtime_ent->asset == NULL) {
        *g_ack_result = 0;
        return 0;
    }

    asset = runtime_ent->asset;
    if ((asset->flags & K22_ASSET_MESH_OR_TERRAIN_MASK) == 0U) {
        const K22EntSpriteSet *sprite_set;
        s32 clamped_pct;
        f32 pct_frac;
        var sprite_frame;

        if ((asset->flags & K22_ASSET_SPRITE_FLAG) == 0U) {
            *g_ack_result = 0;
            return 0;
        }

        sprite_set = (const K22EntSpriteSet *)asset->model_data;
        if ((mode_flags & K22_ANIM_MODE_CYCLE_BIT) != 0U) {
            clamped_pct = percent_var % K22_ANIM_PERCENT_MAX_VAR;
        } else {
            clamped_pct = (percent_var < K22_ANIM_PERCENT_MAX_VAR)
                ? percent_var
                : K22_ANIM_PERCENT_MAX_VAR;
        }
        pct_frac = ((f32)clamped_pct / ACKNEX_FIXED_SCALE_F) * K22_BLEND_PERCENT_SCALE;
        sprite_frame = (var)((((f32)sprite_set->frame_count * pct_frac) + 1.0f) * ACKNEX_FIXED_SCALE_F);
        entity->frame = sprite_frame;
        *g_ack_result = sprite_frame;
        return *g_ack_result;
    }

    frame_table = (const K22EntAnimFrameTable *)asset->model_data;
    frame_cursor = (const u8 *)frame_table + frame_table->first_frame_offset;
    name_len = strlen(scene_name);
    if (name_len > K22_ANIM_SCENE_NAME_MAX) {
        name_len = K22_ANIM_SCENE_NAME_MAX;
    }

    num_frames = frame_table->num_frames;
    for (start_idx = 0; start_idx < num_frames; start_idx += 1) {
        frame_hdr = (const K22EntAnimFrameHeader *)frame_cursor;
        if (_strnicmp(frame_hdr->name, scene_name, name_len) == 0) {
            break;
        }
        frame_cursor += frame_hdr->next_offset;
    }

    if (start_idx == num_frames) {
        *g_ack_result = 0;
        return 0;
    }

    frame_hdr = (const K22EntAnimFrameHeader *)frame_cursor;
    frame_var = (start_idx + 1) << ACK_FIXED_SHIFT;
    next_frame_var = 0;

    if (percent_var > 0) {
        s32 end_idx;

        for (end_idx = start_idx + 1; end_idx < num_frames; end_idx += 1) {
            frame_cursor += ((const K22EntAnimFrameHeader *)frame_cursor)->next_offset;
            if (_strnicmp(((const K22EntAnimFrameHeader *)frame_cursor)->name, scene_name, name_len) != 0) {
                break;
            }
        }
        end_idx -= 1;

        if (start_idx != end_idx) {
            f32 frame_pos_f;

            if ((mode_flags & K22_ANIM_MODE_CYCLE_BIT) != 0U) {
                f32 pct_frac = ((f32)(percent_var % K22_ANIM_PERCENT_MAX_VAR) / ACKNEX_FIXED_SCALE_F) *
                               K22_BLEND_PERCENT_SCALE;
                frame_pos_f = (f32)((end_idx - start_idx) + 1) * pct_frac + (f32)start_idx;
                if (frame_pos_f > (f32)end_idx) {
                    next_frame_var = frame_var;
                }
            } else {
                s32 clamped_pct = (percent_var < K22_ANIM_PERCENT_MAX_VAR)
                    ? percent_var
                    : K22_ANIM_PERCENT_MAX_VAR;
                f32 pct_frac = ((f32)clamped_pct / ACKNEX_FIXED_SCALE_F) * K22_BLEND_PERCENT_SCALE;
                frame_pos_f = (f32)(end_idx - start_idx) * pct_frac + (f32)start_idx;
            }
            frame_var = (var)((frame_pos_f + 1.0f) * ACKNEX_FIXED_SCALE_F);
        }
    }

    if (frame_hdr->bone_count == 0) {
        entity->frame = frame_var;
        entity->nextframe = next_frame_var;
        *g_ack_result = frame_var;
        return frame_var;
    }

    Acknex_BroadcastEntityFrameUpdate(entity, -frame_var, next_frame_var);
    return Acknex_BlendEntityAnimationFrames(
        runtime_ent,
        frame_var,
        next_frame_var,
        blend_percent,
        (s32)(mode_flags & K22_ANIM_MODE_ADD_BIT));
}

/* Flushes client skill update buffers for a target entity or broadcast channel. */
s32 Acknex_FlushClientSkillBuffer(void *entity_ptr, u32 flags)
{
    const AcknexTypesENTITY *entity = (const AcknexTypesENTITY *)entity_ptr;
    u32 flush_flags = (~flags) & K22_ENT_SKILL_UNRELIABLE_BIT;

    if (entity == NULL || (flags & K22_ENT_SKILL_FLUSH_ALL_FLAG) != 0U) {
        CWorldEntityMgr_CheckFlushClientBuffer(0U, flush_flags);
        return 1;
    }

    if ((entity->eflags & K22_EFLAG_CLIENT_SEND_READY) == 0 || entity->client_id == 0) {
        return 0;
    }

    CWorldEntityMgr_CheckFlushClientBuffer((u32)entity->client_id, flush_flags);
    return 1;
}

/* Creates a world or local entity instance and broadcasts creation packets in multiplayer. */
AcknexTypesENTITY *Acknex_EntCreateOrEntCreatelocal(
    const char *filename,
    const AcknexTypesVECTOR *pos,
    void *action_fn,
    s32 local_flag)
{
    const AcknexTypesENTITY *my_ent;
    AcknexTypesENTITY *created;
    u32 client_id = 0U;
    u32 net_flags = 0U;

    if (g_bsp_state_14 == 0U) {
        return NULL;
    }

    if (local_flag == K22_ENT_CREATE_LOCAL_MODE) {
        return CWorldEntityMgr_CreateEntityInstance(
            filename,
            pos,
            action_fn,
            (u32)-1,
            0U,
            K22_ENT_CREATE_NET_LOCAL_FLAGS);
    }

    if (g_render_freeze_flag == K22_ENT_CREATE_CLIENT_MODE) {
        K22EntRuntimeRecord *client_ent;
        s32 action_id;

        created = CWorldEntityMgr_CreateEntityInstance(
            filename,
            pos,
            NULL,
            (u32)-1,
            0U,
            K22_ENT_CREATE_NET_CLIENT_FLAGS);
        if (created == NULL || g_ent_state_76 == 0U) {
            return NULL;
        }

        CWorldEntityMgr_CheckFlushBroadcastBuffer(K22_ENT_CREATE_FLUSH_MASK);
        CWorldEntityMgr_WriteNetBufferByte(
            (CWorldEntityMgr *)(void *)&g_ent_state_61,
            K22_ENT_NET_PKT_CREATE_CLIENT);
        Acknex_Thunk_WriteNetBufferBytes(&g_ent_state_61, filename);
        CWorldEntityMgr_WriteNetBufferInt24(
            (CWorldEntityMgr *)(void *)&g_ent_state_61,
            (s32)((u32)pos->x << K22_ENT_POS24_PRE_SHIFT) >> K22_ENT_POS24_POST_SHIFT);
        CWorldEntityMgr_WriteNetBufferInt24(
            (CWorldEntityMgr *)(void *)&g_ent_state_61,
            (s32)((u32)pos->y << K22_ENT_POS24_PRE_SHIFT) >> K22_ENT_POS24_POST_SHIFT);
        CWorldEntityMgr_WriteNetBufferInt24(
            (CWorldEntityMgr *)(void *)&g_ent_state_61,
            (s32)((u32)pos->z << K22_ENT_POS24_PRE_SHIFT) >> K22_ENT_POS24_POST_SHIFT);
        action_id = (action_fn != NULL)
            ? (s32)(*(const u32 *)action_fn & K22_ENT_HANDLE_INDEX_MASK)
            : -1;
        CWorldEntityMgr_WriteNetBufferInt16((CWorldEntityMgr *)(void *)&g_ent_state_61, action_id);
        CWorldEntityMgr_WriteNetBufferInt16(
            (CWorldEntityMgr *)(void *)&g_ent_state_61,
            (s32)((u32)created->link.index & K22_ENT_HANDLE_INDEX_MASK));

        client_ent = (K22EntRuntimeRecord *)created;
        client_ent->snap_type = created->type;
        client_ent->snap_pos.x = created->x;
        client_ent->snap_pos.y = created->y;
        client_ent->snap_pos.z = created->z;
        g_ent_state_77 += 3U;
        return created;
    }

    my_ent = (const AcknexTypesENTITY *)(uintptr_t)g_bsp_state_4;
    if (my_ent != NULL) {
        client_id = (u32)my_ent->client_id;
        if ((my_ent->eflags & K22_EFLAG_CLIENT_SEND_READY) != 0) {
            net_flags = K22_ENT_CREATE_NET_SEND_READY;
        }
    }

    created = CWorldEntityMgr_CreateEntityInstance(
        filename,
        pos,
        action_fn,
        client_id,
        1U,
        net_flags | K22_ENT_CREATE_NET_SERVER_BASE);

    if ((g_render_freeze_flag & CONNECT_SERVER) != 0) {
        CWorldEntityMgr_CheckFlushClientBuffer(0U, K22_ENT_CREATE_FLUSH_MASK);
        CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_ENT_NET_PKT_CREATE_SERVER);
        CWorldEntityMgr_WriteNetBufferInt16(
            &g_world_entity_mgr,
            (s32)((u32)created->link.index & K22_ENT_HANDLE_INDEX_MASK));
    }

    return created;
}

/* Polls keyboard/mouse/joystick state, updates key_force/shift axes, and detects Ctrl+Alt+Del. */
u32 Acknex_UpdateKeyboardAndMovementAxes(void)
{
    u8 *key_down = (u8 *)&g_scr_state_180;
    u8 *pending_keys = (u8 *)&g_scr_state_181;
    u8 *frame_keys = (u8 *)&g_app_state_57;
    s32 axis_val;
    s32 shift_down;

    if (*g_ack_inkey_active == 0) {
        memcpy(key_down, &g_app_state_51, K22_INPUT_KEY_ARRAY_BYTES);
        memcpy(pending_keys, frame_keys, K22_INPUT_KEY_ARRAY_BYTES);
    }
    memset(frame_keys, 0, K22_INPUT_KEY_ARRAY_BYTES);

    if (key_down[K22_INPUT_SCAN_LCTRL] != 0U &&
        key_down[K22_INPUT_SCAN_LALT] != 0U &&
        key_down[K22_INPUT_SCAN_DELETE] != 0U) {
        return 1U;
    }

    CAcknexApp_PollKeyboardMouseJoystickAndFocus();

    axis_val = Acknex_ComputeKeyboardAxisValue(
        K22_INPUT_AXIS_STEP_PAN,
        K22_INPUT_SCAN_LEFT,
        (s32)g_app_state_97,
        K22_INPUT_SCAN_RIGHT);
    g_app_state_97 = (u32)axis_val;
    g_ack_key_force[0] = -axis_val;
    g_ack_key_force[1] = Acknex_ComputeKeyboardAxisValue(
        K22_INPUT_AXIS_STEP_MOVE,
        K22_INPUT_SCAN_UP,
        g_ack_key_force[1],
        K22_INPUT_SCAN_DOWN);
    g_ack_key_force[2] = Acknex_ComputeKeyboardAxisValue(
        K22_INPUT_AXIS_STEP_PAN,
        K22_INPUT_SCAN_PGDN,
        g_ack_key_force[2],
        K22_INPUT_SCAN_PGUP);

    shift_down = (key_down[K22_INPUT_SCAN_LSHIFT] != 0U ||
                  key_down[K22_INPUT_SCAN_RSHIFT] != 0U) ? 1 : 0;

    if (key_down[K22_INPUT_SCAN_UP] == 0U &&
        key_down[K22_INPUT_SCAN_DOWN] == 0U &&
        key_down[K22_INPUT_SCAN_RIGHT] == 0U &&
        key_down[K22_INPUT_SCAN_LEFT] == 0U) {
        if (shift_down != 0) {
            *g_ack_key_shift = K22_INPUT_SHIFT_ACTIVE_VAR;
            g_app_state_96 = 1U;
        } else {
            *g_ack_key_shift = 0;
            g_app_state_96 = 0U;
        }
        return 0U;
    }

    *g_ack_key_shift = (g_app_state_96 != 0U) ? K22_INPUT_SHIFT_ACTIVE_VAR : 0;
    if (shift_down != 0) {
        *g_ack_key_shift = K22_INPUT_SHIFT_ACTIVE_VAR;
        g_app_state_96 = 0U;
    }
    return 0U;
}

/* Inserts a single 20-byte contact record at pos and outputs an iterator to the inserted slot. */
void K22_THISCALL Acknex_Vector20InsertElement(
    K22EntContactVector *vec,
    K22EntContactRecord **out_iter,
    K22EntContactRecord *pos,
    const K22EntContactRecord *item)
{
    s32 elem_index = 0;

    if (vec->first != NULL && Acknex_GetContactVectorElementCount(vec) != 0U) {
        elem_index = (s32)(pos - vec->first);
    }

    Acknex_InsertStruct20VectorRange(vec, pos, 1U, item);
    *out_iter = vec->first + elem_index;
}

/* Recursively assigns parent back-pointers across all interior nodes and leaves of a BSP tree. */
void Acknex_LinkBspTreeNodeParents(K22WmbBspNode *node, K22WmbBspNode *parent)
{
    while (1) {
        if (node == NULL) {
            Acknex_ErrorDispatch_Error(K22_ERR_BSP_NULL_NODE, (const char *)(uintptr_t)g_ren_state_627, 0);
        }
        node->parent = parent;
        if (node->contents < 0) {
            break;
        }
        Acknex_LinkBspTreeNodeParents(node->children[0], node);
        {
            K22WmbBspNode *right_child = node->children[1];
            parent = node;
            node = right_child;
        }
    }
}

/* Replaces an entity's primary model or secondary attachable skin asset by filename. */
var Acknex_EntMorphOrEntMorphskin(const char *filename, AcknexTypesENTITY *entity, s32 morph_flag)
{
    K22EntAssetHeader *asset;
    u32 load_flags;

    if (filename == NULL || filename[0] == '\0') {
        return 0;
    }

    load_flags = ((u32)(morph_flag & K22_ENT_MORPH_LOD_FLAG) << K22_ENT_MORPH_LOD_SHIFT) | 1U;
    asset = (K22EntAssetHeader *)CWorldEntityMgr_LoadModelAssetWithLODs(filename, load_flags);
    if (asset == NULL || entity == NULL) {
        return 0;
    }

    if ((morph_flag & K22_ENT_MORPH_SKIN_FLAG) != 0) {
        entity->attachname = (char *)asset;
        return ACK_VAR_FROM_INT(1);
    }

    CWorldEntityMgr_SetEntityModelAsset(entity, asset);
    return ACK_VAR_FROM_INT(1);
}

/* Resets skeletal bone matrices on an entity to identity and returns its fixed-point bone count. */
var K22_FASTCALL Acknex_EntDispatch_EntAnimate(K22EntRuntimeRecord *entity, s32 mode)
{
    const K22EntMeshData *mesh_data;
    K22EntBoneState *bone_states;
    s32 bone_count;
    s32 bone_idx;

    if (entity == NULL || entity->asset == NULL ||
        (entity->asset->flags & K22_ASSET_MODEL_FLAG) == 0U) {
        return 0;
    }

    mesh_data = (const K22EntMeshData *)entity->asset->model_data;
    bone_count = mesh_data->num_bones;
    if (bone_count == 0) {
        return 0;
    }

    if (mode != 0) {
        if (mode == K22_ANIM_BONE_MODE_ALLOC) {
            bone_states = CWorldEntityMgr_GetOrBuildEntityBoneBuffer(entity);
        } else {
            bone_states = (K22EntBoneState *)entity->bone_slots[mode];
        }

        for (bone_idx = 0; bone_idx < bone_count; bone_idx += 1) {
            K22EntBoneState *state = &bone_states[bone_idx];
            s32 elem_idx;

            state->dirty_flag = 0;
            memset(state->mat_prev, 0, sizeof(state->mat_prev));
            memset(state->mat_cur, 0, sizeof(state->mat_cur));
            for (elem_idx = 0; elem_idx < K22_ANIM_BONE_MATRIX_FLOATS; elem_idx += K22_ANIM_BONE_DIAG_STRIDE) {
                state->mat_prev[elem_idx] = K22_ANIM_BONE_IDENTITY_VAL;
                state->mat_cur[elem_idx] = K22_ANIM_BONE_IDENTITY_VAL;
            }
        }
    }

    return bone_count << ACK_FIXED_SHIFT;
}

/* Advances the VM task scheduler, dispatches input callbacks, and accumulates engine frame time. */
void Acknex_TickScriptSchedulerAndKeyEvents(void)
{
    u8 *pending_keys = (u8 *)&g_scr_state_181;
    void **on_key_callbacks = (void **)&g_scr_state_60;
    void *on_anykey = (void *)(uintptr_t)g_scr_state_84;
    const u8 *joy1_press = (const u8 *)&g_app_state_70;
    const u8 *joy2_press = (const u8 *)&g_app_state_64;
    void **on_joy1_callbacks = (void **)&g_scr_state_22;
    void **on_joy2_callbacks = (void **)&g_scr_state_62;
    u8 mouse_buttons;
    s32 key_idx;

    *g_ack_num_actions = 0;
    g_scr_state_126 &= K22_SCHED_SCR_FLAG_CLEAR_BIT;
    g_app_state_28 = 0U;

    if (*g_ack_freeze_mode < K22_SCHED_FREEZE_ALL_THRESHOLD) {
        CCScriptVM_UpdateScheduler();
    }

    g_bsp_state_4 = 0U;
    g_bsp_state_5 = 0U;

    if (*g_ack_mouse_moving == 0 && *g_ack_enable_mouse != 0) {
        CCScriptVM_ExecuteFunction(g_scr_state_86);
    }

    if ((g_app_state_173 & K22_SCHED_APP_EVENT_FLAG_BIT) != 0U) {
        CCScriptVM_ExecuteFunction(g_scr_state_77);
        g_app_state_173 &= K22_SCHED_APP_EVENT_CLEAR_MASK;
    }

    for (key_idx = 0; key_idx < K22_INPUT_KEY_COUNT; key_idx += 1) {
        if (pending_keys[key_idx] != 0U) {
            pending_keys[key_idx] = 0U;
            if (*g_ack_enable_key != 0) {
                var key_code = key_idx << ACK_FIXED_SHIFT;
                dispatch_input_callback(on_key_callbacks[key_idx], key_code);
                dispatch_input_callback(on_anykey, key_code);
            }
        }
    }

    if (*g_ack_enable_joystick != 0) {
        s32 joy_idx = 0;
        var joy_code;

        for (joy_code = K22_SCHED_JOY_BASE_CODE;
             joy_code < K22_SCHED_JOY_END_CODE;
             joy_code += K22_SCHED_JOY_CODE_STEP, joy_idx += 1) {
            if (joy1_press[joy_idx] != 0U) {
                dispatch_input_callback(on_joy1_callbacks[joy_idx], joy_code);
                dispatch_input_callback(on_anykey, joy_code);
            }
            if (joy2_press[joy_idx] != 0U) {
                dispatch_input_callback(on_joy2_callbacks[joy_idx], joy_code);
                dispatch_input_callback(on_anykey, joy_code + K22_SCHED_JOY2_CODE_OFFSET);
            }
        }
    }

    if (*g_ack_enable_mouse != 0) {
        mouse_buttons = *(const u8 *)&g_app_state_89;
        if ((mouse_buttons & K22_SCHED_MOUSE_BTN_LEFT_BIT) != 0U) {
            dispatch_input_callback((void *)(uintptr_t)g_scr_state_81, K22_SCHED_MOUSE_LEFT_CODE);
            dispatch_input_callback(on_anykey, K22_SCHED_MOUSE_LEFT_CODE);
        }
        if ((mouse_buttons & K22_SCHED_MOUSE_BTN_RIGHT_BIT) != 0U) {
            dispatch_input_callback((void *)(uintptr_t)g_scr_state_83, K22_SCHED_MOUSE_RIGHT_CODE);
            dispatch_input_callback(on_anykey, K22_SCHED_MOUSE_RIGHT_CODE);
        }
        if ((mouse_buttons & K22_SCHED_MOUSE_BTN_MID_BIT) != 0U) {
            dispatch_input_callback((void *)(uintptr_t)g_scr_state_82, K22_SCHED_MOUSE_MID_CODE);
            dispatch_input_callback(on_anykey, K22_SCHED_MOUSE_MID_CODE);
        }
    }

    if (*g_ack_freeze_mode < 1) {
        s32 accum_ticks = (s32)g_app_state_29 + *g_ack_time_frame;
        if (accum_ticks >= K22_SCHED_SEC_ACCUM_THRESHOLD) {
            accum_ticks -= K22_SCHED_SEC_ACCUM_THRESHOLD;
            *g_ack_total_secs += ACK_VAR_FROM_INT(1);
        }
        g_app_state_29 = (u32)accum_ticks;
    }

    g_bsp_state_5 = 0U;
    g_bsp_state_4 = 0U;
}

/* Registers built-in engine global entity, bitmap, view, string, and material script symbols. */
void Acknex_RegisterBuiltinEngineMapAndEntitySymbols(void)
{
    static const K22BuiltinSymbolSpec builtin_syms[] = {
        { "SKY_MAP",          K22_SYM_KIND_BMAP,     &g_core_state_146      },
        { "CLOUD_MAP",        K22_SYM_KIND_BMAP,     &g_core_state_147      },
        { "SCENE_MAP",        K22_SYM_KIND_BMAP,     &g_core_state_145      },
        { "MOUSE_MAP",        K22_SYM_KIND_BMAP,     &g_app_state_9         },
        { "MY_MAP",           K22_SYM_KIND_BMAP,     &g_ren_state_65        },
        { "MY_ACTION",        K22_SYM_KIND_FUNC,     &g_ren_state_66        },
        { "MY_FUNCTION",      K22_SYM_KIND_FUNC,     &g_ren_state_66        },
        { "YOU",              K22_SYM_KIND_ENTITY,   &g_bsp_state_5         },
        { "YOUR",             K22_SYM_KIND_ENTITY,   &g_bsp_state_5         },
        { "MY",               K22_SYM_KIND_ENTITY,   &g_bsp_state_4         },
        { "ME",               K22_SYM_KIND_ENTITY,   &g_bsp_state_4         },
        { "TOUCHED",          K22_SYM_KIND_ENTITY,   &g_mouse_picked_entity },
        { "WATCHED",          K22_SYM_KIND_ENTITY,   &g_core_state_35       },
        { "MOUSE_ENT",        K22_SYM_KIND_ENTITY,   &g_mouse_picked_entity },
        { "SKY_CUBE_LEVEL",   K22_SYM_KIND_ENTITY,   &g_ren_state_24        },
        { "SKY_DOME_LEVEL",   K22_SYM_KIND_ENTITY,   &g_ren_state_25        },
        { "RENDER_VIEW",      K22_SYM_KIND_VIEW,     &g_active_view         },
        { "MY_STRING",        K22_SYM_KIND_STRING,   &g_ent_state_26        },
        { "TRACE_ORIGIN_ENT", K22_SYM_KIND_ENTITY,   &g_bsp_state_10        },
        { "MTL",              K22_SYM_KIND_MATERIAL, &g_ren_state_31        },
    };
    size_t idx;

    for (idx = 0U; idx < ARRAY_COUNT(builtin_syms); idx += 1U) {
        K22EntActionScriptObj *action_obj;

        if (Acknex_RegisterBitmapSymbol(builtin_syms[idx].name) < 0) {
            return;
        }
        if (g_ren_state_48 != 0U) {
            K22EntActionSymbolEntry *sym_entry = (K22EntActionSymbolEntry *)(uintptr_t)g_ren_state_48;
            sym_entry->flags |= 1U;
        }
        action_obj = (K22EntActionScriptObj *)(uintptr_t)g_core_state_144;
        action_obj->action_type = builtin_syms[idx].sym_kind;
        action_obj->entry_ptr = builtin_syms[idx].target_ptr;
    }
}

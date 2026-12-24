/* C-Script VM entity destruction and script/event callback dispatch wrappers. */

#include "script/vm_runtime_ops.h"

/* Tears down an entity's physics collider, tasks, render/audio slots, and handle tag. */
void CCScriptVM_DestroyEntity(AcknexTypesENTITY *entity, s32 skip_unlink)
{
    K22VmEntity *ext = (K22VmEntity *)entity;
    AcknexTypesENTITY *sentinel = (AcknexTypesENTITY *)&g_ent_state_48;
    u32 handle_tag = (u32)entity->link.index & K22_HANDLE_PREFIX_MASK;

    if (entity == sentinel || handle_tag == K22_LEVEL_ENTITY_TYPE_TAG) {
        return;
    }

    if (CCScriptVM_IsEntityRenderable(entity) != 0U) {
        CPhysicsOde_UnregisterPhysicsEntityCollider(entity);
    }

    Acknex_Thunk_StrForNumImpl(entity);

    if (entity->emask != 0) {
        CCScriptVM_CancelTasksForObject(entity, 1);
        CCScriptVM_ClearObjectReferences(entity);
    }

    if (skip_unlink != 0) {
        return;
    }

    CWorldEntityMgr_UnlinkEntityNode(entity);

    if (g_render_freeze_flag != 1) {
        if ((ext->internal_flags & K22_ENTITY_DYNLIGHT_ACTIVE) != 0U) {
            CWorldEntityMgr_ReleaseEntityRenderSlot(entity);
        }

        K22EntitySoundSlot *sound_slots = (K22EntitySoundSlot *)&g_ent_state_43;
        s32 slot_idx;

        for (slot_idx = 0; slot_idx < K22_ENTITY_SOUND_SLOT_COUNT; ++slot_idx) {
            if (sound_slots[slot_idx].sound_obj != 0U &&
                sound_slots[slot_idx].entity_render_slot == (void *)&ext->render_slot) {
                CAudioMgr_PlayOrUpdateSoundChannel(
                    NULL,
                    sound_slots[slot_idx].channel_handle,
                    0,
                    NULL,
                    NULL,
                    0.0f,
                    0U
                );
                sound_slots[slot_idx].sound_obj = 0U;
            }
        }
    }

    CCScriptVM_SetScriptObjectTypeTag(entity);
}

/* Dispatches a script or native callback with no temporary argument overrides. */
void CCScriptVM_InvokeScriptCallbackDirect(void *callback)
{
    CCScriptVM_DispatchFunctionCall(callback);
}

/* Dispatches a script or native callback while temporarily binding arg1. */
void CCScriptVM_InvokeScriptCallbackWithOneArg(void *callback, s32 first_arg)
{
    var prev_first = *g_ack__arg1;

    *g_ack__arg1 = first_arg;
    CCScriptVM_DispatchFunctionCall(callback);
    *g_ack__arg1 = prev_first;
}

/* Dispatches a script or native callback while temporarily binding arg1 and arg2. */
void CCScriptVM_InvokeScriptCallbackWithTwoArgs(void *callback, s32 first_arg, s32 second_arg)
{
    var prev_first = *g_ack__arg1;
    var prev_second = *g_ack__arg2;

    *g_ack__arg1 = first_arg;
    *g_ack__arg2 = second_arg;
    CCScriptVM_DispatchFunctionCall(callback);
    *g_ack__arg1 = prev_first;
    *g_ack__arg2 = prev_second;
}

/* Fires a global/entity event callback with event_type and a single argument. */
u32 CCScriptVM_TriggerEntityEventCallback(void *callback, s32 event_type, s32 first_arg)
{
    var prev_first;

    if (event_type != 0) {
        g_scr_state_124 = 1U;
        *g_ack_event_type = event_type;
    }

    prev_first = *g_ack__arg1;
    *g_ack__arg1 = first_arg;
    CCScriptVM_DispatchFunctionCall(callback);
    *g_ack__arg1 = prev_first;

    g_scr_state_124 = 0U;
    *g_ack_event_type = 0;
    return 0U;
}

/* Fires an entity event callback while preserving active my/you context and arg1/arg2. */
u32 CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type)
{
    u32 prev_my_ctx;
    u32 prev_you_ctx;
    var prev_first;
    var prev_second;

    if (event_type != 0) {
        g_scr_state_124 = 1U;
        *g_ack_event_type = event_type;
    }

    prev_my_ctx = g_bsp_state_4;
    prev_you_ctx = g_bsp_state_5;
    if (second_arg != 0) {
        g_bsp_state_5 = (u32)second_arg;
    }
    if (first_arg != 0) {
        g_bsp_state_4 = (u32)first_arg;
    }

    prev_first = *g_ack__arg1;
    prev_second = *g_ack__arg2;
    *g_ack__arg1 = first_arg;
    *g_ack__arg2 = second_arg;
    CCScriptVM_DispatchFunctionCall(callback);
    *g_ack__arg1 = prev_first;
    *g_ack__arg2 = prev_second;

    g_scr_state_124 = 0U;
    g_bsp_state_4 = prev_my_ctx;
    g_bsp_state_5 = prev_you_ctx;
    *g_ack_event_type = 0;
    return 0U;
}

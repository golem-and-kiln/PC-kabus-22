#ifndef K22_SCRIPT_VM_RUNTIME_OPS_H
#define K22_SCRIPT_VM_RUNTIME_OPS_H

/* =========================================================================
 * C-Script VM Entity Teardown & Script Callback / Event Dispatchers
 * ========================================================================= */

#include "engine_globals.h"
#include "script/vm_runtime_core.h"

#define K22_ENTITY_SOUND_SLOT_COUNT 16

#pragma pack(push, 4)

typedef struct K22EntitySoundSlot {
    u32   reserved_00[3];
    f32   volume;
    u32   reserved_10[3];
    f32   max_distance;
    u32   reserved_20;
    s32   channel_handle;
    u32   sound_obj;
    void *entity_render_slot;
} K22EntitySoundSlot;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22EntitySoundSlot) == 0x30, "K22EntitySoundSlot must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntitySoundSlot, channel_handle) == 0x24, "K22EntitySoundSlot.channel_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntitySoundSlot, sound_obj) == 0x28, "K22EntitySoundSlot.sound_obj mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntitySoundSlot, entity_render_slot) == 0x2C, "K22EntitySoundSlot.entity_render_slot mismatch");

extern s32 g_render_freeze_flag;

/* Module functions */
void CCScriptVM_DestroyEntity(AcknexTypesENTITY *entity, s32 skip_unlink);
void CCScriptVM_InvokeScriptCallbackDirect(void *callback);
void CCScriptVM_InvokeScriptCallbackWithOneArg(void *callback, s32 first_arg);
void CCScriptVM_InvokeScriptCallbackWithTwoArgs(void *callback, s32 first_arg, s32 second_arg);
u32  CCScriptVM_TriggerEntityEventCallback(void *callback, s32 event_type, s32 first_arg);
u32  CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);

/* Cross-module engine prototypes */
u32  CCScriptVM_CancelTasksForObject(void *target_obj, s32 clear_you);
s32  CCScriptVM_DispatchFunctionCall(void *callback);
s32  CAudioMgr_PlayOrUpdateSoundChannel(
    AcknexTypesSOUND *sound,
    s32 channel_handle,
    var volume,
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    f32 max_distance,
    u32 sound_flags
);
void Acknex_Thunk_StrForNumImpl(AcknexTypesENTITY *entity);
void CWorldEntityMgr_UnlinkEntityNode(AcknexTypesENTITY *entity);
void CPhysicsOde_UnregisterPhysicsEntityCollider(AcknexTypesENTITY *entity);

#endif /* K22_SCRIPT_VM_RUNTIME_OPS_H */

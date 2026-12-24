/* C-Script VM cooperative task scheduler, wait-queue frame management, and bytecode interpreter. */

#include "script/vm_scheduler.h"

#include <string.h>

static s32 *resolve_vm_op1(const K22VmInstruction *insn)
{
    s32 *resolved = insn->op1_ptr;

    g_scr_state_118 = (u32)(uintptr_t)resolved;
    if ((insn->flags & K22_VM_OP1_INDIRECT_2) != 0U) {
        u8 *base_bytes;
        s32 *mid_ptr;
        u8 *final_bytes;

        if (*resolved == 0) {
            return NULL;
        }
        base_bytes = (u8 *)(uintptr_t)(*resolved);
        mid_ptr = (s32 *)&base_bytes[insn->op1_off1];
        g_scr_state_118 = (u32)(uintptr_t)mid_ptr;
        final_bytes = (u8 *)(uintptr_t)(*mid_ptr);
        resolved = (s32 *)&final_bytes[insn->op1_off2];
        g_scr_state_118 = (u32)(uintptr_t)resolved;
    } else if ((insn->flags & K22_VM_OP1_INDIRECT_1) != 0U) {
        u8 *base_bytes;

        if (*resolved == 0) {
            return NULL;
        }
        base_bytes = (u8 *)(uintptr_t)(*resolved);
        resolved = (s32 *)&base_bytes[insn->op1_off1];
        g_scr_state_118 = (u32)(uintptr_t)resolved;
    }
    return resolved;
}

static s32 *resolve_vm_op2(const K22VmInstruction *insn)
{
    s32 *resolved = insn->op2_ptr;

    g_scr_state_123 = (u32)(uintptr_t)resolved;
    if ((insn->flags & K22_VM_OP2_INDIRECT_2) != 0U) {
        u8 *base_bytes;
        s32 *mid_ptr;
        u8 *final_bytes;

        if (*resolved == 0) {
            return NULL;
        }
        base_bytes = (u8 *)(uintptr_t)(*resolved);
        mid_ptr = (s32 *)&base_bytes[insn->op2_off1];
        g_scr_state_123 = (u32)(uintptr_t)mid_ptr;
        final_bytes = (u8 *)(uintptr_t)(*mid_ptr);
        resolved = (s32 *)&final_bytes[insn->op2_off2];
        g_scr_state_123 = (u32)(uintptr_t)resolved;
    } else if ((insn->flags & K22_VM_OP2_INDIRECT_1) != 0U) {
        u8 *base_bytes;

        if (*resolved == 0) {
            return NULL;
        }
        base_bytes = (u8 *)(uintptr_t)(*resolved);
        resolved = (s32 *)&base_bytes[insn->op2_off1];
        g_scr_state_123 = (u32)(uintptr_t)resolved;
    }
    return resolved;
}

static s32 *resolve_vm_op3(const K22VmInstruction *insn, const s32 *op2_resolved)
{
    s32 *resolved = insn->op3_ptr;

    g_scr_state_120 = (u32)(uintptr_t)resolved;
    if ((insn->flags & K22_VM_OP3_INDIRECT_2) != 0U) {
        u8 *base_bytes;
        s32 *mid_ptr;
        u8 *final_bytes;

        if (*resolved == 0) {
            return NULL;
        }
        base_bytes = (u8 *)(uintptr_t)(*op2_resolved);
        mid_ptr = (s32 *)&base_bytes[insn->imm0.off1];
        g_scr_state_120 = (u32)(uintptr_t)mid_ptr;
        final_bytes = (u8 *)(uintptr_t)(*mid_ptr);
        resolved = (s32 *)&final_bytes[insn->imm1.off2];
        g_scr_state_120 = (u32)(uintptr_t)resolved;
    } else if ((insn->flags & K22_VM_OP3_INDIRECT_1) != 0U) {
        u8 *base_bytes;

        if (*resolved == 0) {
            return NULL;
        }
        base_bytes = (u8 *)(uintptr_t)(*resolved);
        resolved = (s32 *)&base_bytes[insn->imm0.off1];
        g_scr_state_120 = (u32)(uintptr_t)resolved;
    }
    return resolved;
}

static void clear_matching_func_in_queue(K22VmThread *queue_head, const K22VmScriptFunc *func)
{
    K22VmThread *cursor = queue_head;

    g_scr_state_122 = (u32)(uintptr_t)cursor;
    while (cursor->next != NULL) {
        K22VmThread *next_thread = cursor->next;

        if (cursor->func == func) {
            cursor->func = NULL;
            cursor->wait_ticks = 0;
        }
        cursor = next_thread;
        g_scr_state_122 = (u32)(uintptr_t)cursor;
    }
}

static void clear_matching_object_in_queue(K22VmThread *queue_head, const void *target_obj, s32 clear_you)
{
    K22VmThread *cursor = queue_head;

    g_scr_state_122 = (u32)(uintptr_t)cursor;
    while (cursor->next != NULL) {
        K22VmThread *next_thread = cursor->next;

        if (cursor->my_entity == target_obj) {
            cursor->func = NULL;
            cursor->wait_ticks = 0;
        }
        if (clear_you != 0 && cursor->you_entity == target_obj) {
            cursor->you_entity = NULL;
        }
        cursor = next_thread;
        g_scr_state_122 = (u32)(uintptr_t)cursor;
    }
}

/* Cancels all queued or active VM tasks belonging to the given script function. */
void CCScriptVM_CancelTasksByFunction(K22VmScriptFunc *func)
{
    clear_matching_func_in_queue((K22VmThread *)(uintptr_t)g_scr_state_117, func);
    clear_matching_func_in_queue((K22VmThread *)(uintptr_t)g_scr_state_115, func);
}

/* Copies the active waiting thread record and its parameter vectors onto the next-frame queue. */
void CCScriptVM_PushThreadStackFrame(void)
{
    K22VmThread *active = (K22VmThread *)(uintptr_t)g_scr_state_115;
    K22VmThread *cur_slot = (K22VmThread *)(uintptr_t)g_scr_state_112;
    u8 *pool_end = (u8 *)(uintptr_t)g_scr_state_117 + g_scr_state_125;
    s32 param_count = active->func->param_count;
    size_t frame_bytes = offsetof(K22VmThread, locals) + (size_t)param_count * sizeof(AcknexTypesVECTOR);
    K22VmThread *next_slot = (K22VmThread *)&cur_slot->locals[param_count];

    if ((u8 *)cur_slot + frame_bytes < pool_end) {
        memcpy(cur_slot, active, frame_bytes);
        cur_slot->next = next_slot;
        g_scr_state_112 = (u32)(uintptr_t)next_slot;
        next_slot->next = NULL;
        active->func = NULL;
    }
}

/* Cancels all scheduled tasks owned by target_obj and optionally clears you_entity references. */
u32 CCScriptVM_CancelTasksForObject(void *target_obj, s32 clear_you)
{
    if (target_obj == NULL) {
        return 0U;
    }

    clear_matching_object_in_queue((K22VmThread *)(uintptr_t)g_scr_state_117, target_obj, clear_you);
    clear_matching_object_in_queue((K22VmThread *)(uintptr_t)g_scr_state_115, target_obj, clear_you);
    return 1U;
}

/* Reads a networked string update packet, updates the target STRING, and fires its callback. */
AcknexTypesSTRING *CCScriptVM_ExecuteEntityAction(void *net_stream)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)net_stream;
    u32 string_id = (u32)CCScriptVM_ReadInt16(ring);
    AcknexTypesSTRING *target_str = Acknex_FindScriptStringById(string_id);
    const char *text;

    g_ent_state_26 = (u32)(uintptr_t)target_str;
    text = CWorldEntityMgr_ReadNetBufferString(ring);
    if ((ring->flags & K22_RING_FLAG_UNDERFLOW) != 0U) {
        return NULL;
    }

    if (target_str != NULL && text != NULL) {
        Acknex_SetStringValue(target_str, text);
        CCScriptVM_InvokeScriptCallbackDirect((void *)(uintptr_t)g_scr_state_79);
    }
    return (AcknexTypesSTRING *)(uintptr_t)g_ent_state_26;
}

/* Restores saved VM context and parameter vectors for the current waiting task and resumes it. */
void CCScriptVM_ResumeTask(void)
{
    K22VmThread *active = (K22VmThread *)(uintptr_t)g_scr_state_115;
    K22VmScriptFunc *func = active->func;

    func->target.current_ip = active->prev_ip;
    g_bsp_state_4 = (u32)(uintptr_t)active->my_entity;
    g_bsp_state_5 = (u32)(uintptr_t)active->you_entity;
    *g_ack__arg1 = active->call_param1;
    *g_ack__arg2 = active->call_param2;
    *g_ack__arg3 = active->call_param3;
    *g_ack__arg4 = active->call_param4;

    CCScriptVM_PopulateNodeVectorList(active->locals, func->param_count);
    *g_ack_num_actions += ACK_VAR_FROM_INT(1);
    CCScriptVM_ExecuteScriptThreadInstructions(func);
    active->func = NULL;
}

/* Enqueues a script function onto the wait queue with no entity context. */
u32 CCScriptVM_WaitTicks(K22VmScriptFunc *func)
{
    if (func == NULL) {
        return 0U;
    }
    return Acknex_WaitOrWaitt(
        func, func->target.current_ip, func->target.current_ip, 0, NULL, NULL, 0, 0, 0, 0);
}

/* Enqueues a script function onto the wait queue bound to my_entity and you_entity. */
u32 CCScriptVM_WaitTicksWithContext(K22VmScriptFunc *func, AcknexTypesENTITY *my_entity, AcknexTypesENTITY *you_entity)
{
    if (func == NULL) {
        return 0U;
    }
    return Acknex_WaitOrWaitt(
        func, func->target.current_ip, func->target.current_ip, 0, my_entity, you_entity, 0, 0, 0, 0);
}

/* Executes a script function, external plugin function (passing active me), or C callback. */
u32 CCScriptVM_ExecuteFunction(u32 func_ptr)
{
    K22VmScriptFunc *func = (K22VmScriptFunc *)(uintptr_t)func_ptr;

    if (func == NULL) {
        return 0U;
    }

    if (func->link.index < K22_VM_FUNC_ID_MIN || func->link.index > (s32)g_scr_state_59) {
        ((K22VmLegacyCallback)(uintptr_t)func_ptr)(*g_ack__arg1, *g_ack__arg2);
        return 0U;
    }

    if ((func->flags & K22_VM_FUNC_EXTERNAL) != 0U) {
        CCScriptVM_ResolveExternalFunction(func);
        if (func->target.ext_proc != NULL) {
            return ((K22VmExtProc1)func->target.ext_proc)((s32)g_bsp_state_4);
        }
        return 0U;
    }

    return (u32)CCScriptVM_ExecuteScriptThreadInstructions(func);
}

/* Advances the double-buffered VM wait queues across normal and priority task passes. */
void CCScriptVM_UpdateScheduler(void)
{
    s32 priority_pass;

    if (g_scr_state_117 == g_ren_state_50) {
        g_scr_state_114 = g_ren_state_50;
        g_scr_state_112 = g_ren_state_51;
    } else {
        g_scr_state_114 = g_ren_state_51;
        g_scr_state_112 = g_ren_state_50;
    }

    g_scr_state_117 = g_scr_state_112;
    ((K22VmThread *)(uintptr_t)g_scr_state_112)->next = NULL;

    for (priority_pass = 2; priority_pass >= 0; priority_pass -= 2) {
        K22VmThread *thread = (K22VmThread *)(uintptr_t)g_scr_state_114;

        g_scr_state_115 = (u32)(uintptr_t)thread;
        while (thread != NULL && thread->next != NULL) {
            s32 resumed = 0;

            if (thread->func != NULL &&
                thread->resume_ip != NULL &&
                (u32)priority_pass != (thread->func->flags & K22_VM_FUNC_PRIORITY)) {
                var freeze_mode = *g_ack_freeze_mode;

                if (freeze_mode < K22_FREEZE_ALL_THRESHOLD &&
                    (freeze_mode < K22_FREEZE_ENTITY_THRESHOLD || thread->my_entity == NULL)) {
                    if (thread->resume_ip->opcode == K22_VM_OP_INKEY ||
                        ((u32)thread->wait_ticks & K22_WAIT_STRING_HANDLE_MASK) == K22_WAIT_STRING_HANDLE_TAG) {
                        AcknexTypesSTRING *inkey_str = Acknex_FindScriptStringById((u32)thread->wait_ticks);
                        if (CCScriptVM_RunInkeyTextInputLoop((K22InkeyString *)inkey_str) != 0U) {
                            CCScriptVM_ResumeTask();
                            resumed = 1;
                        }
                    } else if (thread->wait_ticks < ACK_VAR_FROM_INT(1)) {
                        s32 frame_time = *g_ack_time;
                        s32 clamped_time = (frame_time <= K22_WAIT_TIME_CLAMP) ? frame_time : K22_WAIT_TIME_CLAMP;

                        if (-clamped_time < thread->wait_ticks) {
                            CCScriptVM_ResumeTask();
                            resumed = 1;
                        } else {
                            thread->wait_ticks += frame_time;
                            if (thread->wait_ticks > 0) {
                                thread->wait_ticks = 0;
                            }
                        }
                    } else {
                        thread->wait_ticks -= ACK_VAR_FROM_INT(1);
                    }
                }

                if (!resumed) {
                    CCScriptVM_PushThreadStackFrame();
                }
            }

            thread = ((K22VmThread *)(uintptr_t)g_scr_state_115)->next;
            g_scr_state_115 = (u32)(uintptr_t)thread;
        }
    }

    g_bsp_state_5 = 0U;
    g_bsp_state_4 = 0U;
}

/* Executes WDL bytecode instruction nodes for func until return, wait yield, or end of chain. */
s32 CCScriptVM_ExecuteScriptThreadInstructions(K22VmScriptFunc *func)
{
    K22VmInstruction *insn;

    if (func == NULL) {
        return 0;
    }

    insn = func->target.current_ip;
    func->target.current_ip = func->entry_ip;

    while (insn != NULL) {
        u32 prev_my_ctx = g_bsp_state_4;
        K22VmInstruction *next_insn = insn->next;

        g_scr_state_116 = (u32)(uintptr_t)insn;
        g_scr_state_128 = (u32)(uintptr_t)func;

        if (insn->opcode == K22_VM_OP_CALL_RET) {
            g_scr_state_119 = ((K22VmExtProc0)insn->imm1.fn_ptr)();
            if ((g_scr_state_126 & K22_VM_EXEC_BREAK_FLAG) != 0U) {
                g_scr_state_126 &= ~K22_VM_EXEC_BREAK_FLAG;
                return (s32)g_scr_state_119;
            }
            insn = next_insn;
            continue;
        }

        g_bsp_state_4 = prev_my_ctx;

        switch (insn->opcode) {
        case K22_VM_OP_ASSIGN: {
            s32 *dst_ptr = resolve_vm_op1(insn);
            s32 *src_ptr;

            if (dst_ptr == NULL) {
                break;
            }
            src_ptr = resolve_vm_op2(insn);
            if (src_ptr == NULL) {
                break;
            }
            *dst_ptr = *src_ptr;
            g_scr_state_119 = (u32)*dst_ptr;
            break;
        }

        case K22_VM_OP_COPY_ARGS:
            g_scr_state_127 = 1U;
            memcpy(&g_scr_state_121, insn->imm1.src_ptr, insn->imm0.byte_count);
            break;

        case K22_VM_OP_BRANCH_FALSE:
            g_scr_state_119 = ((K22VmExtProc0)insn->imm1.fn_ptr)();
            if (g_scr_state_119 == 0U) {
                next_insn = insn->imm0.jump_target;
            }
            break;

        case K22_VM_OP_JUMP_A:
        case K22_VM_OP_JUMP_B:
            next_insn = insn->imm0.jump_target;
            break;

        case K22_VM_OP_TAIL_CALL: {
            s32 *target_ptr = resolve_vm_op1(insn);
            K22VmScriptFunc *target_func;

            if (target_ptr == NULL || *target_ptr == 0) {
                break;
            }
            target_func = (K22VmScriptFunc *)(uintptr_t)*target_ptr;
            next_insn = target_func->target.current_ip;
            target_func->target.current_ip = target_func->entry_ip;
            func = target_func;
            break;
        }

        case K22_VM_OP_ENT_PLAYSOUND: {
            s32 *ent_ptr = resolve_vm_op1(insn);
            s32 *snd_ptr;
            s32 *vol_ptr;
            s32 handle = 0;

            if (ent_ptr == NULL) {
                break;
            }
            snd_ptr = resolve_vm_op2(insn);
            if (snd_ptr == NULL) {
                break;
            }
            vol_ptr = resolve_vm_op3(insn, snd_ptr);
            if (vol_ptr == NULL) {
                break;
            }
            if (*snd_ptr != 0 && *vol_ptr != 0) {
                handle = CAudioMgr_EntPlayloopOrEntPlaysound(
                    (AcknexTypesENTITY *)(uintptr_t)*ent_ptr,
                    (AcknexTypesSOUND *)(uintptr_t)*snd_ptr,
                    (var)*vol_ptr,
                    0
                );
            }
            *g_ack_result = (handle < 0) ? 0 : handle;
            break;
        }

        case K22_VM_OP_SND_TUNE: {
            s32 *handle_ptr = resolve_vm_op1(insn);
            s32 *vol_ptr;
            s32 *bal_ptr;
            s32 tune_ok;

            if (handle_ptr == NULL) {
                break;
            }
            vol_ptr = resolve_vm_op2(insn);
            if (vol_ptr == NULL) {
                break;
            }
            bal_ptr = resolve_vm_op3(insn, vol_ptr);
            if (bal_ptr == NULL) {
                break;
            }
            tune_ok = Acknex_SndTuneImpl(*handle_ptr, (var)*vol_ptr, (var)*bal_ptr, 0);
            *g_ack_result = ACK_VAR_FROM_INT(tune_ok);
            break;
        }

        case K22_VM_OP_VIDEO_SWITCH: {
            s32 *mode_ptr = resolve_vm_op1(insn);
            s32 *depth_ptr;
            s32 *screen_ptr;

            if (mode_ptr == NULL) {
                break;
            }
            depth_ptr = resolve_vm_op2(insn);
            if (depth_ptr == NULL) {
                break;
            }
            screen_ptr = resolve_vm_op3(insn, depth_ptr);
            if (screen_ptr == NULL) {
                break;
            }
            Acknex_VideoSetOrVideoSwitch((var)*mode_ptr, (var)*depth_ptr, (var)*screen_ptr, 0, 0);
            break;
        }

        case K22_VM_OP_LEVEL_SAVE_CMD: {
            s32 *str_slot;
            AcknexTypesSTRING *str_obj;
            s32 *num_ptr;

            *g_ack_result = 0;
            str_slot = resolve_vm_op1(insn);
            if (str_slot == NULL || *str_slot == 0) {
                break;
            }
            str_obj = (AcknexTypesSTRING *)(uintptr_t)*str_slot;
            g_scr_state_165 = (u32)(uintptr_t)str_obj->chars;
            g_scr_state_164 = insn->imm1.flags_ext;
            if ((g_scr_state_164 & K22_VM_SAVE_SKIP_OP2_MASK) != 0U) {
                break;
            }
            num_ptr = resolve_vm_op2(insn);
            if (num_ptr == NULL) {
                break;
            }
            g_scr_state_166 = (u32)*num_ptr;
            if ((g_scr_state_164 & K22_VM_SAVE_EXEC_MASK) != 0U) {
                Acknex_ProcessPendingLevelAndSaveCommands();
                g_scr_state_164 = 0U;
            }
            break;
        }

        case K22_VM_OP_FILE_CPY: {
            s32 *str_slot = resolve_vm_op1(insn);
            s32 *slot_num_ptr;

            if (str_slot == NULL) {
                break;
            }
            slot_num_ptr = resolve_vm_op2(insn);
            if (slot_num_ptr == NULL || *str_slot == 0) {
                break;
            }
            if (Acknex_FileDispatch_FileCpy(
                    ((AcknexTypesSTRING *)(uintptr_t)*str_slot)->chars,
                    (var)*slot_num_ptr,
                    1,
                    "jpg") == 0) {
                Acknex_Thunk_strncpy((const char *)&g_scr_state_163);
            }
            break;
        }

        case K22_VM_OP_CANCEL_MY_TASKS:
            if (g_bsp_state_4 != 0U) {
                CCScriptVM_CancelTasksForObject((void *)(uintptr_t)g_bsp_state_4, 0);
                g_scr_state_113 = g_bsp_state_4;
            }
            break;

        case K22_VM_OP_CANCEL_FUNC_TASKS:
            CCScriptVM_CancelTasksByFunction(func);
            break;

        case K22_VM_OP_BMAP_FOR_SCREEN: {
            s32 *x_ptr = resolve_vm_op1(insn);
            s32 *y_ptr;

            if (x_ptr == NULL) {
                break;
            }
            y_ptr = resolve_vm_op2(insn);
            if (y_ptr == NULL) {
                break;
            }
            Acknex_BmapForScreenImpl(
                (AcknexTypesBMAP *)insn->imm0.ptr,
                ACK_INT_FROM_VAR((var)*x_ptr),
                ACK_INT_FROM_VAR((var)*y_ptr)
            );
            break;
        }

        case K22_VM_OP_ENT_CREATE: {
            s32 *str_slot = resolve_vm_op1(insn);
            s32 *pos_ptr;
            s32 *action_ptr;

            if (str_slot == NULL) {
                break;
            }
            pos_ptr = resolve_vm_op2(insn);
            if (pos_ptr == NULL) {
                break;
            }
            action_ptr = resolve_vm_op3(insn, pos_ptr);
            if (action_ptr == NULL || *str_slot == 0) {
                break;
            }
            g_bsp_state_5 = (u32)(uintptr_t)Acknex_EntCreateOrEntCreatelocal(
                ((AcknexTypesSTRING *)(uintptr_t)*str_slot)->chars,
                (const AcknexTypesVECTOR *)pos_ptr,
                (void *)(uintptr_t)*action_ptr,
                0
            );
            break;
        }

        case K22_VM_OP_ENT_MOVE: {
            s32 *ent_slot = resolve_vm_op1(insn);
            s32 *rel_ptr;
            s32 *abs_ptr;

            if (ent_slot == NULL) {
                break;
            }
            rel_ptr = resolve_vm_op2(insn);
            if (rel_ptr == NULL) {
                break;
            }
            abs_ptr = resolve_vm_op3(insn, rel_ptr);
            if (abs_ptr == NULL || *ent_slot == 0) {
                break;
            }
            g_bsp_state_52 = K22_ENT_MOVE_DEFAULT_FLAGS;
            g_bsp_state_4 = (u32)*ent_slot;
            Acknex_EntMoveImpl(
                (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_4,
                (const AcknexTypesVECTOR *)rel_ptr,
                (const AcknexTypesVECTOR *)abs_ptr
            );
            g_bsp_state_4 = prev_my_ctx;
            break;
        }

        case K22_VM_OP_ENT_MORPH: {
            s32 *str_slot = resolve_vm_op1(insn);
            s32 *ent_ptr;

            if (str_slot == NULL) {
                break;
            }
            ent_ptr = resolve_vm_op2(insn);
            if (ent_ptr == NULL || *str_slot == 0) {
                break;
            }
            Acknex_EntMorphOrEntMorphskin(
                ((AcknexTypesSTRING *)(uintptr_t)*str_slot)->chars,
                (AcknexTypesENTITY *)(uintptr_t)*ent_ptr,
                0
            );
            break;
        }

        case K22_VM_OP_ANG_DIFF: {
            s32 *ent_slot = resolve_vm_op1(insn);
            s32 *ang_ptr;
            s32 *unused_ptr;

            if (ent_slot == NULL) {
                break;
            }
            ang_ptr = resolve_vm_op2(insn);
            if (ang_ptr == NULL) {
                break;
            }
            unused_ptr = resolve_vm_op3(insn, ang_ptr);
            if (unused_ptr == NULL || *ent_slot == 0) {
                break;
            }
            CCScriptVM_ScriptAngDiff(
                (AcknexTypesENTITY *)(uintptr_t)*ent_slot,
                (const AcknexTypesVECTOR *)ang_ptr,
                (const AcknexTypesVECTOR *)unused_ptr
            );
            break;
        }

        case K22_VM_OP_EFFECT: {
            s32 *count_ptr = resolve_vm_op1(insn);
            s32 *pos_ptr;
            s32 *effect_ptr;

            if (count_ptr == NULL) {
                break;
            }
            pos_ptr = resolve_vm_op2(insn);
            if (pos_ptr == NULL) {
                break;
            }
            effect_ptr = resolve_vm_op3(insn, pos_ptr);
            if (effect_ptr == NULL || *count_ptr == 0) {
                break;
            }
            Acknex_EffectOrEffectLocal(
                (void *)(uintptr_t)*effect_ptr,
                ACK_INT_FROM_VAR((var)*count_ptr),
                (const AcknexTypesVECTOR *)pos_ptr,
                (const AcknexTypesVECTOR *)&g_scr_state_129,
                0
            );
            break;
        }

        case K22_VM_OP_SCAN_ENTITY: {
            s32 *pos_ptr = resolve_vm_op1(insn);
            s32 *ang_ptr;
            s32 *cone_ptr;

            if (pos_ptr == NULL) {
                break;
            }
            ang_ptr = resolve_vm_op2(insn);
            if (ang_ptr == NULL) {
                break;
            }
            cone_ptr = resolve_vm_op3(insn, ang_ptr);
            if (cone_ptr == NULL) {
                break;
            }
            Acknex_ScanEntityOrScanPath(
                (const AcknexTypesVECTOR *)pos_ptr,
                (const AcknexTypesANGLE *)ang_ptr,
                (const AcknexTypesVECTOR *)cone_ptr,
                K22_SCAN_ENTITY_MODE
            );
            break;
        }

        case K22_VM_OP_SCAN_PATH: {
            s32 *pos_ptr = resolve_vm_op1(insn);
            s32 *ang_ptr;
            s32 *cone_ptr;

            if (pos_ptr == NULL) {
                break;
            }
            ang_ptr = resolve_vm_op2(insn);
            if (ang_ptr == NULL) {
                break;
            }
            cone_ptr = resolve_vm_op3(insn, ang_ptr);
            if (cone_ptr == NULL) {
                break;
            }
            Acknex_ScanEntityOrScanPath(
                (const AcknexTypesVECTOR *)pos_ptr,
                (const AcknexTypesANGLE *)ang_ptr,
                (const AcknexTypesVECTOR *)cone_ptr,
                K22_SCAN_PATH_MODE
            );
            break;
        }

        case K22_VM_OP_TRACE: {
            s32 *from_ptr = resolve_vm_op1(insn);
            s32 *to_ptr;

            if (from_ptr == NULL) {
                break;
            }
            to_ptr = resolve_vm_op2(insn);
            if (to_ptr == NULL) {
                break;
            }
            g_bsp_state_52 = K22_TRACE_DEFAULT_FLAGS;
            Acknex_TraceImpl((const AcknexTypesVECTOR *)from_ptr, (const AcknexTypesVECTOR *)to_ptr);
            break;
        }

        case K22_VM_OP_CHECK_CONTENT: {
            s32 *ent_slot = resolve_vm_op1(insn);
            s32 *pos_ptr;

            if (ent_slot == NULL) {
                break;
            }
            pos_ptr = resolve_vm_op2(insn);
            if (pos_ptr == NULL) {
                break;
            }
            CWorldEntityMgr_CheckPointContents((AcknexTypesENTITY *)(uintptr_t)*ent_slot, (const AcknexTypesVECTOR *)pos_ptr);
            break;
        }

        case K22_VM_OP_CALL_VOID_0:
            if (insn->imm1.fn_ptr != NULL) {
                ((K22VmVoidProc0)insn->imm1.fn_ptr)();
            }
            break;

        case K22_VM_OP_CALL_VOID_1: {
            s32 *param_ptr = resolve_vm_op1(insn);

            if (insn->imm1.fn_ptr != NULL && param_ptr != NULL) {
                ((K22VmVoidProc1)insn->imm1.fn_ptr)(*param_ptr);
            }
            break;
        }

        case K22_VM_OP_CALL_RET_0: {
            s32 *dst_ptr = resolve_vm_op1(insn);

            if (insn->imm1.fn_ptr != NULL && dst_ptr != NULL) {
                *dst_ptr = ((K22VmRetProc0)insn->imm1.fn_ptr)();
            }
            break;
        }

        case K22_VM_OP_CALL_RET_1: {
            s32 *dst_ptr = resolve_vm_op1(insn);
            s32 *param_ptr;

            if (dst_ptr == NULL) {
                break;
            }
            param_ptr = resolve_vm_op2(insn);
            if (insn->imm1.fn_ptr != NULL && param_ptr != NULL) {
                *dst_ptr = ((K22VmRetProc1)insn->imm1.fn_ptr)(*param_ptr);
            }
            break;
        }

        case K22_VM_OP_CALL_VOID_2: {
            s32 *first_ptr = resolve_vm_op1(insn);
            s32 *second_ptr;

            if (first_ptr == NULL) {
                break;
            }
            second_ptr = resolve_vm_op2(insn);
            if (insn->imm1.fn_ptr != NULL && second_ptr != NULL) {
                ((K22VmVoidProc2)insn->imm1.fn_ptr)(*first_ptr, *second_ptr);
            }
            break;
        }

        case K22_VM_OP_CALL_RET_2: {
            s32 *dst_ptr = resolve_vm_op1(insn);
            s32 *first_ptr;
            s32 *second_ptr;

            if (dst_ptr == NULL) {
                break;
            }
            first_ptr = resolve_vm_op2(insn);
            if (first_ptr == NULL) {
                break;
            }
            second_ptr = resolve_vm_op3(insn, first_ptr);
            if (insn->imm1.fn_ptr != NULL && second_ptr != NULL) {
                *dst_ptr = ((K22VmRetProc2)insn->imm1.fn_ptr)(*first_ptr, *second_ptr);
            }
            break;
        }

        case K22_VM_OP_CALL_VOID_3: {
            s32 *first_ptr = resolve_vm_op1(insn);
            s32 *second_ptr;
            s32 *third_ptr;

            if (first_ptr == NULL) {
                break;
            }
            second_ptr = resolve_vm_op2(insn);
            if (second_ptr == NULL) {
                break;
            }
            third_ptr = resolve_vm_op3(insn, second_ptr);
            if (insn->imm1.fn_ptr != NULL && third_ptr != NULL) {
                ((K22VmVoidProc3)insn->imm1.fn_ptr)(*first_ptr, *second_ptr, *third_ptr);
            }
            break;
        }

        case K22_VM_OP_YIELD_WAIT:
            g_scr_state_164 |= K22_VM_SAVE_ABORT_FLAG;
            g_scr_state_132 = (u32)insn->imm0.val;
            return 1;

        case K22_VM_OP_SEND_SKILL: {
            s32 *skill_ptr = resolve_vm_op1(insn);

            if (skill_ptr != NULL) {
                Acknex_SendSkillImpl((var *)skill_ptr, 0);
            }
            break;
        }

        case K22_VM_OP_SET_PRIORITY:
            func->flags |= K22_VM_FUNC_PRIORITY;
            break;

        case K22_VM_OP_SET_VECTOR: {
            s32 *vec_ptr = resolve_vm_op1(insn);

            if (vec_ptr == NULL) {
                break;
            }
            vec_ptr[0] = (s32)(uintptr_t)insn->op2_ptr;
            vec_ptr[1] = insn->imm0.val;
            vec_ptr[2] = insn->imm1.val;
            break;
        }

        case K22_VM_OP_RETURN:
            return (s32)g_scr_state_119;

        default:
            break;
        }

        insn = next_insn;
    }

    return (s32)g_scr_state_119;
}

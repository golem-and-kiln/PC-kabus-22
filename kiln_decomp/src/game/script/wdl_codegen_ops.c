/* Allocates and appends a WDL bytecode instruction node to the active script function. */

#include "script/wdl_codegen_ops.h"

/* Appends a new script instruction with optional trailing payload bytes and resets operand scratch state. */
u32 CScriptCompiler_EmitScriptInstruction(u32 opcode, s32 extra_bytes)
{
    K22ScriptInstruction *instr;
    K22ScriptInstruction *tail;
    K22ScriptFunction *cur_func;

    if (extra_bytes < 0) {
        return 0xFFFFFFFFU;
    }

    instr = (K22ScriptInstruction *)Acknex_AllocZeroMemory(
        (u32)sizeof(K22ScriptInstruction) + (u32)extra_bytes
    );
    instr->next = NULL;

    if (g_scr_state_76 == 0U) {
        cur_func = (K22ScriptFunction *)(uintptr_t)g_scr_state_74;
        cur_func->first_instr = instr;
        cur_func->entry_instr = instr;
    } else {
        for (tail = (K22ScriptInstruction *)(uintptr_t)g_scr_state_76;
             tail->next != NULL;
             tail = tail->next) {
            g_scr_state_76 = (u32)(uintptr_t)tail->next;
        }
        tail->next = instr;
    }

    g_scr_state_88 = (u32)(uintptr_t)instr;
    instr->opcode = opcode;
    g_scr_state_76 = (u32)(uintptr_t)instr;

    g_scr_state_53 = 0U;
    g_scr_state_54 = 0U;
    g_scr_state_51 = 0U;
    g_scr_state_52 = 0U;
    g_scr_state_55 = 0U;
    g_scr_state_56 = 0U;
    g_scr_state_57 = 0U;
    g_scr_state_58 = 0U;
    g_scr_state_44 = 0U;
    g_scr_state_45 = 0U;
    g_scr_state_42 = 0U;
    g_scr_state_43 = 0U;
    g_scr_state_46 = 0U;
    g_scr_state_47 = 0U;
    g_scr_state_48 = 0U;
    g_scr_state_49 = 0U;

    return 0U;
}

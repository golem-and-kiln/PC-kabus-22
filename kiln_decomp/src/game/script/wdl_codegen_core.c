/* WDL script function/action compilation, statement tokenization, and branch target resolution. */

#include "script/wdl_codegen_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define k22_stricmp _stricmp
#else
#define k22_stricmp strcasecmp
#endif

typedef void (*K22BlockEndCallback)(void);

static K22ScriptInstruction *s_script_block_stack[K22_SCRIPT_BLOCK_STACK_CAP];
static K22ScriptInstruction **s_script_block_sp = s_script_block_stack;
static K22ScriptFunction s_dummy_script_func;
static char s_func_param_buf[K22_FUNC_MAX_NAMED_PARAMS][K22_FUNC_PARAM_NAME_BUF_LEN];

static const char *const s_func_param_macros[K22_FUNC_MAX_NAMED_PARAMS] = {
    "_arg1",
    "_arg2",
    "_arg3",
    "_arg4"
};

static void wdl_exec_play_sound(void)
{
    CAudioMgr_PlaySoundOrPlayLoop(NULL, 0, 0, 0, 0U);
}

static void wdl_exec_play_loop(void)
{
    CAudioMgr_PlaySoundOrPlayLoop(NULL, 0, 0, 0, 0U);
}

static void wdl_exec_stop_sound(void)
{
    CAudioMgr_StopSoundImpl(0);
}

static void wdl_exec_shell(void)
{
    Acknex_ExecImpl();
}

static void wdl_exec_script(void)
{
    Acknex_ParseWDLScriptBufferDeclarations(NULL, 0);
}

static const K22WdlKeywordDef s_wdl_primary_keywords[] = {
    { "SWITCH_VIDEO",  0x15U, NULL,                    0x10U, 0x10U, 0x000U, NULL, NULL, NULL, 0x10U },
    { "CREATE",        0x20U, NULL,                    0x05U, 0x10U, 0x200U, NULL, NULL, NULL, 0x06U },
    { "MORPH",         0x23U, NULL,                    0x05U, 0x01U, 0x200U, NULL, NULL, NULL, 0x00U },
    { "ROTATE",        0x25U, NULL,                    0x01U, 0x10U, 0x008U, NULL, NULL, NULL, 0x10U },
    { "REMOVE",        0U,    AcknexApi_Remove,        0x01U, 0x00U, 0x040U, NULL, NULL, NULL, 0x00U },
    { "MOVE",          0x22U, NULL,                    0x01U, 0x10U, 0x008U, NULL, NULL, NULL, 0x10U },
    { "EMIT",          0x26U, NULL,                    0x10U, 0x10U, 0x000U, NULL, NULL, NULL, 0x06U },
    { "SCAN",          0x27U, NULL,                    0x10U, 0x10U, 0x008U, NULL, NULL, NULL, 0x10U },
    { "SCAN_POS",      0x28U, NULL,                    0x10U, 0x10U, 0x008U, NULL, NULL, NULL, 0x10U },
    { "SONAR",         0U,    AcknexApi_Sonar,         0x01U, 0x10U, 0x040U, NULL, NULL, NULL, 0x00U },
    { "PLAY_SOUND",    0U,    wdl_exec_play_sound,     0x0AU, 0x10U, 0x040U, NULL, NULL, NULL, 0x00U },
    { "PLAY_LOOP",     0U,    wdl_exec_play_loop,      0x0AU, 0x10U, 0x040U, NULL, NULL, NULL, 0x00U },
    { "STOP_SOUND",    0U,    wdl_exec_stop_sound,     0x10U, 0x00U, 0x040U, NULL, NULL, NULL, 0x00U },
    { "PLAY_ENTSOUND", 0x0DU, NULL,                    0x01U, 0x0AU, 0x000U, NULL, NULL, NULL, 0x10U },
    { "TUNE_SOUND",    0x11U, NULL,                    0x10U, 0x10U, 0x000U, NULL, NULL, NULL, 0x10U },
    { "BREAKPOINT",    0x02U, NULL,                    0x00U, 0x00U, 0x000U, NULL, NULL, NULL, 0x00U },
    { "PROC_LATE",     0x38U, NULL,                    0x00U, 0x00U, 0x000U, NULL, NULL, NULL, 0x00U },
    { NULL,            0U,    NULL,                    0x00U, 0x00U, 0x000U, NULL, NULL, NULL, 0x00U }
};

static const K22WdlKeywordDef s_wdl_secondary_keywords[] = {
    { "EXEC",          0U,    wdl_exec_shell,          0x05U, 0x05U, 0x040U, NULL, NULL, NULL, 0x00U },
    { "EXECUTE",       0U,    wdl_exec_script,         0x05U, 0x00U, 0x040U, NULL, NULL, NULL, 0x00U },
    { "SHOOT",         0x29U, NULL,                    0x10U, 0x10U, 0x008U, NULL, NULL, NULL, 0x00U },
    { "TOUCH",         0x2BU, NULL,                    0x01U, 0x10U, 0x008U, NULL, NULL, NULL, 0x00U },
    { "SEND",          0x35U, NULL,                    0x10U, 0x00U, 0x008U, NULL, NULL, NULL, 0x00U },
    { NULL,            0U,    NULL,                    0x00U, 0x00U, 0x000U, NULL, NULL, NULL, 0x00U }
};

static void finish_script_function_block(void)
{
    K22ScriptFunction *cur_func;

    CScriptJit_ResetExpressionBuffer();
    cur_func = (K22ScriptFunction *)(uintptr_t)g_scr_state_74;
    if (cur_func == NULL) {
        return;
    }

    CScriptCompiler_ResolveScriptBranchTargets(cur_func);
    cur_func = (K22ScriptFunction *)(uintptr_t)g_scr_state_74;

    if (cur_func->first_instr == NULL && (cur_func->flags & K22_FUNC_FLAG_DLL) == 0U) {
        g_ren_state_53 = 1U;
        CScriptCompiler_ReportScriptError(
            "Syntax error -", "nonexistent/empty function", cur_func->name, NULL, "96"
        );
        cur_func = (K22ScriptFunction *)(uintptr_t)g_scr_state_74;
    }

    if (cur_func == &s_dummy_script_func) {
        K22ScriptInstruction *instr = cur_func->first_instr;
        while (instr != NULL) {
            K22ScriptInstruction *next_instr = instr->next;
            Acknex_StrForNumImpl(instr);
            instr = next_instr;
        }
        cur_func->first_instr = NULL;
        cur_func->entry_instr = NULL;
    }

    g_scr_state_74 = 0U;
}

static s32 find_enclosing_while_block(K22ScriptInstruction **out_while)
{
    K22ScriptInstruction **scan;

    if (s_script_block_sp == s_script_block_stack) {
        return 0;
    }

    scan = s_script_block_sp - 1;
    while (scan != s_script_block_stack) {
        if (*scan == NULL || (*scan)->opcode == K22_OP_WHILE) {
            break;
        }
        scan -= 1;
    }

    if (*scan != NULL && (*scan)->opcode == K22_OP_WHILE) {
        *out_while = *scan;
        return 1;
    }
    return 0;
}

static void record_punct_token(const char *literal, s32 mark_prev_type, s32 prev_type_val)
{
    const char **token_ptrs = (const char **)(void *)&g_scr_state_143;
    s32 *token_types = (s32 *)(void *)&g_scr_state_141;
    s32 token_idx = (s32)((const char **)(uintptr_t)g_scr_state_153 - token_ptrs);

    token_ptrs[token_idx] = literal;
    if (mark_prev_type != 0) {
        if (token_idx > 0) {
            token_types[token_idx - 1] = prev_type_val;
        } else {
            g_scr_state_140 = (u32)prev_type_val;
        }
    }
    token_types[token_idx] = WDL_TOK_COMMENT_OR_SKIP;
    if (token_idx < WDL_TOKEN_INDEX_LIMIT) {
        token_idx += 1;
        g_scr_state_153 = (u32)(uintptr_t)&token_ptrs[token_idx];
    }
    token_ptrs[token_idx] = NULL;
}

/* Allocates and registers a new label node for the current function scope. */
K22ScriptLabel *CScriptCompiler_DefineScriptLabel(const char *name, K22ScriptInstruction **target_slot)
{
    K22ScriptLabel *label;

    if (name == NULL || *name == '\0') {
        return NULL;
    }

    label = (K22ScriptLabel *)Acknex_AllocZeroMemory((u32)sizeof(K22ScriptLabel));
    label->next = g_script_label_list_head;
    g_script_label_list_head = label;

    label->is_numeric = (u8)CScriptCompiler_ValidateNumericString(name, 'I');
    if (target_slot != NULL && label->is_numeric == 0U) {
        CScriptCompiler_ReportScriptError("Wrong typ", name, NULL, "number as label", "131");
        return NULL;
    }

    if (strlen(name) > K22_LABEL_NAME_MAX_LEN) {
        CScriptCompiler_ReportScriptError("String length", name, NULL, NULL, "35");
        return NULL;
    }

    label->name = name;
    label->value = (s32)(intptr_t)target_slot;
    return label;
}

/* Looks up an existing label by name or defines it, binding target_slot on label definitions. */
K22ScriptLabel *CScriptCompiler_FindOrCreateScriptLabel(const char *name, K22ScriptInstruction **target_slot)
{
    K22ScriptLabel *label;

    if (name == NULL || *name == '\0') {
        return NULL;
    }

    for (label = g_script_label_list_head;
         label != NULL && k22_stricmp(label->name, name) != 0;
         label = label->next) {
    }

    if (target_slot == NULL) {
        if (label == NULL) {
            return CScriptCompiler_DefineScriptLabel(name, NULL);
        }
        return label;
    }

    if (label != NULL) {
        if (label->value != 0) {
            CScriptCompiler_ReportScriptError("Bad or missing parameter", name, NULL, NULL, "36");
            return NULL;
        }
        label->value = (s32)(intptr_t)target_slot;
        return label;
    }

    return CScriptCompiler_DefineScriptLabel(name, target_slot);
}

/* Patches IF/ELSE/BREAK/GOTO targets across a compiled function and verifies block balance. */
void CScriptCompiler_ResolveScriptBranchTargets(K22ScriptFunction *func)
{
    K22ScriptInstruction *instr;
    K22ScriptInstruction *target = NULL;

    for (instr = func->entry_instr; instr != NULL; instr = instr->next) {
        if ((instr->flags & K22_INSTR_FLAG_BRANCH) != 0U) {
            switch (instr->opcode) {
            case K22_OP_IF:
            case K22_OP_ELSE:
                if (instr->operand_a != 0U) {
                    const K22ScriptInstruction *anchor =
                        (const K22ScriptInstruction *)(uintptr_t)instr->operand_a;
                    instr->operand_a = (u32)(uintptr_t)anchor->next;
                }
                break;

            case K22_OP_BREAK:
                instr->opcode = K22_OP_GOTO;
                if (instr->operand_a != 0U) {
                    const K22ScriptInstruction *loop_head =
                        (const K22ScriptInstruction *)(uintptr_t)instr->operand_a;
                    instr->operand_a = loop_head->operand_a;
                }
                break;

            case K22_OP_GOTO: {
                const K22ScriptLabel *label = (const K22ScriptLabel *)(uintptr_t)instr->operand_a;
                if (label != NULL) {
                    if (label->is_numeric == 0U) {
                        s32 step_count = atol(label->name);
                        if (step_count == 0) {
                            target = instr->next;
                        } else if (step_count > 0) {
                            K22ScriptInstruction *walk = instr;
                            for (; walk->next != NULL && step_count > 0; walk = walk->next) {
                                step_count -= 1;
                            }
                            target = walk->next;
                        } else {
                            K22ScriptInstruction *cursor = func->entry_instr;
                            target = cursor;
                            for (; cursor != instr && cursor != NULL; cursor = cursor->next) {
                                if (step_count == 0) {
                                    K22ScriptInstruction *advanced = target->next;
                                    target = advanced;
                                } else {
                                    step_count += 1;
                                }
                            }
                        }
                    } else if (label->value == 0) {
                        CScriptCompiler_ReportScriptError(
                            "Bad or missing parameter",
                            func->name,
                            label->name,
                            "no target label defined",
                            "37"
                        );
                    } else {
                        K22ScriptInstruction **slot =
                            (K22ScriptInstruction **)(uintptr_t)label->value;
                        target = *slot;
                    }
                    instr->operand_a = (u32)(uintptr_t)target;
                }
                break;
            }

            default:
                break;
            }
        }
    }

    Acknex_PurgeLinkedListByNextOffset(&g_script_label_list_head, 0);
    g_scr_state_88 = 0U;

    if (s_script_block_sp != s_script_block_stack) {
        CScriptCompiler_ReportScriptError(
            "Bad or missing parameter", "IF / ELSE error", func->name, NULL, "127"
        );
    }
}

/* Pushes the current conditional/loop instruction onto the block stack after verifying '{'. */
u32 CScriptCompiler_BeginScriptBlock(void)
{
    if (s_script_block_sp >= &s_script_block_stack[K22_SCRIPT_BLOCK_STACK_LIMIT]) {
        return 0xFFFFFFFFU;
    }

    if ((u8)g_scr_state_89 != 1U) {
        CScriptCompiler_ReportScriptError("Syntax error -", "missing {", NULL, NULL, "126");
    }

    g_scr_state_89 = 0U;
    *s_script_block_sp = (K22ScriptInstruction *)(uintptr_t)g_scr_state_76;
    s_script_block_sp += 1;
    *s_script_block_sp = NULL;
    return 0U;
}

/* Pops the top IF or WHILE block on '}' and emits a loop-back GOTO for WHILE loops. */
u32 CScriptCompiler_EndScriptBlock(void)
{
    K22ScriptInstruction *open_instr;

    if (s_script_block_sp != NULL && s_script_block_sp > s_script_block_stack) {
        s_script_block_sp -= 1;
        open_instr = *s_script_block_sp;
        if (open_instr != NULL) {
            if (open_instr->opcode != K22_OP_WHILE) {
                open_instr->operand_a = g_scr_state_76;
                return 1U;
            }

            open_instr->opcode = K22_OP_IF;
            if (CScriptCompiler_EmitScriptInstruction(K22_OP_GOTO, 0) == 0U) {
                K22ScriptInstruction *loop_back =
                    (K22ScriptInstruction *)(uintptr_t)g_scr_state_76;
                loop_back->operand_a = (u32)(uintptr_t)(*s_script_block_sp);
                (*s_script_block_sp)->operand_a = (u32)(uintptr_t)loop_back;
                *s_script_block_sp = NULL;
                return 1U;
            }
            return 0xFFFFFFFEU;
        }
    }
    return 0U;
}

/* Allocates and registers a new script function descriptor if the symbol is not already bound. */
K22ScriptFunction *CScriptCompiler_DeclareScriptFunction(const char *name)
{
    s32 reg_status;
    K22SymbolEntry *sym;
    K22ScriptFunction *func;
    K22ScriptFunction *prev_head;

    if (name == NULL || *name == '\0' || k22_stricmp(name, "NULL") == 0) {
        return NULL;
    }

    reg_status = Acknex_RegisterSymbol(name, WDL_TYPE_FUNC, NULL, 0);
    if (reg_status == -2) {
        return NULL;
    }

    sym = (K22SymbolEntry *)(uintptr_t)g_ren_state_48;
    if (sym != NULL && sym->obj_ptr != NULL) {
        return (K22ScriptFunction *)sym->obj_ptr;
    }

    if (reg_status != 0) {
        return NULL;
    }

    func = (K22ScriptFunction *)Acknex_AllocZeroMemory((u32)sizeof(K22ScriptFunction));
    prev_head = (K22ScriptFunction *)(uintptr_t)g_ent_state_8;
    if (prev_head == NULL) {
        func->id = K22_FUNC_ID_BASE;
    } else {
        func->id = prev_head->id + 1U;
    }

    g_scr_state_59 = func->id;
    func->next = prev_head;
    g_ent_state_8 = (u32)(uintptr_t)func;

    if (sym != NULL) {
        sym->obj_ptr = func;
        func->name = sym->name;
    }
    return func;
}

/* Releases render queues, label table, and all compiled script function/instruction nodes. */
void CScriptCompiler_PurgeCompiledScriptFunctions(void)
{
    CRenderEngine_FreeRenderQueues();
    Acknex_PurgeLinkedListByNextOffset(&g_script_label_list_head, 0);
    g_scr_state_88 = 0U;

    while (g_ent_state_8 != 0U) {
        K22ScriptFunction *func = (K22ScriptFunction *)(uintptr_t)g_ent_state_8;
        K22ScriptInstruction *instr = func->first_instr;

        g_ent_state_8 = (u32)(uintptr_t)func->next;
        while (instr != NULL) {
            K22ScriptInstruction *next_instr = instr->next;
            Acknex_StrForNumImpl(instr);
            instr = next_instr;
        }
        Acknex_StrForNumImpl(func);
    }

    g_scr_state_74 = 0U;
}

/* Looks up a declared script function descriptor by name, returning NULL if unresolved. */
K22ScriptFunction *CScriptCompiler_FindScriptFunctionByName(const char *name)
{
    const K22SymbolEntry *sym;

    if (name == NULL || *name == '\0' || k22_stricmp(name, "NULL") == 0) {
        return NULL;
    }

    if (Acknex_RegisterSymbol(name, WDL_TYPE_FUNC, NULL, 0) == -2) {
        return NULL;
    }

    sym = (const K22SymbolEntry *)(uintptr_t)g_ren_state_48;
    if (sym == NULL) {
        return NULL;
    }
    return (K22ScriptFunction *)sym->obj_ptr;
}

/* Emits an instruction taking an inline string/filename literal or string symbol operand. */
s32 CScriptCompiler_EmitFilenameOperandInstruction(u32 opcode, s32 token_type, s32 flag)
{
    (void)flag;

    if (token_type == 1 || token_type == 2) {
        const char *filename;
        K22ScriptFilenameInstr *fn_instr;

        if (CScriptCompiler_EmitScriptInstruction(opcode, K22_FILENAME_INSTR_EXTRA_BYTES) != 0U) {
            return -2;
        }

        filename = (const char *)(uintptr_t)g_ren_state_56;
        if (strlen(filename) > K22_FILENAME_MAX_LEN) {
            CScriptCompiler_ReportScriptError("Filename length", filename, NULL, NULL, "90");
            return -1;
        }

        fn_instr = (K22ScriptFilenameInstr *)(uintptr_t)g_scr_state_76;
        fn_instr->str.chars = fn_instr->filename_buf;
        strcpy(fn_instr->filename_buf, filename);
        fn_instr->header.operand_c = (u32)(uintptr_t)&fn_instr->header.inline_str_ptr;
        fn_instr->header.inline_str_ptr = &fn_instr->str;
        return 1;
    }

    if (CScriptCompiler_EmitScriptInstruction(opcode, 0) != 0U) {
        return -2;
    }
    if (CScriptCompiler_ParseInstructionFirstOperand(WDL_TYPE_STRING) == 0) {
        return 1;
    }
    return -1;
}

/* Compiles a table-driven WDL keyword statement and parses up to three typed operands. */
s32 CScriptCompiler_CompileWDLKeywordStatement(const K22WdlKeywordDef *keyword_def)
{
    u32 opcode;
    u32 op_mask;
    u32 kw_flags;
    u32 combined_flags;
    u32 is_engine_call;
    s32 emit_res;

    opcode = keyword_def->opcode;
    op_mask = (keyword_def->op1_type != 0U) ? WDL_KW_DESC_OP1 : 0U;
    if (keyword_def->op2_type != 0U) {
        op_mask |= WDL_KW_DESC_OP2;
    }
    if (keyword_def->op3_type != 0U) {
        op_mask |= WDL_KW_DESC_OP3;
    }

    kw_flags = keyword_def->flags;
    if ((kw_flags & WDL_KW_DESC_ENGINE_CALL) != 0U) {
        switch ((kw_flags & WDL_KW_DESC_ALT_MASK) | op_mask) {
        case 0U:
            opcode = K22_OP_CALL_0_ARGS;
            break;
        case 1U:
            opcode = K22_OP_CALL_1_ARG;
            break;
        case 3U:
            opcode = K22_OP_CALL_2_ARGS;
            break;
        case 9U:
            opcode = K22_OP_CALL_ALT_1_ARG;
            break;
        case 11U:
            opcode = K22_OP_CALL_ALT_2_ARGS;
            break;
        default:
            opcode = 0U;
            break;
        }
    }

    combined_flags = kw_flags | op_mask;
    if ((kw_flags & WDL_KW_DESC_DEPRECATED) != 0U) {
        CScriptCompiler_ReportScriptCompilerDiagnostic(
            "Old version keyword", keyword_def->name, NULL, NULL, "94", "Warning"
        );
    }

    if ((combined_flags & WDL_KW_DESC_FILENAME_OPT) != 0U &&
        (combined_flags & WDL_KW_DESC_OP1) != 0U) {
        if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }
        emit_res = CScriptCompiler_EmitFilenameOperandInstruction(
            opcode, (s32)g_scr_state_155, 0
        );
        if (emit_res < 0) {
            return emit_res;
        }
    } else if ((kw_flags & WDL_KW_DESC_FILENAME_REQ) != 0U &&
               (combined_flags & WDL_KW_DESC_OP1) != 0U) {
        if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }
        emit_res = CScriptCompiler_EmitFilenameOperandInstruction(
            opcode, (s32)g_scr_state_155, 1
        );
        if (emit_res < 0) {
            return emit_res;
        }
    } else if (CScriptCompiler_EmitScriptInstruction(opcode, 0) != 0U) {
        return -2;
    }

    is_engine_call = kw_flags & WDL_KW_DESC_ENGINE_CALL;
    if (is_engine_call != 0U) {
        ((K22ScriptInstruction *)(uintptr_t)g_scr_state_76)->operand_b =
            (u32)(uintptr_t)keyword_def->engine_fn;
    }

    if ((combined_flags & WDL_KW_DESC_OP1) != 0U &&
        (kw_flags & WDL_KW_DESC_FILENAME_ANY) == 0U) {
        if ((kw_flags & WDL_KW_DESC_NO_FIRST_FETCH) == 0U) {
            if (keyword_def->default_op1 != NULL && is_engine_call != 0U) {
                g_ren_state_56 = (u32)(uintptr_t)keyword_def->default_op1;
            } else if (CScriptCompiler_ExpectParameterToken() != 0U) {
                return -1;
            }
        }

        if (CScriptCompiler_ParseInstructionFirstOperand(keyword_def->op1_type) != 0) {
            return 1;
        }

        if ((kw_flags & WDL_KW_DESC_CHECK_READONLY) != 0U) {
            if ((g_scr_state_58 & WDL_OP_FLAG_CONST) != 0U) {
                CScriptCompiler_ReportScriptError(
                    "Read only", (const char *)(uintptr_t)g_ren_state_56, NULL, NULL, "83"
                );
                return -1;
            }
            if ((g_scr_state_58 & WDL_OP_FLAG_READONLY) != 0U) {
                CScriptCompiler_ReportScriptCompilerDiagnostic(
                    "Read only",
                    (const char *)(uintptr_t)g_ren_state_56,
                    NULL,
                    NULL,
                    "84",
                    "Warning"
                );
            }
        }
    }

    if ((combined_flags & WDL_KW_DESC_OP2) != 0U) {
        if (keyword_def->default_op2 != NULL && is_engine_call != 0U) {
            g_ren_state_56 = (u32)(uintptr_t)keyword_def->default_op2;
        } else if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }
        if (CScriptCompiler_ParseInstructionSecondOperand(keyword_def->op2_type) != 0) {
            return -1;
        }
    }

    if ((combined_flags & WDL_KW_DESC_OP3) == 0U) {
        if ((kw_flags & WDL_KW_DESC_FILENAME_ANY) != 0U) {
            ((K22ScriptInstruction *)(uintptr_t)g_scr_state_76)->operand_b =
                (u32)(uintptr_t)keyword_def->default_op1;
        }
    } else {
        if (keyword_def->default_op3 != NULL && is_engine_call != 0U) {
            g_ren_state_56 = (u32)(uintptr_t)keyword_def->default_op3;
        } else if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }
        if (CScriptCompiler_ParseInstructionThirdOperand(
                keyword_def->op3_type, (const char *)(uintptr_t)g_ren_state_56) != 0) {
            return -1;
        }
    }

    return 1;
}

/* Compiles a single tokenized statement inside an active WDL function or action body. */
s32 CScriptCompiler_CompileWDLFunctionBodyStatement(void)
{
    K22ScriptFunction *cur_func;
    const char *keyword;
    s32 idx;

    if (g_scr_state_74 == 0U) {
        return -1;
    }

    cur_func = (K22ScriptFunction *)(uintptr_t)g_scr_state_74;
    keyword = (const char *)(uintptr_t)g_scr_state_151;

    if (k22_stricmp(keyword, "VAR") == 0) {
        char local_name[16];
        s32 local_idx;
        K22ScriptInstruction *instr;

        if (CScriptCompiler_ParseRequiredParameter(1) == NULL) {
            return -1;
        }

        local_idx = cur_func->local_var_count;
        cur_func->local_var_count = local_idx + 1;
        sprintf(local_name, "_loc%d", local_idx);
        CScriptCompiler_DefineMacro(
            (const char *)(uintptr_t)g_ren_state_56, local_name, WDL_TOK_MACRO_LOCAL
        );

        if (cur_func->local_var_count >= K22_LOCAL_VAR_MAX_COUNT) {
            CScriptCompiler_ReportScriptError(
                "Syntax error -", "too many local variables", NULL, NULL, "126"
            );
        }

        if (CScriptCompiler_EmitScriptInstruction(K22_OP_LOCAL_VAR, 0) != 0U) {
            return -2;
        }

        g_ren_state_56 = (u32)(uintptr_t)local_name;
        if (CScriptCompiler_ParseInstructionFirstOperand(WDL_TYPE_VAR) != 0) {
            return -1;
        }

        instr = (K22ScriptInstruction *)(uintptr_t)g_scr_state_76;
        instr->operand_e = 0U;
        instr->operand_a = 0U;
        instr->operand_b = 0U;

        CScriptCompiler_ParseFixedPointNumber(2);
        if (g_ren_state_56 != 0U) {
            if (g_scr_state_155 == (u32)WDL_TOK_ARRAY_LBRACK) {
                if ((s32)g_scr_state_150 > K22_LOCAL_ARRAY_MAX_INIT) {
                    CScriptCompiler_ReportScriptError(
                        "Syntax error -", "max local array[3] allowed", NULL, NULL, "126"
                    );
                }
                CScriptCompiler_ParseFixedPointNumber(2);
                if (g_ren_state_56 != 0U) {
                    instr->operand_e = g_scr_state_150;
                    CScriptCompiler_ParseFixedPointNumber(2);
                    if (g_ren_state_56 != 0U) {
                        instr->operand_a = g_scr_state_150;
                        CScriptCompiler_ParseFixedPointNumber(2);
                        if (g_ren_state_56 != 0U) {
                            instr->operand_b = g_scr_state_150;
                        }
                    }
                }
            } else {
                instr->operand_e = g_scr_state_150;
            }
        }
        return 1;
    }

    if (keyword != NULL && g_scr_state_155 == K22_TOK_LABEL_COLON && g_scr_state_88 != 0U) {
        CScriptCompiler_FindOrCreateScriptLabel(
            keyword, (K22ScriptInstruction **)(uintptr_t)g_scr_state_88
        );
        return 1;
    }

    if (k22_stricmp(keyword, "IF") == 0 || k22_stricmp(keyword, "WHILE") == 0) {
        s32 jit_bytes;
        u32 branch_op;
        K22ScriptBytecodeInstr *bc_instr;

        g_scr_state_13 = 1U;
        g_scr_state_96 = 1U;
        CScriptCompiler_ConcatenateStringTokens();
        jit_bytes = CScriptJit_JitCompileExpression((const char *)(void *)&g_ack_runtime);
        if (jit_bytes < 1) {
            return -1;
        }

        if (k22_stricmp(keyword, "IF") == 0) {
            g_scr_state_40 += 1U;
            branch_op = K22_OP_IF;
        } else {
            branch_op = K22_OP_WHILE;
        }

        if (CScriptCompiler_EmitScriptInstruction(branch_op, jit_bytes) != 0U) {
            return -2;
        }

        CScriptCompiler_BeginScriptBlock();
        bc_instr = (K22ScriptBytecodeInstr *)(uintptr_t)g_scr_state_76;
        bc_instr->header.operand_b = (u32)(uintptr_t)bc_instr->bytecode;
        CScriptJit_CopyCompiledBytecode(bc_instr->bytecode);
        bc_instr->header.flags |= K22_INSTR_FLAG_BRANCH;
        return 1;
    }

    if (k22_stricmp(keyword, "BREAKPOINT_ON") == 0) {
        s32 jit_bytes;
        K22ScriptBytecodeInstr *bc_instr;

        g_scr_state_13 = 1U;
        g_scr_state_96 = 1U;
        CScriptCompiler_ConcatenateStringTokens();
        jit_bytes = CScriptJit_JitCompileExpression((const char *)(void *)&g_ack_runtime);
        if (jit_bytes < 1 || jit_bytes > K22_BREAKPOINT_EXPR_MAX_BYTES) {
            return -1;
        }

        if (CScriptCompiler_EmitScriptInstruction(K22_OP_BREAKPOINT_ON, jit_bytes) != 0U) {
            return -2;
        }

        bc_instr = (K22ScriptBytecodeInstr *)(uintptr_t)g_scr_state_76;
        bc_instr->header.operand_a = (u32)jit_bytes;
        bc_instr->header.operand_b = (u32)(uintptr_t)bc_instr->bytecode;
        CScriptJit_CopyCompiledBytecode(bc_instr->bytecode);
        return 1;
    }

    if (k22_stricmp(keyword, "LOAD_LEVEL") == 0) {
        s32 emit_res;

        if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }
        emit_res = CScriptCompiler_EmitFilenameOperandInstruction(
            K22_OP_LOAD_LEVEL, (s32)g_scr_state_155, 0
        );
        if (emit_res < 0) {
            return emit_res;
        }
        ((K22ScriptInstruction *)(uintptr_t)g_scr_state_76)->operand_b = 8U;
        return 1;
    }

    if (k22_stricmp(keyword, "FREEZE_MAP") == 0) {
        K22ScriptInstruction *instr;

        if (CScriptCompiler_EmitScriptInstruction(K22_OP_FREEZE_MAP, 0) != 0U) {
            return -2;
        }
        if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }

        instr = (K22ScriptInstruction *)(uintptr_t)g_scr_state_76;
        instr->operand_a = (u32)(uintptr_t)CAssetLoader_CreateBmapFromResource(
            (const char *)(uintptr_t)g_ren_state_56
        );
        if (instr->operand_a == 0U) {
            return -1;
        }

        if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }
        if (CScriptCompiler_ParseInstructionFirstOperand(WDL_TYPE_VAR) != 0) {
            return -1;
        }
        if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }
        return (CScriptCompiler_ParseInstructionSecondOperand(WDL_TYPE_VAR) == 0) ? 1 : -1;
    }

    if (k22_stricmp(keyword, "GOTO") == 0) {
        K22ScriptInstruction *instr;

        if (CScriptCompiler_ExpectParameterToken() != 0U) {
            return -1;
        }
        if (CScriptCompiler_EmitScriptInstruction(K22_OP_GOTO, 0) != 0U) {
            return -2;
        }

        instr = (K22ScriptInstruction *)(uintptr_t)g_scr_state_76;
        instr->operand_a = (u32)(uintptr_t)CScriptCompiler_FindOrCreateScriptLabel(
            (const char *)(uintptr_t)g_ren_state_56, NULL
        );
        instr->flags |= K22_INSTR_FLAG_BRANCH;
        return 1;
    }

    for (idx = 0; s_wdl_primary_keywords[idx].name != NULL; idx += 1) {
        if (k22_stricmp(keyword, s_wdl_primary_keywords[idx].name) == 0) {
            s32 kw_res = CScriptCompiler_CompileWDLKeywordStatement(&s_wdl_primary_keywords[idx]);
            if (kw_res != 0) {
                return kw_res;
            }
            break;
        }
    }

    if (g_scr_state_13 != 0U) {
        s32 expr_bytes;
        K22ScriptBytecodeInstr *bc_instr;

        g_scr_state_96 = 0U;
        g_scr_state_153 = (u32)(uintptr_t)&g_scr_state_143;
        CScriptCompiler_ConcatenateStringTokens();
        expr_bytes = CScriptCompiler_ParseAndCompileExpression((const char *)(void *)&g_ack_runtime);
        if (expr_bytes < 1) {
            return -1;
        }
        if (CScriptCompiler_EmitScriptInstruction(K22_OP_EXPR_EVAL, expr_bytes) != 0U) {
            return -2;
        }

        bc_instr = (K22ScriptBytecodeInstr *)(uintptr_t)g_scr_state_76;
        bc_instr->header.operand_b = (u32)(uintptr_t)bc_instr->bytecode;
        CScriptJit_CopyCompiledBytecode(bc_instr->bytecode);

        if (g_scr_state_96 == 0U) {
            return 1;
        }

        g_ren_state_56 = (u32)(uintptr_t)&g_scr_state_94;
        if (CScriptCompiler_ParseInstructionFirstOperand(0U) < 0) {
            return -1;
        }

        if ((g_scr_state_58 & (WDL_OP_FLAG_CONST | WDL_OP_FLAG_SYMBOL)) != 0U) {
            CScriptCompiler_ReportScriptError(
                "Read only", (const char *)(uintptr_t)g_ren_state_56, NULL, NULL, "73"
            );
            return -1;
        }
        if ((g_scr_state_58 & WDL_OP_FLAG_READONLY) != 0U) {
            CScriptCompiler_ReportScriptCompilerDiagnostic(
                "Read only",
                (const char *)(uintptr_t)g_ren_state_56,
                NULL,
                NULL,
                "74",
                "Warning"
            );
        }
        return 1;
    }

    if (k22_stricmp(keyword, "ELSE") == 0) {
        if (CScriptCompiler_EmitScriptInstruction(K22_OP_ELSE, 0) != 0U) {
            return -2;
        }
        if (g_scr_state_40 == 0U || s_script_block_sp == NULL || *s_script_block_sp == NULL) {
            CScriptCompiler_ReportScriptError("Syntax error -", "missing IF", NULL, NULL, "0");
            return 1;
        }

        (*s_script_block_sp)->operand_a = g_scr_state_76;
        *s_script_block_sp = NULL;
        CScriptCompiler_BeginScriptBlock();
        ((K22ScriptInstruction *)(uintptr_t)g_scr_state_76)->flags |= K22_INSTR_FLAG_BRANCH;
        g_scr_state_40 -= 1U;
        return 1;
    }

    if (k22_stricmp(keyword, "CONTINUE") == 0) {
        K22ScriptInstruction *while_instr = NULL;

        if (CScriptCompiler_EmitScriptInstruction(K22_OP_GOTO, 0) != 0U) {
            return -2;
        }
        if (find_enclosing_while_block(&while_instr) != 0) {
            ((K22ScriptInstruction *)(uintptr_t)g_scr_state_76)->operand_a =
                (u32)(uintptr_t)while_instr;
            return 1;
        }
        CScriptCompiler_ReportScriptError(
            "Parameter unknown", cur_func->name, "missing WHILE", NULL, "0"
        );
        return -1;
    }

    if (k22_stricmp(keyword, "BREAK") == 0) {
        K22ScriptInstruction *while_instr = NULL;

        if (CScriptCompiler_EmitScriptInstruction(K22_OP_BREAK, 0) != 0U) {
            return -2;
        }
        if (find_enclosing_while_block(&while_instr) != 0) {
            K22ScriptInstruction *instr = (K22ScriptInstruction *)(uintptr_t)g_scr_state_76;
            instr->operand_a = (u32)(uintptr_t)while_instr;
            instr->flags |= K22_INSTR_FLAG_BRANCH;
            return 1;
        }
        CScriptCompiler_ReportScriptError(
            "Parameter unknown", cur_func->name, "missing WHILE", NULL, "0"
        );
        return -1;
    }

    for (idx = 0; s_wdl_secondary_keywords[idx].name != NULL; idx += 1) {
        if (k22_stricmp(keyword, s_wdl_secondary_keywords[idx].name) == 0) {
            s32 kw_res = CScriptCompiler_CompileWDLKeywordStatement(&s_wdl_secondary_keywords[idx]);
            if (kw_res != 0) {
                return kw_res;
            }
            break;
        }
    }

    if (k22_stricmp(keyword, "EXIT") == 0) {
        if (CScriptCompiler_EmitScriptInstruction(K22_OP_EXIT, 0) != 0U) {
            return -2;
        }
        g_ren_state_55 = 0U;
        CScriptCompiler_ExpectParameterToken();

        if (g_scr_state_154 != 0U) {
            AcknexTypesSTRING *str_obj = CScriptCompiler_CreateOrRegisterStringSymbol(
                (const char *)(uintptr_t)g_scr_state_154, " ", 0, 0U
            );
            if (str_obj == NULL) {
                return -1;
            }
            ((K22ScriptInstruction *)(uintptr_t)g_scr_state_76)->operand_a =
                (u32)(uintptr_t)str_obj->chars;
            return 1;
        }

        if (g_ren_state_56 != 0U) {
            AcknexTypesSTRING *str_obj = CScriptCompiler_ParseStringLiteralOrReference();
            if (str_obj != NULL) {
                ((K22ScriptInstruction *)(uintptr_t)g_scr_state_76)->operand_a =
                    (u32)(uintptr_t)str_obj->chars;
            }
        }
        return 1;
    }

    CScriptCompiler_ReportScriptError("Keyword unknown", keyword, cur_func->name, NULL, "95");
    return 1;
}

/* Enters function/action compilation mode, binds callbacks, and allocates or resets the function. */
u32 CScriptCompiler_BeginScriptFunctionDefinition(s32 is_starter)
{
    K22ScriptFunction *func;

    g_script_parser_warn_cb = (void *)(uintptr_t)K22_PARSER_STATE_FUNCTION;
    if (g_script_label_list_head != NULL) {
        Acknex_PurgeLinkedListByNextOffset(&g_script_label_list_head, 0);
        g_scr_state_88 = 0U;
    }

    g_scr_state_40 = 0U;
    s_script_block_sp = s_script_block_stack;
    g_script_parser_err_cb = (void *)(uintptr_t)CScriptCompiler_CompileWDLFunctionBodyStatement;
    g_script_parser_diag_cb = (void *)(uintptr_t)finish_script_function_block;
    g_scr_state_13 = 0U;

    CScriptCompiler_ExpectParameterToken();
    func = CScriptCompiler_DeclareScriptFunction((const char *)(uintptr_t)g_ren_state_56);
    g_scr_state_74 = (u32)(uintptr_t)func;

    if (func == NULL || (g_ren_state_57 & K22_COMPILER_FLAG_SKIP_BODY) != 0U) {
        g_scr_state_74 = (u32)(uintptr_t)&s_dummy_script_func;
        return 0U;
    }

    g_scr_state_175 = (u32)(uintptr_t)func;
    if (is_starter != 0) {
        func->flags |= K22_FUNC_FLAG_STARTER;
    }

    if (k22_stricmp((const char *)(uintptr_t)g_ren_state_56, "MAIN") == 0) {
        g_scr_state_75 = (u32)(uintptr_t)func;
    }

    func->local_var_count = 0;
    if (func->first_instr != NULL) {
        Acknex_FreeLinkedListNodes(func->first_instr);
        func->first_instr = NULL;
        func->entry_instr = NULL;
    }

    g_scr_state_88 = (u32)(uintptr_t)&func->first_instr;
    g_scr_state_76 = (u32)(uintptr_t)func->first_instr;
    return 1U;
}

/* Parses FUNCTION, ACTION, or STARTER headers and registers _arg1.._arg4 parameter macros. */
s32 CScriptCompiler_CompileWDLFunctionOrActionHeader(s32 has_default_name)
{
    const char *keyword = (const char *)(uintptr_t)g_scr_state_151;
    const char *param_tok;
    u32 param_mask;
    s32 param_idx;
    K22ScriptFunction *func;

    if (has_default_name == 0 && k22_stricmp(keyword, "FUNCTION") != 0) {
        if (k22_stricmp(keyword, "ACTION") == 0) {
            return (CScriptCompiler_BeginScriptFunctionDefinition(0) != 0U) ? 1 : -2;
        }
        if (k22_stricmp(keyword, "STARTER") == 0) {
            return (CScriptCompiler_BeginScriptFunctionDefinition(1) != 0U) ? 1 : -2;
        }
        return 0;
    }

    if (CScriptCompiler_BeginScriptFunctionDefinition(0) == 0U) {
        return -2;
    }

    param_mask = 0U;
    param_idx = 0;
    param_tok = CScriptCompiler_ParseRequiredParameter(0);

    while (param_tok != NULL) {
        u32 shift = (u32)(param_idx * 2) & K22_SHIFT_BITS_MASK;
        if (*param_tok == '&') {
            param_mask |= (2U << shift);
            param_tok += 1;
        } else {
            param_mask |= (1U << shift);
        }

        if (has_default_name == 0) {
            if (param_idx < 0 || param_idx >= K22_FUNC_MAX_NAMED_PARAMS) {
                return -1;
            }
            strncpy(s_func_param_buf[param_idx], param_tok, K22_FUNC_PARAM_NAME_BUF_LEN - 1);
            s_func_param_buf[param_idx][K22_FUNC_PARAM_NAME_BUF_LEN - 1] = '\0';
            CScriptCompiler_DefineMacro(
                s_func_param_buf[param_idx], s_func_param_macros[param_idx], WDL_TOK_MACRO_LOCAL
            );
        }

        param_idx += 1;
        param_tok = CScriptCompiler_ParseRequiredParameter(0);
    }

    func = (K22ScriptFunction *)(uintptr_t)g_scr_state_74;
    func->param_types_mask = param_mask;
    func->param_count = param_idx;
    return 1;
}

/* Top-level WDL declaration parser hook for FUNCTION, ACTION, and STARTER definitions. */
s32 CScriptCompiler_ParseDefaultExpressionArgument(void)
{
    return CScriptCompiler_CompileWDLFunctionOrActionHeader(0);
}

/* Registers a built-in self-expanding preprocessor macro flag. */
void CScriptCompiler_EmitParserWarning(const char *macro_name)
{
    CScriptCompiler_DefineMacro(macro_name, macro_name, 3);
}

/* Lexes the next semicolon- or brace-delimited WDL statement into the token table. */
u32 CScriptCompiler_TokenizeNextWDLStatement(void)
{
    const char **token_ptrs = (const char **)(void *)&g_scr_state_143;
    s32 *token_types = (s32 *)(void *)&g_scr_state_141;
    s32 statement_done = 0;

    g_scr_state_149 += 1U;
    g_scr_state_156 = 0U;
    g_scr_state_153 = (u32)(uintptr_t)token_ptrs;
    g_scr_state_141 = 0U;
    g_scr_state_143 = 0U;
    *(char *)(void *)&g_ack_runtime = '\0';
    g_scr_state_131 = 0U;
    g_ren_state_53 = 0U;
    g_scr_state_158 = 0U;
    g_scr_state_154 = 0U;
    g_scr_state_13 = 0U;
    g_scr_state_144 = g_scr_state_157;

    while (1) {
        const char *ch_ptr = CScriptCompiler_AdvanceWDLLexerCharAndLineCount();
        u8 ch_byte = (u8)*ch_ptr;

        switch (ch_byte) {
        case 0U:
            if (g_scr_state_157 == g_scr_state_147) {
                s32 tok_count = (s32)((const char **)(uintptr_t)g_scr_state_153 - token_ptrs);
                g_scr_state_149 += 1U;
                g_scr_state_153 = (u32)(uintptr_t)token_ptrs;
                g_ren_state_53 = 0U;
                if (g_scr_state_158 != 0U) {
                    *(char *)(uintptr_t)g_scr_state_158 = '\0';
                }
                g_scr_state_156 = (u32)tok_count;
                return 0xFFFFFFFFU;
            }
            break;

        case '"': {
            s32 token_idx = (s32)((const char **)(uintptr_t)g_scr_state_153 - token_ptrs);
            char *cur_src = (char *)(uintptr_t)g_scr_state_157;
            char *str_start = cur_src + 1;

            g_scr_state_157 = (u32)(uintptr_t)str_start;
            token_ptrs[token_idx] = str_start;
            token_types[token_idx] = WDL_TOK_QUOTED_STRING;
            if (token_idx < WDL_TOKEN_INDEX_LIMIT) {
                token_idx += 1;
                g_scr_state_153 = (u32)(uintptr_t)&token_ptrs[token_idx];
            }
            token_ptrs[token_idx] = NULL;
            CScriptCompiler_ParseQuotedString();
            g_scr_state_154 = (u32)(uintptr_t)((const char **)(uintptr_t)g_scr_state_153)[-1];
            break;
        }

        case '#':
            if (*(const s32 *)g_ack_compatibility < K22_COMPAT_COMMENT_HASH_LIMIT) {
                char *cur_src = (char *)(uintptr_t)g_scr_state_157;
                char *text_cursor = cur_src + 1;
                while (*text_cursor != '\0' && *text_cursor != '\n') {
                    text_cursor += 1;
                }
                g_scr_state_157 = (u32)(uintptr_t)text_cursor;
                g_scr_state_148 += 1U;
                g_scr_state_144 = g_scr_state_157;
            }
            break;

        case '(':
            g_scr_state_13 = 1U;
            record_punct_token("(", 0, 0);
            break;

        case ')':
            record_punct_token(")", 0, 0);
            break;

        case ',':
            if (g_scr_state_13 != 0U) {
                record_punct_token(",", 0, 0);
            }
            break;

        case '/': {
            char *cur_src = (char *)(uintptr_t)g_scr_state_157;
            char *text_cursor = cur_src + 1;
            if (*text_cursor == '/') {
                g_scr_state_157 = (u32)(uintptr_t)text_cursor;
                while (*text_cursor != '\0' && *text_cursor != '\n') {
                    text_cursor += 1;
                }
                g_scr_state_157 = (u32)(uintptr_t)text_cursor;
                g_scr_state_148 += 1U;
                g_scr_state_144 = g_scr_state_157;
            } else if (*text_cursor == '*') {
                g_scr_state_157 = (u32)(uintptr_t)text_cursor;
                while (*text_cursor != '\0') {
                    if (*text_cursor == '*' && text_cursor[1] == '/') {
                        if (*text_cursor != '\0') {
                            text_cursor += 1;
                            g_scr_state_157 = (u32)(uintptr_t)text_cursor;
                        }
                        break;
                    }
                    if (*text_cursor == '\n') {
                        g_scr_state_148 += 1U;
                    }
                    text_cursor += 1;
                    g_scr_state_157 = (u32)(uintptr_t)text_cursor;
                    g_scr_state_144 = g_scr_state_157;
                }
            } else {
                s32 token_idx = (s32)((const char **)(uintptr_t)g_scr_state_153 - token_ptrs);
                ((char *)(uintptr_t)g_scr_state_158)[-1] = '/';
                token_ptrs[token_idx] = "/";
                token_types[token_idx] = 0;
                if (token_idx < WDL_TOKEN_INDEX_LIMIT) {
                    token_idx += 1;
                    g_scr_state_153 = (u32)(uintptr_t)&token_ptrs[token_idx];
                }
                token_ptrs[token_idx] = NULL;
            }
            break;
        }

        case ':': {
            s32 token_idx = (s32)((const char **)(uintptr_t)g_scr_state_153 - token_ptrs);
            if ((u32)(uintptr_t)g_script_parser_warn_cb == K22_PARSER_STATE_FUNCTION &&
                token_idx == 1) {
                g_scr_state_141 = K22_TOK_LABEL_COLON;
                statement_done = 1;
            } else {
                *(char *)(uintptr_t)g_scr_state_157 = ':';
                g_scr_state_157 += 1U;
            }
            break;
        }

        case ';':
            statement_done = 1;
            break;

        case '<':
            record_punct_token("<", 0, 0);
            break;

        case '=':
            g_scr_state_13 = 1U;
            record_punct_token("=", 0, 0);
            break;

        case '>':
            record_punct_token(">", 1, K22_TOK_OP_ASSIGN_MEMBER);
            break;

        case '[':
            record_punct_token("[", 0, 0);
            break;

        case ']':
            record_punct_token("]", 1, WDL_TOK_ARRAY_LBRACK);
            break;

        case '{':
            statement_done = 1;
            if (*g_script_ifdef_skip_tag == '\0') {
                u32 parser_state = (u32)(uintptr_t)g_script_parser_warn_cb;
                if (parser_state == K22_PARSER_STATE_FUNCTION) {
                    g_scr_state_89 = 1U;
                } else {
                    if (parser_state != K22_PARSER_STATE_TOP) {
                        CScriptCompiler_ReportScriptError("Script error", NULL, NULL, NULL, "6");
                        g_script_parser_err_cb = NULL;
                        g_script_parser_diag_cb = NULL;
                    }
                    g_script_parser_warn_cb = (void *)(uintptr_t)K22_PARSER_STATE_BLOCK;
                }
            }
            break;

        case '}':
            *(char *)(uintptr_t)g_scr_state_158 = '\0';
            statement_done = 1;
            if (g_scr_state_143 != 0U) {
                CScriptCompiler_ReportScriptError("Script error", NULL, NULL, "last line", "6");
            }
            if (*g_script_ifdef_skip_tag == '\0') {
                if ((u32)(uintptr_t)g_script_parser_warn_cb == K22_PARSER_STATE_FUNCTION) {
                    if (CScriptCompiler_EndScriptBlock() == 1U) {
                        break;
                    }
                    CScriptCompiler_PurgeLocalMacros();
                }
                if (g_script_parser_diag_cb != NULL) {
                    ((K22BlockEndCallback)(uintptr_t)g_script_parser_diag_cb)();
                }
                g_script_parser_warn_cb = (void *)(uintptr_t)K22_PARSER_STATE_TOP;
                g_script_parser_err_cb = NULL;
                g_script_parser_diag_cb = NULL;
            }
            break;

        default:
            break;
        }

        g_scr_state_157 += 1U;
        if (statement_done != 0) {
            s32 tok_count = (s32)((const char **)(uintptr_t)g_scr_state_153 - token_ptrs);
            g_scr_state_156 = (u32)tok_count;
            g_ren_state_53 = 0U;
            g_scr_state_153 = (u32)(uintptr_t)token_ptrs;
            *(char *)(uintptr_t)g_scr_state_158 = '\0';
            return 0U;
        }
    }
}

/* Consumes the macro name token of an #ifdef/#ifndef/#undef preprocessor directive. */
void CScriptCompiler_SkipPreprocessorConditionalBlock(void)
{
    g_scr_state_159 = 1U;
    CScriptCompiler_ExpectParameterToken();
    g_scr_state_159 = 0U;
}

/* Skips remaining tokens in the current statement when block-skip mode is active. */
u32 CScriptCompiler_SkipRemainingStatementParameters(void)
{
    if ((g_ren_state_57 & WDL_FLAG_WINDOW_ACTIVE) == 0U) {
        return 0U;
    }

    while (CScriptCompiler_GetNextScriptToken() != NULL) {
    }
    return 1U;
}

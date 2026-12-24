/* WDL script parameter parsing, operand validation, instruction operand binding, and STRING statements. */

#include "script/wdl_parser_ops.h"

#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp _stricmp
#else
#include <strings.h>
#define k22_stricmp strcasecmp
#endif

/* Parses a WDL parameter operand (plus optional array index) into out_param. */
u32 CScriptCompiler_ParseScriptParameter(K22ScriptParam *out_param)
{
    K22WdlOperandDesc desc;
    s32 strict_mode;

    out_param->member_offset = 0;
    out_param->inline_or_extra = 0U;
    out_param->target_ptr = NULL;
    out_param->flags = 0U;

    desc.obj_ptr = NULL;
    desc.member_ptr = &out_param->inline_or_extra;
    desc.obj_type = 0;
    desc.resolved_type = WDL_TYPE_VAR;
    desc.const_value = 0;
    desc.member_offset = 0;
    desc.extra = 0U;
    desc.flags = 0U;

    if (CScriptCompiler_ExpectParameterToken() != 0U) {
        return 0xFFFFFFFFU;
    }

    strict_mode = (*g_ack_warn_level >= WDL_STRICT_WARN_LEVEL) ? 1 : 0;
    if (CScriptCompiler_ParseAndValidateWDLOperand(
            (const char *)(uintptr_t)g_ren_state_56, &desc, strict_mode) == 0U) {
        if (strict_mode != 0) {
            return 0xFFFFFFFFU;
        }
        out_param->target_ptr = (void *)&g_scr_state_139;
        return 0U;
    }

    g_ren_state_56 = 0U;
    out_param->member_offset = desc.member_offset;

    if ((desc.flags & WDL_OP_FLAG_INDIRECT) != 0U) {
        out_param->target_ptr = desc.obj_ptr;
        out_param->inline_or_extra = desc.extra;
        out_param->flags |= WDL_OP_FLAG_INDIRECT;
        return 0U;
    }

    if ((desc.flags & WDL_OP_FLAG_PTR) != 0U) {
        out_param->flags |= WDL_OP_FLAG_PTR;
        out_param->target_ptr = desc.obj_ptr;
        return 0U;
    }

    out_param->target_ptr = desc.member_ptr;
    out_param->inline_or_extra = (u32)desc.const_value;

    CScriptCompiler_ParseFixedPointNumber(0);
    if (g_ren_state_56 != 0U) {
        if (g_scr_state_155 == WDL_TOK_ARRAY_LBRACK) {
            out_param->target_ptr = (u8 *)out_param->target_ptr + ((s32)g_ren_state_54 * 4);
            return 0U;
        }
        g_scr_state_153 -= (u32)sizeof(char *);
    }
    return 0U;
}

/* Parses a STRING declaration with optional fixed buffer size or initial string literal. */
s32 CScriptCompiler_ParseStringDeclaration(void)
{
    const char *symbol_name = (const char *)(uintptr_t)g_ren_state_56;
    char *init_token = CScriptCompiler_ParseRequiredParameter(0);
    AcknexTypesSTRING *str_obj;

    if (init_token == NULL) {
        str_obj = CScriptCompiler_CreateOrRegisterStringSymbol(
            NULL, symbol_name, WDL_STR_DECL_DEFAULT_LEN, 0U);
        if (str_obj == NULL) {
            return -1;
        }
        str_obj->flags |= WDL_STR_FLAG_ALLOC;
        return 1;
    }

    if (g_scr_state_155 == WDL_TOK_ARRAY_LBRACK) {
        s32 explicit_len = (s32)atol(init_token);

        str_obj = CScriptCompiler_CreateOrRegisterStringSymbol(
            NULL, symbol_name, explicit_len, 0U);
        return (str_obj != NULL) ? 1 : -1;
    }

    if (k22_stricmp(init_token, "NULL") == 0) {
        init_token[0] = '\0';
    }
    str_obj = CScriptCompiler_CreateOrRegisterStringSymbol(init_token, symbol_name, 0, 0U);
    return (str_obj != NULL) ? 1 : -1;
}

/* Parses an inline quoted string literal or resolves an existing STRING symbol reference. */
AcknexTypesSTRING *CScriptCompiler_ParseStringLiteralOrReference(void)
{
    const char *token = (const char *)(uintptr_t)g_ren_state_56;

    if (g_scr_state_155 == WDL_TOK_QUOTED_STRING) {
        return CScriptCompiler_CreateOrRegisterStringSymbol(token, " ", 0, 0U);
    }

    if (k22_stricmp(token, "NULL") == 0) {
        return NULL;
    }
    return (AcknexTypesSTRING *)Acknex_ResolveSymbolObject(token, WDL_TYPE_STRING, 1);
}

/* Parses and type-checks a WDL operand (numeric literal, symbol, or object.member). */
u32 CScriptCompiler_ParseAndValidateWDLOperand(
    const char *operand_text,
    K22WdlOperandDesc *out_desc,
    s32 report_errors)
{
    char split_buf[WDL_LOCAL_OPERAND_BUF_SIZE];
    s32 expected_type = out_desc->resolved_type;
    s32 actual_type;

    g_scr_state_37 = 0U;
    g_scr_state_36 = 0U;
    if (*operand_text == '\0') {
        return 0U;
    }

    if (CScriptCompiler_ValidateNumericString(operand_text, '\0') == 0) {
        if (out_desc->resolved_type != WDL_TYPE_ARRAY) {
            out_desc->resolved_type = WDL_TYPE_VAR;
        }
        out_desc->const_value = (s32)(atof(operand_text) * (f64)ACKNEX_FIXED_SCALE_F);
        out_desc->flags |= WDL_OP_FLAG_CONST;
    } else {
        char *dot_pos;
        const char *obj_name = operand_text;
        const char *member_name = NULL;
        u32 resolved;

        strcpy(split_buf, operand_text);
        dot_pos = strchr(split_buf, '.');
        if (dot_pos != NULL) {
            *dot_pos = '\0';
            obj_name = CScriptCompiler_ExpandMacro(split_buf);
            member_name = CScriptCompiler_ExpandMacro(dot_pos + 1);
            if (strlen(member_name) > WDL_IDENT_MAX_LEN) {
                CScriptCompiler_ReportScriptError("String length", member_name, NULL, NULL, "64");
                return 0U;
            }
        }

        if (strlen(obj_name) > WDL_IDENT_MAX_LEN) {
            CScriptCompiler_ReportScriptError("String length", obj_name, NULL, NULL, "65");
            return 0U;
        }

        if (member_name == NULL) {
            resolved = CScriptCompiler_ResolveWDLSymbolParameter(obj_name, out_desc, report_errors);
        } else {
            resolved = CScriptCompiler_ResolveWDLObjectPropertyMember(
                obj_name, member_name, out_desc, report_errors);
        }

        g_scr_state_37 = (u32)(uintptr_t)obj_name;
        g_scr_state_36 = (u32)(uintptr_t)member_name;
        if (resolved == 0U) {
            if (report_errors != 0) {
                CScriptCompiler_ReportScriptError(
                    "Keyword unknown", obj_name, member_name, NULL, "68");
            }
            return 0U;
        }
        out_desc->member_offset = (s32)((u8 *)out_desc->member_ptr - (u8 *)out_desc->obj_ptr);
    }

    actual_type = out_desc->resolved_type;
    if (expected_type == 0 || expected_type == WDL_TYPE_ANY ||
        actual_type == WDL_TYPE_ANY || expected_type == actual_type) {
        return 1U;
    }

    if (expected_type == WDL_TYPE_ENTITY || expected_type == WDL_TYPE_STRING ||
        expected_type == WDL_TYPE_BMAP_OR_HANDLE) {
        if (actual_type == expected_type) {
            return 1U;
        }
    } else if (expected_type == WDL_TYPE_VAR && actual_type == WDL_TYPE_SKILL) {
        return 1U;
    }

    if (report_errors == 0) {
        return 0U;
    }

    CScriptCompiler_ReportScriptError(
        "Wrong typ",
        operand_text,
        Acknex_LookupTypeDescriptor(expected_type),
        Acknex_LookupTypeDescriptor(actual_type),
        "66");
    return 0U;
}

/* Parses and binds the second operand slot of the active bytecode instruction. */
u32 CScriptCompiler_ParseInstructionSecondOperand(s32 expected_type)
{
    WdlParserOpsK22ScriptInstruction *inst = (WdlParserOpsK22ScriptInstruction *)(uintptr_t)g_scr_state_76;
    K22WdlOperandDesc *desc = (K22WdlOperandDesc *)(void *)&g_scr_state_42;

    desc->member_ptr = &inst->op2_val;
    desc->resolved_type = expected_type;

    if (CScriptCompiler_ParseAndValidateWDLOperand(
            (const char *)(uintptr_t)g_ren_state_56, desc, 1) == 0U) {
        inst->opcode_or_func = 0U;
        return 0xFFFFFFFFU;
    }

    inst->op2_offset = desc->member_offset;
    if ((desc->flags & WDL_OP_FLAG_INDIRECT) != 0U) {
        inst->op2_ptr = desc->obj_ptr;
        inst->op2_val = (s32)desc->extra;
        inst->flags |= WDL_INST_ARG2_INDIRECT;
        return 0U;
    }
    if ((desc->flags & WDL_OP_FLAG_PTR) != 0U) {
        inst->op2_ptr = desc->obj_ptr;
        inst->flags |= WDL_INST_ARG2_PTR;
        return 0U;
    }
    inst->op2_ptr = desc->member_ptr;
    inst->op2_val = desc->const_value;
    return 0U;
}

/* Parses and binds the first operand slot of the active bytecode instruction. */
u32 CScriptCompiler_ParseInstructionFirstOperand(s32 expected_type)
{
    WdlParserOpsK22ScriptInstruction *inst = (WdlParserOpsK22ScriptInstruction *)(uintptr_t)g_scr_state_76;
    K22WdlOperandDesc *desc = (K22WdlOperandDesc *)(void *)&g_scr_state_51;

    desc->member_ptr = &inst->op1_val;
    desc->resolved_type = expected_type;

    if (CScriptCompiler_ParseAndValidateWDLOperand(
            (const char *)(uintptr_t)g_ren_state_56, desc, 1) == 0U) {
        inst->opcode_or_func = 0U;
        return 1U;
    }

    inst->op1_offset = desc->member_offset;
    if ((desc->flags & WDL_OP_FLAG_INDIRECT) != 0U) {
        inst->op1_ptr = desc->obj_ptr;
        inst->op1_val = (s32)desc->extra;
        inst->flags |= WDL_INST_ARG1_INDIRECT;
        return 0U;
    }
    if ((desc->flags & WDL_OP_FLAG_PTR) != 0U) {
        inst->op1_ptr = desc->obj_ptr;
        inst->flags |= WDL_INST_ARG1_PTR;
        return 0U;
    }
    inst->op1_ptr = desc->member_ptr;
    inst->op1_val = desc->const_value;
    return 0U;
}

/* Parses and binds the third operand slot of the active bytecode instruction. */
u32 CScriptCompiler_ParseInstructionThirdOperand(s32 expected_type, const char *operand_text)
{
    WdlParserOpsK22ScriptInstruction *inst = (WdlParserOpsK22ScriptInstruction *)(uintptr_t)g_scr_state_76;
    K22WdlOperandDesc *desc = (K22WdlOperandDesc *)(void *)&g_scr_state_14;

    desc->member_ptr = &inst->op3_val;
    desc->obj_type = 0;
    desc->obj_ptr = NULL;
    desc->const_value = 0;
    desc->member_offset = 0;
    desc->extra = 0U;
    desc->flags = 0U;
    desc->resolved_type = expected_type;

    if (CScriptCompiler_ParseAndValidateWDLOperand(operand_text, desc, 1) == 0U) {
        inst->opcode_or_func = 0U;
        return 1U;
    }

    inst->op3_offset = desc->member_offset;
    if ((desc->flags & WDL_OP_FLAG_INDIRECT) != 0U) {
        inst->op3_ptr = desc->obj_ptr;
        inst->op3_val = (s32)desc->extra;
        inst->flags |= WDL_INST_ARG3_INDIRECT;
        return 1U;
    }
    if ((desc->flags & WDL_OP_FLAG_PTR) != 0U) {
        inst->op3_ptr = desc->obj_ptr;
        inst->flags |= WDL_INST_ARG3_PTR;
        return 0U;
    }
    inst->op3_ptr = desc->member_ptr;
    inst->op3_val = desc->const_value;
    return 0U;
}

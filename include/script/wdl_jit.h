#ifndef K22_SCRIPT_WDL_JIT_H
#define K22_SCRIPT_WDL_JIT_H

/* =========================================================================
 * Kabus 22 C-Script (.wdl) Expression Parser & Native x86 JIT Compiler
 * ========================================================================= */

#include "engine_globals.h"
#include "math/acknex_math_api.h"
#include "vfs/acknex_file_api.h"

/* AST node pool & code buffer sizing */
#define JIT_AST_GROW_STEP              0x0400U
#define JIT_AST_GROW_INIT              0x03FFU
#define JIT_CODE_BUF_BYTES             10320U
#define JIT_CODE_LIMIT_OFFSET          0x27C0U
#define JIT_TOKEN_BUF_BYTES            8000U

/* Fixed-point (22.10) & parser limits */
#define JIT_FIXED_ONE                  0x0400U
#define JIT_FIXED_NEG_ROUND_BIAS       0x03FFU
#define JIT_FIXED_FRAC_BITS            10U
#define JIT_ARRAY_SHIFT_BITS           8U
#define JIT_DIV_SIGN_EXT_SHIFT         22U
#define JIT_MAX_PRECEDENCE_LEVEL       12

/* Argument passing & operand descriptor constants */
#define JIT_ARG_TYPE_MASK              0x03U
#define JIT_ARG_TYPE_VAL               1U
#define JIT_ARG_TYPE_REF               2U
#define JIT_OPERAND_FLAG_MEMBER_PTR    0x01U
#define JIT_OPERAND_TYPE_ARRAY         3
#define JIT_OPERAND_TYPE_BMAP_OR_ARRAY 4
#define JIT_OPERAND_TYPE_VAR_EXPECT    5
#define JIT_OPERAND_TYPE_FUNC          6
#define JIT_OPERAND_TYPE_ENTITY_ARR    9
#define JIT_OPERAND_TYPE_BITFIELD      0x11
#define JIT_SKILL_ARRAY_OFFSET         12
#define JIT_STACK_1ARG_OFFSET          (-8)
#define JIT_STACK_2ARG_OFFSET          (-12)
#define JIT_STACK_3ARG_OFFSET          (-16)
#define JIT_STACK_4ARG_OFFSET          (-20)

/* WDL JIT AST opcodes */
#define JIT_AST_ADD                    1
#define JIT_AST_SUB                    2
#define JIT_AST_BIT_NOT                3
#define JIT_AST_LOGICAL_NOT            4
#define JIT_AST_NEG                    5
#define JIT_AST_DIV                    6
#define JIT_AST_MUL_ROUND_ALT          7
#define JIT_AST_MUL                    8
#define JIT_AST_CALL_BUILTIN_0         9
#define JIT_AST_CALL_BUILTIN_1         10
#define JIT_AST_CALL_BUILTIN_1_ADDR    11
#define JIT_AST_ARG_PASS               12
#define JIT_AST_ARG_PASS_ADDR          13
#define JIT_AST_CALL_BUILTIN_N_ADDR    16
#define JIT_AST_CALL_BUILTIN_N         17
#define JIT_AST_CALL_SCRIPT_0          18
#define JIT_AST_CALL_SCRIPT_0_IND      19
#define JIT_AST_CALL_SCRIPT_N          20
#define JIT_AST_CALL_SCRIPT_N_IND      21
#define JIT_AST_CALL_SCRIPT_N_ADDR     24
#define JIT_AST_CALL_SCRIPT_N_IND_ADDR 25
#define JIT_AST_CONST_INT              28
#define JIT_AST_LOAD_GLOBAL            29
#define JIT_AST_LOAD_MEMBER            30
#define JIT_AST_INDEX_ARRAY            33
#define JIT_AST_INDEX_PTR_ARRAY        34
#define JIT_AST_CMP_LT                 35
#define JIT_AST_CMP_GT                 36
#define JIT_AST_CMP_LE                 37
#define JIT_AST_CMP_GE                 38
#define JIT_AST_CMP_EQ                 39
#define JIT_AST_CMP_NE                 40
#define JIT_AST_LOGICAL_AND            41
#define JIT_AST_LOGICAL_OR             42
#define JIT_AST_BIT_AND                43
#define JIT_AST_BIT_XOR                44
#define JIT_AST_BIT_OR                 45
#define JIT_AST_MOD                    46
#define JIT_AST_ASSIGN                 47
#define JIT_AST_BITFIELD_MASK          48
#define JIT_AST_COMMA                  49
#define JIT_AST_SHR                    50
#define JIT_AST_SHL                    51
#define JIT_AST_ASSIGN_PLAIN           52

/* Native x86 machine-code opcodes & ModR/M encodings */
#define JIT_X86_ADD_RM_R               0x01U
#define JIT_X86_ADD_EAX_IMM32          0x05U
#define JIT_X86_OR_RM_R                0x09U
#define JIT_X86_OR_EAX_IMM32           0x0DU
#define JIT_X86_ESC_0F                 0x0FU
#define JIT_X86_AND_RM_R               0x21U
#define JIT_X86_AND_R_RM               0x23U
#define JIT_X86_AND_EAX_IMM32          0x25U
#define JIT_X86_SUB_RM_R               0x29U
#define JIT_X86_SUB_R_RM               0x2BU
#define JIT_X86_XOR_RM_R               0x31U
#define JIT_X86_CMP_RM_R               0x39U
#define JIT_X86_PUSH_EAX               0x50U
#define JIT_X86_PUSH_EBX               0x53U
#define JIT_X86_PUSH_EBP               0x55U
#define JIT_X86_POP_EAX                0x58U
#define JIT_X86_POP_EBX                0x5BU
#define JIT_X86_POP_EBP                0x5DU
#define JIT_X86_JZ_SHORT               0x74U
#define JIT_X86_JNZ_SHORT              0x75U
#define JIT_X86_JL_SHORT               0x7CU
#define JIT_X86_JGE_SHORT              0x7DU
#define JIT_X86_JLE_SHORT              0x7EU
#define JIT_X86_JG_SHORT               0x7FU
#define JIT_X86_GRP1_IMM8              0x83U
#define JIT_X86_TEST_RM_R              0x85U
#define JIT_X86_MOV_RM_R               0x89U
#define JIT_X86_MOV_R8_RM8             0x8AU
#define JIT_X86_MOV_R_RM               0x8BU
#define JIT_X86_MOV_EAX_MOFFS32        0xA1U
#define JIT_X86_SHRD_RM_R_IMM8         0xACU
#define JIT_X86_MOV_EAX_IMM32          0xB8U
#define JIT_X86_MOV_EBX_IMM32          0xBBU
#define JIT_X86_SHIFT8_IMM8            0xC0U
#define JIT_X86_SHIFT32_IMM8           0xC1U
#define JIT_X86_RET                    0xC3U
#define JIT_X86_SHIFT32_CL             0xD3U
#define JIT_X86_JMP_SHORT              0xEBU
#define JIT_X86_MOV_EBP_ESP_LO         0xECU
#define JIT_X86_GRP3_32                0xF7U
#define JIT_X86_GRP5_CALL              0xFFU

#define JIT_X86_MODRM_EAX_IND          0x00U
#define JIT_X86_MODRM_EBX_IND          0x03U
#define JIT_X86_MODRM_EBX_EBX_IND      0x1BU
#define JIT_X86_MODRM_EAX_EAX          0xC0U
#define JIT_X86_MODRM_ECX_EAX          0xC1U
#define JIT_X86_MODRM_EDX_EAX          0xC2U
#define JIT_X86_MODRM_EBX_EAX          0xC3U
#define JIT_X86_MODRM_CL_AH            0xCCU
#define JIT_X86_MODRM_ADC_EAX          0xD0U
#define JIT_X86_MODRM_NOT_EAX          0xD0U
#define JIT_X86_MODRM_ADC_EDX          0xD2U
#define JIT_X86_MODRM_CALL_EBX         0xD3U
#define JIT_X86_MODRM_EAX_EBX          0xD8U
#define JIT_X86_MODRM_NEG_EAX          0xD8U
#define JIT_X86_MODRM_SHL_EAX          0xE0U
#define JIT_X86_MODRM_SHL_EBX          0xE3U
#define JIT_X86_MODRM_ESP_EBX          0xE3U
#define JIT_X86_MODRM_SHR_EAX          0xE8U
#define JIT_X86_MODRM_IMUL_EBX         0xEBU
#define JIT_X86_MODRM_IDIV_ECX         0xF9U
#define JIT_X86_MODRM_SAR_CL           0xF9U
#define JIT_X86_MODRM_SAR_EDX          0xFAU
#define JIT_X86_MODRM_CMP_EDX_IMM      0xFAU
#define JIT_X86_MODRM_SAR_EBX          0xFBU

#pragma pack(push, 4)

typedef struct K22JitExprNode {
    s32 op;
    u32 value;
    s32 left;
    s32 right;
} K22JitExprNode;

typedef struct K22JitOperatorDef {
    const char *symbol;
    s32         token_len;
    s32         precedence;
    s32         ast_op;
    s32         compound_op;
} K22JitOperatorDef;

typedef struct K22BuiltinFuncEntry {
    const char *name;
    void       *func_ptr;
    s32         param_count;
    u32         param_types;
} K22BuiltinFuncEntry;

typedef struct K22ScriptFuncDesc {
    u32                       id;
    struct K22ScriptFuncDesc *next;
    char                     *name;
    u32                       reserved_0c;
    void                     *native_ptr;
    u32                       arg_types;
    s32                       arg_count;
    u32                       flags;
    u32                       stack_words;
} K22ScriptFuncDesc;

typedef struct K22ScriptVarRecord {
    u32                        flags_and_id;
    struct K22ScriptVarRecord *next;
    char                      *name;
    s32                        count_fixed;
    u32                        reserved_10[8];
    u32                        stride_count;
} K22ScriptVarRecord;

typedef struct K22OperandInfo {
    void *sym_obj;
    void *field_ptr;
    s32   resolved_type;
    s32   expected_type;
    u32   const_value;
    u32   member_offset;
    u32   reserved_18;
    u32   flags;
} K22OperandInfo;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22JitExprNode) == 16, "K22JitExprNode size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22JitOperatorDef) == 20, "K22JitOperatorDef size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BuiltinFuncEntry) == 16, "K22BuiltinFuncEntry size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFuncDesc, arg_types) == 0x14, "K22ScriptFuncDesc.arg_types mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFuncDesc, arg_count) == 0x18, "K22ScriptFuncDesc.arg_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptVarRecord, count_fixed) == 0x0C, "K22ScriptVarRecord.count_fixed mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptVarRecord, stride_count) == 0x30, "K22ScriptVarRecord.stride_count mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22OperandInfo) == 32, "K22OperandInfo size mismatch");

/* Cross-module engine/script symbols present in config/symbol_addrs.txt */
s32   CMath_WrapModuloPositive(s32 value, s32 modulus);
void  CCScriptVM_NoOpStub(void);
s32   CCScriptVM_DispatchFunctionCall(void *func_entry);
s32   CCScriptVM_InvokeScriptCallbackDirect(void *func_entry);
s32   CCScriptVM_InvokeScriptCallbackWithOneArg(void *func_entry, var first_param);
s32   CCScriptVM_InvokeScriptCallbackWithTwoArgs(void *func_entry, var first_param, var second_param);
char *CScriptCompiler_ExpandMacro(const char *token);
u32   CScriptCompiler_ResolveWDLSymbolParameter(const char *name, K22OperandInfo *out_info, s32 report_errors);
u32   CScriptCompiler_ParseAndValidateWDLOperand(const char *name, K22OperandInfo *out_info, s32 report_errors);
void  CScriptCompiler_ReportScriptError(const char *msg, const char *detail_a, s32 detail_b, const char *context, const char *line_str);
void *CScriptCompiler_CreateOrRegisterStringSymbol(const char *init_text, const char *name, s32 capacity, u32 flags);

/* Additional AcknexApi symbols in config/symbol_addrs.txt referenced by builtin table */
s32   AcknexApi_StrForNum(s32 str_handle, u32 num_val);
u32   AcknexApi_SndStopall(u32 unused_flag);
void  AcknexApi_Trace(void);
u32   AcknexApi_PhentAddcentralforce(s32 ent_handle, s32 *force_vec);
u32   AcknexApi_PhentAddforceglobal(s32 ent_handle, s32 *force_vec, s32 *pos_vec);
u32   AcknexApi_PhentAddforcelocal(s32 ent_handle, s32 *force_vec, s32 *pos_vec);
u8    AcknexApi_PhconSetparams1(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c);
u8    AcknexApi_PhconSetparams2(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c);
u8    AcknexApi_PhconSetmotor(u32 con_id, s32 *vec_a, s32 *vec_b, s32 *vec_c);
u8    AcknexApi_PhconGetposition(u32 con_id, u32 *out_vec);

/* Module functions (script/wdl_jit) */
s32   CScriptJit_AllocExpressionNode(s32 ast_op, s32 left, s32 right);
s32   CScriptJit_ParseWDLUnaryOrPrimaryExpr(void);
void  CScriptJit_ResetExpressionBuffer(void);
void  CScriptJit_CopyCompiledBytecode(u32 *dst_buf);
void  CScriptJit_CompileBinaryExpressionNode(K22JitExprNode *node);
void  CScriptJit_EmitExpressionNodeJitCode(K22JitExprNode *node);
u32   CScriptJit_EmitWDLX86JitExprCode(s32 node_index);
s32   CScriptJit_ParseExpressionPrecedence(s32 precedence, s32 pass_mode_mask);
s32   CScriptJit_ParseWDLBinaryPrecedenceExpr(s32 precedence, s32 pass_mode_mask);
void  CScriptJit_CompileExpressionToMachineCode(void);
s32   CScriptJit_JitCompileExpression(const char *expr_str);

#endif /* K22_SCRIPT_WDL_JIT_H */

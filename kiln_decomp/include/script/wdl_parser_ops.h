#ifndef K22_SCRIPT_WDL_PARSER_OPS_H
#define K22_SCRIPT_WDL_PARSER_OPS_H

/* =========================================================================
 * WDL Script Operand Validation, Instruction Operands & String Statements
 * ========================================================================= */

#include "script/wdl_symbols.h"

#define WDL_INST_ARG1_PTR            0x00000001U
#define WDL_INST_ARG2_PTR            0x00000002U
#define WDL_INST_ARG1_INDIRECT       0x00000004U
#define WDL_INST_ARG2_INDIRECT       0x00000008U
#define WDL_INST_ARG3_INDIRECT       0x00000010U
#define WDL_INST_ARG3_PTR            0x00000020U

#define WDL_STR_DECL_DEFAULT_LEN     32
#define WDL_STRICT_WARN_LEVEL        0x800
#define WDL_LOCAL_OPERAND_BUF_SIZE   132

#pragma pack(push, 4)

typedef struct K22ScriptParam {
    s32   member_offset;
    u32   inline_or_extra;
    void *target_ptr;
    u32   flags;
} K22ScriptParam;

typedef struct WdlParserOpsK22ScriptInstruction {
    struct WdlParserOpsK22ScriptInstruction *next;
    u32                          opcode_or_func;
    u32                          flags;
    s32                          op3_offset;
    s32                          op3_val;
    void                        *op1_ptr;
    s32                          op1_offset;
    s32                          op1_val;
    void                        *op2_ptr;
    s32                          op2_offset;
    s32                          op2_val;
    void                        *op3_ptr;
} WdlParserOpsK22ScriptInstruction;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ScriptParam) == 0x10, "K22ScriptParam must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(WdlParserOpsK22ScriptInstruction) == 0x30, "K22ScriptInstruction must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(WdlParserOpsK22ScriptInstruction, op3_val) == 0x10, "K22ScriptInstruction.op3_val mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(WdlParserOpsK22ScriptInstruction, op1_ptr) == 0x14, "K22ScriptInstruction.op1_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(WdlParserOpsK22ScriptInstruction, op1_val) == 0x1C, "K22ScriptInstruction.op1_val mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(WdlParserOpsK22ScriptInstruction, op2_ptr) == 0x20, "K22ScriptInstruction.op2_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(WdlParserOpsK22ScriptInstruction, op2_val) == 0x28, "K22ScriptInstruction.op2_val mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(WdlParserOpsK22ScriptInstruction, op3_ptr) == 0x2C, "K22ScriptInstruction.op3_ptr mismatch");

/* Functions implemented in script/wdl_parser_ops */
u32     CScriptCompiler_ParseScriptParameter(K22ScriptParam *out_param);
s32     CScriptCompiler_ParseStringDeclaration(void);
AcknexTypesSTRING *CScriptCompiler_ParseStringLiteralOrReference(void);
u32     CScriptCompiler_ParseAndValidateWDLOperand(
    const char *operand_text,
    K22WdlOperandDesc *out_desc,
    s32 report_errors
);
u32     CScriptCompiler_ParseInstructionSecondOperand(s32 expected_type);
u32     CScriptCompiler_ParseInstructionFirstOperand(s32 expected_type);
u32     CScriptCompiler_ParseInstructionThirdOperand(s32 expected_type, const char *operand_text);

/* Cross-module declarations used by wdl_parser_ops */
void       *Acknex_ResolveSymbolObject(const char *name, u32 symbol_type, s32 report_missing);
const char *Acknex_LookupTypeDescriptor(s32 type_id);

#endif /* K22_SCRIPT_WDL_PARSER_OPS_H */

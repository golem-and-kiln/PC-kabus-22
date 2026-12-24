#ifndef K22_SCRIPT_WDL_CODEGEN_OPS_H
#define K22_SCRIPT_WDL_CODEGEN_OPS_H

/* =========================================================================
 * WDL Script Bytecode Instruction Emission & Function Descriptor Types
 * ========================================================================= */

#include "engine_globals.h"

#define K22_OP_BREAKPOINT_ON               3U
#define K22_OP_EXPR_EVAL                   4U
#define K22_OP_IF                          5U
#define K22_OP_WHILE                       6U
#define K22_OP_BREAK                       8U
#define K22_OP_ELSE                        9U
#define K22_OP_GOTO                        10U
#define K22_OP_LOAD_LEVEL                  0x1AU
#define K22_OP_FREEZE_MAP                  0x1EU
#define K22_OP_CALL_0_ARGS                 0x2DU
#define K22_OP_CALL_1_ARG                  0x2EU
#define K22_OP_CALL_ALT_1_ARG              0x2FU
#define K22_OP_CALL_ALT_2_ARGS             0x30U
#define K22_OP_CALL_2_ARGS                 0x31U
#define K22_OP_EXIT                        0x34U
#define K22_OP_LOCAL_VAR                   0x39U

#define K22_INSTR_FLAG_BRANCH              0x00000400U
#define K22_FILENAME_INSTR_EXTRA_BYTES     0x40

#define K22_FUNC_ID_BASE                   0x11000001U
#define K22_FUNC_FLAG_DLL                  0x00000001U
#define K22_FUNC_FLAG_STARTER              0x00000004U

#pragma pack(push, 4)

typedef struct K22ScriptInstruction {
    struct K22ScriptInstruction *next;
    u32                          opcode;
    u32                          flags;
    u32                          operand_a;
    u32                          operand_b;
    u32                          operand_c;
    u32                          operand_d;
    AcknexTypesSTRING                      *inline_str_ptr;
    u32                          operand_e;
    u32                          reserved_24[3];
} K22ScriptInstruction;

typedef struct K22ScriptBytecodeInstr {
    K22ScriptInstruction header;
    u8                   bytecode[1];
} K22ScriptBytecodeInstr;

typedef struct K22ScriptFilenameInstr {
    K22ScriptInstruction header;
    AcknexTypesSTRING               str;
    u8                   reserved_48[8];
    char                 filename_buf[32];
} K22ScriptFilenameInstr;

typedef struct K22ScriptFunction {
    u32                       id;
    struct K22ScriptFunction *next;
    const char               *name;
    K22ScriptInstruction     *first_instr;
    K22ScriptInstruction     *entry_instr;
    u32                       param_types_mask;
    s32                       param_count;
    u32                       flags;
    s32                       local_var_count;
} K22ScriptFunction;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ScriptInstruction) == 0x30, "K22ScriptInstruction must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptInstruction, inline_str_ptr) == 0x1C, "K22ScriptInstruction.inline_str_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptInstruction, operand_e) == 0x20, "K22ScriptInstruction.operand_e mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptBytecodeInstr, bytecode) == 0x30, "K22ScriptBytecodeInstr.bytecode mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFilenameInstr, str) == 0x30, "K22ScriptFilenameInstr.str mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFilenameInstr, filename_buf) == 0x50, "K22ScriptFilenameInstr.filename_buf mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ScriptFunction) == 0x24, "K22ScriptFunction must be 0x24 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFunction, first_instr) == 0x0C, "K22ScriptFunction.first_instr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFunction, entry_instr) == 0x10, "K22ScriptFunction.entry_instr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFunction, local_var_count) == 0x20, "K22ScriptFunction.local_var_count mismatch");

u32 CScriptCompiler_EmitScriptInstruction(u32 opcode, s32 extra_bytes);

#endif /* K22_SCRIPT_WDL_CODEGEN_OPS_H */

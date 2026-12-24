#ifndef K22_SCRIPT_WDL_SYMBOLS_H
#define K22_SCRIPT_WDL_SYMBOLS_H

/* =========================================================================
 * WDL Preprocessor Macros, Symbol/Property Resolution & Diagnostics
 * ========================================================================= */

#include "script/wdl_parser_core.h"

#define WDL_MACRO_KIND_CONST         1U
#define WDL_MACRO_KIND_LOCAL         4U
#define WDL_MACRO_TOK_CONST          3
#define WDL_MACRO_TOK_LOCAL          10

#define WDL_SYM_VAR_READONLY         0x08U
#define WDL_SYM_VAR_CONST            0x10U

#define WDL_JOY_INDEX_MAX            13
#define WDL_ENGINE_VAR_BLOCK_LEN     12
#define WDL_COMP_ZERO_BLOCK_DWORDS   0x80
#define WDL_DIAG_CARET_MAX_COL       0x4D
#define WDL_IFDEF_MAX_DEPTH          0x3F
#define WDL_KEY_ESCAPE               0x1B

#pragma pack(push, 4)

typedef struct K22MacroNode {
    struct K22MacroNode *next;
    char                *name;
    char                *value;
    s32                  token_type;
    u8                   kind_flag;
    u8                   pad_11[3];
    char                 inline_name[1];
} K22MacroNode;

typedef struct K22InputKeyBinding {
    const char *name;
    s32         scancode;
} K22InputKeyBinding;

typedef struct WdlSymbolsK22ScriptVarObj {
    char                   *name;
    var                     vec[3];
    struct WdlSymbolsK22ScriptVarObj *next;
    u32                     flags;
} WdlSymbolsK22ScriptVarObj;

typedef struct WdlSymbolsK22ScriptArrayObj {
    u32                       flags_and_id;
    struct WdlSymbolsK22ScriptArrayObj *next;
    char                     *name;
    var                       count_var;
    var                       data[1];
} WdlSymbolsK22ScriptArrayObj;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22MacroNode, name) == 0x04, "K22MacroNode.name mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MacroNode, value) == 0x08, "K22MacroNode.value mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MacroNode, token_type) == 0x0C, "K22MacroNode.token_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MacroNode, kind_flag) == 0x10, "K22MacroNode.kind_flag mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MacroNode, inline_name) == 0x14, "K22MacroNode.inline_name mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22InputKeyBinding) == 0x08, "K22InputKeyBinding must be 8 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(WdlSymbolsK22ScriptVarObj, vec) == 0x04, "K22ScriptVarObj.vec mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(WdlSymbolsK22ScriptVarObj, flags) == 0x14, "K22ScriptVarObj.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(WdlSymbolsK22ScriptArrayObj, data) == 0x10, "K22ScriptArrayObj.data mismatch");

/* Functions implemented in script/wdl_symbols */
s32         CScriptCompiler_FindInputKeyBindingByName(const char *key_name);
const char *CScriptCompiler_IsMacroDefined(const char *name);
const char *CScriptCompiler_ExpandMacro(const char *name);
void        CScriptCompiler_ExportEngineVariablePointers(u32 **out_ptrs);
void        CScriptCompiler_ResetCompilerState(void);
void        CScriptCompiler_ExportCompilerVariablePointers(u32 **out_ptrs);
void        CScriptCompiler_PurgeLocalMacros(void);
void        CScriptCompiler_UndefineMacro(const char *name);
u32        *CScriptCompiler_ResolveInputOrMatrixBinding(const char *name);
u32         CScriptCompiler_ReportScriptCompilerDiagnostic(
    const char *msg,
    const char *detail_a,
    const char *detail_b,
    const char *detail_c,
    const char *err_code,
    const char *severity
);
void        CScriptCompiler_ReportScriptError(
    const char *msg,
    const char *detail_a,
    const char *detail_b,
    const char *detail_c,
    const char *err_code
);
u32         CScriptCompiler_DefineMacro(const char *name, const char *value, s32 token_type);
u32         CScriptCompiler_ResolveWDLSymbolParameter(
    const char *name,
    K22WdlOperandDesc *out_desc,
    s32 report_errors
);
u32         CScriptCompiler_EvaluateWDLPreprocessorDirective(
    u8 **cond_stack_ptr,
    u8 *cond_stack_base
);
u32         CScriptCompiler_ResolveWDLObjectPropertyMember(
    const char *obj_name,
    const char *member_name,
    K22WdlOperandDesc *out_desc,
    s32 report_errors
);

/* Cross-module declarations used by wdl_symbols */
void            Acknex_SendLogMessage(const char *fmt, ...);
s32             Acknex_PumpWindowMessages(void);
s32             Acknex_ReadInkeyCharFromBuffer(void);
K22SymbolEntry *Acknex_FindSymbolByType(const char *name, s32 expected_type);
void           *CCScriptVM_ResolveEngineCallbackVarByName(const char *name);
void           *CScriptCompiler_DeclareScriptFunction(const char *name);
s32             CScriptCompiler_SkipPreprocessorConditionalBlock(void);

#endif /* K22_SCRIPT_WDL_SYMBOLS_H */

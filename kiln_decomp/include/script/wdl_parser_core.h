#ifndef K22_SCRIPT_WDL_PARSER_CORE_H
#define K22_SCRIPT_WDL_PARSER_CORE_H

/* =========================================================================
 * WDL Script Lexer, Token Stream, Numeric/String Parsing & Keyword Lookup
 * ========================================================================= */

#include "engine_globals.h"

#define WDL_TOKEN_ARRAY_MAX          1024
#define WDL_TOKEN_INDEX_LIMIT        0x3FF
#define WDL_TOK_QUOTED_STRING        1
#define WDL_TOK_ARRAY_LBRACK         4
#define WDL_TOK_COMMENT_OR_SKIP      7
#define WDL_TOK_MACRO_LOCAL          10

#define WDL_FLAG_WINDOW_ACTIVE       0x00000002U
#define WDL_FLAG_WARNINGS            0x00000010U
#define WDL_FLAG_UNUSED_WARN         0x00000080U

#define WDL_STR_FLAG_ALLOC           0x00000010
#define WDL_VAR_FLAG_INFO            0x03000000U
#define WDL_VAR_FLAG_NSAVE           0x12000000U

#define WDL_KW_FLAG_READONLY         0x00000001U
#define WDL_KW_FLAG_DEPRECATED       0x00000002U
#define WDL_KW_FLAG_ARRAY_INDEXED    0x00000008U

#define WDL_OP_FLAG_PTR              0x00000001U
#define WDL_OP_FLAG_INDIRECT         0x00000004U
#define WDL_OP_FLAG_SYMBOL           0x00000040U
#define WDL_OP_FLAG_CONST            0x00000100U
#define WDL_OP_FLAG_READONLY         0x00000200U
#define WDL_OP_FLAG_SYNONYM          0x00001000U
#define WDL_OP_FLAG_SYNONYM_EXT      0x00002000U
#define WDL_OP_CLEAR_SYNONYM_MASK    0xFFFFCFFFU

#define WDL_TYPE_SKILL               3
#define WDL_TYPE_TEXT                4
#define WDL_TYPE_STRING              5
#define WDL_TYPE_FUNC                6
#define WDL_TYPE_VECTOR_OR_VAR       9
#define WDL_TYPE_BMAP_OR_HANDLE      10
#define WDL_TYPE_ANY                 15
#define WDL_TYPE_VAR                 16
#define WDL_TYPE_ARRAY               17

#define WDL_TYPE_ENTITY              1
#define WDL_TYPE_PANEL               11
#define WDL_TYPE_FONT                18
#define WDL_TYPE_VIEW                19
#define WDL_TYPE_SYNONYM             12

#define WDL_EXPR_BUF_LIMIT           0x1F3F
#define WDL_EXPR_LHS_MAX_LEN         0x82
#define WDL_LINE_BUF_LIMIT           0x1F40
#define WDL_IDENT_MAX_LEN            0x3F
#define WDL_VAR_INIT_MAX             500
#define WDL_STRING_HANDLE_BASE       0x04000001

#pragma pack(push, 4)

typedef struct K22KeywordEntry {
    const char *name;
    s32         offset;
    s32         value_type;
    u32         flags;
    s32         extra;
} K22KeywordEntry;

typedef struct K22WdlOperandDesc {
    void *obj_ptr;
    void *member_ptr;
    s32   obj_type;
    s32   resolved_type;
    s32   const_value;
    s32   member_offset;
    u32   extra;
    u32   flags;
} K22WdlOperandDesc;

typedef struct K22ScriptStringObj {
    AcknexTypesSTRING base;
    s32    ext_state;
    s32    ext_index;
} K22ScriptStringObj;

typedef struct K22SymbolEntry {
    struct K22SymbolEntry *next;
    char                  *name;
    u32                    reserved_08;
    s32                    sym_type;
    void                  *obj_ptr;
} K22SymbolEntry;

typedef struct K22SynonymEntry {
    u32   reserved_00;
    s32   target_type;
    u32   reserved_08;
    u32   reserved_0c;
    void *target_ptr;
    u32   flags;
} K22SynonymEntry;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22KeywordEntry) == 0x14, "K22KeywordEntry must be 0x14 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WdlOperandDesc) == 0x20, "K22WdlOperandDesc must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ScriptStringObj) == 0x20, "K22ScriptStringObj must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22SymbolEntry, sym_type) == 0x0C, "K22SymbolEntry.sym_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SymbolEntry, obj_ptr) == 0x10, "K22SymbolEntry.obj_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SynonymEntry, target_type) == 0x04, "K22SynonymEntry.target_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SynonymEntry, target_ptr) == 0x10, "K22SynonymEntry.target_ptr mismatch");

/* Functions implemented in script/wdl_parser_core */
void  CScriptCompiler_ResetScriptParserCallbacks(void);
u32   CScriptCompiler_ParseWindowKeyword(void);
s32   CScriptCompiler_ValidateNumericString(const char *text, char mode_char);
void  CScriptCompiler_ParseQuotedString(void);
char *CScriptCompiler_AdvanceWDLLexerCharAndLineCount(void);
char *CScriptCompiler_GetNextScriptToken(void);
s32   CScriptCompiler_ParseAndCompileExpression(const char *expr_text);
char *CScriptCompiler_ParseRequiredParameter(s32 required);
s32   CScriptCompiler_ParseArrayIndex(const char *token, const char *prefix, s32 max_count);
u32   CScriptCompiler_ExpectParameterToken(void);
s32   CScriptCompiler_ParseFixedPointNumber(s32 mode);
u32   CScriptCompiler_ParseFloatParameter(void);
void  CScriptCompiler_ConcatenateStringTokens(void);
AcknexTypesSTRING *CScriptCompiler_CreateOrRegisterStringSymbol(
    const char *init_text,
    const char *symbol_name,
    s32 length,
    u32 flags
);
u32   CScriptCompiler_MatchTokenAndAdvance(const char *keyword, var *out_value);
s32   CScriptCompiler_ParseVarDeclaration(void);
u32   CScriptCompiler_AssignArrayElementValue(const char *prefix, s32 max_count, var *out_array);
u32   CScriptCompiler_FindEngineKeyword(
    const char *member_name,
    const K22KeywordEntry *table,
    K22WdlOperandDesc *out_desc
);

/* Cross-module declarations used by wdl_parser_core */
const char *CScriptCompiler_ExpandMacro(const char *name);
u32   CScriptCompiler_ReportScriptCompilerDiagnostic(
    const char *msg,
    const char *detail_a,
    const char *detail_b,
    const char *detail_c,
    const char *err_code,
    const char *severity
);
void  CScriptCompiler_ReportScriptError(
    const char *msg,
    const char *detail_a,
    const char *detail_b,
    const char *detail_c,
    const char *err_code
);
s32   CScriptJit_JitCompileExpression(const char *expr_text);
s32   Acknex_DefineGlobalScriptVarOrArray(
    const char *name,
    s32 count,
    u32 flags,
    s32 init_count,
    const var *init_values
);
s32   Acknex_RegisterSymbol(const char *name, s32 sym_type, void *obj_ptr, s32 flags);
void  Acknex_StrCatImpl(AcknexTypesSTRING *dst, const char *src, s32 length, s32 flags);

#endif /* K22_SCRIPT_WDL_PARSER_CORE_H */

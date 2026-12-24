#ifndef K22_SCRIPT_WDL_CODEGEN_CORE_H
#define K22_SCRIPT_WDL_CODEGEN_CORE_H

/* =========================================================================
 * WDL Function/Action Compiler, Statement Tokenizer & Branch Resolution
 * ========================================================================= */

#include "engine_globals.h"
#include "script/wdl_codegen_ops.h"
#include "script/wdl_parser_core.h"

#define K22_SCRIPT_BLOCK_STACK_CAP         64
#define K22_SCRIPT_BLOCK_STACK_LIMIT       62
#define K22_LABEL_NAME_MAX_LEN             0x3F
#define K22_FILENAME_MAX_LEN               0x1F
#define K22_LOCAL_VAR_MAX_COUNT            0x100
#define K22_LOCAL_ARRAY_MAX_INIT           0xC00
#define K22_BREAKPOINT_EXPR_MAX_BYTES      0x100
#define K22_COMPAT_COMMENT_HASH_LIMIT      0xC00
#define K22_FUNC_MAX_NAMED_PARAMS          4
#define K22_FUNC_PARAM_NAME_BUF_LEN        32
#define K22_SHIFT_BITS_MASK                0x1FU

#define K22_COMPILER_FLAG_SKIP_BODY        0x00000200U
#define K22_PARSER_STATE_TOP               0U
#define K22_PARSER_STATE_BLOCK             1U
#define K22_PARSER_STATE_FUNCTION          3U

#define K22_TOK_OP_ASSIGN_MEMBER           2
#define K22_TOK_LABEL_COLON                8U

#define WDL_KW_DESC_OP1                    0x00000001U
#define WDL_KW_DESC_OP2                    0x00000002U
#define WDL_KW_DESC_OP3                    0x00000004U
#define WDL_KW_DESC_ALT_MASK               0x00000008U
#define WDL_KW_DESC_NO_FIRST_FETCH         0x00000010U
#define WDL_KW_DESC_CHECK_READONLY         0x00000018U
#define WDL_KW_DESC_DEPRECATED             0x00000020U
#define WDL_KW_DESC_ENGINE_CALL            0x00000040U
#define WDL_KW_DESC_FILENAME_OPT           0x00000080U
#define WDL_KW_DESC_FILENAME_REQ           0x00000200U
#define WDL_KW_DESC_FILENAME_ANY           0x00000280U

#pragma pack(push, 4)

typedef struct K22WdlKeywordDef {
    const char  *name;
    u32          opcode;
    void       (*engine_fn)(void);
    u32          op1_type;
    u32          op2_type;
    u32          flags;
    const char  *default_op1;
    const char  *default_op2;
    const char  *default_op3;
    u32          op3_type;
} K22WdlKeywordDef;

#pragma pack(pop)

/* Functions implemented in script/wdl_codegen_core */
K22ScriptLabel    *CScriptCompiler_DefineScriptLabel(const char *name, K22ScriptInstruction **target_slot);
K22ScriptLabel    *CScriptCompiler_FindOrCreateScriptLabel(const char *name, K22ScriptInstruction **target_slot);
void               CScriptCompiler_ResolveScriptBranchTargets(K22ScriptFunction *func);
u32                CScriptCompiler_BeginScriptBlock(void);
u32                CScriptCompiler_EndScriptBlock(void);
K22ScriptFunction *CScriptCompiler_DeclareScriptFunction(const char *name);
void               CScriptCompiler_PurgeCompiledScriptFunctions(void);
K22ScriptFunction *CScriptCompiler_FindScriptFunctionByName(const char *name);
s32                CScriptCompiler_EmitFilenameOperandInstruction(u32 opcode, s32 token_type, s32 flag);
s32                CScriptCompiler_CompileWDLKeywordStatement(const K22WdlKeywordDef *keyword_def);
s32                CScriptCompiler_CompileWDLFunctionBodyStatement(void);
u32                CScriptCompiler_BeginScriptFunctionDefinition(s32 is_starter);
s32                CScriptCompiler_CompileWDLFunctionOrActionHeader(s32 has_default_name);
s32                CScriptCompiler_ParseDefaultExpressionArgument(void);
void               CScriptCompiler_EmitParserWarning(const char *macro_name);
u32                CScriptCompiler_TokenizeNextWDLStatement(void);
void               CScriptCompiler_SkipPreprocessorConditionalBlock(void);
u32                CScriptCompiler_SkipRemainingStatementParameters(void);

/* Cross-module declarations used by wdl_codegen_core */
extern char *g_script_ifdef_skip_tag;

void    CRenderEngine_FreeRenderQueues(void);
void    Acknex_PurgeLinkedListByNextOffset(void *head_ptr, s32 next_offset);
void    Acknex_FreeLinkedListNodes(void *head);
void    CScriptCompiler_PurgeLocalMacros(void);
u32     CScriptCompiler_DefineMacro(const char *name, const char *value, s32 kind);
s32     CScriptCompiler_ParseInstructionFirstOperand(u32 type_mask);
s32     CScriptCompiler_ParseInstructionSecondOperand(u32 type_mask);
s32     CScriptCompiler_ParseInstructionThirdOperand(u32 type_mask, const char *token);
void    CScriptJit_CopyCompiledBytecode(void *dst);
void    CScriptJit_ResetExpressionBuffer(void);
void   *CAssetLoader_CreateBmapFromResource(const char *filename);
AcknexTypesSTRING *CScriptCompiler_ParseStringLiteralOrReference(void);
void    AcknexApi_Remove(void);
void    AcknexApi_Sonar(void);
s32     CAudioMgr_PlaySoundOrPlayLoop(AcknexTypesSOUND *sound, s32 volume, s32 handle, s32 pan, u32 flags);
void    CAudioMgr_StopSoundImpl(s32 handle);
void    Acknex_ExecImpl(void);
u32     Acknex_ParseWDLScriptBufferDeclarations(void *script_buf, s32 flags);

#endif /* K22_SCRIPT_WDL_CODEGEN_CORE_H */

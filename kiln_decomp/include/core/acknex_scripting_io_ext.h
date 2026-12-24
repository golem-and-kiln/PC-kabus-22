#ifndef K22_CORE_ACKNEX_SCRIPTING_IO_EXT_H
#define K22_CORE_ACKNEX_SCRIPTING_IO_EXT_H

/* =========================================================================
 * Extended Scripting, WDL Declaration Parser, Engine Init & Contact Vector
 * ========================================================================= */

#include "engine_globals.h"
#include "core/acknex_runtime_core.h"
#include "script/wdl_parser_core.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#define K22_THISCALL __thiscall
#else
#define K22_FASTCALL
#define K22_THISCALL
#endif

/* Script compilation, initialization & parser flags */
#define K22_SCR_MODE_WDL_SOURCE         0x00000001U
#define K22_SCR_MODE_COMPILED_MASK      0x00000003U
#define K22_SCR_MODE_STARTER_BIT        0x00000004U
#define K22_FUNC_DEF_EXTERN_BIT         0x00000001U

#define K22_VAR_FLAG_DEFAULT            0x02000000U
#define K22_STR_STATIC_BUF_BIT          0x00000004
#ifndef K22_HANDLE_INDEX_MASK
#define K22_HANDLE_INDEX_MASK           0x000FFFFFU
#endif

#define K22_PARSER_STATE_TOP            0U
#define K22_PARSER_STATE_BLOCK          1U
#define K22_PARSER_FLAG_NO_INCLUDE      0x00000002U
#define K22_PARSER_FLAG_INLINE_EXPR     0x00000004U
#define K22_PARSER_FLAG_ABORTED         0x00000008U

#define K22_WDL_MAX_DIR_LEN             0x7FU
#define K22_WDL_MAX_INCLUDE_LEN         0x20U
#define K22_WDL_IFDEF_STACK_SIZE        64

#define K22_ERR_DLL_OPEN_FAULT          0x05F1
#define K22_ERR_ENGINE_ABORT_EXIT       0x012F
#define K22_ERR_LOW_MEMORY_THRESHOLD    0x4000U

#define K22_VEC20_MAX_COUNT             0x0CCCCCCCU
#define K22_D3D_CAPS_SHADER_MASK_LO     0x000000FFU
#define K22_D3D_CAPS_SHADER_MASK_HI     0x0000FF00U
#define K22_D3D_CAPS_DEV_HWRASTER       0x00080000U
#define K22_D3D_CAPS_DEV_TNL            0x00010000U
#define K22_D3D_CAPS_DEV_PURE           0x00100000U
#define K22_D3D_CAPS_RASTER_WBUFFER     0x00000200U
#define K22_D3D_CAPS_FILTER_MIP         0x00004000U
#define K22_D3D_CAPS_CUBE_FILTER        0x00020000U
#define K22_D3D_CAPS_TEX_PERSP          0x00000100U
#define K22_D3D_CAPS_TEX_CUBEMAP        0x00020000U
#define K22_D3D_CAPS_STENCIL_TWOSIDED   0x00000040U
#define K22_D3D_CAPS_TEXOP_MODULATE2X   0x00000010U
#define K22_D3D_CAPS_TEXOP_ADD          0x00000040U
#define K22_D3D_CAPS_TEXOP_BUMP         0x00000200U

#define K22_BSP_CAPS_MULTITEX_OK        0x00000001U
#define K22_BSP_CAPS_MODULATE2X         0x00000008U
#define K22_BSP_CAPS_DOT3_OR_SIGNED     0x00000010U
#define K22_BSP_CAPS_ADD                0x00000020U
#define K22_BSP_CAPS_MIPFILTER          0x00000040U
#define K22_BSP_CAPS_PERSPECTIVE        0x00000080U
#define K22_BSP_CAPS_CUBEFILTER         0x00000100U
#define K22_BSP_CAPS_CUBEMAP            0x00000200U
#define K22_BSP_CAPS_HW_TNL             0x00000400U
#define K22_BSP_CAPS_PURE_TNL           0x00000800U
#define K22_BSP_CAPS_TWOSIDED           0x00001000U

#define K22_MIN_TEX_SIZE_INIT           8U
#define K22_TEX_LIMIT_MIN               256
#define K22_TEX_LIMIT_SW_MAX            1024
#define K22_TEX_LIMIT_HW_MAX            4096

#define K22_DEV_MASK_MOUSE              0x01U
#define K22_DEV_MASK_JOYSTICK           0x02U
#define K22_TIMER_CMD_GETAPPTIME        5
#define K22_TIMER_CMD_START             1
#define K22_NET_MODE_SERVER             1
#define K22_NET_MODE_CLIENT             2

/* Shared cross-module globals present in symbol_addrs.txt */
extern s32  g_render_freeze_flag;
extern s32  g_video_total_mem_kb;
extern s32  g_video_free_mem_kb;
extern var *g_ack_d3d_texfree;
extern s32  g_screen_width_px;
extern s32  g_screen_height_px;

typedef s32 (*K22WdlParserCallback)(void);

#pragma pack(push, 4)

typedef struct K22ScriptFuncDefNode {
    u32                          reserved_00;
    struct K22ScriptFuncDefNode *next;
    const char                  *name;
    void                        *code_ptr;
    u32                          reserved_10[3];
    u32                          flags;
} K22ScriptFuncDefNode;

typedef struct AcknexScriptingIoK22ContactVector20 {
    u32                 reserved_00;
    K22ContactRecord20 *first;
    K22ContactRecord20 *last;
    K22ContactRecord20 *end;
} AcknexScriptingIoK22ContactVector20;

typedef struct K22ScriptVarObj {
    char                   *name;
    var                     vec[3];
    struct K22ScriptVarObj *next;
    u32                     flags;
} K22ScriptVarObj;

typedef struct K22ScriptArrayObj {
    u32                       flags_and_id;
    struct K22ScriptArrayObj *next;
    char                     *name;
    var                       count_var;
    var                       data[1];
} K22ScriptArrayObj;

typedef struct K22D3dCaps9Full {
    u8  pad_0x00[0x1C];
    u32 dev_caps;
    u32 primitive_misc_caps;
    u32 texture_caps;
    u32 pad_0x28;
    u32 raster_caps;
    u32 pad_0x30[3];
    u32 texture_filter_caps;
    u32 cube_texture_filter_caps;
    u32 pad_0x44[5];
    u32 max_texture_width;
    u32 max_texture_height;
    u32 pad_0x60[10];
    u32 stencil_caps;
    u32 pad_0x8c;
    u32 texture_op_caps;
    u32 pad_0x94;
    u32 max_simultaneous_textures;
    u32 pad_0x9c;
    u32 max_active_lights;
    u32 pad_0xa4[3];
    f32 max_point_size;
    u32 max_vertex_blend_matrices;
    u32 max_vertex_blend_matrix_index;
    u32 pad_0xbc[2];
    u32 vertex_shader_version;
    u32 pad_0xc8;
    u32 pixel_shader_version;
} K22D3dCaps9Full;

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct K22AcknexAppDescView {
    u8          pad_0x000[0x354];
    const char *adapter_description;
} K22AcknexAppDescView;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFuncDefNode, next) == 0x04, "K22ScriptFuncDefNode.next mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFuncDefNode, code_ptr) == 0x0C, "K22ScriptFuncDefNode.code_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptFuncDefNode, flags) == 0x1C, "K22ScriptFuncDefNode.flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(AcknexScriptingIoK22ContactVector20) == 0x10, "K22ContactVector20 must be 16 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptVarObj, vec) == 0x04, "K22ScriptVarObj.vec mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ScriptArrayObj, data) == 0x10, "K22ScriptArrayObj.data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dCaps9Full, dev_caps) == 0x1C, "K22D3dCaps9Full.dev_caps mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dCaps9Full, max_point_size) == 0xB0, "K22D3dCaps9Full.max_point_size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dCaps9Full, pixel_shader_version) == 0xCC, "K22D3dCaps9Full.pixel_shader_version mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppDescView, adapter_description) == 0x354, "K22AcknexAppDescView.adapter_description mismatch");

/* Cross-module engine and CRT prototypes (verified in symbol_addrs.txt) */
void *crt_operator_new(u32 size_bytes);
s32   crt_proc_005b9a45(const char *path);
void  CRT_ThrowVectorTooLong(void);

u32   K22_THISCALL Acknex_GetContactVectorElementCount(const AcknexScriptingIoK22ContactVector20 *vec);
K22ContactRecord20 *Acknex_FillContactArrayCountAndAdvance(K22ContactRecord20 *dst, u32 count, const K22ContactRecord20 *src);
void  Acknex_CopyBackward20ByteElements(const K22ContactRecord20 *first, const K22ContactRecord20 *last, K22ContactRecord20 *dst_end);
void *Acknex_EngineAllocAligned(u32 size_bytes);
void  Acknex_SendLogMessage(const char *fmt, ...);
K22SymbolEntry *Acknex_FindSymbolByType(const char *name, s32 expected_type);
s32   Acknex_RemoveSymbol(const char *name, s32 free_obj);
void  Acknex_SetScriptSourceBuffer(char *source);
void  Acknex_SetScriptParserCallbacks(void);
u32   CScriptCompiler_TokenizeNextWDLStatement(void);
u32   CScriptCompiler_EvaluateWDLPreprocessorDirective(u8 **cond_stack_ptr, u8 *cond_stack_base);
u32   CScriptCompiler_SkipRemainingStatementParameters(void);
s32   CScriptCompiler_ParseDefaultExpressionArgument(void);
void  CScriptCompiler_EmitParserWarning(const char *macro_name);
s32   Acknex_UpdateImpl(const char *filename);
void  Acknex_AddFolderOrAddResource(const char *path, s32 is_resource);
s32   Acknex_VerifyEngineFileIntegrity(s32 skip_check);
u32   Acknex_VerifyGameDataLicenseKey(const char *filepath);
const char *CAudioMgr_GetSoundMixerConfigGlobal(void);
void  CAcknexApp_UpdateClientDimensions(void);
u32   Acknex_InitMouseKeyboardAndJoystickInput(u32 *device_flags);
u32   Acknex_UpdateKeyboardAndMovementAxes(void);
void  Acknex_InitScriptTokenizer(void);
void  Acknex_ResetInputBuffers(void);
void  Acknex_UpdateVideoModeEngineVars(void);
f32   Acknex_TimerImpl(s32 timer_cmd);
void  CWorldEntityMgr_InitNetworkSubsystem(void);
void  Acknex_RegisterBuiltinColorVariables(void);
s32   Acknex_ResetRenderTargetMetrics(void);
s32   Acknex_RegisterBuiltinEngineSkillSymbols(void);
u32   Acknex_LoadDefaultInternalScript(void);
void  Acknex_InitBuiltinDefaultMaterials(void);
u32   CDPlayNetMgr_InitMultiplayerServerOrClientSession(void);
void  Acknex_FreeEngineResources(s32 exit_code);
void  Acknex_AutoLoadPluginDllDirectory(void);
void  Acknex_RegisterBuiltinEngineMapAndEntitySymbols(void);
s32   Acknex_ShutdownEngineOnError(const char *msg);
void  K22_FASTCALL Acknex_LogIntegerWarning(const char *macro_name, s32 value);
void  Acknex_AllocateRenderQueues(void);
void  Acknex_CopyPathAndStripExtension(const char *src_path, char *dst_path);
void  Acknex_LoadSystemFontAndSprite(void);
void  CWorldEntityMgr_BroadcastSessionJoined(void);
void  Acknex_LoadAckportPlugin(void);
void  Acknex_UpdateMouseButtonsAndDispatchEvents(void);
void  Acknex_ResetTextOverlayState(void);
void  Acknex_QueryGlobalMemoryStatus(
    SIZE_T *total_phys,
    SIZE_T *avail_phys,
    SIZE_T *total_combined,
    SIZE_T *avail_combined,
    DWORD *mem_load
);

/* Module functions (core/acknex_scripting_io_ext) */
void  Acknex_ValidateScriptFunctionDefinitions(void);
void  Acknex_ResetScriptParserState(void);
s32   Acknex_ParseVarInitializers(u32 var_flags);
void  Acknex_InsertStruct20VectorRange(
    AcknexScriptingIoK22ContactVector20 *vec,
    K22ContactRecord20 *pos,
    u32 count,
    const K22ContactRecord20 *value
);
void  Acknex_PurgeAllStringSymbols(void);
void  Acknex_PurgeAllVarSymbols(void);
s32   Acknex_DefineGlobalScriptVarOrArray(
    const char *name,
    s32 count,
    u32 flags,
    s32 init_count,
    const var *init_values
);
u32   Acknex_ParseWDLScriptBufferDeclarations(void *script_buf, s32 flags);
s32   Acknex_InitializeEngineAndCompileScripts(void);
void *Acknex_CatchDllOpen(const char *dll_path);
void  Acknex_BuildVarIndexLookupTable(void);
void  Acknex_UpdateMousePositionAndHitTest(void);
void  Acknex_StrCatImpl(AcknexTypesSTRING *dst, const char *src, s32 length, s32 flags);
void  Acknex_RegisterBuiltinSystemStrings(void);

#endif /* K22_CORE_ACKNEX_SCRIPTING_IO_EXT_H */

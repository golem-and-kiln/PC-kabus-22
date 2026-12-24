#ifndef K22_CORE_ACKNEX_RUNTIME_EXT_H
#define K22_CORE_ACKNEX_RUNTIME_EXT_H

/* =========================================================================
 * Extended Core Acknex Runtime: Polygon Clipping, Error/Log Dispatch & VM Support
 * ========================================================================= */

#include "engine_globals.h"
#include "core/acknex_runtime_ops.h"
#include "core/acknex_runtime_core.h"

#define K22_CLIP_VERT_CAPACITY         24
#define K22_PURGE_STD_SYMBOLS_MASK     0x00000008U
#define K22_PURGE_EXT_SYMBOLS_MASK     0x00000100U
#define K22_PURGE_SYM_FREE_FLAG        1U
#define K22_SKIP_WAIT_QUEUE_FLAG       0x02U
#define K22_WM_LOG_MESSAGE             0x1516U
#define K22_APP_FLAG_NO_LOG_WINDOW     0x00004000U
#define K22_BUILTIN_SKILL_ANCHOR_OFF   3
#define K22_MACRO_KIND_CONST_BYTE      1U

#pragma pack(push, 4)

typedef struct K22ClipVertex5f {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
} K22ClipVertex5f;

typedef struct K22BuiltinSkillDesc {
    const char *name;
    u32       **target_ptr;
    u32         init_x;
    u32         init_y;
    u32         init_z;
    u32         flags;
} K22BuiltinSkillDesc;

typedef struct K22ExtMacroNode {
    struct K22ExtMacroNode *next;
    char                   *name;
    char                   *value;
    s32                     token_type;
    u8                      kind_flag;
    u8                      pad_11[3];
    char                    inline_name[1];
} K22ExtMacroNode;

typedef struct K22ExtVmScriptFunc {
    AcknexTypesC_LINK  link;
    void   *entry_ip;
    void   *target_ptr;
    u32     reserved_14;
    u32     reserved_18;
    u32     flags;
    s32     param_count;
} K22ExtVmScriptFunc;

typedef struct K22ExtVmThread {
    struct K22ExtVmThread *next;
    K22ExtVmScriptFunc    *func;
    s32                    wait_ticks;
    void                  *resume_ip;
    void                  *prev_ip;
    AcknexTypesENTITY                *my_entity;
    AcknexTypesENTITY                *you_entity;
    var                    call_param1;
    var                    call_param2;
    var                    call_param3;
    var                    call_param4;
    AcknexTypesVECTOR                 locals[1];
} K22ExtVmThread;

#pragma pack(pop)

typedef struct K22D3dxLostCom K22D3dxLostCom;
typedef struct K22D3dxLostComVtbl {
    void *reserved_00[16];
    s32  (K22_COM_CALL *OnLostDevice)(K22D3dxLostCom *self);
} K22D3dxLostComVtbl;

struct K22D3dxLostCom {
    const K22D3dxLostComVtbl *lpVtbl;
};

K22_ASSERT_X86_LAYOUT(sizeof(K22ClipVertex5f) == 0x14, "K22ClipVertex5f must be 20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BuiltinSkillDesc) == 0x18, "K22BuiltinSkillDesc must be 24 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtMacroNode, value) == 0x08, "K22ExtMacroNode.value mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtMacroNode, kind_flag) == 0x10, "K22ExtMacroNode.kind_flag mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtVmScriptFunc, param_count) == 0x20, "K22ExtVmScriptFunc.param_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ExtVmThread, locals) == 0x2C, "K22ExtVmThread.locals mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dxLostComVtbl, OnLostDevice) == 0x40, "K22D3dxLostCom.OnLostDevice mismatch");

extern s32 g_render_freeze_flag;

/* Cross-module engine prototypes */
void  Acknex_DestructBaseComObject(void *self);
void  CDPlayNetMgr_StopDirectPlayServer(K22DPlayServerMgr *server);
void  CDPlayNetMgr_CloseSession(K22DPlayClientMgr *client);
void  CWorldEntityMgr_WriteNetBufferBytes(void *net_buf, const void *data, u32 byte_count);
void  Acknex_SetLastErrorString(const char *msg);
void  Acknex_FatalErrorAbort(u32 err_code, u32 err_subcode, u32 err_extra);
void  Acknex_PumpPendingWindowsMessages(void);
void  CRenderEngine_BroadcastDeviceLost(void);
void  CRenderEngine_BroadcastDeviceStateChange(s32 state);
u32   CCScriptVM_ExecuteFunction(u32 func_ptr);
u8   *Acknex_Thunk_FileLoadImpl(const char *filename, u32 *out_size);
u32   Acknex_ParseWDLScriptBufferDeclarations(void *script_buf, s32 flags);
void  CBspCollisionTree_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
s32   Acknex_RegisterSkillSymbol(const char *name);
void  CScriptCompiler_ExportEngineVariablePointers(u32 **out_ptrs);
void  CScriptCompiler_ExportCompilerVariablePointers(u32 **out_ptrs);

/* Module functions */
s32                 Acknex_ClipPolygonVerticesAgainstPlane(s32 vert_count, const K22Plane *plane);
void               *Acknex_ScalarDeletingDtor_BaseComObject(void *self, u8 flags);
void                Acknex_CloseActiveSession(void);
void                Acknex_YieldCpuWhenIdle(void);
void                Acknex_FreeLinkedListNodes(void *head);
void                Acknex_Thunk_WriteNetBufferBytes(void *net_buf, const char *text);
void                Acknex_PurgeLinkedListByNextOffset(void *head_ptr, s32 next_offset);
K22ContactRecord20 *Acknex_FillContactArrayCountAndAdvance(K22ContactRecord20 *dst, u32 count, const K22ContactRecord20 *src);
void                Acknex_FreeExpressionBuffer(void);
void                Acknex_ErrorDispatch_Error(s32 error_code, const char *detail_a, s32 detail_b);
void                Acknex_PurgeBucketSymbols(K22CoreSymbolEntry **bucket_head, u32 purge_flags);
s32                 Acknex_HandleDirect3DDeviceLost(CAcknexApp *self);
s32                 Acknex_UpdateImpl(const char *filename);
void                Acknex_SendLogMessage(const char *fmt, ...);
void                Acknex_FreeMacroDefinitions(s32 free_all);
u32                 Acknex_WaitOrWaitt(
    K22ExtVmScriptFunc *func,
    void               *resume_ip,
    void               *prev_ip,
    s32                 wait_ticks,
    AcknexTypesENTITY             *my_entity,
    AcknexTypesENTITY             *you_entity,
    var                 param1,
    var                 param2,
    var                 param3,
    var                 param4
);
u32                 Acknex_VecRotateImpl(AcknexTypesVECTOR *vec, const AcknexTypesANGLE *ang);
s32                 Acknex_RegisterBuiltinEngineSkillSymbols(void);

#endif /* K22_CORE_ACKNEX_RUNTIME_EXT_H */

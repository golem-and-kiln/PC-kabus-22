#ifndef K22_CORE_ACKNEX_SCRIPTING_IO_OPS_H
#define K22_CORE_ACKNEX_SCRIPTING_IO_OPS_H

/* =========================================================================
 * Scripting I/O, Input Init/Axes, Error Formatting, Timer & DLL Loader Ops
 * ========================================================================= */

#include "engine_globals.h"
#include "core/acknex_scripting_io_core.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif

#define K22_INPUT_SCAN_DWORDS          32
#define K22_INPUT_VAR_DWORDS           128
#define K22_TOKENIZER_TABLE_DWORDS     64
#define K22_TOKENIZER_TABLE_BYTES      256

#define K22_ERR_FMT_ENABLED            0x01U
#define K22_ERR_FMT_INT_FLAG           0x08U
#define K22_ERR_FMT_STR_FLAG           0x10U
#define K22_ERR_FMT_ALT_TARGET         0x80U

#define K22_DEV_MASK_MOUSE             0x01U
#define K22_DEV_MASK_JOYSTICK          0x02U

#define K22_D3D_MODE_NONE              0
#define K22_D3D_MODE_SOFTWARE          1
#define K22_D3D_MODE_HARDWARE          2
#define K22_D3D_MODE_TNL               3
#define K22_D3D_CAPS_HW_BIT            0x01U
#define K22_D3D_CAPS_MIPMAP_BIT        0x40U

#define K22_DLL_API_A6_MAX_VER         0x277
#define K22_DLL_API_A5_MAX_VER         0x200

#define K22_TIMER_CMD_RESET            0
#define K22_TIMER_CMD_START            1
#define K22_TIMER_CMD_STOP             2
#define K22_TIMER_CMD_ADVANCE          3
#define K22_TIMER_CMD_GETABSOLUTETIME  4
#define K22_TIMER_CMD_GETAPPTIME       5
#define K22_TIMER_CMD_GETELAPSEDTIME   6
#define K22_TIMER_ADVANCE_SEC          0.10000000149011612
#define K22_TIMER_MS_TO_SEC            0.001
#define K22_TIMER_QPC_ADVANCE_DIV      10

#pragma pack(push, 4)

typedef struct K22VideoModeDims {
    s32 width;
    s32 height;
} K22VideoModeDims;

typedef struct K22EntityThunkSlots {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x338];
    void  *owned_ptrs[4];
} K22EntityThunkSlots;

typedef struct K22DoubleTriMeshBuffer {
    u32  header;
    f64 *vertices;
} K22DoubleTriMeshBuffer;

typedef struct K22PhysicsTriMeshSource K22PhysicsTriMeshSource;

typedef struct K22PhysicsTriMeshVtbl {
    void             *pad_0x00[21];
    const K22Vec3f *(K22_THISCALL *get_origin)(K22PhysicsTriMeshSource *self);
    void             *pad_0x58[9];
    s32              (K22_THISCALL *get_vertex_count)(K22PhysicsTriMeshSource *self);
    void             *pad_0x80[5];
    void             (K22_THISCALL *get_scale)(K22PhysicsTriMeshSource *self, K22Vec3f *out_scale);
    void             (K22_THISCALL *get_vertex)(K22PhysicsTriMeshSource *self, s32 index, K22Vec3f *out_vertex);
} K22PhysicsTriMeshVtbl;

struct K22PhysicsTriMeshSource {
    const K22PhysicsTriMeshVtbl *lpVtbl;
};

#pragma pack(pop)

#pragma pack(push, 8)

typedef struct K22QpcTimerState {
    f64 tgt_base_time;
    f64 tgt_last_lap_time;
    f64 tgt_stop_time;
    s64 qpc_base_time;
    s64 qpc_last_lap_time;
    s64 qpc_stop_time;
    s64 qpc_freq;
    s32 qpc_supported;
    s32 qpc_initialized;
} K22QpcTimerState;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22VideoModeDims) == 0x08, "K22VideoModeDims must be 8 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityThunkSlots, owned_ptrs) == 0x590, "K22EntityThunkSlots.owned_ptrs mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsTriMeshVtbl, get_origin) == 0x54, "K22PhysicsTriMeshVtbl.get_origin mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsTriMeshVtbl, get_vertex_count) == 0x7C, "K22PhysicsTriMeshVtbl.get_vertex_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsTriMeshVtbl, get_scale) == 0x94, "K22PhysicsTriMeshVtbl.get_scale mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysicsTriMeshVtbl, get_vertex) == 0x98, "K22PhysicsTriMeshVtbl.get_vertex mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22QpcTimerState) == 0x40, "K22QpcTimerState must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22QpcTimerState, qpc_base_time) == 0x18, "K22QpcTimerState.qpc_base_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22QpcTimerState, qpc_freq) == 0x30, "K22QpcTimerState.qpc_freq mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22QpcTimerState, qpc_initialized) == 0x3C, "K22QpcTimerState.qpc_initialized mismatch");

/* Shared cross-module globals (verified in symbol_addrs.txt) */
extern s32 g_diag_first_frame_pending;
extern u8  g_wrs_filename_xor_key;

/* Cross-module engine prototypes (verified in symbol_addrs.txt) */
char *Acknex_EnsureTrailingNewline(
    char **out_msg_a,
    char **out_msg_b,
    char *buf,
    u32 *remaining,
    u32 flags
);
s32   Acknex_GetFileLengthByPath(const char *filepath);
u32   Acknex_ValidateFileHeaderAndComputeKey(const char *filepath);
u32   CAcknexApp_InitWinMMJoystickDevices(void);
u32   CAcknexApp_SetJoystickBindings(
    s32 joy_index,
    u32 *out_x,
    u32 *out_y,
    u32 *out_z,
    u32 *out_r,
    u32 *out_u,
    u32 *out_v,
    u32 *out_pov,
    u8 *out_buttons
);
u32   CAcknexApp_GetJoystickRanges(
    s32 joy_index,
    u32 *out_x,
    u32 *out_y,
    u32 *out_z,
    u32 *out_r,
    u32 *out_u,
    u32 *out_v
);
u32   CAcknexApp_UpdateJoystickButtons(void);

/* Module functions (core/acknex_scripting_io_ops) */
void  Acknex_SetStringValue(AcknexTypesSTRING *str_obj, const char *text);
char *Acknex_AdvanceStringBuffer(
    char **out_msg_a,
    char **out_msg_b,
    char *buf,
    u32 *remaining,
    u32 flags
);
s32   Acknex_InitMouseMetricsAndCursor(void);
u32   Acknex_SetScriptSourceBuffer(char *source);
s32   Acknex_ComputeKeyboardAxisValue(s32 step, s32 pos_key, s32 cur_val, s32 neg_key);
void  Acknex_UnescapeStringInPlace(char *text);
void  Acknex_InitScriptTokenizer(void);
void  Acknex_ResetInputBuffers(void);
void  Acknex_UpdateVideoModeEngineVars(void);
u32   Acknex_DllOpenImpl(const char *dll_path);
void  Acknex_BuildPhysicsTriMeshVerticesDouble(
    K22PhysicsTriMeshSource *source,
    K22DoubleTriMeshBuffer *dst_mesh
);
f32   Acknex_TimerImpl(s32 timer_cmd);
void  Acknex_ClearAllKeyStates(void);
void  Acknex_Thunk_StrForNumImpl(AcknexTypesENTITY *entity);
void  Acknex_FreeScriptStructureList(void);
char *Acknex_FormatErrorMessageString(
    const char *fmt,
    char **out_msg_a,
    char **out_msg_b,
    s32 unused_param,
    s32 detail_val,
    u32 flags,
    char *buf,
    u32 *remaining
);
u32   Acknex_VerifyGameDataLicenseKey(const char *filepath);
u32   Acknex_InitMouseKeyboardAndJoystickInput(u32 *device_flags);

#endif /* K22_CORE_ACKNEX_SCRIPTING_IO_OPS_H */

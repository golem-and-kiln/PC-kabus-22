#ifndef K22_SCRIPT_VM_DISPATCH_CORE_H
#define K22_SCRIPT_VM_DISPATCH_CORE_H

/* =========================================================================
 * C-Script VM Ring Buffer Readers, Priority Queues & Function Call Dispatch
 * ========================================================================= */

#include "engine_globals.h"
#include "script/vm_runtime_core.h"
#include "script/vm_runtime_ops.h"
#include "vfs/acknex_save_io_core.h"

#define K22_RING_FLAG_UNDERFLOW        0x00000001U
#define K22_RING_FLAG_FULL             0x00000002U

#define K22_VM_FUNC_ID_MIN             0x11000001
#define K22_VM_FUNC_EXTERNAL           0x00000001U
#define K22_VM_FUNC_PRIORITY           0x00000002U

#define K22_PLUGIN_DLL_MAX             64
#define K22_KEY_SCAN_STATE_DWORDS      32

#define K22_INPUT_BIT_0                0x0001U
#define K22_INPUT_BIT_1                0x0002U
#define K22_INPUT_BIT_2                0x0004U
#define K22_INPUT_BIT_3                0x0008U
#define K22_INPUT_BIT_4                0x0010U
#define K22_INPUT_BIT_5                0x0020U
#define K22_INPUT_BIT_6                0x0040U
#define K22_INPUT_BIT_7                0x0080U
#define K22_INPUT_HI_BIT_0             0x0100U
#define K22_INPUT_HI_BIT_1             0x0200U
#define K22_INPUT_HI_BIT_2             0x0400U
#define K22_INPUT_HI_BIT_3             0x0800U
#define K22_INPUT_HI_BIT_5             0x2000U

#define K22_FLAG_CLEAR_BIT0            0xFEU
#define K22_FLAG_CLEAR_BIT1            0xFDU
#define K22_FLAG_CLEAR_BIT2            0xFBU
#define K22_FLAG_CLEAR_BIT3            0xF7U
#define K22_FLAG_CLEAR_BIT4            0xEFU
#define K22_FLAG_CLEAR_BIT5            0xDFU
#define K22_FLAG_CLEAR_BITS_1_3        0xF1U
#define K22_FLAG_CLEAR_BITS_3_4        0xE7U

#define K22_FLAG_ACTIVE_MASK_C         0x25U
#define K22_FLAG_ACTIVE_MASK_B         0x20U
#define K22_FLAG_ACTIVE_MASK_A         0x21U

#define K22_INPUT_RESULT_ACTIVE        0x0200U
#define K22_INPUT_RESULT_TRIGGERED     0x0208U

#define K22_ERR_NET_SYNC_TOKEN         0x057C
#define K22_VAR_NEG_ONE                (-1024)
#define K22_SMOOTH_SNAP_THRESH         0.75
#define K22_SMOOTH_DEADBAND            0.25f
#define K22_SMOOTH_LERP_FACTOR         0.01

typedef u32 (*K22VmExtProc0)(void);
typedef u32 (*K22VmExtProc4)(var p1, var p2, var p3, var p4);
typedef void (*K22VmLegacyCallback)(var p1, var p2);
typedef void (*K22VmVoidProc0)(void);
typedef void (*K22VmVoidProc1)(s32 p1);
typedef void (*K22VmVoidProc2)(s32 p1, s32 p2);
typedef void (*K22VmVoidProc3)(s32 p1, s32 p2, s32 p3);
typedef s32 (*K22VmRetProc0)(void);
typedef s32 (*K22VmRetProc1)(s32 p1);
typedef s32 (*K22VmRetProc2)(s32 p1, s32 p2);

#pragma pack(push, 4)

typedef struct K22VmRingBuffer {
    u8  *data;
    s32  capacity;
    s32  write_pos;
    s32  read_pos;
    s32  reserved_10;
    u32  flags;
} K22VmRingBuffer;

typedef struct K22VmVecNode {
    u32                  link_id;
    struct K22VmVecNode *next;
    u32                  reserved_08[2];
    AcknexTypesVECTOR               vec;
} K22VmVecNode;

typedef struct K22VmPriorityNode {
    u32                       reserved_00;
    struct K22VmPriorityNode *next;
    u32                       reserved_08[2];
    s32                       priority;
} K22VmPriorityNode;

typedef struct K22VmInstruction {
    struct K22VmInstruction *next;
    s32                      opcode;
    u32                      flags;
    union {
        struct K22VmInstruction *jump_target;
        u32                      byte_count;
        s32                      off1;
        s32                      val;
        void                    *ptr;
    } imm0;
    union {
        void       *fn_ptr;
        const void *src_ptr;
        s32         off2;
        u32         flags_ext;
        s32         val;
    } imm1;
    s32 *op1_ptr;
    s32  op1_off1;
    s32  op1_off2;
    s32 *op2_ptr;
    s32  op2_off1;
    s32  op2_off2;
    s32 *op3_ptr;
} K22VmInstruction;

typedef struct K22VmScriptFunc {
    AcknexTypesC_LINK            link;
    K22VmInstruction *entry_ip;
    union {
        K22VmInstruction *current_ip;
        void             *ext_proc;
    } target;
    u32               reserved_14;
    u32               reserved_18;
    u32               flags;
    s32               param_count;
} K22VmScriptFunc;

typedef struct K22VmThread {
    struct K22VmThread *next;
    K22VmScriptFunc    *func;
    s32                 wait_ticks;
    K22VmInstruction   *resume_ip;
    K22VmInstruction   *prev_ip;
    AcknexTypesENTITY             *my_entity;
    AcknexTypesENTITY             *you_entity;
    var                 call_param1;
    var                 call_param2;
    var                 call_param3;
    var                 call_param4;
    AcknexTypesVECTOR              locals[1];
} K22VmThread;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22VmRingBuffer) == 0x18, "K22VmRingBuffer must be 0x18 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmVecNode, vec) == 0x10, "K22VmVecNode.vec mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmPriorityNode, priority) == 0x10, "K22VmPriorityNode.priority mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22VmInstruction) == 0x30, "K22VmInstruction must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmScriptFunc, entry_ip) == 0x0C, "K22VmScriptFunc.entry_ip mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmScriptFunc, target) == 0x10, "K22VmScriptFunc.target mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmScriptFunc, flags) == 0x1C, "K22VmScriptFunc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmScriptFunc, param_count) == 0x20, "K22VmScriptFunc.param_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmThread, locals) == 0x2C, "K22VmThread.locals mismatch");

/* Globals missing from engine_globals.h (reported for centralization) */
extern const char *g_active_script_func_name;
extern u32         g_world_net_state_0c;
extern u32         g_world_net_state_10;
extern u32         g_world_net_state_14;
extern f32         g_smoothed_token_prev;
extern f64         g_sim_clock_seconds;

/* Module functions */
u32           CCScriptVM_NoOpStub(void);
AcknexTypesMATERIAL     *CCScriptVM_FindMaterialByLinkHandle(s32 link_handle);
void          CCScriptVM_PopulateNodeVectorList(AcknexTypesVECTOR *vecs, s32 count);
u8            CCScriptVM_ReadByteFromRingBuffer(void *net_stream);
void          CCScriptVM_InsertSortedByPriority(K22VmPriorityNode **list_head, K22VmPriorityNode *node);
void          CCScriptVM_WriteInputRingBuffer(const u8 *data, s32 count);
s32           CCScriptVM_ReadInt16(void *net_stream);
s32           CCScriptVM_ReadInt24(void *net_stream);
s32           CCScriptVM_ReadInt32(void *net_stream);
u32           CCScriptVM_ProcessInputBitmask(u32 mask);
f32           CCScriptVM_ReadFloat(void *net_stream);
void          CCScriptVM_ClearKeyboardScanStateArrays(void);
void          CCScriptVM_ResolveExternalFunction(K22VmScriptFunc *func);
void          CCScriptVM_PurgeAllEntities(void);
K22ScriptVar *CCScriptVM_ReadArrayValues(void *net_stream);
void          CCScriptVM_ParseSmoothedFloatToken(void);
u32           CCScriptVM_ScriptAngDiff(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *target_ang, const AcknexTypesVECTOR *unused_vec);
s32           CCScriptVM_DispatchFunctionCall(void *callback);

/* Cross-module engine prototypes */
void Acknex_CopyWaypointVectors(AcknexTypesVECTOR *vecs, s32 count);
void Acknex_SetKeyboardRingBufferEnabled(s32 enabled);
void CWorldEntityMgr_PurgeMarkedEntities(CRenderEngine *engine);
u32  Acknex_AngAddImpl(AcknexTypesVECTOR *ang1, const AcknexTypesVECTOR *ang2, s32 diff_flag);
s32  CCScriptVM_ExecuteScriptThreadInstructions(K22VmScriptFunc *func);

#endif /* K22_SCRIPT_VM_DISPATCH_CORE_H */

#ifndef K22_SCRIPT_VM_SCHEDULER_H
#define K22_SCRIPT_VM_SCHEDULER_H

/* =========================================================================
 * C-Script VM Cooperative Task Scheduler & Bytecode Thread Interpreter
 * ========================================================================= */

#include "engine_globals.h"
#include "script/vm_dispatch_core.h"
#include "script/vm_runtime_ops.h"

#define K22_VM_OP_ASSIGN               1
#define K22_VM_OP_COPY_ARGS            3
#define K22_VM_OP_CALL_RET             4
#define K22_VM_OP_BRANCH_FALSE         5
#define K22_VM_OP_JUMP_A               9
#define K22_VM_OP_JUMP_B               10
#define K22_VM_OP_TAIL_CALL            0x0B
#define K22_VM_OP_ENT_PLAYSOUND        0x0D
#define K22_VM_OP_SND_TUNE             0x11
#define K22_VM_OP_VIDEO_SWITCH         0x15
#define K22_VM_OP_INKEY                0x19
#define K22_VM_OP_LEVEL_SAVE_CMD       0x1A
#define K22_VM_OP_FILE_CPY             0x1B
#define K22_VM_OP_CANCEL_MY_TASKS      0x1C
#define K22_VM_OP_CANCEL_FUNC_TASKS    0x1D
#define K22_VM_OP_BMAP_FOR_SCREEN      0x1E
#define K22_VM_OP_ENT_CREATE           0x20
#define K22_VM_OP_ENT_MOVE             0x22
#define K22_VM_OP_ENT_MORPH            0x23
#define K22_VM_OP_ANG_DIFF             0x25
#define K22_VM_OP_EFFECT               0x26
#define K22_VM_OP_SCAN_ENTITY          0x27
#define K22_VM_OP_SCAN_PATH            0x28
#define K22_VM_OP_TRACE                0x29
#define K22_VM_OP_CHECK_CONTENT        0x2B
#define K22_VM_OP_CALL_VOID_0          0x2D
#define K22_VM_OP_CALL_VOID_1          0x2E
#define K22_VM_OP_CALL_RET_0           0x2F
#define K22_VM_OP_CALL_RET_1           0x30
#define K22_VM_OP_CALL_VOID_2          0x31
#define K22_VM_OP_CALL_RET_2           0x32
#define K22_VM_OP_CALL_VOID_3          0x33
#define K22_VM_OP_YIELD_WAIT           0x34
#define K22_VM_OP_SEND_SKILL           0x35
#define K22_VM_OP_SET_PRIORITY         0x38
#define K22_VM_OP_SET_VECTOR           0x39
#define K22_VM_OP_RETURN               0x3A

#define K22_VM_OP1_INDIRECT_1          0x00000001U
#define K22_VM_OP2_INDIRECT_1          0x00000002U
#define K22_VM_OP1_INDIRECT_2          0x00000004U
#define K22_VM_OP2_INDIRECT_2          0x00000008U
#define K22_VM_OP3_INDIRECT_2          0x00000010U
#define K22_VM_OP3_INDIRECT_1          0x00000020U

#define K22_VM_EXEC_BREAK_FLAG         0x00000001U
#define K22_VM_SAVE_SKIP_OP2_MASK      0x00000008U
#define K22_VM_SAVE_EXEC_MASK          0x00000031U
#define K22_VM_SAVE_ABORT_FLAG         0x00000040U

#define K22_ENT_MOVE_DEFAULT_FLAGS     0x00842A07U
#define K22_TRACE_DEFAULT_FLAGS        0x00000405U
#define K22_SCAN_ENTITY_MODE           0x00040000
#define K22_SCAN_PATH_MODE             0x00050000

#define K22_FREEZE_ENTITY_THRESHOLD    0x00000400
#define K22_FREEZE_ALL_THRESHOLD       0x00000800
#define K22_WAIT_TIME_CLAMP            0x00000400
#define K22_WAIT_STRING_HANDLE_MASK    0xFFF00000U
#define K22_WAIT_STRING_HANDLE_TAG     0x04000000U

typedef u32 (*K22VmExtProc1)(s32 p1);

/* Module functions */
void    CCScriptVM_CancelTasksByFunction(K22VmScriptFunc *func);
void    CCScriptVM_PushThreadStackFrame(void);
u32     CCScriptVM_CancelTasksForObject(void *target_obj, s32 clear_you);
AcknexTypesSTRING *CCScriptVM_ExecuteEntityAction(void *net_stream);
void    CCScriptVM_ResumeTask(void);
u32     CCScriptVM_WaitTicks(K22VmScriptFunc *func);
u32     CCScriptVM_WaitTicksWithContext(K22VmScriptFunc *func, AcknexTypesENTITY *my_entity, AcknexTypesENTITY *you_entity);
u32     CCScriptVM_ExecuteFunction(u32 func_ptr);
void    CCScriptVM_UpdateScheduler(void);
s32     CCScriptVM_ExecuteScriptThreadInstructions(K22VmScriptFunc *func);

/* Cross-module engine prototypes */
AcknexTypesSTRING     *Acknex_FindScriptStringById(u32 id);
const char *CWorldEntityMgr_ReadNetBufferString(void *net_stream);
void        Acknex_SetStringValue(AcknexTypesSTRING *str_obj, const char *text);
u32         Acknex_WaitOrWaitt(
    K22VmScriptFunc  *func,
    K22VmInstruction *resume_ip,
    K22VmInstruction *prev_ip,
    s32               wait_ticks,
    AcknexTypesENTITY           *my_entity,
    AcknexTypesENTITY           *you_entity,
    var               param1,
    var               param2,
    var               param3,
    var               param4
);
s32         CAudioMgr_EntPlayloopOrEntPlaysound(AcknexTypesENTITY *entity, AcknexTypesSOUND *sound, var volume_or_range, s32 loop_flag);
s32         Acknex_SndTuneImpl(s32 handle, var volume, var balance, s32 unused_zero);
void        Acknex_VideoSetOrVideoSwitch(var mode, var depth, var screen, s32 unused_a, s32 unused_b);
u32         Acknex_ProcessPendingLevelAndSaveCommands(void);
s32         Acknex_FileDispatch_FileCpy(const char *base_name, var slot_num, s32 check_mode, const char *default_ext);
char       *Acknex_Thunk_strncpy(const char *src_name);
void        Acknex_BmapForScreenImpl(AcknexTypesBMAP *bmap, s32 pos_x, s32 pos_y);
AcknexTypesENTITY     *Acknex_EntCreateOrEntCreatelocal(const char *filename, const AcknexTypesVECTOR *pos, void *action_fn, s32 local_flag);
var         Acknex_EntMoveImpl(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *rel_dist, const AcknexTypesVECTOR *abs_dist);
var         Acknex_EntMorphOrEntMorphskin(const char *filename, AcknexTypesENTITY *entity, s32 morph_flag);
void        Acknex_EffectOrEffectLocal(void *effect_fn, s32 count, const AcknexTypesVECTOR *pos, const AcknexTypesVECTOR *vel, s32 local_flag);
var         Acknex_ScanEntityOrScanPath(const AcknexTypesVECTOR *pos, const AcknexTypesANGLE *ang, const AcknexTypesVECTOR *cone, s32 scan_mode);
var         Acknex_TraceImpl(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos);
var         CWorldEntityMgr_CheckPointContents(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *pos);
void        Acknex_SendSkillImpl(var *skill_ptr, s32 flags);

#endif /* K22_SCRIPT_VM_SCHEDULER_H */

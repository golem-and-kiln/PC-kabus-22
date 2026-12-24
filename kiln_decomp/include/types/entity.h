#ifndef K22_TYPES_ENTITY_H
#define K22_TYPES_ENTITY_H

/* =========================================================================
 * World Entity Manager & Script / Asset Container Types
 * ========================================================================= */

#include "acknex_types.h"
#include "types/math.h"

#pragma pack(push, 4)

typedef struct CWorldEntityMgr {
    AcknexTypesENTITY *first_entity;
    AcknexTypesENTITY *last_entity;
    s32     entity_count;
    void   *pool_head;
} CWorldEntityMgr;

typedef struct K22ScriptLabel {
    struct K22ScriptLabel *next;
    u8                     is_numeric;
    u8                     pad_0x0005[3];
    const char            *name;
    s32                    value;
} K22ScriptLabel;

typedef struct K22ScriptExprNode {
    s32                       op_kind;
    s32                       value;
    struct K22ScriptExprNode *left;
    struct K22ScriptExprNode *right;
} K22ScriptExprNode;

typedef struct CScriptCompiler {
    K22ScriptLabel *label_head;
    s32             token_type;
    s32             expr_count;
} CScriptCompiler;

typedef struct CCScriptVM {
    void *active_task;
    void *task_queue_head;
    s32   vm_flags;
    s32   wait_ticks;
} CCScriptVM;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ScriptLabel) == 0x10, "K22ScriptLabel must be 16 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ScriptExprNode) == 0x10, "K22ScriptExprNode must be 16 bytes");

#endif /* K22_TYPES_ENTITY_H */

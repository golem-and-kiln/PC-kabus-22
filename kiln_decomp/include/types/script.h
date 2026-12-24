#ifndef K22_TYPES_SCRIPT_H
#define K22_TYPES_SCRIPT_H

/* =========================================================================
 * C-Script (.wdl) Bytecode, JIT & Virtual Machine Types
 * ========================================================================= */

#include "types/entity.h"

#pragma pack(push, 4)

typedef struct K22ScriptFuncEntry {
    char  *name;
    void  *code_ptr;
    s32    param_count;
    s32    flags;
} K22ScriptFuncEntry;

typedef struct K22ScriptThread {
    struct K22ScriptThread *next;
    void                   *func_ptr;
    s32                     pc;
    var                     wait_ticks;
    AcknexTypesENTITY                 *my_entity;
    AcknexTypesENTITY                 *you_entity;
} K22ScriptThread;

#pragma pack(pop)

#endif /* K22_TYPES_SCRIPT_H */

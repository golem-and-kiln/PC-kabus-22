#ifndef K22_CORE_ACKNEX_SCRIPTING_IO_CORE_H
#define K22_CORE_ACKNEX_SCRIPTING_IO_CORE_H

/* =========================================================================
 * Core Scripting, String/Handle Lookup, Keyboard Ring Buffer & Vector Helpers
 * ========================================================================= */

#include "engine_globals.h"

#define K22_HANDLE_INDEX_MASK          0x000FFFFFU
#define K22_TYPE_TABLE_SENTINEL        99
#define K22_THUNK_STRNCPY_MAX          0x80U
#define K22_INKEY_RING_SIZE            16
#define K22_INKEY_RING_MASK            0x0FU
#define K22_INKEY_CHAR_MASK            0xFFU
#define K22_LAST_ERROR_MAX_LEN         0x200U
#define K22_WDL_PARSER_STATE_UI_DEF    6U

/* Unexported internal WDL panel/text block parser callbacks */
#define K22_WDL_UI_STMT_CALLBACK_ADDR  ((void *)(uintptr_t)0x00418820U)
#define K22_WDL_UI_END_CALLBACK_ADDR   ((void *)(uintptr_t)0x00418770U)

#pragma pack(push, 4)

typedef struct K22BaseComObject {
    const void *const *vtable;
} K22BaseComObject;

typedef struct K22TypeDescriptor {
    s32         type_id;
    const char *name;
} K22TypeDescriptor;

typedef struct K22ModelFrameHeader {
    s32 byte_size;
} K22ModelFrameHeader;

typedef struct K22ModelFrameTable {
    u32 header;
    u32 first_frame_offset;
} K22ModelFrameTable;

typedef struct K22ModelAssetDesc {
    u8                        pad_0x00[0x30];
    const K22ModelFrameTable *frame_table;
    s32                       num_frames;
} K22ModelAssetDesc;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22TypeDescriptor) == 0x08, "K22TypeDescriptor must be 8 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelFrameTable, first_frame_offset) == 0x04, "K22ModelFrameTable.first_frame_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelAssetDesc, frame_table) == 0x30, "K22ModelAssetDesc.frame_table mismatch");

/* Shared engine globals and CRT helpers */
extern K22View *g_view_list_head;
void crt_CxxThrowException_8(void *exception_object, const void *throw_info);

/* Module functions (core/acknex_scripting_io_core) */
void        Acknex_DestructBaseComObject(K22BaseComObject *self);
char       *Acknex_ExecImpl(const AcknexTypesSTRING *str_obj);
void        Acknex_CatchInsertStruct20Vector(void *allocated_buf);
void        Acknex_ClearInputCaptureState(void);
f32         Acknex_VarToFloat(var fixed_val);
void       *Acknex_BusyWaitVarTicks(const K22ModelAssetDesc *asset, var frame_var);
char       *Acknex_Thunk_strncpy(const char *src_name);
u32         Acknex_StrForNumImpl(void *block);
char       *Acknex_Thunk_strrchr(const char *str);
void        Acknex_FlushKeyboardRingBuffer(void);
const char *Acknex_LookupTypeDescriptor(s32 type_id);
void        Acknex_SetScriptParserCallbacks(void);
void        Acknex_SetKeyboardRingBufferEnabled(s32 enabled);
AcknexTypesSTRING     *Acknex_FindScriptStringById(u32 handle_id);
K22View    *Acknex_FindScriptStructureById(u32 handle_id);
s32         Acknex_ReadInkeyCharFromBuffer(void);
K22Vec3f   *Acknex_VarVectorToFloatVector(K22Vec3f *out_vec, const AcknexTypesVECTOR *in_vec);
void        Acknex_SetLastErrorString(const char *msg);

#endif /* K22_CORE_ACKNEX_SCRIPTING_IO_CORE_H */

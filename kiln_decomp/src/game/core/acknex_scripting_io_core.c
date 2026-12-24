/* Core scripting runtime utilities: COM teardown, handle lookups, keyboard ring buffer, and vector/error helpers. */

#include "core/acknex_scripting_io_core.h"
#include <stdlib.h>
#include <string.h>

static const void *const s_base_com_object_vtbl[6] = {
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

/* Resets the base COM object vtable pointer during destruction. */
void Acknex_DestructBaseComObject(K22BaseComObject *self)
{
    self->vtable = s_base_com_object_vtbl;
}

/* Returns the underlying C character buffer of a STRING descriptor. */
char *Acknex_ExecImpl(const AcknexTypesSTRING *str_obj)
{
    return str_obj->chars;
}

/* Exception catch cleanup for 20-byte struct vector insert: frees buffer and rethrows. */
void Acknex_CatchInsertStruct20Vector(void *allocated_buf)
{
    free(allocated_buf);
    crt_CxxThrowException_8(NULL, NULL);
}

/* Clears the active mouse/input capture flag. */
void Acknex_ClearInputCaptureState(void)
{
    g_app_state_87 = 0U;
}

/* Converts a 22.10 fixed-point Acknex var into a single-precision float. */
f32 Acknex_VarToFloat(var fixed_val)
{
    return (f32)fixed_val / ACKNEX_FIXED_SCALE_F;
}

/* Advances through variable-length model frame records to locate the frame for frame_var. */
void *Acknex_BusyWaitVarTicks(const K22ModelAssetDesc *asset, var frame_var)
{
    const K22ModelFrameTable *table = asset->frame_table;
    const u8 *frame_cursor = (const u8 *)table + table->first_frame_offset;
    s32 step_count = (frame_var >> ACK_FIXED_SHIFT) - 1;

    while (step_count > 0) {
        const K22ModelFrameHeader *frame_hdr = (const K22ModelFrameHeader *)frame_cursor;
        frame_cursor += frame_hdr->byte_size;
        step_count -= 1;
    }
    return (void *)(uintptr_t)frame_cursor;
}

/* Copies up to 128 bytes of a name string into the global thunk staging buffer. */
char *Acknex_Thunk_strncpy(const char *src_name)
{
    char *dst_buf = (char *)&g_core_state_74;

    return strncpy(dst_buf, src_name, K22_THUNK_STRNCPY_MAX);
}

/* Frees an engine heap allocation and decrements the global allocation counter. */
u32 Acknex_StrForNumImpl(void *block)
{
    if (block != NULL) {
        g_ack_alloc_count -= 1;
        free(block);
    }
    return 0U;
}

/* Returns a pointer past the final '.' in str, or NULL if no extension separator exists. */
char *Acknex_Thunk_strrchr(const char *str)
{
    char *dot_pos = strrchr(str, '.');

    if (dot_pos == NULL) {
        return NULL;
    }
    return dot_pos + 1;
}

/* Clears the 16-entry keyboard character ring buffer and resets its read/write indices. */
void Acknex_FlushKeyboardRingBuffer(void)
{
    u32 *ring_buf = &g_app_state_167;
    s32 index;

    for (index = 0; index < K22_INKEY_RING_SIZE; index += 1) {
        ring_buf[index] = 0U;
    }
    g_app_state_169 = 0U;
    g_app_state_168 = 0U;
}

/* Looks up the display name for a WDL script object type ID in the type descriptor table. */
const char *Acknex_LookupTypeDescriptor(s32 type_id)
{
    const K22TypeDescriptor *entry = (const K22TypeDescriptor *)&g_core_state_4;

    while (entry->type_id != K22_TYPE_TABLE_SENTINEL) {
        if (entry->type_id == type_id) {
            return entry->name;
        }
        entry += 1;
    }
    return NULL;
}

/* Installs the UI block statement/end callbacks and latches the parser error counter. */
void Acknex_SetScriptParserCallbacks(void)
{
    g_scr_state_134 = g_scr_state_133;
    g_script_parser_warn_cb = (void *)(uintptr_t)K22_WDL_PARSER_STATE_UI_DEF;
    g_script_parser_err_cb = K22_WDL_UI_STMT_CALLBACK_ADDR;
    g_script_parser_diag_cb = K22_WDL_UI_END_CALLBACK_ADDR;
}

/* Flushes the keyboard ring buffer and enables or disables character capture. */
void Acknex_SetKeyboardRingBufferEnabled(s32 enabled)
{
    u32 *ring_buf = &g_app_state_167;
    s32 index;

    for (index = 0; index < K22_INKEY_RING_SIZE; index += 1) {
        ring_buf[index] = 0U;
    }
    g_app_state_169 = 0U;
    g_app_state_168 = 0U;
    g_app_state_166 = (enabled != 0) ? 1U : 0U;
}

/* Searches the registered STRING linked list for an entry matching the lower 20-bit handle ID. */
AcknexTypesSTRING *Acknex_FindScriptStringById(u32 handle_id)
{
    AcknexTypesSTRING *node;
    u32 target_id;

    if ((s32)handle_id < 1) {
        return NULL;
    }

    target_id = handle_id & K22_HANDLE_INDEX_MASK;
    for (node = (AcknexTypesSTRING *)(uintptr_t)g_scr_state_178;
         node != NULL;
         node = (AcknexTypesSTRING *)node->link.next) {
        if (((u32)node->link.index & K22_HANDLE_INDEX_MASK) == target_id) {
            return node;
        }
    }
    return NULL;
}

/* Searches the registered VIEW linked list for an entry matching the lower 20-bit handle ID. */
K22View *Acknex_FindScriptStructureById(u32 handle_id)
{
    K22View *view;
    u32 target_id;

    if ((s32)handle_id < 1) {
        return NULL;
    }

    target_id = handle_id & K22_HANDLE_INDEX_MASK;
    for (view = g_view_list_head;
         view != NULL;
         view = (K22View *)view->base.link.next) {
        if (((u32)view->base.link.index & K22_HANDLE_INDEX_MASK) == target_id) {
            return view;
        }
    }
    return NULL;
}

/* Pops the next ASCII or extended scan code byte from the keyboard input ring buffer. */
s32 Acknex_ReadInkeyCharFromBuffer(void)
{
    u32 read_idx = g_app_state_168;
    u32 *ring_buf = &g_app_state_167;
    u32 entry;

    if (read_idx == g_app_state_169) {
        return 0;
    }

    entry = ring_buf[read_idx];
    if ((entry & K22_INKEY_CHAR_MASK) == 0U) {
        ring_buf[read_idx] = (u32)((s32)entry >> 8);
        return 0;
    }

    g_app_state_168 = (u32)(((u8)read_idx + 1U) & K22_INKEY_RING_MASK);
    return (s32)(entry & K22_INKEY_CHAR_MASK);
}

/* Converts a 3-component fixed-point VECTOR into a 3-component float K22Vec3f and returns out_vec. */
K22Vec3f *Acknex_VarVectorToFloatVector(K22Vec3f *out_vec, const AcknexTypesVECTOR *in_vec)
{
    out_vec->x = (f32)in_vec->x / ACKNEX_FIXED_SCALE_F;
    out_vec->y = (f32)in_vec->y / ACKNEX_FIXED_SCALE_F;
    out_vec->z = (f32)in_vec->z / ACKNEX_FIXED_SCALE_F;
    return out_vec;
}

/* Copies up to 512 bytes of an error detail message into the global error string buffer. */
void Acknex_SetLastErrorString(const char *msg)
{
    size_t msg_len;
    char *err_buf = (char *)&g_core_state_165;

    if (msg == NULL) {
        return;
    }

    msg_len = strlen(msg);
    if (msg_len > K22_LAST_ERROR_MAX_LEN) {
        msg_len = K22_LAST_ERROR_MAX_LEN;
    }
    memcpy(err_buf, msg, msg_len);
    err_buf[msg_len] = '\0';
}

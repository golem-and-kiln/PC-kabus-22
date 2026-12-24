/* C-Script VM ring-buffer deserialization, priority list insertion, and function call dispatch. */

#include "script/vm_dispatch_core.h"

#include <math.h>
#include <string.h>

static s32 ring_has_four_bytes(K22VmRingBuffer *ring)
{
    s32 write_pos = ring->write_pos;
    s32 read_pos = ring->read_pos;

    if (write_pos >= read_pos) {
        if (write_pos < read_pos + 4) {
            return 0;
        }
        if (write_pos > read_pos) {
            return 1;
        }
    }
    if (ring->capacity + write_pos >= read_pos + 4) {
        return 1;
    }
    return 0;
}

static f32 u32_bits_to_f32(u32 bits)
{
    f32 value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

static u32 f32_to_u32_bits(f32 value)
{
    u32 bits;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

/* Returns zero as a placeholder callback stub. */
u32 CCScriptVM_NoOpStub(void)
{
    return 0U;
}

/* Finds a MATERIAL entry in the material linked list by its link handle index. */
AcknexTypesMATERIAL *CCScriptVM_FindMaterialByLinkHandle(s32 link_handle)
{
    AcknexTypesMATERIAL *material;

    if (link_handle <= 0) {
        return NULL;
    }
    for (material = (AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_52;
         material != NULL;
         material = (AcknexTypesMATERIAL *)material->link.next) {
        if (material->link.index == link_handle) {
            return material;
        }
    }
    return NULL;
}

/* Restores count saved parameter vectors into the global VM vector node list. */
void CCScriptVM_PopulateNodeVectorList(AcknexTypesVECTOR *vecs, s32 count)
{
    K22VmVecNode *node = (K22VmVecNode *)(uintptr_t)g_scr_state_177;
    s32 index;

    for (index = 0; index < count; ++index) {
        K22VmVecNode *next_node = node->next;

        node->vec = vecs[index];
        node = next_node;
    }
}

/* Reads a single byte from a circular bitstream buffer, flagging underflow when empty. */
u8 CCScriptVM_ReadByteFromRingBuffer(void *net_stream)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)net_stream;
    s32 read_pos = ring->read_pos;
    u8 byte_out;

    if (ring->write_pos == read_pos && (ring->flags & K22_RING_FLAG_FULL) == 0U) {
        ring->flags |= K22_RING_FLAG_UNDERFLOW;
        return 0U;
    }

    byte_out = ring->data[read_pos];
    read_pos += 1;
    ring->read_pos = (read_pos >= ring->capacity) ? 0 : read_pos;
    return byte_out;
}

/* Unlinks node if already queued and inserts it into list_head sorted by ascending priority. */
void CCScriptVM_InsertSortedByPriority(K22VmPriorityNode **list_head, K22VmPriorityNode *node)
{
    K22VmPriorityNode **cursor;

    if (list_head == NULL) {
        return;
    }

    cursor = list_head;
    while (*cursor != NULL) {
        if (*cursor == node) {
            *cursor = node->next;
            break;
        }
        cursor = &(*cursor)->next;
    }

    while (*list_head != NULL && node->priority > (*list_head)->priority) {
        list_head = &(*list_head)->next;
    }

    node->next = *list_head;
    *list_head = node;
}

/* Appends count bytes into the global VM incoming network ring buffer. */
void CCScriptVM_WriteInputRingBuffer(const u8 *data, s32 count)
{
    u8 *ring_data;
    s32 index;

    if (count <= 0) {
        return;
    }

    ring_data = *(u8 **)&g_cscript_vm;
    for (index = 0; index < count; ++index) {
        ring_data[g_ent_state_34] = data[index];
        g_ent_state_34 += 1U;
        if (g_ent_state_34 == g_ent_state_35) {
            g_ent_state_37 |= K22_RING_FLAG_FULL;
        }
        if ((s32)g_ent_state_33 <= (s32)g_ent_state_34) {
            g_ent_state_34 = 0U;
        }
    }
}

/* Reads a little-endian signed 16-bit integer from the circular bitstream buffer. */
s32 CCScriptVM_ReadInt16(void *net_stream)
{
    u32 byte0 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte1 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u16 combined = (u16)(byte0 | (byte1 << 8));

    return (s32)(s16)combined;
}

/* Reads a little-endian signed 24-bit integer from the circular bitstream buffer. */
s32 CCScriptVM_ReadInt24(void *net_stream)
{
    u32 byte0 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte1 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte2 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 packed = (byte0 << 8) | (byte1 << 16) | (byte2 << 24);

    return ((s32)packed) >> 8;
}

/* Reads a little-endian 32-bit integer from the circular bitstream buffer. */
s32 CCScriptVM_ReadInt32(void *net_stream)
{
    u32 byte0 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte1 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte2 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte3 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);

    return (s32)(byte0 | (byte1 << 8) | (byte2 << 16) | (byte3 << 24));
}

/* Clears acknowledged input/sync dirty flag bytes and returns the pending transmit mode mask. */
u32 CCScriptVM_ProcessInputBitmask(u32 mask)
{
    u8 *flags_a = (u8 *)&g_ent_state_38;
    u8 *flags_b = (u8 *)&g_ent_state_39;
    u8 *flags_c = (u8 *)&g_ent_state_67;

    if ((mask & K22_INPUT_BIT_0) != 0U) {
        *flags_c &= K22_FLAG_CLEAR_BIT0;
    }
    if ((mask & K22_INPUT_BIT_1) != 0U) {
        *flags_c &= K22_FLAG_CLEAR_BIT1;
    }
    if ((mask & K22_INPUT_BIT_2) != 0U) {
        *flags_b &= K22_FLAG_CLEAR_BIT0;
    }
    if ((mask & K22_INPUT_BIT_3) != 0U) {
        *flags_b &= K22_FLAG_CLEAR_BITS_1_3;
    }
    if ((mask & K22_INPUT_BIT_4) != 0U) {
        *flags_b &= K22_FLAG_CLEAR_BIT4;
    }
    if ((mask & K22_INPUT_BIT_5) != 0U) {
        *flags_c &= K22_FLAG_CLEAR_BIT2;
    }
    if ((mask & K22_INPUT_BIT_6) != 0U) {
        *flags_b &= K22_FLAG_CLEAR_BIT5;
        *flags_a &= K22_FLAG_CLEAR_BIT5;
    }
    if ((mask & K22_INPUT_BIT_7) != 0U) {
        *flags_c &= K22_FLAG_CLEAR_BITS_3_4;
    }
    if ((mask & K22_INPUT_HI_BIT_0) != 0U) {
        *flags_a &= K22_FLAG_CLEAR_BIT2;
    }
    if ((mask & K22_INPUT_HI_BIT_1) != 0U) {
        *flags_a &= K22_FLAG_CLEAR_BIT0;
    }
    if ((mask & K22_INPUT_HI_BIT_2) != 0U) {
        *flags_a &= K22_FLAG_CLEAR_BIT1;
    }
    if ((mask & K22_INPUT_HI_BIT_3) != 0U) {
        *flags_a &= K22_FLAG_CLEAR_BIT3;
    }
    if ((mask & K22_INPUT_HI_BIT_5) != 0U) {
        *flags_c &= K22_FLAG_CLEAR_BIT5;
    }

    if (*flags_c == 0U && *flags_b == 0U && *flags_a == 0U) {
        return 0U;
    }
    if ((*flags_c & K22_FLAG_ACTIVE_MASK_C) != 0U ||
        (*flags_b & K22_FLAG_ACTIVE_MASK_B) != 0U ||
        (*flags_a & K22_FLAG_ACTIVE_MASK_A) != 0U) {
        return K22_INPUT_RESULT_TRIGGERED;
    }
    return K22_INPUT_RESULT_ACTIVE;
}

/* Reads a little-endian 32-bit IEEE-754 float from the circular bitstream buffer. */
f32 CCScriptVM_ReadFloat(void *net_stream)
{
    u32 byte0 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte1 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte2 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);
    u32 byte3 = (u32)CCScriptVM_ReadByteFromRingBuffer(net_stream);

    return u32_bits_to_f32(byte0 | (byte1 << 8) | (byte2 << 16) | (byte3 << 24));
}

/* Enables the keyboard ring buffer and clears both scan-code state arrays. */
void CCScriptVM_ClearKeyboardScanStateArrays(void)
{
    u32 *scan_primary = &g_scr_state_181;
    u32 *scan_secondary = &g_scr_state_180;
    s32 index;

    Acknex_SetKeyboardRingBufferEnabled(1);
    for (index = 0; index < K22_KEY_SCAN_STATE_DWORDS; ++index) {
        scan_primary[index] = 0U;
    }
    for (index = 0; index < K22_KEY_SCAN_STATE_DWORDS; ++index) {
        scan_secondary[index] = 0U;
    }
}

/* Resolves an external plugin function address across the primary DLL and loaded plugin handles. */
void CCScriptVM_ResolveExternalFunction(K22VmScriptFunc *func)
{
    u32 *plugin_handles = &g_scr_state_130;
    void *resolved;
    s32 index;

    if (func->target.ext_proc != NULL) {
        return;
    }

    resolved = CCScriptVM_GetPluginProcAddressTracked(
        (void *)(uintptr_t)*g_ack_dll_handle,
        func->link.name,
        0
    );
    func->target.ext_proc = resolved;
    if (resolved != NULL) {
        return;
    }

    for (index = 0; index < K22_PLUGIN_DLL_MAX; ++index) {
        if (plugin_handles[index] == 0U) {
            return;
        }
        resolved = CCScriptVM_GetPluginProcAddressTracked(
            (void *)(uintptr_t)plugin_handles[index],
            func->link.name,
            0
        );
        func->target.ext_proc = resolved;
        if (resolved != NULL) {
            return;
        }
    }
}

/* Destroys all dynamic entities, purges marked pool nodes, and resets VM ring-buffer state. */
void CCScriptVM_PurgeAllEntities(void)
{
    AcknexTypesENTITY *entity;

    for (entity = g_pEntityListHead; entity != NULL; entity = (AcknexTypesENTITY *)entity->link.next) {
        if (entity->emask != 0) {
            CCScriptVM_DestroyEntity(entity, 0);
        }
    }

    CWorldEntityMgr_PurgeMarkedEntities(&g_render_engine);
    g_world_net_state_10 = 0U;
    g_world_net_state_0c = 0U;
    g_ent_state_51 = 0U;
    g_world_net_state_14 = 0U;
    g_ent_state_36 = 0U;
    g_ent_state_35 = 0U;
    g_ent_state_34 = 0U;
    g_ent_state_37 = 0U;
}

/* Deserializes a script array update packet from the circular bitstream buffer. */
K22ScriptVar *CCScriptVM_ReadArrayValues(void *net_stream)
{
    K22VmRingBuffer *ring = (K22VmRingBuffer *)net_stream;
    K22ScriptVar **script_var_table;
    K22ScriptVar *script_var;
    u32 array_id;
    s32 elem_count;
    s32 index;

    if (!ring_has_four_bytes(ring)) {
        ring->flags |= K22_RING_FLAG_UNDERFLOW;
        return NULL;
    }

    array_id = (u32)CCScriptVM_ReadInt16(ring);
    elem_count = CCScriptVM_ReadInt16(ring);
    script_var_table = (K22ScriptVar **)(uintptr_t)g_scr_state_179;
    script_var = script_var_table[array_id & K22_VAR_INDEX_MASK];

    if (script_var == NULL) {
        for (index = 0; index < elem_count; ++index) {
            CCScriptVM_ReadInt32(ring);
        }
        return NULL;
    }

    if (elem_count <= 0) {
        return NULL;
    }

    for (index = 0; index < elem_count; ++index) {
        if (!ring_has_four_bytes(ring)) {
            ring->flags |= K22_RING_FLAG_UNDERFLOW;
            return NULL;
        }
        script_var->data[index] = (var)CCScriptVM_ReadInt32(ring);
    }
    return script_var;
}

/* Reads a network clock-sync float token and smoothly interpolates or snaps the simulation clock. */
void CCScriptVM_ParseSmoothedFloatToken(void)
{
    u8 token_delim;
    f32 target_time;

    if (g_ent_state_34 == g_ent_state_35 && (g_ent_state_37 & K22_RING_FLAG_FULL) == 0U) {
        g_ent_state_37 |= K22_RING_FLAG_UNDERFLOW;
        token_delim = 0U;
    } else {
        const u8 *ring_data = *(const u8 **)&g_cscript_vm;
        token_delim = ring_data[g_ent_state_35];
        g_ent_state_35 += 1U;
        if ((s32)g_ent_state_33 <= (s32)g_ent_state_35) {
            g_ent_state_35 = 0U;
        }
    }

    g_smoothed_token_prev = u32_bits_to_f32(g_ent_state_53);
    target_time = CCScriptVM_ReadFloat(&g_cscript_vm);
    g_ent_state_53 = f32_to_u32_bits(target_time);

    if ((f64)target_time + K22_SMOOTH_SNAP_THRESH < g_sim_clock_seconds ||
        g_sim_clock_seconds < (f64)target_time - K22_SMOOTH_SNAP_THRESH) {
        g_sim_clock_seconds = (f64)target_time;
    } else {
        f32 delta = (f32)fabs((f64)(f32)(g_sim_clock_seconds - (f64)target_time));
        if (delta > K22_SMOOTH_DEADBAND) {
            g_sim_clock_seconds += ((f64)target_time - g_sim_clock_seconds) * K22_SMOOTH_LERP_FACTOR;
        }
    }

    if (token_delim != (u8)'\n') {
        Acknex_ErrorDispatch_Error(K22_ERR_NET_SYNC_TOKEN, NULL, 0);
    }
}

/* Computes angular difference between entity's orientation and target_ang via AngAddImpl. */
u32 CCScriptVM_ScriptAngDiff(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *target_ang, const AcknexTypesVECTOR *unused_vec)
{
    (void)unused_vec;
    if (entity == NULL || target_ang == NULL) {
        *g_ack_result = K22_VAR_NEG_ONE;
        return (u32)K22_VAR_NEG_ONE;
    }
    return Acknex_AngAddImpl((AcknexTypesVECTOR *)&entity->pan, target_ang, 1);
}

/* Dispatches a WDL script thread, external plugin function, or legacy C callback. */
s32 CCScriptVM_DispatchFunctionCall(void *callback)
{
    K22VmScriptFunc *func = (K22VmScriptFunc *)callback;
    u32 prev_my_ctx;
    u32 prev_you_ctx;
    s32 call_result = 0;

    if (func == NULL) {
        return 0;
    }

    if (func->link.index < K22_VM_FUNC_ID_MIN || func->link.index > (s32)g_scr_state_59) {
        ((K22VmLegacyCallback)callback)(*g_ack__arg1, *g_ack__arg2);
        return 0;
    }

    if ((func->flags & K22_VM_FUNC_EXTERNAL) != 0U) {
        CCScriptVM_ResolveExternalFunction(func);
        if (func->target.ext_proc != NULL) {
            g_scr_state_116 = 0U;
            g_active_script_func_name = func->link.name;
            return (s32)((K22VmExtProc4)func->target.ext_proc)(
                *g_ack__arg1, *g_ack__arg2, *g_ack__arg3, *g_ack__arg4);
        }
        return 0;
    }

    prev_my_ctx = g_bsp_state_4;
    prev_you_ctx = g_bsp_state_5;

    if (g_scr_state_128 == 0U || func->param_count == 0) {
        call_result = CCScriptVM_ExecuteScriptThreadInstructions(func);
    } else {
        K22VmThread *cur_slot = (K22VmThread *)(uintptr_t)g_scr_state_112;
        u8 *pool_end = (u8 *)(uintptr_t)g_scr_state_117 + g_scr_state_125;
        AcknexTypesVECTOR *frame_vecs = (AcknexTypesVECTOR *)&cur_slot->wait_ticks;
        K22VmThread *next_slot = (K22VmThread *)&frame_vecs[func->param_count];

        if ((u8 *)cur_slot + (size_t)func->param_count * sizeof(AcknexTypesVECTOR) >= pool_end) {
            return 0;
        }

        Acknex_CopyWaypointVectors(frame_vecs, func->param_count);
        cur_slot->func = NULL;
        cur_slot->next = next_slot;
        g_scr_state_112 = (u32)(uintptr_t)next_slot;
        next_slot->next = NULL;

        call_result = CCScriptVM_ExecuteScriptThreadInstructions(func);
        CCScriptVM_PopulateNodeVectorList(frame_vecs, func->param_count);
    }

    g_bsp_state_4 = prev_my_ctx;
    g_bsp_state_5 = prev_you_ctx;
    return call_result;
}
